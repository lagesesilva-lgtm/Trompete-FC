#include "PluginEditor.h"

#if JucePlugin_Build_Standalone && JUCE_IOS
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
 #define TFX_STANDALONE_HOLDER 1
#endif

using namespace tfx;
static juce::String U8(const char* s) { return juce::String::fromUTF8(s); }
static juce::Colour C(float r, float g, float b, float a = 1) { return juce::Colour::fromFloatRGBA(r, g, b, a); }

static constexpr double kLongPress = 0.7;

// ---------------- layout classico: uma pagina ----------------
static TrompeteEditor::Layout makeClassic() {
    TrompeteEditor::Layout l;
    l.W = 860; l.H = 560; l.wide = false;
    l.ctls = {
        { pTom,      120, 250, 0, 0, 12, 1,  "TOM", -1, 1 },        { pEscala,   216, 250, 0, 0, 2, 1,   "ESCALA", -1, 1 },
        { pVoz1,     312, 250, 0, 0, 10, 1,  "VOZ 1", -1, 1 },      { pVoz2,     408, 250, 0, 0, 10, 1,  "VOZ 2", -1, 1 },
        { pTimbre1,  504, 250, 0, 0, 6, 1,   "TIMBRE 1", -1, 1 },   { pTimbre2,  600, 250, 0, 0, 6, 1,   "TIMBRE 2", -1, 1 },
        { pDinamica, 696, 250, 0, 0, 2, 1,   "DINÂMICA", -1, 1 },   { pNotacao,  792, 250, 0, 0, 1, 1,   "NOTAÇÃO", -1, 1 },
        { pVol1,     120, 345, 0, -30, 6, 0.5f, "VOL VOZ 1", -1, 1 }, { pVol2,   216, 345, 0, -30, 6, 0.5f, "VOL VOZ 2", -1, 1 },
        { pOriginal, 312, 345, 0, -30, 6, 0.5f, "ORIGINAL", -1, 1 },  { pSaida,  408, 345, 0, -24, 6, 0.5f, "SAÍDA", -1, 1 },
        { pPan1,     504, 345, 0, -100, 100, 5, "PAN VOZ 1", -1, 1 }, { pPan2,   600, 345, 0, -100, 100, 5, "PAN VOZ 2", -1, 1 },
        { pAtraso,   696, 345, 0, 0, 50, 1,  "ATRASO", -1, 1 },     { pDesafinar, 792, 345, 0, 0, 25, 1, "DESAFINAR", -1, 1 },
        { pCorrecao, 120, 440, 0, 0, 100, 5, "CORREÇÃO", -1, 1 },   { pAutoAfin, 216, 440, 0, 0, 100, 5, "AUTO-AFIN.", -1, 1 },
        { pVelocidade, 312, 440, 0, 5, 300, 5, "VELOCIDADE", -1, 1 }, { pGate,   408, 440, 0, -80, -20, 1, "GATE", -1, 1 },
        { pJanela,   504, 440, 0, 10, 60, 1, "JANELA", -1, 1 },
        { pHarmonia, 590, 470, 1, 0, 1, 1, "HARMONIA", -1, 1 },     { pCalibrar, 680, 470, 1, 0, 1, 1, "CALIBRAR", -1, 1 },
        { pModo,     770, 470, 1, 0, 2, 1, "MODO", -1, 1 },         { pApagar,   700, 530, 2, 0, 1, 1, "APAGAR CAL.", -1, 1 },
    };
    l.visor = { 30, 70, 800, 120 };
    l.bt = { 735, 20, 95, 28 };
    l.eq = { 480, 514, 150, 24 };
    l.presetX = 30; l.presetY = 514; l.presetH = 24; l.nameW = 264;
    l.labelSize = 12;
    return l;
}

// ---------------- layout largo: PALCO + AJUSTES (iPhone deitado) ----------------
static TrompeteEditor::Layout makeWide() {
    TrompeteEditor::Layout l;
    l.W = 960; l.H = 430; l.wide = true;
    const float k1 = 1.3f, k2 = 1.15f;
    auto x8 = [](int i) { return 70.0f + i * 117.0f; };
    auto x7 = [](int i) { return 80.0f + i * 133.0f; };
    l.ctls = {
        // PALCO
        { pTom,      x8(0), 212, 0, 0, 12, 1,  "TOM", 0, k1 },        { pVoz1,     x8(1), 212, 0, 0, 10, 1,  "VOZ 1", 0, k1 },
        { pVoz2,     x8(2), 212, 0, 0, 10, 1,  "VOZ 2", 0, k1 },      { pTimbre1,  x8(3), 212, 0, 0, 6, 1,   "TIMBRE 1", 0, k1 },
        { pTimbre2,  x8(4), 212, 0, 0, 6, 1,   "TIMBRE 2", 0, k1 },   { pVol1,     x8(5), 212, 0, -30, 6, 0.5f, "VOL VOZ 1", 0, k1 },
        { pVol2,     x8(6), 212, 0, -30, 6, 0.5f, "VOL VOZ 2", 0, k1 }, { pOriginal, x8(7), 212, 0, -30, 6, 0.5f, "ORIGINAL", 0, k1 },
        { pHarmonia, 640, 360, 1, 0, 1, 1, "HARMONIA", 0, k2 },      { pCalibrar, 750, 360, 1, 0, 1, 1, "CALIBRAR", 0, k2 },
        { pModo,     860, 360, 1, 0, 2, 1, "MODO", 0, k2 },
        // AJUSTES
        { pEscala,   x7(0), 200, 0, 0, 2, 1,   "ESCALA", 1, k2 },     { pDinamica, x7(1), 200, 0, 0, 2, 1,   "DINÂMICA", 1, k2 },
        { pNotacao,  x7(2), 200, 0, 0, 1, 1,   "NOTAÇÃO", 1, k2 },    { pSaida,    x7(3), 200, 0, -24, 6, 0.5f, "SAÍDA", 1, k2 },
        { pPan1,     x7(4), 200, 0, -100, 100, 5, "PAN VOZ 1", 1, k2 }, { pPan2,   x7(5), 200, 0, -100, 100, 5, "PAN VOZ 2", 1, k2 },
        { pAtraso,   x7(6), 200, 0, 0, 50, 1,  "ATRASO", 1, k2 },
        { pDesafinar, x7(0), 330, 0, 0, 25, 1, "DESAFINAR", 1, k2 },  { pCorrecao, x7(1), 330, 0, 0, 100, 5, "CORREÇÃO", 1, k2 },
        { pAutoAfin, x7(2), 330, 0, 0, 100, 5, "AUTO-AFIN.", 1, k2 }, { pVelocidade, x7(3), 330, 0, 5, 300, 5, "VELOCIDADE", 1, k2 },
        { pGate,     x7(4), 330, 0, -80, -20, 1, "GATE", 1, k2 },     { pJanela,   x7(5), 330, 0, 10, 60, 1, "JANELA", 1, k2 },
        { pApagar,   x7(6), 330, 2, 0, 1, 1, "APAGAR CAL.", 1, k2 },
    };
    l.visor = { 20, 54, 920, 84 };
    l.bt = { 836, 9, 104, 32 };
    l.tabPalco = { 420, 9, 120, 32 };
    l.tabAjustes = { 548, 9, 120, 32 };
    l.eq = { 24, 346, 260, 36 };
    l.presetX = 24; l.presetY = 296; l.presetH = 36; l.nameW = 300;
    l.labelSize = 13;
    return l;
}

static const TrompeteEditor::Layout& classicLayout() { static const auto l = makeClassic(); return l; }
static const TrompeteEditor::Layout& wideLayout()    { static const auto l = makeWide(); return l; }

static const char* kTargetName[kNumMidiTargets] = { "Harmonia", "Próximo preset", "Preset anterior", "Calibrar", "Modo", "Equalização" };
static const char* kNoteNames[12] = { "Dó", "Dó#", "Ré", "Mib", "Mi", "Fá", "Fá#", "Sol", "Lab", "Lá", "Sib", "Si" };

TrompeteEditor::TrompeteEditor(TrompeteProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    L = &classicLayout();
    // sem trava de proporcao: a tela do pedal se ajusta (com margens) a qualquer tamanho
    setResizable(true, true);
    setResizeLimits(300, 200, 4000, 3000);

    nameEditor.setVisible(false);
    nameEditor.setColour(juce::TextEditor::backgroundColourId, C(0.1f, 0.25f, 0.12f));
    nameEditor.setColour(juce::TextEditor::textColourId, C(0.3f, 0.9f, 0.45f));
    nameEditor.setColour(juce::TextEditor::outlineColourId, C(0.3f, 0.9f, 0.45f));
    nameEditor.setInputRestrictions(28);
    nameEditor.onReturnKey = [this] { commitName(); };
    nameEditor.onEscapeKey = [this] { nameEditor.setVisible(false); };
    nameEditor.onFocusLost = [this] { commitName(); };
    addChildComponent(nameEditor);

   #if JUCE_IOS || JUCE_ANDROID
    if (isStandalone()) {
        showBt = true;
        btButton.onClick = [] { juce::BluetoothMidiDevicePairingDialogue::open(); };
        btButton.setColour(juce::TextButton::buttonColourId, C(0.25f, 0.25f, 0.28f));
        addAndMakeVisible(btButton);
    }
   #endif

   #if TFX_STANDALONE_HOLDER
    // lembra se a entrada ja foi liberada ("Unmute Input"): libera sozinho nas proximas vezes
    if (auto* h = juce::StandalonePluginHolder::getInstance()) {
        muteValue.referTo(h->getMuteInputValue());
        if (h->settings.get() != nullptr && h->settings->getBoolValue("tfxEntradaLiberada", false))
            muteValue.setValue(false);
        muteValue.addListener(this);
    }
   #endif

    setSize(860, 560);
    startTimerHz(30);
}

TrompeteEditor::~TrompeteEditor() { stopTimer(); muteValue.removeListener(this); }

void TrompeteEditor::valueChanged(juce::Value& v) {
   #if TFX_STANDALONE_HOLDER
    if (auto* h = juce::StandalonePluginHolder::getInstance())
        if (h->settings.get() != nullptr) {
            h->settings->setValue("tfxEntradaLiberada", !(bool)v.getValue());
            if (auto* pf = dynamic_cast<juce::PropertiesFile*>(h->settings.get())) pf->saveIfNeeded();
        }
   #else
    juce::ignoreUnused(v);
   #endif
}

bool TrompeteEditor::isStandalone() const { return proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone; }

void TrompeteEditor::resized() {
    auto area = getLocalBounds().toFloat();
   #if JUCE_IOS
    // respeita a ilha da camera / cantos arredondados do iPhone
    if (isStandalone())
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
            const auto ins = d->safeAreaInsets;
            const float side = (float)juce::jmax(ins.getLeft(), ins.getRight());
            area = area.reduced(side, 0).withTrimmedBottom((float)ins.getBottom());
        }
   #endif
    // tela bem mais larga que alta (celular deitado) -> layout largo em duas paginas
    L = (area.getWidth() > area.getHeight() * 1.75f) ? &wideLayout() : &classicLayout();
    scale = juce::jmax(0.2f, juce::jmin(area.getWidth() / L->W, area.getHeight() / L->H));
    offX = std::floor(area.getX() + (area.getWidth() - L->W * scale) / 2);
    offY = std::floor(area.getY() + (area.getHeight() - L->H * scale) / 2);
    auto map = [this](juce::Rectangle<float> r) {
        return juce::Rectangle<float>(offX + r.getX() * scale, offY + r.getY() * scale, r.getWidth() * scale, r.getHeight() * scale).toNearestInt();
    };
    btButton.setBounds(map(L->bt));
    nameEditor.setBounds(map(L->name()));
    nameEditor.setFont(juce::Font(juce::FontOptions(14.0f * L->presetH / 24.0f * scale)));
}

juce::Point<float> TrompeteEditor::toLogical(juce::Point<float> p) const {
    return { (p.x - offX) / scale, (p.y - offY) / scale };
}

void TrompeteEditor::timerCallback() {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (pressTarget >= 0 && !pressConsumed && now - pressT > kLongPress) {
        proc.learnTarget = pressTarget;
        pressConsumed = true;
    }
    const int ll = proc.lastLearned.exchange(-1);
    if (ll >= 0) { learnedWhich = ll; learnedT = now; }
    const int act = proc.midiActivity.load();
    if (act != lastActivity) { lastActivity = act; activityT = now; }
    if (armErase && now - armT > 3) armErase = false;
   #if TFX_STANDALONE_HOLDER
    // entrada de audio: garante todas as entradas ligadas (ex.: interface USB ligada depois
    // de o app ter guardado so o microfone do iPhone) e guarda o nome do aparelho para o visor
    if (now - lastInputCheck > 1.0) {
        lastInputCheck = now;
        if (auto* h = juce::StandalonePluginHolder::getInstance()) {
            auto& dm = h->deviceManager;
            if (auto* dev = dm.getCurrentAudioDevice()) {
                const int avail = dev->getInputChannelNames().size();
                const int active = dev->getActiveInputChannels().countNumberOfSetBits();
                const auto key = dev->getName() + juce::String(avail);
                if (avail > 0 && active < juce::jmin(avail, 2) && key != lastInputFix) {
                    lastInputFix = key;   // uma tentativa por aparelho (evita reabrir o audio sem parar)
                    auto setup = dm.getAudioDeviceSetup();
                    setup.useDefaultInputChannels = false;
                    setup.inputChannels.clear();
                    setup.inputChannels.setRange(0, juce::jmin(avail, 2), true);
                    dm.setAudioDeviceSetup(setup, true);
                }
                inputInfo = dev->getName() + " - " + dev->getInputChannelNames().joinIntoString(", ");
            } else inputInfo = U8("nenhum aparelho de áudio aberto");
        }
    }
    // o iOS pode fechar o app sem avisar: salva presets, calibracao e mapa MIDI a cada 2 s se mudou
    if (now - lastSaveCheck > 2.0) {
        lastSaveCheck = now;
        if (auto* h = juce::StandalonePluginHolder::getInstance()) {
            juce::MemoryBlock st;
            proc.getStateInformation(st);
            if (st != lastSavedState) {
                lastSavedState = st;
                h->savePluginState();
                if (auto* pf = dynamic_cast<juce::PropertiesFile*>(h->settings.get())) pf->saveIfNeeded();
            }
        }
    }
   #endif
    repaint();
}

// ---------------- texto dos valores ----------------
juce::String TrompeteEditor::valueText(int id, float v) const {
    const int iv = (int)std::lround(v);
    static const char* esc[3] = { "Maior", "Menor nat.", "Menor harm." };
    static const char* itv[11] = { "Off", "+3a", "+4a", "+5a", "+6a", "+8a", "-3a", "-4a", "-5a", "-6a", "-8a" };
    static const char* tim[7] = { "Trompete", "Tbn filtro", "Trombone", "Sax alto", "Sax tenor", "Sax barít.", "Voz natur." };
    static const char* dyn[3] = { "Suave", "Média", "Auto" };
    switch (id) {
        case pTom: {
            if (iv < 12) return U8(kNoteNames[iv]);
            auto& e = const_cast<TrompeteProcessor&>(proc).engine();
            const int ak = (int)e.autoKey;
            return "Auto: " + U8(kNoteNames[(e.notation() == 0) ? (ak + 2) % 12 : ak]);
        }
        case pEscala: return U8(esc[juce::jlimit(0, 2, iv)]);
        case pVoz1: case pVoz2: return itv[juce::jlimit(0, 10, iv)];
        case pTimbre1: case pTimbre2: return U8(tim[juce::jlimit(0, 6, iv)]);
        case pDinamica: return U8(dyn[juce::jlimit(0, 2, iv)]);
        case pNotacao: return iv ? "Som real" : "Sib";
        case pCorrecao: case pAutoAfin: return juce::String(iv) + "%";
        case pVelocidade: case pAtraso: case pJanela: return juce::String(iv) + " ms";
        case pDesafinar: return juce::String(iv) + " c";
        case pPan1: case pPan2: return iv == 0 ? juce::String("C") : (iv < 0 ? "E" + juce::String(-iv) : "D" + juce::String(iv));
        default: return juce::String(v, 1) + " dB";
    }
}

// ---------------- desenho ----------------
void TrompeteEditor::text(juce::Graphics& g, const juce::String& s, float x, float y, float size, bool bold, bool centred, float w) {
    g.setFont(juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain)));
    if (centred) g.drawText(s, juce::Rectangle<float>(x - 100, y, 200, size * 1.25f), juce::Justification::centredTop, false);
    else g.drawText(s, juce::Rectangle<float>(x, y, w > 0 ? w : 600, size * 1.25f), juce::Justification::topLeft, true);
}

void TrompeteEditor::button(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour bg, const juce::String& s, float size) {
    g.setColour(bg); g.fillRoundedRectangle(r, 3);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
    g.drawText(s, r, juce::Justification::centred, true);
}

static void circle(juce::Graphics& g, float x, float y, float r) { g.fillEllipse(x - r, y - r, 2 * r, 2 * r); }

void TrompeteEditor::drawKnob(juce::Graphics& g, float cx, float cy, float t, bool active, float k) {
    const float pi = juce::MathConstants<float>::pi;
    g.setColour(C(0.05f, 0.05f, 0.06f)); circle(g, cx, cy + 2 * k, 26 * k);
    g.setColour(C(0.55f, 0.56f, 0.6f));  circle(g, cx, cy, 25 * k);
    g.setColour(C(0.16f, 0.16f, 0.18f)); circle(g, cx, cy, 21 * k);
    for (int i = 0; i < 11; ++i) {
        const float a2 = (-135.0f + 27.0f * i) * pi / 180;
        g.setColour((i / 10.0f <= t + 0.001f) ? C(1, 0.72f, 0.2f) : C(0.3f, 0.3f, 0.32f));
        circle(g, cx + 32 * k * std::sin(a2), cy - 32 * k * std::cos(a2), 2.2f * k);
    }
    const float ang = (-135.0f + 270.0f * t) * pi / 180;
    g.setColour(active ? C(1, 0.85f, 0.4f) : C(0.95f, 0.95f, 0.95f));
    g.drawLine(cx + 4 * k * std::sin(ang), cy - 4 * k * std::cos(ang), cx + 18 * k * std::sin(ang), cy - 18 * k * std::cos(ang), 2.2f * k);
}

void TrompeteEditor::drawFoot(juce::Graphics& g, float cx, float cy, bool on, juce::Colour led, float k) {
    g.setColour(on ? led : C(0.2f, 0.08f, 0.08f)); circle(g, cx, cy - 52 * k, 7 * k);
    if (on) { g.setColour(led.withAlpha(0.25f)); circle(g, cx, cy - 52 * k, 12 * k); }
    g.setColour(C(0.04f, 0.04f, 0.05f)); circle(g, cx, cy + 3 * k, 27 * k);
    g.setColour(C(0.7f, 0.71f, 0.74f));  circle(g, cx, cy, 26 * k);
    g.setColour(C(0.45f, 0.46f, 0.5f));  circle(g, cx, cy, 19 * k);
    g.setColour(C(0.82f, 0.83f, 0.86f)); circle(g, cx - 4 * k, cy - 4 * k, 8 * k);
}

void TrompeteEditor::drawVisor(juce::Graphics& g) {
    auto& e = proc.engine();
    const auto v = L->visor;
    const bool wide = L->wide;
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const int mode = (int)proc.getParam(pModo);
    const int nota = e.notation();
    const double gate = std::pow(10.0, proc.getParam(pGate) / 20.0);
    const double curNote = e.curNote, cents = e.cents, level = e.level;
    const bool on = (level > gate && curNote >= 0);
    const auto green = C(0.3f, 0.9f, 0.45f);

    g.setColour(C(0.02f, 0.06f, 0.03f)); g.fillRect(v);
    const float lx = v.getX() + 12, ly0 = v.getY() + (wide ? 5.0f : 8.0f), lh = wide ? 17.0f : 20.0f, ts = wide ? 13.0f : 14.0f;
    const float infoW = wide ? 300.0f : 260.0f;
    g.setColour(green);
    static const char* modeTxt[3] = { "MODO: MICROFONE", "MODO: SILENT BRASS", "MODO: VOZ (CANTO)" };
    text(g, modeTxt[juce::jlimit(0, 2, mode)], lx, ly0, ts, false, false, infoW);
    text(g, e.tbLoaded ? "Amostras (trombone/saxes): OK" : U8("Amostras não encontradas"), lx, ly0 + lh, ts, false, false, infoW);
    text(g, U8("Confiança ") + juce::String((int)std::lround(e.conf * 100)) + "%   " + U8("Nível ")
            + juce::String((int)std::lround(20 * std::log10(std::max(level, 0.00001)))) + " dB", lx, ly0 + 2 * lh, ts, false, false, infoW);
    if (now - activityT < 0.3) { g.setColour(C(1, 0.8f, 0.3f)); circle(g, lx + infoW - 10, ly0 + 2 * lh + 8, 4); }
    // diagnostico da entrada (canto direito do visor, acima da tabela)
    {
        const int ni = proc.numInputs.load();
        const bool muted = muteValue.getValue().isVoid() ? false : (bool)muteValue.getValue();
        juce::String es;
        if (muted)        { g.setColour(C(1, 0.45f, 0.35f)); es = U8("ENTRADA DESLIGADA: toque em Unmute Input"); }
        else if (ni == 0) { g.setColour(C(1, 0.45f, 0.35f)); es = U8("SEM ENTRADA DE ÁUDIO (permissão do microfone?)"); }
        else              { g.setColour(green); es = "Entrada: canal " + juce::String(proc.activeInput.load() + 1) + " de " + juce::String(ni); }
        text(g, es, v.getRight() - (wide ? 290.0f : 270.0f), v.getBottom() - 17, 12, false, false, wide ? 280.0f : 260.0f);
        if (inputInfo.isNotEmpty()) {
            g.setColour(green.withAlpha(0.8f));
            text(g, inputInfo, v.getRight() - (wide ? 290.0f : 270.0f), v.getBottom() - 31, 11, false, false, wide ? 280.0f : 260.0f);
        }
    }

    const int lt = proc.learnTarget.load();
    const float my = ly0 + 3 * lh + (wide ? 0.0f : 6.0f);
    if (lt >= 0) {
        g.setColour(C(1, 0.8f, 0.3f));
        text(g, "MIDI LEARN: " + U8(kTargetName[lt]) + U8(" – aperte o botão do Chocolate"), lx, my, ts, true, false, infoW + 80);
    } else if (now - learnedT < 2.5 && learnedWhich >= 0) {
        g.setColour(C(1, 0.8f, 0.3f));
        text(g, U8(kTargetName[learnedWhich]) + ": " + TrompeteProcessor::describeMidi(proc.midiMap[learnedWhich].load()), lx, my, ts - 1, false, false, infoW + 40);
    } else if (armErase) {
        g.setColour(C(1, 0.45f, 0.35f)); text(g, U8("Toque de novo para apagar a calibração"), lx, my, ts, false, false, infoW + 40);
    } else if (proc.getParam(pCalibrar) > 0.5f) {
        g.setColour(C(1, 0.45f, 0.35f)); text(g, "CALIBRANDO: notas longas, uma por vez", lx, my, ts, false, false, infoW + 40);
    }

    // nota grande + afinador
    const float ncx = v.getX() + (wide ? 470.0f : 400.0f);
    g.setColour(green);
    juce::String ns = "--";
    if (on) {
        const int disp = (int)curNote + (nota == 0 ? 2 : 0);
        ns = U8(kNoteNames[disp % 12]) + juce::String(disp / 12 - 1);
    }
    text(g, ns, ncx, v.getY() + (wide ? 2.0f : 10.0f), wide ? 36.0f : 44.0f, true, true);
    const float by = v.getY() + (wide ? 52.0f : 80.0f);
    g.setColour(C(0.1f, 0.25f, 0.12f)); g.fillRect(ncx - 100, by, 200.f, 10.f);
    g.setColour(green); g.fillRect(ncx - 1, by - 4, 2.f, 18.f);
    if (on) {
        g.setColour(std::abs(cents) < 10 ? C(0.3f, 1, 0.45f) : C(1, 0.6f, 0.2f));
        g.fillRect(ncx + (float)juce::jlimit(-100.0, 100.0, cents * 2) - 4, by - 2, 8.f, 14.f);
        g.setColour(green); text(g, juce::String((int)std::lround(cents)) + " cents", ncx, by + 15, ts, false, true);
    }

    // tabela de calibracao
    const float tx = v.getX() + (wide ? 660.0f : 550.0f), ty = v.getY() + (wide ? 4.0f : 6.0f);
    const int maxRows = wide ? 2 : 5;
    g.setColour(green); text(g, U8("Calibração (cents):"), tx, ty, 12, false, false);
    int col = 0, row = 0;
    for (int n = 40; n < 100 && row < maxRows; ++n) {
        const int k = mode * 128 + n;
        if (e.CNT[k] > 0) {
            const int disp = n + (nota == 0 ? 2 : 0);
            text(g, U8(kNoteNames[disp % 12]) + juce::String(disp / 12 - 1) + " " + juce::String((int)std::lround(e.CAL[k])),
                 tx + col * 82.f, ty + 18 + row * 14.f, 12, false, false, 80);
            if (++col >= 3) { col = 0; ++row; }
        }
    }
}

void TrompeteEditor::paint(juce::Graphics& g) {
    const int mode = (int)proc.getParam(pModo);
    const int lt = proc.learnTarget.load();
    const bool wide = L->wide;
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;

    g.fillAll(C(0.1f, 0.1f, 0.11f));
    g.addTransform(juce::AffineTransform::scale(scale).translated(offX, offY));

    // corpo do pedal
    const float bx = wide ? 6.0f : 12.0f, bodyTop = wide ? 4.0f : 14.0f, headH = wide ? 46.0f : 40.0f;
    g.setColour(C(0.03f, 0.03f, 0.03f)); g.fillRoundedRectangle(bx - 2, bodyTop, L->W - 2 * bx + 4, L->H - bodyTop - 6, 18);
    g.setColour(C(0.42f, 0.06f, 0.07f)); g.fillRect(bx, bodyTop, L->W - 2 * bx, L->H - bodyTop - 10);
    g.setColour(C(0.55f, 0.09f, 0.1f));  g.fillRect(bx, bodyTop, L->W - 2 * bx, headH);
    g.setColour(C(0.8f, 0.62f, 0.25f));  g.fillRect(bx, bodyTop + headH, L->W - 2 * bx, 3.f);
    g.setColour(C(0.95f, 0.8f, 0.45f));  text(g, "TROMPETE FX", bx + 18, bodyTop + (wide ? 9.0f : 6.0f), wide ? 24.0f : 26.0f, true, false);
    if (!wide) {
        g.setColour(C(0.95f, 0.9f, 0.85f)); text(g, U8("correção + naipe diatônico + trombone, saxes e voz"), 235, 28, 14, false, false, 480);
    } else {
        button(g, L->tabPalco, page == 0 ? C(0.85f, 0.65f, 0.25f) : C(0.3f, 0.08f, 0.09f), "PALCO", 15);
        button(g, L->tabAjustes, page == 1 ? C(0.85f, 0.65f, 0.25f) : C(0.3f, 0.08f, 0.09f), "AJUSTES", 15);
    }

    drawVisor(g);

    if (!wide) {
        g.setColour(C(0.95f, 0.8f, 0.45f));
        text(g, "HARMONIA", 22, 243, 12, false, false); text(g, "MIXAGEM", 22, 338, 12, false, false);
        text(g, U8("AFINAÇÃO"), 22, 433, 12, false, false);
        g.setColour(C(0.8f, 0.62f, 0.25f)); g.fillRect(22.f, 292.f, 812.f, 1.f); g.fillRect(22.f, 387.f, 812.f, 1.f);
    }

    // controles
    const float ls = L->labelSize;
    for (int k = 0; k < (int)L->ctls.size(); ++k) {
        const auto& c = L->ctls[(size_t)k];
        if (!visible(c)) continue;
        const float v = proc.getParam(c.param);
        if (c.kind == 0) {
            drawKnob(g, c.x, c.y, (v - c.mn) / (c.mx - c.mn), dragCtl == k, c.ks);
            g.setColour(C(0.95f, 0.9f, 0.85f)); text(g, U8(c.label), c.x, c.y - 44 * c.ks, ls, false, true);
            g.setColour(C(1, 0.85f, 0.5f));     text(g, valueText(c.param, v), c.x, c.y + 30 * c.ks, ls, false, true);
        } else if (c.kind == 1) {
            const bool learning = (lt == mtHarmonia && c.param == pHarmonia) || (lt == mtCalibrar && c.param == pCalibrar) || (lt == mtModo && c.param == pModo);
            if (c.param == pHarmonia) drawFoot(g, c.x, c.y, v > 0.5f, C(0.2f, 1, 0.3f), c.ks);
            if (c.param == pCalibrar) drawFoot(g, c.x, c.y, v > 0.5f, C(1, 0.3f, 0.2f), c.ks);
            if (c.param == pModo)     drawFoot(g, c.x, c.y, true, C(0.3f, 0.6f, 1), c.ks);
            if (learning) { g.setColour(C(1, 0.8f, 0.3f)); g.drawEllipse(c.x - 31 * c.ks, c.y - 31 * c.ks, 62 * c.ks, 62 * c.ks, 2.5f); }
            g.setColour(C(0.95f, 0.9f, 0.85f));
            static const char* mt[3] = { "MICROFONE", "SILENT BRASS", "VOZ" };
            text(g, c.param == pModo ? juce::String(mt[juce::jlimit(0, 2, mode)]) : U8(c.label), c.x, c.y + 30 * c.ks, ls, false, true);
        } else {
            const juce::Rectangle<float> r(c.x - 55 * c.ks, c.y - 12 * c.ks, 110 * c.ks, 24 * c.ks);
            button(g, r, armErase ? C(0.8f, 0.25f, 0.2f) : C(0.25f, 0.25f, 0.28f), U8(c.label), ls);
        }
    }

    // barra de presets + EQ (na pagina PALCO do layout largo; sempre no classico)
    if (!wide || page == 0) {
        const float fs = 14.0f * L->presetH / 24.0f;
        const int cp = proc.curPreset.load();
        const auto& pr = proc.presets[cp];
        button(g, L->prev(), lt == mtAnterior ? C(0.6f, 0.45f, 0.1f) : C(0.25f, 0.25f, 0.28f), "<", fs);
        button(g, L->next(), lt == mtProximo ? C(0.6f, 0.45f, 0.1f) : C(0.25f, 0.25f, 0.28f), ">", fs);
        g.setColour(C(0.02f, 0.06f, 0.03f)); g.fillRect(L->name());
        juce::String s = juce::String(cp + 1) + "  " + (pr.name.isNotEmpty() ? pr.name : (pr.valid ? juce::String("(sem nome)") : juce::String("(vazio)")));
        if (pr.valid && proc.presetModified()) s << " *";
        g.setColour(C(0.3f, 0.9f, 0.45f));
        g.setFont(juce::Font(juce::FontOptions(fs)));
        g.drawText(s, L->name().reduced(8, 0), juce::Justification::centredLeft, true);
        const bool saved = now - savedT < 1.5;
        button(g, L->save(), saved ? C(0.2f, 0.6f, 0.25f) : C(0.55f, 0.12f, 0.12f), saved ? "GRAVADO!" : "GRAVAR", fs);

        const int eqi = juce::jlimit(0, kNumEq - 1, (int)proc.getParam(pEq));
        button(g, L->eq, lt == mtEq ? C(0.6f, 0.45f, 0.1f) : (eqi > 0 ? C(0.15f, 0.3f, 0.45f) : C(0.25f, 0.25f, 0.28f)),
               "EQ: " + U8(kEqNames[eqi]), wide ? 15.0f : 13.0f);

        g.setColour(C(0.95f, 0.8f, 0.45f)); text(g, "PRESET", L->presetX, L->presetY - 17, 12, false, false);
        g.setColour(C(0.75f, 0.7f, 0.65f));
        if (wide) text(g, U8("segure um botão para ligar ao Chocolate (MIDI)"), L->eq.getRight() + 14, L->eq.getCentreY() - 8, 12, false, false, 300);
        else      text(g, U8("segure um botão para ligar ao Chocolate (MIDI)"), 100, 497, 11, false, false, 380);
    }
}

// ---------------- toque / mouse ----------------
void TrompeteEditor::mouseDown(const juce::MouseEvent& ev) {
    const auto p = toLogical(ev.position);
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (proc.learnTarget.load() >= 0) { proc.learnTarget = -1; pressTarget = -1; return; }   // toque cancela o learn
    if (nameEditor.isVisible()) commitName();
    pressTarget = -1; pressConsumed = false; dragCtl = -1;

    if (L->wide) {
        if (L->tabPalco.contains(p))   { page = 0; return; }
        if (L->tabAjustes.contains(p)) { page = 1; return; }
    }
    if (!L->wide || page == 0) {
        if (L->prev().contains(p)) { pressTarget = mtAnterior; pressT = now; return; }
        if (L->name().contains(p)) { startNameEdit(); return; }
        if (L->next().contains(p)) { pressTarget = mtProximo; pressT = now; return; }
        if (L->save().contains(p)) { proc.presetSave(proc.curPreset.load()); savedT = now; return; }
        if (L->eq.contains(p))     { pressTarget = mtEq; pressT = now; return; }
    }
    for (int k = 0; k < (int)L->ctls.size(); ++k) {
        const auto& c = L->ctls[(size_t)k];
        if (!visible(c)) continue;
        if (c.kind == 2) {
            if (std::abs(p.x - c.x) < 55 * c.ks && std::abs(p.y - c.y) < 14 * c.ks) {
                if (armErase) { proc.requestEraseCalibration(); armErase = false; }
                else { armErase = true; armT = now; }
                return;
            }
        } else if (p.getDistanceFrom({ c.x, c.y }) < 32 * c.ks) {
            if (c.kind == 1) {
                pressTarget = (c.param == pHarmonia) ? mtHarmonia : (c.param == pCalibrar) ? mtCalibrar : mtModo;
                pressT = now;
            } else {
                dragCtl = k; dragY0 = p.y; dragV0 = proc.getParam(c.param);
                proc.beginGesture(c.param);
            }
            return;
        }
    }
}

void TrompeteEditor::mouseDrag(const juce::MouseEvent& ev) {
    if (dragCtl < 0) return;
    const auto p = toLogical(ev.position);
    const auto& c = L->ctls[(size_t)dragCtl];
    float v = dragV0 + (dragY0 - p.y) * (c.mx - c.mn) / 160.0f;
    v = std::floor((v - c.mn) / c.step + 0.5f) * c.step + c.mn;
    v = juce::jlimit(c.mn, c.mx, v);
    if (std::abs(v - proc.getParam(c.param)) > 1e-4f) proc.setParam(c.param, v);
}

void TrompeteEditor::mouseUp(const juce::MouseEvent&) {
    if (dragCtl >= 0) { proc.endGesture(L->ctls[(size_t)dragCtl].param); dragCtl = -1; }
    if (pressTarget >= 0 && !pressConsumed) {
        switch (pressTarget) {
            case mtAnterior: proc.presetStep(-1, false); break;
            case mtProximo:  proc.presetStep(1, false); break;
            case mtHarmonia: proc.setParam(pHarmonia, proc.getParam(pHarmonia) > 0.5f ? 0.0f : 1.0f); break;
            case mtCalibrar: proc.setParam(pCalibrar, proc.getParam(pCalibrar) > 0.5f ? 0.0f : 1.0f); break;
            case mtModo:     proc.setParam(pModo, (float)(((int)proc.getParam(pModo) + 1) % 3)); break;
            case mtEq:       proc.setParam(pEq, (float)(((int)proc.getParam(pEq) + 1) % kNumEq)); break;
            default: break;
        }
    }
    pressTarget = -1;
}

void TrompeteEditor::mouseWheelMove(const juce::MouseEvent& ev, const juce::MouseWheelDetails& wd) {
    const auto p = toLogical(ev.position);
    for (const auto& c : L->ctls) {
        if (c.kind == 0 && visible(c) && p.getDistanceFrom({ c.x, c.y }) < 32 * c.ks) {
            const float v = juce::jlimit(c.mn, c.mx, proc.getParam(c.param) + (wd.deltaY > 0 ? c.step : -c.step));
            proc.setParam(c.param, v);
            return;
        }
    }
}

void TrompeteEditor::startNameEdit() {
    nameEditor.setText(proc.presets[proc.curPreset.load()].name, false);
    nameEditor.setVisible(true);
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
}

void TrompeteEditor::commitName() {
    if (!nameEditor.isVisible()) return;
    proc.presets[proc.curPreset.load()].name = nameEditor.getText().substring(0, 28);
    nameEditor.setVisible(false);
}
