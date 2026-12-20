#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "InputStage.h"
#include "CabStage.h"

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

    APVTS apvts;
    InputStage& getInput() { return input; }
    double getCurrentSampleRate() const { return currentSampleRate; }

private:
    static APVTS::ParameterLayout createLayout();
    void restoreIRs();

    struct Slot
    {
        std::unique_ptr<Stage> stage;
        std::atomic<float>* enable = nullptr;
    };

    InputStage input;
    std::atomic<float>* enInput = nullptr;
    std::atomic<float>* inputGainParam = nullptr;
    std::vector<Slot> slots;   // gate, preFx, amp, cab, postFx, output
    CabStage* cab = nullptr;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainProcessor)
};
