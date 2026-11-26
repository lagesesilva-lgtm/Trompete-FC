#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Tela de pedal: desenhada numa area logica de 860x560 e ampliada/reduzida para caber na tela.
class TrompeteEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TrompeteEditor(TrompeteProcessor&);
    ~TrompeteEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    struct Ctl { int param; float x, y; int kind; float mn, mx, step; const char* label; };

private:
    void timerCallback() override;
    juce::Point<float> toLogical(juce::Point<float> p) const;
    juce::String valueText(int param, float v) const;
    void drawKnob(juce::Graphics&, float cx, float cy, float t, bool active);
    void drawFoot(juce::Graphics&, float cx, float cy, bool on, juce::Colour led);
    void text(juce::Graphics&, const juce::String&, float x, float y, float size, bool bold, bool centred, float w = 0);
    void startNameEdit();
    void commitName();
    bool isStandalone() const;

    TrompeteProcessor& proc;
    float scale = 1, offX = 0, offY = 0;

    int dragCtl = -1; float dragY0 = 0, dragV0 = 0;
    // toque longo = MIDI learn
    int pressTarget = -1; double pressT = 0; bool pressConsumed = false;
    bool armErase = false; double armT = 0;
    double savedT = -10, learnedT = -10; int learnedWhich = -1;
    juce::TextEditor nameEditor;
    juce::TextButton btButton { "BT MIDI" };
    int lastActivity = 0; double activityT = -10;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrompeteEditor)
};
