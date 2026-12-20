#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "GateStage.h"
#include "PreFxStage.h"
#include "AmpStage.h"
#include "PostFxStage.h"
#include "OutputStage.h"

namespace
{
    using PID = juce::ParameterID;

    void addFloat (APVTS::ParameterLayout& l, const char* id, const char* name, float lo, float hi,
                   float def, const char* suffix = "", int decimals = 1, float step = 0.0f)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (
            PID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi, step), def,
            juce::AudioParameterFloatAttributes()
                .withLabel (suffix)
                .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); })));
    }
    void addBool (APVTS::ParameterLayout& l, const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (PID { id, 1 }, name, def));
    }
    void addChoice (APVTS::ParameterLayout& l, const char* id, const char* name, juce::StringArray items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (PID { id, 1 }, name, items, def));
    }
}

APVTS::ParameterLayout GuitarChainProcessor::createLayout()
{
    APVTS::ParameterLayout l;

    // enable (on/off) για κάθε layer
    addBool (l, "enInput", "Input On", true);   addBool (l, "enGate", "Gate On", true);
    addBool (l, "enPreFx", "Pre FX On", true);  addBool (l, "enAmp", "Amp On", true);
    addBool (l, "enCab", "Cab On", true);       addBool (l, "enPostFx", "Post FX On", true);
    addBool (l, "enOutput", "Output On", true);

    // 1. Input
    addFloat (l, "inputGain", "Input Gain", -24.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "tunerRef", "Tuner Ref", 430.0f, 450.0f, 440.0f, " Hz");

    // 2. Gate
    addFloat (l, "gateThresh", "Gate Threshold", -80.0f, 0.0f, -60.0f, " dB");
    addFloat (l, "gateAttack", "Gate Attack", 0.1f, 50.0f, 1.0f, " ms");
    addFloat (l, "gateRelease", "Gate Release", 5.0f, 500.0f, 100.0f, " ms", 0);

    // 3. Pre-FX
    addBool (l, "wahOn", "Wah On", false);
    addFloat (l, "wahPos", "Wah Position", 0.0f, 1.0f, 0.5f, "", 2);
    addBool (l, "compOn", "Comp On", false);
    addFloat (l, "compThresh", "Comp Threshold", -60.0f, 0.0f, -20.0f, " dB");
    addFloat (l, "compRatio", "Comp Ratio", 1.0f, 20.0f, 4.0f, ":1");
    addFloat (l, "compAttack", "Comp Attack", 1.0f, 100.0f, 10.0f, " ms", 0);
    addFloat (l, "compRelease", "Comp Release", 10.0f, 1000.0f, 150.0f, " ms", 0);
    addFloat (l, "compMakeup", "Comp Makeup", 0.0f, 24.0f, 0.0f, " dB");
    addBool (l, "odOn", "Drive On", false);
    addFloat (l, "odDrive", "Drive", 0.0f, 10.0f, 4.0f);
    addFloat (l, "odTone", "Drive Tone", 0.0f, 10.0f, 5.0f);
    addFloat (l, "odLevel", "Drive Level", -30.0f, 6.0f, -10.0f, " dB");

    // 4. Amp
    addChoice (l, "ampChannel", "Channel", { "Clean", "Crunch", "Lead" }, 1);
    addFloat (l, "ampGain", "Gain", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampBass", "Bass", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampMid", "Mid", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampTreble", "Treble", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampPresence", "Presence", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampResonance", "Resonance", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampMaster", "Master", 0.0f, 10.0f, 5.0f);

    // 5. Cab
    addFloat (l, "cabLevelA", "IR A Level", -24.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "cabLevelB", "IR B Level", -24.0f, 12.0f, 0.0f, " dB");

    // 6. Post-FX
    addBool (l, "eqOn", "EQ On", false);
    addFloat (l, "eqLow", "EQ Low", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "eqMid", "EQ Mid", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "eqHigh", "EQ High", -12.0f, 12.0f, 0.0f, " dB");
    addBool (l, "modOn", "Mod On", false);
    addChoice (l, "modType", "Mod Type", { "Chorus", "Phaser", "Flanger" }, 0);
    addFloat (l, "modRate", "Mod Rate", 0.05f, 8.0f, 0.8f, " Hz", 2);
    addFloat (l, "modDepth", "Mod Depth", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "modMix", "Mod Mix", 0.0f, 1.0f, 0.4f, "", 2);
    addBool (l, "delayOn", "Delay On", false);
    addFloat (l, "delayTime", "Delay Time", 20.0f, 1500.0f, 380.0f, " ms", 0);
    addFloat (l, "delayFeedback", "Delay Feedback", 0.0f, 0.95f, 0.35f, "", 2);
    addFloat (l, "delayMix", "Delay Mix", 0.0f, 1.0f, 0.3f, "", 2);
    addBool (l, "reverbOn", "Reverb On", false);
    addFloat (l, "reverbSize", "Reverb Size", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "reverbDamp", "Reverb Damping", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.25f, "", 2);

    // 7. Output
    addFloat (l, "outGain", "Output Gain", -24.0f, 12.0f, 0.0f, " dB");
    addBool (l, "outLimiter", "Limiter", true);
    return l;
}

GuitarChainProcessor::GuitarChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inputGainParam = apvts.getRawParameterValue ("inputGain");
    enInput        = apvts.getRawParameterValue ("enInput");

    auto add = [this] (std::unique_ptr<Stage> s, const char* enableId)
    {
        slots.push_back ({ std::move (s), apvts.getRawParameterValue (enableId) });
    };
    add (std::make_unique<GateStage> (apvts),   "enGate");
    add (std::make_unique<PreFxStage> (apvts),  "enPreFx");
    add (std::make_unique<AmpStage> (apvts),    "enAmp");
    auto cabStage = std::make_unique<CabStage> (apvts);
    cab = cabStage.get();
    add (std::move (cabStage),                  "enCab");
    add (std::make_unique<PostFxStage> (apvts), "enPostFx");
    add (std::make_unique<OutputStage> (apvts), "enOutput");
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
    int latency = 0;
    for (auto& s : slots) { s.stage->prepare (spec); latency += s.stage->getLatencySamples(); }
    setLatencySamples (latency);
    restoreIRs();
}

void GuitarChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // mono κιθάρα -> αντιγραφή στο δεύτερο κανάλι αν η έξοδος είναι stereo
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        for (int c = 1; c < buffer.getNumChannels(); ++c)
            buffer.copyFrom (c, 0, buffer, 0, 0, buffer.getNumSamples());

    if (enInput->load() > 0.5f)
    {
        input.setGainDb (inputGainParam->load());
        input.process (buffer);
    }

    for (auto& s : slots)
        if (s.enable->load() > 0.5f)
            s.stage->process (buffer);
}

void GuitarChainProcessor::loadIR (int slot, const juce::File& f)
{
    cab->load (slot, f);
    apvts.state.setProperty (slot == 0 ? "irPathA" : "irPathB", f.getFullPathName(), nullptr);
}

void GuitarChainProcessor::clearIR (int slot)
{
    cab->clear (slot);
    apvts.state.setProperty (slot == 0 ? "irPathA" : "irPathB", "", nullptr);
}

juce::String GuitarChainProcessor::getIRName (int slot) const
{
    const juce::String p = apvts.state.getProperty (slot == 0 ? "irPathA" : "irPathB").toString();
    return p.isEmpty() ? juce::String ("Built-in cab") : juce::File (p).getFileName();
}

void GuitarChainProcessor::restoreIRs()
{
    for (int slot = 0; slot < 2; ++slot)
    {
        const juce::String p = apvts.state.getProperty (slot == 0 ? "irPathA" : "irPathB").toString();
        if (p.isNotEmpty() && juce::File (p).existsAsFile()) cab->load (slot, juce::File (p));
        else cab->clear (slot);
    }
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
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            restoreIRs();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GuitarChainProcessor(); }
