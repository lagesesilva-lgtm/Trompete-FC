#include "PluginEditor.h"

using namespace tfx;
static juce::String U8(const char* s) { return juce::String::fromUTF8(s); }
static juce::Colour C(float r, float g, float b, float a = 1) { return juce::Colour::fromFloatRGBA(r, g, b, a); }

static constexpr float W = 860, H = 560;
static constexpr double kLongPress = 0.7;

// tipo: 0 knob, 1 chave de pe, 2 botao
static const TrompeteEditor::Ctl kCtls[] = {
    // linha 1: harmonia
    { pTom,      120, 250, 0, 0, 12, 1,  "TOM" },        { pEscala,   216, 250, 0, 0, 2, 1,   "ESCALA" },
    { pVoz1,     312, 250, 0, 0, 10, 1,  "VOZ 1" },      { pVoz2,     408, 250, 0, 0, 10, 1,  "VOZ 2" },
    { pTimbre1,  504, 250, 0, 0, 6, 1,   "TIMBRE 1" },   { pTimbre2,  600, 250, 0, 0, 6, 1,   "TIMBRE 2" },
    { pDinamica, 696, 250, 0, 0, 2, 1,   "DINÂMICA" },   { pNotacao,  792, 250, 0, 0, 1, 1,   "NOTAÇÃO" },
    // linha 2: mixagem
    { pVol1,     120, 345, 0, -30, 6, 0.5f, "VOL VOZ 1" }, { pVol2,   216, 345, 0, -30, 6, 0.5f, "VOL VOZ 2" },
    { pOriginal, 312, 345, 0, -30, 6, 0.5f, "ORIGINAL" },  { pSaida,  408, 345, 0, -24, 6, 0.5f, "SAÍDA" },
    { pPan1,     504, 345, 0, -100, 100, 5, "PAN VOZ 1" }, { pPan2,   600, 345, 0, -100, 100, 5, "PAN VOZ 2" },
    { pAtraso,   696, 345, 0, 0, 50, 1,  "ATRASO" },     { pDesafinar, 792, 345, 0, 0, 25, 1, "DESAFINAR" },
    // linha 3: afinacao
    { pCorrecao, 120, 440, 0, 0, 100, 5, "CORREÇÃO" },   { pAutoAfin, 216, 440, 0, 0, 100, 5, "AUTO-AFIN." },
    { pVelocidade, 312, 440, 0, 5, 300, 5, "VELOCIDADE" }, { pGate,   408, 440, 0, -80, -20, 1, "GATE" },
    { pJanela,   504, 440, 0, 10, 60, 1, "JANELA" },
    // chaves de pe e botao
    { pHarmonia, 590, 470, 1, 0, 1, 1, "HARMONIA" },     { pCalibrar, 680, 470, 1, 0, 1, 1, "CALIBRAR" },
    { pModo,     770, 470, 1, 0, 2, 1, "MODO" },         { pApagar,   700, 530, 2, 0, 1, 1, "APAGAR CAL." },
};
static constexpr int kNumCtls = (int)(sizeof(kCtls) / sizeof(kCtls[0]));

static const char* kTargetName[kNumMidiTargets] = { "Harmonia", "Próximo preset", "Preset anterior", "Calibrar", "Modo", "Equalização" };
static const char* kNoteNames[12] = { "Dó", "Dó#", "Ré", "Mib", "Mi", "Fá", "Fá#", "Sol", "Lab", "Lá", "Sib", "Si" };

TrompeteEditor::TrompeteEditor(TrompeteProcessor& p) : AudioProcessorEditor(&p), proc(p) {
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
        btButton.onClick = [] { juce::BluetoothMidiDevicePairingDialogue::open(); };
        btButton.setColour(juce::TextButton::buttonColourId, C(0.25f, 0.25f, 0.28f));
        addAndMakeVisible(btButton);
    }
   #endif

    setSize(860, 560);
    startTimerHz(30);
}

TrompeteEditor::~TrompeteEditor() { stopTimer(); }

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
    scale = juce::jmax(0.2f, juce::jmin(area.getWidth() / W, area.getHeight() / H));
    offX = std::floor(area.getX() + (area.getWidth() - W * scale) / 2);
    offY = std::floor(area.getY() + (area.getHeight() - H * scale) / 2);
    auto map = [this](float x, float y, float w, float h) {
        return juce::Rectangle<float>(offX + x * scale, offY + y * scale, w * scale, h * scale).toNearestInt();
    };
    btButton.setBounds(map(735, 20, 95, 28));
    nameEditor.setBounds(map(66, 514, 264, 24));
    nameEditor.setFont(juce::Font(juce::FontOptions(14.0f * scale)));
}

juce::Point<float> TrompeteEditor::toLogical(juce::Point<float> p) const {
    return { (p.x - offX) / scale, (p.y - offY) / scale };
}

void TrompeteEditor::timerCallback() {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    // toque longo -> MIDI learn
    if (pressTarget >= 0 && !pressConsumed && now - pressT > kLongPress) {
        proc.learnTarget = pressTarget;
        pressConsumed = true;
    }
    const int ll = proc.lastLearned.exchange(-1);
    if (ll >= 0) { learnedWhich = ll; learnedT = now; }
    const int act = proc.midiActivity.load();
    if (act != lastActivity) { lastActivity = act; activityT = now; }
    if (armErase && now - armT > 3) armErase = false;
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

static void circle(juce::Graphics& g, float x, float y, float r) { g.fillEllipse(x - r, y - r, 2 * r, 2 * r); }

void TrompeteEditor::drawKnob(juce::Graphics& g, float cx, float cy, float t, bool active) {
    const float pi = juce::MathConstants<float>::pi;
    g.setColour(C(0.05f, 0.05f, 0.06f)); circle(g, cx, cy + 2, 26);
    g.setColour(C(0.55f, 0.56f, 0.6f));  circle(g, cx, cy, 25);
    g.setColour(C(0.16f, 0.16f, 0.18f)); circle(g, cx, cy, 21);
    for (int i = 0; i < 11; ++i) {
        const float a2 = (-135.0f + 27.0f * i) * pi / 180;
        g.setColour((i / 10.0f <= t + 0.001f) ? C(1, 0.72f, 0.2f) : C(0.3f, 0.3f, 0.32f));
        circle(g, cx + 32 * std::sin(a2), cy - 32 * std::cos(a2), 2.2f);
    }
    const float ang = (-135.0f + 270.0f * t) * pi / 180;
    g.setColour(active ? C(1, 0.85f, 0.4f) : C(0.95f, 0.95f, 0.95f));
    g.drawLine(cx + 4 * std::sin(ang), cy - 4 * std::cos(ang), cx + 18 * std::sin(ang), cy - 18 * std::cos(ang), 2.2f);
}

void TrompeteEditor::drawFoot(juce::Graphics& g, float cx, float cy, bool on, juce::Colour led) {
    g.setColour(on ? led : C(0.2f, 0.08f, 0.08f)); circle(g, cx, cy - 52, 7);
    if (on) { g.setColour(led.withAlpha(0.25f)); circle(g, cx, cy - 52, 12); }
    g.setColour(C(0.04f, 0.04f, 0.05f)); circle(g, cx, cy + 3, 27);
    g.setColour(C(0.7f, 0.71f, 0.74f));  circle(g, cx, cy, 26);
    g.setColour(C(0.45f, 0.46f, 0.5f));  circle(g, cx, cy, 19);
    g.setColour(C(0.82f, 0.83f, 0.86f)); circle(g, cx - 4, cy - 4, 8);
}

void TrompeteEditor::paint(juce::Graphics& g) {
    auto& e = proc.engine();
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const int mode = (int)proc.getParam(pModo);
    const int nota = e.notation();
    const double gate = std::pow(10.0, proc.getParam(pGate) / 20.0);
    const double curNote = e.curNote, cents = e.cents, level = e.level;
    const bool on = (level > gate && curNote >= 0);

    g.fillAll(C(0.1f, 0.1f, 0.11f));
    g.addTransform(juce::AffineTransform::scale(scale).translated(offX, offY));

    // corpo
    g.setColour(C(0.03f, 0.03f, 0.03f)); g.fillRoundedRectangle(12, 14, 836, 536, 18);
    g.setColour(C(0.42f, 0.06f, 0.07f)); g.fillRect(14.f, 14.f, 832.f, 532.f);
    g.setColour(C(0.55f, 0.09f, 0.1f));  g.fillRect(14.f, 14.f, 832.f, 40.f);
    g.setColour(C(0.8f, 0.62f, 0.25f));  g.fillRect(14.f, 54.f, 832.f, 3.f);
    g.setColour(C(0.95f, 0.8f, 0.45f));  text(g, "TROMPETE FX", 30, 20, 26, true, false);
    g.setColour(C(0.95f, 0.9f, 0.85f));  text(g, U8("correção + naipe diatônico + trombone, saxes e voz"), 235, 28, 14, false, false, 480);

    // visor
    g.setColour(C(0.02f, 0.06f, 0.03f)); g.fillRect(30.f, 70.f, 800.f, 120.f);
    const auto green = C(0.3f, 0.9f, 0.45f);
    g.setColour(green);
    static const char* modeTxt[3] = { "MODO: MICROFONE", "MODO: SILENT BRASS", "MODO: VOZ (CANTO)" };
    text(g, modeTxt[juce::jlimit(0, 2, mode)], 42, 78, 14, false, false, 260);
    text(g, e.tbLoaded ? "Amostras (trombone/saxes): OK" : U8("Amostras não encontradas"), 42, 98, 14, false, false, 260);
    text(g, U8("Confiança ") + juce::String((int)std::lround(e.conf * 100)) + "%   " + U8("Nível ")
            + juce::String((int)std::lround(20 * std::log10(std::max(level, 0.00001)))) + " dB", 42, 118, 14, false, false, 260);
    if (now - activityT < 0.3) { g.setColour(C(1, 0.8f, 0.3f)); circle(g, 300, 126, 4); }

    const int lt = proc.learnTarget.load();
    if (lt >= 0) {
        g.setColour(C(1, 0.8f, 0.3f));
        text(g, "MIDI LEARN: " + U8(kTargetName[lt]), 42, 140, 14, true, false, 260);
        text(g, U8("aperte o botão do Chocolate"), 42, 158, 12, false, false, 260);
    } else if (now - learnedT < 2.5 && learnedWhich >= 0) {
        g.setColour(C(1, 0.8f, 0.3f));
        text(g, U8(kTargetName[learnedWhich]) + ": " + TrompeteProcessor::describeMidi(proc.midiMap[learnedWhich].load()), 42, 140, 13, false, false, 270);
    } else if (proc.getParam(pCalibrar) > 0.5f) {
        g.setColour(C(1, 0.45f, 0.35f)); text(g, "CALIBRANDO: notas longas, uma por vez", 42, 140, 14, false, false, 270);
    }
    if (armErase) { g.setColour(C(1, 0.45f, 0.35f)); text(g, U8("Toque de novo para apagar a calibração"), 42, 160, 14, false, false, 280); }

    // nota grande
    g.setColour(green);
    juce::String ns = "--";
    if (on) {
        const int disp = (int)curNote + (nota == 0 ? 2 : 0);
        ns = U8(kNoteNames[disp % 12]) + juce::String(disp / 12 - 1);
    }
    text(g, ns, 430, 80, 44, true, true);
    // barra de afinacao
    g.setColour(C(0.1f, 0.25f, 0.12f)); g.fillRect(330.f, 150.f, 200.f, 10.f);
    g.setColour(green); g.fillRect(429.f, 146.f, 2.f, 18.f);
    if (on) {
        g.setColour(std::abs(cents) < 10 ? C(0.3f, 1, 0.45f) : C(1, 0.6f, 0.2f));
        g.fillRect(430.f + (float)juce::jlimit(-100.0, 100.0, cents * 2) - 4, 148.f, 8.f, 14.f);
        g.setColour(green); text(g, juce::String((int)std::lround(cents)) + " cents", 430, 168, 14, false, true);
    }
    // tabela de calibracao
    g.setColour(green); text(g, U8("Calibração (cents):"), 580, 76, 12, false, false);
    int col = 0, row = 0;
    for (int n = 40; n < 100 && row < 7; ++n) {
        const int k = mode * 128 + n;
        if (e.CNT[k] > 0) {
            const int disp = n + (nota == 0 ? 2 : 0);
            text(g, U8(kNoteNames[disp % 12]) + juce::String(disp / 12 - 1) + " " + juce::String((int)std::lround(e.CAL[k])),
                 580 + col * 82.f, 94 + row * 14.f, 12, false, false, 80);
            if (++col >= 3) { col = 0; ++row; }
        }
    }

    // titulos
    g.setColour(C(0.95f, 0.8f, 0.45f));
    text(g, "HARMONIA", 22, 243, 12, false, false); text(g, "MIXAGEM", 22, 338, 12, false, false);
    text(g, U8("AFINAÇÃO"), 22, 433, 12, false, false);
    g.setColour(C(0.8f, 0.62f, 0.25f)); g.fillRect(22.f, 292.f, 812.f, 1.f); g.fillRect(22.f, 387.f, 812.f, 1.f);

    // controles
    for (int k = 0; k < kNumCtls; ++k) {
        const auto& c = kCtls[k];
        const float v = proc.getParam(c.param);
        if (c.kind == 0) {
            drawKnob(g, c.x, c.y, (v - c.mn) / (c.mx - c.mn), dragCtl == k);
            g.setColour(C(0.95f, 0.9f, 0.85f)); text(g, U8(c.label), c.x, c.y - 44, 12, false, true);
            g.setColour(C(1, 0.85f, 0.5f));     text(g, valueText(c.param, v), c.x, c.y + 30, 12, false, true);
        } else if (c.kind == 1) {
            const bool learning = (lt == mtHarmonia && c.param == pHarmonia) || (lt == mtCalibrar && c.param == pCalibrar) || (lt == mtModo && c.param == pModo);
            if (c.param == pHarmonia) drawFoot(g, c.x, c.y, v > 0.5f, C(0.2f, 1, 0.3f));
            if (c.param == pCalibrar) drawFoot(g, c.x, c.y, v > 0.5f, C(1, 0.3f, 0.2f));
            if (c.param == pModo)     drawFoot(g, c.x, c.y, true, C(0.3f, 0.6f, 1));
            if (learning) { g.setColour(C(1, 0.8f, 0.3f)); g.drawEllipse(c.x - 31, c.y - 31, 62, 62, 2.5f); }
            g.setColour(C(0.95f, 0.9f, 0.85f));
            static const char* mt[3] = { "MICROFONE", "SILENT BRASS", "VOZ" };
            text(g, c.param == pModo ? juce::String(mt[juce::jlimit(0, 2, mode)]) : U8(c.label), c.x, c.y + 30, 12, false, true);
        } else {
            g.setColour(armErase ? C(0.8f, 0.25f, 0.2f) : C(0.25f, 0.25f, 0.28f));
            g.fillRect(c.x - 55, c.y - 12, 110.f, 24.f);
            g.setColour(C(0.95f, 0.9f, 0.85f)); text(g, U8(c.label), c.x, c.y - 7, 12, false, true);
        }
    }

    // barra de presets
    const int cp = proc.curPreset.load();
    const auto& pr = proc.presets[cp];
    g.setColour(lt == mtAnterior ? C(0.6f, 0.45f, 0.1f) : C(0.25f, 0.25f, 0.28f)); g.fillRect(30.f, 514.f, 32.f, 24.f);
    g.setColour(lt == mtProximo ? C(0.6f, 0.45f, 0.1f) : C(0.25f, 0.25f, 0.28f));  g.fillRect(334.f, 514.f, 32.f, 24.f);
    g.setColour(C(0.95f, 0.9f, 0.85f)); text(g, "<", 46, 518, 14, true, true); text(g, ">", 350, 518, 14, true, true);
    g.setColour(C(0.02f, 0.06f, 0.03f)); g.fillRect(66.f, 514.f, 264.f, 24.f);
    juce::String s = juce::String(cp + 1) + "  " + (pr.name.isNotEmpty() ? pr.name : (pr.valid ? juce::String("(sem nome)") : juce::String("(vazio)")));
    if (pr.valid && proc.presetModified()) s << " *";
    g.setColour(green); text(g, s, 74, 518, 14, false, false, 252);
    const bool saved = now - savedT < 1.5;
    g.setColour(saved ? C(0.2f, 0.6f, 0.25f) : C(0.55f, 0.12f, 0.12f)); g.fillRect(374.f, 514.f, 96.f, 24.f);
    g.setColour(juce::Colours::white); text(g, saved ? "GRAVADO!" : "GRAVAR", 422, 518, 14, true, true);
    // botao EQ
    const int eqi = juce::jlimit(0, kNumEq - 1, (int)proc.getParam(pEq));
    g.setColour(lt == mtEq ? C(0.6f, 0.45f, 0.1f) : (eqi > 0 ? C(0.15f, 0.3f, 0.45f) : C(0.25f, 0.25f, 0.28f)));
    g.fillRect(480.f, 514.f, 150.f, 24.f);
    g.setColour(juce::Colours::white); text(g, "EQ: " + U8(kEqNames[eqi]), 555, 518, 13, true, true);
    g.setColour(C(0.95f, 0.8f, 0.45f)); text(g, "PRESET", 30, 497, 12, false, false);
    g.setColour(C(0.75f, 0.7f, 0.65f));
    text(g, U8("segure um botão para ligar ao Chocolate (MIDI)"), 100, 497, 11, false, false, 380);
}

// ---------------- toque / mouse ----------------
void TrompeteEditor::mouseDown(const juce::MouseEvent& ev) {
    const auto p = toLogical(ev.position);
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (proc.learnTarget.load() >= 0) { proc.learnTarget = -1; pressTarget = -1; return; }   // toque cancela o learn
    if (nameEditor.isVisible()) commitName();
    pressTarget = -1; pressConsumed = false; dragCtl = -1;

    if (p.y > 512 && p.y < 540) {
        if (p.x > 30 && p.x < 62)   { pressTarget = mtAnterior; pressT = now; return; }
        if (p.x > 66 && p.x < 330)  { startNameEdit(); return; }
        if (p.x > 334 && p.x < 366) { pressTarget = mtProximo; pressT = now; return; }
        if (p.x > 374 && p.x < 470) { proc.presetSave(proc.curPreset.load()); savedT = now; return; }
        if (p.x > 480 && p.x < 630) { pressTarget = mtEq; pressT = now; return; }
    }
    for (int k = 0; k < kNumCtls; ++k) {
        const auto& c = kCtls[k];
        if (c.kind == 2) {
            if (std::abs(p.x - c.x) < 55 && std::abs(p.y - c.y) < 14) {
                if (armErase) { proc.requestEraseCalibration(); armErase = false; }
                else { armErase = true; armT = now; }
                return;
            }
        } else if (p.getDistanceFrom({ c.x, c.y }) < 30) {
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
    const auto& c = kCtls[dragCtl];
    float v = dragV0 + (dragY0 - p.y) * (c.mx - c.mn) / 160.0f;
    v = std::floor((v - c.mn) / c.step + 0.5f) * c.step + c.mn;
    v = juce::jlimit(c.mn, c.mx, v);
    if (std::abs(v - proc.getParam(c.param)) > 1e-4f) proc.setParam(c.param, v);
}

void TrompeteEditor::mouseUp(const juce::MouseEvent&) {
    if (dragCtl >= 0) { proc.endGesture(kCtls[dragCtl].param); dragCtl = -1; }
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
    for (int k = 0; k < kNumCtls; ++k) {
        const auto& c = kCtls[k];
        if (c.kind == 0 && p.getDistanceFrom({ c.x, c.y }) < 30) {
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
