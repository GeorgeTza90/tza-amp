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
        compOn = a.getRawParameterValue ("compOn"); compThresh = a.getRawParameterValue ("compThresh");
        compRatio = a.getRawParameterValue ("compRatio"); compAttack = a.getRawParameterValue ("compAttack");
        compRelease = a.getRawParameterValue ("compRelease"); compMakeup = a.getRawParameterValue ("compMakeup");
        odOn = a.getRawParameterValue ("odOn"); odDrive = a.getRawParameterValue ("odDrive");
        odTone = a.getRawParameterValue ("odTone"); odLevel = a.getRawParameterValue ("odLevel");
        peqOn = a.getRawParameterValue ("peqOn"); peqLow = a.getRawParameterValue ("peqLow");
        peqMid = a.getRawParameterValue ("peqMid"); peqFreq = a.getRawParameterValue ("peqMidFreq");
        peqHigh = a.getRawParameterValue ("peqHigh");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        comp.prepare (sr);
        compWasOn = false;
        makeup.reset (sr, 0.02);  makeup.setCurrentAndTargetValue (dsp_util::dbToLin (compMakeup->load()));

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
                for (int c = 0; c < 2; ++c) { octUpS[c].reset(); octDownS[c].reset(); }
            octWasOn = true;

            const float dry = octDry->load(), dn = octDown->load(), up = octUp->load();
            for (int c = 0; c < nch; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float x = d[c][i];
                    const float low  = octDownLp.process (octDownS[c].process (x), c);
                    const float high = octUpLp.process (octUpS[c].process (x), c);
                    d[c][i] = dry * x + dn * low + up * high;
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

            comp.set (compThresh->load(), compRatio->load(), compAttack->load(), compRelease->load());
            makeup.setTargetValue (dsp_util::dbToLin (compMakeup->load()));

            for (int i = 0; i < n; ++i)
            {
                const float x = nch > 1 ? 0.5f * (d[0][i] + d[1][i]) : d[0][i];
                const float g = comp.process (x) * makeup.getNextValue();
                for (int c = 0; c < nch; ++c) d[c][i] *= g;
            }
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

            eq.process (d, nch, n, peqLow->load(), peqMid->load(), peqHigh->load(), peqFreq->load());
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
    StudioCompressor comp;
    bool compWasOn = false;
    Biquad octDownLp, octUpLp;
    juce::SmoothedValue<float> makeup, level;

    juce::dsp::Oversampling<float> odOs { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    TubeScreamer ts[2];
    float bypass[2][kMaxDelay] {};
    int bypassPos = 0, latency = 0;
    bool odWasOn = false;

    OctaveShifter octUpS[2], octDownS[2];
    bool octWasOn = false;
    PreEq eq;
    bool eqWasOn = false;
    std::atomic<float> *octOn, *octDry, *octDown, *octUp, *compOn, *compThresh, *compRatio, *compAttack,
                       *compRelease, *compMakeup, *odOn, *odDrive, *odTone, *odLevel,
                       *peqOn, *peqLow, *peqMid, *peqFreq, *peqHigh;
};