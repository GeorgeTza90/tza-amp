#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <cmath>
#include "DSP/PreFx/TubeScreamer.h"
#include "DSP/PreFx/Compressor.h"
#include "DSP/PreFx/OctaveShifter.h"
#include "DSP/PreFx/PreEq.h"

// Layer: Pre-FX = Octaver -> Compressor -> Overdrive -> EQ
class PreFxStage : public Stage
{
public:
    explicit PreFxStage (APVTS& a)
    {
        octOn = a.getRawParameterValue ("octOn"); octDry = a.getRawParameterValue ("octDry");
        octDown = a.getRawParameterValue ("octDown"); octUp = a.getRawParameterValue ("octUp");
        octFifthDown = a.getRawParameterValue ("octFifthDown"); octFifthUp = a.getRawParameterValue ("octFifthUp");
        compOn = a.getRawParameterValue ("compOn"); compThresh = a.getRawParameterValue ("compThresh");
        compRatio = a.getRawParameterValue ("compRatio"); compAttack = a.getRawParameterValue ("compAttack");
        compRelease = a.getRawParameterValue ("compRelease"); compMakeup = a.getRawParameterValue ("compMakeup");
        compLowThresh = a.getRawParameterValue ("compLowThresh"); compHighThresh = a.getRawParameterValue ("compHighThresh");
        compLowMakeup = a.getRawParameterValue ("compLowMakeup"); compHighMakeup = a.getRawParameterValue ("compHighMakeup");
        odOn = a.getRawParameterValue ("odOn"); odDrive = a.getRawParameterValue ("odDrive");
        odTone = a.getRawParameterValue ("odTone"); odLevel = a.getRawParameterValue ("odLevel");

        peqOn = a.getRawParameterValue ("peqOn");
        peqLowFreq = a.getRawParameterValue ("peqLowFreq"); peqLow = a.getRawParameterValue ("peqLow");
        peqLowQ = a.getRawParameterValue ("peqLowQ");
        peqMidFreq = a.getRawParameterValue ("peqMidFreq"); peqMid = a.getRawParameterValue ("peqMid");
        peqMidQ = a.getRawParameterValue ("peqMidQ");
        peqHighFreq = a.getRawParameterValue ("peqHighFreq"); peqHigh = a.getRawParameterValue ("peqHigh");
        peqHighQ = a.getRawParameterValue ("peqHighQ");
        peqHp = a.getRawParameterValue ("peqHp"); peqLp = a.getRawParameterValue ("peqLp");
        peqLowShelf = a.getRawParameterValue ("peqLowShelf"); peqHighShelf = a.getRawParameterValue ("peqHighShelf");
        peqBoostOn = a.getRawParameterValue ("peqBoostOn"); peqBoost = a.getRawParameterValue ("peqBoost");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        comp.prepare (sr);
        compWasOn = false;

        odOs.initProcessing (s.maximumBlockSize);
        odOs.reset();
        for (auto& t : ts) t.prepare (sr * 4.0);
        latency = (int) std::lround (odOs.getLatencyInSamples());
        for (auto& c : bypass) for (auto& x : c) x = 0.0f;
        bypassPos = 0;
        level.reset (sr * 4.0, 0.02);
        level.setCurrentAndTargetValue (dsp_util::dbToLin (odLevel->load()) * kOut);
        odWasOn = false;

        for (int c = 0; c < 2; ++c) { octUpS[c].prepare (sr, 2.0); octDownS[c].prepare (sr, 0.5); }
        octUpLp.lowpass (sr, 6000.0); octDownLp.lowpass (sr, 2500.0);
        octUpLp.reset(); octDownLp.reset();
        // Καθαρή πέμπτη = 7 ημιτόνια
        for (int c = 0; c < 2; ++c)
        {
            fifthUpS[c].prepare (sr, std::pow (2.0, 7.0 / 12.0));
            fifthDownS[c].prepare (sr, std::pow (2.0, -7.0 / 12.0));
        }
        fifthUpLp.lowpass (sr, 6000.0); fifthDownLp.lowpass (sr, 3500.0);
        fifthUpLp.reset(); fifthDownLp.reset();
        octWasOn = false;

        eq.prepare (sr);
        eqWasOn = false;
    }

    int getLatencySamples() const override { return latency; }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        float* d[2] { buf.getWritePointer (0), nch > 1 ? buf.getWritePointer (1) : nullptr };

        //--------------- OCTAVER ---------------//
        if (octOn->load() > 0.5f)
        {
            if (! octWasOn)
                for (int c = 0; c < 2; ++c) { octUpS[c].reset(); octDownS[c].reset(); fifthUpS[c].reset(); fifthDownS[c].reset(); }
            octWasOn = true;

            const float dry = octDry->load(), dn = octDown->load(), up = octUp->load();
            const float dn5 = octFifthDown->load(), up5 = octFifthUp->load();
            for (int c = 0; c < nch; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float x = d[c][i];
                    const float low  = octDownLp.process (octDownS[c].process (x), c);
                    const float high = octUpLp.process (octUpS[c].process (x), c);
                    const float low5  = fifthDownLp.process (fifthDownS[c].process (x), c);
                    const float high5 = fifthUpLp.process (fifthUpS[c].process (x), c);
                    d[c][i] = dry * x + dn * low + up * high + dn5 * low5 + up5 * high5;
                }
        }
        else
        {
            octWasOn = false;
        }

        //--------------- COMPRESSOR ---------------//
        if (compOn->load() > 0.5f)
        {
            if (! compWasOn) comp.reset();
            compWasOn = true;

            const float thresh[3] { compLowThresh->load(), compThresh->load(), compHighThresh->load() };
            const float gains[3]  { compLowMakeup->load(), compMakeup->load(), compHighMakeup->load() };

            comp.set (thresh, gains, compRatio->load(), compAttack->load(), compRelease->load());
            comp.process (d, nch, n);
        }
        else
        {
            compWasOn = false;
        }

        //--------------- OVERDRIVE (Tube Screamer) ---------------//
        if (odOn->load() > 0.5f)
        {
            if (! odWasOn) { odOs.reset(); for (auto& t : ts) t.reset(); }
            odWasOn = true;

            for (auto& t : ts) t.setControls (odDrive->load(), odTone->load());
            level.setTargetValue (dsp_util::dbToLin (odLevel->load()) * kOut);

            juce::dsp::AudioBlock<float> block (buf);
            auto up = odOs.processSamplesUp (block);
            const int un = (int) up.getNumSamples();

            for (int i = 0; i < un; ++i)
            {
                const float lv = level.getNextValue();
                for (int c = 0; c < nch; ++c)
                {
                    float* u = up.getChannelPointer ((size_t) c);
                    u[i] = ts[c].process (u[i] * kVolts) / kVolts * lv;
                }
            }
            odOs.processSamplesDown (block);
        }
        else
        {
            odWasOn = false;
            // Ίδια καθυστέρηση με το pedal ανοιχτό, ώστε το latency να είναι σταθερό
            if (latency > 0 && latency < kMaxDelay)
                for (int i = 0; i < n; ++i)
                {
                    for (int c = 0; c < nch; ++c)
                    {
                        const float in = d[c][i];
                        d[c][i] = bypass[c][(bypassPos + kMaxDelay - latency) % kMaxDelay];
                        bypass[c][bypassPos] = in;
                    }
                    bypassPos = (bypassPos + 1) % kMaxDelay;
                }
        }

        //--------------- EQ ---------------//
        if (peqOn->load() > 0.5f)
        {
            if (! eqWasOn) eq.reset();
            eqWasOn = true;

            PreEq::Settings s;
            s.lowFreq = peqLowFreq->load();   s.lowGain = peqLow->load();   s.lowQ = peqLowQ->load();
            s.midFreq = peqMidFreq->load();   s.midGain = peqMid->load();   s.midQ = peqMidQ->load();
            s.highFreq = peqHighFreq->load(); s.highGain = peqHigh->load(); s.highQ = peqHighQ->load();
            s.hpFreq = peqHp->load();         s.lpFreq = peqLp->load();
            s.lowShelf = peqLowShelf->load(); s.highShelf = peqHighShelf->load();
            s.boost = peqBoostOn->load() > 0.5f ? peqBoost->load() : 0.0f;

            eq.process (d, nch, n, s);
        }
        else
        {
            eqWasOn = false;
        }
    }

private:
    static constexpr float kVolts = 1.0f;   // Volt που αντιστοιχούν στο 0 dBFS (εξαρτάται από την κάρτα ήχου)
    static constexpr float kOut = 0.28f;    // Level 0 dB ≈ ίδια ένταση με bypass
    static constexpr int kMaxDelay = 64;

    double sr = 44100.0;
    MultibandCompressor comp;
    bool compWasOn = false;
    Biquad octDownLp, octUpLp;
    juce::SmoothedValue<float> level;

    juce::dsp::Oversampling<float> odOs { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    TubeScreamer ts[2];
    float bypass[2][kMaxDelay] {};
    int bypassPos = 0, latency = 0;
    bool odWasOn = false;

    OctaveShifter octUpS[2], octDownS[2], fifthUpS[2], fifthDownS[2];
    Biquad fifthUpLp, fifthDownLp;
    bool octWasOn = false;
    PreEq eq;
    bool eqWasOn = false;
    std::atomic<float> *octOn, *octDry, *octDown, *octUp, *compOn, *compThresh, *compRatio, *compAttack,
                       *compRelease, *compMakeup, *odOn, *odDrive, *odTone, *odLevel,
                       *peqOn, *peqLowFreq, *peqLow, *peqLowQ, *peqMidFreq, *peqMid, *peqMidQ,
                       *peqHighFreq, *peqHigh, *peqHighQ, *peqHp, *peqLp, *peqLowShelf, *peqHighShelf,
                       *peqBoostOn, *peqBoost,
                       *compLowThresh, *compHighThresh, *compLowMakeup, *compHighMakeup,
                       *octFifthDown, *octFifthUp;
};