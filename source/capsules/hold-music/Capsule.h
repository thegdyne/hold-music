#pragma once

#include "../../library/rumination-lab/sound/Buffer.h"
#include "../../library/rumination-lab/sound/Glide.h"
#include "../../library/rumination-lab/sound/Input.h"
#include "../../library/rumination-lab/sound/Modulation.h"
#include "../../library/rumination-lab/sound/Rossler.h"
#include "../../library/rumination-lab/sound/Window.h"
#include "../../params/Resets.h"
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <tuple>
#include <type_traits>
#include <vector>

// Hold Music: a buffer to put in front of anything. The standard input stage, then one buffer always recording up to
// 10 minutes (rumination::Buffer, stereo), and three windows into it played in grains (rumination::Window), so each
// window's Speed is apart from its Pitch. Each window has a level and a pan, then Balance with the input (both at full
// in the middle) and a ceiling. Every window knob and Level has an attenuverter, moved by one Rossler at Rate
// (Modulation.h). Frozen, the buffer is saved with the project and comes back frozen (saveData, loadData). The page is
// ui/index.html, and the sketch it came from handoff/prototype.html (v25).
namespace capsule
{
// The window's opening size, 0.8 of the page's panel (1560 x 1180): the page scales itself to fit.
inline constexpr int editorWidth = 1248;
inline constexpr int editorHeight = 944;

inline constexpr double bufferSeconds = 600.0;

// The Reset buttons: the knobs each one moves, as in the page. Knobs go back to where they start, attenuverters to 0.
// Switches stay as they are.
namespace reset
{
inline constexpr std::array<const params::FloatParameter*, 7> window1 { &param::position1, &param::size1, &param::pitch1, &param::speed1,
                                                                        &param::grain1, &param::pan1, &param::level1 };
inline constexpr std::array<const params::FloatParameter*, 7> window2 { &param::position2, &param::size2, &param::pitch2, &param::speed2,
                                                                        &param::grain2, &param::pan2, &param::level2 };
inline constexpr std::array<const params::FloatParameter*, 7> window3 { &param::position3, &param::size3, &param::pitch3, &param::speed3,
                                                                        &param::grain3, &param::pan3, &param::level3 };
inline constexpr std::array<const params::FloatParameter*, 7> window1Mod { &param::position1Mod, &param::size1Mod, &param::pitch1Mod,
                                                                           &param::speed1Mod, &param::grain1Mod, &param::pan1Mod, &param::level1Mod };
inline constexpr std::array<const params::FloatParameter*, 7> window2Mod { &param::position2Mod, &param::size2Mod, &param::pitch2Mod,
                                                                           &param::speed2Mod, &param::grain2Mod, &param::pan2Mod, &param::level2Mod };
inline constexpr std::array<const params::FloatParameter*, 7> window3Mod { &param::position3Mod, &param::size3Mod, &param::pitch3Mod,
                                                                           &param::speed3Mod, &param::grain3Mod, &param::pan3Mod, &param::level3Mod };
inline constexpr std::array<const params::FloatParameter*, 1> mix { &param::balance };
}
inline constexpr std::array resetButtons {
    params::Reset { &param::w1Reset, reset::window1, false }, params::Reset { &param::w1ModReset, reset::window1Mod, true },
    params::Reset { &param::w2Reset, reset::window2, false }, params::Reset { &param::w2ModReset, reset::window2Mod, true },
    params::Reset { &param::w3Reset, reset::window3, false }, params::Reset { &param::w3ModReset, reset::window3Mod, true },
    params::Reset { &param::mixReset, reset::mix, false }
};
inline constexpr params::Resets<resetButtons.size()> resetTable { resetButtons };

// The modulated controls, in the page's phase order (its control list's order): each window's Position, Size, Pitch,
// Speed, Grain, Pan and Level.
inline constexpr std::array modulated {
    rumination::Target { &param::position1, &param::position1Mod }, rumination::Target { &param::size1, &param::size1Mod },
    rumination::Target { &param::pitch1, &param::pitch1Mod }, rumination::Target { &param::speed1, &param::speed1Mod },
    rumination::Target { &param::grain1, &param::grain1Mod }, rumination::Target { &param::pan1, &param::pan1Mod },
    rumination::Target { &param::level1, &param::level1Mod },
    rumination::Target { &param::position2, &param::position2Mod }, rumination::Target { &param::size2, &param::size2Mod },
    rumination::Target { &param::pitch2, &param::pitch2Mod }, rumination::Target { &param::speed2, &param::speed2Mod },
    rumination::Target { &param::grain2, &param::grain2Mod }, rumination::Target { &param::pan2, &param::pan2Mod },
    rumination::Target { &param::level2, &param::level2Mod },
    rumination::Target { &param::position3, &param::position3Mod }, rumination::Target { &param::size3, &param::size3Mod },
    rumination::Target { &param::pitch3, &param::pitch3Mod }, rumination::Target { &param::speed3, &param::speed3Mod },
    rumination::Target { &param::grain3, &param::grain3Mod }, rumination::Target { &param::pan3, &param::pan3Mod },
    rumination::Target { &param::level3, &param::level3Mod }
};
// Where window w's controls are in that list: first + w * perWindow.
enum Moved : std::size_t { atPosition, atSize, atPitch, atSpeed, atGrain, atPan, atLevel, perWindow };
using Targets = rumination::Targets<modulated.size()>;
inline constexpr std::size_t windows = 3;

struct WindowSettings
{
    bool on = true, play = true, rev = false;
    int engine = 0;
};

struct Settings
{
    double inputDb = 0.0;
    bool inputMuted = false;
    bool freeze = false, clear = false, play = true;
    std::array<WindowSettings, windows> window {};
    Targets targets { modulated };   // the modulated controls as set, and their attenuverters
    double rate = 0.15, balance = 0.5;
    int focus = 0, edge = 0;
    params::Resets<resetButtons.size()>::Pressed reset {};
};

class Capsule
{
public:
    // A frozen buffer sounds on with nothing coming in. An hour, not infinity: release builds use fast maths, where
    // infinity isn't safe to pass on.
    static constexpr double tailSeconds = 3600.0;
    // Freeze, Play, On, Rev and Engine are kept: a project saved frozen opens frozen and playing, with its audio
    // (saveData). Clear, Hold End, FINE, the page's close-up choices and the Resets aren't.
    static constexpr auto notSaved = params::withResets (std::array { param::clear.id, param::holdEnd.id, param::fine.id, param::focus.id,
                                                                     param::edge.id },
                                                         resetButtons);
    static constexpr const params::BoolParameter* midiFine = &param::fine;

    template <typename Get>
    static Settings read (Get&& get) noexcept
    {
        const auto isOn = [&] (const auto& button) { return get (button) >= 0.5f; };
        const auto index = [&] (const auto& choice) { return std::clamp (static_cast<int> (std::lround (get (choice))), 0, choice.count - 1); };

        Settings s;
        s.inputDb = static_cast<double> (get (param::inputLevel));
        s.inputMuted = isOn (param::inputMute);
        s.freeze = isOn (param::freeze);
        s.clear = isOn (param::clear);
        s.play = isOn (param::play);
        s.window[0] = { isOn (param::on1), isOn (param::play1), isOn (param::rev1), index (param::engine1) };
        s.window[1] = { isOn (param::on2), isOn (param::play2), isOn (param::rev2), index (param::engine2) };
        s.window[2] = { isOn (param::on3), isOn (param::play3), isOn (param::rev3), index (param::engine3) };
        s.targets.read (get);
        s.rate = static_cast<double> (get (param::rate));
        s.balance = static_cast<double> (get (param::balance)) / 100.0;
        s.focus = index (param::focus);
        s.edge = index (param::edge);
        s.reset = resetTable.read (get);
        return s;
    }

    void prepare (double newRate, const Settings& settings)
    {
        // Prepared again at another rate while frozen: what is frozen is kept, converted (Buffer::restore).
        rumination::Buffer::Saved keep;
        const auto keeping = prepared && std::abs (newRate - rate) > 0.5 && buffer->saved (keep);
        rate = newRate;
        input.prepare (rate, settings.inputDb, settings.inputMuted);
        buffer->prepare (rate, bufferSeconds, 2);
        if (keeping)
            buffer->restore (keep);
        if (! pending.samples.empty())
        {
            buffer->restore (pending);
            pending = {};
        }
        for (std::size_t w = 0; w < windows; ++w)
            heads[w].prepare (rate, static_cast<std::uint32_t> (w + 1));
        drift = {};
        targets = settings.targets;
        targets.move (rumination::planeOf (drift));
        glide = rumination::glideOver (0.02, rate);
        liveGain = std::min (1.0, 2.0 * (1.0 - settings.balance));
        loopGain = std::min (1.0, 2.0 * settings.balance);
        gains = {};
        pans = {};
        resets.start (settings.reset);
        clearWas = settings.clear;
        untilControl = 0;
        untilPicture = 0;
        prepared = true;
    }

    // In place, stereo. The Resets and Clear are read once a block, so a MIDI tap shorter than the host's buffer can be
    // missed. A press of a button is always longer.
    void process (float* left, float* right, int samples, const Settings& settings) noexcept
    {
        resets.take (settings.reset);
        input.set (settings.inputDb, settings.inputMuted);
        targets = settings.targets;
        if (settings.clear && ! clearWas)
        {
            buffer->clear();
            letGoOfFreeze = true;
        }
        clearWas = settings.clear;
        if (dropFreeze)
        {
            letGoOfFreeze = true;
            dropFreeze = false;
        }
        buffer->set (settings.freeze);
        const auto liveTo = std::min (1.0, 2.0 * (1.0 - settings.balance)), loopTo = std::min (1.0, 2.0 * settings.balance);

        auto peakLeft = 0.0f, peakRight = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            if (--untilControl <= 0)
            {
                untilControl = rumination::tickSamples;
                control (settings);
            }
            const auto heard = input.tick ({ left[i], right[i] });
            buffer->record (heard);
            liveGain += (liveTo - liveGain) * glide;
            loopGain += (loopTo - loopGain) * glide;
            auto sumLeft = 0.0, sumRight = 0.0;
            for (std::size_t w = 0; w < windows; ++w)
            {
                gains[w] += (gainTo[w] - gains[w]) * glide;
                pans[w] += (panTo[w] - pans[w]) * glide;
                const auto out = heads[w].tick (*buffer);
                // Pan: equal power, both sides at full in the middle, never louder than full to one side.
                const auto angle = (pans[w] + 1.0) * 0.7853981633974483;
                sumLeft += static_cast<double> (out.left) * gains[w] * std::min (1.0, 1.4142135623730951 * std::cos (angle));
                sumRight += static_cast<double> (out.right) * gains[w] * std::min (1.0, 1.4142135623730951 * std::sin (angle));
            }
            left[i] = static_cast<float> (ceiling (static_cast<double> (heard.left) * liveGain + sumLeft * loopGain));
            right[i] = static_cast<float> (ceiling (static_cast<double> (heard.right) * liveGain + sumRight * loopGain));
            peakLeft = std::max (peakLeft, std::abs (left[i]));
            peakRight = std::max (peakRight, std::abs (right[i]));
        }
        raise (shownPeaks[0], peakLeft);
        raise (shownPeaks[1], peakRight);
        input.publish();

        // The pictures, about 30 times a second, the whole and the close-up in turn so no one block reads both.
        untilPicture -= samples;
        if (untilPicture <= 0)
        {
            untilPicture += static_cast<int> (rate / 60.0);
            picture (settings, wholeNext);
            wholeNext = ! wholeNext;
        }
    }

    // The knobs a Reset moves, and Freeze let go of after Clear (or when a project came back frozen with nothing).
    template <typename Out>
    void takeMoves (Out&& out) noexcept
    {
        resets.moves (out);
        if (letGoOfFreeze)
        {
            letGoOfFreeze = false;
            out (param::freeze, 0.0f);
        }
    }

    // For the page, from the message thread. Places are seconds ago (from the newest place in the buffer), so they
    // come to the page to a tenth of a millisecond.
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
        send ("moved", shownMoved);       // where modulation has taken each modulated control, 0 to 1, in phase order
        send ("view", shownView);         // frozen, recorded s, whole from and to (s ago), close-up from and to (s ago),
                                          // focus, edge, Rossler x and y, saved MB, stopped
        send ("windows", shownWindows);   // per window: begin (s ago), length (s), head (s ago), heard, speed, engine
        send ("wave", shownWave);
        send ("zoom", shownZoom);
    }

    // What is frozen, to keep with the project: nothing if it isn't frozen. "HMB1", the rate, channels and frames,
    // then the samples (16-bit, interleaved, oldest first).
    void saveData (std::vector<std::uint8_t>& out) const
    {
        rumination::Buffer::Saved saved;
        if (! buffer->saved (saved))
            return;
        const auto frames = static_cast<std::uint64_t> (saved.samples.size() / static_cast<std::size_t> (saved.channels));
        out.resize (headerBytes + saved.samples.size() * sizeof (std::int16_t));
        auto* at = out.data();
        std::memcpy (at, dataTag, 4);
        std::memcpy (at + 4, &saved.rate, sizeof (double));
        const auto channels = static_cast<std::int32_t> (saved.channels);
        std::memcpy (at + 12, &channels, sizeof (channels));
        std::memcpy (at + 16, &frames, sizeof (frames));
        std::memcpy (at + headerBytes, saved.samples.data(), saved.samples.size() * sizeof (std::int16_t));
    }

    // A project's frozen audio, back: put in the buffer frozen, now or when the host prepares (the rate may not be
    // known yet). A project saved frozen with no audio lets go of Freeze rather than looping silence.
    void loadData (std::span<const std::uint8_t> in)
    {
        rumination::Buffer::Saved saved;
        if (in.size() >= headerBytes && std::memcmp (in.data(), dataTag, 4) == 0)
        {
            std::int32_t channels = 0;
            std::uint64_t frames = 0;
            std::memcpy (&saved.rate, in.data() + 4, sizeof (double));
            std::memcpy (&channels, in.data() + 12, sizeof (channels));
            std::memcpy (&frames, in.data() + 16, sizeof (frames));
            const auto count = static_cast<std::size_t> (frames) * static_cast<std::size_t> (std::clamp (channels, 1, 2));
            if ((channels == 1 || channels == 2) && saved.rate > 1000.0 && in.size() - headerBytes >= count * sizeof (std::int16_t))
            {
                saved.channels = channels;
                saved.samples.resize (count);
                std::memcpy (saved.samples.data(), in.data() + headerBytes, count * sizeof (std::int16_t));
            }
        }
        if (saved.samples.empty())
        {
            dropFreeze = true;
            return;
        }
        if (prepared)
            buffer->restore (saved);
        else
            pending = std::move (saved);
    }

private:
    template <std::size_t count>
    using Values = std::array<std::atomic<float>, count>;

    static constexpr const char* dataTag = "HMB1";
    static constexpr std::size_t headerBytes = 24;
    static constexpr std::size_t columns = 800, perShown = 6;

    // Leaves anything under 0.9 alone, and never reaches 1.
    static double ceiling (double value) noexcept
    {
        if (! rumination::isSane (value))
            return 0.0;
        const auto size = std::abs (value);
        return size <= 0.9 ? value : std::copysign (0.9 + 0.099 * std::tanh ((size - 0.9) / 0.099), value);
    }

    // Every tickSamples: the modulation, counted from the start so the host's buffer size doesn't change it, and the
    // windows' settings.
    void control (const Settings& s) noexcept
    {
        drift.advance (static_cast<double> (rumination::tickSamples) / rate, s.rate);
        targets.move (rumination::planeOf (drift));
        for (std::size_t w = 0; w < windows; ++w)
        {
            const auto at = [&] (Moved which) { return targets.value (w * perWindow + which); };
            const auto& ws = s.window[w];
            rumination::Window::Settings settings;
            settings.position = at (atPosition) / 100.0;
            settings.size = at (atSize) / 100.0;
            settings.semitones = std::round (at (atPitch));
            settings.speed = at (atSpeed) * (ws.rev ? -1.0 : 1.0);
            settings.grain = at (atGrain);
            settings.playing = s.play && ws.play;
            settings.engine = ws.engine;
            heads[w].set (settings, *buffer);
            gainTo[w] = ws.on ? std::clamp (at (atLevel) / 100.0, 0.0, 1.0) : 0.0;
            panTo[w] = std::clamp (at (atPan), -1.0, 1.0);
            const auto heard = ws.on && settings.playing && gainTo[w] > 0.00001;
            const auto whole = static_cast<double> (bufferSeconds);
            put (shownWindows[w * perShown + 0], (1.0 - heads[w].shownBegin (*buffer)) * whole);
            put (shownWindows[w * perShown + 1], heads[w].shownLength (*buffer) * whole);
            put (shownWindows[w * perShown + 2], (1.0 - heads[w].shownHead (*buffer)) * whole);
            put (shownWindows[w * perShown + 3], heard ? 1.0 : 0.0);
            put (shownWindows[w * perShown + 4], settings.speed);
            put (shownWindows[w * perShown + 5], static_cast<double> (ws.engine));
        }
        for (std::size_t k = 0; k < modulated.size(); ++k)
            put (shownMoved[k], targets.normalised (k));
        put (shownView[0], buffer->isOn() ? 1.0 : 0.0);
        put (shownView[1], buffer->recordedSeconds());
        put (shownView[6], static_cast<double> (s.focus));
        put (shownView[7], static_cast<double> (s.edge));
        put (shownView[8], drift.outX());
        put (shownView[9], drift.outY());
        put (shownView[10], buffer->isOn() ? buffer->recordedSeconds() * rate * 4.0 / 1e6 * 0.55 : 0.0);   // about, compressed
        put (shownView[11], buffer->isOn() && ! s.play ? 1.0 : 0.0);
    }

    // The whole recording, or a close-up of the focused window: a quarter of its length either side, or with FINE held
    // (Edge) up to a second either side of its start or end.
    void picture (const Settings& s, bool whole) noexcept
    {
        const auto length = static_cast<double> (buffer->length());
        const auto recorded = std::max (1.0, buffer->recordedSeconds());
        if (whole)
        {
            const auto from = std::max (0.0, 1.0 - recorded / bufferSeconds);
            std::array<float, columns> peaks {};
            buffer->peaks (peaks, from, 1.0);
            for (std::size_t i = 0; i < columns; ++i)
                put (shownWave[i], static_cast<double> (peaks[i]));
            put (shownView[2], (1.0 - from) * bufferSeconds);
            put (shownView[3], 0.0);
            return;
        }
        const auto& head = heads[static_cast<std::size_t> (std::clamp (s.focus, 0, 2))];
        const auto begin = head.shownBegin (*buffer), size = head.shownLength (*buffer);
        auto from = begin - 0.25 * size, to = begin + 1.25 * size;
        if (s.edge > 0)
        {
            const auto at = s.edge == 1 ? begin : begin + size, reach = std::clamp (0.5 * size, 0.1 * rate / length, rate / length);
            from = at - reach;
            to = at + reach;
        }
        from = std::clamp (from, 0.0, 1.0);
        to = std::clamp (to, from, 1.0);
        std::array<float, columns> peaks {};
        buffer->peaks (peaks, from, to);
        for (std::size_t i = 0; i < columns; ++i)
            put (shownZoom[i], static_cast<double> (peaks[i]));
        put (shownView[4], (1.0 - from) * bufferSeconds);
        put (shownView[5], (1.0 - to) * bufferSeconds);
    }

    static void put (std::atomic<float>& shown, double value) noexcept { shown.store (static_cast<float> (value), std::memory_order_relaxed); }
    static void raise (std::atomic<float>& peak, float value) noexcept
    {
        auto now = peak.load (std::memory_order_relaxed);
        while (value > now && ! peak.compare_exchange_weak (now, value, std::memory_order_relaxed)) {}
    }

    double rate = 48000.0, glide = 0.001, liveGain = 1.0, loopGain = 1.0;
    rumination::Input input;
    // Large (two copies of 10 minutes), so on the heap.
    std::unique_ptr<rumination::Buffer> buffer = std::make_unique<rumination::Buffer>();
    rumination::Buffer::Saved pending;
    std::array<rumination::Window, windows> heads {};
    std::array<double, windows> gainTo {}, gains {}, panTo {}, pans {};
    rumination::Rossler drift;
    Targets targets { modulated };
    params::Resets<resetButtons.size()> resets { resetButtons };
    bool prepared = false, clearWas = false, wholeNext = true;
    std::atomic<bool> letGoOfFreeze { false }, dropFreeze { false };
    int untilControl = 0, untilPicture = 0;

    Values<2> shownPeaks {};
    Values<modulated.size()> shownMoved {};
    Values<12> shownView {};
    Values<windows * perShown> shownWindows {};
    Values<columns> shownWave {}, shownZoom {};
};
}
