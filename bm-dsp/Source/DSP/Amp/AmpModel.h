#pragma once

// Καθαρό C++ (χωρίς JUCE): νευρωνικό μοντέλο ενισχυτή και μετατροπή sample rate.

#include "AmpWeights.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace ampmodel
{
inline constexpr double modelRate = 48000.0;

class Lstm
{
public:
    struct State { float h[hidden] {}; float c[hidden] {}; };

    float process (const Weights& m, State& s, float x) const noexcept
    {
        const float in = 4.0f * x;              // ίδια κλίμακα με την εκπαίδευση
        float g[4 * hidden];

        for (int r = 0; r < 4 * hidden; ++r)
        {
            float a = m.b[r] + m.w[r][0] * in;
            for (int j = 0; j < hidden; ++j)
                a += m.w[r][j + 1] * s.h[j];
            g[r] = a;
        }

        float y = m.headB;
        for (int j = 0; j < hidden; ++j)
        {
            const float i = 0.5f + 0.5f * fastTanh (0.5f * g[j]);
            const float f = 0.5f + 0.5f * fastTanh (0.5f * g[hidden + j]);
            const float u = fastTanh (g[2 * hidden + j]);
            const float o = 0.5f + 0.5f * fastTanh (0.5f * g[3 * hidden + j]);

            s.c[j] = f * s.c[j] + i * u;
            s.h[j] = o * fastTanh (s.c[j]);
            y += m.headW[j] * s.h[j];
        }
        return y * m.gain;
    }

private:
    static float fastTanh (float x) noexcept
    {
        x = std::max (-4.97f, std::min (4.97f, x));
        const float x2 = x * x;
        return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)))
                 / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
    }
};

// Windowed-sinc resampler. Η μνήμη δεσμεύεται μόνο στο prepare().
class Resampler
{
public:
    static constexpr int half = 24, taps = 2 * half, phases = 512;

    void prepare (double inRate, double outRate)
    {
        step = inRate / outRate;
        const double cut = 0.95 * std::min (1.0, outRate / inRate);
        const double pi = 3.14159265358979323846;
        table.assign ((size_t) (phases + 1) * taps, 0.0f);

        for (int p = 0; p <= phases; ++p)
        {
            double sum = 0.0, v[taps];
            for (int k = 0; k < taps; ++k)
            {
                const double t = k - (half - 1) - (double) p / phases;
                const double a = pi * cut * t;
                const double sinc = std::abs (a) < 1.0e-9 ? 1.0 : std::sin (a) / a;
                const double win = 0.42 + 0.5 * std::cos (pi * t / half)
                                        + 0.08 * std::cos (2.0 * pi * t / half);
                v[k] = sinc * win;
                sum += v[k];
            }
            for (int k = 0; k < taps; ++k)
                table[(size_t) p * taps + (size_t) k] = (float) (v[k] / sum);
        }
        reset();
    }

    void reset() noexcept
    {
        std::fill (std::begin (ring), std::end (ring), 0.0f);
        write = 0;
        pos = 0.0;
    }

    // Δίνει ένα δείγμα εισόδου, καλεί το emit() για κάθε δείγμα εξόδου.
    template <typename Emit>
    void push (float x, Emit&& emit) noexcept
    {
        ring[write] = ring[write + taps] = x;
        write = (write + 1) % taps;

        while (pos < 1.0)
        {
            const double fp = pos * phases;
            const int p = (int) fp;
            const float mix = (float) (fp - p);
            const float* a = &table[(size_t) p * taps];
            const float* b = a + taps;
            float y = 0.0f;
            for (int k = 0; k < taps; ++k)
                y += ring[write + k] * (a[k] + mix * (b[k] - a[k]));
            emit (y);
            pos += step;
        }
        pos -= 1.0;
    }

private:
    std::vector<float> table;
    float ring[2 * taps] {};
    int write = 0;
    double pos = 0.0, step = 1.0;
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void set (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }

    static double omega (double f) noexcept { return 2.0 * 3.14159265358979323846 * f / modelRate; }

    void peak (double f, double q, double db) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = omega (f), c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    void shelf (double f, double db, bool high) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = omega (f), c = std::cos (w);
        const double k = 2.0 * std::sqrt (A) * std::sin (w) / std::sqrt (2.0);
        const double s = high ? -1.0 : 1.0;
        set (A * ((A + 1) - s * (A - 1) * c + k),
             s * 2 * A * ((A - 1) - s * (A + 1) * c),
             A * ((A + 1) - s * (A - 1) * c - k),
             (A + 1) + s * (A - 1) * c + k,
             -s * 2 * ((A - 1) + s * (A + 1) * c),
             (A + 1) + s * (A - 1) * c - k);
    }
};

// Το σήμα στα 48 kHz: tight -> μοντέλο -> DC blocker -> EQ.
class AmpCore
{
public:
    struct Controls
    {
        float inGain = 1, outGain = 1;
        float tightDb = 0, lowDb = 0, midDb = 0, highDb = 0, presDb = 0, resDb = 0;
        float trimLowHz = 110, trimLowDb = 0, trimMidHz = 450, trimMidDb = 0;
    };

    void prepare() noexcept
    {
        // Υπολογίζει μία φορά την κατάσταση ηρεμίας κάθε καναλιού (αποφεύγει "ντουπ").
        for (int ch = 0; ch < 3; ++ch)
        {
            rest[ch] = {};
            float y = 0;
            for (int n = 0; n < 9600; ++n)
                y = lstm.process (weights[ch], rest[ch], 0.0f);
            restOut[ch] = y;
        }
        setChannel (channel);
    }

    void setChannel (int ch) noexcept
    {
        channel = ch;
        state = rest[ch];
        dcX = restOut[ch];
        dcY = 0;
        for (auto* f : { &tight, &low, &mid, &high, &pres, &res, &trimLow, &trimMid })
            f->reset();
    }

    int getChannel() const noexcept { return channel; }

    void setEq (const Controls& c) noexcept
    {
        tight.shelf (150.0, c.tightDb, false);
        low.shelf (110.0, c.lowDb, false);
        mid.peak (497.0, 0.7, c.midDb);
        high.shelf (2200.0, c.highDb, true);
        pres.shelf (4500.0, c.presDb, true);
        res.shelf (90.0, c.resDb, false);
        trimLow.shelf (c.trimLowHz, c.trimLowDb, false);
        trimMid.peak (c.trimMidHz, 0.9, c.trimMidDb);
    }

    float process (float x, float inGain, float outGain) noexcept
    {
        const float m = lstm.process (weights[channel], state, tight.process (x) * inGain);
        dcY = m - dcX + 0.9987f * dcY;      // περίπου 10 Hz
        dcX = m;
        float y = low.process (dcY);
        y = mid.process (y);
        y = high.process (y);
        y = pres.process (y);
        y = res.process (y);
        y = trimLow.process (y);
        y = trimMid.process (y);
        return y * outGain;
    }

private:
    Lstm lstm;
    Lstm::State state, rest[3];
    float restOut[3] {};
    Biquad tight, low, mid, high, pres, res, trimLow, trimMid;
    float dcX = 0, dcY = 0;
    int channel = 2;
};

// Όλη η αλυσίδα σε όποιο sample rate έχει ο host.
class Amp
{
public:
    AmpCore core;

    void prepare (double hostRate)
    {
        direct = std::abs (hostRate - modelRate) < 1.0;
        core.prepare();
        latency = 0;
        fifo.assign (fifoSize, 0.0f);
        head = tail = 0;

        if (! direct)
        {
            toModel.prepare (hostRate, modelRate);
            toHost.prepare (modelRate, hostRate);
            const int prime = (int) std::ceil (hostRate / modelRate) + 2;
            tail = prime;
            latency = (int) std::lround (Resampler::half + Resampler::half * hostRate / modelRate) + prime;
        }
    }

    int getLatency() const noexcept { return latency; }

    void process (float* d, int n, float inGain, float inStep, float outGain, float outStep) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            inGain += inStep;
            outGain += outStep;

            if (direct)
            {
                d[i] = core.process (d[i], inGain, outGain);
                continue;
            }

            toModel.push (d[i], [&] (float x)
            {
                toHost.push (core.process (x, inGain, outGain), [&] (float y)
                {
                    fifo[(size_t) tail] = y;
                    tail = (tail + 1) % fifoSize;
                });
            });

            d[i] = 0.0f;
            if (head != tail)
            {
                d[i] = fifo[(size_t) head];
                head = (head + 1) % fifoSize;
            }
        }
    }

private:
    static constexpr int fifoSize = 256;
    Resampler toModel, toHost;
    std::vector<float> fifo;
    int head = 0, tail = 0, latency = 0;
    bool direct = true;
};
}