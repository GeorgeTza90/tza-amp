#pragma once
#include "UiCommon.h"

// ============================ Basic controls ============================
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

class ChoiceCtl : public juce::Component
{
public:
    ChoiceCtl (APVTS& a, const juce::String& id, const juce::String& name,
               juce::Colour textColour = juce::Colours::white)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            combo.addItemList (p->choices, 1);

        // τα Sync του delay έχουν μικρές τιμές, άρα στενότερο κουτί
        if (id.startsWith ("delayDiv"))
            maxComboWidth = syncComboWidth;

        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (Ui::font (12.0f, true));
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId,
                 (id == "modType" || id == "reverbType" || id.startsWith ("delayDiv")) ? juce::Colours::black
                                 : juce::Colour (0xffc4c4cc));

        combo.setColour (juce::ComboBox::textColourId, textColour);
        combo.setColour (juce::ComboBox::arrowColourId, textColour);

        addAndMakeVisible (combo);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::ComboBoxAttachment> (a, id, combo);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (18);

        int width = r.getWidth() - 6;
        if (maxComboWidth > 0)
            width = juce::jmin (width, maxComboWidth);

        combo.setBounds (r.withSizeKeepingCentre (width, 30));

        // τίτλος στο ίδιο ύψος με τους τίτλους των knobs (rotary 62px)
        label.setBounds (top.withY (juce::jmax (0, r.getCentreY() - 31 - 18)));
    }

private:
    static constexpr int syncComboWidth = 72;   // Changable: πλάτος των Sync L / R

    juce::ComboBox combo;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
    int maxComboWidth = 0;
};

// ============================ Channel switch (όσες θέσεις έχει το parameter) ============================
class ChannelSwitch : public juce::Component, private juce::Timer
{
public:
    ChannelSwitch (APVTS& a, const juce::String& id,
                   juce::Colour lit = juce::Colour (0x99c0ffe3),
                   juce::Colour off = juce::Colour (0x66595a5d))
        : litColour (lit), offColour (off),
          attachment (*a.getParameter (id), [this] (float v) { setIndex ((int) std::lround (v)); })
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            names = p->choices;
        attachment.sendInitialUpdate();
        pos = (float) index;
    }

    void mouseDown (const juce::MouseEvent& e) override { selectFromY ((float) e.y); }
    void mouseDrag (const juce::MouseEvent& e) override { selectFromY ((float) e.y); }

    void paint (juce::Graphics& g) override
    {
        const float cx = 16.0f;
        const float y0 = yFor (0.0f), yLast = yFor ((float) lastIndex());

        // αυλάκι του switch
        const juce::Rectangle<float> track (cx - 5.0f, y0 - 8.0f, 10.0f, (yLast - y0) + 16.0f);
        g.setColour (juce::Colour (0xff0d0d12));
        g.fillRoundedRectangle (track, 5.0f);
        g.setColour (juce::Colour (0xff3b3e49));
        g.drawRoundedRectangle (track, 5.0f, 1.2f);

        // τίτλοι θέσεων
        for (int i = 0; i < names.size(); ++i)
        {
            const float t = juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (pos - (float) i));
            const float y = yFor ((float) i);

            g.setColour (offColour.interpolatedWith (litColour, t));
            g.setFont (Ui::font (textSize, true));
            g.drawText (names[i].toUpperCase(),
                        juce::Rectangle<int> ((int) (cx + 28.0f), (int) (y - 10.0f),
                                              juce::jmax (0, getWidth() - (int) (cx + 28.0f)), 20),
                        juce::Justification::centredLeft);
        }

        // μοχλός
        const float ly = yFor (pos);
        g.setColour (litColour.withAlpha (0.25f));
        g.fillEllipse (cx - 11.0f, ly - 11.0f, 22.0f, 22.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6ec), cx - 8.0f, ly - 10.0f,
                                                 juce::Colour (0xff4a4a54), cx + 8.0f, ly + 10.0f, false));
        g.fillEllipse (cx - 8.0f, ly - 8.0f, 16.0f, 16.0f);
        g.setColour (juce::Colour (0xff0d0d10));
        g.drawEllipse (cx - 8.0f, ly - 8.0f, 16.0f, 16.0f, 1.2f);
        g.setColour (litColour);
        g.fillRoundedRectangle (cx - 5.0f, ly - 1.5f, 10.0f, 3.0f, 1.5f);
    }

private:
    static constexpr float padTop = 14.0f;
    static constexpr float textSize = 12.0f;   // Changable: μέγεθος γραμμάτων
    static constexpr float maxStep  = 16.0f;   // Changable: απόσταση θέσεων σε ύψος
    static constexpr float lift     = 3.8f;    // Changable: πόσο πιο πάνω μπαίνουν όλα

    int lastIndex() const { return juce::jmax (1, names.size() - 1); }
    float spacing() const { return juce::jlimit (1.0f, maxStep, ((float) getHeight() - 2.0f * padTop) / (float) lastIndex()); }
    float yFor (float p) const { return ((float) getHeight() - spacing() * (float) lastIndex()) * 0.5f - lift + p * spacing(); }

    void selectFromY (float y)
    {
        const int idx = juce::jlimit (0, lastIndex(), (int) std::lround ((y - yFor (0.0f)) / spacing()));
        if (idx == index) return;
        index = idx;
        attachment.setValueAsCompleteGesture ((float) idx);
        startTimerHz (60);
    }

    void setIndex (int i)
    {
        index = juce::jlimit (0, lastIndex(), i);
        startTimerHz (60);
    }

    void timerCallback() override
    {
        pos += ((float) index - pos) * 0.35f;
        if (std::abs ((float) index - pos) < 0.01f) { pos = (float) index; stopTimer(); }
        repaint();
    }

    juce::Colour litColour, offColour;
    juce::StringArray names;
    int index = 1;
    float pos = 1.0f;
    juce::ParameterAttachment attachment;
};

// ============================ ToggleCtl ============================
class ToggleCtl : public juce::Component
{
public:
    ToggleCtl (APVTS& a, const juce::String& id, const juce::String& name,
               juce::Colour textColour = juce::Colours::white,
               bool showLed = false)
        : ledEnabled (showLed)
    {
        button.setButtonText (showLed ? juce::String() : name);
        button.setColour (juce::ToggleButton::textColourId, textColour);

        button.onStateChange = [this]
        {
            repaint();
        };

        addAndMakeVisible (button);
        attach = std::make_unique<APVTS::ButtonAttachment> (a, id, button);
    }

    void paint (juce::Graphics& g) override
    {
        if (! ledEnabled)
            return;

        const float ledSize = 10.0f;
        const float ledX = 47.0f;
        const float ledY = (getHeight() - ledSize) * 0.5f;

        const bool on = button.getToggleState();

        const juce::Colour ledColour = on
            ? juce::Colour (0x99ff3030)
            : juce::Colour (0x3355555b);

        if (on)
        {
            g.setColour (ledColour.withAlpha (0.22f));
            g.fillEllipse (ledX - 4.0f, ledY - 4.0f,
                           ledSize + 8.0f, ledSize + 8.0f);
        }

        g.setColour (ledColour);
        g.fillEllipse (ledX, ledY, ledSize, ledSize);
    }

    void resized() override
    {
        button.setBounds (
            0, 0,
            ledEnabled ? 34 : getWidth() - 4,
            getHeight()
        );
    }

private:
    juce::ToggleButton button;
    std::unique_ptr<APVTS::ButtonAttachment> attach;
    bool ledEnabled = false;
};