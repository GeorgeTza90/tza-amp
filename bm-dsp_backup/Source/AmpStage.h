#pragma once
#include "Stage.h"
#include "Dsp.h"
#include <algorithm>
#include <cmath>

// Μοντέλο εμπνευσμένο από τον EVH 5150 III.
// Lead: ρυθμισμένο πάνω σε δείγματα DI/RA (όλα τα knobs = 5).
// Clean / Crunch: προσωρινά, ΧΩΡΙΣ καλιμπράρισμα.
// Έξοδος χωρίς καμπίνα (ακολουθεί το CabStage).
class AmpStage : public Stage
{
public:
    explicit AmpStage (APVTS& a)
    {
        const char* ids[numKnobs] { "ampPreGain", "ampTight", "ampLow", "ampMid", "ampHigh",
                                    "ampPostGain", "ampResonance", "ampPresence", "ampMaster" };
        for (int k = 0; k < numKnobs; ++k)
            params[k] = a.getRawParameterValue (ids[k]);
        channelParam = a.getRawParameterValue ("ampChannel");
    }

    void prepare (const juce::dsp::ProcessSpec& spec) override
    {
        maxChunk = juce::jlimit (1, 32, (int) spec.maximumBlockSize);
        fsOs = spec.sampleRate * 4.0;
        smoothing = (float) (1.0 - std::exp (-(double) maxChunk / (0.02 * spec.sampleRate)));

        os.initProcessing ((size_t) maxChunk);
        os.reset();

        for (int k = 0; k < numKnobs; ++k)
            knob[k] = params[k]->load();

        channel = readChannel();
        resetFilters();
        update();
        g1 = t1; g2 = t2; g3 = t3; pd = tPd; out = tOut;
    }

    int getLatencySamples() const override
    {
        return (int) std::lround (os.getLatencyInSamples());
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int total = buffer.getNumSamples();
        if (total == 0 || buffer.getNumChannels() == 0)
            return;

        juce::dsp::AudioBlock<float> full (buffer.getArrayOfWritePointers(), 1, (size_t) total);

        for (int start = 0; start < total; start += maxChunk)
        {
            const int len = std::min (maxChunk, total - start);
            bool changed = false;

            const int ch = readChannel();
            if (ch != channel) { channel = ch; resetFilters(); changed = true; }

            for (int k = 0; k < numKnobs; ++k)
            {
                const float target = params[k]->load();
                if (std::abs (target - knob[k]) > 1.0e-3f)
                {
                    knob[k] += smoothing * (target - knob[k]);
                    changed = true;
                }
            }
            if (changed) update();

            auto block = full.getSubBlock ((size_t) start, (size_t) len);
            auto up = os.processSamplesUp (block);
            render (up.getChannelPointer (0), (int) up.getNumSamples());
            os.processSamplesDown (block);
        }
    }

private:
    enum { kGain, kTight, kLow, kMid, kHigh, kVolume, kRes, kPres, kMaster, numKnobs };

    struct Voicing
    {
        float g1, g2, g3;            // κέρδος σταδίων (dB)
        float hp1, hp2, hp3;         // high-pass πριν από κάθε στάδιο (Hz)
        float lp1, lp2;              // low-pass μετά τα στάδια 1, 2 (Hz)
        float low, mid, high, pres, res;  // βασικό EQ (dB)
        float outDb;
        int stages;
    };

    // Όνομα	Τι κάνει	Lead
    // g1	Gain 1ου σταδίου (dB). Το αλλάζει και το knob Pre Gain.	14.77
    // g2	Gain 2ου σταδίου (dB)	40.03
    // g3	Gain 3ου σταδίου (dB)	19.17
    // hp1	Κόβει χαμηλά πριν το 1ο στάδιο (Hz). Το αλλάζει το knob Tight.	92.1
    // hp2	Κόβει χαμηλά πριν το 2ο στάδιο (Hz)	396.1
    // hp3	Κόβει χαμηλά πριν το 3ο στάδιο (Hz)	30
    // lp1	Κόβει υψηλά πριν το 2ο στάδιο (Hz)	3355
    // lp2	Κόβει υψηλά πριν το 3ο στάδιο (Hz)	3013
    // low	EQ χαμηλών, από τα 110 Hz και κάτω (dB)	10.40
    // mid	EQ μεσαίων γύρω στα 500 Hz (dB)	−11.11
    // high	EQ υψηλών, από τα 2.2 kHz και πάνω (dB)	−1.31
    // pres	Presence, από τα 4.5 kHz και πάνω (dB)	6.94
    // res	Resonance, πολύ χαμηλά, γύρω στα 90 Hz και κάτω (dB)	−3.91
    // outDb	Τελική ένταση του καναλιού (dB)	−18.09
    // stages	Πόσα στάδια gain χρησιμοποιούνται	3

    static constexpr Voicing voicing[3]
    {
        // g1     g2      g3      hp1    hp2     hp3     lp1      lp2        low      mid      high   pres    res    outDB    Stages
        { 10.0f,  0.0f,   0.0f,   60.0f, 488.0f,  30.0f,  12000.0f, 12000.0f, 3.0f,   2.0f,   5.0f,  10.0f,   2.0f,  -0.0f,  1 },              // Clean
        { 14.8f,  37.0f,  14.0f,  72.0f, 340.0f, 30.0f,  4500.0f,  4000.0f,  6.0f,   -8.0f,   -1.0f,  5.0f,   0.0f,  -18.5f,  3 },             // Crunch
        { 14.77f, 40.03f, 19.17f, 72.0f, 396.1f, 30.0f,  3355.0f,  3013.0f,  10.40f, -10.0f,  -1.31f, 6.4f,  -3.91f, -18.09f, 3 }             // Lead (fitted)
    };

    int readChannel() const { return juce::jlimit (0, 2, (int) channelParam->load()); }

    void resetFilters()
    {
        for (auto* f : { &pre1, &post1, &pre2, &post2, &pre3, &dcBlock, &lowF, &midF,
                         &highF, &focusF, &presF, &resF, &topF })
            f->reset();
    }

    // Όλα τα knobs δρουν σχετικά με τη θέση 5.
    void update()
    {
        const auto& v = voicing[channel];
        auto off = [this] (int k) { return knob[k] - 5.0f; };

        t1 = dsp_util::dbToLin (v.g1 + 4.0f * off (kGain));
        t2 = dsp_util::dbToLin (v.g2);
        t3 = dsp_util::dbToLin (v.g3);
        tPd = dsp_util::dbToLin (-11.99f + 2.0f * off (kMaster));
        tOut = dsp_util::dbToLin (v.outDb + 2.4f * off (kVolume)) * knob[kMaster] / 5.0f;

        pre1.highpass (fsOs, v.hp1 * std::pow (2.0, off (kTight) / 2.5));
        post1.lowpass (fsOs, v.lp1);
        pre2.highpass (fsOs, v.hp2);
        post2.lowpass (fsOs, v.lp2);
        pre3.highpass (fsOs, v.hp3);
        dcBlock.highpass (fsOs, 30.0);

        lowF.lowShelf (fsOs, 110.0, v.low + 2.4f * off (kLow));
        midF.peak (fsOs, 497.0, 0.7, v.mid + 2.4f * off (kMid));
        highF.highShelf (fsOs, 2200.0, v.high + 2.4f * off (kHigh));
        focusF.peak (fsOs, 2065.0, 1.0, 1.13);
        presF.highShelf (fsOs, 4500.0, v.pres + 1.6f * off (kPres));
        resF.lowShelf (fsOs, 90.0, v.res + 1.6f * off (kRes));
        topF.lowpass (fsOs, 8588.0);
    }

    void render (float* d, int n) noexcept
    {
        const float inv = 1.0f / (float) n;
        const float d1 = (t1 - g1) * inv, d2 = (t2 - g2) * inv, d3 = (t3 - g3) * inv;
        const float dPd = (tPd - pd) * inv, dOut = (tOut - out) * inv;
        const float bias1 = -0.193f, bias2 = -0.015f;
        const float comp1 = std::tanh (bias1), comp2 = std::tanh (bias2);
        const int stages = voicing[channel].stages;

        for (int i = 0; i < n; ++i)
        {
            g1 += d1; g2 += d2; g3 += d3; pd += dPd; out += dOut;

            float x = pre1.process (d[i], 0);
            x = std::tanh (x * g1 + bias1) - comp1;

            if (stages >= 2)
            {
                x = post1.process (pre2.process (x, 0), 0);
                x = std::tanh (x * g2 + bias2) - comp2;
            }
            if (stages >= 3)
            {
                x = post2.process (pre3.process (x, 0), 0);
                x = std::tanh (x * g3);
            }

            x = dcBlock.process (x, 0);
            x = lowF.process (x, 0);
            x = midF.process (x, 0);
            x = highF.process (x, 0);
            x = focusF.process (x, 0);
            x = presF.process (x, 0);
            x = resF.process (x, 0);
            x = topF.process (x, 0);

            d[i] = std::tanh (x * pd) * out;   // power amp
        }
        g1 = t1; g2 = t2; g3 = t3; pd = tPd; out = tOut;
    }

    juce::dsp::Oversampling<float> os {
        1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };

    Biquad pre1, post1, pre2, post2, pre3, dcBlock, lowF, midF, highF, focusF, presF, resF, topF;

    std::atomic<float>* params[numKnobs] {};
    std::atomic<float>* channelParam = nullptr;

    float knob[numKnobs] {};
    float g1 = 1, g2 = 1, g3 = 1, pd = 1, out = 0;
    float t1 = 1, t2 = 1, t3 = 1, tPd = 1, tOut = 0;
    float smoothing = 0.1f;
    double fsOs = 192000.0;
    int channel = 2, maxChunk = 32;
};