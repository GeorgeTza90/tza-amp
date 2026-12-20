#pragma once
#include "Stage.h"

// Layer 2: Noise gate
class GateStage : public Stage
{
public:
    explicit GateStage (APVTS& a)
    {
        thr = a.getRawParameterValue ("gateThresh");
        atk = a.getRawParameterValue ("gateAttack");
        rel = a.getRawParameterValue ("gateRelease");
        gate.setRatio (10.0f);
    }

    void prepare (const juce::dsp::ProcessSpec& s) override { gate.prepare (s); gate.reset(); }

    void process (juce::AudioBuffer<float>& buf) override
    {
        gate.setThreshold (thr->load());
        gate.setAttack (atk->load());
        gate.setRelease (rel->load());
        juce::dsp::AudioBlock<float> block (buf);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        gate.process (ctx);
    }

private:
    juce::dsp::NoiseGate<float> gate;
    std::atomic<float>*thr, *atk, *rel;
};
