#pragma once
#include "Stage.h"
#include "Dsp.h"

// Amp: high-gain preamp (voicing τύπου 5150) -> tone stack -> post gain -> power amp (sag + soft clip)
class AmpStage : public Stage
{
public:
    explicit AmpStage (APVTS& a)
    {
        channel = a.getRawParameterValue ("ampChannel"); preGain = a.getRawParameterValue ("ampPreGain");
        tight = a.getRawParameterValue ("ampTight");     low = a.getRawParameterValue ("ampLow");
        mid = a.getRawParameterValue ("ampMid");         high = a.getRawParameterValue ("ampHigh");
        postGain = a.getRawParameterValue ("ampPostGain"); resonance = a.getRawParameterValue ("ampResonance");
        presence = a.getRawParameterValue ("ampPresence"); master = a.getRawParameterValue ("ampMaster");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        os.initProcessing (s.maximumBlockSize);
        os.reset();
        dcR = 1.0f - (float) (2.0 * juce::MathConstants<double>::pi * 25.0 / (sr * 4.0));
        envAtk = 1.0f - std::exp (-1.0f / (0.005f * (float) sr));
        envRel = 1.0f - std::exp (-1.0f / (0.150f * (float) sr));
        preHp.reset(); fizz.reset(); lowF.reset(); midF.reset(); highF.reset(); resF.reset(); presF.reset();
        for (int c = 0; c < 2; ++c) dcX[c] = dcY[c] = env[c] = 0.0f;
        lastPre = target (juce::jlimit (0, 2, (int) channel->load()), preGain->load());
        lastCh = -1;
        lastTight = lastLow = lastMid = lastHigh = lastPres = lastRes = -1.0f;
    }

    int getLatencySamples() const override { return (int) std::lround (os.getLatencyInSamples()); }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        const int chIdx = juce::jlimit (0, 2, (int) channel->load());
        const Voicing& v = voicing[chIdx];
        const float preTarget = target (chIdx, preGain->load());
        updateTone (chIdx);

        for (int c = 0; c < nch; ++c) preHp.processBlock (buf.getWritePointer (c), n, c);

        juce::dsp::AudioBlock<float> block (buf);
        auto up = os.processSamplesUp (block);
        const int un = (int) up.getNumSamples();
        const float step = (preTarget - lastPre) / (float) un;
        const float tb = std::tanh (v.bias);

        for (int c = 0; c < nch; ++c)
        {
            float* d = up.getChannelPointer ((size_t) c);
            float g = lastPre, xp = dcX[c], yp = dcY[c];
            for (int i = 0; i < un; ++i)
            {
                g += step;
                const float s1 = std::tanh (d[i] * g + v.bias) - tb;     // 1ο στάδιο (ασύμμετρο)
                float y = s1 - xp + dcR * yp;                            // αφαίρεση DC
                xp = s1; yp = y;
                if (v.stages > 1) y = std::tanh (y * v.gain2);
                if (v.stages > 2) y = std::tanh (y * v.gain3);
                d[i] = y;
            }
            dcX[c] = xp; dcY[c] = yp;
        }
        lastPre = preTarget;
        os.processSamplesDown (block);

        const float postLin = dsp_util::dbToLin ((postGain->load() - 5.0f) * 2.4f);
        const float pDrive = 0.5f + master->load() * 0.25f;
        for (int c = 0; c < nch; ++c)
        {
            float* d = buf.getWritePointer (c);
            float e = env[c];
            for (int i = 0; i < n; ++i)
            {
                float x = fizz.process (d[i], c);
                x = lowF.process (x, c); x = midF.process (x, c); x = highF.process (x, c);
                x = resF.process (x, c); x = presF.process (x, c);
                x *= postLin;

                const float ax = std::abs (x);
                e += (ax > e ? envAtk : envRel) * (ax - e);                // sag του power amp
                const float sag = 1.0f / (1.0f + 0.8f * e * pDrive);
                d[i] = std::tanh (x * pDrive * sag) * 0.2f;
            }
            env[c] = e;
        }
    }

private:
    struct Voicing { float baseDb, dbPerUnit, bias; int stages; float gain2, gain3, fizzHz; };
    const Voicing voicing[3] {
        {  4.0f, 2.8f, 0.06f, 2, 1.8f, 1.0f, 8500.0f },   // Rhythm
        { 10.0f, 3.4f, 0.12f, 2, 3.0f, 1.0f, 7500.0f },   // Crunch
        { 16.0f, 4.0f, 0.18f, 3, 4.0f, 3.0f, 6500.0f }    // Lead
    };

    float target (int ch, float g) const { return dsp_util::dbToLin (voicing[ch].baseDb + g * voicing[ch].dbPerUnit); }
    static float knobDb (float v, float range) { return (v - 5.0f) * (range / 5.0f); }

    void updateTone (int chIdx)
    {
        if (chIdx != lastCh) { lastCh = chIdx; fizz.lowpass (sr, voicing[chIdx].fizzHz); }
        const float t = tight->load(), lo = low->load(), mi = mid->load(), hi = high->load(),
                    p = presence->load(), r = resonance->load();
        if (t != lastTight) { lastTight = t; preHp.highpass (sr, 50.0 * std::pow (5.0, (double) t / 10.0)); }
        if (lo != lastLow)  { lastLow = lo;  lowF.lowShelf (sr, 110.0, knobDb (lo, 12.0f)); }
        if (mi != lastMid)  { lastMid = mi;  midF.peak (sr, 500.0, 0.8, knobDb (mi, 12.0f)); }
        if (hi != lastHigh) { lastHigh = hi; highF.highShelf (sr, 2600.0, knobDb (hi, 12.0f)); }
        if (r != lastRes)   { lastRes = r;   resF.lowShelf (sr, 90.0, knobDb (r, 8.0f)); }
        if (p != lastPres)  { lastPres = p;  presF.highShelf (sr, 4500.0, knobDb (p, 8.0f)); }
    }

    double sr = 44100.0;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    Biquad preHp, fizz, lowF, midF, highF, resF, presF;
    float dcX[2] {}, dcY[2] {}, env[2] {};
    float dcR = 0.999f, envAtk = 0.01f, envRel = 0.001f, lastPre = 1.0f;
    int lastCh = -1;
    float lastTight = -1, lastLow = -1, lastMid = -1, lastHigh = -1, lastPres = -1, lastRes = -1;
    std::atomic<float> *channel, *preGain, *tight, *low, *mid, *high, *postGain, *resonance, *presence, *master;
};
