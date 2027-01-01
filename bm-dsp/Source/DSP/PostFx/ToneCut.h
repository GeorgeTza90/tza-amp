#pragma once
#include <cmath>

// High cut για το knob "Tone": 1 = τελείως ανοιχτό, 0 = κόβει από τα 800 Hz
struct ToneCut
{
    void reset() { z1 = z2 = 0.0f; }

    void set (double sr, float tone) noexcept
    {
        if (tone >= 0.999f) { coef = 1.0f; return; }   // bypass
        const float hz = 800.0f * std::pow (25.0f, tone);
        coef = 1.0f - std::exp (-6.2831853f * hz / (float) sr);
    }

    float process (float x) noexcept
    {
        z1 += coef * (x - z1);
        z2 += coef * (z1 - z2);
        return z2;
    }

    float z1 = 0.0f, z2 = 0.0f, coef = 1.0f;
};