#include "Processor.h"
#include "Editor.h"

using namespace pc;

namespace
{
constexpr int slopeOrders[] { 1, 2, 3, 4, 6, 8, 12, 16 };

param::Layout layout()
{
    param::Layout l;
    for (int i = 1; i <= EqualizerProcessor::numBands; ++i)
    {
        const juce::String n (i), name = "Band " + n + " ";
        l.add (param::toggle ("on" + n, name + "On", false));
        l.add (param::choice ("type" + n, name + "Type", { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch", "Band pass", "Tilt" }));
        l.add (param::freq ("freq" + n, name + "Frequency", 1000.0f));
        l.add (param::db ("gain" + n, name + "Gain", -30, 30, 0));
        l.add (param::number ("q" + n, name + "Q", param::logRange (0.025f, 40.0f), 1.0f));
        l.add (param::choice ("slope" + n, name + "Slope", { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct", "72 dB/oct", "96 dB/oct" }, 1));
        l.add (param::choice ("place" + n, name + "Placement", { "Stereo", "Left", "Right", "Mid", "Side" }));
    }
    l.add (param::choice ("mode", "Phase", { "Zero latency", "Linear low", "Linear medium", "Linear high" }));
    l.add (param::percent ("scale", "Gain scale", 0, 200, 100));
    l.add (param::db ("output", "Output", -24, 24, 0));
    return l;
}

std::vector<std::pair<juce::String, float>> band (int n, float type, float freq, float gain, float q, float slope = 1, float place = 0)
{
    const juce::String s (n);
    return { { "type" + s, type }, { "freq" + s, freq }, { "gain" + s, gain }, { "q" + s, q }, { "slope" + s, slope }, { "place" + s, place }, { "on" + s, 1.0f } };
}

Preset preset (const juce::String& name, std::initializer_list<std::vector<std::pair<juce::String, float>>> bands)
{
    Preset p { name, {} };
    for (const auto& b : bands) p.values.insert (p.values.end(), b.begin(), b.end());
    return p;
}

std::vector<Preset> presets()
{
    return {
        preset ("Clean low end", { band (1, 3, 30, 0, 0.71f, 3), band (2, 0, 280, -2.0f, 0.9f) }),
        preset ("Vocal presence", { band (1, 3, 80, 0, 0.71f, 3), band (2, 0, 300, -2.5f, 1.2f), band (3, 0, 3200, 2.5f, 0.9f), band (4, 2, 10500, 2.0f, 0.71f) }),
        preset ("Kick shape", { band (1, 3, 28, 0, 0.71f, 3), band (2, 0, 58, 4.0f, 1.4f), band (3, 0, 380, -5.0f, 1.1f), band (4, 0, 4200, 3.5f, 1.3f) }),
        preset ("Snare body and snap", { band (1, 3, 95, 0, 0.71f, 3), band (2, 0, 195, 3.0f, 1.5f), band (3, 0, 850, -3.0f, 1.4f), band (4, 0, 5200, 3.5f, 1.0f) }),
        preset ("High-gain guitar", { band (1, 3, 85, 0, 0.71f, 5), band (2, 0, 380, -2.0f, 1.0f), band (3, 0, 3900, -3.0f, 4.0f), band (4, 4, 11000, 0, 0.71f, 5) }),
        preset ("Bass definition", { band (1, 3, 32, 0, 0.71f, 3), band (2, 0, 240, -3.0f, 0.9f), band (3, 0, 850, 2.5f, 1.0f) }),
        preset ("Wide air (side)", { band (1, 3, 140, 0, 0.71f, 1, 4), band (2, 2, 9000, 2.5f, 0.71f, 1, 4) }),
        preset ("Gentle tilt", { band (1, 7, 900, 2.0f, 0.5f, 0) }),
    };
}
}

juce::Array<FilterType> EqualizerProcessor::filterTypes()
{
    return { FilterType::bell, FilterType::lowShelf, FilterType::highShelf, FilterType::lowCut, FilterType::highCut, FilterType::notch, FilterType::bandPass, FilterType::tilt };
}

EqualizerProcessor::EqualizerProcessor()
    : PluginBase ({ "Equalizer", 0xff5ac8fa, false, presets() }, layout()),
      mode (ref ("mode")), scale (ref ("scale")), output (ref ("output")),
      designer ([this] { if (! isNonRealtime()) if (const auto m = mode.index(); m > 0) designIfNeeded (m - 1); })
{
    for (int i = 0; i < numBands; ++i)
    {
        const juce::String n (i + 1);
        refs[(size_t) i] = { ref ("on" + n), ref ("type" + n), ref ("freq" + n), ref ("gain" + n), ref ("q" + n), ref ("slope" + n), ref ("place" + n) };
    }
}

EqualizerProcessor::Bands EqualizerProcessor::readBands() const
{
    static const auto types = filterTypes();
    Bands b;
    const auto amount = scale * 0.01;
    for (size_t i = 0; i < b.size(); ++i)
    {
        const auto& r = refs[i];
        b[i].on = r.on.on();
        b[i].spec = { types.getUnchecked (r.type.index()), r.freq, r.gain * amount, r.q, slopeOrders[r.slope.index()] };
        b[i].place = (Placement) r.place.index();
    }
    return b;
}

// Constant resolution in hertz: the transform doubles with the sample rate.
int EqualizerProcessor::order (int resolution) const noexcept { return 12 + resolution + (rate > 150000 ? 2 : rate > 70000 ? 1 : 0); }

int EqualizerProcessor::latency() const
{
    const auto m = mode.index();
    return m == 0 ? 0 : 3 << (order (m - 1) - 2);
}

void EqualizerProcessor::prepare (double sampleRate, int)
{
    designer.stop();
    rate = sampleRate;
    engine.prepare (sampleRate);
    audition.prepare (sampleRate);
    swapped.setSize (2, chunk);
    gain.prepare (sampleRate);
    gain.snap (dbToGain (output));
    const auto b = readBands();
    for (int i = 0; i < numBands; ++i) engine.set (i, b[(size_t) i]);
    engine.finishSetup();
    for (int i = 0; i < numResolutions; ++i)
    {
        auto& l = linear[(size_t) i];
        l.direct.prepare (order (i));
        l.cross.prepare (order (i));
        l.valid = false;
        designIfNeeded (i);
        l.direct.adoptNow();
        l.cross.adoptNow();
    }
    activeMode = mode.index();
    designer.start();
}

void EqualizerProcessor::clear()
{
    engine.reset();
    audition.reset();
    for (auto& l : linear) { l.direct.reset(); l.cross.reset(); }
}

void EqualizerProcessor::designIfNeeded (int index)
{
    const juce::SpinLock::ScopedTryLockType lock (designLock);
    auto& l = linear[(size_t) index];
    if (! lock.isLocked() || ! l.direct.canDesign() || ! l.cross.canDesign()) return;
    const auto bands = readBands();
    if (l.valid && l.designed == bands) return;

    // Left/right gains and mid/side gains combine into a 2x2 matrix per frequency:
    // out = diag(L, R) * [[M+S, M-S], [M-S, M+S]] / 2 * stereo * in
    struct Active { FilterDesign design; double w0; Placement place; };
    std::array<Active, numBands> active;
    int count = 0;
    for (const auto& b : bands)
        if (b.on) active[(size_t) count++] = { FilterDesign::make (b.spec, rate), 2.0 * pi * std::min (b.spec.freq, rate * 0.75) / rate, b.place };

    const auto size = 2.0 * (l.direct.bins() - 1);
    auto gains = [&] (int bin)
    {
        std::array<double, 5> g { 1, 1, 1, 1, 1 };
        const auto w = 2.0 * pi * bin / size;
        for (int i = 0; i < count; ++i)
        {
            const auto& a = active[(size_t) i];
            g[(size_t) a.place] *= a.design.analogMagnitude (w / a.w0);
        }
        return g;
    };
    l.direct.design ([&] (int ch, int bin) { const auto g = gains (bin); return g[0] * g[(size_t) (1 + ch)] * 0.5 * (g[3] + g[4]); });
    l.cross.design  ([&] (int ch, int bin) { const auto g = gains (bin); return g[0] * g[(size_t) (1 + ch)] * 0.5 * (g[3] - g[4]); });
    l.designed = bands;
    l.valid = true;
}

void EqualizerProcessor::render (juce::AudioBuffer<double>& audio, const juce::AudioBuffer<double>*)
{
    const auto n = audio.getNumSamples(), channels = audio.getNumChannels();
    const auto m = mode.index();
    if (m != activeMode)
    {
        activeMode = m;
        if (m == 0) engine.reset();
        else { linear[(size_t) m - 1].direct.reset(); linear[(size_t) m - 1].cross.reset(); }
    }

    if (m == 0)
    {
        const auto b = readBands();
        for (int i = 0; i < numBands; ++i) engine.set (i, b[(size_t) i]);
        engine.process (audio, nullptr);
    }
    else
    {
        if (isNonRealtime()) designIfNeeded (m - 1);   // offline renders follow automation exactly
        auto& l = linear[(size_t) m - 1];
        if (channels == 2)
        {
            swapped.copyFrom (0, 0, audio, 1, 0, n);
            swapped.copyFrom (1, 0, audio, 0, 0, n);
            l.cross.process (swapped.getArrayOfWritePointers(), 2, n);
        }
        l.direct.process (audio.getArrayOfWritePointers(), channels, n);
        if (channels == 2) for (int ch = 0; ch < 2; ++ch) audio.addFrom (ch, 0, swapped, ch, 0, n);
    }

    const auto solo = listen.load (std::memory_order_relaxed);
    EqBand a;
    if (solo >= 0 && solo < numBands)
    {
        const auto& r = refs[(size_t) solo];
        a.on = true;
        a.spec = { FilterType::bandPass, r.freq, 0.0, std::clamp ((double) r.q, 0.5, 8.0), 2 };
    }
    audition.set (0, a);
    audition.finishSetup();
    audition.process (audio, nullptr);

    gain.set (dbToGain (output));
    for (int i = 0; i < n; ++i)
    {
        const auto g = gain.next();
        for (int ch = 0; ch < channels; ++ch) audio.getWritePointer (ch)[i] *= g;
    }
}

juce::AudioProcessorEditor* EqualizerProcessor::createEditor() { return new EqualizerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EqualizerProcessor(); }
