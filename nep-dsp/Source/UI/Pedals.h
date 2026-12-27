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
        : title (t), colour (c), isEq (juce::String (onId) == "peqOn"),
          isComp (juce::String (onId) == "compOn"),
          isOct (juce::String (onId) == "octOn"), image (std::move (pedalImage))
    {
        // Το EQ έχει δικά του controls (η σειρά μετράει για το layout)
        if (isEq)
            ks = { { "peqLowQ", "Q" },        { "peqMidQ", "Q" },        { "peqHighQ", "Q" },
                   { "peqLow", "Low" },       { "peqMid", "Mid" },       { "peqHigh", "High" },
                   { "peqLowFreq", "Freq" },  { "peqMidFreq", "Freq" },  { "peqHighFreq", "Freq" },
                   { "peqHp", "HPF" },        { "peqLowShelf", "Lo Sh" },
                   { "peqHighShelf", "Hi Sh" }, { "peqLp", "LPF" },
                   { "peqBoost", "Boost" } };

        // Compressor: Thresh / Gain ανά μπάντα, και κοινά Attack, Release, Ratio
        if (isComp)
            ks = { { "compLowThresh", "Lo Thr" },  { "compThresh", "Mid Thr" },  { "compHighThresh", "Hi Thr" },
                   { "compLowMakeup", "Lo Gain" }, { "compMakeup", "Mid Gain" }, { "compHighMakeup", "Hi Gain" },
                   { "compAttack", "Attack" },     { "compRelease", "Release" }, { "compRatio", "Ratio" } };

        // Octaver: και οι δύο πέμπτες
        if (isOct)
            ks = { { "octDry", "Dry" }, { "octDown", "Oct -1" }, { "octUp", "Oct +1" },
                   { "octFifthDown", "-5th" }, { "octFifthUp", "+5th" } };

        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (a, k.id, k.name));
            addAndMakeVisible (*knobs.back());

            // Μικρά μαύρα knobs: Q (0-2), φίλτρα και shelves (9-12)
            const int i = (int) knobs.size() - 1;
            // και τα τρία Threshold του compressor (0-2)
            if ((isEq && (i < 3 || (i >= 9 && i <= 12))) || (isComp && i < 3) || (isOct && i >= 3))
                knobs.back()->setSmallBlack();
        }

        addAndMakeVisible (foot);
        footAttach = std::make_unique<APVTS::ButtonAttachment> (a, onId, foot);
        foot.onStateChange = [this] { repaint(); };

        if (isEq)
        {
            addAndMakeVisible (boostFoot);
            boostAttach = std::make_unique<APVTS::ButtonAttachment> (a, "peqBoostOn", boostFoot);
            boostFoot.onStateChange = [this] { repaint(); };
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isValid())
        {
            g.drawImage (image,
                        getLocalBounds().toFloat(),
                        juce::RectanglePlacement::stretchToFit);
        }

        drawLed (g, foot);
        if (isEq)
        {
            drawLed (g, boostFoot);

            // Τι κάνει το κάθε footswitch
            g.setColour (juce::Colours::white);
            g.setFont (Ui::font (11.0f, true));
            g.drawText ("BOOST", boostFoot.getX(), boostFoot.getY() - 14, boostFoot.getWidth(), 14,
                        juce::Justification::centred);
            g.drawText ("EQ ON", foot.getX(), foot.getY() - 14, foot.getWidth(), 14,
                        juce::Justification::centred);
        }
    }

    void resized() override
    {
        const int fs = 72;
        const int footY = getHeight() - 36 - fs - 14;

        if (isEq)
        {
            layoutEq (fs, footY);
            return;
        }

        if (isComp)
        {
            const int bandW = 68;
            const int x3 = (getWidth() - 3 * bandW) / 2;

            for (int i = 0; i < (int) knobs.size(); ++i)
            {
                const int row = i / 3;
                const int y = row == 0 ? 22 : (row == 1 ? 68 : 142);
                knobs[(size_t) i]->setBounds (x3 + (i % 3) * bandW, y, bandW, row == 0 ? 46 : 74);
            }

            foot.setBounds (getWidth() / 2 - fs / 2, footY, fs, fs);
            return;
        }

        auto r = getLocalBounds().reduced (14, 22);

        if (isOct)
        {
            const int w = 65, x3 = (getWidth() - 3 * w) / 2;
            for (int i = 0; i < 3; ++i)
                knobs[(size_t) i]->setBounds (x3 + i * w, 34, w, 80);
            for (int i = 0; i < 2; ++i)
                knobs[(size_t) (i + 3)]->setBounds (getWidth() / 2 - w + i * w, 118, w, 46);

            foot.setBounds (getWidth() / 2 - fs / 2, footY, fs, fs);
            return;
        }
        const int cols = 3, kh = 104;
        const int kw = 65;
        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const int row = i / cols;
            const int inRow = juce::jmin (cols, (int) knobs.size() - row * cols);
            const int x0 = r.getX() + (r.getWidth() - inRow * kw) / 2;

            const juce::Rectangle<int> cell (x0 + (i % cols) * kw, r.getY() + row * (kh + 6), kw, kh);
            const int knobW = 62, knobH = 80;   // μικρότερα νούμερα = μικρότερα knobs
            knobs[(size_t) i]->setBounds (cell.withSizeKeepingCentre (knobW, knobH));
        }
        foot.setBounds (getWidth() / 2 - fs / 2, footY, fs, fs);
    }

private:
    // Σειρές: Q / Gain / Freq / Φίλτρα, και κάτω Boost knob, και από κάτω Boost footswitch - Bypass
    void layoutEq (int fs, int footY)
    {
        const int bandW = 68, filterW = 54;
        const int x3 = (getWidth() - 3 * bandW) / 2;
        const int x4 = (getWidth() - 4 * filterW) / 2;

        for (int i = 0; i < 3; ++i)
        {
            const int x = x3 + i * bandW;
            knobs[(size_t) i]->setBounds (x, 16, bandW, 46);          // Q (μικρό)
            knobs[(size_t) (i + 3)]->setBounds (x, 62, bandW, 74);    // Gain
            knobs[(size_t) (i + 6)]->setBounds (x, 136, bandW, 74);   // Freq
        }

        for (int i = 0; i < 4; ++i)
            knobs[(size_t) (i + 9)]->setBounds (x4 + i * filterW, 211, filterW, 46);

        // Boost knob μόνο του πιο πάνω, τα δύο footswitches κοντά από κάτω
        const int eqFs = 66;
        knobs[13]->setBounds (getWidth() / 2 - 23, footY - 34, 46, 58);
        boostFoot.setBounds (getWidth() / 2 - eqFs - 24, footY + 14, eqFs, eqFs);
        foot.setBounds (getWidth() / 2 + 24, footY + 14, eqFs, eqFs);
        juce::ignoreUnused (fs);
    }

    static void drawLed (juce::Graphics& g, const juce::Button& b)
    {
        const auto fb = b.getBounds().toFloat();
        g.setColour (b.getToggleState() ? juce::Colour (0xccff3b3b)
                                        : juce::Colour (0x663a1515));
        g.fillEllipse (fb.getCentreX() - 8.0f, fb.getY() + 23.0f, 16.0f, 16.0f);
    }

    juce::String title;
    juce::Colour colour;
    bool isEq = false, isComp = false, isOct = false;
    std::vector<std::unique_ptr<Knob>> knobs;
    FootSwitch foot, boostFoot;
    std::unique_ptr<APVTS::ButtonAttachment> footAttach, boostAttach;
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