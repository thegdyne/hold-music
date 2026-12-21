#pragma once

#include "../../engine/DryDelay.h"
#include "../../library/rumination-lab/sound/Freeze.h"
#include "../../library/rumination-lab/sound/Glide.h"
#include "../../params/Resets.h"
#include "Parameters.h"
#include "Rossler.h"
#include "Zones.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <span>
#include <type_traits>
#include <utility>

// Hold Music: a 30 second buffer to put in front of anything. Live, it passes the input through. Freeze loops a part of
// what was just played (rumination::Freeze at 30 s, stereo), Drift moves the loop, and a clock runs the freezes. Then
// three spectral zones (Zones.h), off by default, Mix with the input, Trim and a ceiling. The page is ui/index.html, and
// the sketch it came from handoff/prototype.html.
namespace capsule
{
// The window's opening size, 0.8 of the page's panel (1240 x 900): the page scales itself to fit.
inline constexpr int editorWidth = 992;
inline constexpr int editorHeight = 720;

// The Reset buttons: the knobs each one moves, as in the page. Knobs go back to where they start, attenuverters to 0.
// Switches stay as they are.
namespace reset
{
inline constexpr std::array<const params::FloatParameter*, 4> buffer { &param::position, &param::size, &param::pitch, &param::driftRate };
inline constexpr std::array<const params::FloatParameter*, 2> bufferMod { &param::positionMod, &param::sizeMod };
inline constexpr std::array<const params::FloatParameter*, 1> clock { &param::tempo };
inline constexpr std::array<const params::FloatParameter*, 7> zones { &param::splitLow, &param::splitHigh, &param::tilt, &param::threshold,
                                                                      &param::levelLow, &param::levelMid, &param::levelHigh };
inline constexpr std::array<const params::FloatParameter*, 2> output { &param::trim, &param::mix };
}
inline constexpr std::array resetButtons {
    params::Reset { &param::bufferReset, reset::buffer, false }, params::Reset { &param::bufferModReset, reset::bufferMod, true },
    params::Reset { &param::clockReset, reset::clock, false }, params::Reset { &param::zonesReset, reset::zones, false },
    params::Reset { &param::outputReset, reset::output, false }
};
inline constexpr params::Resets<resetButtons.size()> resetTable { resetButtons };

struct Settings
{
    bool freeze = false;
    double position = 0.967, length = 1.0, semitones = 0.0;
    double positionMod = 0.0, sizeMod = 0.0, driftRate = 0.15;
    double tempo = 120.0;
    int division = 2, pattern = 1;
    bool host = false, pulse = false, quantise = true;
    bool zones = false;
    Zones::Settings zoneSettings;   // its freezes are what is asked for; the clock decides when
    double trimDb = 0.0, mix = 1.0;
    params::Resets<resetButtons.size()>::Pressed reset {};
};

class Capsule
{
public:
    // The zones' FFT. Reported always, with or without Zones, so the host never sees it change: with Zones off the
    // buffer and the input are held back by the same.
    static constexpr int latencySamples = Zones::size;
    // A frozen loop sounds on with nothing coming in. An hour, not infinity: release builds use fast maths, where
    // infinity isn't safe to pass on.
    static constexpr double tailSeconds = 3600.0;
    // What is frozen isn't saved, so a project that came back frozen would loop silence.
    static constexpr auto notSaved = params::withResets (std::array { param::freeze.id, param::pulse.id, param::freezeLow.id, param::freezeMid.id,
                                                                     param::freezeHigh.id, param::fine.id },
                                                         resetButtons);
    static constexpr const params::BoolParameter* midiFine = &param::fine;
    static constexpr std::array<double, 7> beatsPerDivision { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
    static constexpr std::array<std::array<int, 2>, 5> patterns { { { 1, 1 }, { 1, 3 }, { 2, 2 }, { 1, 7 }, { 4, 4 } } };

    template <typename Get>
    static Settings read (Get&& get) noexcept
    {
        const auto number = [&] (const auto& knob) { return static_cast<double> (get (knob)); };
        const auto part = [&] (const auto& knob) { return static_cast<double> (get (knob)) / 100.0; };
        const auto isOn = [&] (const auto& button) { return get (button) >= 0.5f; };
        const auto index = [&] (const auto& choice) { return std::clamp (static_cast<int> (std::lround (get (choice))), 0, choice.count - 1); };

        Settings s;
        s.freeze = isOn (param::freeze);
        s.position = part (param::position);
        s.length = number (param::size);
        s.semitones = std::round (number (param::pitch));
        s.positionMod = part (param::positionMod);
        s.sizeMod = part (param::sizeMod);
        s.driftRate = number (param::driftRate);
        s.tempo = number (param::tempo);
        s.division = index (param::division);
        s.host = index (param::clockMode) == 1;
        s.pulse = isOn (param::pulse);
        s.pattern = index (param::pattern);
        s.quantise = isOn (param::quantise);
        s.zones = isOn (param::zones);
        s.zoneSettings.freeze = { isOn (param::freezeLow), isOn (param::freezeMid), isOn (param::freezeHigh) };
        s.zoneSettings.low = get (param::splitLow);
        s.zoneSettings.high = get (param::splitHigh);
        s.zoneSettings.tilt = get (param::tilt);
        s.zoneSettings.threshold = get (param::threshold);
        s.zoneSettings.levelDb = { get (param::levelLow), get (param::levelMid), get (param::levelHigh) };
        s.trimDb = number (param::trim);
        s.mix = part (param::mix);
        s.reset = resetTable.read (get);
        return s;
    }

    void prepare (double newRate, const Settings& settings)
    {
        rate = newRate;
        freeze.prepare (rate, 30.0, 2);
        // A host can prepare again while Freeze is on. With the same settings the loop is kept (Freeze.h); if it is gone,
        // Freeze waits to be pressed again rather than looping silence.
        freezeHeld = settings.freeze && ! freeze.isOn();
        frozen = freeze.isOn();
        zones.prepare (rate);
        bufferLate.prepare (Zones::size);
        inputLate.prepare (Zones::size);
        drift.start();
        quick = glideOver (0.02, rate);
        fadeIn = glideOver (0.015, rate);
        under.to = frozen ? 1.0 : 0.0;
        zonesIn.to = settings.zones ? 1.0 : 0.0;
        mixNow.to = settings.mix;
        trimNow.to = std::pow (10.0, settings.trimDb / 20.0);
        for (auto* glide : { &under, &zonesIn, &mixNow, &trimNow })
            glide->jump();
        resets.start (settings.reset);
        pulseHeld = pulseWas = false;
        ticks = 0;
        untilBeat = 0.0;
        untilControl = 0;
        zoneOn = {};
    }

    void setTempo (double bpm) noexcept { hostTempo = bpm; }

    // In place, stereo. The Resets are read once a block, so a MIDI tap shorter than the host's buffer can be missed. A
    // press of a button is always longer.
    void process (float* left, float* right, int samples, const Settings& settings) noexcept
    {
        resets.take (settings.reset);
        if (settings.pulse && ! pulseWas)
            ticks = 0;
        if (! settings.pulse)
            pulseHeld = false;
        pulseWas = settings.pulse;
        freezeHeld = freezeHeld && settings.freeze;
        zonesIn.to = settings.zones ? 1.0 : 0.0;
        mixNow.to = settings.mix;
        trimNow.to = std::pow (10.0, settings.trimDb / 20.0);
        const auto bpm = settings.host && hostTempo > 0.0 ? hostTempo : settings.tempo;
        const auto perBeat = std::max (static_cast<double> (rumination::tickSamples),
                                       rate * 60.0 / std::max (bpm, 1.0) * beatsPerDivision[static_cast<std::size_t> (settings.division)]);
        untilBeat = std::min (untilBeat, perBeat);

        auto peakLeft = 0.0f, peakRight = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            // The clock: Pulse and Quantise land on the sample.
            untilBeat -= 1.0;
            if (untilBeat <= 0.0)
            {
                untilBeat += perBeat;
                beat (settings);
            }
            if (--untilControl <= 0)
            {
                untilControl = rumination::tickSamples;
                control (settings);
            }

            const auto inLeft = safe (left[i]), inRight = safe (right[i]);
            const auto loop = freeze.tick ({ static_cast<float> (inLeft), static_cast<float> (inRight) });
            const auto gone = 1.0 - under.tick (fadeIn);
            const rumination::Frame held { static_cast<float> (inLeft * gone + static_cast<double> (loop.left)),
                                           static_cast<float> (inRight * gone + static_cast<double> (loop.right)) };
            const auto zoned = zones.tick (held);
            const auto late = bufferLate.tick (held.left, held.right);
            const auto dry = inputLate.tick (static_cast<float> (inLeft), static_cast<float> (inRight));
            const auto z = zonesIn.tick (quick), m = mixNow.tick (quick), t = trimNow.tick (quick);
            const auto out = [&] (float buffer, float spectral, float input) {
                const auto heldOut = static_cast<double> (buffer) + static_cast<double> (spectral - buffer) * z;
                return static_cast<float> (ceiling ((static_cast<double> (input) + (heldOut - static_cast<double> (input)) * m) * t));
            };
            left[i] = out (late.first, zoned.left, dry.first);
            right[i] = out (late.second, zoned.right, dry.second);
            peakLeft = std::max (peakLeft, std::abs (left[i]));
            peakRight = std::max (peakRight, std::abs (right[i]));
        }
        raise (shownPeaks[0], peakLeft);
        raise (shownPeaks[1], peakRight);
    }

    // The knobs a Reset moves. The plugin sets them.
    template <typename Out>
    void takeMoves (Out&& out) noexcept
    {
        resets.moves (out);
    }

    // For the page, from the message thread.
    template <typename Out>
    void live (Out&& out)
    {
        const std::array peaks { shownPeaks[0].exchange (0.0f, std::memory_order_relaxed), shownPeaks[1].exchange (0.0f, std::memory_order_relaxed) };
        out ("out", std::span<const float> { peaks });
        const auto send = [&out] (const char* name, const auto& values) {
            std::array<float, std::tuple_size_v<std::remove_cvref_t<decltype (values)>>> now {};
            for (std::size_t i = 0; i < now.size(); ++i)
                now[i] = values[i].load (std::memory_order_relaxed);
            out (name, std::span<const float> { now });
        };
        send ("view", shownView);     // frozen, where the loop begins, how long it is and its playhead, 0 to 1
        send ("loop", shownLoop);     // where Drift has taken Position (0 to 1) and Size (seconds)
        send ("drift", shownDrift);   // the Rossler's x and y, -1 to 1
        send ("clock", shownClock);   // ticks so far, held by Pulse, BPM
        std::array<float, rumination::Freeze::columns> wave {};
        freeze.wave (wave, shownView[0].load (std::memory_order_relaxed) > 0.5f);
        out ("wave", std::span<const float> { wave });
        std::array<float, Zones::shownBins> spectrum {};
        zones.show (spectrum);
        out ("spec", std::span<const float> { spectrum });
        const std::array zoneView { zones.isHeld (0) ? 1.0f : 0.0f, zones.isHeld (1) ? 1.0f : 0.0f, zones.isHeld (2) ? 1.0f : 0.0f,
                                    zones.across (shownSplits[0].load (std::memory_order_relaxed)), zones.across (shownSplits[1].load (std::memory_order_relaxed)) };
        out ("zones", std::span<const float> { zoneView });   // held Low, Mid, High, then where the splits sit, 0 to 1
    }

private:
    template <std::size_t count>
    using Values = std::array<std::atomic<float>, count>;

    static double safe (float sample) noexcept
    {
        const auto value = static_cast<double> (sample);
        return rumination::isSane (value) ? std::clamp (value, -100.0, 100.0) : 0.0;
    }

    // Leaves anything under 0.9 alone, and never reaches 1.
    static double ceiling (double value) noexcept
    {
        if (! rumination::isSane (value))
            return 0.0;
        const auto size = std::abs (value);
        return size <= 0.9 ? value : std::copysign (0.9 + 0.1 * std::tanh ((size - 0.9) / 0.1), value);
    }

    // A tick of the clock. Pulse lets the input through for its first number of ticks, then holds for its second.
    // Quantise makes Freeze and the zone freezes wait for one.
    void beat (const Settings& s) noexcept
    {
        if (s.pulse)
        {
            const auto& pattern = patterns[static_cast<std::size_t> (s.pattern)];
            pulseHeld = ticks % (pattern[0] + pattern[1]) >= pattern[0];
        }
        ++ticks;
        put (shownClock[0], static_cast<double> (ticks));
        if (s.quantise || s.pulse)
        {
            frozen = (s.freeze && ! freezeHeld) || pulseHeld;
            if (s.quantise)
                zoneOn = s.zoneSettings.freeze;
            control (s, false);
        }
    }

    // Every tickSamples, and on a tick of the clock, so a freeze lands on it. Drift only moves on the first.
    void control (const Settings& s, bool moving = true) noexcept
    {
        if (! s.quantise)
        {
            frozen = (s.freeze && ! freezeHeld) || pulseHeld;
            zoneOn = s.zoneSettings.freeze;
        }
        if (moving)
            drift.advance (static_cast<double> (rumination::tickSamples) / rate, s.driftRate);
        const auto bend = [] (double amount) { return amount * std::abs (amount); };
        freeze.set ({ frozen, s.position, s.length, s.semitones },
                    { drift.outX() * bend (s.positionMod) * 0.5, drift.outY() * bend (s.sizeMod) * 2.0, 0.0 });
        under.to = frozen ? 1.0 : 0.0;
        auto zoneSettings = s.zoneSettings;
        zoneSettings.freeze = zoneOn;
        zones.set (zoneSettings);

        const auto& now = freeze.where();
        put (shownView[0], freeze.isOn() ? 1.0 : 0.0);
        put (shownView[1], freeze.shownBegin());
        put (shownView[2], freeze.shownLength());
        put (shownView[3], freeze.shownHead());
        put (shownLoop[0], now.position);
        put (shownLoop[1], now.length);
        put (shownDrift[0], drift.outX());
        put (shownDrift[1], drift.outY());
        put (shownClock[1], pulseHeld && ! s.freeze ? 1.0 : 0.0);
        put (shownClock[2], s.host && hostTempo > 0.0 ? hostTempo : s.tempo);
        put (shownSplits[0], static_cast<double> (s.zoneSettings.low));
        put (shownSplits[1], static_cast<double> (s.zoneSettings.high));
    }

    static void put (std::atomic<float>& shown, double value) noexcept { shown.store (static_cast<float> (value), std::memory_order_relaxed); }
    static void raise (std::atomic<float>& peak, float value) noexcept
    {
        auto now = peak.load (std::memory_order_relaxed);
        while (value > now && ! peak.compare_exchange_weak (now, value, std::memory_order_relaxed)) {}
    }

    double rate = 48000.0, quick = 0.001, fadeIn = 0.001, hostTempo = 0.0, untilBeat = 0.0;
    rumination::Freeze freeze;
    Zones zones;
    Rossler drift;
    engine::DryDelay bufferLate, inputLate;
    rumination::Glide under, zonesIn, mixNow, trimNow;
    params::Resets<resetButtons.size()> resets { resetButtons };
    bool frozen = false, freezeHeld = false, pulseHeld = false, pulseWas = false;
    std::array<bool, 3> zoneOn {};
    long ticks = 0;
    int untilControl = 0;

    Values<2> shownPeaks {}, shownLoop {}, shownDrift {}, shownSplits {};
    Values<3> shownClock {};
    Values<4> shownView {};
};
}
