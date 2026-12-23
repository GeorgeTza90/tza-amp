#pragma once
#include "../../Dsp.h"
#include <algorithm>
#include <cmath>

// Pre EQ: low shelf, mid peak με μεταβλητή συχνότητα, high shelf
struct PreEq
{
    void prepare (double rate)
    {
        sr = rate;
        reset();
    }

    void reset()
    {
        lowF.reset(); midF.reset(); highF.reset();
        snap = true;
    }

    void process (float* const* d, int nch, int n,
                  float low, float mid, float high, float midFreq) noexcept
    {
        const float target[4] { low, mid, high, midFreq };

        // Μετά από reset πάμε κατευθείαν στις τιμές των knobs
        if (snap)
        {
            for (int k = 0; k < 4; ++k) now[k] = target[k];
            update();
            snap = false;
        }

        // Ομαλή μετάβαση (~20 ms) σε μικρά κομμάτια, χωρίς "τρίξιμο"
        for (int start = 0; start < n; start += 32)
        {
            const int len = std::min (32, n - start);
            const float a = 1.0f - std::exp (-(float) len / (0.020f * (float) sr));
            bool changed = false;

            for (int k = 0; k < 4; ++k)
                if (now[k] != target[k])
                {
                    now[k] += a * (target[k] - now[k]);
                    if (std::abs (target[k] - now[k]) < 0.01f) now[k] = target[k];
                    changed = true;
                }
            if (changed) update();

            for (int c = 0; c < nch; ++c)
            {
                lowF.processBlock (d[c] + start, len, c);
                midF.processBlock (d[c] + start, len, c);
                highF.processBlock (d[c] + start, len, c);
            }
        }
    }

private:
    void update()
    {
        lowF.lowShelf (sr, 120.0, now[0]);
        midF.peak (sr, now[3], 0.8, now[1]);
        highF.highShelf (sr, 3000.0, now[2]);
    }

    Biquad lowF, midF, highF;
    double sr = 44100.0;
    float now[4] {};
    bool snap = true;
};