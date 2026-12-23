#pragma once
#include "UiCommon.h"

// ============================ Look & Feel ============================
class DarkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Ui::bg);
        setColour (juce::Label::textColourId, juce::Colours::white);
        setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd8d8e0));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        setColour (juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffd0d0d8));
        setColour (juce::TextButton::textColourOnId, Ui::accent);
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff22202c));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff34313f));
        setColour (juce::ComboBox::textColourId, juce::Colours::white);
        setColour (juce::ComboBox::arrowColourId, Ui::dim);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1a1822));
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Ui::accent.darker (0.4f));
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff1a1822));
        setColour (juce::AlertWindow::textColourId, juce::Colours::white);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return Ui::font (13.0f, true); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hl, bool down) override
    {
        if (hl || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.12f : 0.06f));
            g.fillRoundedRectangle (b.getLocalBounds().toFloat().reduced (1.0f), 4.0f);
        }
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                        bool hl, bool) override
    {
        const auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const bool whiteOn = b.getProperties()["whiteToggleOn"];

        const float h = 16.0f;
        const float w = 30.0f;

        const juce::Rectangle<float> pill (
            r.getX() + 1.0f,
            r.getCentreY() - h / 2.0f,
            w,
            h
        );

        const juce::Colour pillColour =
            on ? (whiteOn ? juce::Colours::white
                        : juce::Colours::black)
            : juce::Colour (0xff25232b);

        g.setColour (pillColour);
        g.fillRoundedRectangle (pill, h / 2.0f);

        const float tx = on
            ? pill.getRight() - h + 2.0f
            : pill.getX() + 2.0f;

        const juce::Colour thumbColour =
            (on && whiteOn)
                ? juce::Colours::black
                : juce::Colours::white;

        g.setColour (thumbColour.withAlpha (hl ? 1.0f : 0.92f));

        g.fillEllipse (
            tx,
            pill.getY() + 2.0f,
            h - 4.0f,
            h - 4.0f
        );

        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (b.findColour (juce::ToggleButton::textColourId));
            g.setFont (Ui::font (13.0f, true));

            g.drawText (
                b.getButtonText(),
                r.withTrimmedLeft (w + 8.0f).toNearestInt(),
                juce::Justification::centredLeft
            );
        }
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& slider) override
    {
        const float d = (float) juce::jmin (w, h) - 8.0f;
        const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
        const float ang = startA + pos * (endA - startA);
        const float ringR = d / 2.0f - 1.5f;

        juce::Path track;
        track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startA, endA, true);
        g.setColour (juce::Colour (0xff3b3e49));
        g.strokePath (track, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path val;
        val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startA, ang, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (val, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float bodyR = ringR - 6.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4c56), c.x - bodyR * 0.5f, c.y - bodyR * 0.7f,
                                                 juce::Colour (0xff17181d), c.x + bodyR * 0.6f, c.y + bodyR, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (juce::Colour (0xff0d0d10));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

        juce::Path p;
        p.addRoundedRectangle (-1.4f, -bodyR + 2.0f, 2.8f, bodyR * 0.55f, 1.4f);
        g.setColour (juce::Colours::white);
        g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }
};
