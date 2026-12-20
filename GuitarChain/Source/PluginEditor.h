#pragma once
#include "PluginProcessor.h"

// Προσωρινό GUI: μόνο για να δοκιμάσουμε το Layer 1. Το εικαστικό το φτιάχνουμε μετά.
class GuitarChainEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GuitarChainEditor (GuitarChainProcessor&);
    ~GuitarChainEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    GuitarChainProcessor& proc;
    juce::Slider gainKnob { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label gainLabel { {}, "Input Gain" };
    juce::Label tunerLabel;
    juce::AudioProcessorValueTreeState::SliderAttachment gainAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainEditor)
};
