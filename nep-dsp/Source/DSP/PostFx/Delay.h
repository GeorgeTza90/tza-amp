#pragma once
#include "../../Dsp.h"
#include "DelayBuf.h"
#include <algorithm>
#include <cmath>

// Delay με χαρακτήρα ταινίας και ping-pong
struct TapeDelay
{
    void prepare (double rate, float timeMs)
    {
        sr = rate;
        smooth = 1.0f - std::exp (-1.0f / (0.150f * (float) sr));
        for (int c = 0; c < 2; ++c)
        {
            echo[c].prepare (2.0 * sr);
            fbLp[c].lowpass (sr, 4500.0); fbHp[c].highpass (sr, 140.0);
        }
        time = (float) (timeMs * 0.001 * sr);
        wowPhase = 0.0f;
    }

    void reset (float timeMs)
    {
        for (int c = 0; c < 2; ++c) { echo[c].reset(); fbLp[c].reset(); fbHp[c].reset(); }
        time = (float) (timeMs * 0.001 * sr);
    }

    void process (float* L, float* R, int n, float timeMs, float fb, float mix, bool pingPong) noexcept
    {
        const float target = (float) (timeMs * 0.001 * sr);
        const bool cross = R != nullptr && pingPong;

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

private:
    DelayBuf echo[2];
    Biquad fbLp[2], fbHp[2];
    double sr = 44100.0;
    float time = 1.0f, wowPhase = 0.0f, smooth = 0.0f;
};