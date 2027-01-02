#pragma once
#include "StompBox.h"

// ============================ Overdrive ============================
class OverdrivePedal : public StompBox
{
public:
    explicit OverdrivePedal (APVTS& a)
        : StompBox (a, "odOn", juce::ImageCache::getFromMemory (BinaryData::overdrive_png, BinaryData::overdrive_pngSize))
    {
        const juce::Colour title (0xffc4c4cc);   // Changable: χρώμα τίτλων

        addKnob ("odDrive", "Drive", title);
        addKnob ("odTone", "Tone", title);
        addKnob ("odLevel", "Level", title);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (14, 22);

        const int kw = 65, kh = 104;
        const int knobW = 62, knobH = 80;   // μικρότερα νούμερα = μικρότερα knobs
        const int x0 = r.getX() + (r.getWidth() - (int) knobs.size() * kw) / 2;

        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const juce::Rectangle<int> cell (x0 + i * kw, r.getY(), kw, kh);
            knobs[(size_t) i]->setBounds (cell.withSizeKeepingCentre (knobW, knobH));
        }

        placeFoot();
    }
};