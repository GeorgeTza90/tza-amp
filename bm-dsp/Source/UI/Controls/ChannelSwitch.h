#pragma once
#include "../UiCommon.h"

// ============================ Channel switch (όσες θέσεις έχει το parameter) ============================
class ChannelSwitch : public juce::Component, private juce::Timer
{
public:
    ChannelSwitch (APVTS& a, const juce::String& id,
                   juce::Colour lit = juce::Colour (0x99c0ffe3),
                   juce::Colour off = juce::Colour (0x66595a5d))
        : litColour (lit), offColour (off),
          attachment (*a.getParameter (id), [this] (float v) { setIndex ((int) std::lround (v)); })
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            names = p->choices;
        attachment.sendInitialUpdate();
        pos = (float) index;
    }

    void mouseDown (const juce::MouseEvent& e) override { selectFromY ((float) e.y); }
    void mouseDrag (const juce::MouseEvent& e) override { selectFromY ((float) e.y); }

    void paint (juce::Graphics& g) override
    {
        const float cx = 16.0f;
        const float y0 = yFor (0.0f), yLast = yFor ((float) lastIndex());

        // αυλάκι του switch
        const juce::Rectangle<float> track (cx - 5.0f, y0 - 8.0f, 10.0f, (yLast - y0) + 16.0f);
        g.setColour (juce::Colour (0xff0d0d12));
        g.fillRoundedRectangle (track, 5.0f);
        g.setColour (juce::Colour (0xff3b3e49));
        g.drawRoundedRectangle (track, 5.0f, 1.2f);

        // τίτλοι θέσεων
        for (int i = 0; i < names.size(); ++i)
        {
            const float t = juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (pos - (float) i));
            const float y = yFor ((float) i);

            g.setColour (offColour.interpolatedWith (litColour, t));
            g.setFont (Ui::font (textSize, true));
            g.drawText (names[i].toUpperCase(),
                        juce::Rectangle<int> ((int) (cx + 28.0f), (int) (y - 10.0f),
                                              juce::jmax (0, getWidth() - (int) (cx + 28.0f)), 20),
                        juce::Justification::centredLeft);
        }

        // μοχλός
        const float ly = yFor (pos);
        g.setColour (litColour.withAlpha (0.25f));
        g.fillEllipse (cx - 11.0f, ly - 11.0f, 22.0f, 22.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6ec), cx - 8.0f, ly - 10.0f,
                                                 juce::Colour (0xff4a4a54), cx + 8.0f, ly + 10.0f, false));
        g.fillEllipse (cx - 8.0f, ly - 8.0f, 16.0f, 16.0f);
        g.setColour (juce::Colour (0xff0d0d10));
        g.drawEllipse (cx - 8.0f, ly - 8.0f, 16.0f, 16.0f, 1.2f);
        g.setColour (litColour);
        g.fillRoundedRectangle (cx - 5.0f, ly - 1.5f, 10.0f, 3.0f, 1.5f);
    }

private:
    static constexpr float padTop = 14.0f;
    static constexpr float textSize = 12.0f;   // Changable: μέγεθος γραμμάτων
    static constexpr float maxStep  = 16.0f;   // Changable: απόσταση θέσεων σε ύψος
    static constexpr float lift     = 3.8f;    // Changable: πόσο πιο πάνω μπαίνουν όλα

    int lastIndex() const { return juce::jmax (1, names.size() - 1); }
    float spacing() const { return juce::jlimit (1.0f, maxStep, ((float) getHeight() - 2.0f * padTop) / (float) lastIndex()); }
    float yFor (float p) const { return ((float) getHeight() - spacing() * (float) lastIndex()) * 0.5f - lift + p * spacing(); }

    void selectFromY (float y)
    {
        const int idx = juce::jlimit (0, lastIndex(), (int) std::lround ((y - yFor (0.0f)) / spacing()));
        if (idx == index) return;
        index = idx;
        attachment.setValueAsCompleteGesture ((float) idx);
        startTimerHz (60);
    }

    void setIndex (int i)
    {
        index = juce::jlimit (0, lastIndex(), i);
        startTimerHz (60);
    }

    void timerCallback() override
    {
        pos += ((float) index - pos) * 0.35f;
        if (std::abs ((float) index - pos) < 0.01f) { pos = (float) index; stopTimer(); }
        repaint();
    }

    juce::Colour litColour, offColour;
    juce::StringArray names;
    int index = 1;
    float pos = 1.0f;
    juce::ParameterAttachment attachment;
};