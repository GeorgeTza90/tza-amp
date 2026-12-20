#pragma once
#include "Stage.h"
#include "Dsp.h"

// Layer 5: Cabinet. Δύο IR slots (A/B) που μιξάρονται. Χωρίς IR, χρησιμοποιείται ενσωματωμένο cab.
class CabStage : public Stage
{
public:
    explicit CabStage (APVTS& a)
    {
        lvA = a.getRawParameterValue ("cabLevelA");
        lvB = a.getRawParameterValue ("cabLevelB");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        convA.prepare (s); convB.prepare (s);
        wa.setSize ((int) s.numChannels, (int) s.maximumBlockSize);
        wb.setSize ((int) s.numChannels, (int) s.maximumBlockSize);
        hp.highpass (sr, 85.0, 0.8);
        low.peak (sr, 110.0, 1.2, 3.0);
        mids.peak (sr, 2800.0, 0.9, 4.0);
        lp1.lowpass (sr, 4800.0); lp2.lowpass (sr, 6000.0);
        hp.reset(); low.reset(); mids.reset(); lp1.reset(); lp2.reset();
    }

    void load (int slot, const juce::File& f)
    {
        auto& c = slot == 0 ? convA : convB;
        c.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::yes,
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

        if (! a && ! b)
        {
            const float g = dsp_util::dbToLin (lvA->load());
            for (int c = 0; c < juce::jmin (2, nch); ++c)
            {
                float* d = buf.getWritePointer (c);
                for (int i = 0; i < n; ++i)
                {
                    float x = hp.process (d[i], c);
                    x = low.process (x, c); x = mids.process (x, c);
                    x = lp2.process (lp1.process (x, c), c);
                    d[i] = x * g;
                }
            }
            return;
        }

        if (a) runConv (convA, wa, buf, n, nch);
        if (b) runConv (convB, wb, buf, n, nch);

        buf.clear();
        for (int c = 0; c < nch; ++c)
        {
            if (a) buf.addFrom (c, 0, wa, c, 0, n, dsp_util::dbToLin (lvA->load()));
            if (b) buf.addFrom (c, 0, wb, c, 0, n, dsp_util::dbToLin (lvB->load()));
        }
    }

private:
    static void runConv (juce::dsp::Convolution& conv, juce::AudioBuffer<float>& w,
                         const juce::AudioBuffer<float>& in, int n, int nch)
    {
        for (int c = 0; c < nch; ++c) w.copyFrom (c, 0, in, c, 0, n);
        juce::dsp::AudioBlock<float> blk (w.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        conv.process (ctx);
    }

    double sr = 44100.0;
    juce::dsp::Convolution convA, convB;
    juce::AudioBuffer<float> wa, wb;
    Biquad hp, low, mids, lp1, lp2;
    std::atomic<bool> activeA { false }, activeB { false };
    std::atomic<float> *lvA, *lvB;
};
