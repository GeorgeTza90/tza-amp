#pragma once
#include "Stage.h"
#include "Dsp.h"
#include "DSP/Cab/CabFir.h"

// Cabinet 4x12 με δύο "μικρόφωνα" (A και B, από λίστα) που πανάρονται αριστερά/δεξιά.
// Κάθε μικρόφωνο μπορεί να αντικατασταθεί από δικό σου IR. Είσοδος mono -> έξοδος stereo.
// Αν κλείσουν και τα δύο μικρόφωνα, το cab παρακάμπτεται.
class CabStage : public Stage
{
public:
    explicit CabStage (APVTS& a)
    {
        posA = a.getRawParameterValue ("micAPos"); lvA = a.getRawParameterValue ("micALevel"); panA = a.getRawParameterValue ("micAPan");
        posB = a.getRawParameterValue ("micBPos"); lvB = a.getRawParameterValue ("micBLevel"); panB = a.getRawParameterValue ("micBPan");
        typeA = a.getRawParameterValue ("micAType"); typeB = a.getRawParameterValue ("micBType");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        juce::dsp::ProcessSpec mono { s.sampleRate, s.maximumBlockSize, 1 };
        convA.prepare (mono); convB.prepare (mono);
        wa.setSize (1, (int) s.maximumBlockSize);
        wb.setSize (1, (int) s.maximumBlockSize);
        bank.prepare (sr);
        micA.prepare (bank.taps); micB.prepare (bank.taps);
    }

    void load (int slot, const juce::File& f)
    {
        auto& c = slot == 0 ? convA : convB;
        c.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::yes,
                               0, juce::dsp::Convolution::Normalise::yes);
        (slot == 0 ? activeA : activeB).store (true);
    }
    void clear (int slot) { (slot == 0 ? activeA : activeB).store (false); }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = buf.getNumChannels();
        const int micTypeA = (int) typeA->load(), micTypeB = (int) typeB->load();   // 0 = Off
        const bool useA = micTypeA > 0, useB = micTypeB > 0;

        if (! useA && ! useB)
        {
            if (nch > 1) buf.copyFrom (1, 0, buf, 0, 0, n);   // mono και στα δύο ηχεία
            return;
        }

        const bool a = activeA.load() && convA.getCurrentIRSize() > 0;
        const bool b = activeB.load() && convB.getCurrentIRSize() > 0;
        const float* in = buf.getReadPointer (0);
        float* w1 = wa.getWritePointer (0);
        float* w2 = wb.getWritePointer (0);

        if (a) runConv (convA, wa, in, n); else micA.process (bank, micTypeA - 1, posA->load(), in, w1, n);
        if (b) runConv (convB, wb, in, n); else micB.process (bank, micTypeB - 1, posB->load(), in, w2, n);

        const float gA = useA ? dsp_util::dbToLin (lvA->load()) : 0.0f;
        const float gB = useB ? dsp_util::dbToLin (lvB->load()) : 0.0f;
        const float angA = (juce::jlimit (-1.0f, 1.0f, panA->load()) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float angB = (juce::jlimit (-1.0f, 1.0f, panB->load()) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float aL = gA * std::cos (angA), aR = gA * std::sin (angA);
        const float bL = gB * std::cos (angB), bR = gB * std::sin (angB);

        float* L = buf.getWritePointer (0);
        float* R = nch > 1 ? buf.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            const float l = w1[i] * aL + w2[i] * bL;
            const float r = w1[i] * aR + w2[i] * bR;
            if (R) { L[i] = l; R[i] = r; }
            else   L[i] = (l + r) * 0.7071f;
        }
    }

private:
    static void runConv (juce::dsp::Convolution& conv, juce::AudioBuffer<float>& w, const float* in, int n)
    {
        w.copyFrom (0, 0, in, n);
        juce::dsp::AudioBlock<float> blk (w.getArrayOfWritePointers(), 1, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        conv.process (ctx);
    }

    double sr = 44100.0;
    juce::dsp::Convolution convA, convB;
    juce::AudioBuffer<float> wa, wb;
    CabBank bank;
    CabMicFir micA, micB;
    std::atomic<bool> activeA { false }, activeB { false };
    std::atomic<float> *posA, *lvA, *panA, *posB, *lvB, *panB, *typeA, *typeB;
};