#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Απλή γραμμή καθυστέρησης με κλασματική ανάγνωση
struct DelayBuf
{
    std::vector<float> b;
    int w = 0;
    void prepare (double samples) { b.assign ((size_t) samples + 4, 0.0f); w = 0; }
    void reset() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) noexcept { b[(size_t) w] = x; if (++w == (int) b.size()) w = 0; }
    float read (float d) const noexcept   // d >= 1
    {
        const int size = (int) b.size();
        const int i = (int) d;
        const float f = d - (float) i;
        int a = w - i; if (a < 0) a += size;
        int c = a - 1; if (c < 0) c += size;
        return b[(size_t) a] + f * (b[(size_t) c] - b[(size_t) a]);
    }
};

// Reverb: pre-delay -> diffusion -> 8 γραμμές με ανάδραση (FDN)
struct FdnReverb
{
    void prepare (double rate)
    {
        fs = rate;
        pre.prepare (0.1 * fs);
        for (auto& l : line) l.prepare (0.12 * fs);
        for (auto& a : ap) a.prepare (0.02 * fs);
        hp.highpass (fs, 150.0);
        reset();
    }

    void reset()
    {
        pre.reset(); hp.reset();
        for (auto& l : line) l.reset();
        for (auto& a : ap) a.reset();
        for (auto& s : lp) s = 0.0f;
    }

    void set (int type, float size, float damp)   // 0 Room, 1 Plate, 2 Hall
    {
        static constexpr float scale[3] { 0.45f, 0.70f, 1.35f }, preMs[3] { 6.0f, 1.0f, 28.0f },
                               rtMin[3] { 0.3f, 0.8f, 1.5f }, rtMax[3] { 1.2f, 3.0f, 6.0f },
                               diff[3] { 0.55f, 0.72f, 0.65f };
        static constexpr float ms[8] { 29.7f, 34.1f, 39.3f, 43.7f, 49.9f, 55.3f, 61.1f, 68.3f };

        const float rt = rtMin[type] + size * (rtMax[type] - rtMin[type]);
        for (int i = 0; i < 8; ++i)
        {
            len[i] = ms[i] * scale[type] * 0.001f * (float) fs;
            gain[i] = std::pow (10.0f, -3.0f * len[i] / (rt * (float) fs));
        }
        preLen = 1.0f + preMs[type] * 0.001f * (float) fs;
        g = diff[type];
        const float cutoff = 12000.0f * std::pow (1.0f / 6.0f, damp);
        lpCoef = 1.0f - std::exp (-6.2831853f * cutoff / (float) fs);
    }

    void process (float in, float& outL, float& outR) noexcept
    {
        static constexpr float apMs[4] { 4.7f, 3.6f, 12.7f, 9.3f };
        pre.push (hp.process (in, 0));
        float x = pre.read (preLen);

        for (int i = 0; i < 4; ++i)
        {
            const float d = ap[i].read (apMs[i] * 0.001f * (float) fs);
            const float v = x - g * d;
            ap[i].push (v);
            x = d + g * v;
        }

        float y[8], sum = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            lp[i] += lpCoef * (line[i].read (len[i]) - lp[i]);
            y[i] = lp[i] * gain[i];
            sum += y[i];
        }
        for (int i = 0; i < 8; ++i)
            line[i].push (x + y[i] - 0.25f * sum);   // Householder

        outL = 0.35f * (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]);
        outR = 0.35f * (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]);
    }

    DelayBuf pre, line[8], ap[4];
    Biquad hp;
    double fs = 48000.0;
    float len[8] {}, gain[8] {}, lp[8] {}, preLen = 1.0f, g = 0.6f, lpCoef = 0.5f;
};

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
        sr = s.sampleRate;
        smooth = 1.0f - std::exp (-1.0f / (0.150f * (float) sr));
        fast = 1.0f - std::exp (-1.0f / (0.020f * (float) sr));

        for (int c = 0; c < 2; ++c)
        {
            modLine[c].prepare (0.05 * sr);
            echo[c].prepare (2.0 * sr);
            fbLp[c].lowpass (sr, 4500.0); fbHp[c].highpass (sr, 140.0);
        }
        reverb.prepare (sr);

        for (int b = 0; b < 10; ++b) { bands[b].reset(); gNow[b] = geq[b]->load(); setBand (b); }
        level = targetLevel();
        time = (float) (delayTime->load() * 0.001 * sr);
        phase = wowPhase = 0.0f;
        wasMod = wasDelay = wasRev = false;
        lastType = -1;
    }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const bool stereo = buf.getNumChannels() > 1;
        float* L = buf.getWritePointer (0);
        float* R = stereo ? buf.getWritePointer (1) : nullptr;

        if (eqOn->load() > 0.5f) graphicEq (L, R, n);
        if (modOn->load() > 0.5f) { if (! wasMod) resetMod(); modulation (L, R, n); wasMod = true; }
        else wasMod = false;
        if (delayOn->load() > 0.5f) { if (! wasDelay) resetDelay(); delayFx (L, R, n); wasDelay = true; }
        else wasDelay = false;
        if (revOn->load() > 0.5f) { reverbFx (L, R, n); wasRev = true; }
        else wasRev = false;
    }

private:
    void setBand (int b) { bands[b].peak (sr, kFreqs[b], 1.4, gNow[b]); }
    float targetLevel() const { return dsp_util::dbToLin (eqLevel != nullptr ? eqLevel->load() : 0.0f); }

    void graphicEq (float* L, float* R, int n)
    {
        const float target = targetLevel();
        for (int start = 0; start < n; start += 32)
        {
            const int len = std::min (32, n - start);
            const float a = std::min (1.0f, fast * (float) len);
            for (int b = 0; b < 10; ++b)
            {
                const float g = geq[b]->load();
                if (gNow[b] != g)
                {
                    gNow[b] += a * (g - gNow[b]);
                    if (std::abs (g - gNow[b]) < 0.01f) gNow[b] = g;
                    setBand (b);
                }
                bands[b].processBlock (L + start, len, 0);
                if (R != nullptr) bands[b].processBlock (R + start, len, 1);
            }
        }
        for (int i = 0; i < n; ++i)
        {
            level += fast * (target - level);
            L[i] *= level;
            if (R != nullptr) R[i] *= level;
        }
    }

    void resetMod()
    {
        for (int c = 0; c < 2; ++c)
        {
            modLine[c].reset(); modFb[c] = 0.0f;
            for (auto& z : apState[c]) z = 0.0f;
        }
    }

    void modulation (float* L, float* R, int n)
    {
        const int type = (int) modType->load();   // 0 chorus, 1 phaser, 2 flanger
        const float inc = modRate->load() / (float) sr, depth = modDepth->load(), mix = modMix->load();
        const float msToSamp = 0.001f * (float) sr;
        float* d[2] { L, R };

        for (int i = 0; i < n; ++i)
        {
            for (int c = 0; c < 2; ++c)
            {
                if (d[c] == nullptr) continue;
                const float x = d[c][i];
                // Το δεξί κανάλι έχει LFO με διαφορά 90 μοιρών
                const float lfo = std::sin (6.2831853f * (phase + 0.25f * (float) c));
                float wet;

                if (type == 1)   // phaser: 6 all-pass με ανάδραση
                {
                    const float f = 800.0f * std::pow (2.0f, 2.0f * depth * lfo);
                    const float t = std::tan (3.14159265f * f / (float) sr);
                    const float a = (t - 1.0f) / (t + 1.0f);
                    float y = x + 0.5f * modFb[c];
                    for (auto& z : apState[c])
                    {
                        const float out = a * y + z;
                        z = y - a * out;
                        y = out;
                    }
                    modFb[c] = y;
                    wet = y;
                }
                else
                {
                    const float ms = type == 2 ? 2.5f + 2.2f * depth * lfo     // flanger
                                               : 14.0f + 6.0f * depth * lfo;   // chorus
                    wet = modLine[c].read (ms * msToSamp);
                    modLine[c].push (x + (type == 2 ? 0.65f * wet : 0.0f));
                }
                d[c][i] = x * (1.0f - 0.5f * mix) + wet * 0.5f * mix;
            }
            phase += inc; if (phase >= 1.0f) phase -= 1.0f;
        }
    }

    void resetDelay()
    {
        for (int c = 0; c < 2; ++c) { echo[c].reset(); fbLp[c].reset(); fbHp[c].reset(); }
        time = (float) (delayTime->load() * 0.001 * sr);
    }

    void delayFx (float* L, float* R, int n)
    {
        const float target = (float) (delayTime->load() * 0.001 * sr);
        const float fb = delayFb->load(), mix = delayMix->load();
        const bool cross = R != nullptr && pingPong != nullptr && pingPong->load() > 0.5f;

        for (int i = 0; i < n; ++i)
        {
            time += smooth * (target - time);
            wowPhase += 0.7f / (float) sr; if (wowPhase >= 1.0f) wowPhase -= 1.0f;
            const float t = std::max (1.0f, time + 0.0006f * (float) sr * std::sin (6.2831853f * wowPhase));

            const float wl = echo[0].read (t);
            const float wr = R != nullptr ? echo[1].read (t) : 0.0f;
            // Φίλτρα και ήπιος κορεσμός στην ανάδραση (χαρακτήρας ταινίας)
            const float bl = std::tanh (fbHp[0].process (fbLp[0].process (wl, 0), 0));
            const float br = std::tanh (fbHp[1].process (fbLp[1].process (wr, 0), 0));

            if (cross)
            {
                echo[0].push (0.5f * (L[i] + R[i]) + br * fb);
                echo[1].push (bl * fb);
            }
            else
            {
                echo[0].push (L[i] + bl * fb);
                if (R != nullptr) echo[1].push (R[i] + br * fb);
            }
            L[i] += wl * mix;
            if (R != nullptr) R[i] += wr * mix;
        }
    }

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

    static constexpr double kFreqs[10] { 31.5, 63.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0 };
    double sr = 44100.0;
    Biquad bands[10], fbLp[2], fbHp[2];
    DelayBuf modLine[2], echo[2];
    FdnReverb reverb;
    float gNow[10] {}, level = 1.0f, time = 1.0f, phase = 0.0f, wowPhase = 0.0f, smooth = 0.0f, fast = 0.0f;
    float modFb[2] {}, apState[2][6] {};
    bool wasMod = false, wasDelay = false, wasRev = false;
    int lastType = -1;
    std::atomic<float>* geq[10] {};
    std::atomic<float> *eqOn, *eqLevel, *modOn, *modType, *modRate, *modDepth, *modMix, *delayOn, *delayTime,
                       *delayFb, *delayMix, *pingPong, *revOn, *revType, *revSize, *revDamp, *revMix;
};