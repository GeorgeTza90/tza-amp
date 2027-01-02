#pragma once
#include "DelayBuf.h"
#include "ToneCut.h"
#include <cmath>

// Chorus / Phaser / Flanger
struct Modulation
{
    void prepare (double rate)
    {
        sr = rate;
        for (auto& l : modLine) l.prepare (0.05 * sr);
        phase = 0.0f;
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            modLine[c].reset(); modFb[c] = 0.0f; toneCut[c].reset();
            for (auto& z : apState[c]) z = 0.0f;
        }
    }

    // type: 0 chorus, 1 phaser, 2 flanger
    void process (float* L, float* R, int n, int type, float rateHz, float depth, float mix, float tone) noexcept
    {
        const float inc = rateHz / (float) sr;
        const float msToSamp = 0.001f * (float) sr;
        float* d[2] { L, R };
        for (auto& t : toneCut) t.set (sr, tone);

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
                d[c][i] = x * (1.0f - 0.5f * mix) + toneCut[c].process (wet) * 0.5f * mix;
            }
            phase += inc; if (phase >= 1.0f) phase -= 1.0f;
        }
    }

private:
    DelayBuf modLine[2];
    ToneCut toneCut[2];
    double sr = 44100.0;
    float phase = 0.0f, modFb[2] {}, apState[2][6] {};
};