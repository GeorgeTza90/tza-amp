#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <algorithm>
#include <utility>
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
        syncDivL = get ("delayDiv"); syncDivR = get ("delayDivR");
        modOn = get ("modOn"); modType = get ("modType"); modRate = get ("modRate");
        modDepth = get ("modDepth"); modMix = get ("modMix");
        delayOn = get ("delayOn"); delayTime = get ("delayTime"); delayFb = get ("delayFeedback");
        delayMix = get ("delayMix"); pingPong = get ("delayPingPong");
        revOn = get ("reverbOn"); revType = get ("reverbType"); revSize = get ("reverbSize");
        revDamp = get ("reverbDamp"); revMix = get ("reverbMix");
        shimOn = get ("shimmerOn"); shimMix = get ("shimmerMix");
        modTone = get ("modTone"); delayTone = get ("delayTone"); revTone = get ("reverbTone");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        const double sr = s.sampleRate;
        sampleRate = sr;
        float gains[GraphicEq::numBands];
        readGains (gains);
        graphicEq.prepare (sr, gains, targetLevel());
        modulation.prepare (sr);
        const auto t = delayTimes();
        delay.prepare (sr, t.first, t.second);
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
            modulation.process (L, R, n, (int) modType->load(), modRate->load(), modDepth->load(), modMix->load(), modTone->load());
            wasMod = true;
        }
        else wasMod = false;

        if (delayOn->load() > 0.5f)
        {
            const auto t = delayTimes();
            if (! wasDelay) delay.reset (t.first, t.second);
            delay.process (L, R, n, t.first, t.second, delayFb->load(), delayMix->load(),
                           pingPong != nullptr && pingPong->load() > 0.5f,
                           delayTone->load());
            wasDelay = true;
        }
        else wasDelay = false;

        if (revOn->load() > 0.5f) { reverbFx (L, R, n); wasRev = true; }
        else { wasRev = false; wasShim = false; }
    }

private:
    // Χρόνος μιας επιλογής Sync σε ms (choice >= 1)
    float syncMs (int choice) const
    {
        // Διάρκεια σε τέταρτα, με τη σειρά της λίστας (χωρίς το Off)
        static constexpr float beats[12] { 4.0f, 6.0f,  8.0f / 3.0f,    // 1/1, 1/1., 1/1T
                                           2.0f, 3.0f,  4.0f / 3.0f,    // 1/2, 1/2., 1/2T
                                           1.0f, 1.5f,  2.0f / 3.0f,    // 1/4, 1/4., 1/4T
                                           0.5f, 0.75f, 1.0f / 3.0f };  // 1/8, 1/8., 1/8T
        const int d = std::max (0, std::min (11, choice - 1));
        return std::min (9500.0f, 60000.0f / std::max (20.0f, bpm) * beats[d]);
    }

    // {αριστερά, δεξιά}: δύο Sync = stereo, ένα = ίδιο και στις δύο, κανένα = knob Time
    std::pair<float, float> delayTimes() const
    {
        const int l = (int) syncDivL->load(), r = (int) syncDivR->load();   // 0 = Off
        if (l <= 0 && r <= 0) return { delayTime->load(), delayTime->load() };
        return { syncMs (l > 0 ? l : r), syncMs (r > 0 ? r : l) };
    }

    float bpm = 120.0f;
    std::atomic<float> *hpFreq, *lpFreq, *syncDivL, *syncDivR;

    void readGains (float (&gains)[GraphicEq::numBands]) const
    {
        for (int i = 0; i < GraphicEq::numBands; ++i) gains[i] = geq[i]->load();
    }

    float targetLevel() const { return dsp_util::dbToLin (eqLevel != nullptr ? eqLevel->load() : 0.0f); }

    void reverbFx (float* L, float* R, int n)
    {
        const int type = std::max (0, std::min (2, revType != nullptr ? (int) revType->load() : 1));
        if (! wasRev || type != lastType) { reverb.reset(); lastType = type; }
        if (! wasRev) for (auto& t : revCut) t.reset();
        for (auto& t : revCut) t.set (sampleRate, revTone->load());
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

            // το Tone κόβει μόνο το εφέ (reverb + shimmer), όχι τη στεγνή κιθάρα
            const float addL = revCut[0].process (mix * wl + sMix * sl);
            const float addR = revCut[1].process (mix * wr + sMix * sr);
            if (R != nullptr) { L[i] += addL; R[i] += addR; }
            else L[i] += 0.5f * (addL + addR);
        }
    }

    GraphicEq graphicEq;
    Modulation modulation;
    TapeDelay delay;
    FdnReverb reverb;
    Shimmer shimmer;
    ToneCut revCut[2];
    double sampleRate = 44100.0;
    std::atomic<float> *modTone, *delayTone, *revTone;
    bool wasMod = false, wasDelay = false, wasRev = false, wasShim = false;
    int lastType = -1;
    std::atomic<float>* geq[GraphicEq::numBands] {};
    std::atomic<float> *eqOn, *eqLevel, *modOn, *modType, *modRate, *modDepth, *modMix, *delayOn, *delayTime,
                       *delayFb, *delayMix, *pingPong, *revOn, *revType, *revSize, *revDamp, *revMix,
                       *shimOn, *shimMix;
};