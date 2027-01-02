#pragma once
#include "StompBox.h"

// ============================ EQ ============================
class EqPedal : public StompBox
{
public:
    explicit EqPedal (APVTS& a)
        : StompBox (a, "peqOn", juce::ImageCache::getFromMemory (BinaryData::eq_png, BinaryData::eq_pngSize))
    {
        const juce::Colour title (0xffc4c4cc);   // Changable: χρώμα τίτλων

        // η σειρά μετράει για το layout
        addKnob ("peqLowQ", "Q", title).setSmallBlack();
        addKnob ("peqMidQ", "Q", title).setSmallBlack();
        addKnob ("peqHighQ", "Q", title).setSmallBlack();
        addKnob ("peqLow", "Low", title);
        addKnob ("peqMid", "Mid", title);
        addKnob ("peqHigh", "High", title);
        addKnob ("peqLowFreq", "Freq", title);
        addKnob ("peqMidFreq", "Freq", title);
        addKnob ("peqHighFreq", "Freq", title);
        addKnob ("peqHp", "HPF", title).setSmallBlack();
        addKnob ("peqLowShelf", "Lo Sh", title).setSmallBlack();
        addKnob ("peqHighShelf", "Hi Sh", title).setSmallBlack();
        addKnob ("peqLp", "LPF", title).setSmallBlack();
        addKnob ("peqBoost", "Boost", title);

        addAndMakeVisible (boostFoot);
        boostAttach = std::make_unique<APVTS::ButtonAttachment> (a, "peqBoostOn", boostFoot);
        boostFoot.onStateChange = [this] { repaint(); };
    }

    void paint (juce::Graphics& g) override
    {
        StompBox::paint (g);
        drawLed (g, boostFoot);

        // Τι κάνει το κάθε footswitch
        g.setColour (juce::Colours::white);   // Changable: BOOST / EQ ON
        g.setFont (Ui::font (11.0f, true));
        g.drawText ("BOOST", boostFoot.getX(), boostFoot.getY() - 14, boostFoot.getWidth(), 14,
                    juce::Justification::centred);
        g.drawText ("EQ ON", foot.getX(), foot.getY() - 14, foot.getWidth(), 14,
                    juce::Justification::centred);
    }

    // Σειρές: Q / Gain / Freq / Φίλτρα, και κάτω Boost knob, και από κάτω Boost footswitch - Bypass
    void resized() override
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
        knobs[13]->setBounds (getWidth() / 2 - 23, footY() - 34, 46, 58);
        boostFoot.setBounds (getWidth() / 2 - eqFs - 24, footY() + 14, eqFs, eqFs);
        foot.setBounds (getWidth() / 2 + 24, footY() + 14, eqFs, eqFs);
    }

private:
    FootSwitch boostFoot;
    std::unique_ptr<APVTS::ButtonAttachment> boostAttach;
};