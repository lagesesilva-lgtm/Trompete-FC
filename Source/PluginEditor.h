#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Tela de pedal. Dois layouts:
//  - classico (860x560, uma pagina): PC, iPad, janelas "quadradas";
//  - largo (960x430, paginas PALCO e AJUSTES): iPhone deitado.
class TrompeteEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::Value::Listener {
public:
    explicit TrompeteEditor(TrompeteProcessor&);
    ~TrompeteEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    // tipo: 0 knob, 1 chave de pe, 2 botao. page: -1 = sempre, 0 = PALCO, 1 = AJUSTES. ks = tamanho
    struct Ctl { int param; float x, y; int kind; float mn, mx, step; const char* label; int page; float ks; };

    struct Layout {
        float W, H;
        bool wide;
        std::vector<Ctl> ctls;
        juce::Rectangle<float> visor, bt, eq, tabPalco, tabAjustes;
        float presetX, presetY, presetH, nameW;
        float labelSize;
        // barra de presets
        juce::Rectangle<float> prev() const  { return { presetX, presetY, aw(), presetH }; }
        juce::Rectangle<float> name() const  { return { presetX + aw() + 4, presetY, nameW, presetH }; }
        juce::Rectangle<float> next() const  { return { name().getRight() + 4, presetY, aw(), presetH }; }
        juce::Rectangle<float> save() const  { return { next().getRight() + 8, presetY, aw() * 3, presetH }; }
        float aw() const { return 32.0f * presetH / 24.0f; }
    };

private:
    void timerCallback() override;
    void valueChanged(juce::Value&) override;
    juce::Point<float> toLogical(juce::Point<float> p) const;
    juce::String valueText(int param, float v) const;
    void drawKnob(juce::Graphics&, float cx, float cy, float t, bool active, float ks);
    void drawFoot(juce::Graphics&, float cx, float cy, bool on, juce::Colour led, float ks);
    void drawVisor(juce::Graphics&);
    void text(juce::Graphics&, const juce::String&, float x, float y, float size, bool bold, bool centred, float w = 0);
    void button(juce::Graphics&, juce::Rectangle<float>, juce::Colour, const juce::String&, float size);
    bool visible(const Ctl& c) const { return c.page < 0 || c.page == page; }
    void startNameEdit();
    void commitName();
    bool isStandalone() const;

    TrompeteProcessor& proc;
    const Layout* L = nullptr;
    int page = 0;
    float scale = 1, offX = 0, offY = 0;

    int dragCtl = -1; float dragY0 = 0, dragV0 = 0;
    // toque longo = MIDI learn
    int pressTarget = -1; double pressT = 0; bool pressConsumed = false;
    bool armErase = false; double armT = 0;
    double savedT = -10, learnedT = -10; int learnedWhich = -1;
    juce::TextEditor nameEditor;
    juce::TextButton btButton { "BT MIDI" };
    bool showBt = false;
    int lastActivity = 0; double activityT = -10;
    juce::Value muteValue;   // entrada silenciada do app (iPhone)
    double lastSaveCheck = 0, lastInputCheck = 0;
    juce::String inputInfo, lastInputFix;
    juce::MemoryBlock lastSavedState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrompeteEditor)
};
