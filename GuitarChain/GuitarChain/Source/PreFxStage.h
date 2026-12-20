#pragma once
#include "Stage.h"
#include "Dsp.h"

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
        comp.prepare (s); comp.reset();
        makeup.reset (sr, 0.02);  makeup.setCurrentAndTargetValue (dsp_util::dbToLin (compMakeup->load()));
        driveSm.reset (sr, 0.02); driveSm.setCurrentAndTargetValue (driveGain (odDrive->load()));
        levelSm.reset (sr, 0.02); levelSm.setCurrentAndTargetValue (dsp_util::dbToLin (odLevel->load()));
        odHp.highpass (sr, 700.0); odHp.reset(); odLp.reset();
        octLp.lowpass (sr, 700.0); octDownLp.lowpass (sr, 350.0);
        octUpHp.highpass (sr, 70.0); octUpLp.lowpass (sr, 3500.0);
        octLp.reset(); octDownLp.reset(); octUpHp.reset(); octUpLp.reset();
        envA = 1.0f - std::exp (-1.0f / (0.002f * (float) sr));
        envR = 1.0f - std::exp (-1.0f / (0.050f * (float) sr));
        for (int c = 0; c < 2; ++c) { flip[c] = 1.0f; pos[c] = false; env[c] = 0.0f; }
        peqLowF.reset(); peqMidF.reset(); peqHighF.reset();
        lastTone = lastLo = lastMi = lastHi = lastFr = -1000.0f;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        float* d[2] { buf.getWritePointer (0), nch > 1 ? buf.getWritePointer (1) : nullptr };

        if (octOn->load() > 0.5f)   // octaver: monofonic, ταιριάζει σε μία νότα τη φορά
        {
            const float dry = octDry->load(), dn = octDown->load(), up = octUp->load();
            for (int c = 0; c < nch; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float x = d[c][i];
                    const float y = octLp.process (x, c);
                    const float ay = std::abs (y);
                    env[c] += (ay > env[c] ? envA : envR) * (ay - env[c]);
                    if (env[c] > 0.003f)
                    {
                        const float thr = 0.25f * env[c];
                        if (! pos[c] && y > thr)       { pos[c] = true; flip[c] = -flip[c]; }
                        else if (pos[c] && y < -thr)   pos[c] = false;
                    }
                    const float down = octDownLp.process (flip[c] * env[c] * 2.0f, c);
                    const float upS  = octUpLp.process (octUpHp.process (std::abs (x), c), c);
                    d[c][i] = dry * x + dn * down * 1.5f + up * upS * 1.5f;
                }
        }

        if (compOn->load() > 0.5f)
        {
            comp.setThreshold (compThresh->load());
            comp.setRatio (compRatio->load());
            comp.setAttack (compAttack->load());
            comp.setRelease (compRelease->load());
            juce::dsp::AudioBlock<float> block (buf);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            comp.process (ctx);

            makeup.setTargetValue (dsp_util::dbToLin (compMakeup->load()));
            for (int i = 0; i < n; ++i)
            {
                const float g = makeup.getNextValue();
                for (int c = 0; c < nch; ++c) d[c][i] *= g;
            }
        }

        if (odOn->load() > 0.5f)
        {
            driveSm.setTargetValue (driveGain (odDrive->load()));
            levelSm.setTargetValue (dsp_util::dbToLin (odLevel->load()));
            const float tone = odTone->load();
            if (tone != lastTone) { lastTone = tone; odLp.lowpass (sr, 700.0 * std::pow (8.5, (double) tone / 10.0)); }
            for (int i = 0; i < n; ++i)
            {
                const float g = driveSm.getNextValue(), lv = levelSm.getNextValue();
                for (int c = 0; c < nch; ++c)
                {
                    const float x = d[c][i];
                    const float v = x + g * odHp.process (x, c);   // ενίσχυση κυρίως στα μεσαία/ψηλά
                    d[c][i] = odLp.process (std::tanh (v), c) * lv * 0.5f;
                }
            }
        }

        if (peqOn->load() > 0.5f)
        {
            const float lo = peqLow->load(), mi = peqMid->load(), hi = peqHigh->load(), fr = peqFreq->load();
            if (lo != lastLo) { lastLo = lo; peqLowF.lowShelf (sr, 120.0, lo); }
            if (mi != lastMi || fr != lastFr) { lastMi = mi; lastFr = fr; peqMidF.peak (sr, fr, 0.8, mi); }
            if (hi != lastHi) { lastHi = hi; peqHighF.highShelf (sr, 5000.0, hi); }
            for (int c = 0; c < nch; ++c)
            {
                peqLowF.processBlock (d[c], n, c); peqMidF.processBlock (d[c], n, c); peqHighF.processBlock (d[c], n, c);
            }
        }
    }

private:
    static float driveGain (float d) { return std::pow (10.0f, d * 0.2f); }

    double sr = 44100.0;
    juce::dsp::Compressor<float> comp;
    Biquad odHp, odLp, octLp, octDownLp, octUpHp, octUpLp, peqLowF, peqMidF, peqHighF;
    juce::SmoothedValue<float> makeup, driveSm, levelSm;
    float flip[2] { 1, 1 }, env[2] { 0, 0 };
    bool pos[2] { false, false };
    float envA = 0.01f, envR = 0.001f;
    float lastTone = -1000, lastLo = -1000, lastMi = -1000, lastHi = -1000, lastFr = -1000;
    std::atomic<float> *octOn, *octDry, *octDown, *octUp, *compOn, *compThresh, *compRatio, *compAttack,
                       *compRelease, *compMakeup, *odOn, *odDrive, *odTone, *odLevel,
                       *peqOn, *peqLow, *peqMid, *peqFreq, *peqHigh;
};
