#pragma once
#include "../../Stage.h"
#include "Tuner.h"

// Layer 1: input gain + tuner tap.
class InputStage : public Stage
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec) override
    {
        gain.reset (spec.sampleRate, 0.02);
        gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainDb));
    }

    void setGainDb (float db)
    {
        gainDb = db;
        gain.setTargetValue (juce::Decibels::decibelsToGain (db));
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int n = buffer.getNumSamples();
        const int ch = buffer.getNumChannels();

        // ίδιο smoothed gain σε όλα τα κανάλια
        for (int i = 0; i < n; ++i)
        {
            const float g = gain.getNextValue();
            for (int c = 0; c < ch; ++c)
                buffer.getWritePointer (c)[i] *= g;
        }

        tuner.push (buffer.getReadPointer (0), n);
    }

    Tuner tuner;

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gain { 1.0f };
    float gainDb = 0.0f;
};
