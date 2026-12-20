#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "InputStage.h"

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
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    InputStage& getInput() { return input; }
    double getSampleRate_() const { return currentSampleRate; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Slot
    {
        std::unique_ptr<Stage> stage;
        std::atomic<float>* bypass = nullptr;
    };

    InputStage input;
    std::atomic<float>* bypassInput = nullptr;
    std::atomic<float>* inputGainParam = nullptr;
    std::vector<Slot> slots;   // gate, preFx, amp, cab, postFx, output
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainProcessor)
};
