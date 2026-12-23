#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>

using APVTS = juce::AudioProcessorValueTreeState;

namespace Ui
{
    const juce::Colour bg     { 0xff0b0a10 };
    const juce::Colour panel  { 0xff1a1822 };
    const juce::Colour accent { 0x80ffffff };
    const juce::Colour dim    { 0xff8b8f9a };
    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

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

        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (Ui::font (12.0f, true));
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId,
                 (id == "modType" || id == "reverbType") ? juce::Colours::black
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
        combo.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 30));

        // τίτλος στο ίδιο ύψος με τους τίτλους των knobs (rotary 62px)
        label.setBounds (top.withY (juce::jmax (0, r.getCentreY() - 31 - 18)));
    }

private:
    juce::ComboBox combo;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
};

// ============================ 3-position switch ============================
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
        const float y0 = yFor (0.0f), y2 = yFor (2.0f);

        // αυλάκι του switch
        const juce::Rectangle<float> track (cx - 5.0f, y0 - 8.0f, 10.0f, (y2 - y0) + 16.0f);
        g.setColour (juce::Colour (0xff0d0d12));
        g.fillRoundedRectangle (track, 5.0f);
        g.setColour (juce::Colour (0xff3b3e49));
        g.drawRoundedRectangle (track, 5.0f, 1.2f);

        // τελίτσες θέσεων + τίτλοι
        for (int i = 0; i < 3; ++i)
        {
            const float t = juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (pos - (float) i));
            const auto col = offColour.interpolatedWith (litColour, t);
            const float y = yFor ((float) i);

            g.setColour (col);
            

            if (i < names.size())
            {
                g.setFont (Ui::font (13.0f, true));
                g.drawText (names[i].toUpperCase(),
                            juce::Rectangle<int> ((int) (cx + 28.0f), (int) (y - 10.0f),
                                                  juce::jmax (0, getWidth() - (int) (cx + 28.0f)), 20),
                            juce::Justification::centredLeft);
            }
        }

        // μοχλός
        const float ly = yFor (pos);
        g.setColour (litColour.withAlpha (0.25f));
        g.fillEllipse (cx - 15.0f, ly - 15.0f, 30.0f, 30.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6ec), cx - 8.0f, ly - 10.0f,
                                                 juce::Colour (0xff4a4a54), cx + 8.0f, ly + 10.0f, false));
        g.fillEllipse (cx - 11.0f, ly - 11.0f, 22.0f, 22.0f);
        g.setColour (juce::Colour (0xff0d0d10));
        g.drawEllipse (cx - 11.0f, ly - 11.0f, 22.0f, 22.0f, 1.2f);
        g.setColour (litColour);
        g.fillRoundedRectangle (cx - 5.0f, ly - 1.5f, 10.0f, 3.0f, 1.5f);
    }

private:
    static constexpr float padTop = 14.0f;

    float spacing() const { return juce::jmax (1.0f, ((float) getHeight() - 2.0f * padTop) / 2.0f); }
    float yFor (float p) const { return padTop + p * spacing(); }

    void selectFromY (float y)
    {
        const int idx = juce::jlimit (0, 2, (int) std::lround ((y - padTop) / spacing()));
        if (idx == index) return;
        index = idx;
        attachment.setValueAsCompleteGesture ((float) idx);
        startTimerHz (60);
    }

    void setIndex (int i)
    {
        index = juce::jlimit (0, 2, i);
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
        g.setColour (on ? juce::Colours::white : (hl ? juce::Colour (0xffc8c8d0) : Ui::dim));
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

// ============================ Tuner ============================
class TunerDisplay : public juce::Component
{
public:
    void setReading (const juce::String& n, int c, bool valid) { note = n; cents = c; hasPitch = valid; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (6);
        g.setColour (juce::Colour (0xff12111a));
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (hasPitch ? juce::Colours::white : Ui::dim);
        g.setFont (Ui::font (96.0f, true));
        g.drawText (hasPitch ? note : juce::String ("--"), r.withTrimmedBottom (90).toNearestInt(), juce::Justification::centred);

        auto bar = r.removeFromBottom (80).reduced (30, 20);
        g.setColour (juce::Colour (0xff3b3e49));
        g.fillRoundedRectangle (bar.withSizeKeepingCentre (bar.getWidth(), 4.0f), 2.0f);
        for (int k = -5; k <= 5; ++k)
        {
            const float x = bar.getCentreX() + (float) k / 5.0f * bar.getWidth() / 2.0f;
            g.fillRect (x - 1.0f, bar.getCentreY() - (k == 0 ? 14.0f : 7.0f), 2.0f, k == 0 ? 28.0f : 14.0f);
        }
        if (hasPitch)
        {
            const float x = bar.getCentreX() + (juce::jlimit (-50, 50, cents) / 50.0f) * (bar.getWidth() / 2.0f);
            g.setColour (std::abs (cents) <= 5 ? juce::Colours::limegreen : Ui::accent);
            g.fillEllipse (x - 10.0f, bar.getCentreY() - 10.0f, 20.0f, 20.0f);
            g.setFont (Ui::font (14.0f));
            g.setColour (Ui::dim);
            g.drawText ((cents >= 0 ? "+" : "") + juce::String (cents) + " cents",
                        bar.translated (0, 30).toNearestInt(), juce::Justification::centred);
        }
    }
private:
    juce::String note;
    int cents = 0;
    bool hasPitch = false;
};

class TunerOverlay : public juce::Component
{
public:
    explicit TunerOverlay (APVTS& a) : refKnob (a, "tunerRef", "Reference")
    {
        addAndMakeVisible (display);
        addAndMakeVisible (refKnob);
        mute.setButtonText ("Mute output");
        mute.setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (mute);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xf00b0a10));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (30);
        display.setBounds (r.withSizeKeepingCentre (620, 300).translated (0, -40));
        refKnob.setBounds (getWidth() / 2 - 150, getHeight() - 170, 100, 110);
        mute.setBounds (getWidth() / 2 + 10, getHeight() - 135, 200, 32);
    }
    TunerDisplay display;
    juce::ToggleButton mute;
private:
    Knob refKnob;
};

// ============================ IR slot ============================
class IRSlotView : public juce::Component
{
public:
    explicit IRSlotView (const juce::String& title)
    {
        titleLabel.setText (title, juce::dontSendNotification);
        titleLabel.setFont (Ui::font (12.0f, true));
        titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffc4c4cc));
        nameLabel.setFont (Ui::font (12.0f));
        nameLabel.setColour (juce::Label::textColourId, Ui::dim);
        addAndMakeVisible (titleLabel); addAndMakeVisible (nameLabel);
        addAndMakeVisible (loadButton); addAndMakeVisible (clearButton);
    }
    void setName (const juce::String& n) { nameLabel.setText (n, juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds();
        titleLabel.setBounds (r.removeFromTop (20));
        nameLabel.setBounds (r.removeFromTop (24));
        r.removeFromTop (8);
        loadButton.setBounds (r.removeFromLeft (84).withHeight (28));
        r.removeFromLeft (6);
        clearButton.setBounds (r.removeFromLeft (64).withHeight (28));
    }
    juce::TextButton loadButton { "LOAD IR" }, clearButton { "CLEAR" };
private:
    juce::Label titleLabel, nameLabel;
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

// ============================ Group panel / Page ============================
class GroupPanel : public juce::Component
{
public:
    static constexpr int height = 168;

    explicit GroupPanel (const juce::String& t) : title (t) {}

    void addKnob (APVTS& a, const char* id, const char* name, int w = 94,
                    juce::Colour valueColour = juce::Colours::white,
                    juce::Colour titleColour = juce::Colour (0xffc4c4cc))
    {
        add (std::make_unique<Knob> (
            a, id, name, nullptr, valueColour, titleColour), w);
    }

    void addToggle (APVTS& a, const char* id, const char* name, int w = 94,
                    juce::Colour textColour = juce::Colours::white,
                    bool showLed = false)
    {
        add (std::make_unique<ToggleCtl> (a, id, name, textColour, showLed), w);
    }


    void addChoice (APVTS& a, const char* id, const char* name,
                    juce::Colour textColour = juce::Colours::white)
    {
        add (std::make_unique<ChoiceCtl> (a, id, name, textColour), 116);
    }


    void add (std::unique_ptr<juce::Component> c, int w)
    {
        addAndMakeVisible (*c);
        items.push_back ({ c.get(), w });
        owned.push_back (std::move (c));
        width += w + 6;
    }

    int getNaturalWidth() const
    {
        return width + 6;
    }

    // Enables horizontal control layout for POST FX strips.
    void setHorizontalLayout (bool enabled)
    {
        horizontalLayout = enabled;
        resized();
    }

    // Independent height for each POST FX strip.
    void setPostFxHeight (int h)
    {
        postFxHeight = juce::jmax (0, h);
    }

    int getPostFxHeight() const
    {
        return postFxHeight;
    }

    void setPostFxOnOffOffsetY (int offset)
    {
        postFxOnOffOffsetY = offset;
    }

    void setPostFxSwitchOffsetY (int offset)
    {
        postFxSwitchOffsetY = offset;
    }

    // Each POST FX strip has its own independent background image slot.
    void setBackgroundImage (const juce::Image& image)
    {
        backgroundImage = image;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        // Draw the strip background image, if one has been assigned.
        if (backgroundImage.isValid())
        {
            g.drawImage (backgroundImage,
                         getLocalBounds().toFloat(),
                         juce::RectanglePlacement::stretchToFit);
        }

        // Transparent background when no image is assigned.

        // g.setColour (Ui::accent.withAlpha (0.75f));
        // g.drawRoundedRectangle (
        //     getLocalBounds().toFloat().reduced (1.0f),
        //     8.0f,
        //     1.5f
        // );

        g.setColour (Ui::accent);
        g.setFont (Ui::font (12.0f, true));
        // g.drawText (
        //     title,
        //     14, 7,
        //     getWidth() - 20, 18,
        //     juce::Justification::centredLeft
        // );
    }

    void resized() override
    {
        const int top = 30;
        const int bottom = 8;
        const int availableHeight = juce::jmax (1, getHeight() - top - bottom);

        if (horizontalLayout)
        {
            if (items.empty())
                return;

            const int left = 12;
            const int right = 12;
            const int availableWidth = juce::jmax (1, getWidth() - left - right);

            int totalWidth = 0;
            for (const auto& item : items)
                totalWidth += item.w;

            const int gapsWidth = (int) (items.size() - 1) * 6;
            const int requiredWidth = totalWidth + gapsWidth;

            const float scale = requiredWidth > availableWidth
                ? (float) (availableWidth - gapsWidth) / (float) juce::jmax (1, totalWidth)
                : 1.0f;

            const int actualWidth = juce::jmin (requiredWidth, availableWidth);
            int x = (getWidth() - actualWidth) / 2;

            for (auto& item : items)
            {
                const int itemWidth = juce::jmax (
                    1,
                    (int) std::round (item.w * scale)
                );

                int itemY = top;

                if (auto* knob = dynamic_cast<Knob*> (item.c))
                {
                    knob->setFixedRotarySize (62);
                    itemY = top - 22;
                }
                else if (dynamic_cast<ChoiceCtl*> (item.c))
                {
                    itemY = top - 22;   // ίδιο με τα knobs
                }
                else if (dynamic_cast<ToggleCtl*> (item.c))
                {
                    itemY = top + postFxOnOffOffsetY;
                }
                else if (dynamic_cast<ChannelSwitch*> (item.c))
                {
                    itemY = top + postFxSwitchOffsetY;
                }

                item.c->setBounds (
                    x,
                    itemY,
                    itemWidth,
                    availableHeight
                );

                x += itemWidth + 6;
            }

            return;
        }

        // Original vertical layout — unchanged for other pages.
        const int availableWidth = getWidth() - 26;
        const int itemHeight = juce::jmin (
            100,
            availableHeight / juce::jmax (1, (int) items.size())
        );

        int y = top;

        for (auto& item : items)
        {
            item.c->setBounds (12, y, availableWidth, itemHeight);
            y += itemHeight + 5;
        }
    }

private:
    struct Item
    {
        juce::Component* c;
        int w;
    };

    juce::String title;
    std::vector<Item> items;
    std::vector<std::unique_ptr<juce::Component>> owned;

    juce::Image backgroundImage;

    int width = 12;
    bool horizontalLayout = false;
    int postFxHeight = 0;

    int postFxOnOffOffsetY = 0;
    int postFxSwitchOffsetY = 0;
};


class Page : public juce::Component
{
public:
    void setHeader (std::unique_ptr<juce::Component> c, int h)
    {
        header = std::move (c);
        headerHeight = h;
        addAndMakeVisible (*header);
    }

    GroupPanel& addGroup (const juce::String& title)
    {
        groups.push_back (std::make_unique<GroupPanel> (title));
        addAndMakeVisible (*groups.back());
        return *groups.back();
    }

    void setCabLayout (bool enabled)
    {
        cabLayout = enabled;
    }

    // Special four-strip layout, used only by POST FX.
    void setPostFxLayout (bool enabled)
    {
        postFxLayout = enabled;

        if (postFxLayout)
        {
            for (auto& group : groups)
                group->setHorizontalLayout (true);
        }

        resized();
    }

    void resized() override
    {
        if (cabLayout && header && groups.size() >= 2)
        {
            const int sideW = 235;
            const int gap = 12;
            const int h = getHeight();

            groups[0]->setBounds (0, 0, sideW, getHeight());
            groups[1]->setBounds (
                getWidth() - sideW, 0,
                sideW, getHeight()
            );

            const int centerX = sideW + gap;
            const int centerW = getWidth() - 2 * (sideW + gap);

            header->setBounds (centerX, 0, centerW, h);
            return;
        }

        int y = 0;

        if (header)
        {
            header->setBounds (0, 0, getWidth(), headerHeight);
            y = headerHeight + 8;
        }
        
        // POST FX: independent height for every strip.
        if (postFxLayout)
        {
            constexpr int stripGap = 8;

            const int count = (int) groups.size();

            if (count == 0)
                return;

            const int availableHeight =
                juce::jmax (1, getHeight() - stripGap * (count - 1));

            int fixedHeight = 0;
            int flexibleCount = 0;

            for (const auto& group : groups)
            {
                const int h = group->getPostFxHeight();

                if (h > 0)
                    fixedHeight += h;
                else
                    ++flexibleCount;
            }

            const int flexibleHeight = flexibleCount > 0
                ? juce::jmax (1, (availableHeight - fixedHeight) / flexibleCount)
                : 0;

            int y = 0;

            for (auto& group : groups)
            {
                group->setHorizontalLayout (true);

                const int h = group->getPostFxHeight() > 0
                    ? group->getPostFxHeight()
                    : flexibleHeight;

                group->setBounds (
                    0,
                    y,
                    getWidth(),
                    h
                );

                y += h + stripGap;
            }

            return;
        }

        // Original layout — unchanged for PRE FX, AMP and CAB.
        int x = 0;

        for (auto& group : groups)
        {
            const int groupWidth = group->getNaturalWidth();

            if (x > 0 && x + groupWidth > getWidth())
            {
                x = 0;
                y += GroupPanel::height + 10;
            }

            group->setBounds (
                x, y,
                groupWidth,
                GroupPanel::height
            );

            x += groupWidth + 10;
        }
    }

private:
    std::unique_ptr<juce::Component> header;
    int headerHeight = 0;

    bool cabLayout = false;
    bool postFxLayout = false;

    std::vector<std::unique_ptr<GroupPanel>> groups;
};


// ============================ Pedals (PRE FX) ============================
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

class StompBox : public juce::Component
{
public:
    struct K { const char* id; const char* name; };

    StompBox (APVTS& a, const juce::String& t, juce::Colour c,
            const char* onId, std::vector<K> ks, juce::Image pedalImage)
        : title (t), colour (c), image (std::move (pedalImage))
    {
        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (a, k.id, k.name));
            addAndMakeVisible (*knobs.back());
        }

        addAndMakeVisible (foot);
        footAttach = std::make_unique<APVTS::ButtonAttachment> (a, onId, foot);
        foot.onStateChange = [this] { repaint(); };
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isValid())
        {
            g.drawImage (image,
                        getLocalBounds().toFloat(),
                        juce::RectanglePlacement::stretchToFit);
        }

        const bool on = foot.getToggleState();
        const auto fb = foot.getBounds().toFloat();
        const float ledY = fb.getY() + 23.0f;

        g.setColour (on ? juce::Colour (0xccff3b3b)
                        : juce::Colour (0x663a1515));
        g.fillEllipse (fb.getCentreX() - 8.0f, ledY, 16.0f, 16.0f);

        if (on)
        {
            g.setGradientFill (juce::ColourGradient (
                juce::Colour (0x00ff3b3b), fb.getCentreX(), ledY + 6.0f,
                juce::Colour (0x00ff3b3b), fb.getCentreX() + 20.0f,
                ledY + 6.0f, true));

            g.fillEllipse (fb.getCentreX() - 20.0f,
                        ledY - 14.0f, 40.0f, 40.0f);
        }

        g.setColour (juce::Colours::white);
        g.setFont (Ui::font (16.0f, true)); 
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (14, 22);
        const int cols = 3, kh = 104;
        const int kw = 65;
        const int rows = ((int) knobs.size() + cols - 1) / cols;
        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const int row = i / cols;
            const int inRow = juce::jmin (cols, (int) knobs.size() - row * cols);
            const int x0 = r.getX() + (r.getWidth() - inRow * kw) / 2;

            const juce::Rectangle<int> cell (x0 + (i % cols) * kw, r.getY() + row * (kh + 6), kw, kh);
            const int knobW = 62, knobH = 80;   // μικρότερα νούμερα = μικρότερα knobs
            knobs[(size_t) i]->setBounds (cell.withSizeKeepingCentre (knobW, knobH));
        }
        (void) rows;
        const int fs = 72;
        foot.setBounds (getWidth() / 2 - fs / 2, getHeight() - 36 - fs - 14, fs, fs);
    }

private:
    juce::String title;
    juce::Colour colour;
    std::vector<std::unique_ptr<Knob>> knobs;
    FootSwitch foot;
    std::unique_ptr<APVTS::ButtonAttachment> footAttach;
    juce::Image image;
};

class PedalBoard : public juce::Component
{
public:
    StompBox& add (std::unique_ptr<StompBox> s)
    {
        addAndMakeVisible (*s);
        boxes.push_back (std::move (s));
        return *boxes.back();
    }
    void resized() override
    {
        if (boxes.empty()) return;
        const int gap = 10;
        const int w = (getWidth() - gap * ((int) boxes.size() - 1)) / (int) boxes.size();
        for (size_t i = 0; i < boxes.size(); ++i)
            boxes[i]->setBounds ((int) i * (w + gap), 0, w, getHeight());
    }
private:
    std::vector<std::unique_ptr<StompBox>> boxes;
};

// ============================ Amp head ============================
class AmpFace : public juce::Component
{
public:
    explicit AmpFace (APVTS& a)
    {
        image = juce::ImageCache::getFromMemory (BinaryData::amp_png, BinaryData::amp_pngSize);
        channel = std::make_unique<ChannelSwitch> (a, "ampChannel");
        addAndMakeVisible (*channel);

        const std::pair<const char*, const char*> ks[] {
            { "ampPreGain", "Pre Gain" },
            { "ampTight", "Tight" },
            { "ampLow", "Low" },
            { "ampMid", "Mid" },
            { "ampHigh", "High" },
            { "ampPostGain", "Post Gain" },
            { "ampResonance", "Resonance" },
            { "ampPresence", "Presence" },
            { "ampMaster", "Master" }
        };

        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (a, k.first, k.second, nullptr,
                                                     juce::Colour (0xffa4edcd),    // χρώμα τιμής
                                                     juce::Colour (0xffa4edcd)));  // χρώμα title
            addAndMakeVisible (*knobs.back());
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isValid())
        {
            g.drawImage (
                image,
                getLocalBounds().toFloat(),
                juce::RectanglePlacement::stretchToFit
            );
        }
    }

    void resized() override
    {
        auto panel = getLocalBounds()
                         .reduced (20)
                         .removeFromBottom (128)
                         .reduced (8, 4);

        // Channel control — unchanged
        auto chan = panel.removeFromLeft (120);
        channel->setBounds (
        chan.withSizeKeepingCentre (130, 78).translated (140, -14) // Changable
        );

        panel.removeFromRight (56);

        // Individual AMP knob cells
        const int cellWidth = 72;
        const int groupWidth = cellWidth * (int) knobs.size();
        panel = panel.withX (panel.getX() + (panel.getWidth() - groupWidth) / 2);

        // Smaller AMP knobs only
        const int knobWidth = 62;
        const int knobHeight = 90;

        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto cell = juce::Rectangle<int> (
                panel.getX() + (int) i * cellWidth,
                panel.getY(),
                cellWidth,
                panel.getHeight()
            );

            knobs[i]->setBounds (
                cell.withSizeKeepingCentre (
                    knobWidth,
                    knobHeight
                ).translated (48, -14) // Changable
            );
        }
    }

private:
    juce::Image image;
    std::unique_ptr<ChannelSwitch> channel;
    std::vector<std::unique_ptr<Knob>> knobs;
};

// ============================ Cabinet graphic ============================
class CabFace : public juce::Component
{
public:
    CabFace()
    {
        image = juce::ImageCache::getFromMemory (
            BinaryData::cab_png,
            BinaryData::cab_pngSize
        );
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat()
            .withSizeKeepingCentre (560.0f, getHeight() - 8.0f);

        if (image.isValid())
        {
            g.drawImage (image, bounds,
                         juce::RectanglePlacement::stretchToFit);
        }
    }

private:
    juce::Image image;
};