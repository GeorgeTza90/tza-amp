#pragma once
#include "Stage.h"
#include "Dsp.h"

// Layer 3: Pre-FX (wah -> compressor -> overdrive)
class PreFxStage : public Stage
{
public:
    explicit PreFxStage (APVTS& a)
    {
        wahOn = a.getRawParameterValue ("wahOn");   wahPos = a.getRawParameterValue ("wahPos");
        compOn = a.getRawParameterValue ("compOn"); compThresh = a.getRawParameterValue ("compThresh");
        compRatio = a.getRawParameterValue ("compRatio"); compAttack = a.getRawParameterValue ("compAttack");
        compRelease = a.getRawParameterValue ("compRelease"); compMakeup = a.getRawParameterValue ("compMakeup");
        odOn = a.getRawParameterValue ("odOn");     odDrive = a.getRawParameterValue ("odDrive");
        odTone = a.getRawParameterValue ("odTone"); odLevel = a.getRawParameterValue ("odLevel");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        comp.prepare (s); comp.reset();
        wahSm.reset (sr, 0.03);    wahSm.setCurrentAndTargetValue (wahPos->load());
        makeup.reset (sr, 0.02);   makeup.setCurrentAndTargetValue (dsp_util::dbToLin (compMakeup->load()));
        driveSm.reset (sr, 0.02);  driveSm.setCurrentAndTargetValue (driveGain (odDrive->load()));
        levelSm.reset (sr, 0.02);  levelSm.setCurrentAndTargetValue (dsp_util::dbToLin (odLevel->load()));
        odHp.highpass (sr, 700.0); odHp.reset(); odLp.reset(); wah.reset();
        lastTone = -1.0f;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        float* d[2] { buf.getWritePointer (0), nch > 1 ? buf.getWritePointer (1) : nullptr };

        if (wahOn->load() > 0.5f)
        {
            wahSm.setTargetValue (wahPos->load());
            for (int i = 0; i < n; ++i)
            {
                const float pos = wahSm.getNextValue();
                if ((i & 15) == 0)
                    wah.bandpass (sr, 350.0 * std::pow (2200.0 / 350.0, (double) pos), 4.0);
                for (int c = 0; c < nch; ++c)
                    d[c][i] = 0.2f * d[c][i] + 2.5f * wah.process (d[c][i], c);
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
            if (tone != lastTone)
            {
                lastTone = tone;
                odLp.lowpass (sr, 700.0 * std::pow (8.5, (double) tone / 10.0));
            }
            for (int i = 0; i < n; ++i)
            {
                const float g = driveSm.getNextValue(), lv = levelSm.getNextValue();
                for (int c = 0; c < nch; ++c)
                {
                    const float x = d[c][i];
                    const float v = x + g * odHp.process (x, c);   // ενίσχυση κυρίως στα μεσαία/ψηλά (τύπου TS)
                    d[c][i] = odLp.process (std::tanh (v), c) * lv * 0.5f;
                }
            }
        }
    }

private:
    static float driveGain (float d) { return std::pow (10.0f, d * 0.2f); }

    double sr = 44100.0;
    juce::dsp::Compressor<float> comp;
    Biquad wah, odHp, odLp;
    juce::SmoothedValue<float> wahSm, makeup, driveSm, levelSm;
    float lastTone = -1.0f;
    std::atomic<float> *wahOn, *wahPos, *compOn, *compThresh, *compRatio, *compAttack, *compRelease,
                       *compMakeup, *odOn, *odDrive, *odTone, *odLevel;
};
