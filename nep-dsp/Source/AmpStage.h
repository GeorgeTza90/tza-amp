#pragma once
#include "Stage.h"
#include "Dsp.h"
#include "DSP/Amp/AmpModel.h"
#include <algorithm>
#include <cmath>

// Μοντέλα εκπαιδευμένα σε δείγματα ενισχυτή του George (σκέτο amp, χωρίς καμπίνα, knobs στη μέση).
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
        smoothing = (float) (1.0 - std::exp (-(double) chunk / (0.02 * spec.sampleRate)));

        for (int k = 0; k < numKnobs; ++k)
            knob[k] = params[k]->load();

        amp.prepare (spec.sampleRate);
        amp.core.setChannel (readChannel());
        update();
        in = tIn; out = tOut;
    }

    int getLatencySamples() const override { return amp.getLatency(); }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int total = buffer.getNumSamples();
        if (total == 0 || buffer.getNumChannels() == 0)
            return;

        juce::ScopedNoDenormals noDenormals;
        float* data = buffer.getWritePointer (0);

        for (int start = 0; start < total; start += chunk)
        {
            const int len = std::min (chunk, total - start);
            bool changed = false;

            const int ch = readChannel();
            if (ch != amp.core.getChannel()) { amp.core.setChannel (ch); changed = true; }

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

            const float inv = 1.0f / (float) len;
            amp.process (data + start, len, in, (tIn - in) * inv, out, (tOut - out) * inv);
            in = tIn; out = tOut;
        }
    }

private:
    enum { kGain, kTight, kLow, kMid, kHigh, kVolume, kRes, kPres, kMaster, numKnobs };
    static constexpr int chunk = 32;

    // Ρύθμιση γούστου ανά κανάλι, πάνω από το μοντέλο (0 = όπως τα samples).
    //                                     Clean    Crunch   Lead
    static constexpr float trimLowHz[3]  { 110.0f,  110.0f,  110.0f };  // bass: από αυτή τη συχνότητα και κάτω
    static constexpr float trimLowDb[3]  {  -4.0f,    0.0f,    0.0f };
    static constexpr float trimMidHz[3]  { 385.0f,  220.0f,  450.0f };  // mid: κέντρο, π.χ. 300-600
    static constexpr float trimMidDb[3]  {  -1.0f,    0.2f,    0.4f };
    static constexpr float trimHighDb[3] {   6.8f,   -0.2f,   -0.5f };   // γυαλάδα από 2.2 kHz και πάνω
    static constexpr float trimPresDb[3] {  10.0f,   -0.6f,    0.0f };   // "αέρας" από 4.5 kHz και πάνω
    static constexpr float trimVolDb[3]  { -14.0f,  -16.0f,  -16.5f };   // ένταση

    int readChannel() const { return juce::jlimit (0, 2, (int) channelParam->load()); }

    // Στη θέση 5 τα knobs δεν αλλάζουν τίποτα (μένει μόνο η ρύθμιση γούστου).
    void update()
    {
        auto off = [this] (int k) { return knob[k] - 5.0f; };
        const int ch = amp.core.getChannel();

        ampmodel::AmpCore::Controls c;
        c.tightDb = -2.4f * off (kTight);
        c.lowDb   =  2.4f * off (kLow);
        c.midDb   =  2.4f * off (kMid);
        c.highDb  =  2.4f * off (kHigh) + trimHighDb[ch];
        c.presDb  =  1.6f * off (kPres) + trimPresDb[ch];
        c.resDb   =  1.6f * off (kRes);
        c.trimLowHz = trimLowHz[ch];
        c.trimLowDb = trimLowDb[ch];
        c.trimMidHz = trimMidHz[ch];
        c.trimMidDb = trimMidDb[ch];
        amp.core.setEq (c);

        tIn  = dsp_util::dbToLin (4.0f * off (kGain));
        tOut = dsp_util::dbToLin (2.4f * off (kVolume) + trimVolDb[ch]) * knob[kMaster] / 5.0f;
    }

    ampmodel::Amp amp;

    std::atomic<float>* params[numKnobs] {};
    std::atomic<float>* channelParam = nullptr;

    float knob[numKnobs] {};
    float in = 1, out = 1, tIn = 1, tOut = 1;
    float smoothing = 0.1f;
};