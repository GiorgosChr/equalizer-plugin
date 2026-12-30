#pragma once
#include "Processor.h"

class EqualizerEditor : public pc::EditorBase
{
public:
    explicit EqualizerEditor (EqualizerProcessor&);
    ~EqualizerEditor() override { processor.listen = -1; }

private:
    void layoutBody (juce::Rectangle<int>) override;
    void layoutFooter (juce::Rectangle<int>) override;
    void refresh() override;
    void bandSelected (int);

    EqualizerProcessor& processor;
    pc::EqGraph graph;
    juce::Label title;
    pc::Choice type, slope, place;
    pc::Knob freq, gain, q, output, scale;
    juce::TextButton listen { "Listen" }, remove { "Remove" };
    pc::Segments mode;
    int bound = -2;
};
