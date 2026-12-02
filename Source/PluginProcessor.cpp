#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tfx;

static juce::String U8(const char* s) { return juce::String::fromUTF8(s); }

static juce::StringArray choicesFor(int i) {
    switch (i) {
        case pModo:     return { "Microfone", "Silent Brass", "Voz (canto)" };
        case pTom:      return { U8("Dó"), U8("Dó#/Réb"), U8("Ré"), U8("Ré#/Mib"), "Mi", U8("Fá"), U8("Fá#/Solb"), "Sol", "Sol#/Lab", U8("Lá"), U8("Lá#/Sib"), "Si", U8("Automático") };
        case pEscala:   return { "Maior", "Menor natural", U8("Menor harmônica") };
        case pVoz1: case pVoz2:
            return { "Desligada", "3a acima", "4a acima", "5a acima", "6a acima", "Oitava acima",
                     "3a abaixo", "4a abaixo", "5a abaixo", "6a abaixo", "Oitava abaixo" };
        case pTimbre1: case pTimbre2:
            return { "Trompete", "Trombone (filtro)", "Trombone", "Sax alto", "Sax tenor", U8("Sax barítono"), "Voz natural" };
        case pDinamica: return { "Suave", U8("Média"), U8("Automática") };
        case pNotacao:  return { "Si bemol (trompete)", "Som real" };
        case pEq: { juce::StringArray a; for (auto* n : kEqNames) a.add(U8(n)); return a; }
        default:        return {};
    }
}

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < kNumParams; ++i) {
        const auto& pi = kParams[i];
        juce::ParameterID id { pi.id, 1 };
        auto ch = choicesFor(i);
        if (ch.size() > 0)
            l.add(std::make_unique<juce::AudioParameterChoice>(id, pi.name, ch, (int)pi.def));
        else if (i == pCalibrar || i == pHarmonia || i == pApagar)
            l.add(std::make_unique<juce::AudioParameterBool>(id, pi.name, pi.def > 0.5f));
        else
            l.add(std::make_unique<juce::AudioParameterFloat>(id, pi.name, juce::NormalisableRange<float>(pi.mn, pi.mx, pi.step), pi.def));
    }
    l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID { "preset", 1 }, "Preset (1-16)", 1, 16, 1));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "proximo", 1 }, U8("Próximo preset"), false));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "anterior", 1 }, "Preset anterior", false));
    return l;
}

TrompeteProcessor::TrompeteProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Saida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", makeLayout())
{
    eng = std::make_unique<Engine>();
    for (int i = 0; i < kNumParams; ++i) params[i] = apvts.getParameter(kParams[i].id);
    presetParam = apvts.getParameter("preset");
    nextParam = apvts.getParameter("proximo");
    prevParam = apvts.getParameter("anterior");
    for (auto& m : midiMap) m = 0;
    factoryPresets();
    loadSamples();
    eng->prepare(48000);
    startTimerHz(30);
}

TrompeteProcessor::~TrompeteProcessor() { stopTimer(); }

void TrompeteProcessor::loadSamples() {
    juce::FlacAudioFormat flac;
    auto stream = std::make_unique<juce::MemoryInputStream>(BinaryData::naipe_samples_flac, BinaryData::naipe_samples_flacSize, false);
    std::unique_ptr<juce::AudioFormatReader> r(flac.createReaderFor(stream.release(), true));
    if (r == nullptr) return;
    const auto n = (int)r->lengthInSamples;
    juce::AudioBuffer<float> tmp(1, n);
    r->read(&tmp, 0, n, 0, true, false);
    sampleData.assign(tmp.getReadPointer(0), tmp.getReadPointer(0) + n);
    eng->setSamples(sampleData.data(), (int64_t)sampleData.size());
}

bool TrompeteProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void TrompeteProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    eng->prepare(sampleRate);
    for (int i = 0; i < kNumParams; ++i) { lastP[i] = getParam(i); eng->p[i] = lastP[i]; }
    eng->applyParams();
    monoBuf.assign((size_t)std::max(samplesPerBlock, 16), 0.0f);
    outBuf.setSize(2, std::max(samplesPerBlock, 16));
}

float TrompeteProcessor::getParam(int i) const {
    auto* p = params[i];
    return p->convertFrom0to1(p->getValue());
}
void TrompeteProcessor::setParam(int i, float v) {
    auto* p = params[i];
    const auto r = p->getNormalisableRange();
    v = juce::jlimit(r.start, r.end, v);
    p->setValueNotifyingHost(p->convertTo0to1(v));
}
void TrompeteProcessor::beginGesture(int i) { params[i]->beginChangeGesture(); }
void TrompeteProcessor::endGesture(int i) { params[i]->endChangeGesture(); }

// ---------------- MIDI ----------------
juce::String TrompeteProcessor::describeMidi(int code) {
    if (code == 0) return "-";
    const int t = code >> 16, ch = (code >> 8) & 0xff, n = code & 0xff;
    const char* tn = (t == 1) ? "CC" : (t == 2) ? "Nota" : "PC";
    return juce::String(tn) + " " + juce::String(n) + " (canal " + juce::String(ch) + ")";
}

void TrompeteProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // MIDI: aprender ou acionar.
    // CC: 127 aciona. 0 tambem aciona se vier bem depois do ultimo 127 (botao do Chocolate em modo
    // liga/desliga manda 127 e 0 alternados); em modo momentaneo o 0 chega logo (soltar) e e ignorado.
    for (const auto meta : midi) {
        const auto msg = meta.getMessage();
        const double tNow = (double)samplePos + meta.samplePosition;
        int code = 0; bool high = true;
        if (msg.isController()) { code = (1 << 16) | (msg.getChannel() << 8) | msg.getControllerNumber(); high = msg.getControllerValue() >= 64; }
        else if (msg.isNoteOn()) code = (2 << 16) | (msg.getChannel() << 8) | msg.getNoteNumber();
        else if (msg.isProgramChange()) code = (3 << 16) | (msg.getChannel() << 8) | msg.getProgramChangeNumber();
        if (code == 0) continue;
        midiActivity.fetch_add(1);
        const int lt = learnTarget.load();
        if (lt >= 0) {
            if (!high) continue;
            for (int t = 0; t < kNumMidiTargets; ++t) if (midiMap[t].load() == code) midiMap[t] = 0;
            midiMap[lt] = code; lastLearned = lt; learnTarget = -1;
            lastHigh[lt] = tNow;
            continue;
        }
        bool matched = false;
        for (int t = 0; t < kNumMidiTargets; ++t) {
            if (midiMap[t].load() != code) continue;
            matched = true;
            if (high) { pendingActions.fetch_or(1 << t); lastHigh[t] = tNow; }
            else if (tNow - lastHigh[t] > 0.6 * getSampleRate()) pendingActions.fetch_or(1 << t);
        }
        if (!matched && msg.isProgramChange() && msg.getProgramChangeNumber() < kNumPresets)
            pendingLoad = msg.getProgramChangeNumber();
    }
    samplePos += n;
    midi.clear();

    // controles de preset vindos do host
    const float pv = presetParam->convertFrom0to1(presetParam->getValue());
    const float nv = nextParam->getValue(), av = prevParam->getValue();
    if (lastNext < 0) { lastNext = nv; lastPrev = av; }
    if (nv != lastNext) { lastNext = nv; pendingActions.fetch_or(1 << mtProximo); }
    if (av != lastPrev) { lastPrev = av; pendingActions.fetch_or(1 << mtAnterior); }
    if (pv != lastPreset) {
        if (lastPreset >= 0 && (int)pv != curPreset.load() + 1) pendingLoad = (int)pv - 1;
        lastPreset = pv;
    }

    if (eraseFlag.exchange(false)) eng->eraseCalibration();

    bool changed = false;
    for (int i = 0; i < kNumParams; ++i) {
        const float v = getParam(i);
        if (v != lastP[i]) { lastP[i] = v; eng->p[i] = v; changed = true; }
    }
    if (changed) eng->applyParams();

    if ((int)monoBuf.size() < n) monoBuf.resize((size_t)n);
    if (outBuf.getNumSamples() < n) outBuf.setSize(2, n, false, false, true);

    // entrada: usa o canal que tiver som (ex.: microfone no canal 2 da interface)
    const int inCh = juce::jmin(getTotalNumInputChannels(), buffer.getNumChannels());
    numInputs = inCh;
    if (inCh > 0) {
        for (int c = 0; c < juce::jmin(inCh, 2); ++c) {
            const float r = buffer.getRMSLevel(c, 0, n);
            inEnergy[c] = 0.9f * inEnergy[c] + 0.1f * r * r;
        }
        int ch = activeInput.load();
        if (ch >= inCh) ch = 0;
        if (inCh >= 2) {
            const int other = 1 - ch;
            if (inEnergy[other] > 4.0f * inEnergy[ch] + 1e-10f) ch = other;   // troca so com 6 dB a mais
        }
        activeInput = ch;
        std::copy(buffer.getReadPointer(ch), buffer.getReadPointer(ch) + n, monoBuf.begin());
    } else std::fill(monoBuf.begin(), monoBuf.begin() + n, 0.0f);

    eng->process(monoBuf.data(), outBuf.getWritePointer(0), outBuf.getWritePointer(1), n);

    const int outCh = buffer.getNumChannels();
    if (outCh >= 2) {
        buffer.copyFrom(0, 0, outBuf, 0, 0, n);
        buffer.copyFrom(1, 0, outBuf, 1, 0, n);
        for (int c = 2; c < outCh; ++c) buffer.clear(c, 0, n);
    } else if (outCh == 1) {
        buffer.clear(0, 0, n);
        buffer.addFrom(0, 0, outBuf, 0, 0, n, 0.5f);
        buffer.addFrom(0, 0, outBuf, 1, 0, n, 0.5f);
    }
}

// ---------------- presets ----------------
void TrompeteProcessor::presetSave(int i) {
    auto& p = presets[i];
    for (int j = 0; j < kNumParams; ++j) p.v[j] = getParam(j);
    p.v[pCalibrar] = 0; p.v[pApagar] = 0;
    p.valid = true;
    curPreset = i;
}

void TrompeteProcessor::presetLoad(int i) {
    if (i < 0 || i >= kNumPresets) return;
    if (presets[i].valid) {
        for (int j = 0; j < kNumParams; ++j)
            if (j != pCalibrar && j != pApagar) setParam(j, presets[i].v[j]);
        setParam(pCalibrar, 0);
    }
    curPreset = i;
    presetParam->setValueNotifyingHost(presetParam->convertTo0to1((float)(i + 1)));
}

void TrompeteProcessor::presetStep(int dir, bool skipEmpty) {
    int i = curPreset.load();
    for (int k = 0; k < kNumPresets; ++k) {
        i = (i + dir + kNumPresets) % kNumPresets;
        if (presets[i].valid || !skipEmpty) { presetLoad(i); return; }
    }
}

bool TrompeteProcessor::presetModified() const {
    const auto& p = presets[curPreset.load()];
    if (!p.valid) return false;
    for (int j = 0; j < kNumParams; ++j)
        if (j != pCalibrar && j != pApagar && std::abs(p.v[j] - getParam(j)) > 0.001f) return true;
    return false;
}

void TrompeteProcessor::factoryPresets() {
    auto f = [this](int i, const char* name, float v1, float v2, float t1, float t2, float md, float hm, float ky, float dyn, float g1, float g2, float eq) {
        auto& p = presets[i];
        const float b[kNumParams] = { md, 100, 0, 40, 0, 0, hm, ky, 0, v1, v2, g1, g2, -40, 40, 15, 6, 0, -50, 0, 30, -4, t1, t2, dyn, eq };
        std::copy(b, b + kNumParams, p.v);
        p.valid = true; p.name = U8(name);
    };
    f(0, "Naipe trompete + trombone", 6, 9, 0, 2, 0, 1, 12, 0, -3, -4, 4);
    f(1, "Saxes alto + tenor",        6, 9, 3, 4, 0, 1, 12, 0, -3, -4, 2);
    f(2, "Naipe alto + barítono",     6, 10, 3, 5, 0, 1, 12, 2, -3, -2, 2);
    f(3, "Voz: backing vocal",        1, 7, 6, 6, 2, 1, 12, 0, -4, -6, 6);
    f(4, "Silent Brass: estudo",      6, 9, 0, 0, 1, 0, 12, 0, -3, -4, 5);
}

// ---------------- acoes na thread da interface ----------------
void TrompeteProcessor::timerCallback() {
    const int pl = pendingLoad.exchange(-1);
    if (pl >= 0) presetLoad(pl);
    const int a = pendingActions.exchange(0);
    if (a & (1 << mtProximo))  presetStep(1);
    if (a & (1 << mtAnterior)) presetStep(-1);
    if (a & (1 << mtHarmonia)) setParam(pHarmonia, getParam(pHarmonia) > 0.5f ? 0.0f : 1.0f);
    if (a & (1 << mtCalibrar)) setParam(pCalibrar, getParam(pCalibrar) > 0.5f ? 0.0f : 1.0f);
    if (a & (1 << mtModo))     setParam(pModo, (float)(((int)getParam(pModo) + 1) % 3));
    if (a & (1 << mtEq))       setParam(pEq, (float)(((int)getParam(pEq) + 1) % kNumEq));
    // parametro "Apagar calibracao" vindo do host: apaga e volta a zero
    if (getParam(pApagar) > 0.5f) { requestEraseCalibration(); setParam(pApagar, 0); }
}

// ---------------- estado (salvo pelo host / pelo app) ----------------
void TrompeteProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::XmlElement root("TROMPETEFX");
    root.setAttribute("version", 1);
    if (auto st = apvts.copyState().createXml()) root.addChildElement(st.release());

    auto* pr = root.createNewChildElement("PRESETS");
    pr->setAttribute("cur", curPreset.load());
    for (int i = 0; i < kNumPresets; ++i) {
        auto* e = pr->createNewChildElement("P");
        e->setAttribute("i", i);
        e->setAttribute("valid", presets[i].valid ? 1 : 0);
        e->setAttribute("name", presets[i].name);
        juce::StringArray vals;
        for (int j = 0; j < kNumParams; ++j) vals.add(juce::String(presets[i].v[j], 3));
        e->setAttribute("v", vals.joinIntoString(","));
    }
    juce::MemoryBlock cal;
    cal.append(eng->CAL, sizeof(eng->CAL));
    cal.append(eng->CNT, sizeof(eng->CNT));
    root.createNewChildElement("CAL")->setAttribute("data", cal.toBase64Encoding());

    auto* mm = root.createNewChildElement("MIDI");
    for (int t = 0; t < kNumMidiTargets; ++t) mm->setAttribute("t" + juce::String(t), midiMap[t].load());

    copyXmlToBinary(root, destData);
}

void TrompeteProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto root = getXmlFromBinary(data, sizeInBytes);
    if (root == nullptr || !root->hasTagName("TROMPETEFX")) return;
    if (auto* st = root->getChildByName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*st));
    if (auto* pr = root->getChildByName("PRESETS")) {
        for (auto* e : pr->getChildWithTagNameIterator("P")) {
            const int i = e->getIntAttribute("i", -1);
            if (i < 0 || i >= kNumPresets) continue;
            presets[i].valid = e->getIntAttribute("valid") != 0;
            presets[i].name = e->getStringAttribute("name");
            juce::StringArray vals; vals.addTokens(e->getStringAttribute("v"), ",", "");
            for (int j = 0; j < kNumParams && j < vals.size(); ++j) presets[i].v[j] = vals[j].getFloatValue();
        }
        curPreset = juce::jlimit(0, kNumPresets - 1, pr->getIntAttribute("cur", 0));
    }
    if (auto* c = root->getChildByName("CAL")) {
        juce::MemoryBlock cal;
        if (cal.fromBase64Encoding(c->getStringAttribute("data")) && cal.getSize() == sizeof(eng->CAL) + sizeof(eng->CNT)) {
            std::memcpy(eng->CAL, cal.getData(), sizeof(eng->CAL));
            std::memcpy(eng->CNT, (const char*)cal.getData() + sizeof(eng->CAL), sizeof(eng->CNT));
        }
    }
    if (auto* mm = root->getChildByName("MIDI"))
        for (int t = 0; t < kNumMidiTargets; ++t) midiMap[t] = mm->getIntAttribute("t" + juce::String(t), 0);
    lastPreset = -1;
}

juce::AudioProcessorEditor* TrompeteProcessor::createEditor() { return new TrompeteEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TrompeteProcessor(); }
