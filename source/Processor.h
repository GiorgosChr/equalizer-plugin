#pragma once
#include <plugin_core/plugin_core.h>

class EqualizerProcessor : public pc::PluginBase
{
public:
    static constexpr int numBands = 24;
    static constexpr int numResolutions = 3;
    static juce::StringArray bandIds() { return { "on", "type", "freq", "gain", "q", "slope", "place" }; }
    static juce::Array<pc::FilterType> filterTypes();

    EqualizerProcessor();
    ~EqualizerProcessor() override { designer.stop(); }

    void prepare (double, int) override;
    void clear() override;
    void render (juce::AudioBuffer<double>&, const juce::AudioBuffer<double>*) override;
    int latency() const override;
    int maxLatency() const override { return 3 << (order (numResolutions - 1) - 2); }
    juce::AudioProcessorEditor* createEditor() override;

    /** Band to audition alone, or -1. Not a parameter: it must not be saved or automated. */
    std::atomic<int> listen { -1 };

private:
    using Bands = std::array<pc::EqBand, numBands>;
    struct Resolution { pc::LinearPhase direct, cross; Bands designed; bool valid = false; };

    Bands readBands() const;
    int order (int resolution) const noexcept;
    void designIfNeeded (int resolution);

    struct BandRefs { pc::ParamRef on, type, freq, gain, q, slope, place; };
    std::array<BandRefs, numBands> refs;
    pc::ParamRef mode, scale, output;
    pc::EqEngine<numBands> engine;
    pc::EqEngine<1> audition;
    std::array<Resolution, numResolutions> linear;
    juce::AudioBuffer<double> swapped;
    pc::Ramp gain;
    int activeMode = 0;
    double rate = 48000;
    juce::SpinLock designLock;
    pc::DesignThread designer;
};
