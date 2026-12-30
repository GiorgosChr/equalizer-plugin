#include "Editor.h"
using namespace pc;

EqualizerEditor::EqualizerEditor (EqualizerProcessor& p)
    : EditorBase (p, 1020, 620, 780, 480), processor (p),
      graph (p, EqualizerProcessor::numBands, EqualizerProcessor::bandIds(), EqualizerProcessor::filterTypes()),
      type (p, "type1"), slope (p, "slope1"), place (p, "place1"),
      freq (p, "freq1", "Frequency"), gain (p, "gain1", "Gain"), q (p, "q1", "Q"),
      output (p, "output", "Output"), scale (p, "scale", "Gain scale"), mode (p, "mode")
{
    for (auto* c : std::initializer_list<juce::Component*> { &graph, &title, &type, &slope, &place, &freq, &gain, &q, &output, &scale, &listen, &remove, &mode })
        addAndMakeVisible (c);
    title.setFont (theme::font (14.0f, true));
    listen.setClickingTogglesState (true);
    listen.setTooltip ("Hear only the region this band acts on");
    listen.onClick = [this] { processor.listen = listen.getToggleState() ? graph.selected : -1; };
    remove.onClick = [this] { graph.removeBand (graph.selected); };
    graph.onSelect = [this] (int i) { bandSelected (i); };
    bandSelected (graph.selected);
    open();
}

void EqualizerEditor::bandSelected (int i)
{
    if (i == bound) return;
    bound = i;
    if (i >= 0)
    {
        const juce::String n (i + 1);
        type.bind ("type" + n); slope.bind ("slope" + n); place.bind ("place" + n);
        freq.bind ("freq" + n); gain.bind ("gain" + n); q.bind ("q" + n);
        for (auto* k : { &freq, &gain, &q }) k->setColour (theme::band (i));
        title.setText ("Band " + n, juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, theme::band (i));
        if (listen.getToggleState()) processor.listen = i;
    }
    else
    {
        title.setText ("No band selected", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, theme::textDim);
        listen.setToggleState (false, juce::dontSendNotification);
        processor.listen = -1;
    }
}

void EqualizerEditor::refresh()
{
    if (graph.selected >= 0 && ! graph.isOn (graph.selected)) graph.select (-1);
    const auto on = graph.selected >= 0;
    const auto t = on ? graph.spec (graph.selected).type : FilterType::bell;
    for (auto* c : std::initializer_list<juce::Component*> { &type, &place, &freq, &q, &listen, &remove }) c->setEnabled (on);
    gain.setEnabled (on && EqGraph::hasGain (t));
    slope.setEnabled (on && t != FilterType::bell && t != FilterType::notch && t != FilterType::bandPass);
    graph.refresh();
}

void EqualizerEditor::layoutBody (juce::Rectangle<int> r)
{
    auto strip = r.removeFromBottom (112).withTrimmedTop (10);
    graph.setBounds (r);
    auto right = strip.removeFromRight (172);
    output.setBounds (right.removeFromRight (84));
    scale.setBounds (right.removeFromRight (84));

    strip = strip.withSizeKeepingCentre (std::min (strip.getWidth(), 620), strip.getHeight());
    auto left = strip.removeFromLeft (130);
    title.setBounds (left.removeFromTop (28));
    listen.setBounds (left.removeFromTop (28).reduced (0, 2));
    remove.setBounds (left.removeFromTop (30).reduced (0, 3));
    strip.removeFromLeft (14);
    auto menus = strip.removeFromLeft (128);
    for (auto* c : { &type, &slope, &place }) c->setBounds (menus.removeFromTop (32));
    strip.removeFromLeft (14);
    const auto w = strip.getWidth() / 3;
    for (auto* k : { &freq, &gain, &q }) k->setBounds (strip.removeFromLeft (w));
}

void EqualizerEditor::layoutFooter (juce::Rectangle<int> r) { mode.setBounds (r.removeFromLeft (440)); }
