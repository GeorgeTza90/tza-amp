#include "PluginEditor.h"

GuitarChainEditor::GuitarChainEditor (GuitarChainProcessor& p)
    : AudioProcessorEditor (&p), proc (p), gainAttach (p.apvts, "inputGain", gainKnob)
{
    gainKnob.setTextValueSuffix (" dB");
    addAndMakeVisible (gainKnob);

    gainLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (gainLabel);

    tunerLabel.setJustificationType (juce::Justification::centred);
    tunerLabel.setFont (juce::FontOptions (28.0f));
    tunerLabel.setText ("--", juce::dontSendNotification);
    addAndMakeVisible (tunerLabel);

    setSize (360, 300);
    startTimerHz (20);
}

void GuitarChainEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff1b1b1f)); }

void GuitarChainEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    tunerLabel.setBounds (r.removeFromTop (80));
    gainLabel.setBounds (r.removeFromTop (20));
    gainKnob.setBounds (r);
}

void GuitarChainEditor::timerCallback()
{
    const float f = proc.getInput().tuner.detect (proc.getSampleRate_());
    if (f <= 0.0f) { tunerLabel.setText ("--", juce::dontSendNotification); return; }

    const float ref   = proc.apvts.getRawParameterValue ("tunerRef")->load();
    const double midi = 69.0 + 12.0 * std::log2 (f / ref);
    const int note    = (int) std::lround (midi);
    const int cents   = (int) std::lround ((midi - note) * 100.0);

    static const char* names[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    const juce::String text = juce::String (names[((note % 12) + 12) % 12])
                            + juce::String (note / 12 - 1) + "  "
                            + (cents >= 0 ? "+" : "") + juce::String (cents) + "c";
    tunerLabel.setText (text, juce::dontSendNotification);
}
