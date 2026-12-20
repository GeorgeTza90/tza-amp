#pragma once
#include "Stage.h"
#include "Dsp.h"

// Layer 6: Post-FX (EQ -> modulation -> delay -> reverb)
class PostFxStage : public Stage
{
public:
    explicit PostFxStage (APVTS& a)
    {
        eqOn = a.getRawParameterValue ("eqOn"); eqLow = a.getRawParameterValue ("eqLow");
        eqMid = a.getRawParameterValue ("eqMid"); eqHigh = a.getRawParameterValue ("eqHigh");
        modOn = a.getRawParameterValue ("modOn"); modType = a.getRawParameterValue ("modType");
        modRate = a.getRawParameterValue ("modRate"); modDepth = a.getRawParameterValue ("modDepth");
        modMix = a.getRawParameterValue ("modMix");
        delayOn = a.getRawParameterValue ("delayOn"); delayTime = a.getRawParameterValue ("delayTime");
        delayFb = a.getRawParameterValue ("delayFeedback"); delayMix = a.getRawParameterValue ("delayMix");
        revOn = a.getRawParameterValue ("reverbOn"); revSize = a.getRawParameterValue ("reverbSize");
        revDamp = a.getRawParameterValue ("reverbDamp"); revMix = a.getRawParameterValue ("reverbMix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        chorus.prepare (s); phaser.prepare (s); reverb.prepare (s);
        chorus.reset(); phaser.reset(); reverb.reset();
        delay.setMaximumDelayInSamples ((int) (sr * 2.0) + 8);
        delay.prepare (s); delay.reset();
        delaySm.reset (sr, 0.15);
        delaySm.setCurrentAndTargetValue ((float) (delayTime->load() * 0.001 * sr));
        fbLp.lowpass (sr, 4500.0); fbLp.reset();
        lowF.reset(); midF.reset(); highF.reset();
        lastLo = lastMi = lastHi = 1000.0f;
        wasDelayOn = false;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        juce::dsp::AudioBlock<float> block (buf);
        juce::dsp::ProcessContextReplacing<float> ctx (block);

        if (eqOn->load() > 0.5f)
        {
            const float lo = eqLow->load(), mi = eqMid->load(), hi = eqHigh->load();
            if (lo != lastLo) { lastLo = lo; lowF.lowShelf (sr, 100.0, lo); }
            if (mi != lastMi) { lastMi = mi; midF.peak (sr, 800.0, 0.9, mi); }
            if (hi != lastHi) { lastHi = hi; highF.highShelf (sr, 4000.0, hi); }
            for (int c = 0; c < nch; ++c)
            {
                float* d = buf.getWritePointer (c);
                lowF.processBlock (d, n, c); midF.processBlock (d, n, c); highF.processBlock (d, n, c);
            }
        }

        if (modOn->load() > 0.5f)
        {
            const int type = (int) modType->load();   // 0 chorus, 1 phaser, 2 flanger
            if (type == 1)
            {
                phaser.setRate (modRate->load()); phaser.setDepth (modDepth->load());
                phaser.setCentreFrequency (1000.0f); phaser.setFeedback (0.5f); phaser.setMix (modMix->load());
                phaser.process (ctx);
            }
            else
            {
                chorus.setRate (modRate->load()); chorus.setDepth (modDepth->load());
                chorus.setCentreDelay (type == 2 ? 2.0f : 18.0f);
                chorus.setFeedback (type == 2 ? 0.6f : 0.0f);
                chorus.setMix (modMix->load());
                chorus.process (ctx);
            }
        }

        const bool dOn = delayOn->load() > 0.5f;
        if (dOn && ! wasDelayOn) delay.reset();
        wasDelayOn = dOn;
        if (dOn)
        {
            delaySm.setTargetValue ((float) (delayTime->load() * 0.001 * sr));
            const float fb = delayFb->load(), mix = delayMix->load();
            float* d[2] { buf.getWritePointer (0), nch > 1 ? buf.getWritePointer (1) : nullptr };
            for (int i = 0; i < n; ++i)
            {
                const float t = delaySm.getNextValue();
                for (int c = 0; c < nch; ++c)
                {
                    const float x = d[c][i];
                    const float w = delay.popSample (c, t, true);
                    delay.pushSample (c, x + fbLp.process (w, c) * fb);
                    d[c][i] = x + w * mix;
                }
            }
        }

        if (revOn->load() > 0.5f)
        {
            const float mix = revMix->load();
            juce::dsp::Reverb::Parameters p;
            p.roomSize = revSize->load(); p.damping = revDamp->load();
            p.wetLevel = mix * 0.35f;     p.dryLevel = 1.0f - mix * 0.3f;
            p.width = 1.0f;               p.freezeMode = 0.0f;
            reverb.setParameters (p);
            reverb.process (ctx);
        }
    }

private:
    double sr = 44100.0;
    Biquad lowF, midF, highF, fbLp;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay;
    juce::SmoothedValue<float> delaySm;
    float lastLo = 1000, lastMi = 1000, lastHi = 1000;
    bool wasDelayOn = false;
    std::atomic<float> *eqOn, *eqLow, *eqMid, *eqHigh, *modOn, *modType, *modRate, *modDepth, *modMix,
                       *delayOn, *delayTime, *delayFb, *delayMix, *revOn, *revSize, *revDamp, *revMix;
};
