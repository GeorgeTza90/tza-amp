#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

using APVTS = juce::AudioProcessorValueTreeState;

namespace Ui
{
    const juce::Colour bg     { 0xff0b0a10 };
    const juce::Colour panel  { 0xff1a1822 };
    const juce::Colour accent { 0xffb04dff };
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

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hl, bool) override
    {
        const auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const float h = 16.0f, w = 30.0f;
        const juce::Rectangle<float> pill (r.getX() + 1.0f, r.getCentreY() - h / 2.0f, w, h);
        g.setColour (on ? Ui::accent : juce::Colour (0xff3a3744));
        g.fillRoundedRectangle (pill, h / 2.0f);
        const float tx = on ? pill.getRight() - h + 2.0f : pill.getX() + 2.0f;
        g.setColour (juce::Colours::white.withAlpha (hl ? 1.0f : 0.92f));
        g.fillEllipse (tx, pill.getY() + 2.0f, h - 4.0f, h - 4.0f);
        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (on ? juce::Colours::white : Ui::dim);
            g.setFont (Ui::font (13.0f, true));
            g.drawText (b.getButtonText(), r.withTrimmedLeft (w + 8.0f).toNearestInt(), juce::Justification::centredLeft);
        }
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider&) override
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
        g.setColour (juce::Colours::white);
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
public:
    Knob (APVTS& a, const juce::String& id, const juce::String& name, const char* toggleId = nullptr)
        : attach (a, id, slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 16);
        auto* p = a.getParameter (id);
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (Ui::font (12.0f, true));
        label.setJustificationType (toggleId ? juce::Justification::centredRight : juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffc4c4cc));
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
        if (toggleId)
        {
            toggle = std::make_unique<juce::ToggleButton>();
            addAndMakeVisible (*toggle);
            toggleAttach = std::make_unique<APVTS::ButtonAttachment> (a, toggleId, *toggle);
        }
    }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (18);
        if (toggle) { toggle->setBounds (top.removeFromRight (34)); top.removeFromRight (2); }
        label.setBounds (top);
        slider.setBounds (r);
    }
private:
    juce::Slider slider;
    juce::Label label;
    APVTS::SliderAttachment attach;
    std::unique_ptr<juce::ToggleButton> toggle;
    std::unique_ptr<APVTS::ButtonAttachment> toggleAttach;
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
        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (Ui::font (12.0f, true));
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffc4c4cc));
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

// ============================ Group panel / Page ============================
class GroupPanel : public juce::Component
{
public:
    static constexpr int height = 168;

    explicit GroupPanel (const juce::String& t) : title (t) {}

    void addKnob (APVTS& a, const char* id, const char* name, int w = 94)   { add (std::make_unique<Knob> (a, id, name), w); }
    void addToggle (APVTS& a, const char* id, const char* name, int w = 94) { add (std::make_unique<ToggleCtl> (a, id, name), w); }
    void addChoice (APVTS& a, const char* id, const char* name)             { add (std::make_unique<ChoiceCtl> (a, id, name), 116); }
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
        g.setColour (Ui::panel.withAlpha (0.92f));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        g.setColour (juce::Colour (0xff2c2a38));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.setColour (Ui::accent);
        g.setFont (Ui::font (12.0f, true));
        g.drawText (title, 14, 7, getWidth() - 20, 18, juce::Justification::centredLeft);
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
    void setHeader (std::unique_ptr<juce::Component> c, int h)
    {
        header = std::move (c); headerHeight = h; addAndMakeVisible (*header);
    }
    GroupPanel& addGroup (const juce::String& title)
    {
        groups.push_back (std::make_unique<GroupPanel> (title));
        addAndMakeVisible (*groups.back());
        return *groups.back();
    }
    void resized() override
    {
        int y = 0;
        if (header) { header->setBounds (0, 0, getWidth(), headerHeight); y = headerHeight + 8; }
        int x = 0;
        for (auto& g : groups)
        {
            const int gw = g->getNaturalWidth();
            if (x > 0 && x + gw > getWidth()) { x = 0; y += GroupPanel::height + 10; }
            g->setBounds (x, y, gw, GroupPanel::height);
            x += gw + 10;
        }
    }
private:
    std::unique_ptr<juce::Component> header;
    int headerHeight = 0;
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
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6ec), b.getX(), b.getY(),
                                                 juce::Colour (0xff6e6e78), b.getRight(), b.getBottom(), false));
        g.fillEllipse (b);
        auto in = b.reduced (b.getWidth() * 0.16f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0xff55555e : 0xff9a9aa4), in.getX(), in.getY(),
                                                 juce::Colour (0xff3a3a42), in.getRight(), in.getBottom(), false));
        g.fillEllipse (in);
        if (hl) { g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillEllipse (b); }
    }
};

class StompBox : public juce::Component
{
public:
    struct K { const char* id; const char* name; };

    StompBox (APVTS& a, const juce::String& t, juce::Colour c, const char* onId, std::vector<K> ks)
        : title (t), colour (c)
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
        auto b = getLocalBounds().toFloat().reduced (4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (b.translated (0, 4), 14.0f);
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.25f), b.getX(), b.getY(),
                                                 colour.darker (0.55f), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, 14.0f);
        g.setColour (colour.darker (0.9f));
        g.drawRoundedRectangle (b, 14.0f, 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        for (float sx : { b.getX() + 14.0f, b.getRight() - 14.0f })
            g.fillEllipse (sx - 4.0f, b.getY() + 10.0f, 8.0f, 8.0f);

        const bool on = foot.getToggleState();
        const auto fb = foot.getBounds().toFloat();
        const float ledY = fb.getY() - 22.0f;
        g.setColour (on ? juce::Colour (0xffff3b3b) : juce::Colour (0xff3a1515));
        g.fillEllipse (fb.getCentreX() - 6.0f, ledY, 12.0f, 12.0f);
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0x80ff3b3b), fb.getCentreX(), ledY + 6.0f,
                                                     juce::Colour (0x00ff3b3b), fb.getCentreX() + 20.0f, ledY + 6.0f, true));
            g.fillEllipse (fb.getCentreX() - 20.0f, ledY - 14.0f, 40.0f, 40.0f);
        }
        g.setColour (juce::Colours::white);
        g.setFont (Ui::font (16.0f, true));
        g.drawText (title, getLocalBounds().removeFromBottom (36).toFloat().translated (0, -6).toNearestInt(), juce::Justification::centred);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (14, 22);
        const int cols = 3, kh = 104;
        const int kw = r.getWidth() / cols;
        const int rows = ((int) knobs.size() + cols - 1) / cols;
        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const int row = i / cols;
            const int inRow = juce::jmin (cols, (int) knobs.size() - row * cols);
            const int x0 = r.getX() + (r.getWidth() - inRow * kw) / 2;
            knobs[(size_t) i]->setBounds (x0 + (i % cols) * kw, r.getY() + row * (kh + 6), kw, kh);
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
        channel = std::make_unique<ChoiceCtl> (a, "ampChannel", "Channel");
        addAndMakeVisible (*channel);
        const std::pair<const char*, const char*> ks[] {
            { "ampPreGain", "Pre Gain" }, { "ampTight", "Tight" }, { "ampLow", "Low" }, { "ampMid", "Mid" },
            { "ampHigh", "High" }, { "ampPostGain", "Post Gain" }, { "ampResonance", "Resonance" },
            { "ampPresence", "Presence" }, { "ampMaster", "Master" } };
        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (a, k.first, k.second));
            addAndMakeVisible (*knobs.back());
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const float cx = b.getCentreX();

        // χερούλι
        g.setColour (juce::Colour (0xff17161c));
        g.drawRoundedRectangle (cx - 130.0f, 6.0f, 260.0f, 56.0f, 20.0f, 11.0f);
        g.setColour (juce::Colour (0xff2c2b34));
        g.drawRoundedRectangle (cx - 130.0f, 6.0f, 260.0f, 56.0f, 20.0f, 2.0f);

        // σώμα
        const auto body = juce::Rectangle<float> (b.getX() + 4.0f, 40.0f, b.getWidth() - 8.0f, b.getHeight() - 44.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff26242e), body.getX(), body.getY(),
                                                 juce::Colour (0xff0f0e13), body.getX(), body.getBottom(), false));
        g.fillRoundedRectangle (body, 12.0f);
        g.setColour (juce::Colour (0xff3c3948));
        g.drawRoundedRectangle (body.reduced (0.5f), 12.0f, 1.5f);

        // grille
        auto grille = body.reduced (16.0f);
        grille.removeFromBottom (140.0f);
        g.setColour (juce::Colour (0xff0b0a0f));
        g.fillRoundedRectangle (grille, 8.0f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (grille.toNearestInt());
            g.setColour (juce::Colour (0xff17151f));
            for (float y = grille.getY() + 8.0f; y < grille.getBottom(); y += 22.0f)
                for (float x = grille.getX() + 8.0f; x < grille.getRight(); x += 22.0f)
                    g.fillEllipse (x, y, 12.0f, 12.0f);

            const auto c = grille.getCentre();
            const float R = juce::jmin (grille.getWidth(), grille.getHeight()) * 0.36f;
            g.setGradientFill (juce::ColourGradient (Ui::accent.withAlpha (0.75f), c.x, c.y,
                                                     Ui::accent.withAlpha (0.0f), c.x + R * 1.9f, c.y, true));
            g.fillEllipse (c.x - R * 1.9f, c.y - R * 1.9f, R * 3.8f, R * 3.8f);
            g.setColour (Ui::accent.brighter (0.3f));
            g.drawEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f, 6.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a44), c.x - R * 0.4f, c.y - R * 0.5f,
                                                     juce::Colour (0xff050507), c.x + R * 0.6f, c.y + R * 0.8f, false));
            g.fillEllipse (c.x - R * 0.86f, c.y - R * 0.86f, R * 1.72f, R * 1.72f);
        }

        // πάνελ ελέγχων
        auto panel = body.reduced (16.0f).removeFromBottom (128.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1c24), panel.getX(), panel.getY(),
                                                 juce::Colour (0xff121116), panel.getX(), panel.getBottom(), false));
        g.fillRoundedRectangle (panel, 8.0f);
        g.setColour (juce::Colour (0xff34323f));
        g.drawRoundedRectangle (panel, 8.0f, 1.0f);

        // led
        g.setColour (Ui::accent);
        g.fillEllipse (panel.getRight() - 40.0f, panel.getCentreY() - 7.0f, 14.0f, 14.0f);
        g.setColour (Ui::accent.withAlpha (0.25f));
        g.fillEllipse (panel.getRight() - 48.0f, panel.getCentreY() - 15.0f, 30.0f, 30.0f);
    }

    void resized() override
    {
        auto panel = getLocalBounds().reduced (20).removeFromBottom (128).reduced (8, 4);
        auto chan = panel.removeFromLeft (120);
        channel->setBounds (chan.withSizeKeepingCentre (110, 70));
        panel.removeFromRight (56);
        const int kw = panel.getWidth() / (int) knobs.size();
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds (panel.getX() + (int) i * kw, panel.getY(), kw, panel.getHeight());
    }

private:
    std::unique_ptr<ChoiceCtl> channel;
    std::vector<std::unique_ptr<Knob>> knobs;
};

// ============================ Cabinet graphic ============================
class CabFace : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().withSizeKeepingCentre (560.0f, getHeight() - 8.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (b.translated (0, 6), 10.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff201f27), b.getX(), b.getY(),
                                                 juce::Colour (0xff0d0c11), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (juce::Colour (0xff3c3948));
        g.drawRoundedRectangle (b, 10.0f, 2.0f);

        auto grille = b.reduced (16.0f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (grille.toNearestInt());
            g.setColour (juce::Colour (0xff121118));
            g.fillRect (grille);
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            for (float y = grille.getY(); y < grille.getBottom(); y += 3.0f) g.drawHorizontalLine ((int) y, grille.getX(), grille.getRight());
            for (float x = grille.getX(); x < grille.getRight(); x += 3.0f) g.drawVerticalLine ((int) x, grille.getY(), grille.getBottom());
        }
        const float cw = grille.getWidth() / 2.0f, ch = grille.getHeight() / 2.0f;
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 2; ++c)
            {
                const auto cell = juce::Rectangle<float> (grille.getX() + (float) c * cw, grille.getY() + (float) r * ch, cw, ch);
                const auto ct = cell.getCentre();
                const float R = juce::jmin (cw, ch) * 0.42f;
                for (int k = 0; k < 5; ++k)
                {
                    g.setColour (juce::Colour (k == 4 ? 0xff040406 : 0xff1c1b24).brighter (0.04f * (float) (4 - k)));
                    const float rr = R * (1.0f - (float) k * 0.19f);
                    g.drawEllipse (ct.x - rr, ct.y - rr, rr * 2.0f, rr * 2.0f, k == 0 ? 3.0f : 1.4f);
                }
                g.setColour (Ui::accent.withAlpha (0.55f));
                g.drawEllipse (ct.x - R * 0.2f, ct.y - R * 0.2f, R * 0.4f, R * 0.4f, 1.5f);
            }
        g.setColour (Ui::dim);
        g.setFont (Ui::font (12.0f, true));
        g.drawText ("4 x 12", b.toNearestInt().removeFromBottom (18).translated (0, -1), juce::Justification::centred);
    }
};
