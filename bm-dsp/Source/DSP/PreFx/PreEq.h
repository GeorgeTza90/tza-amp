#pragma once
#include "../../Dsp.h"
#include <algorithm>
#include <cmath>

// Pre EQ (τύπου ParaEQ MKII Deluxe):
// HP -> low shelf -> 3 parametric μπάντες -> high shelf -> LP -> boost
struct PreEq
{
    struct Settings
    {
        float lowFreq = 120.0f,   lowGain = 0.0f,  lowQ = 1.0f;
        float midFreq = 800.0f,   midGain = 0.0f,  midQ = 1.0f;
        float highFreq = 3000.0f, highGain = 0.0f, highQ = 1.0f;
        float hpFreq = 10.0f,     lpFreq = 22000.0f;
        float lowShelf = 0.0f,    highShelf = 0.0f;
        float boost = 0.0f;       // dB, 0 όταν ο διακόπτης του boost είναι κλειστός
    };

    void prepare (double rate)
    {
        sr = rate;
        reset();
    }

    void reset()
    {
        hpF.reset(); lowShelfF.reset(); lowF.reset(); midF.reset();
        highF.reset(); highShelfF.reset(); lpF.reset();
        snap = true;
    }

    void process (float* const* d, int nch, int n, const Settings& s) noexcept
    {
        const float target[numValues] { s.lowFreq,  s.lowGain,  s.lowQ,
                                        s.midFreq,  s.midGain,  s.midQ,
                                        s.highFreq, s.highGain, s.highQ,
                                        s.hpFreq,   s.lpFreq,
                                        s.lowShelf, s.highShelf,
                                        s.boost };

        // Μετά από reset πάμε κατευθείαν στις τιμές των knobs
        if (snap)
        {
            for (int k = 0; k < numValues; ++k) now[k] = target[k];
            update();
            gain = dsp_util::dbToLin (now[boostIx]);
            snap = false;
        }

        // Ομαλή μετάβαση (~20 ms) σε μικρά κομμάτια, χωρίς "τρίξιμο"
        for (int start = 0; start < n; start += 32)
        {
            const int len = std::min (32, n - start);
            const float a = 1.0f - std::exp (-(float) len / (0.020f * (float) sr));
            bool changed = false;

            for (int k = 0; k < numValues; ++k)
                if (now[k] != target[k])
                {
                    now[k] += a * (target[k] - now[k]);
                    if (std::abs (target[k] - now[k]) < 0.01f) now[k] = target[k];
                    changed = true;
                }
            if (changed) update();

            const float nextGain = dsp_util::dbToLin (now[boostIx]);
            const float step = (nextGain - gain) / (float) len;

            for (int c = 0; c < nch; ++c)
            {
                float* x = d[c] + start;

                if (hpOn) hpF.processBlock (x, len, c);
                lowShelfF.processBlock (x, len, c);
                lowF.processBlock (x, len, c);
                midF.processBlock (x, len, c);
                highF.processBlock (x, len, c);
                highShelfF.processBlock (x, len, c);
                if (lpOn) lpF.processBlock (x, len, c);

                for (int i = 0; i < len; ++i)
                    x[i] *= gain + step * (float) (i + 1);
            }
            gain = nextGain;
        }
    }

private:
    static constexpr int numValues = 14;
    static constexpr int boostIx = 13;

    void update()
    {
        // Στα άκρα των knobs τα HP/LP βγαίνουν εντελώς εκτός
        hpOn = now[9] > 10.5f;
        lpOn = now[10] < 21900.0f;
        if (hpOn) hpF.highpass (sr, now[9]); else hpF.reset();
        if (lpOn) lpF.lowpass (sr, now[10]); else lpF.reset();

        // Χαμηλό Q στα shelves για απαλή κλίση τύπου Baxandall
        lowShelfF.lowShelf (sr, 200.0, now[11], 0.5);
        highShelfF.highShelf (sr, 1000.0, now[12], 0.5);

        lowF.peak (sr, now[0], now[2], now[1]);
        midF.peak (sr, now[3], now[5], now[4]);
        highF.peak (sr, now[6], now[8], now[7]);
    }

    Biquad hpF, lowShelfF, lowF, midF, highF, highShelfF, lpF;
    double sr = 44100.0;
    float now[numValues] {};
    float gain = 1.0f;
    bool hpOn = false, lpOn = false;
    bool snap = true;
};