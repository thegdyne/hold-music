// Hold Music's own tests: that it passes the input through untouched as it opens, that Rec let go of plays what was
// just played at its pitch, that Speed keeps the pitch, the transport and the count keys as the capsule does them, that
// a frozen buffer comes back with its project, that the Resets move the right knobs, and that nothing blows up. How it
// sounds is judged by ear, against handoff/prototype.html. Run them with ./Tests "[capsule]".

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
using Values = std::map<std::string, float>;

double tone (double t) { return 0.3 * std::sin (2.0 * std::numbers::pi * 220.0 * t) + 0.1 * std::sin (2.0 * std::numbers::pi * 1830.0 * t); }
double note (double t) { return 0.4 * std::sin (2.0 * std::numbers::pi * 220.0 * t); }
double silence (double) { return 0.0; }

// Where a control starts. Three functions, not one with `requires` in settingsFrom's lambda: clang 18 (Ubuntu 24.04) crashes on that.
float startOf (const params::FloatParameter& p) { return p.defaultValue; }
float startOf (const params::SteppedParameter& p) { return static_cast<float> (p.defaultIndex); }
float startOf (const params::BoolParameter& p) { return p.defaultValue ? 1.0f : 0.0f; }

// Settings as the plugin reads them: every control at its default, but those in `changed`.
capsule::Settings settingsFrom (const Values& changed)
{
    const auto get = [&] (const auto& p) -> float {
        if (const auto found = changed.find (p.id); found != changed.end())
            return found->second;
        return startOf (p);
    };
    return capsule::Capsule::read (get);
}

float defaultOf (const std::string& id)
{
    for (const auto* p : capsule::param::floats)
        if (id == p->id)
            return p->defaultValue;
    for (const auto* p : capsule::param::stepped)
        if (id == p->id)
            return static_cast<float> (p->defaultIndex);
    for (const auto* p : capsule::param::bools)
        if (id == p->id)
            return p->defaultValue ? 1.0f : 0.0f;
    return -1.0f;
}

// The plugin around the capsule: its parameters, which the capsule's own moves (takeMoves) change after each block.
struct Rig
{
    std::unique_ptr<capsule::Capsule> capsule = std::make_unique<capsule::Capsule> (1u);   // a fixed seed: the same every run
    Values values;
    Values moved;   // everything the capsule has moved, last value
    double rate = 48000.0, time = 0.0;
    std::vector<float> in;
    bool hostPlaying = false;   // a host at 120 bpm in 4/4, playing from its start

    explicit Rig (Values start = {}, double newRate = 48000.0) : values (std::move (start)), rate (newRate)
    {
        capsule->prepare (rate, settingsFrom (values));
    }

    float at (const std::string& id) const
    {
        const auto found = values.find (id);
        return found != values.end() ? found->second : defaultOf (id);
    }

    // A button pressed for a few blocks, then let go of.
    void press (const std::string& id)
    {
        values[id] = 1.0f;
        play (0.01, silence);
        values[id] = 0.0f;
        play (0.01, silence);
    }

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
            engine::HostTime host;
            host.playing = hostPlaying;
            host.bpm = 120.0;
            host.beats = time * 2.0;
            host.barStart = std::floor (time / 2.0 + 1e-9) * 4.0;
            host.meter = engine::HostTime::Meter {};
            capsule->setHostTime (host);
            capsule->process (left.data(), right.data(), static_cast<int> (count), settingsFrom (values));
            capsule->takeMoves ([this] (const auto& p, float value) { values[p.id] = moved[p.id] = value; });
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

// Whether what came out is the last of what went in, untouched.
bool isInput (const std::vector<float>& heard, const std::vector<float>& in)
{
    auto most = 0.0;
    for (std::size_t i = 0; i < heard.size(); ++i)
        most = std::max (most, std::abs (static_cast<double> (heard[i]) - static_cast<double> (in[in.size() - heard.size() + i])));
    return most < 1.0e-6;
}

bool allSane (const std::vector<float>& sound)
{
    return std::all_of (sound.begin(), sound.end(), [] (float sample) {
        return rumination::isSane (static_cast<double> (sample)) && std::abs (static_cast<double> (sample)) < 1.0;
    });
}

// How much of a sound is a note at hz, 1 being all of it, measured in tenths of a second and averaged.
double purity (const std::vector<float>& sound, double hz, std::size_t from, double rate = 48000.0)
{
    const auto tenth = static_cast<std::size_t> (rate / 10.0);
    auto amount = 0.0, energy = 0.0;
    for (auto start = from; start + tenth <= sound.size(); start += tenth)
    {
        auto s = 0.0, c = 0.0, e = 0.0;
        for (std::size_t i = 0; i < tenth; ++i)
        {
            const auto x = static_cast<double> (sound[start + i]), phase = 2.0 * std::numbers::pi * hz * static_cast<double> (start + i) / rate;
            s += x * std::sin (phase);
            c += x * std::cos (phase);
            e += x * x;
        }
        amount += 2.0 * (s * s + c * c) / static_cast<double> (tenth);
        energy += e;
    }
    return energy > 0.0 ? amount / energy : 0.0;
}

// Recorded `seconds` of a note, then Rec let go of: frozen and playing it, with Balance up (only the window heard).
Rig frozenNote (Values more = {})
{
    more["balance"] = 100.0f;
    Rig rig { more };
    rig.play (3.0, note);
    rig.values["rec"] = 0.0f;
    rig.play (0.05, silence);
    return rig;
}
}

TEST_CASE ("Hold Music: as it opens, recording, it is the input, untouched", "[capsule]")
{
    Rig rig;
    const auto heard = rig.play (3.0, tone);
    CHECK (rig.at ("rec") == 1.0f);
    CHECK (offBy (heard, rig.in) < 1.0e-6);
}

TEST_CASE ("Hold Music: Balance up, the input is heard in full until the loop plays, not over it, and again once it stops", "[capsule]")
{
    Rig rig;   // as it opens: recording, Balance up
    CHECK (rig.at ("balance") == 100.0f);
    rig.play (1.0, note);
    CHECK (isInput (rig.play (1.0, note), rig.in));
    rig.values["rec"] = 0.0f;
    rig.play (0.3, silence);
    CHECK (rig.at ("play") == 1.0f);

    // The loop plays: a tone coming in isn't heard over it.
    const auto over = rig.play (1.0, [] (double t) { return 0.3 * std::sin (6283.185307 * t); });
    CHECK (loudness (over, 4800) > 0.1);
    CHECK (purity (over, 1000.0, 4800) < 0.01);

    // Stopped, it is heard again, all of it.
    rig.press ("stop");
    rig.play (1.0, silence);
    CHECK (isInput (rig.play (1.0, note), rig.in));
}

TEST_CASE ("Hold Music: Rec let go of plays what was just played, at its pitch", "[capsule]")
{
    auto rig = frozenNote();
    CHECK (rig.at ("play") == 1.0f);
    const auto heard = rig.play (3.0, silence);
    CHECK (loudness (heard, 24000) > 0.2);
    CHECK (purity (heard, 220.0, 24000) > 0.95);
    CHECK (allSane (heard));
}

TEST_CASE ("Hold Music: Speed slows the window without changing its pitch, backwards too", "[capsule]")
{
    for (const auto speed : { 0.5f, -0.5f, 0.0f, 2.0f })
    {
        auto rig = frozenNote ({ { "speed_1", speed } });
        const auto heard = rig.play (3.0, silence);
        INFO ("speed " << speed);
        CHECK (purity (heard, 220.0, 24000) > 0.9);
    }
}

TEST_CASE ("Hold Music: at the lowest rate and shortest block an audio device can give it, it records, loops and stays sane", "[capsule]")
{
    Rig rig { { { "balance", 100.0f }, { "count_8", 0.0f }, { "send_1", 50.0f } }, 8000.0 };
    CHECK (allSane (rig.play (3.0, note, 16)));
    rig.values["rec"] = 0.0f;
    rig.play (0.3, silence, 16);
    rig.press ("count_8");
    for (const auto speed : { 1.0f, 0.5f, -1.0f })
    {
        CAPTURE (speed);
        rig.values["speed_1"] = speed;
        const auto heard = rig.play (2.0, silence, 16);
        CHECK (allSane (heard));
        CHECK (loudness (heard, 4000) > 0.05);
    }
}

TEST_CASE ("Hold Music: Gain at 0 changes nothing; it lifts a quiet loop by what it says, never past full level, and not the input", "[capsule]")
{
    const auto peak = [] (const std::vector<float>& sound) {
        auto most = 0.0f;
        for (std::size_t i = 9600; i < sound.size(); ++i)
            most = std::max (most, std::abs (sound[i]));
        return static_cast<double> (most);
    };
    const auto quiet = [] (double t) { return 0.01 * std::sin (2.0 * std::numbers::pi * 220.0 * t); };   // -40 dB
    const auto taken = [&] (const Input& sound) {
        Rig rig { { { "balance", 100.0f } } };
        rig.play (3.0, sound);
        rig.values["rec"] = 0.0f;
        rig.play (0.3, silence);
        return rig;
    };

    auto rig = taken (quiet);
    const auto plain = peak (rig.play (1.0, silence));
    CHECK (std::abs (plain - 0.01) < 0.0005);
    for (const auto dB : { 6.0f, 20.0f, 30.0f })
    {
        CAPTURE (dB);
        rig.values["gain_1"] = dB;
        const auto lifted = rig.play (1.0, silence);
        CHECK (std::abs (20.0 * std::log10 (peak (lifted) / plain) - static_cast<double> (dB)) < 0.2);
        CHECK (purity (lifted, 220.0, 24000) > 0.95);   // clean: it is under the knee
    }
    rig.values["gain_1"] = 0.0f;
    rig.play (1.0, silence);
    CHECK (std::abs (peak (rig.play (1.0, silence)) - plain) < 1.0e-5);

    // A loud one, pushed all the way: up to full level and no further, and Level still turns it down.
    auto loud = taken (note);
    loud.values["gain_1"] = 36.0f;
    const auto pushed = loud.play (1.0, silence);
    CHECK (peak (pushed) > 0.85);
    CHECK (peak (pushed) < 1.0);
    CHECK (allSane (pushed));
    loud.values["level_1"] = 25.0f;
    loud.play (0.5, silence);
    CHECK (peak (loud.play (1.0, silence)) < 0.3);

    // What comes in isn't touched.
    Rig fresh { { { "gain_1", 36.0f } } };
    fresh.play (1.0, note);
    CHECK (isInput (fresh.play (1.0, note), fresh.in));
}

TEST_CASE ("Hold Music: the transport is one key at a time, as a tape deck, from the capsule", "[capsule]")
{
    auto rig = frozenNote();

    rig.press ("stop");
    CHECK (rig.at ("rec") == 0.0f);
    CHECK (rig.at ("play") == 0.0f);
    CHECK (rig.at ("rev") == 0.0f);
    CHECK (loudness (rig.play (1.0, silence), 24000) < 1.0e-6);

    rig.values["rev"] = 1.0f;
    rig.play (0.05, silence);
    CHECK (rig.at ("play") == 0.0f);
    CHECK (loudness (rig.play (1.0, silence), 4800) > 0.2);

    rig.values["play"] = 1.0f;
    rig.play (0.05, silence);
    CHECK (rig.at ("rev") == 0.0f);

    // Rec on stops Play; Stop then turns Rec off without that starting Play.
    rig.values["rec"] = 1.0f;
    rig.play (0.05, silence);
    CHECK (rig.at ("play") == 0.0f);
    rig.press ("stop");
    rig.play (0.05, silence);
    CHECK (rig.at ("rec") == 0.0f);
    CHECK (rig.at ("play") == 0.0f);

    // Eject records again.
    rig.press ("eject");
    CHECK (rig.at ("rec") == 1.0f);
}

TEST_CASE ("Hold Music: a count key cuts the window with every slice plain; pressed again, no slices", "[capsule]")
{
    auto rig = frozenNote ({ { "lock_2_pitch", 7.0f }, { "off_1", 5.0f } });
    rig.press ("count_8");
    CHECK (rig.at ("slices_1") == 3.0f);
    CHECK (rig.at ("off_1") == 0.0f);
    CHECK (rig.at ("lock_2_pitch") == 0.0f);
    rig.press ("count_4");
    CHECK (rig.at ("slices_1") == 2.0f);
    rig.press ("count_4");
    CHECK (rig.at ("slices_1") == 0.0f);

    // Four slices, all off: nothing from the window.
    rig.press ("count_4");
    rig.values["off_1"] = 15.0f;
    CHECK (loudness (rig.play (1.0, silence), 24000) < 1.0e-4);
    rig.values["off_1"] = 0.0f;
    CHECK (loudness (rig.play (1.0, silence), 24000) > 0.1);
}

TEST_CASE ("Hold Music: frozen, it is saved with the project and comes back frozen, at another rate, at its pitch", "[capsule]")
{
    auto rig = frozenNote();
    rig.play (0.2, silence);
    std::vector<std::uint8_t> data;
    rig.capsule->saveData (data);
    REQUIRE (! data.empty());

    // A project opening: its data comes before the host prepares, here at 44.1 kHz, Rec off and Play on as saved.
    auto again = std::make_unique<capsule::Capsule> (1u);
    again->loadData (data);
    const auto settings = settingsFrom ({ { "balance", 100.0f }, { "rec", 0.0f }, { "play", 1.0f } });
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
    CHECK (purity (heard, 220.0, 22050, 44100.0) > 0.95);

    // Recording, no audio is kept (only the slice setups, small); and a project saved with no audio records again.
    Rig live;
    live.play (1.0, note);
    std::vector<std::uint8_t> none;
    live.capsule->saveData (none);
    CHECK (none.size() < 4000);
    Rig empty { { { "rec", 0.0f }, { "play", 1.0f } } };
    empty.capsule->loadData ({});
    empty.play (0.02, silence);
    CHECK (empty.at ("rec") == 1.0f);
    CHECK (empty.at ("play") == 0.0f);
}

TEST_CASE ("Hold Music: each Reset moves its own knobs, Reset Mod its attenuverters to 0, and the Grain keys set Grain", "[capsule]")
{
    Rig rig { { { "position_1", 40.0f }, { "space_size_mod", 50.0f }, { "balance", 80.0f } } };
    rig.press ("w1_reset");
    rig.press ("space_mod_reset");
    CHECK (rig.moved.count ("position_1") == 1);
    CHECK (std::abs (rig.at ("position_1") - capsule::param::position1.defaultValue) < 1.0e-6f);
    CHECK (rig.at ("space_size_mod") == 0.0f);
    CHECK (rig.moved.count ("balance") == 0);
    rig.press ("grain_smooth");
    CHECK (std::abs (rig.at ("grain_1") - 0.15f) < 1.0e-6f);
}

TEST_CASE ("Hold Music: with everything pushed and moving, nothing blows up", "[capsule]")
{
    Values pushed { { "balance", 100.0f }, { "speed", 2.0f }, { "level_1", 100.0f }, { "gain_1", 36.0f }, { "grain_1", 0.01f }, { "pitch_1", 24.0f },
                    { "send_1", 100.0f }, { "space_return", 100.0f }, { "space_decay", 2.0f }, { "space_type", 5.0f } };
    for (const auto* knob : capsule::param::floats)
        if (std::string (knob->id).ends_with ("_mod"))
            pushed[knob->id] = 100.0f;
    for (int k = 0; k < 16; ++k)
    {
        const auto slice = "lock_" + std::to_string (k) + "_";
        pushed[slice + "send"] = 1.0f;
        pushed[slice + "retrig"] = 8.0f;
        pushed[slice + "vpitch"] = 12.0f;
        pushed[slice + "vrev"] = 1.0f;
    }
    Rig rig { pushed };
    CHECK (allSane (rig.play (2.0, tone)));
    rig.values["rec"] = 0.0f;
    rig.press ("count_16");
    for (int k = 0; k < 16; ++k)
        for (const auto* part : { "send", "retrig", "vpitch", "vrev" })
            rig.values["lock_" + std::to_string (k) + "_" + part] = pushed["lock_" + std::to_string (k) + "_" + part];
    CHECK (allSane (rig.play (4.0, tone)));
    rig.values["rev"] = 1.0f;
    CHECK (allSane (rig.play (2.0, tone)));
}

TEST_CASE ("Hold Music: prepared again at the same rate (a new buffer size), it carries on playing", "[capsule]")
{
    auto rig = frozenNote();
    rig.play (0.5, silence);
    rig.capsule->prepare (rig.rate, settingsFrom (rig.values));
    const auto heard = rig.play (0.5, silence, 256);
    CHECK (loudness (heard) > 0.2);
    CHECK (purity (heard, 220.0, 0) > 0.95);
}

TEST_CASE ("Hold Music: stopped, the window follows Position and Size at once", "[capsule]")
{
    auto rig = frozenNote();
    rig.press ("stop");
    rig.play (0.5, silence);   // faded out
    rig.values["position_1"] = 50.0f;
    rig.play (0.01, silence);
    std::map<std::string, std::vector<float>> shown;
    rig.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
    const auto& reading = shown["reading"];
    REQUIRE (reading.size() == 8);
    const auto recorded = static_cast<double> (reading[5]), first = 600.0 - recorded;
    CHECK (std::abs (static_cast<double> (reading[0]) - (first + 0.5 * recorded)) < 0.01);
}

TEST_CASE ("Hold Music: Position slides the window and keeps its length, up to the newest sound", "[capsule]")
{
    auto rig = frozenNote();
    rig.values["size_1"] = 20.0f;
    const auto window = [&rig] {
        rig.play (0.3, silence);
        std::map<std::string, std::vector<float>> shown;
        rig.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
        return std::pair { static_cast<double> (shown["reading"][0]), static_cast<double> (shown["reading"][1]) };
    };
    const auto [begin0, length0] = window();
    rig.values["position_1"] = 30.0f;
    const auto [begin1, length1] = window();
    CHECK (begin1 > begin0 + 0.5);
    CHECK (std::abs (length1 - length0) < 0.001);
    rig.values["position_1"] = 95.0f;
    const auto [begin2, length2] = window();
    CHECK (length2 < length0);
    CHECK (std::abs (begin2 + length2 - 600.0) < 0.01);
}

namespace
{
// Where the window is, from what the page is sent: begin and length, in seconds into the buffer.
std::pair<double, double> windowOf (Rig& rig)
{
    std::map<std::string, std::vector<float>> shown;
    rig.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
    return { static_cast<double> (shown["reading"][0]), static_cast<double> (shown["reading"][1]) };
}

// Hits: a short burst of a note every half second from `from` seconds on, silence before.
Input hitsFrom (double from)
{
    return [from] (double t) {
        if (t < from)
            return 0.0;
        const auto into = std::fmod (t - from, 0.5);
        return into < 0.1 ? 0.5 * std::sin (2.0 * std::numbers::pi * 220.0 * t) * (1.0 - into / 0.1) : 0.0;
    };
}
}

TEST_CASE ("Hold Music: Rec marks the loop: from the first hit after Rec to Rec let go of, the buffer never stopping", "[capsule]")
{
    // Opened recording: silence, then hits from 1.5 s; Rec let go of at 4 s. The loop is 1.5 s to 4 s, not all of it.
    Rig rig { { { "balance", 100.0f } } };
    rig.play (4.0, hitsFrom (1.5));
    rig.values["rec"] = 0.0f;
    rig.play (0.3, hitsFrom (1.5));
    CHECK (rig.at ("play") == 1.0f);
    CHECK (rig.moved.count ("position_1") == 1);
    const auto [begin, length] = windowOf (rig);
    const auto newest = 600.0;   // what was recorded ends at the buffer's end
    CHECK (std::abs ((newest - begin) - 2.5) < 0.01);
    CHECK (std::abs (length - 2.5) < 0.01);

    // Rec again a little after a hit (within 30 ms): the next loop starts on that hit.
    rig.play (0.02, hitsFrom (1.5));   // 4.32 s: a hit came at 4.0 s; the next at 4.5 s
    rig.play (0.2, hitsFrom (1.5));    // 4.52 s
    rig.values["rec"] = 1.0f;          // pressed 20 ms after the hit at 4.5 s
    rig.play (1.0, hitsFrom (1.5));    // to 5.52 s
    rig.values["rec"] = 0.0f;
    rig.play (0.3, hitsFrom (1.5));
    const auto [begin2, length2] = windowOf (rig);
    CHECK (std::abs (length2 - 1.0) < 0.01);   // 4.5 s (the hit 20 ms before the press) to 5.5 s (the hit 20 ms before the release)
    CHECK (begin2 > begin);
}

TEST_CASE ("Hold Music: Rec pressed in silence waits for the first hit to start the loop", "[capsule]")
{
    Rig rig { { { "balance", 100.0f }, { "rec", 0.0f }, { "play", 1.0f } } };
    rig.play (1.0, silence);
    rig.values["rec"] = 1.0f;          // pressed at 1 s; hits from 2 s
    rig.play (2.0, hitsFrom (2.0));
    rig.values["rec"] = 0.0f;          // let go of at 3 s
    rig.play (0.3, hitsFrom (2.0));
    const auto [begin, length] = windowOf (rig);
    CHECK (std::abs (length - 1.0) < 0.01);
    const auto heard = rig.play (1.0, silence);
    CHECK (loudness (heard) > 0.05);
}

TEST_CASE ("Hold Music: each count keeps its own slice setup, saved with the project; Clear clears only this one", "[capsule]")
{
    auto rig = frozenNote();
    rig.press ("count_4");
    rig.values["lock_2_pitch"] = 7.0f;
    rig.values["off_1"] = 5.0f;
    rig.press ("count_8");
    CHECK (rig.at ("slices_1") == 3.0f);
    CHECK (rig.at ("lock_2_pitch") == 0.0f);   // 8 starts plain
    CHECK (rig.at ("off_1") == 0.0f);
    rig.values["lock_0_retrig"] = 4.0f;
    rig.press ("count_4");
    CHECK (rig.at ("lock_2_pitch") == 7.0f);   // 4 comes back as it was left
    CHECK (rig.at ("off_1") == 5.0f);
    CHECK (rig.at ("lock_0_retrig") == 1.0f);
    rig.press ("count_4");                      // none, then 4 again: still there
    rig.press ("count_4");
    CHECK (rig.at ("lock_2_pitch") == 7.0f);

    // Saved and opened again: 8 is still as it was left.
    rig.press ("count_16");
    std::vector<std::uint8_t> data;
    rig.capsule->saveData (data);
    Rig again { rig.values };
    again.capsule->loadData (data);
    again.capsule->prepare (again.rate, settingsFrom (again.values));
    again.press ("count_8");
    CHECK (again.at ("lock_0_retrig") == 4.0f);
    again.press ("count_4");
    CHECK (again.at ("lock_2_pitch") == 7.0f);

    // Clear: 4 back to plain; 8 keeps its own.
    again.press ("lock_reset_all");
    CHECK (again.at ("lock_2_pitch") == 0.0f);
    CHECK (again.at ("off_1") == 0.0f);
    again.press ("count_8");
    CHECK (again.at ("lock_0_retrig") == 4.0f);
    again.press ("count_4");
    CHECK (again.at ("lock_2_pitch") == 0.0f);
}

TEST_CASE ("Hold Music: Hold End keeps the window's end while Position moves, with the window closed", "[capsule]")
{
    auto rig = frozenNote();
    rig.values["size_1"] = 40.0f;
    const auto end = [&rig] {
        rig.play (0.3, silence);
        const auto [begin, length] = windowOf (rig);
        return begin + length;
    };
    const auto end0 = end();
    rig.values["hold_end"] = 1.0f;
    rig.play (0.05, silence);
    rig.values["position_1"] = 20.0f;
    const auto end1 = end();
    CHECK (std::abs (end1 - end0) < 0.005);
    CHECK (rig.at ("size_1") < 40.0f);
    rig.values["hold_end"] = 0.0f;
    rig.play (0.05, silence);
    rig.values["position_1"] = 30.0f;
    CHECK (std::abs (end() - end1) > 0.1);   // let go of, Position slides the window again
}

TEST_CASE ("Hold Music: with FINE, Position and Size move about 2 ms a controller step however long the recording", "[capsule]")
{
    Rig rig;
    rig.play (60.0, tone, 2048);
    rig.values["rec"] = 0.0f;
    rig.play (0.1, silence);
    const auto fine = rig.capsule->midiFineBy ("position_1");
    CHECK (std::abs (60.0 / 127.0 / static_cast<double> (fine) - 0.002) < 0.0002);
    CHECK (rig.capsule->midiFineBy ("size_1") > 12.0f);
    CHECK (rig.capsule->midiFineBy ("pitch_1") == 12.0f);
}

TEST_CASE ("Hold Music: SYNC, with the host playing: Rec marks whole bars, in time, and the project keeps them", "[capsule]")
{
    // Hits on every beat from beat 4 (2 s). Rec from 1.9 s to 9.8 s: it records on to the bar at 10 s, four bars.
    Rig rig { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    rig.hostPlaying = true;
    const auto hits = hitsFrom (2.0);
    rig.play (1.9, hits);
    rig.values["rec"] = 1.0f;
    rig.play (7.9, hits);
    rig.values["rec"] = 0.0f;
    const auto waiting = rig.play (0.15, hits);
    CHECK (rig.moved.count ("position_1") == 0);
    CHECK (isInput (waiting, rig.in));   // not playing yet: the input, whole, with Balance up
    rig.play (1.05, hits);               // to 11 s
    CHECK (rig.moved.count ("position_1") == 1);
    CHECK (std::abs (windowOf (rig).second - 8.0) < 0.001);

    // Two beats past its start at 10 s; and in the project's copy, opened with the host at its start, one beat in at 0.5 s.
    const auto shownBy = [] (Rig& r) {
        std::map<std::string, std::vector<float>> shown;
        r.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
        return shown;
    };
    auto shown = shownBy (rig);
    CHECK (std::abs (shown["reading"][2] - shown["reading"][0] - 1.0f) < 0.002f);
    CHECK (std::abs (shown["beats"][2] - 16.0f) < 0.001f);

    std::vector<std::uint8_t> kept;
    rig.capsule->saveData (kept);
    Rig again { rig.values, 44100.0 };
    again.capsule->loadData (kept);
    again.hostPlaying = true;
    again.play (0.5, silence);
    shown = shownBy (again);
    CHECK (std::abs (shown["beats"][2] - 16.0f) < 0.001f);
    CHECK (std::abs (shown["reading"][2] - shown["reading"][0] - 0.5f) < 0.002f);
}

// Four bars from 2 s, playing in time at 11 s, the host playing.
namespace
{
Rig fourBarsInTime (float sync = 1.0f)
{
    Rig rig { { { "sync", sync }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    rig.hostPlaying = true;
    rig.play (1.9, hitsFrom (2.0));
    rig.values["rec"] = 1.0f;
    rig.play (7.9, hitsFrom (2.0));
    rig.values["rec"] = 0.0f;
    rig.play (1.2, hitsFrom (2.0));
    return rig;
}

float loudest (const std::vector<float>& sound, double from, double to)
{
    auto most = 0.0f;
    for (auto i = static_cast<std::size_t> (from * 48000.0); i < std::min (sound.size(), static_cast<std::size_t> (to * 48000.0)); ++i)
        most = std::max (most, std::abs (sound[i]));
    return most;
}
}

TEST_CASE ("Hold Music: the loop takes over from the input on the bar with its first hit heard once, no louder than the rest", "[capsule]")
{
    Rig rig { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    rig.hostPlaying = true;
    const auto hits = hitsFrom (2.0);   // still coming in when the loop starts, at 10 s
    rig.play (1.9, hits);
    rig.values["rec"] = 1.0f;
    rig.play (7.9, hits);
    rig.values["rec"] = 0.0f;
    const auto heard = rig.play (1.2, hits);   // from 9.8 s
    const auto first = loudest (heard, 0.19, 0.3), second = loudest (heard, 0.69, 0.8);
    CHECK (first < 1.15f * second);
    CHECK (first > 0.85f * second);
}

TEST_CASE ("Hold Music: the host's Stop is Stop, and its Play plays again from the loop's bar, its first hit whole", "[capsule]")
{
    auto rig = fourBarsInTime();
    CHECK (rig.at ("play") == 1.0f);
    rig.hostPlaying = false;
    const auto stopped = rig.play (1.0, silence);   // to 12 s, a bar line
    CHECK (rig.at ("play") == 0.0f);
    CHECK (rig.at ("rec") == 0.0f);
    CHECK (loudest (stopped, 0.2, 1.0) < 1e-4f);

    rig.hostPlaying = true;
    const auto again = rig.play (1.0, silence);
    CHECK (rig.at ("play") == 1.0f);
    CHECK (loudest (again, 0.0, 0.008) > 0.8f * loudest (again, 0.5, 0.508));   // the first hit is as loud as the second

    // Kept with a project saved while stopped.
    rig.hostPlaying = false;
    rig.play (0.5, silence);
    std::vector<std::uint8_t> kept;
    rig.capsule->saveData (kept);
    Rig opened { rig.values };
    opened.capsule->loadData (kept);
    opened.play (0.1, silence);
    CHECK (opened.at ("play") == 0.0f);
    opened.hostPlaying = true;
    CHECK (loudest (opened.play (1.0, silence), 0.0, 1.0) > 0.2f);
    CHECK (opened.at ("play") == 1.0f);

    // Opened into a plugin that was recording, as it is when new: that isn't Rec let go of.
    Rig fresh;
    fresh.play (0.1, silence);
    fresh.values = rig.values;
    fresh.capsule->loadData (kept);
    CHECK (loudest (fresh.play (1.0, silence), 0.0, 1.0) < 1e-4f);
    CHECK (fresh.at ("play") == 0.0f);
}

TEST_CASE ("Hold Music: stopped by hand, the host's Play leaves it stopped; and played by hand with the host stopped, it plays", "[capsule]")
{
    auto rig = fourBarsInTime();
    rig.press ("stop");
    rig.hostPlaying = false;
    rig.play (0.2, silence);
    rig.hostPlaying = true;
    rig.play (0.5, silence);
    CHECK (rig.at ("play") == 0.0f);

    rig.hostPlaying = false;
    rig.play (0.1, silence);
    rig.values["play"] = 1.0f;
    CHECK (loudest (rig.play (1.0, silence), 0.0, 1.0) > 0.2f);
    CHECK (rig.at ("play") == 1.0f);

    // SYNC off: the host's Stop is nothing to it.
    auto freely = fourBarsInTime (0.0f);
    freely.hostPlaying = false;
    freely.play (0.5, silence);
    CHECK (freely.at ("play") == 1.0f);
}

TEST_CASE ("Hold Music: the host stopped while Rec is on ends the take on the bars it has, and holds it until Play", "[capsule]")
{
    Rig rig { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    rig.hostPlaying = true;
    const auto hits = hitsFrom (2.0);
    rig.play (1.9, hits);
    rig.values["rec"] = 1.0f;
    rig.play (5.1, hits);   // to 7 s: two bars and a half
    rig.hostPlaying = false;
    const auto stopped = rig.play (1.0, silence);
    CHECK (rig.at ("rec") == 0.0f);
    CHECK (rig.at ("play") == 0.0f);
    CHECK (loudest (stopped, 0.2, 1.0) < 1e-4f);

    rig.hostPlaying = true;
    CHECK (loudest (rig.play (1.0, silence), 0.0, 1.0) < 1e-4f);
    CHECK (rig.at ("rec") == 0.0f);
    CHECK (rig.at ("play") == 0.0f);
    rig.values["play"] = 1.0f;
    CHECK (loudest (rig.play (1.0, silence), 0.0, 1.0) > 0.2f);
    std::map<std::string, std::vector<float>> shown;
    rig.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
    CHECK (std::abs (shown["beats"][2] - 8.0f) < 0.001f);
}

TEST_CASE ("Hold Music: SYNC with the host stopped marks on hits, as SYNC off", "[capsule]")
{
    Rig rig { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    const auto hits = hitsFrom (2.0);
    rig.play (1.9, hits);
    rig.values["rec"] = 1.0f;
    rig.play (7.9, hits);
    rig.values["rec"] = 0.0f;
    rig.play (0.2, hits);
    CHECK (std::abs (windowOf (rig).second - 7.8) < 0.04);   // 2 s to 9.8 s, as played
}

namespace
{
std::vector<float> beatsOf (Rig& rig)
{
    std::vector<float> beats;
    rig.capsule->live ([&] (const char* name, std::span<const float> list) {
        if (std::string (name) == "beats")
            beats = { list.begin(), list.end() };
    });
    beats.resize (16, -9.0f);
    return beats;
}
}

TEST_CASE ("Hold Music: a project loaded into a copy that is recording keeps its loop: its place, its length and its sound", "[capsule]")
{
    for (const auto hostPlays : { false, true })
    {
        CAPTURE (hostPlays);
        auto saved = fourBarsInTime();
        saved.play (0.5, silence);
        const auto loop = windowOf (saved);
        std::vector<std::uint8_t> kept;
        saved.capsule->saveData (kept);

        // Recording for five seconds, a hit marked as the start of its own loop.
        Rig busy { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
        busy.hostPlaying = hostPlays;
        busy.play (1.0, hitsFrom (0.0));
        busy.values["rec"] = 1.0f;
        busy.play (5.0, hitsFrom (0.0));

        busy.values = saved.values;
        busy.capsule->loadData (kept);
        busy.play (3.0, hitsFrom (0.0));
        CHECK (busy.at ("rec") == 0.0f);
        CHECK (busy.at ("play") == 1.0f);
        CHECK (std::abs (busy.at ("position_1") - saved.at ("position_1")) < 0.001f);
        CHECK (std::abs (busy.at ("size_1") - saved.at ("size_1")) < 0.001f);
        CHECK (std::abs (windowOf (busy).first - loop.first) < 0.002);
        CHECK (std::abs (windowOf (busy).second - loop.second) < 0.002);
        CHECK (std::abs (beatsOf (busy)[2] - 16.0f) < 0.001f);
        CHECK (loudest (busy.play (1.0, silence), 0.0, 1.0) > 0.2f);
    }
}

TEST_CASE ("Hold Music: with SYNC, Hold End keeps the loop's end still and moves its start in whole 1, 2, 4 bars", "[capsule]")
{
    auto rig = fourBarsInTime();   // 8 s from the first beat of a bar
    rig.play (0.5, silence);
    const auto [begin, length] = windowOf (rig);
    const auto end = begin + length;
    REQUIRE (std::abs (length - 8.0) < 0.002);
    std::map<std::string, std::vector<float>> shown;
    rig.capsule->live ([&] (const char* name, std::span<const float> list) { shown[name] = { list.begin(), list.end() }; });
    const auto beat = 0.5f / shown["reading"][5] * 100.0f;   // a beat, as Position counts

    const auto check = [&] (double seconds) {
        rig.play (0.2, silence);
        const auto [from, long_] = windowOf (rig);
        CHECK (std::abs (from + long_ - end) < 0.002);
        CHECK (std::abs (long_ - seconds) < 0.002);
        CHECK (std::abs (beatsOf (rig)[2] - static_cast<float> (seconds * 2.0)) < 0.001f);
    };
    rig.values["hold_end"] = 1.0f;
    check (8.0);
    const auto start = rig.at ("position_1");
    rig.values["position_1"] = start + 1.0f * beat;
    check (8.0);
    rig.values["position_1"] = start + 5.0f * beat;
    check (4.0);
    rig.values["position_1"] = start + 11.0f * beat;
    check (2.0);
    rig.values["position_1"] = start + 5.0f * beat;
    check (4.0);

    // Left alone, Position and Size go to the loop there is, and it stays as it is.
    rig.play (1.0, silence);
    check (4.0);
    CHECK (std::abs (rig.at ("position_1") - (start + 8.0f * beat)) < 0.05f);

    // Moved and let go of at once, as the edge dragged on the screen is.
    rig.values["position_1"] = start + 0.2f * beat;
    rig.values["hold_end"] = 0.0f;
    check (8.0);
    rig.play (1.0, silence);
    check (8.0);
}

TEST_CASE ("Hold Music: Hold End, its moves arriving late as a host's do, still ends where it did", "[capsule]")
{
    // Free, and what the capsule moves reaches the parameters only every few blocks.
    auto rig = frozenNote();
    rig.values["size_1"] = 40.0f;
    rig.play (0.3, silence);
    const auto [begin, length] = windowOf (rig);
    rig.values["hold_end"] = 1.0f;
    rig.play (0.05, silence);
    std::vector<float> left (64), right (64);
    for (int i = 1; i <= 40; ++i)
    {
        rig.values["position_1"] = static_cast<float> (i) * 0.5f;
        rig.capsule->process (left.data(), right.data(), 64, settingsFrom (rig.values));
        if (i % 4 == 0)
            rig.capsule->takeMoves ([&rig] (const auto& p, float value) { rig.values[p.id] = value; });
    }
    rig.play (0.3, silence);
    const auto [begin2, length2] = windowOf (rig);
    CHECK (begin2 > begin + 0.1);
    CHECK (std::abs (begin2 + length2 - begin - length) < 0.005);
}

TEST_CASE ("Hold Music: stopped by the host, it says whether the host's Play plays it again or it waits for Play", "[capsule]")
{
    auto rig = fourBarsInTime();
    CHECK (beatsOf (rig)[9] == 0.0f);
    rig.hostPlaying = false;
    rig.play (0.2, silence);
    CHECK (beatsOf (rig)[9] == 1.0f);   // plays again with the host
    rig.hostPlaying = true;
    rig.play (0.2, silence);
    CHECK (beatsOf (rig)[9] == 0.0f);
    rig.press ("stop");
    rig.hostPlaying = false;
    rig.play (0.2, silence);
    CHECK (beatsOf (rig)[9] == 0.0f);   // stopped by hand

    Rig take { { { "sync", 1.0f }, { "balance", 100.0f }, { "rec", 0.0f }, { "play", 0.0f } } };
    take.hostPlaying = true;
    take.play (1.9, hitsFrom (2.0));
    take.values["rec"] = 1.0f;
    take.play (5.1, hitsFrom (2.0));
    take.hostPlaying = false;
    take.play (0.2, silence);
    CHECK (beatsOf (take)[9] == 2.0f);   // a take it ended: held
    take.values["play"] = 1.0f;
    take.play (0.2, silence);
    CHECK (beatsOf (take)[9] == 0.0f);
}

TEST_CASE ("Hold Music: the pictures are drawn as fast as ever with the window open, slowly with it closed, and at once as it opens", "[capsule]")
{
    // A steady tone, louder in steps, so every new picture differs from the last. The sound is the same all the while.
    const auto wave = [] (Rig& rig) {
        std::vector<float> shown;
        rig.capsule->live ([&] (const char* name, std::span<const float> list) {
            if (std::string (name) == "wave" || std::string (name) == "zoom")
                shown.insert (shown.end(), list.begin(), list.end());
        });
        return shown;
    };
    const Input rising = [] (double t) { return 0.05 * (1.0 + t) * std::sin (2.0 * std::numbers::pi * 220.0 * t); };
    Rig open, closed;
    open.capsule->pageOpen (true);
    auto same = true;
    const auto changes = [&] (Rig& rig, double seconds) {
        auto count = 0;
        auto last = wave (rig);
        for (int i = 0; i < static_cast<int> (seconds * 100.0); ++i)
        {
            rig.play (0.01, rising);
            const auto now = wave (rig);
            count += now != last ? 1 : 0;
            last = now;
        }
        return count;
    };
    CHECK (changes (open, 4.0) > 150);
    const auto slow = changes (closed, 4.0);
    CHECK (slow >= 2);
    CHECK (slow <= 5);
    for (int i = 0; i < 100; ++i)
        same = same && open.play (0.01, rising) == closed.play (0.01, rising);
    CHECK (same);

    // Opened: both pictures are now's within 40 ms, a frame of the page or so.
    closed.capsule->pageOpen (true);
    open.play (0.04, silence);
    closed.play (0.04, silence);
    const auto a = wave (open), b = wave (closed);
    REQUIRE (a.size() == b.size());
    auto furthest = 0.0f;
    for (std::size_t i = 0; i < a.size(); ++i)
        furthest = std::max (furthest, std::abs (a[i] - b[i]));
    CHECK (furthest < 0.05f);
}
