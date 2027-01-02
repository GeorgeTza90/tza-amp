#pragma once
#include "../UiCommon.h"

// ============================ Power button (μέσα = On, έξω = Off) ============================
class PowerButton : public juce::Button, private juce::Timer
{
public:
    PowerButton() : juce::Button ("power") { setClickingTogglesState (true); }

    void buttonStateChanged() override { startTimerHz (60); }

    void paintButton (juce::Graphics& g, bool hl, bool) override
    {
        auto base = getLocalBounds().toFloat().reduced (2.0f);

        // υποδοχή
        g.setColour (juce::Colour (0xff050506));
        g.fillEllipse (base);
        g.setColour (juce::Colour (0xff3b3e49));
        g.drawEllipse (base, 1.2f);

        // καπάκι: depth 0 = έξω (κινείται προς τα κάτω), 1 = μέσα
        const float lift = 3.0f * (1.0f - depth);
        const auto cap = base.reduced (4.0f + 1.5f * depth).translated (0.0f, lift);

        g.setColour (juce::Colours::black.withAlpha (0.6f * (1.0f - depth)));
        g.fillEllipse (cap.translated (0.0f, 2.0f));   // σκιά

        const juce::Colour top (hl ? 0xff4a4a52 : 0xff3a3a41), bottom (0xff0c0c0e);
        g.setGradientFill (juce::ColourGradient (top.interpolatedWith (bottom, depth), cap.getCentreX(), cap.getY(),
                                                 bottom.interpolatedWith (top, depth), cap.getCentreX(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colour (0xff000000));
        g.drawEllipse (cap, 1.0f);
    }

private:
    void timerCallback() override
    {
        const float target = getToggleState() ? 1.0f : 0.0f;
        depth += (target - depth) * 0.35f;
        if (std::abs (target - depth) < 0.01f) { depth = target; stopTimer(); }
        repaint();
    }

    float depth = 0.0f;
};