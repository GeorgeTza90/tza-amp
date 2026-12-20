#pragma once
#include "PluginProcessor.h"
#include "UiComponents.h"

class GuitarChainEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GuitarChainEditor (GuitarChainProcessor&);
    ~GuitarChainEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int numPages = 7;

    void buildPages();
    void showPage (int i);
    void refreshIR();
    void pickIR (int slot);
    void timerCallback() override;

    GuitarChainProcessor& proc;
    DarkLookAndFeel lnf;

    std::array<std::unique_ptr<Page>, numPages> pages;
    std::array<juce::TextButton, numPages> tabs;
    std::array<juce::ToggleButton, numPages> enables;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> enableAttach;
    int currentPage = 0;

    TunerDisplay* tunerView = nullptr;
    IRSlotView* irA = nullptr;
    IRSlotView* irB = nullptr;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainEditor)
};
