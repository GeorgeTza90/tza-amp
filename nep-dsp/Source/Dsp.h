#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace dsp_util
{
    inline float dbToLin (float db) { return std::pow (10.0f, db / 20.0f); }
}

// Μικρό biquad (RBJ). Υπολογίζει συντελεστές επί τόπου, χωρίς allocations (ασφαλές για audio thread).
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] { 0, 0 }, z2[2] { 0, 0 };

    void reset() { for (int c = 0; c < 2; ++c) z1[c] = z2[c] = 0.0f; }

    inline float process (float x, int ch) noexcept
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }

    void processBlock (float* d, int n, int ch) noexcept
    {
        for (int i = 0; i < n; ++i) d[i] = process (d[i], ch);
    }

    void lowpass (double fs, double f, double q = 0.7071)
    {
        double c, s; trig (fs, f, c, s);
        const double al = s / (2.0 * q);
        setRaw ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (double fs, double f, double q = 0.7071)
    {
        double c, s; trig (fs, f, c, s);
        const double al = s / (2.0 * q);
        setRaw ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandpass (double fs, double f, double q)
    {
        double c, s; trig (fs, f, c, s);
        const double al = s / (2.0 * q);
        setRaw (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double fs, double f, double q, double gainDb)
    {
        double c, s; trig (fs, f, c, s);
        const double A = std::pow (10.0, gainDb / 40.0), al = s / (2.0 * q);
        setRaw (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double fs, double f, double gainDb, double q = 0.7071)
    {
        double c, s; trig (fs, f, c, s);
        const double A = std::pow (10.0, gainDb / 40.0), sq = 2.0 * std::sqrt (A) * (s / (2.0 * q));
        setRaw (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (double fs, double f, double gainDb, double q = 0.7071)
    {
        double c, s; trig (fs, f, c, s);
        const double A = std::pow (10.0, gainDb / 40.0), sq = 2.0 * std::sqrt (A) * (s / (2.0 * q));
        setRaw (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }

private:
    static void trig (double fs, double f, double& c, double& s)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double w = 2.0 * juce::MathConstants<double>::pi * f / fs;
        c = std::cos (w); s = std::sin (w);
    }
    void setRaw (double nb0, double nb1, double nb2, double a0, double na1, double na2)
    {
        b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0);
        a1 = (float) (na1 / a0); a2 = (float) (na2 / a0);
    }
};
