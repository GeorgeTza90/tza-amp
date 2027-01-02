#pragma once
#include "UiCommon.h"

// ============================ Tabs with icons ============================
class TabButton : public juce::Button
{
public:
    enum Kind { Pedal, Amp, Cab, Eq };
    explicit TabButton (Kind k) : juce::Button ("tab"), kind (k)
    {
        setClickingTogglesState (true);
        setRadioGroupId (1);
    }
    void paintButton (juce::Graphics& g, bool hl, bool) override
    {
        const bool on = getToggleState();
        const auto b = getLocalBounds().toFloat();
        const auto icon = b.withTrimmedBottom (12.0f).withSizeKeepingCentre (40.0f, 40.0f);
        g.saveState();
        g.addTransform (juce::AffineTransform::translation (icon.getX(), icon.getY()));
        g.setColour (on ? juce::Colours::white : (hl ? juce::Colour (0xffc8c8d0) : juce::Colour (0xff837a94)));
        const juce::PathStrokeType st (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        switch (kind)
        {
            case Pedal:
                g.drawRoundedRectangle (9, 3, 22, 34, 3, 2.0f);
                g.drawEllipse (13, 8, 6, 6, 1.6f); g.drawEllipse (21, 8, 6, 6, 1.6f);
                g.drawLine (14, 19, 26, 19, 1.6f);
                g.drawEllipse (15, 24, 10, 10, 2.0f);
                break;
            case Amp:
            {
                g.drawRoundedRectangle (3, 14, 34, 19, 2, 2.0f);
                juce::Path h; h.startNewSubPath (11, 14); h.lineTo (11, 9); h.lineTo (29, 9); h.lineTo (29, 14);
                g.strokePath (h, st);
                for (int k = 0; k < 5; ++k) g.fillEllipse (8.0f + (float) k * 6.0f, 21.0f, 3.6f, 3.6f);
                break;
            }
            case Cab:
                g.drawRoundedRectangle (5, 5, 30, 30, 3, 2.0f);
                g.drawEllipse (10, 10, 20, 20, 2.0f);
                g.fillEllipse (16, 16, 8, 8);
                break;
            case Eq:
            {
                const float ys[3] { 24.0f, 14.0f, 20.0f };
                for (int k = 0; k < 3; ++k)
                {
                    const float x = 10.0f + (float) k * 10.0f;
                    g.drawLine (x, 6, x, 34, 2.0f);
                    g.fillRoundedRectangle (x - 4.5f, ys[k] - 2.5f, 9.0f, 5.0f, 1.5f);
                }
                break;
            }
        }
        g.restoreState();
        if (on)
        {
            g.setColour (Ui::accent);
            g.fillEllipse (b.getCentreX() - 2.5f, b.getBottom() - 9.0f, 5.0f, 5.0f);
        }
    }
private:
    Kind kind;
};
