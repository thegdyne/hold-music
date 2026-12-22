// Hold Music's own tests: that it passes the input through untouched, that Freeze plays what was just played, that
// Speed keeps the pitch, the transport and Clear, that a frozen buffer comes back with its project, that the Resets
// move the right knobs, and that nothing blows up. How it sounds is judged by ear, against handoff/prototype.html.
// Run them with ./Tests "[capsule]".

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

// How far what came out is from what went in: the largest difference after the first second.
double offBy (const std::vector<float>& heard, const std::vector<float>& in)
{
    auto most = 0.0;
    for (std::size_t i = 48000; i < heard.size(); ++i)
        most = std::max (most, std::abs (static_cast<double> (heard[i]) - static_cast<double> (in[i])));
    return most;
}

bool allSane (const std::vector<float>& sound)
{
    return std::all_of (sound.begin(), sound.end(), [] (float sample) {
        return rumination::isSane (static_cast<double> (sample)) && std::abs (static_cast<double> (sample)) < 1.0;
    });
}

// How much of a sound is a note at hz, 1 being all of it, measured in tenths of a second and averaged.
double purity (const std::vector<float>& sound, double hz, std::size_t from)
{
    auto amount = 0.0, energy = 0.0;
    for (auto start = from; start + 4800 <= sound.size(); start += 4800)
    {
        auto s = 0.0, c = 0.0, e = 0.0;
        for (std::size_t i = 0; i < 4800; ++i)
        {
            const auto x = static_cast<double> (sound[start + i]), phase = 2.0 * std::numbers::pi * hz * static_cast<double> (start + i) / 48000.0;
            s += x * std::sin (phase);
            c += x * std::cos (phase);
            e += x * x;
        }
        amount += 2.0 * (s * s + c * c) / 4800.0;
        energy += e;
    }
    return energy > 0.0 ? amount / energy : 0.0;
}

double note (double t) { return 0.4 * std::sin (2.0 * std::numbers::pi * 220.0 * t); }
}

TEST_CASE ("Hold Music: as it opens, it is the input, untouched", "[capsule]")
{
    Rig rig { settingsWith() };
    const auto heard = rig.play (3.0, tone);
    CHECK (offBy (heard, rig.in) < 1.0e-6);
}

TEST_CASE ("Hold Music: frozen, Window 1 plays what was just played, and Balance up hears only it", "[capsule]")
{
    Rig rig { settingsWith ({ { "balance", 100.0f } }) };
    rig.play (3.0, note);
    rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f } });
    const auto heard = rig.play (3.0, silence);
    CHECK (loudness (heard, 24000) > 0.2);
    CHECK (purity (heard, 220.0, 24000) > 0.95);
    CHECK (allSane (heard));
}

TEST_CASE ("Hold Music: Speed slows a window without changing its pitch, backwards too", "[capsule]")
{
    for (const auto speed : { 0.5f, -0.5f, 0.0f, 2.0f })
    {
        Rig rig { settingsWith ({ { "balance", 100.0f } }) };
        rig.play (3.0, note);
        rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f }, { "speed_1", speed } });
        const auto heard = rig.play (3.0, silence);
        INFO ("speed " << speed);
        CHECK (purity (heard, 220.0, 24000) > 0.9);
    }
}

TEST_CASE ("Hold Music: Play stops every window and starts them again; Clear forgets and lets go of Freeze", "[capsule]")
{
    Rig rig { settingsWith ({ { "balance", 100.0f } }) };
    rig.play (3.0, note);
    rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f }, { "play", 0.0f } });
    CHECK (loudness (rig.play (1.0, silence), 24000) < 1.0e-6);
    rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f } });
    CHECK (loudness (rig.play (1.0, silence), 4800) > 0.2);

    rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f }, { "clear", 1.0f } });
    rig.play (0.1, silence);
    std::map<std::string, float> moved;
    rig.capsule->takeMoves ([&] (const auto& p, float value) { moved[p.id] = value; });
    CHECK (moved.count ("freeze") == 1);
    CHECK (moved["freeze"] == 0.0f);
    rig.settings = settingsWith ({ { "balance", 100.0f } });
    CHECK (loudness (rig.play (1.0, silence), 24000) < 1.0e-6);
}

TEST_CASE ("Hold Music: frozen, it is saved with the project and comes back frozen, at another rate, at its pitch", "[capsule]")
{
    Rig rig { settingsWith ({ { "balance", 100.0f } }) };
    rig.play (3.0, note);
    rig.settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f } });
    rig.play (0.2, silence);
    std::vector<std::uint8_t> data;
    rig.capsule->saveData (data);
    REQUIRE (! data.empty());

    // A project opening: its data comes before the host prepares, here at 44.1 kHz.
    auto again = std::make_unique<capsule::Capsule>();
    again->loadData (data);
    const auto settings = settingsWith ({ { "balance", 100.0f }, { "freeze", 1.0f } });
    again->prepare (44100.0, settings);
    std::vector<float> heard, left (441), right (441);
    for (int block = 0; block < 300; ++block)
    {
        std::fill (left.begin(), left.end(), 0.0f);
        std::fill (right.begin(), right.end(), 0.0f);
        again->process (left.data(), right.data(), 441, settings);
        heard.insert (heard.end(), left.begin(), left.end());
    }
    CHECK (loudness (heard, 22050) > 0.2);
    CHECK (purity (heard, 220.0 * 48000.0 / 44100.0, 22050) > 0.95);   // 220 Hz at 44.1 kHz, measured as at 48

    // Not frozen, nothing is kept; and a project saved frozen with no audio lets go of Freeze.
    Rig live { settingsWith() };
    live.play (1.0, note);
    std::vector<std::uint8_t> none;
    live.capsule->saveData (none);
    CHECK (none.empty());
    live.capsule->loadData ({});
    live.settings = settingsWith ({ { "freeze", 1.0f } });
    live.play (0.01, silence);
    std::map<std::string, float> moved;
    live.capsule->takeMoves ([&] (const auto& p, float value) { moved[p.id] = value; });
    CHECK (moved.count ("freeze") == 1);
}

TEST_CASE ("Hold Music: each Reset moves its own window's knobs, and Reset Mod its attenuverters to 0", "[capsule]")
{
    Rig rig { settingsWith() };
    rig.settings = settingsWith ({ { "w2_reset", 1.0f }, { "w3_mod_reset", 1.0f } });
    rig.play (0.01, silence);
    std::map<std::string, float> moved;
    rig.capsule->takeMoves ([&] (const auto& p, float value) { moved[p.id] = value; });
    CHECK (moved.count ("position_2") == 1);
    CHECK (moved["position_2"] == capsule::param::position2.defaultValue);
    CHECK (moved.count ("pan_3_mod") == 1);
    CHECK (moved["pan_3_mod"] == 0.0f);
    CHECK (moved.count ("position_1") == 0);
}

TEST_CASE ("Hold Music: with everything pushed and moving, nothing blows up", "[capsule]")
{
    std::map<std::string, float> pushed { { "balance", 100.0f }, { "speed", 2.0f } };
    for (const auto* knob : capsule::param::floats)
        if (std::string (knob->id).ends_with ("_mod"))
            pushed[knob->id] = 100.0f;
    for (const auto* w : { "1", "2", "3" })
    {
        pushed[std::string ("level_") + w] = 100.0f;
        pushed[std::string ("grain_") + w] = 0.01f;
        pushed[std::string ("pitch_") + w] = 24.0f;
        pushed[std::string ("engine_") + w] = 1.0f;
    }
    Rig rig { settingsWith (pushed) };
    rig.play (2.0, tone);
    pushed["freeze"] = 1.0f;
    rig.settings = settingsWith (pushed);
    CHECK (allSane (rig.play (4.0, tone)));
    pushed["engine_1"] = pushed["engine_2"] = pushed["engine_3"] = 0.0f;
    rig.settings = settingsWith (pushed);
    CHECK (allSane (rig.play (2.0, tone)));
}
