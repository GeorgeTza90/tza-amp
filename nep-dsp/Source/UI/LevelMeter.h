#pragma once
#include "UiCommon.h"

// ============================ Meter ============================
class LevelMeter : public juce::Component
{
public:
    void push (float lin)
    {
        const float db = lin > 1.0e-5f ? 20.0f * std::log10 (lin) : -100.0f;
        const float v = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        level = juce::jmax (v, level - 0.035f);
        if (v >= hold) { hold = v; holdTicks = 25; }
        else if (--holdTicks < 0) hold = juce::jmax (0.0f, hold - 0.02f);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const int segs = 32;
        const auto r = getLocalBounds().toFloat();
        const float sh = r.getHeight() / (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            const float f = (float) (i + 1) / (float) segs;
            juce::Colour c = f < 0.70f ? juce::Colour (0xff35d46a) : (f < 0.90f ? juce::Colour (0xffe8c23a) : juce::Colour (0xffe8453a));
            const bool lit = f <= level + 0.001f || (f - 1.0f / (float) segs <= hold && f >= hold);
            g.setColour (lit ? c : juce::Colour (0xff25232d));
            g.fillRoundedRectangle (r.getX(), r.getBottom() - (float) (i + 1) * sh + 1.0f, r.getWidth(), sh - 2.0f, 1.5f);
        }
    }
private:
    float level = 0.0f, hold = 0.0f;
    int holdTicks = 0;
};
