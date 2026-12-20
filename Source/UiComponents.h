#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

using APVTS = juce::AudioProcessorValueTreeState;

namespace Ui
{
    const juce::Colour bg      { 0xff15161a };
    const juce::Colour panel   { 0xff202228 };
    const juce::Colour accent  { 0xffe8a33d };
    const juce::Colour dim     { 0xff8b8f9a };
}

class DarkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Ui::bg);
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ToggleButton::tickColourId, Ui::accent);
        setColour (juce::TextButton::buttonOnColourId, Ui::accent);
        setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider&) override
    {
        const float d = (float) juce::jmin (w, h) - 16.0f;
        const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
        const float ang = startA + pos * (endA - startA);

        g.setColour (juce::Colour (0xff2c2f38));
        g.fillEllipse (juce::Rectangle<float> (d - 12, d - 12).withCentre (c));

        juce::Path track;
        track.addCentredArc (c.x, c.y, d / 2 - 2, d / 2 - 2, 0.0f, startA, endA, true);
        g.setColour (juce::Colour (0xff3b3e49));
        g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path val;
        val.addCentredArc (c.x, c.y, d / 2 - 2, d / 2 - 2, 0.0f, startA, ang, true);
        g.setColour (Ui::accent);
        g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path p;
        p.addRoundedRectangle (-1.5f, -(d / 2 - 12), 3.0f, 13.0f, 1.5f);
        g.setColour (juce::Colours::white);
        g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }
};

class Knob : public juce::Component
{
public:
    Knob (APVTS& a, const juce::String& id, const juce::String& name) : attach (a, id, slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        slider.setDoubleClickReturnValue (true, a.getParameter (id)->convertFrom0to1 (a.getParameter (id)->getDefaultValue()));
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Ui::dim);
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (18));
        slider.setBounds (r);
    }
private:
    juce::Slider slider;
    juce::Label label;
    APVTS::SliderAttachment attach;
};

class ToggleCtl : public juce::Component
{
public:
    ToggleCtl (APVTS& a, const juce::String& id, const juce::String& name)
    {
        button.setButtonText (name);
        addAndMakeVisible (button);
        attach = std::make_unique<APVTS::ButtonAttachment> (a, id, button);
    }
    void resized() override { button.setBounds (getLocalBounds().withSizeKeepingCentre (getWidth() - 4, 32)); }
private:
    juce::ToggleButton button;
    std::unique_ptr<APVTS::ButtonAttachment> attach;
};

class ChoiceCtl : public juce::Component
{
public:
    ChoiceCtl (APVTS& a, const juce::String& id, const juce::String& name)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            combo.addItemList (p->choices, 1);
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, Ui::dim);
        addAndMakeVisible (combo);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::ComboBoxAttachment> (a, id, combo);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (18));
        combo.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 30));
    }
private:
    juce::ComboBox combo;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
};

class TunerDisplay : public juce::Component
{
public:
    void setReading (const juce::String& n, int c, bool valid)
    {
        note = n; cents = c; hasPitch = valid; repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (6);
        g.setColour (juce::Colour (0xff181a1f));
        g.fillRoundedRectangle (r, 6.0f);

        g.setColour (hasPitch ? juce::Colours::white : Ui::dim);
        g.setFont (juce::FontOptions (46.0f, juce::Font::bold));
        g.drawText (hasPitch ? note : juce::String ("--"), r.withTrimmedBottom (50).toNearestInt(), juce::Justification::centred);

        auto bar = r.removeFromBottom (44).reduced (14, 10);
        g.setColour (juce::Colour (0xff3b3e49));
        g.fillRoundedRectangle (bar.withSizeKeepingCentre (bar.getWidth(), 4.0f), 2.0f);
        g.fillRect (bar.getCentreX() - 1.0f, bar.getY(), 2.0f, bar.getHeight());
        if (hasPitch)
        {
            const float x = bar.getCentreX() + (juce::jlimit (-50, 50, cents) / 50.0f) * (bar.getWidth() / 2.0f);
            g.setColour (std::abs (cents) <= 5 ? juce::Colours::limegreen : Ui::accent);
            g.fillEllipse (x - 7.0f, bar.getCentreY() - 7.0f, 14.0f, 14.0f);
            g.setFont (13.0f);
            g.setColour (Ui::dim);
            g.drawText ((cents >= 0 ? "+" : "") + juce::String (cents) + " c",
                        bar.translated (0, 16).toNearestInt(), juce::Justification::centred);
        }
    }
private:
    juce::String note;
    int cents = 0;
    bool hasPitch = false;
};

class IRSlotView : public juce::Component
{
public:
    explicit IRSlotView (const juce::String& title)
    {
        titleLabel.setText (title, juce::dontSendNotification);
        titleLabel.setColour (juce::Label::textColourId, Ui::dim);
        nameLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (titleLabel); addAndMakeVisible (nameLabel);
        addAndMakeVisible (loadButton); addAndMakeVisible (clearButton);
    }
    void setName (const juce::String& n) { nameLabel.setText (n, juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds();
        titleLabel.setBounds (r.removeFromTop (20));
        nameLabel.setBounds (r.removeFromTop (28));
        r.removeFromTop (6);
        loadButton.setBounds (r.removeFromLeft (80).withHeight (30));
        r.removeFromLeft (8);
        clearButton.setBounds (r.removeFromLeft (70).withHeight (30));
    }
    juce::TextButton loadButton { "Load IR" }, clearButton { "Clear" };
private:
    juce::Label titleLabel, nameLabel;
};

class GroupPanel : public juce::Component
{
public:
    static constexpr int height = 164;

    explicit GroupPanel (const juce::String& t) : title (t) {}

    void addKnob (APVTS& a, const char* id, const char* name)   { add (std::make_unique<Knob> (a, id, name), 94); }
    void addToggle (APVTS& a, const char* id, const char* name) { add (std::make_unique<ToggleCtl> (a, id, name), 94); }
    void addChoice (APVTS& a, const char* id, const char* name) { add (std::make_unique<ChoiceCtl> (a, id, name), 116); }
    void add (std::unique_ptr<juce::Component> c, int w)
    {
        addAndMakeVisible (*c);
        items.push_back ({ c.get(), w });
        owned.push_back (std::move (c));
        width += w + 6;
    }
    int getNaturalWidth() const { return width + 6; }

    void paint (juce::Graphics& g) override
    {
        g.setColour (Ui::panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        g.setColour (Ui::accent);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (title, 14, 6, getWidth() - 20, 20, juce::Justification::centredLeft);
    }
    void resized() override
    {
        int x = 12;
        for (auto& it : items) { it.c->setBounds (x, 30, it.w, height - 38); x += it.w + 6; }
    }
private:
    struct Item { juce::Component* c; int w; };
    juce::String title;
    std::vector<Item> items;
    std::vector<std::unique_ptr<juce::Component>> owned;
    int width = 12;
};

class Page : public juce::Component
{
public:
    GroupPanel& addGroup (const juce::String& title)
    {
        groups.push_back (std::make_unique<GroupPanel> (title));
        addAndMakeVisible (*groups.back());
        return *groups.back();
    }
    void resized() override
    {
        int x = 0, y = 0;
        for (auto& g : groups)
        {
            const int gw = g->getNaturalWidth();
            if (x > 0 && x + gw > getWidth()) { x = 0; y += GroupPanel::height + 10; }
            g->setBounds (x, y, gw, GroupPanel::height);
            x += gw + 10;
        }
    }
private:
    std::vector<std::unique_ptr<GroupPanel>> groups;
};
