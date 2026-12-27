#include "ScaledEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "DSP/Global/GateStage.h"
#include "PreFxStage.h"
#include "AmpStage.h"
#include "PostFxStage.h"
#include "DSP/Global/OutputStage.h"

GuitarChainProcessor::GuitarChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createParameterLayout())
{
    inputGainParam = apvts.getRawParameterValue ("inputGain");
    metroBpm       = apvts.getRawParameterValue ("metroBpm");
    dblOn          = apvts.getRawParameterValue ("dblOn");
    dblSpread      = apvts.getRawParameterValue ("dblSpread");

    auto add = [this] (std::unique_ptr<Stage> s, const char* enableId, bool mono)
    {
        slots.push_back ({ std::move (s), enableId ? apvts.getRawParameterValue (enableId) : nullptr, mono });
    };
    add (std::make_unique<GateStage> (apvts),   "enGate", true);
    add (std::make_unique<PreFxStage> (apvts),  nullptr,  true);
    add (std::make_unique<AmpStage> (apvts),    "ampOn",  true);
    auto cabStage = std::make_unique<CabStage> (apvts);
    cab = cabStage.get();
    add (std::move (cabStage),                  nullptr,  false);
    add (std::make_unique<PostFxStage> (apvts), nullptr,  false);
    add (std::make_unique<OutputStage> (apvts), nullptr,  false);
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
    juce::dsp::ProcessSpec monoSpec { sr, (juce::uint32) bs, 1 };
    juce::dsp::ProcessSpec stereoSpec { sr, (juce::uint32) bs, (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };
    input.prepare (monoSpec);
    doubler.prepare (sr, bs);
    int latency = 0;
    for (auto& s : slots)
    {
        s.stage->prepare (s.mono ? monoSpec : stereoSpec);
        latency += s.stage->getLatencySamples();
    }
    setLatencySamples (latency);
    restoreIRs();
    metroCounter = 0.0; metroBeat = -1;
}

void GuitarChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    // Το σήμα της κιθάρας είναι mono μέχρι το cab (κανάλι 0)
    juce::AudioBuffer<float> mono (buffer.getArrayOfWritePointers(), 1, n);

    input.setGainDb (inputGainParam->load());
    input.process (mono);
    {
        const float* d = mono.getReadPointer (0);
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (d[i]));
        keepMax (inPeak, pk);
    }

    // Tempo για το synced delay: από το DAW, αλλιώς από τον μετρονόμο
    float bpm = metroBpm->load();
    if (wrapperType != wrapperType_Standalone)
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
                if (auto hostBpm = pos->getBpm())
                    bpm = (float) *hostBpm;
    static_cast<PostFxStage*> (slots[slots.size() - 2].stage.get())->setBpm (bpm);

    for (size_t i = 0; i < slots.size(); ++i)
    {
        // Doubler: μετά το cab, πριν τα post FX (προτελευταίο slot)
        if (i == slots.size() - 2)
            doubler.process (buffer, dblOn->load() > 0.5f, dblSpread->load());

        auto& s = slots[i];
        if (s.enable == nullptr || s.enable->load() > 0.5f)
            s.stage->process (s.mono ? mono : buffer);
    }

    if (tunerMuted.load()) buffer.clear();

    if (metroOn.load())
    {
        const double spb = currentSampleRate * 60.0 / (double) juce::jmax (1.0f, metroBpm->load());
        const float decay = std::exp (-1.0f / (0.02f * (float) currentSampleRate));
        for (int i = 0; i < n; ++i)
        {
            if (metroCounter <= 0.0)
            {
                metroCounter += spb; clickEnv = 1.0f; clickPhase = 0.0;
                metroBeat = (metroBeat + 1) % 4;
            }
            metroCounter -= 1.0;
            const double f = metroBeat == 0 ? 1500.0 : 1000.0;
            const float s = (float) std::sin (clickPhase) * clickEnv * 0.2f;
            clickPhase += 2.0 * juce::MathConstants<double>::pi * f / currentSampleRate;
            clickEnv *= decay;
            for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.getWritePointer (c)[i] += s;
        }
    }
    else { metroCounter = 0.0; metroBeat = -1; clickEnv = 0.0f; }

    float pk = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        pk = juce::jmax (pk, buffer.getMagnitude (c, 0, n));
    keepMax (outPeak, pk);
}

// ---------------- IR ----------------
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
    return p.isEmpty() ? juce::String ("Built-in (mic list)")
                       : juce::File (p).getFileName();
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

juce::AudioProcessorEditor* GuitarChainProcessor::createEditor() { return new ScaledEditor (*this, apvts, new GuitarChainEditor (*this)); }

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