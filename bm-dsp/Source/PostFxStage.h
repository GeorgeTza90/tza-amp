#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <algorithm>
#include "DSP/PostFx/GraphicEq.h"
#include "DSP/PostFx/Modulation.h"
#include "DSP/PostFx/Delay.h"
#include "DSP/PostFx/FdnReverb.h"

// Post-FX (10-band graphic EQ -> modulation -> delay -> reverb)
class PostFxStage : public Stage
{
public:
    explicit PostFxStage (APVTS& a)
    {
        auto get = [&a] (const char* id) { return a.getRawParameterValue (id); };
        eqOn = get ("geqOn"); eqLevel = get ("geqLevel");
        static const char* ids[10] { "geq0","geq1","geq2","geq3","geq4","geq5","geq6","geq7","geq8","geq9" };
        for (int i = 0; i < 10; ++i) geq[i] = get (ids[i]);
        modOn = get ("modOn"); modType = get ("modType"); modRate = get ("modRate");
        modDepth = get ("modDepth"); modMix = get ("modMix");
        delayOn = get ("delayOn"); delayTime = get ("delayTime"); delayFb = get ("delayFeedback");
        delayMix = get ("delayMix"); pingPong = get ("delayPingPong");
        revOn = get ("reverbOn"); revType = get ("reverbType"); revSize = get ("reverbSize");
        revDamp = get ("reverbDamp"); revMix = get ("reverbMix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        const double sr = s.sampleRate;
        float gains[10];
        readGains (gains);
        graphicEq.prepare (sr, gains, targetLevel());
        modulation.prepare (sr);
        delay.prepare (sr, delayTime->load());
        reverb.prepare (sr);
        wasMod = wasDelay = wasRev = false;
        lastType = -1;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const bool stereo = buf.getNumChannels() > 1;
        float* L = buf.getWritePointer (0);
        float* R = stereo ? buf.getWritePointer (1) : nullptr;

        if (eqOn->load() > 0.5f)
        {
            float gains[10];
            readGains (gains);
            graphicEq.process (L, R, n, gains, targetLevel());
        }

        if (modOn->load() > 0.5f)
        {
            if (! wasMod) modulation.reset();
            modulation.process (L, R, n, (int) modType->load(), modRate->load(), modDepth->load(), modMix->load());
            wasMod = true;
        }
        else wasMod = false;

        if (delayOn->load() > 0.5f)
        {
            if (! wasDelay) delay.reset (delayTime->load());
            delay.process (L, R, n, delayTime->load(), delayFb->load(), delayMix->load(),
                           pingPong != nullptr && pingPong->load() > 0.5f);
            wasDelay = true;
        }
        else wasDelay = false;

        if (revOn->load() > 0.5f) { reverbFx (L, R, n); wasRev = true; }
        else wasRev = false;
    }

private:
    void readGains (float (&gains)[10]) const
    {
        for (int i = 0; i < 10; ++i) gains[i] = geq[i]->load();
    }

    float targetLevel() const { return dsp_util::dbToLin (eqLevel != nullptr ? eqLevel->load() : 0.0f); }

    void reverbFx (float* L, float* R, int n)
    {
        const int type = std::max (0, std::min (2, revType != nullptr ? (int) revType->load() : 1));
        if (! wasRev || type != lastType) { reverb.reset(); lastType = type; }
        reverb.set (type, revSize->load(), revDamp->load());
        const float mix = revMix->load();

        for (int i = 0; i < n; ++i)
        {
            float wl, wr;
            reverb.process (R != nullptr ? 0.5f * (L[i] + R[i]) : L[i], wl, wr);
            if (R != nullptr) { L[i] += mix * wl; R[i] += mix * wr; }
            else L[i] += mix * 0.5f * (wl + wr);
        }
    }

    GraphicEq graphicEq;
    Modulation modulation;
    TapeDelay delay;
    FdnReverb reverb;
    bool wasMod = false, wasDelay = false, wasRev = false;
    int lastType = -1;
    std::atomic<float>* geq[10] {};
    std::atomic<float> *eqOn, *eqLevel, *modOn, *modType, *modRate, *modDepth, *modMix, *delayOn, *delayTime,
                       *delayFb, *delayMix, *pingPong, *revOn, *revType, *revSize, *revDamp, *revMix;
};