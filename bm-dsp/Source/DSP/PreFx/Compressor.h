#pragma once
#include "../../Stage.h"
#include "../../Dsp.h"
#include <cmath>

// Διαφανής studio compressor: soft knee, sidechain high-pass, stereo link
struct StudioCompressor
{
    void prepare (double rate)
    {
        fs = rate;
        scHp.highpass (fs, 100.0);
        reset();
    }

    void reset() { scHp.reset(); gr = 0.0f; }

    void set (float threshDb, float ratio, float attackMs, float releaseMs)
    {
        thresh = threshDb;
        slope = 1.0f - 1.0f / ratio;
        att = std::exp (-1.0f / (0.001f * attackMs * (float) fs));
        rel = std::exp (-1.0f / (0.001f * releaseMs * (float) fs));
    }

    // Επιστρέφει το γραμμικό gain για το δείγμα ανίχνευσης
    float process (float detector) noexcept
    {
        const float level = 20.0f * std::log10 (std::abs (scHp.process (detector, 0)) + 1.0e-6f);
        const float over = level - thresh;
        constexpr float knee = 6.0f;

        float target = 0.0f;                 // μείωση σε dB
        if (over >= knee * 0.5f)
            target = slope * over;
        else if (over > -knee * 0.5f)
            target = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);

        const float c = target > gr ? att : rel;
        gr = c * gr + (1.0f - c) * target;
        return std::pow (10.0f, -gr / 20.0f);
    }

    Biquad scHp;
    double fs = 48000.0;
    float thresh = -20.0f, slope = 0.75f, att = 0.0f, rel = 0.0f, gr = 0.0f;
};