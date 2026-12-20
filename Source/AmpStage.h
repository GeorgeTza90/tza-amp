#pragma once
#include "Stage.h"
#include "Dsp.h"

// Layer 4: Amp = preamp (4x oversampled) -> tone stack -> power amp (sag + soft clip)
class AmpStage : public Stage
{
public:
    explicit AmpStage (APVTS& a)
    {
        channel = a.getRawParameterValue ("ampChannel"); gain = a.getRawParameterValue ("ampGain");
        bass = a.getRawParameterValue ("ampBass");       mid = a.getRawParameterValue ("ampMid");
        treble = a.getRawParameterValue ("ampTreble");   presence = a.getRawParameterValue ("ampPresence");
        resonance = a.getRawParameterValue ("ampResonance"); master = a.getRawParameterValue ("ampMaster");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        os.initProcessing (s.maximumBlockSize);
        os.reset();
        dcR = 1.0f - (float) (2.0 * juce::MathConstants<double>::pi * 25.0 / (sr * 4.0));
        envAtk = 1.0f - std::exp (-1.0f / (0.005f * (float) sr));
        envRel = 1.0f - std::exp (-1.0f / (0.150f * (float) sr));
        preHp.highpass (sr, 90.0); preHp.reset();
        fizz.reset(); bassF.reset(); midF.reset(); trebF.reset(); resF.reset(); presF.reset();
        for (int c = 0; c < 2; ++c) { dcX[c] = dcY[c] = env[c] = 0.0f; }
        lastPre = target (juce::jlimit (0, 2, (int) channel->load()), gain->load());
        lastCh = -1; lastB = lastM = lastT = lastP = lastR = -1.0f;
    }

    int getLatencySamples() const override { return (int) std::lround (os.getLatencyInSamples()); }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        const int chIdx = juce::jlimit (0, 2, (int) channel->load());
        const Voicing& v = voicing[chIdx];
        const float preTarget = target (chIdx, gain->load());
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
                if (v.stages > 1) y = std::tanh (y * v.gain2);           // 2ο στάδιο
                d[i] = y;
            }
            dcX[c] = xp; dcY[c] = yp;
        }
        lastPre = preTarget;
        os.processSamplesDown (block);

        const float m = master->load();
        const float pDrive = 0.5f + m * 0.25f;
        for (int c = 0; c < nch; ++c)
        {
            float* d = buf.getWritePointer (c);
            float e = env[c];
            for (int i = 0; i < n; ++i)
            {
                float x = fizz.process (d[i], c);
                x = bassF.process (x, c); x = midF.process (x, c); x = trebF.process (x, c);
                x = resF.process (x, c);  x = presF.process (x, c);

                const float ax = std::abs (x);
                e += (ax > e ? envAtk : envRel) * (ax - e);                // sag του power amp
                const float sag = 1.0f / (1.0f + 0.8f * e * pDrive);
                d[i] = std::tanh (x * pDrive * sag) * 0.4f;
            }
            env[c] = e;
        }
    }

private:
    struct Voicing { float baseDb, dbPerUnit, bias; int stages; float gain2, fizzHz; };
    const Voicing voicing[3] {
        {  0.0f, 2.0f, 0.05f, 1, 1.0f, 9000.0f },   // Clean
        {  6.0f, 3.0f, 0.12f, 2, 2.5f, 7000.0f },   // Crunch
        { 12.0f, 3.6f, 0.18f, 2, 5.0f, 5500.0f }    // Lead
    };

    float target (int ch, float g) const
    {
        return dsp_util::dbToLin (voicing[ch].baseDb + g * voicing[ch].dbPerUnit);
    }

    static float knobDb (float v, float range) { return (v - 5.0f) * (range / 5.0f); }

    void updateTone (int chIdx)
    {
        if (chIdx != lastCh) { lastCh = chIdx; fizz.lowpass (sr, voicing[chIdx].fizzHz); }
        const float b = bass->load(), mi = mid->load(), t = treble->load(), p = presence->load(), r = resonance->load();
        if (b != lastB)  { lastB = b;  bassF.lowShelf (sr, 100.0, knobDb (b, 12.0f)); }
        if (mi != lastM) { lastM = mi; midF.peak (sr, 650.0, 0.7, knobDb (mi, 12.0f)); }
        if (t != lastT)  { lastT = t;  trebF.highShelf (sr, 3200.0, knobDb (t, 12.0f)); }
        if (r != lastR)  { lastR = r;  resF.lowShelf (sr, 90.0, knobDb (r, 8.0f)); }
        if (p != lastP)  { lastP = p;  presF.highShelf (sr, 4500.0, knobDb (p, 8.0f)); }
    }

    double sr = 44100.0;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    Biquad preHp, fizz, bassF, midF, trebF, resF, presF;
    float dcX[2] {}, dcY[2] {}, env[2] {};
    float dcR = 0.999f, envAtk = 0.01f, envRel = 0.001f, lastPre = 1.0f;
    int lastCh = -1;
    float lastB = -1, lastM = -1, lastT = -1, lastP = -1, lastR = -1;
    std::atomic<float> *channel, *gain, *bass, *mid, *treble, *presence, *resonance, *master;
};
