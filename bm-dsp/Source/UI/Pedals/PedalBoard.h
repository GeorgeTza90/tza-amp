#pragma once
#include "StompBox.h"

// ============================ Pedalboard ============================
class PedalBoard : public juce::Component
{
public:
    StompBox& add (std::unique_ptr<StompBox> s)
    {
        addAndMakeVisible (*s);
        boxes.push_back (std::move (s));
        return *boxes.back();
    }
    void resized() override
    {
        if (boxes.empty()) return;
        const int gap = 10;
        const int w = (getWidth() - gap * ((int) boxes.size() - 1)) / (int) boxes.size();
        for (size_t i = 0; i < boxes.size(); ++i)
            boxes[i]->setBounds ((int) i * (w + gap), 0, w, getHeight());
    }
private:
    std::vector<std::unique_ptr<StompBox>> boxes;
};