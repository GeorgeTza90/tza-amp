#pragma once
#include "Stage.h"
#include "Dsp.h"

// Cabinet 4x12 με δύο "μικρόφωνα" (A: δυναμικό, B: ribbon) που πανάρονται αριστερά/δεξιά.
// Κάθε μικρόφωνο μπορεί να αντικατασταθεί από δικό σου IR. Είσοδος mono -> έξοδος stereo.
class CabStage : public Stage
{
public:
    explicit CabStage (APVTS& a)
    {
        posA = a.getRawParameterValue ("micAPos"); lvA = a.getRawParameterValue ("micALevel"); panA = a.getRawParameterValue ("micAPan");
        posB = a.getRawParameterValue ("micBPos"); lvB = a.getRawParameterValue ("micBLevel"); panB = a.getRawParameterValue ("micBPan");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        juce::dsp::ProcessSpec mono { s.sampleRate, s.maximumBlockSize, 1 };
        convA.prepare (mono); convB.prepare (mono);
        wa.setSize (1, (int) s.maximumBlockSize);
        wb.setSize (1, (int) s.maximumBlockSize);
        micA.reset(); micB.reset();
    }

    void load (int slot, const juce::File& f)
    {
        auto& c = slot == 0 ? convA : convB;
        c.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::yes,
                               0, juce::dsp::Convolution::Normalise::yes);
        (slot == 0 ? activeA : activeB).store (true);
    }
    void clear (int slot) { (slot == 0 ? activeA : activeB).store (false); }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = buf.getNumChannels();
        const bool a = activeA.load() && convA.getCurrentIRSize() > 0;
        const bool b = activeB.load() && convB.getCurrentIRSize() > 0;
        micA.setup (sr, posA->load(), false);
        micB.setup (sr, posB->load(), true);

        const float* in = buf.getReadPointer (0);
        float* w1 = wa.getWritePointer (0);
        float* w2 = wb.getWritePointer (0);

        if (a) runConv (convA, wa, in, n); else for (int i = 0; i < n; ++i) w1[i] = micA.process (in[i]);
        if (b) runConv (convB, wb, in, n); else for (int i = 0; i < n; ++i) w2[i] = micB.process (in[i]);

        const float gA = dsp_util::dbToLin (lvA->load()), gB = dsp_util::dbToLin (lvB->load());
        const float angA = (juce::jlimit (-1.0f, 1.0f, panA->load()) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float angB = (juce::jlimit (-1.0f, 1.0f, panB->load()) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float aL = gA * std::cos (angA), aR = gA * std::sin (angA);
        const float bL = gB * std::cos (angB), bR = gB * std::sin (angB);

        float* L = buf.getWritePointer (0);
        float* R = nch > 1 ? buf.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            const float l = w1[i] * aL + w2[i] * bL;
            const float r = w1[i] * aR + w2[i] * bR;
            if (R) { L[i] = l; R[i] = r; }
            else   L[i] = (l + r) * 0.7071f;
        }
    }

private:
    struct Mic
    {
        Biquad hp, low, pres, lp1, lp2;
        float lastPos = -1.0f;
        void reset() { hp.reset(); low.reset(); pres.reset(); lp1.reset(); lp2.reset(); lastPos = -1.0f; }
        void setup (double sr, float pos, bool ribbon)
        {
            if (pos == lastPos) return;
            lastPos = pos;
            const double t = pos / 10.0;
            if (! ribbon)
            {
                hp.highpass (sr, 80.0); low.peak (sr, 110.0, 1.2, 3.0);
                pres.peak (sr, 3500.0, 1.0, 5.0 * (1.0 - 0.7 * t));
                lp1.lowpass (sr, 7000.0 * (1.0 - 0.45 * t)); lp2.lowpass (sr, 7500.0 * (1.0 - 0.45 * t));
            }
            else
            {
                hp.highpass (sr, 70.0); low.peak (sr, 140.0, 1.0, 4.0);
                pres.peak (sr, 2500.0, 0.9, -2.0);
                lp1.lowpass (sr, 4600.0 * (1.0 - 0.35 * t)); lp2.lowpass (sr, 5200.0 * (1.0 - 0.35 * t));
            }
        }
        float process (float x)
        {
            x = hp.process (x, 0); x = low.process (x, 0); x = pres.process (x, 0);
            return lp2.process (lp1.process (x, 0), 0);
        }
    };

    static void runConv (juce::dsp::Convolution& conv, juce::AudioBuffer<float>& w, const float* in, int n)
    {
        w.copyFrom (0, 0, in, n);
        juce::dsp::AudioBlock<float> blk (w.getArrayOfWritePointers(), 1, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        conv.process (ctx);
    }

    double sr = 44100.0;
    juce::dsp::Convolution convA, convB;
    juce::AudioBuffer<float> wa, wb;
    Mic micA, micB;
    std::atomic<bool> activeA { false }, activeB { false };
    std::atomic<float> *posA, *lvA, *panA, *posB, *lvB, *panB;
};
