// Hold Music's own tests: that it passes the input through untouched, that Freeze loops what was just played, that the
// zones change nothing until asked, that the Resets move the right knobs, and that nothing blows up. How it sounds is
// judged by ear, against handoff/prototype.html. Run them with ./Tests "[capsule]".

#include <Capsule.h>
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace
{
using Input = std::function<double (double)>;   // the sound at a time in seconds

double tone (double t) { return 0.3 * std::sin (2.0 * std::numbers::pi * 220.0 * t) + 0.1 * std::sin (2.0 * std::numbers::pi * 1830.0 * t); }
double silence (double) { return 0.0; }

// Settings as the plugin reads them: every control at its default, but those named.
capsule::Settings settingsWith (const std::map<std::string, float>& changed = {})
{
    const auto get = [&] (const auto& p) -> float {
        if (const auto found = changed.find (p.id); found != changed.end())
            return found->second;
        if constexpr (requires { p.defaultIndex; })
            return static_cast<float> (p.defaultIndex);
        else if constexpr (requires { p.minimum; })
            return p.defaultValue;
        else
            return p.defaultValue ? 1.0f : 0.0f;
    };
    return capsule::Capsule::read (get);
}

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
    Rig rig { settingsWith() };
    const auto heard = rig.play (3.0, tone);
    CHECK (offBy (heard, rig.in) < 1.0e-6);
}

TEST_CASE ("Hold Music: Zones on with nothing held changes nothing", "[capsule]")
{
    Rig rig { settingsWith ({ { "zones", 1.0f } }) };
    const auto heard = rig.play (3.0, tone);
    CHECK (offBy (heard, rig.in) < 1.0e-3);
}

TEST_CASE ("Hold Music: Freeze keeps playing what was just played", "[capsule]")
{
    Rig rig { settingsWith ({ { "trigger", 0.0f } }) };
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

TEST_CASE ("Hold Music: Trigger on Clock holds a freeze until the next tick", "[capsule]")
{
    // A tick a second, and the loop the first second, which has the tone in it.
    Rig rig { settingsWith ({ { "tempo", 60.0f }, { "division", 2.0f }, { "position", 0.0f }, { "size", 1.0f } }) };
    rig.play (2.1, tone);
    rig.settings.freeze = true;
    const auto waiting = rig.play (0.5, silence);
    CHECK (loudness (waiting, static_cast<std::size_t> (capsule::Capsule::latencySamples)) < 1.0e-4);
    const auto held = rig.play (1.0, silence);
    CHECK (loudness (held, 24000) > 0.05);
}

TEST_CASE ("Hold Music: everything pushed at once stays sane", "[capsule]")
{
    std::map<std::string, float> pushed { { "trigger", 0.0f }, { "drift_rate", 2.0f }, { "pitch", 12.0f }, { "pulse", 1.0f },
                                          { "pulse_pattern", 0.0f }, { "division", 0.0f }, { "zones", 1.0f }, { "freeze_low", 1.0f },
                                          { "freeze_mid", 1.0f }, { "freeze_high", 1.0f }, { "tilt", 12.0f }, { "level_low", 6.0f },
                                          { "level_mid", 6.0f }, { "level_high", 6.0f }, { "trim", 12.0f }, { "input_level", 12.0f } };
    auto way = 100.0f;
    for (const auto& target : capsule::modulated)
    {
        pushed[target.amount->id] = way;   // every attenuverter fully on, alternately each way
        way = -way;
    }
    const auto s = settingsWith (pushed);
    Rig rig { s };
    CHECK (allSane (rig.play (6.0, tone)));
}

TEST_CASE ("Hold Music: Reset buttons move their knobs once a press", "[capsule]")
{
    Rig rig { settingsWith() };
    rig.play (0.1, silence);
    rig.settings.reset = { true, true, false, false, false, false };
    rig.play (0.01, silence);
    std::vector<std::pair<std::string, float>> moved;
    rig.capsule->takeMoves ([&] (const params::FloatParameter& knob, float value) { moved.emplace_back (knob.id, value); });
    REQUIRE (moved.size() == 7);
    CHECK (moved[0] == std::pair<std::string, float> { "position", capsule::param::position.defaultValue });
    CHECK (moved[4] == std::pair<std::string, float> { "position_mod", 0.0f });

    moved.clear();
    rig.play (0.01, silence);
    rig.capsule->takeMoves ([&] (const params::FloatParameter& knob, float value) { moved.emplace_back (knob.id, value); });
    CHECK (moved.empty());
}

TEST_CASE ("Hold Music: an attenuverter moves its control with the Rossler, and none moves at 0", "[capsule]")
{
    auto s = settingsWith ({ { "drift_rate", 2.0f }, { "tilt_mod", 100.0f } });
    capsule::Capsule hold;
    hold.prepare (48000.0, s);
    std::vector<float> left (64), right (64);
    auto lowest = 1.0f, highest = 0.0f, still = 0.0f;
    for (int block = 0; block < 1500; ++block)   // 2 s at 2 turns a second
    {
        hold.process (left.data(), right.data(), 64, s);
        hold.live ([&] (const char* name, std::span<const float> values) {
            if (std::string (name) != "moved")
                return;
            lowest = std::min (lowest, values[capsule::atTilt]);
            highest = std::max (highest, values[capsule::atTilt]);
            still = std::max (still, std::abs (values[capsule::atThreshold] - 0.0f));
        });
    }
    CHECK (highest - lowest > 0.3f);
    CHECK (still < 1.0e-6f);   // Threshold's attenuverter is at 0, and Threshold is at the bottom of its travel
}

TEST_CASE ("Hold Music: Mute silences what comes in", "[capsule]")
{
    Rig rig { settingsWith ({ { "input_mute", 1.0f } }) };
    const auto heard = rig.play (1.0, tone);
    CHECK (loudness (heard, 4800) < 1.0e-4);
}

TEST_CASE ("Hold Music: Trigger on Hit waits for a hit, and Sync keeps Size to the beat", "[capsule]")
{
    // 90 BPM: a beat is 2/3 s. Size 2.5 s with Sync is 4 beats, 2.667 s.
    Rig rig { settingsWith ({ { "trigger", 2.0f }, { "size_sync", 1.0f }, { "size", 2.5f }, { "position", 0.0f } }) };
    rig.play (3.0, silence);
    rig.settings.freeze = true;
    const auto waiting = rig.play (1.0, silence);
    CHECK (loudness (waiting) < 1.0e-6);   // no hit, so still live: and live is silence
    // A hit: a tone starts.
    rig.play (0.5, tone);
    std::vector<float> length;
    rig.capsule->live ([&] (const char* name, std::span<const float> values) {
        if (std::string (name) == "view")
            length.assign (values.begin(), values.end());
    });
    REQUIRE (length.size() == 4);
    CHECK (length[0] > 0.5f);   // frozen
    CHECK (std::abs (static_cast<double> (length[2]) * 30.0 - 4.0 * 60.0 / 90.0) < 0.01);
}
