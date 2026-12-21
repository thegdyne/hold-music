#pragma once

#include "../../engine/DryDelay.h"
#include "../../library/rumination-lab/sound/Freeze.h"
#include "../../library/rumination-lab/sound/Glide.h"
#include "../../library/rumination-lab/sound/Input.h"
#include "../../library/rumination-lab/sound/Modulation.h"
#include "../../library/rumination-lab/sound/Rossler.h"
#include "../../params/Resets.h"
#include "Parameters.h"
#include "Zones.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <span>
#include <type_traits>
#include <utility>

// Hold Music: a 30 second buffer to put in front of anything. The standard input stage, then the buffer: live, it passes
// the input through, and Freeze loops a part of what was just played (rumination::Freeze at 30 s, stereo). A clock runs
// the freezes. Then three spectral zones (Zones.h), off by default, Mix with the input, Trim and a ceiling. Every knob and
// fader but Input, Drift, Tempo, Trim and Mix has an attenuverter, moved by one Rossler (Modulation.h). The page is
// ui/index.html, and the sketch it came from handoff/prototype.html.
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
inline constexpr std::array<const params::FloatParameter*, 3> bufferMod { &param::positionMod, &param::sizeMod, &param::pitchMod };
inline constexpr std::array<const params::FloatParameter*, 1> clock { &param::tempo };
inline constexpr std::array<const params::FloatParameter*, 7> zones { &param::splitLow, &param::splitHigh, &param::tilt, &param::threshold,
                                                                      &param::levelLow, &param::levelMid, &param::levelHigh };
inline constexpr std::array<const params::FloatParameter*, 7> zonesMod { &param::splitLowMod, &param::splitHighMod, &param::tiltMod,
                                                                         &param::thresholdMod, &param::levelLowMod, &param::levelMidMod,
                                                                         &param::levelHighMod };
inline constexpr std::array<const params::FloatParameter*, 2> output { &param::trim, &param::mix };
}
inline constexpr std::array resetButtons {
    params::Reset { &param::bufferReset, reset::buffer, false }, params::Reset { &param::bufferModReset, reset::bufferMod, true },
    params::Reset { &param::clockReset, reset::clock, false }, params::Reset { &param::zonesReset, reset::zones, false },
    params::Reset { &param::zonesModReset, reset::zonesMod, true }, params::Reset { &param::outputReset, reset::output, false }
};

// The modulated controls, in the page's phase order (its control list's order).
inline constexpr std::array modulated {
    rumination::Target { &param::position, &param::positionMod }, rumination::Target { &param::size, &param::sizeMod },
    rumination::Target { &param::pitch, &param::pitchMod }, rumination::Target { &param::splitLow, &param::splitLowMod },
    rumination::Target { &param::splitHigh, &param::splitHighMod }, rumination::Target { &param::tilt, &param::tiltMod },
    rumination::Target { &param::threshold, &param::thresholdMod }, rumination::Target { &param::levelLow, &param::levelLowMod },
    rumination::Target { &param::levelMid, &param::levelMidMod }, rumination::Target { &param::levelHigh, &param::levelHighMod }
};
enum Moved : std::size_t { atPosition, atSize, atPitch, atSplitLow, atSplitHigh, atTilt, atThreshold, atLevelLow, atLevelMid, atLevelHigh };
using Targets = rumination::Targets<modulated.size()>;
inline constexpr params::Resets<resetButtons.size()> resetTable { resetButtons };

struct Settings
{
    double inputDb = 0.0;
    bool inputMuted = false;
    bool freeze = false;
    Targets targets { modulated };   // the modulated controls as set, and their attenuverters
    double driftRate = 0.0;
    double tempo = 90.0;
    int division = 2, pattern = 1;
    bool host = false, pulse = false;
    int trigger = 1;   // Now, Clock, Hit, Clock+Hit
    double sensitivity = 0.5;
    bool snap = false, sizeSync = false, lock = false;
    bool zones = false;
    std::array<bool, 3> zoneFreeze {};   // what is asked for; the clock decides when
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
        s.inputDb = number (param::inputLevel);
        s.inputMuted = isOn (param::inputMute);
        s.freeze = isOn (param::freeze);
        s.targets.read (get);
        s.driftRate = number (param::driftRate);
        s.tempo = number (param::tempo);
        s.division = index (param::division);
        s.host = index (param::clockMode) == 1;
        s.pulse = isOn (param::pulse);
        s.pattern = index (param::pattern);
        s.trigger = index (param::trigger);
        s.sensitivity = part (param::sensitivity);
        s.snap = isOn (param::snap);
        s.sizeSync = isOn (param::sizeSync);
        s.lock = isOn (param::lock);
        s.zones = isOn (param::zones);
        s.zoneFreeze = { isOn (param::freezeLow), isOn (param::freezeMid), isOn (param::freezeHigh) };
        s.trimDb = number (param::trim);
        s.mix = part (param::mix);
        s.reset = resetTable.read (get);
        return s;
    }

    void prepare (double newRate, const Settings& settings)
    {
        rate = newRate;
        input.prepare (rate, settings.inputDb, settings.inputMuted);
        freeze.prepare (rate, 30.0, 2);
        // A host can prepare again while Freeze is on. With the same settings the loop is kept (Freeze.h); if it is gone,
        // Freeze waits to be pressed again rather than looping silence.
        freezeHeld = settings.freeze && ! freeze.isOn();
        frozen = freeze.isOn();
        zones.prepare (rate);
        bufferLate.prepare (Zones::size);
        inputLate.prepare (Zones::size);
        drift = {};
        targets = settings.targets;
        targets.move (rumination::planeOf (drift));
        quick = rumination::glideOver (0.02, rate);
        fadeIn = rumination::glideOver (0.015, rate);
        under.to = frozen ? 1.0 : 0.0;
        zonesIn.to = settings.zones ? 1.0 : 0.0;
        mixNow.to = settings.mix;
        trimNow.to = std::pow (10.0, settings.trimDb / 20.0);
        for (auto* glide : { &under, &zonesIn, &mixNow, &trimNow })
            glide->jump();
        resets.start (settings.reset);
        pulseHeld = pulseWas = heardHit = false;
        window = 0;
        since = 0;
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
        input.set (settings.inputDb, settings.inputMuted);
        targets = settings.targets;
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
        beatSeconds = 60.0 / std::max (bpm, 1.0);
        tickSeconds = perBeat / rate;

        auto peakLeft = 0.0f, peakRight = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            // The clock, and Trigger: what Freeze and the zone freezes wait for lands on the sample.
            untilBeat -= 1.0;
            auto go = settings.trigger == atOnce || (settings.trigger == onHit && heardHit);
            if (untilBeat <= 0.0)
            {
                untilBeat += perBeat;
                beat (settings);
                go = go || settings.trigger == onClock;
                if (settings.trigger == onClockHit)
                    window = static_cast<int> (0.06 * rate);
            }
            if (window > 0 && (heardHit || --window == 0))
            {
                go = true;
                window = 0;
            }
            heardHit = false;
            if (go)
                change (settings);
            if (--untilControl <= 0)
            {
                untilControl = rumination::tickSamples;
                control (settings);
            }

            const auto heard = input.tick ({ left[i], right[i] });
            const auto inLeft = static_cast<double> (heard.left), inRight = static_cast<double> (heard.right);
            const auto loop = freeze.tick ({ static_cast<float> (inLeft), static_cast<float> (inRight) });
            heardHit = freeze.takeHit();
            if (heardHit)
                put (shownClock[3], static_cast<double> (++hitsHeard));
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
        input.publish();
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
        const auto inPeaks = input.takePeaks();
        out ("in", std::span<const float> { inPeaks });
        const auto send = [&out] (const char* name, const auto& values) {
            std::array<float, std::tuple_size_v<std::remove_cvref_t<decltype (values)>>> now {};
            for (std::size_t i = 0; i < now.size(); ++i)
                now[i] = values[i].load (std::memory_order_relaxed);
            out (name, std::span<const float> { now });
        };
        send ("view", shownView);     // frozen, where the loop begins, how long it is and its playhead, 0 to 1
        send ("moved", shownMoved);   // where modulation has taken each modulated control, 0 to 1, in phase order
        send ("drift", shownDrift);   // the Rossler's x and y, -1 to 1
        send ("clock", shownClock);   // ticks so far, held by Pulse, BPM, hits heard so far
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

    // Leaves anything under 0.9 alone, and never reaches 1.
    static double ceiling (double value) noexcept
    {
        if (! rumination::isSane (value))
            return 0.0;
        const auto size = std::abs (value);
        return size <= 0.9 ? value : std::copysign (0.9 + 0.099 * std::tanh ((size - 0.9) / 0.099), value);
    }

    // A tick of the clock. Pulse lets the input through for its first number of ticks, then holds for its second.
    // Lock sends the loop back to its start each time it should begin again on the clock: its length in ticks, rounded.
    void beat (const Settings& s) noexcept
    {
        if (s.pulse)
        {
            const auto& pattern = patterns[static_cast<std::size_t> (s.pattern)];
            pulseHeld = ticks % (pattern[0] + pattern[1]) >= pattern[0];
        }
        ++ticks;
        put (shownClock[0], static_cast<double> (ticks));
        if (frozen)
        {
            ++since;
            const auto every = std::max (1L, std::lround (freeze.where().length / tickSeconds));
            if (s.lock && since % every == 0)
                freeze.restart();
        }
    }

    // What Trigger waited for has come: Freeze and the zone freezes take what is asked of them now.
    void change (const Settings& s) noexcept
    {
        const auto wanted = (s.freeze && ! freezeHeld) || pulseHeld;
        if (wanted && ! frozen)
            since = 0;
        frozen = wanted;
        zoneOn = s.zoneFreeze;
        control (s, false);
    }

    // Size kept to the beat: the nearest whole number of beats, halved or doubled (a 16th up to 32 beats), that fits.
    // Size at the top is still the whole buffer.
    double inBeats (double seconds) const noexcept
    {
        constexpr auto most = 30.0;
        if (seconds >= most - 0.01)
            return seconds;
        auto beats = std::clamp (std::exp2 (std::round (std::log2 (std::max (seconds, 0.001) / beatSeconds))), 0.25, 32.0);
        while (beats > 0.25 && beats * beatSeconds > most)
            beats /= 2.0;
        return beats * beatSeconds;
    }

    // Every tickSamples, and when Trigger lets a change through, so a freeze lands on it. Drift only moves on the first.
    void control (const Settings& s, bool moving = true) noexcept
    {
        // The standard modulation, counted in tickSamples from the start, so the host's buffer size doesn't change it.
        if (moving)
        {
            drift.advance (static_cast<double> (rumination::tickSamples) / rate, s.driftRate);
            targets.move (rumination::planeOf (drift));
        }
        const auto at = [this] (Moved which) { return targets.value (which); };
        const auto length = s.sizeSync ? inBeats (at (atSize)) : at (atSize);
        freeze.set ({ frozen, at (atPosition) / 100.0, length, std::round (at (atPitch)), s.snap, s.sensitivity, false }, {});
        under.to = frozen ? 1.0 : 0.0;
        Zones::Settings zoneSettings;
        zoneSettings.freeze = zoneOn;
        zoneSettings.low = static_cast<float> (at (atSplitLow));
        zoneSettings.high = static_cast<float> (at (atSplitHigh));
        zoneSettings.tilt = static_cast<float> (at (atTilt));
        zoneSettings.threshold = static_cast<float> (at (atThreshold));
        zoneSettings.levelDb = { static_cast<float> (at (atLevelLow)), static_cast<float> (at (atLevelMid)), static_cast<float> (at (atLevelHigh)) };
        zones.set (zoneSettings);

        put (shownView[0], freeze.isOn() ? 1.0 : 0.0);
        put (shownView[1], freeze.shownBegin());
        put (shownView[2], freeze.shownLength());
        put (shownView[3], freeze.shownHead());
        for (std::size_t k = 0; k < modulated.size(); ++k)
            put (shownMoved[k], targets.normalised (k));
        put (shownDrift[0], drift.outX());
        put (shownDrift[1], drift.outY());
        put (shownClock[1], pulseHeld && ! s.freeze ? 1.0 : 0.0);
        put (shownClock[2], s.host && hostTempo > 0.0 ? hostTempo : s.tempo);
        put (shownSplits[0], at (atSplitLow));
        put (shownSplits[1], at (atSplitHigh));
    }

    static void put (std::atomic<float>& shown, double value) noexcept { shown.store (static_cast<float> (value), std::memory_order_relaxed); }
    static void raise (std::atomic<float>& peak, float value) noexcept
    {
        auto now = peak.load (std::memory_order_relaxed);
        while (value > now && ! peak.compare_exchange_weak (now, value, std::memory_order_relaxed)) {}
    }

    static constexpr int atOnce = 0, onClock = 1, onHit = 2, onClockHit = 3;
    double rate = 48000.0, quick = 0.001, fadeIn = 0.001, hostTempo = 0.0, untilBeat = 0.0, beatSeconds = 0.5, tickSeconds = 0.5;
    rumination::Input input;
    rumination::Freeze freeze;
    Zones zones;
    rumination::Rossler drift;
    Targets targets { modulated };
    engine::DryDelay bufferLate, inputLate;
    rumination::Glide under, zonesIn, mixNow, trimNow;
    params::Resets<resetButtons.size()> resets { resetButtons };
    bool frozen = false, freezeHeld = false, pulseHeld = false, pulseWas = false, heardHit = false;
    int window = 0;
    long since = 0, hitsHeard = 0;
    std::array<bool, 3> zoneOn {};
    long ticks = 0;
    int untilControl = 0;

    Values<2> shownPeaks {}, shownDrift {}, shownSplits {};
    Values<modulated.size()> shownMoved {};
    Values<4> shownClock {};
    Values<4> shownView {};
};
}
