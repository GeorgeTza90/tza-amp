#pragma once
#include "../UiCommon.h"

// ============================ ChoiceCtl ============================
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