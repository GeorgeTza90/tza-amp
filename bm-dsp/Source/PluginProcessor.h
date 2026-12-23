#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/Global/InputStage.h"
#include "CabStage.h"
#include "DSP/Global/Doubler.h"

class GuitarChainProcessor : public juce::AudioProcessor
{
public:
    GuitarChainProcessor();
    ~GuitarChainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GuitarChain"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Cabinet IR
    void loadIR (int slot, const juce::File& file);
    void clearIR (int slot);
    juce::String getIRName (int slot) const;

    // Presets (αρχεία στο Documents/GuitarChain/Presets)
    juce::StringArray getPresetNames() const;
    juce::String getCurrentPresetName() const;
    bool savePreset (const juce::String& name);
    bool loadPreset (const juce::String& name);
    bool deletePreset (const juce::String& name);

    // Meters / tuner / metronome (διαβάζονται από το GUI)
    float takeInPeak()  { return inPeak.exchange (0.0f); }
    float takeOutPeak() { return outPeak.exchange (0.0f); }
    void setTunerMute (bool m) { tunerMuted.store (m); }
    void setMetronome (bool on) { metroOn.store (on); }

    APVTS apvts;
    InputStage& getInput() { return input; }
    double getCurrentSampleRate() const { return currentSampleRate; }

private:
    static APVTS::ParameterLayout createLayout();
    void restoreIRs();
    juce::File getPresetDir() const;
    static void keepMax (std::atomic<float>& a, float v) { if (v > a.load()) a.store (v); }

    struct Slot
    {
        std::unique_ptr<Stage> stage;
        std::atomic<float>* enable = nullptr;   // nullptr = πάντα ενεργό
        bool mono = false;                      // true = δουλεύει στο mono κομμάτι (κανάλι 0)
    };

    InputStage input;
    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* metroBpm = nullptr;
    std::vector<Slot> slots;   // gate, preFx, amp (mono) | cab, postFx, output (stereo)
    CabStage* cab = nullptr;
    Doubler doubler;
    std::atomic<float>* dblOn = nullptr;
    std::atomic<float>* dblSpread = nullptr;
    double currentSampleRate = 44100.0;

    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<bool> tunerMuted { false }, metroOn { false };
    double metroCounter = 0.0, clickPhase = 0.0;
    float clickEnv = 0.0f;
    int metroBeat = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainProcessor)
};