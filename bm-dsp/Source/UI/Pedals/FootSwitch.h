#pragma once
#include "../UiCommon.h"

// ============================ Footswitch ============================
class FootSwitch : public juce::Button
{
public:
    FootSwitch() : juce::Button ("foot") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool hl, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (3.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x33e6e6ec), b.getX(), b.getY(),
                                                 juce::Colour (0x336e6e78), b.getRight(), b.getBottom(), false));
        g.fillEllipse (b);
        auto in = b.reduced (b.getWidth() * 0.16f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0x3355555e : 0x339a9aa4), in.getX(), in.getY(),
                                                 juce::Colour (0x333a3a42), in.getRight(), in.getBottom(), false));
        g.fillEllipse (in);
        if (hl) { g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillEllipse (b); }
    }
};