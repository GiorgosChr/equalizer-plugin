#include "TestKit.h"
#include "Processor.h"
using namespace pc;

std::unique_ptr<PluginBase> createPlugin() { return std::make_unique<EqualizerProcessor>(); }
std::vector<tk::Settings> transparentSettings() { return { {}, { { "mode", 1.f } }, { { "mode", 2.f } }, { { "mode", 3.f } } }; }
sig::Stereo showcaseSignal (double sr, double s) { return sig::mix (sr, s, 0.6); }

static tk::Settings band (int n, FilterType t, double f, double g, double q, int slope = 1, int place = 0)
{
    const juce::String s (n);
    return { { "type" + s, (float) EqualizerProcessor::filterTypes().indexOf (t) }, { "freq" + s, (float) f }, { "gain" + s, (float) g }, { "q" + s, (float) q }, { "slope" + s, (float) slope }, { "place" + s, (float) place }, { "on" + s, 1.f } };
}

void showcase (PluginBase& p)
{
    tk::set (p, band (1, FilterType::lowCut, 32, 0, 0.71, 3));
    tk::set (p, band (2, FilterType::bell, 92, 4.5, 1.3));
    tk::set (p, band (3, FilterType::bell, 330, -5.5, 1.1));
    tk::set (p, band (4, FilterType::bell, 2600, 3.6, 0.9));
    tk::set (p, band (5, FilterType::bell, 5200, -3.2, 5.0));
    tk::set (p, band (6, FilterType::highShelf, 9800, 5.0, 0.71));
}

static const juce::StringArray typeNames { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch", "Band pass", "Tilt" };
static const int orders[] { 1, 2, 3, 4, 6, 8, 12, 16 };

TEST ("Frequency response against the analogue prototype (zero latency)")
{
    // 20 Hz - 20 kHz, wherever the target is above -40 dB; gains -12, +6 and +18 dB
    auto sweep = [] (FilterType type, double sr, std::initializer_list<double> freqs, std::initializer_list<double> qs)
    {
        double worst = 0;
        for (auto f0 : freqs) for (auto q : qs) for (auto g : { -12.0, 6.0, 18.0 })
        {
            const auto d = FilterDesign::make ({ type, f0, g, q, 2 }, sr);
            for (double f = 20; f <= 20000; f *= 1.04)
                if (const auto want = gainToDb (d.analogMagnitude (f / f0)); want > -40)
                    worst = std::max (worst, std::abs (gainToDb (std::abs (d.response (2 * pi * f / sr))) - want));
        }
        return worst;
    };
    for (auto sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int t = 0; t < typeNames.size(); ++t)
        {
            const auto type = EqualizerProcessor::filterTypes()[t];
            const auto tag = typeNames[t] + ", " + juce::String (sr / 1000, 1) + " kHz: largest error, ";
            tk::below (tag + "30 Hz - 10 kHz, Q 0.5 - 2", sweep (type, sr, { 30.0, 100.0, 1000.0, 5000.0, 10000.0 }, { 0.5, 0.7071, 2.0 }), sr < 50000 ? 2.0 : 0.5, "dB");
            tk::below (tag + "extremes (16 kHz or Q 8)", std::max (sweep (type, sr, { 16000.0 }, { 0.5, 0.7071, 2.0, 8.0 }), sweep (type, sr, { 30.0, 1000.0, 10000.0 }, { 8.0 })), sr < 50000 ? 6.0 : 0.5, "dB");
        }
}

TEST ("Rendered audio matches the designed response")
{
    struct Row { FilterType t; double f, g, q; int slope; };
    for (const auto& r : { Row { FilterType::bell, 1000, 9, 1.5, 1 }, Row { FilterType::bell, 60, -12, 3, 1 }, Row { FilterType::bell, 14000, 9, 1, 1 }, Row { FilterType::lowShelf, 120, 6, 0.7071, 1 },
                           Row { FilterType::highShelf, 8000, -6, 0.7071, 3 }, Row { FilterType::lowCut, 100, 0, 0.7071, 3 }, Row { FilterType::highCut, 9000, 0, 0.7071, 5 }, Row { FilterType::tilt, 1000, 6, 0.5, 0 } })
        for (auto sr : { 44100.0, 192000.0 })
        {
            EqualizerProcessor p;
            tk::set (p, band (1, r.t, r.f, r.g, r.q, r.slope));
            const auto d = FilterDesign::make ({ r.t, r.f, r.g, r.q, orders[r.slope] }, sr);
            double worst = 0, phase = 0;
            for (auto f : { 40.0, 250.0, 1000.0, 4000.0, 12000.0, 19000.0 })
            {
                const auto want = d.response (2 * pi * f / sr), got = tk::response (p, f, sr);
                if (std::abs (want) < 1e-3) continue;
                worst = std::max (worst, std::abs (gainToDb (std::abs (got)) - gainToDb (std::abs (want))));
                phase = std::max (phase, std::abs (std::arg (got / want)) * 180 / pi);
            }
            const auto tag = typeNames[EqualizerProcessor::filterTypes().indexOf (r.t)] + " " + juce::String (r.f, 0) + " Hz, " + juce::String (sr / 1000, 1) + " kHz";
            tk::below (tag + ": magnitude error", worst, 0.01, "dB");
            tk::below (tag + ": phase error", phase, 0.1, "deg");
        }
}

TEST ("Slopes of the cut filters")
{
    for (int s = 0; s < 8; ++s)
    {
        const auto d = FilterDesign::make ({ FilterType::lowCut, 1000, 0, 0.7071068, orders[s] }, 192000);
        const auto a = 20 * std::log10 (std::abs (d.response (2 * pi * 250 / 192000))), b = 20 * std::log10 (std::abs (d.response (2 * pi * 125 / 192000)));
        tk::near ("Low cut order " + juce::String (orders[s]) + ": slope two octaves below cutoff", a - b, 6.02 * orders[s], 0.35, "dB/oct");
        tk::near ("Low cut order " + juce::String (orders[s]) + ": level at cutoff", gainToDb (std::abs (d.response (2 * pi * 1000 / 192000))), -3.01, orders[s] == 1 ? 0.15 : 0.05, "dB");
    }
}

TEST ("Linear-phase modes: magnitude and phase")
{
    for (int mode = 1; mode <= 3; ++mode)
        for (auto sr : { 48000.0, 96000.0 })
        {
            EqualizerProcessor p;
            tk::set (p, { { "mode", (float) mode } });
            tk::set (p, band (1, FilterType::bell, 1000, 9, 1));
            tk::set (p, band (2, FilterType::highShelf, 8000, -6, 0.7071));
            tk::set (p, band (3, FilterType::bell, 150, -6, 1));
            const auto a = FilterDesign::make ({ FilterType::bell, 1000, 9, 1, 2 }, sr), b = FilterDesign::make ({ FilterType::highShelf, 8000, -6, 0.7071, 2 }, sr), c = FilterDesign::make ({ FilterType::bell, 150, -6, 1, 2 }, sr);
            double mag = 0, ph = 0;
            for (auto f : { 60.0, 150.0, 400.0, 1000.0, 3000.0, 8000.0, 16000.0 })
            {
                const auto got = tk::response (p, f, sr);
                mag = std::max (mag, std::abs (gainToDb (std::abs (got)) - gainToDb (a.analogMagnitude (f / 1000) * b.analogMagnitude (f / 8000) * c.analogMagnitude (f / 150))));
                ph = std::max (ph, std::abs (std::arg (got)) * 180 / pi);
            }
            const auto tag = "Mode " + juce::String (mode) + ", " + juce::String (sr / 1000, 0) + " kHz";
            tk::below (tag + ": magnitude error against analogue", mag, mode == 1 ? 0.25 : 0.1, "dB");
            tk::below (tag + ": phase deviation after latency", ph, 0.1, "deg");
        }
}

TEST ("Mid/side and left/right placement")
{
    for (int mode : { 0, 2 })
    {
        const auto n = 96000;
        const auto tone = sig::sine (1000, 0.25, 48000, n);
        auto measure = [&] (int place, bool side)
        {
            EqualizerProcessor p;
            tk::set (p, { { "mode", (float) mode } });
            tk::set (p, band (1, FilterType::bell, 1000, 12, 1, 1, place));
            sig::Stereo in { tone, tone };
            if (side) for (auto& v : in.r) v = -v;
            const auto o = tk::render (p, in, 48000).out;
            return std::pair { gainToDb (std::abs (sig::tone (o.l, 1000, 48000, 48000, 24000)) / 0.25), gainToDb (std::abs (sig::tone (o.r, 1000, 48000, 48000, 24000)) / 0.25) };
        };
        const juce::String tag = mode == 0 ? "Zero latency: " : "Linear: ";
        tk::near (tag + "mid band on a mid signal", measure (3, false).first, 12, 0.05, "dB");
        tk::near (tag + "mid band on a side signal", measure (3, true).first, 0, 0.01, "dB");
        tk::near (tag + "side band on a side signal", measure (4, true).second, 12, 0.05, "dB");
        tk::near (tag + "side band on a mid signal", measure (4, false).second, 0, 0.01, "dB");
        tk::near (tag + "left band, left output", measure (1, false).first, 12, 0.05, "dB");
        tk::near (tag + "left band, right output", measure (1, false).second, 0, 0.01, "dB");
    }
}

TEST ("Distortion and noise")
{
    for (int mode : { 0, 3 })
    {
        EqualizerProcessor p;
        showcase (p);
        tk::set (p, { { "mode", (float) mode } });
        constexpr int size = 1 << 16;
        const auto f = sig::onBin (997, 48000, size);
        const auto out = tk::render (p, tk::both (sig::sine (f, 0.5, 48000, size + 60000)), 48000).out;
        tk::below (mode == 0 ? "Zero latency: THD+N, six bands" : "Linear high: THD+N, six bands", sig::residualDb (sig::spectrum (out.l, 60000, size), { juce::roundToInt (f * size / 48000) }), mode == 0 ? -200 : -110, "dB");
    }
}

TEST ("Automation is free of steps")
{
    // a jump from 0 to +18 dB on a 100 Hz tone: energy above 5 kHz reveals clicks
    EqualizerProcessor p;
    tk::set (p, band (1, FilterType::bell, 100, 0, 1));
    const auto out = tk::render (p, tk::both (sig::sine (100, 0.1, 48000, 48000)), 48000, { 480 }, nullptr, [&] (int at) { if (at == 24000) tk::set (p, { { "gain1", 18.f }, { "type1", 1.f } }); }).out;
    auto hp = FilterDesign::make ({ FilterType::lowCut, 5000, 0, 0.7071, 8 }, 48000);
    auto x = out.l;
    for (int s = 0; s < hp.count; ++s) { SvfState st; st.process (x.data(), (int) x.size(), hp.sections[(size_t) s]); }
    tk::below ("Residue above 5 kHz after a gain and type jump", gainToDb (sig::peak (x, 20000)), -80, "dBFS");
}

TEST ("CPU: all 24 bands, 96 dB/oct cuts")
{
    EqualizerProcessor p;
    for (int i = 1; i <= 24; ++i) tk::set (p, band (i, i % 2 ? FilterType::lowCut : FilterType::highCut, i % 2 ? 20 + i : 20000 - 100 * i, 0, 0.7071, 7));
    const auto r = tk::render (p, sig::mix (48000, 4), 48000);
    tk::info ("192 second-order sections, stereo, 48 kHz: share of one core", juce::String (100 * r.seconds / 4, 2) + " %");
}
