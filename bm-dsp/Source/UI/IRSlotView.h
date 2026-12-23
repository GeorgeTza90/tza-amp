#pragma once
#include "UiCommon.h"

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
