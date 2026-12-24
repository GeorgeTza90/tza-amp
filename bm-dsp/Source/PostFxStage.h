#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <algorithm>
#include "DSP/PostFx/GraphicEq.h"
#include "DSP/PostFx/Modulation.h"
#include "DSP/PostFx/Delay.h"
#include "DSP/PostFx/FdnReverb.h"
#include "DSP/PostFx/Shimmer.h"

// Post-FX (graphic EQ με HP/LP -> modulation -> delay -> reverb + shimmer)
class PostFxStage : public Stage
{
public:
    explicit PostFxStage (APVTS& a)
    {
        auto get = [&a] (const char* id) { return a.getRawParameterValue (id); };
        eqOn = get ("geqOn"); eqLevel = get ("geqLevel");
        static const char* ids[GraphicEq::numBands] { "geq1","geq2","geq3","geq4","geq5","geq6","geq7","geq8","geq10","geq11" };
        for (int i = 0; i < GraphicEq::numBands; ++i) geq[i] = get (ids[i]);
        hpFreq = get ("geqHp"); lpFreq = get ("geqLp");
        syncDiv = get ("delayDiv");
        modOn = get ("modOn"); modType = get ("modType"); modRate = get ("modRate");
        modDepth = get ("modDepth"); modMix = get ("modMix");
        delayOn = get ("delayOn"); delayTime = get ("delayTime"); delayFb = get ("delayFeedback");
        delayMix = get ("delayMix"); pingPong = get ("delayPingPong");
        revOn = get ("reverbOn"); revType = get ("reverbType"); revSize = get ("reverbSize");
        revDamp = get ("reverbDamp"); revMix = get ("reverbMix");
        shimOn = get ("shimmerOn"); shimMix = get ("shimmerMix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        const double sr = s.sampleRate;
        float gains[GraphicEq::numBands];
        readGains (gains);
        graphicEq.prepare (sr, gains, targetLevel());
        modulation.prepare (sr);
        delay.prepare (sr, delayMs());
        reverb.prepare (sr);
        shimmer.prepare (sr);
        wasMod = wasDelay = wasRev = wasShim = false;
        lastType = -1;
    }

    void setBpm (float b) { bpm = b; }   // από τον processor (DAW ή μετρονόμο)

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const bool stereo = buf.getNumChannels() > 1;
        float* L = buf.getWritePointer (0);
        float* R = stereo ? buf.getWritePointer (1) : nullptr;

        if (eqOn->load() > 0.5f)
        {
            float gains[GraphicEq::numBands];
            readGains (gains);
            graphicEq.process (L, R, n, gains, targetLevel(), hpFreq->load(), lpFreq->load());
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
            if (! wasDelay) delay.reset (delayMs());
            delay.process (L, R, n, delayMs(), delayFb->load(), delayMix->load(),
                           pingPong != nullptr && pingPong->load() > 0.5f);
            wasDelay = true;
        }
        else wasDelay = false;

        if (revOn->load() > 0.5f) { reverbFx (L, R, n); wasRev = true; }
        else { wasRev = false; wasShim = false; }
    }

private:
    float delayMs() const
    {
        static constexpr float beats[4] { 1.0f, 0.75f, 0.5f, 1.0f / 3.0f };   // 1/4, 1/8., 1/8, 1/8T
        const int choice = (int) syncDiv->load();               // 0 = Off
        if (choice <= 0) return delayTime->load();
        const int d = std::min (3, choice - 1);
        return std::min (1950.0f, 60000.0f / std::max (20.0f, bpm) * beats[d]);
    }

    float bpm = 120.0f;
    std::atomic<float> *hpFreq, *lpFreq, *syncDiv;

    void readGains (float (&gains)[GraphicEq::numBands]) const
    {
        for (int i = 0; i < GraphicEq::numBands; ++i) gains[i] = geq[i]->load();
    }

    float targetLevel() const { return dsp_util::dbToLin (eqLevel != nullptr ? eqLevel->load() : 0.0f); }

    void reverbFx (float* L, float* R, int n)
    {
        const int type = std::max (0, std::min (2, revType != nullptr ? (int) revType->load() : 1));
        if (! wasRev || type != lastType) { reverb.reset(); lastType = type; }
        reverb.set (type, revSize->load(), revDamp->load());
        const float mix = revMix->load();

        const bool shim = shimOn->load() > 0.5f;
        if (shim && ! wasShim) shimmer.reset();
        wasShim = shim;
        const float sMix = shimMix->load();

        for (int i = 0; i < n; ++i)
        {
            const float in = R != nullptr ? 0.5f * (L[i] + R[i]) : L[i];
            float wl, wr, sl = 0.0f, sr = 0.0f;
            reverb.process (in, wl, wr);
            if (shim) shimmer.process (in, sl, sr);

            const float addL = mix * wl + sMix * sl, addR = mix * wr + sMix * sr;
            if (R != nullptr) { L[i] += addL; R[i] += addR; }
            else L[i] += 0.5f * (addL + addR);
        }
    }

    GraphicEq graphicEq;
    Modulation modulation;
    TapeDelay delay;
    FdnReverb reverb;
    Shimmer shimmer;
    bool wasMod = false, wasDelay = false, wasRev = false, wasShim = false;
    int lastType = -1;
    std::atomic<float>* geq[GraphicEq::numBands] {};
    std::atomic<float> *eqOn, *eqLevel, *modOn, *modType, *modRate, *modDepth, *modMix, *delayOn, *delayTime,
                       *delayFb, *delayMix, *pingPong, *revOn, *revType, *revSize, *revDamp, *revMix,
                       *shimOn, *shimMix;
};