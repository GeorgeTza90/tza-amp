#pragma once
#include "CabIRs.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Τα built-in μικρόφωνα: τα IRs του CabIRs.h, με ανακάτεμα ανάλογα με το Position
class CabBank
{
public:
    void prepare (double sr)
    {
        const double ratio = sr / cabirs::sampleRate;
        taps = std::min (8192, (int) std::ceil (cabirs::length * ratio));
        const double cut = std::min (1.0, ratio), pi = 3.14159265358979;
        const int half = (int) std::ceil (16.0 / cut);

        for (int m = 0; m < cabirs::numMics; ++m)
            for (int p = 0; p < cabirs::numPositions; ++p)
            {
                auto& h = bank[m][p];
                h.assign ((size_t) taps, 0.0f);
                for (int i = 0; i < taps; ++i)
                {
                    // resampling από τα 48 kHz στο sample rate της κάρτας
                    const double t = i / ratio;
                    const int c = (int) t;
                    double v = 0.0;
                    for (int k = std::max (0, c - half); k <= std::min (cabirs::length - 1, c + half); ++k)
                    {
                        const double d = t - k;
                        if (std::abs (d) >= half) continue;
                        const double a = pi * cut * d;
                        const double sinc = std::abs (a) < 1.0e-9 ? 1.0 : std::sin (a) / a;
                        const double window = 0.5 + 0.5 * std::cos (pi * d / half);
                        v += cabirs::data[m][p][k] * cut * sinc * window;
                    }
                    h[(size_t) i] = (float) (v * cabirs::scale / ratio);
                }
            }
    }

    // Position 0..10: 0 = cone, 10 = capEdge (για να φτάνει ως το cap: 2.0f - pos / 5.0f).
    // Ο πίνακας γράφεται ανάποδα (για το FIR).
    void blend (int mic, float pos, std::vector<float>& out) const
    {
        mic = std::max (0, std::min (cabirs::numMics - 1, mic));
        const float x = std::max (0.0f, std::min (2.0f, 2.0f - pos / 10.0f));   // 0 = cap, 1 = capEdge, 2 = cone
        const int lo = std::min (1, (int) x);
        const float f = x - (float) lo;
        const float* a = bank[mic][lo].data();
        const float* b = bank[mic][lo + 1].data();
        for (int i = 0; i < taps; ++i)
            out[(size_t) (taps - 1 - i)] = a[i] + f * (b[i] - a[i]);
    }

    int taps = 0;

private:
    std::vector<float> bank[cabirs::numMics][cabirs::numPositions];
};

// Ένα μικρόφωνο: FIR με ομαλή μετάβαση όταν αλλάζει μικρόφωνο ή θέση
class CabMicFir
{
public:
    void prepare (int numTaps)
    {
        taps = numTaps;
        current.assign ((size_t) taps, 0.0f);
        next = current;
        history.assign ((size_t) taps * 2, 0.0f);
        write = 0; lastMic = -1; lastPos = -1.0f;
    }

    void process (const CabBank& bank, int mic, float pos, const float* in, float* out, int n) noexcept
    {
        const bool first = lastMic < 0;
        const bool changed = mic != lastMic || pos != lastPos;
        if (changed)
        {
            bank.blend (mic, pos, first ? current : next);
            lastMic = mic; lastPos = pos;
        }
        const bool fade = changed && ! first;

        for (int i = 0; i < n; ++i)
        {
            history[(size_t) write] = history[(size_t) (write + taps)] = in[i];
            const float* x = history.data() + write + 1;
            float y = dot (current.data(), x);
            if (fade) y += ((float) (i + 1) / (float) n) * (dot (next.data(), x) - y);
            out[i] = y;
            if (++write == taps) write = 0;
        }
        if (fade) current.swap (next);
    }

private:
    float dot (const float* h, const float* x) const noexcept
    {
        float s[8] {};
        int i = 0;
        for (; i + 8 <= taps; i += 8)
            for (int k = 0; k < 8; ++k) s[k] += h[i + k] * x[i + k];
        float sum = 0.0f;
        for (float v : s) sum += v;
        for (; i < taps; ++i) sum += h[i] * x[i];
        return sum;
    }

    std::vector<float> current, next, history;
    int taps = 0, write = 0, lastMic = -1;
    float lastPos = -1.0f;
};