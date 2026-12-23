#pragma once
#include "../../Stage.h"
#include <array>
#include <cmath>

// Layer 2: Noise suppressor (ένα knob: Threshold)
class GateStage : public Stage
{
public:
    explicit GateStage (APVTS& a)
    {
        thr = a.getRawParameterValue ("gateThresh");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        const double sr = s.sampleRate;

        envCoeff     = timeCoeff (kDetectorMs, sr);
        attackCoeff  = timeCoeff (kAttackMs,  sr);
        releaseCoeff = timeCoeff (kReleaseMs, sr);
        holdSamples  = (int) (sr * kHoldMs / 1000.0);
        hpCoeff      = (float) std::exp (-juce::MathConstants<double>::twoPi * kDetectorHpHz / sr);
        floorGain    = juce::Decibels::decibelsToGain (kRangeDb, -120.0f);

        hpIn.fill (0.0f);
        hpOut.fill (0.0f);
        env = 0.0f;
        gain = floorGain;
        holdLeft = 0;
        isOpen = false;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const float openDb    = thr->load();
        const float openLevel  = juce::Decibels::decibelsToGain (openDb, -120.0f);
        const float closeLevel = juce::Decibels::decibelsToGain (openDb - kHysteresisDb, -120.0f);

        const int numCh = juce::jmin (buf.getNumChannels(), (int) hpIn.size());
        auto* const* data = buf.getArrayOfWritePointers();

        for (int n = 0; n < buf.getNumSamples(); ++n)
        {
            // Ανίχνευση: high-pass μόνο στο σήμα μέτρησης, κοινή για L/R
            float peak = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float x = data[ch][n];
                hpOut[ch] = hpCoeff * (hpOut[ch] + x - hpIn[ch]);
                hpIn[ch] = x;
                peak = juce::jmax (peak, std::abs (hpOut[ch]));
            }

            env = juce::jmax (peak, env * envCoeff);

            // Hysteresis + hold
            if (env >= openLevel || (isOpen && env >= closeLevel))
            {
                isOpen = true;
                holdLeft = holdSamples;
            }
            else if (holdLeft > 0)
                --holdLeft;
            else
                isOpen = false;

            // Ομαλό άνοιγμα και κλείσιμο
            const float target = isOpen ? 1.0f : floorGain;
            const float c = target > gain ? attackCoeff : releaseCoeff;
            gain = target + c * (gain - target);

            for (int ch = 0; ch < numCh; ++ch)
                data[ch][n] *= gain;
        }
    }

private:
    // Ρυθμίσεις που πειράζεις από τον κώδικα
    static constexpr float  kAttackMs     = 2.0f;    // πόσο γρήγορα ανοίγει
    static constexpr float  kHoldMs       = 10.0f;   // αναμονή πριν αρχίσει να κλείνει
    static constexpr float  kReleaseMs    = 100.0f;  // πόσο ομαλά κλείνει
    static constexpr float  kHysteresisDb = 5.0f;    // κλείνει τόσα dB κάτω από το threshold
    static constexpr float  kRangeDb      = -80.0f;  // εξασθένηση όταν είναι κλειστό
    static constexpr float  kDetectorMs   = 10.0f;   // πτώση του envelope
    static constexpr double kDetectorHpHz = 50.0;    // ο ανιχνευτής αγνοεί εν μέρει το hum

    static float timeCoeff (float ms, double sr)
    {
        return (float) std::exp (-1.0 / (sr * ms / 1000.0));
    }

    std::atomic<float>* thr;
    std::array<float, 2> hpIn {}, hpOut {};
    float envCoeff = 0.0f, attackCoeff = 0.0f, releaseCoeff = 0.0f, hpCoeff = 0.0f;
    float env = 0.0f, gain = 0.0f, floorGain = 0.0f;
    int holdSamples = 0, holdLeft = 0;
    bool isOpen = false;
};

// OLD GATE
// class GateStage : public Stage
// {
// public:
//     explicit GateStage (APVTS& a)
//     {
//         thr = a.getRawParameterValue ("gateThresh");
//         gate.setRatio (kRatio);
//     }

//     void prepare (const juce::dsp::ProcessSpec& s) override
//     {
//         gate.prepare (s);
//         gate.setAttack (kAttackMs);
//         gate.setRelease (kReleaseMs);
//         gate.reset();
//     }

//     void process (juce::AudioBuffer<float>& buf) override
//     {
//         gate.setThreshold (thr->load());
//         juce::dsp::AudioBlock<float> block (buf);
//         juce::dsp::ProcessContextReplacing<float> ctx (block);
//         gate.process (ctx);
//     }

// private:
//     // Ρυθμίσεις που πειράζεις από τον κώδικα
//     static constexpr float kAttackMs  = 0.5f;    // πόσο γρήγορα ανοίγει
//     static constexpr float kReleaseMs = 140.0f;  // πόσο γρήγορα κλείνει
//     static constexpr float kRatio     = 14.0f;   // πόσο έντονα κόβει

//     juce::dsp::NoiseGate<float> gate;
//     std::atomic<float>* thr;
// };