#pragma once
#include <BinaryData.h>
#include "UiCommon.h"
#include "Controls.h"

// ============================ Tuner ============================
// Όλες οι συντεταγμένες είναι σε pixels του Assets/tuner.png (867 x 329)

// Βελόνα και νότα
class TunerDisplay : public juce::Component
{
public:
    TunerDisplay() { setInterceptsMouseClicks (false, false); }

    void setReading (const juce::String& n, int c, bool valid)
    {
        note = n.trimCharactersAtEnd ("-0123456789");   // Changable: σβήσε το trim για να φαίνεται και η οκτάβα (E2)
        cents = c;
        hasPitch = valid;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        if (! hasPitch) return;

        // βελόνα
        const float x = zeroX + (float) juce::jlimit (-100, 100, cents) * pxPerCent;
        const auto colour = std::abs (cents) <= 5 ? juce::Colours::limegreen
                                                  : juce::Colour (0xffff1e2d);   // Changable
        g.setColour (colour.withAlpha (0.3f));
        g.fillRoundedRectangle (x - 4.5f, needleTop, 9.0f, needleHeight, 4.5f);
        g.setColour (colour);
        g.fillRoundedRectangle (x - 1.5f, needleTop, 3.0f, needleHeight, 1.5f);

        // νότα, μέσα στο κουτάκι ανάμεσα στα βελάκια
        g.setColour (juce::Colours::white);
        g.setFont (Ui::font (26.0f, true));
        g.drawText (note, juce::Rectangle<int> (398, 141, 70, 37), juce::Justification::centred);
    }

private:
    static constexpr float zeroX        = 433.0f;   // το 0 της κλίμακας
    static constexpr float pxPerCent    = 3.31f;    // 100 cents = 331 px
    static constexpr float needleTop    = 58.0f;
    static constexpr float needleHeight = 73.0f;

    juce::String note;
    int cents = 0;
    bool hasPitch = false;
};

class TunerOverlay : public juce::Component
{
public:
    explicit TunerOverlay (APVTS& a)
        : refKnob (a, "tunerRef", "Reference"),
          refAttach (*a.getParameter ("tunerRef"),
                     [this] (float v) { refHz = juce::roundToInt (v); repaint(); })
    {
        addAndMakeVisible (display);
        addAndMakeVisible (refKnob);
        mute.setButtonText ("Mute output");
        mute.setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (mute);
        refAttach.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black.withAlpha (0.88f));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);

        const auto face = imageArea();
        const auto image = juce::ImageCache::getFromMemory (BinaryData::tuner_png, BinaryData::tuner_pngSize);
        if (image.isValid())
            g.drawImageAt (image, face.getX(), face.getY());

        // κουτί με τα Hz
        const auto box = juce::Rectangle<int> (186, 220, 77, 34) + face.getPosition();
        g.setColour (juce::Colour (0xff0b0c0c));
        g.fillRoundedRectangle (box.toFloat(), 3.0f);
        g.setColour (juce::Colour (0xff4f7a62));
        g.drawRoundedRectangle (box.toFloat(), 3.0f, 1.2f);
        g.setColour (juce::Colours::white);
        g.setFont (Ui::font (15.0f, true));
        g.drawText (juce::String (refHz) + "Hz", box, juce::Justification::centred);
    }

    void resized() override
    {
        const auto face = imageArea();
        display.setBounds (face);
        refKnob.setBounds (juce::Rectangle<int> (82, 185, 80, 90) + face.getPosition());
        mute.setBounds (juce::Rectangle<int> (625, 222, 170, 32) + face.getPosition());
    }

    TunerDisplay display;
    juce::ToggleButton mute;

private:
    juce::Rectangle<int> imageArea() const
    {
        return getLocalBounds().withSizeKeepingCentre (867, 329);
    }

    int refHz = 440;
    Knob refKnob;
    juce::ParameterAttachment refAttach;
};