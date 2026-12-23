#pragma once
#include "UiCommon.h"
#include "Controls.h"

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
