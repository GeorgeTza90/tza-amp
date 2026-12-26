#pragma once
#include "../../Dsp.h"

// Μοντέλο μικροφώνου καμπίνας: δυναμικό ή ribbon, με θέση 0-10
struct Mic
{
    Biquad hp, low, pres, lp1, lp2;
    float lastPos = -1.0f;

    void reset() { hp.reset(); low.reset(); pres.reset(); lp1.reset(); lp2.reset(); lastPos = -1.0f; }

    void setup (double sr, float pos, bool ribbon)
    {
        if (pos == lastPos) return;
        lastPos = pos;
        const double t = pos / 10.0;

        if (! ribbon)
        {
            hp.highpass (sr, 80.0); low.peak (sr, 110.0, 1.2, 3.0);
            pres.peak (sr, 3500.0, 1.0, 5.0 * (1.0 - 0.7 * t));
            lp1.lowpass (sr, 7000.0 * (1.0 - 0.45 * t)); lp2.lowpass (sr, 7500.0 * (1.0 - 0.45 * t));
        }
        else
        {
            hp.highpass (sr, 70.0); low.peak (sr, 140.0, 1.0, 4.0);
            pres.peak (sr, 2500.0, 0.9, -2.0);
            lp1.lowpass (sr, 4600.0 * (1.0 - 0.35 * t)); lp2.lowpass (sr, 5200.0 * (1.0 - 0.35 * t));
        }
    }

    float process (float x) noexcept
    {
        x = hp.process (x, 0); x = low.process (x, 0); x = pres.process (x, 0);
        return lp2.process (lp1.process (x, 0), 0);
    }
};