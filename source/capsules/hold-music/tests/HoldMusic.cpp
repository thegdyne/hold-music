// Hold Music's own tests: that it passes the input through untouched, that Freeze loops what was just played, that the
// zones change nothing until asked, that the Resets move the right knobs, and that nothing blows up. How it sounds is
// judged by ear, against handoff/prototype.html. Run them with ./Tests "[capsule]".

#include <Capsule.h>
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace
{
using Input = std::function<double (double)>;   // the sound at a time in seconds

double tone (double t) { return 0.3 * std::sin (2.0 * std::numbers::pi * 220.0 * t) + 0.1 * std::sin (2.0 * std::numbers::pi * 1830.0 * t); }
double silence (double) { return 0.0; }

struct Rig
{
    std::unique_ptr<capsule::Capsule> capsule = std::make_unique<capsule::Capsule>();
    capsule::Settings settings;
    double rate = 48000.0, time = 0.0;
    std::vector<float> in;

    explicit Rig (const capsule::Settings& s) : settings (s) { capsule->prepare (rate, settings); }

    // The left side of what comes out. What went in is kept in `in`.
    std::vector<float> play (double seconds, const Input& input, std::size_t block = 64)
    {
        const auto total = static_cast<std::size_t> (std::lround (seconds * rate));
        std::vector<float> heard, left (block), right (block);
        for (std::size_t done = 0; done < total;)
        {
            const auto count = std::min (block, total - done);
            for (std::size_t i = 0; i < count; ++i)
            {
                left[i] = right[i] = static_cast<float> (input (time + static_cast<double> (i) / rate));
                in.push_back (left[i]);
            }
            capsule->process (left.data(), right.data(), static_cast<int> (count), settings);
            heard.insert (heard.end(), left.begin(), left.begin() + static_cast<std::ptrdiff_t> (count));
            time += static_cast<double> (count) / rate;
            done += count;
        }
        return heard;
    }
};

double loudness (const std::vector<float>& sound, std::size_t from = 0)
{
    auto sum = 0.0;
    for (auto i = from; i < sound.size(); ++i)
        sum += static_cast<double> (sound[i]) * static_cast<double> (sound[i]);
    return std::sqrt (sum / static_cast<double> (std::max (std::size_t { 1 }, sound.size() - from)));
}

// How far what came out is from what went in, held back by the latency: the largest difference after the first second.
double offBy (const std::vector<float>& heard, const std::vector<float>& in)
{
    auto most = 0.0;
    const auto late = static_cast<std::size_t> (capsule::Capsule::latencySamples);
    for (std::size_t i = 48000; i < heard.size(); ++i)
        most = std::max (most, std::abs (static_cast<double> (heard[i]) - static_cast<double> (in[i - late])));
    return most;
}

bool allSane (const std::vector<float>& sound)
{
    return std::all_of (sound.begin(), sound.end(), [] (float sample) {
        return rumination::isSane (static_cast<double> (sample)) && std::abs (static_cast<double> (sample)) < 1.0;
    });
}
}

TEST_CASE ("Hold Music: as it opens, it is the input, only as late as it reports", "[capsule]")
{
    Rig rig { capsule::Settings {} };
    const auto heard = rig.play (3.0, tone);
    CHECK (offBy (heard, rig.in) < 1.0e-6);
}

TEST_CASE ("Hold Music: Zones on with nothing held changes nothing", "[capsule]")
{
    capsule::Settings s;
    s.zones = true;
    Rig rig { s };
    const auto heard = rig.play (3.0, tone);
    CHECK (offBy (heard, rig.in) < 1.0e-3);
}

TEST_CASE ("Hold Music: Freeze keeps playing what was just played", "[capsule]")
{
    capsule::Settings s;
    s.quantise = false;
    Rig rig { s };
    rig.play (2.0, tone);
    rig.settings.freeze = true;
    rig.play (0.5, tone);
    const auto after = rig.play (2.0, silence);
    CHECK (loudness (after, 4800) > 0.05);
    CHECK (allSane (after));

    rig.settings.freeze = false;
    rig.play (0.5, silence);
    const auto released = rig.play (1.0, silence);
    CHECK (loudness (released) < 1.0e-4);
}

TEST_CASE ("Hold Music: Quantise holds a freeze until the next tick", "[capsule]")
{
    capsule::Settings s;
    s.tempo = 60.0;   // a tick a second
    s.division = 2;
    s.position = 0.0;   // the loop is the first second, which has the tone in it
    s.length = 1.0;
    Rig rig { s };
    rig.play (2.1, tone);
    rig.settings.freeze = true;
    const auto waiting = rig.play (0.5, silence);
    CHECK (loudness (waiting, static_cast<std::size_t> (capsule::Capsule::latencySamples)) < 1.0e-4);
    const auto held = rig.play (1.0, silence);
    CHECK (loudness (held, 24000) > 0.05);
}

TEST_CASE ("Hold Music: everything pushed at once stays sane", "[capsule]")
{
    capsule::Settings s;
    s.quantise = false;
    s.positionMod = 1.0;
    s.sizeMod = -1.0;
    s.driftRate = 2.0;
    s.semitones = 12.0;
    s.pulse = true;
    s.pattern = 0;
    s.division = 0;
    s.zones = true;
    s.zoneSettings.freeze = { true, true, true };
    s.zoneSettings.tilt = 12.0f;
    s.zoneSettings.levelDb = { 6.0f, 6.0f, 6.0f };
    s.trimDb = 12.0;
    Rig rig { s };
    CHECK (allSane (rig.play (6.0, tone)));
}

TEST_CASE ("Hold Music: Reset buttons move their knobs once a press", "[capsule]")
{
    capsule::Settings s;
    Rig rig { s };
    rig.play (0.1, silence);
    rig.settings.reset = { true, true, false, false, false };
    rig.play (0.01, silence);
    std::vector<std::pair<std::string, float>> moved;
    rig.capsule->takeMoves ([&] (const params::FloatParameter& knob, float value) { moved.emplace_back (knob.id, value); });
    REQUIRE (moved.size() == 6);
    CHECK (moved[0] == std::pair<std::string, float> { "position", capsule::param::position.defaultValue });
    CHECK (moved[4] == std::pair<std::string, float> { "position_mod", 0.0f });

    moved.clear();
    rig.play (0.01, silence);
    rig.capsule->takeMoves ([&] (const params::FloatParameter& knob, float value) { moved.emplace_back (knob.id, value); });
    CHECK (moved.empty());
}
