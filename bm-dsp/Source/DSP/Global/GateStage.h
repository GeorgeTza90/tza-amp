#pragma once
#include "../../Stage.h"   

// Layer 2: Noise gate (ένα knob: Threshold)
class GateStage : public Stage
{
public:
    explicit GateStage (APVTS& a)
    {
        thr = a.getRawParameterValue ("gateThresh");
        gate.setRatio (kRatio);
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        gate.prepare (s);
        gate.setAttack (kAttackMs);
        gate.setRelease (kReleaseMs);
        gate.reset();
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        gate.setThreshold (thr->load());
        juce::dsp::AudioBlock<float> block (buf);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        gate.process (ctx);
    }

private:
    // Ρυθμίσεις που πειράζεις από τον κώδικα
    static constexpr float kAttackMs  = 0.5f;    // πόσο γρήγορα ανοίγει
    static constexpr float kReleaseMs = 140.0f;  // πόσο γρήγορα κλείνει
    static constexpr float kRatio     = 14.0f;   // πόσο έντονα κόβει

    juce::dsp::NoiseGate<float> gate;
    std::atomic<float>* thr;
};