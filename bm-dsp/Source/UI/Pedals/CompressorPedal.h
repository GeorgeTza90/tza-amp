#pragma once
#include "StompBox.h"

// ============================ Compressor ============================
class CompressorPedal : public StompBox
{
public:
    explicit CompressorPedal (APVTS& a)
        : StompBox (a, "compOn", juce::ImageCache::getFromMemory (BinaryData::compressor_png, BinaryData::compressor_pngSize))
    {
        const juce::Colour title (0xffc4c4cc);   // Changable: χρώμα τίτλων

        // Thresh / Gain ανά μπάντα, και κοινά Attack, Release, Ratio
        addKnob ("compLowThresh", "Lo Thr", title).setSmallBlack();
        addKnob ("compThresh", "Mid Thr", title).setSmallBlack();
        addKnob ("compHighThresh", "Hi Thr", title).setSmallBlack();
        addKnob ("compLowMakeup", "Lo Gain", title);
        addKnob ("compMakeup", "Mid Gain", title);
        addKnob ("compHighMakeup", "Hi Gain", title);
        addKnob ("compAttack", "Attack", title);
        addKnob ("compRelease", "Release", title);
        addKnob ("compRatio", "Ratio", title);
    }

    void resized() override
    {
        const int bandW = 68;
        const int x3 = (getWidth() - 3 * bandW) / 2;

        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const int row = i / 3;
            const int y = row == 0 ? 22 : (row == 1 ? 68 : 142);
            knobs[(size_t) i]->setBounds (x3 + (i % 3) * bandW, y, bandW, row == 0 ? 46 : 74);
        }

        placeFoot();
    }
};