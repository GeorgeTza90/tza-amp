#pragma once
#include <array>
#include <atomic>
#include <vector>
#include <cmath>

// Ο audio thread γράφει δείγματα σε ring buffer (χωρίς locks/allocations).
// Ο GUI thread καλεί detect() περιοδικά (YIN pitch detection).
class Tuner
{
public:
    void push (const float* data, int n) noexcept
    {
        int w = writePos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
            ring[(size_t) ((w + i) & mask)] = data[i];
        writePos.store ((w + n) & mask, std::memory_order_release);
    }

    // Επιστρέφει συχνότητα σε Hz, ή 0 αν δεν βρέθηκε ήχος/τονικότητα.
    float detect (double sampleRate) const
    {
        constexpr int W = 2048;
        const int tauMax = std::min ((int) (sampleRate / 60.0), size - W - 1);
        const int tauMin = std::max (2, (int) (sampleRate / 1000.0));
        if (tauMax <= tauMin) return 0.0f;

        std::vector<float> buf ((size_t) size);
        const int w = writePos.load (std::memory_order_acquire);
        for (int i = 0; i < size; ++i)
            buf[(size_t) i] = ring[(size_t) ((w + i) & mask)];   // παλιότερο -> νεότερο

        const float* x = buf.data() + (size - W - tauMax);

        double energy = 0.0;
        for (int i = 0; i < W; ++i) energy += (double) x[i] * x[i];
        if (std::sqrt (energy / W) < 0.003) return 0.0f;          // σιωπή

        std::vector<float> cmnd ((size_t) tauMax + 2, 1.0f);
        double running = 0.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double d = 0.0;
            for (int j = 0; j < W; ++j)
            {
                const double diff = (double) x[j] - x[j + tau];
                d += diff * diff;
            }
            running += d;
            cmnd[(size_t) tau] = running > 0.0 ? (float) (d * tau / running) : 1.0f;
        }

        int tau = -1;
        for (int t = tauMin; t <= tauMax; ++t)
            if (cmnd[(size_t) t] < 0.15f)
            {
                while (t + 1 <= tauMax && cmnd[(size_t) t + 1] < cmnd[(size_t) t]) ++t;
                tau = t;
                break;
            }
        if (tau < 0) return 0.0f;

        double tauF = tau;
        if (tau > 1 && tau < tauMax)
        {
            const double s0 = cmnd[(size_t) tau - 1], s1 = cmnd[(size_t) tau], s2 = cmnd[(size_t) tau + 1];
            const double denom = 2.0 * (s0 - 2.0 * s1 + s2);
            if (denom != 0.0) tauF += (s0 - s2) / denom;
        }
        return (float) (sampleRate / tauF);
    }

private:
    static constexpr int size = 8192;
    static constexpr int mask = size - 1;
    std::array<float, size> ring {};
    std::atomic<int> writePos { 0 };
};
