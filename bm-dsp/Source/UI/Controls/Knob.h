#pragma once
#include "../UiCommon.h"

// ============================ Knob ============================
class Knob : public juce::Component
{
private:
    class ValueSlider : public juce::Slider
    {
    public:
        ValueSlider()
        {
            setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        }

        // Μικρό μαύρο knob, σχεδιασμένο με κώδικα
        void paint (juce::Graphics& g) override
        {
            if (! smallBlack)
            {
                juce::Slider::paint (g);
                return;
            }

            const auto area = getLocalBounds().toFloat();
            const float size = juce::jmin (area.getWidth(), area.getHeight()) - 4.0f;
            const auto k = area.withSizeKeepingCentre (size, size);
            const float cx = k.getCentreX(), cy = k.getCentreY(), rad = size * 0.5f;
            const auto rp = getRotaryParameters();
            const float angle = rp.startAngleRadians
                              + (float) valueToProportionOfLength (getValue())
                              * (rp.endAngleRadians - rp.startAngleRadians);

            g.setColour (juce::Colour (0xff050506));
            g.fillEllipse (k);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff34343a), cx, k.getY(),
                                                     juce::Colour (0xff101012), cx, k.getBottom(), false));
            g.fillEllipse (k.reduced (size * 0.08f));

            juce::Path pointer;
            pointer.addRoundedRectangle (-1.25f, -rad * 0.86f, 2.5f, rad * 0.5f, 1.25f);
            g.setColour (juce::Colours::white);
            g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
        }

        bool smallBlack = false;
    };

public:
    Knob (APVTS& a, const juce::String& id,
        const juce::String& name, const char* toggleId = nullptr,
        juce::Colour valueColour = juce::Colours::white,
        juce::Colour titleColour = juce::Colour (0xffc4c4cc))
    : attach (a, id, slider)
    {
        auto* p = a.getParameter (id);

        slider.setDoubleClickReturnValue (
            true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.setColour (juce::Slider::rotarySliderFillColourId, valueColour);

        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (Ui::font (12.0f, true));
        label.setJustificationType (
            toggleId ? juce::Justification::centredRight
                     : juce::Justification::centred);
        label.setColour (
            juce::Label::textColourId, titleColour);

        addAndMakeVisible (slider);
        addAndMakeVisible (label);

        // τα HP/LP και το Pre EQ δείχνουν την τιμή όσο τα γυρνάς
        if (id == "geqHp" || id == "geqLp" || id.startsWith ("peq"))
            slider.setPopupDisplayEnabled (true, true, nullptr);

        if (toggleId)
        {
            toggle = std::make_unique<juce::ToggleButton>();

            if (juce::String (toggleId).startsWith ("eq"))
                toggle->getProperties().set ("whiteToggleOn", true);

            addAndMakeVisible (*toggle);

            toggleAttach =
                std::make_unique<APVTS::ButtonAttachment> (
                    a, toggleId, *toggle);
        }
    }

    void setSmallBlack()
    {
        slider.smallBlack = true;
        slider.repaint();
    }

    void setFixedRotarySize (int size)
    {
        size = juce::jmax (0, size);

        if (fixedRotarySize != size)
        {
            fixedRotarySize = size;
            resized();
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (18);

        if (toggle)
        {
            toggle->setBounds (top.removeFromRight (34));
            top.removeFromRight (2);
        }

        label.setBounds (top);

        if (fixedRotarySize > 0)
        {
            slider.setBounds (
                r.withSizeKeepingCentre (
                    fixedRotarySize,
                    fixedRotarySize
                )
            );

            // ο τίτλος ακριβώς πάνω από το knob
            label.setTopLeftPosition (label.getX(),
                                      juce::jmax (0, slider.getY() - label.getHeight()));
        }
        else
        {
            slider.setBounds (r);
        }
    }

private:
    ValueSlider slider;
    juce::Label label;
    APVTS::SliderAttachment attach;
    std::unique_ptr<juce::ToggleButton> toggle;
    std::unique_ptr<APVTS::ButtonAttachment> toggleAttach;
    int fixedRotarySize = 0;
};