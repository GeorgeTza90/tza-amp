#pragma once
#include "StompBox.h"

// ============================ Octaver ============================
class OctaverPedal : public StompBox
{
public:
    explicit OctaverPedal (APVTS& a)
        : StompBox (a, "octOn", juce::ImageCache::getFromMemory (BinaryData::octaver_png, BinaryData::octaver_pngSize))
    {
        const juce::Colour title (0xffeaeaf4);   // Changable: χρώμα τίτλων

        addKnob ("octDry", "Dry", title);
        addKnob ("octDown", "Oct -1", title);
        addKnob ("octUp", "Oct +1", title);
        addKnob ("octFifthDown", "-5th", title).setSmallBlack();
        addKnob ("octFifthUp", "+5th", title).setSmallBlack();
    }

    void resized() override
    {
        const int w = 65, x3 = (getWidth() - 3 * w) / 2;
        for (int i = 0; i < 3; ++i)
            knobs[(size_t) i]->setBounds (x3 + i * w, 34, w, 80);
        for (int i = 0; i < 2; ++i)
            knobs[(size_t) (i + 3)]->setBounds (getWidth() / 2 - w + i * w, 118, w, 46);

        placeFoot();
    }
};