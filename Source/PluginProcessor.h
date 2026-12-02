#pragma once
#include <JuceHeader.h>
#include "TrompeteDsp.h"

// Alvos do MIDI Learn (botoes do Chocolate)
enum MidiTarget { mtHarmonia = 0, mtProximo, mtAnterior, mtCalibrar, mtModo, mtEq, kNumMidiTargets };

struct Preset {
    bool valid = false;
    juce::String name;
    float v[tfx::kNumParams] = {};
};

class TrompeteProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    static constexpr int kNumPresets = 16;

    TrompeteProcessor();
    ~TrompeteProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Trompete FX"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- usados pela tela ----
    juce::AudioProcessorValueTreeState apvts;
    tfx::Engine& engine() { return *eng; }
    float getParam(int i) const;                 // valor em unidades do slider
    void setParam(int i, float v);               // notifica o host
    void beginGesture(int i);
    void endGesture(int i);
    juce::RangedAudioParameter* param(int i) const { return params[i]; }

    Preset presets[kNumPresets];
    std::atomic<int> curPreset { 0 };
    void presetSave(int i);
    void presetLoad(int i);
    void presetStep(int dir, bool skipEmpty = true);  // tela: passa pelas vazias; Chocolate: pula
    bool presetModified() const;

    void requestEraseCalibration() { eraseFlag = true; }

    // MIDI learn
    std::atomic<int> learnTarget { -1 };
    std::atomic<int> lastLearned { -1 };
    std::atomic<int> midiMap[kNumMidiTargets];  // 0 = nenhum; (tipo<<16)|(canal<<8)|numero
    std::atomic<int> midiActivity { 0 };
    std::atomic<int> numInputs { 0 }, activeInput { 0 };   // diagnostico da entrada
    static juce::String describeMidi(int code);

private:
    void timerCallback() override;
    void factoryPresets();
    void loadSamples();

    std::unique_ptr<tfx::Engine> eng;
    std::vector<float> sampleData;
    juce::RangedAudioParameter* params[tfx::kNumParams] = {};
    juce::RangedAudioParameter* presetParam = nullptr;
    juce::RangedAudioParameter* nextParam = nullptr;
    juce::RangedAudioParameter* prevParam = nullptr;
    float lastP[tfx::kNumParams] = {};
    float lastPreset = -1, lastNext = -1, lastPrev = -1;
    std::atomic<bool> eraseFlag { false };
    std::atomic<int> pendingActions { 0 };   // bits: 1<<MidiTarget
    std::atomic<int> pendingLoad { -1 };
    double lastHigh[kNumMidiTargets] = {};
    int64_t samplePos = 0;
    float inEnergy[2] = {};
    std::vector<float> monoBuf;
    juce::AudioBuffer<float> outBuf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrompeteProcessor)
};
