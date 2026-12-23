#pragma once
#include "../../Dsp.h"
#include "DelayBuf.h"
#include <cmath>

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