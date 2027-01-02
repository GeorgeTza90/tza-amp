#pragma once
#include "../../Dsp.h"
#include "DelayBuf.h"
#include "ToneCut.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// Tape delay (ύφος Space Echo) με ping-pong και ξεχωριστό χρόνο L/R.
// Φίλτρα και κορεσμός εφαρμόζονται από την ΠΡΩΤΗ επανάληψη και σωρεύονται σε κάθε γύρο.
struct TapeDelay
{
    static constexpr float kToneHz    = 3800.0f;  // πιο χαμηλά = πιο σκούρες επαναλήψεις
    static constexpr float kLowCutHz  = 110.0f;   // πιο ψηλά = λιγότερα μπάσα στις επαναλήψεις
    static constexpr float kDrive     = 2.5f;     // κορεσμός ταινίας (1 = σχεδόν καθαρό)
    static constexpr float kBias      = 0.15f;    // ασυμμετρία -> ζεστές άρτιες αρμονικές
    static constexpr float kWowMs     = 0.60f;    // αργό "κούνημα" του τόνου
    static constexpr float kFlutterMs = 0.05f;    // γρήγορο τρέμουλο
    static constexpr float kDriftMs   = 0.25f;    // τυχαία αστάθεια μοτέρ

    void prepare (double rate, float timeLMs, float timeRMs)
    {
        sr = rate;
        smooth = 1.0f - std::exp (-1.0f / (0.150f * (float) sr));
        driftCoef = 1.0f - std::exp (-6.2831853f * 1.5f / (float) sr);
        for (int c = 0; c < 2; ++c)
        {
            echo[c].prepare (10.0 * sr);   // έως 10 s, για 1/1. σε αργό tempo
            fbLp[c].lowpass (sr, kToneHz); fbHp[c].highpass (sr, kLowCutHz);
        }
        reset (timeLMs, timeRMs);
    }

    void reset (float timeLMs, float timeRMs)
    {
        for (int c = 0; c < 2; ++c) { echo[c].reset(); fbLp[c].reset(); fbHp[c].reset(); toneCut[c].reset(); }
        timeL = (float) (timeLMs * 0.001 * sr);
        timeR = (float) (timeRMs * 0.001 * sr);
        wowPhase = flutterPhase = drift = driftSlow = 0.0f;
    }

    void process (float* L, float* R, int n, float timeLMs, float timeRMs, float fb, float mix, bool pingPong, float tone) noexcept
    {
        for (auto& t : toneCut) t.set (sr, tone);
        const float targetL = (float) (timeLMs * 0.001 * sr);
        const float targetR = (float) (timeRMs * 0.001 * sr);
        const bool cross = R != nullptr && pingPong;
        const float msToSamples = 0.001f * (float) sr;

        for (int i = 0; i < n; ++i)
        {
            timeL += smooth * (targetL - timeL);
            timeR += smooth * (targetR - timeR);
            const float mod = msToSamples * modulationMs();   // ίδιο "μοτέρ" και στις δύο πλευρές
            const float tl = std::max (1.0f, timeL + mod);
            const float tr = std::max (1.0f, timeR + mod);

            const float wl = tape (echo[0].read (tl), 0);
            const float wr = R != nullptr ? tape (echo[1].read (tr), 1) : 0.0f;

            if (cross)
            {
                echo[0].push (0.5f * (L[i] + R[i]) + wr * fb);
                echo[1].push (wl * fb);
            }
            else
            {
                echo[0].push (L[i] + wl * fb);
                if (R != nullptr) echo[1].push (R[i] + wr * fb);
            }
            L[i] += toneCut[0].process (wl) * mix;
            if (R != nullptr) R[i] += toneCut[1].process (wr) * mix;
        }
    }

private:
    float tape (float x, int c) noexcept
    {
        x = fbLp[c].process (x, 0);
        static const float offset = std::tanh (kBias);
        static const float norm = kDrive * (1.0f - offset * offset);
        x = (std::tanh (kDrive * x + kBias) - offset) / norm;
        return fbHp[c].process (x, 0);   // κόβει και το DC του bias
    }

    float modulationMs() noexcept
    {
        wowPhase     += 0.7f / (float) sr; if (wowPhase >= 1.0f)     wowPhase -= 1.0f;
        flutterPhase += 6.3f / (float) sr; if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;

        seed = seed * 1664525u + 1013904223u;
        const float noise = (float) (seed >> 8) * (2.0f / 16777216.0f) - 1.0f;
        drift     += driftCoef * (noise - drift);
        driftSlow += driftCoef * (drift - driftSlow);

        // ο θόρυβος μετά τα φίλτρα είναι πολύ μικρός, γι' αυτό ενισχύεται
        const float random = std::max (-1.0f, std::min (1.0f, driftSlow * 100.0f));

        return kWowMs * std::sin (6.2831853f * wowPhase)
             + kFlutterMs * std::sin (6.2831853f * flutterPhase)
             + kDriftMs * random;
    }

    DelayBuf echo[2];
    Biquad fbLp[2], fbHp[2];
    ToneCut toneCut[2];
    double sr = 44100.0;
    float timeL = 1.0f, timeR = 1.0f, smooth = 0.0f, wowPhase = 0.0f, flutterPhase = 0.0f,
          drift = 0.0f, driftSlow = 0.0f, driftCoef = 0.0f;
    std::uint32_t seed = 12345u;
};