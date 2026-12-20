#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* kSlotIds[] = { "bypassGate", "bypassPreFx", "bypassAmp",
                                  "bypassCab",  "bypassPostFx", "bypassOutput" };

juce::AudioProcessorValueTreeState::ParameterLayout GuitarChainProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "inputGain", 1 }, "Input Gain",
                                                  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tunerRef", 1 }, "Tuner Ref (Hz)",
                                                  NormalisableRange<float> (430.0f, 450.0f, 0.1f), 440.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypassInput", 1 }, "Bypass Input", false));
    for (auto* id : kSlotIds)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, id, false));
    return l;
}

GuitarChainProcessor::GuitarChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inputGainParam = apvts.getRawParameterValue ("inputGain");
    bypassInput    = apvts.getRawParameterValue ("bypassInput");

    for (auto* id : kSlotIds)
    {
        Slot s;
        s.stage  = std::make_unique<PassThroughStage>();
        s.bypass = apvts.getRawParameterValue (id);
        slots.push_back (std::move (s));
    }
}

bool GuitarChainProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in  = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GuitarChainProcessor::prepareToPlay (double sr, int bs)
{
    currentSampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) bs, (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };
    input.prepare (spec);
    for (auto& s : slots) s.stage->prepare (spec);
}

void GuitarChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // mono guitar -> διπλασιασμός στο δεύτερο κανάλι αν η έξοδος είναι stereo
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        for (int c = 1; c < buffer.getNumChannels(); ++c)
            buffer.copyFrom (c, 0, buffer, 0, 0, buffer.getNumSamples());

    if (bypassInput->load() < 0.5f)
    {
        input.setGainDb (inputGainParam->load());
        input.process (buffer);
    }

    for (auto& s : slots)
        if (s.bypass->load() < 0.5f)
            s.stage->process (buffer);
}

juce::AudioProcessorEditor* GuitarChainProcessor::createEditor() { return new GuitarChainEditor (*this); }

void GuitarChainProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void GuitarChainProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GuitarChainProcessor(); }
