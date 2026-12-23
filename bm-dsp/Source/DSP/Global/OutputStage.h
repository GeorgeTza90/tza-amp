#pragma once
#include "../../Stage.h"
#include "../../Dsp.h"

// Layer 7: Output gain + limiter
class OutputStage : public Stage
{
public:
    explicit OutputStage (APVTS& a)
    {
        gainP = a.getRawParameterValue ("outGain");
        limOn = a.getRawParameterValue ("outLimiter");
        limiter.setThreshold (-0.5f);
        limiter.setRelease (60.0f);
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        gain.reset (s.sampleRate, 0.02);
        gain.setCurrentAndTargetValue (dsp_util::dbToLin (gainP->load()));
        limiter.prepare (s); limiter.reset();
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        gain.setTargetValue (dsp_util::dbToLin (gainP->load()));
        for (int i = 0; i < n; ++i)
        {
            const float g = gain.getNextValue();
            for (int c = 0; c < buf.getNumChannels(); ++c) buf.getWritePointer (c)[i] *= g;
        }
        if (limOn->load() > 0.5f)
        {
            juce::dsp::AudioBlock<float> block (buf);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            limiter.process (ctx);
        }
    }

private:
    juce::SmoothedValue<float> gain;
    juce::dsp::Limiter<float> limiter;
    std::atomic<float> *gainP, *limOn;
};
