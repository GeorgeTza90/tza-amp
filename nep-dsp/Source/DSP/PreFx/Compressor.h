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
        const float det = useScHp ? scHp.process (detector, 0) : detector;
        const float level = 20.0f * std::log10 (std::abs (det) + 1.0e-6f);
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
    bool useScHp = true;
    double fs = 48000.0;
    float thresh = -20.0f, slope = 0.75f, att = 0.0f, rel = 0.0f, gr = 0.0f;
};

// 3 μπάντες (Low / Mid / High) με Linkwitz-Riley 24 dB/oct
struct MultibandCompressor
{
    static constexpr double kLowSplit = 200.0, kHighSplit = 2000.0;

    void prepare (double rate)
    {
        for (int k = 0; k < 2; ++k)
        {
            lp1[k].lowpass (rate, kLowSplit);   hp1[k].highpass (rate, kLowSplit);
            lp2[k].lowpass (rate, kHighSplit);  hp2[k].highpass (rate, kHighSplit);
            apLp[k].lowpass (rate, kHighSplit); apHp[k].highpass (rate, kHighSplit);
        }
        for (int b = 0; b < 3; ++b)
        {
            comp[b].useScHp = false;   // αλλιώς η low μπάντα δεν θα συμπιεζόταν σωστά
            comp[b].prepare (rate);
            makeup[b].reset (rate, 0.02);
        }
        reset();
    }

    void reset()
    {
        for (int k = 0; k < 2; ++k)
        {
            lp1[k].reset(); hp1[k].reset(); lp2[k].reset(); hp2[k].reset();
            apLp[k].reset(); apHp[k].reset();
        }
        for (auto& c : comp) c.reset();
        snap = true;
    }

    // thresh και makeupDb: { low, mid, high }
    void set (const float (&thresh)[3], const float (&makeupDb)[3],
              float ratio, float attackMs, float releaseMs)
    {
        for (int b = 0; b < 3; ++b)
        {
            comp[b].set (thresh[b], ratio, attackMs, releaseMs);
            const float g = dsp_util::dbToLin (makeupDb[b]);
            if (snap) makeup[b].setCurrentAndTargetValue (g);
            else      makeup[b].setTargetValue (g);
        }
        snap = false;
    }

    void process (float* const* d, int nch, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float band[3][2] {};

            for (int c = 0; c < nch; ++c)
            {
                const float x = d[c][i];
                const float low  = lp1[1].process (lp1[0].process (x, c), c);
                const float rest = hp1[1].process (hp1[0].process (x, c), c);

                // Διόρθωση φάσης στη low, για να αθροίζονται επίπεδα
                band[0][c] = apLp[1].process (apLp[0].process (low, c), c)
                           + apHp[1].process (apHp[0].process (low, c), c);
                band[1][c] = lp2[1].process (lp2[0].process (rest, c), c);
                band[2][c] = hp2[1].process (hp2[0].process (rest, c), c);
            }

            float out[2] { 0.0f, 0.0f };
            for (int b = 0; b < 3; ++b)
            {
                const float det = nch > 1 ? 0.5f * (band[b][0] + band[b][1]) : band[b][0];
                const float g = comp[b].process (det) * makeup[b].getNextValue();
                for (int c = 0; c < nch; ++c) out[c] += band[b][c] * g;
            }

            for (int c = 0; c < nch; ++c) d[c][i] = out[c];
        }
    }

private:
    Biquad lp1[2], hp1[2], lp2[2], hp2[2], apLp[2], apHp[2];
    StudioCompressor comp[3];
    juce::SmoothedValue<float> makeup[3];
    bool snap = true;
};