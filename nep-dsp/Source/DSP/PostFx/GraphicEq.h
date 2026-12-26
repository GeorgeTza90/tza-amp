#pragma once
#include "../../Dsp.h"
#include <algorithm>
#include <cmath>

// High-pass + 10 μπάντες + low-pass, με output level
struct GraphicEq
{
    static constexpr int numBands = 10;

    void prepare (double rate, const float (&gains)[numBands], float levelLin)
    {
        sr = rate;
        fast = 1.0f - std::exp (-1.0f / (0.020f * (float) sr));
        for (int b = 0; b < numBands; ++b) { bands[b].reset(); gNow[b] = gains[b]; setBand (b); }
        hp.reset(); lp.reset(); hpNow = lpNow = -1.0f;
        level = levelLin;
    }

    void process (float* L, float* R, int n, const float (&gains)[numBands], float levelLin, float hpHz, float lpHz) noexcept
    {
        // 20 Hz / 20 kHz = κλειστό
        if (hpHz > 20.5f)
        {
            if (hpHz != hpNow) { hp.highpass (sr, hpHz); hpNow = hpHz; }
            hp.processBlock (L, n, 0);
            if (R != nullptr) hp.processBlock (R, n, 1);
        }
        if (lpHz < 19950.0f)
        {
            if (lpHz != lpNow) { lp.lowpass (sr, lpHz); lpNow = lpHz; }
            lp.processBlock (L, n, 0);
            if (R != nullptr) lp.processBlock (R, n, 1);
        }

        for (int start = 0; start < n; start += 32)
        {
            const int len = std::min (32, n - start);
            const float a = std::min (1.0f, fast * (float) len);
            for (int b = 0; b < numBands; ++b)
            {
                const float g = gains[b];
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
            level += fast * (levelLin - level);
            L[i] *= level;
            if (R != nullptr) R[i] *= level;
        }
    }

private:
    void setBand (int b) { bands[b].peak (sr, kFreqs[b], 1.4, gNow[b]); }

    static constexpr double kFreqs[numBands] { 63.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0,
                                                 6000.0, 12000.0 };   // τα δύο τελευταία: geq10, geq11
    double sr = 44100.0;
    Biquad bands[numBands], hp, lp;
    float hpNow = -1.0f, lpNow = -1.0f;
    float gNow[numBands] {}, level = 1.0f, fast = 0.0f;
};