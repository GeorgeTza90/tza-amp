#pragma once
#include "../../Dsp.h"
#include <algorithm>
#include <cmath>

// 10-band graphic EQ με output level
struct GraphicEq
{
    void prepare (double rate, const float (&gains)[10], float levelLin)
    {
        sr = rate;
        fast = 1.0f - std::exp (-1.0f / (0.020f * (float) sr));
        for (int b = 0; b < 10; ++b) { bands[b].reset(); gNow[b] = gains[b]; setBand (b); }
        level = levelLin;
    }

    void process (float* L, float* R, int n, const float (&gains)[10], float levelLin) noexcept
    {
        for (int start = 0; start < n; start += 32)
        {
            const int len = std::min (32, n - start);
            const float a = std::min (1.0f, fast * (float) len);
            for (int b = 0; b < 10; ++b)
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

    static constexpr double kFreqs[10] { 31.5, 63.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0 };
    double sr = 44100.0;
    Biquad bands[10];
    float gNow[10] {}, level = 1.0f, fast = 0.0f;
};