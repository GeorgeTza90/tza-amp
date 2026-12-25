#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include "Stage.h"

// Presets: αρχεία .gcpreset στο Documents/GuitarChain/Presets
class PresetManager
{
public:
    PresetManager (APVTS& a, std::function<void()> afterLoad)
        : apvts (a), onLoaded (std::move (afterLoad)) {}

    juce::StringArray getNames() const
    {
        juce::StringArray names;
        for (auto& f : getDir().findChildFiles (juce::File::findFiles, false, "*.gcpreset"))
            names.add (f.getFileNameWithoutExtension());
        names.sort (true);
        return names;
    }

    juce::String getCurrentName() const { return apvts.state.getProperty ("presetName").toString(); }

    bool save (const juce::String& name)
    {
        const auto clean = juce::File::createLegalFileName (name.trim());
        if (clean.isEmpty()) return false;
        apvts.state.setProperty ("presetName", clean, nullptr);
        if (auto xml = apvts.copyState().createXml())
            return xml->writeTo (getDir().getChildFile (clean + ".gcpreset"));
        return false;
    }

    bool load (const juce::String& name)
    {
        const auto f = getDir().getChildFile (name + ".gcpreset");
        if (auto xml = juce::parseXML (f))
            if (xml->hasTagName (apvts.state.getType()))
            {
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                apvts.state.setProperty ("presetName", name, nullptr);
                if (onLoaded) onLoaded();
                return true;
            }
        return false;
    }

    bool remove (const juce::String& name)
    {
        const bool ok = getDir().getChildFile (name + ".gcpreset").deleteFile();
        if (ok && getCurrentName() == name) apvts.state.setProperty ("presetName", "", nullptr);
        return ok;
    }

private:
    static juce::File getDir()
    {
        auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                     .getChildFile ("GuitarChain").getChildFile ("Presets");
        d.createDirectory();
        return d;
    }

    APVTS& apvts;
    std::function<void()> onLoaded;
};