#pragma once

#include "../../engine/HostTime.h"
#include "../../library/rumination-lab/sound/Deck.h"
#include "../../library/rumination-lab/sound/Glide.h"
#include "../../library/rumination-lab/sound/Input.h"
#include "../../library/rumination-lab/sound/Modulation.h"
#include "../../library/rumination-lab/sound/Rossler.h"
#include "../../library/rumination-lab/sound/Seed.h"
#include "../../params/Resets.h"
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <memory>
#include <span>
#include <tuple>
#include <type_traits>
#include <vector>

// Hold Music: a buffer to put in front of anything. The standard input stage, then the library's slice deck
// (rumination::Deck): one buffer always recording up to 10 minutes, worked like a tape deck, one window into it played
// in grains (Speed apart from Pitch) and cut into slices, each with its own settings and Vary, the window's and the
// slices' sends into a Space, Balance with the input and a ceiling. SYNC keeps it in time with the host (the library's
// Clock.h, Timeline.h and Phase.h); off, it is free. The
// window's knobs and Level, the Space's and Balance have an attenuverter, moved by one Rossler at Rate. Frozen, the
// buffer is saved with the project and comes back frozen (saveData, loadData). The behaviour is the library README's
// "The slice deck"; the page is ui/index.html, the sketch it came from handoff/prototype.html (v42).
//
// The buffer never stops recording. Rec marks the loop: from the first hit after it is pressed to when it is let go of
// (Deck.h), and the capsule moves Position and Size there.
//
// The capsule does the transport, the count keys and the Grain presets itself, so they work from a controller with the
// window closed: Rec, Play and Rev one at a time, Stop stopping them, Rec let go playing, Eject recording again; a count
// key cutting the window (or, pressed again, not) with every slice plain. Picking slices and setting their knobs is the
// page's: it writes each slice's settings (lock_<k>_<what>), which the capsule reads.
namespace capsule
{
// The window's opening size: half the page's panel (1580 by 1669), which scales itself to fit (Lab.fit).
inline constexpr int editorWidth = 790;
inline constexpr int editorHeight = 835;

inline constexpr double bufferSeconds = 600.0;

// The debug log (writeDebug): off in every build that ships. Set true to build one that writes
// ~/Desktop/hold-music-debug.csv while that file exists.
inline constexpr bool debugLog = false;
inline constexpr int slots = rumination::Deck::slots;

// The Reset buttons: the knobs each one moves, as on the page. Knobs go back to where they start, attenuverters to 0.
namespace reset
{
inline constexpr std::array<const params::FloatParameter*, 9> window { &param::position1, &param::size1, &param::pitch1, &param::speed1,
                                                                       &param::grain1, &param::pan1, &param::send1, &param::gain1,
                                                                       &param::level1 };
inline constexpr std::array<const params::FloatParameter*, 9> windowMod { &param::position1Mod, &param::size1Mod, &param::pitch1Mod,
                                                                          &param::speed1Mod, &param::grain1Mod, &param::pan1Mod,
                                                                          &param::send1Mod, &param::gain1Mod, &param::level1Mod };
inline constexpr std::array<const params::FloatParameter*, 4> space { &param::spaceSize, &param::spaceDecay, &param::spaceTone,
                                                                      &param::spaceReturn };
inline constexpr std::array<const params::FloatParameter*, 4> spaceMod { &param::spaceSizeMod, &param::spaceDecayMod,
                                                                         &param::spaceToneMod, &param::spaceReturnMod };
inline constexpr std::array<const params::FloatParameter*, 1> mix { &param::balance };
inline constexpr std::array<const params::FloatParameter*, 1> mixMod { &param::balanceMod };
}
inline constexpr std::array resetButtons {
    params::Reset { &param::w1Reset, reset::window, false },   params::Reset { &param::w1ModReset, reset::windowMod, true },
    params::Reset { &param::spaceReset, reset::space, false }, params::Reset { &param::spaceModReset, reset::spaceMod, true },
    params::Reset { &param::mixReset, reset::mix, false },     params::Reset { &param::mixModReset, reset::mixMod, true }
};
inline constexpr params::Resets<resetButtons.size()> resetTable { resetButtons };

// The modulated controls, in the page's phase order (its control list's order).
inline constexpr std::array modulated {
    rumination::Target { &param::position1, &param::position1Mod }, rumination::Target { &param::size1, &param::size1Mod },
    rumination::Target { &param::pitch1, &param::pitch1Mod },       rumination::Target { &param::speed1, &param::speed1Mod },
    rumination::Target { &param::grain1, &param::grain1Mod },       rumination::Target { &param::pan1, &param::pan1Mod },
    rumination::Target { &param::send1, &param::send1Mod },         rumination::Target { &param::gain1, &param::gain1Mod },
    rumination::Target { &param::level1, &param::level1Mod },
    rumination::Target { &param::spaceSize, &param::spaceSizeMod }, rumination::Target { &param::spaceDecay, &param::spaceDecayMod },
    rumination::Target { &param::spaceTone, &param::spaceToneMod }, rumination::Target { &param::spaceReturn, &param::spaceReturnMod },
    rumination::Target { &param::balance, &param::balanceMod }
};
enum Moved : std::size_t { atPosition, atSize, atPitch, atSpeed, atGrain, atPan, atSend, atGain, atLevel, atSpaceSize, atSpaceDecay, atSpaceTone,
                           atSpaceReturn, atBalance };
using Targets = rumination::Targets<modulated.size()>;

// Each slice's own settings, as the page writes them: chance, pitch, level, rev, retrig, nudge, send, then the Vary of
// pitch, level, retrig, nudge, send and rev.
inline constexpr std::size_t perSlice = 13;
inline constexpr std::array<std::array<const params::FloatParameter*, perSlice>, slots> locks { {
#define HOLD_MUSIC_SLICE(k)                                                                                                     \
    { &param::lock##k##Chance, &param::lock##k##Pitch, &param::lock##k##Level, &param::lock##k##Rev, &param::lock##k##Retrig,  \
      &param::lock##k##Nudge, &param::lock##k##Send, &param::lock##k##Vpitch, &param::lock##k##Vlevel, &param::lock##k##Vretrig, \
      &param::lock##k##Vnudge, &param::lock##k##Vsend, &param::lock##k##Vrev }
    HOLD_MUSIC_SLICE (0), HOLD_MUSIC_SLICE (1), HOLD_MUSIC_SLICE (2), HOLD_MUSIC_SLICE (3), HOLD_MUSIC_SLICE (4), HOLD_MUSIC_SLICE (5),
    HOLD_MUSIC_SLICE (6), HOLD_MUSIC_SLICE (7), HOLD_MUSIC_SLICE (8), HOLD_MUSIC_SLICE (9), HOLD_MUSIC_SLICE (10), HOLD_MUSIC_SLICE (11),
    HOLD_MUSIC_SLICE (12), HOLD_MUSIC_SLICE (13), HOLD_MUSIC_SLICE (14), HOLD_MUSIC_SLICE (15)
#undef HOLD_MUSIC_SLICE
} };

inline constexpr std::array<int, 5> sliceCounts { 0, 2, 4, 8, 16 };
inline constexpr std::array<const params::BoolParameter*, 4> countKeys { &param::count2, &param::count4, &param::count8, &param::count16 };
inline constexpr std::array<const params::BoolParameter*, 3> grainKeys { &param::grainTight, &param::grainNormal, &param::grainSmooth };
inline constexpr std::array<float, 3> grainPresets { 0.02f, 0.0427f, 0.15f };

struct Settings
{
    double inputDb = 0.0;
    bool inputMuted = false;
    bool rec = true, stop = false, play = false, rev = false, rtz = false, eject = false;
    std::array<bool, countKeys.size()> count {};
    std::array<bool, grainKeys.size()> grain {};
    int slices = 0;   // index into sliceCounts
    std::uint32_t off = 0;
    std::array<rumination::Window::Slice, slots> locks {};
    std::array<std::array<float, 13>, slots> lockValues {};   // the same, as the parameters hold them
    bool clear = false, holdEnd = false, sync = false;
    double positionKnob = 0.0, sizeKnob = 1.0;                // as set, 0 to 1, before modulation
    Targets targets { modulated };   // the modulated controls as set, and their attenuverters
    double rate = 0.15;
    int spaceType = 2;                // 0 Room .. 6 Space
    int edge = 0;
    params::Resets<resetButtons.size()>::Pressed reset {};
};

class Capsule
{
public:
    // Each copy of the plugin has its own seed, so two in a project don't drift, or roll their Vary, together.
    Capsule() : Capsule (rumination::freshSeed()) {}
    explicit Capsule (std::uint32_t firstSeed) : seed (firstSeed) {}

    // A frozen buffer sounds on with nothing coming in. An hour, not infinity: release builds use fast maths, where
    // infinity isn't safe to pass on.
    static constexpr double tailSeconds = 3600.0;
    // Rec, Play, Rev and every knob are kept: a project saved frozen opens frozen and playing, with its audio
    // (saveData). The presses (Stop, RTZ, Eject, the count and Grain keys, Mute, All and the slice buttons), Hold End,
    // FINE, the close-up's Edge and the Resets aren't.
    static constexpr auto notSaved = params::withResets (
        std::array { param::stop.id, param::rtz.id, param::eject.id, param::count2.id, param::count4.id, param::count8.id, param::count16.id,
                     param::mute.id, param::all.id, param::sliceClear.id, param::sliceInvert.id, param::lockReset.id, param::lockResetAll.id,
                     param::grainTight.id, param::grainNormal.id, param::grainSmooth.id, param::holdEnd.id, param::fine.id, param::zoom.id, param::edge.id },
        resetButtons);
    static constexpr const params::BoolParameter* midiFine = &param::fine;

    template <typename Get>
    static Settings read (Get&& get) noexcept
    {
        const auto isOn = [&] (const auto& button) { return get (button) >= 0.5f; };
        const auto index = [&] (const auto& choice) { return std::clamp (static_cast<int> (std::lround (get (choice))), 0, choice.count - 1); };
        const auto value = [&] (const params::FloatParameter* p) { return static_cast<double> (get (*p)); };

        Settings s;
        s.inputDb = static_cast<double> (get (param::inputLevel));
        s.inputMuted = isOn (param::inputMute);
        s.rec = isOn (param::rec);
        s.stop = isOn (param::stop);
        s.play = isOn (param::play);
        s.rev = isOn (param::rev);
        s.rtz = isOn (param::rtz);
        s.eject = isOn (param::eject);
        for (std::size_t i = 0; i < countKeys.size(); ++i)
            s.count[i] = isOn (*countKeys[i]);
        for (std::size_t i = 0; i < grainKeys.size(); ++i)
            s.grain[i] = isOn (*grainKeys[i]);
        s.slices = index (param::slices1);
        s.off = static_cast<std::uint32_t> (std::clamp (std::lround (get (param::off1)), 0L, 65535L));
        for (std::size_t k = 0; k < static_cast<std::size_t> (slots); ++k)
        {
            const auto& l = locks[k];
            s.locks[k] = { value (l[0]), value (l[1]), value (l[2]), value (l[3]) >= 0.5, static_cast<int> (std::lround (value (l[4]))),
                           value (l[5]), value (l[6]), value (l[7]), value (l[8]), value (l[9]), value (l[10]), value (l[11]), value (l[12]) };
            for (std::size_t i = 0; i < perSlice; ++i)
                s.lockValues[k][i] = get (*l[i]);
        }
        s.clear = isOn (param::lockResetAll);
        s.holdEnd = isOn (param::holdEnd);
        s.sync = isOn (param::sync);
        s.positionKnob = static_cast<double> (get (param::position1)) / 100.0;
        s.sizeKnob = static_cast<double> (get (param::size1)) / 100.0;
        s.targets.read (get);
        s.rate = static_cast<double> (get (param::speed));
        s.spaceType = index (param::spaceType);
        s.edge = index (param::edge);
        s.reset = resetTable.read (get);
        return s;
    }

    void prepare (double newRate, const Settings& settings)
    {
        // Prepared again at the same rate (the host's buffer size changed, or it restarted the audio): the deck carries
        // on as it was, playing, with the Space's tail and the modulation where they were. At another rate, what is
        // frozen is kept, converted (Buffer::restore), and the rest starts again.
        const auto sameRate = prepared && std::abs (newRate - rate) <= 0.5;
        rumination::Deck::Saved keep;
        const auto keeping = prepared && ! sameRate && deck->saved (keep);
        rate = newRate;
        input.prepare (rate, settings.inputDb, settings.inputMuted);
        if (! sameRate)
        {
            deck->prepare (rate, rumination::tickSamples, bufferSeconds, seed);
            drift.start (seed);
            lastMarked = 0;
        }
        if (keeping)
            deck->restore (keep);
        if (! pending.tape.samples.empty())
        {
            deck->restore (pending);
            pending = {};
        }
        seenPosition = settings.positionKnob;
        seenSize = settings.sizeKnob;
        targets = settings.targets;
        targets.move (rumination::planeOf (drift));
        resets.start (settings.reset);
        was = settings;
        untilPicture = 0;
        prepared = true;
    }

    // What the host says about time, before each block. The beats are kept beside the tape with SYNC on or off, so it can
    // be turned on after recording.
    void setHostTime (const engine::HostTime& time) noexcept
    {
        deck->setHostTime (time);
        hostPlaying = time.playing;
    }

    // In place, stereo, a tick (32 samples) at a time: the modulation and the deck's settings each tick, so the host's
    // buffer size doesn't change the sound.
    void process (float* left, float* right, int samples, const Settings& settings) noexcept
    {
        resets.take (settings.reset);
        presses (settings, samples);
        input.set (settings.inputDb, settings.inputMuted);
        targets = settings.targets;

        auto peakLeft = 0.0f, peakRight = 0.0f;
        for (int done = 0; done < samples;)
        {
            const auto n = std::min (rumination::tickSamples, samples - done);
            control (settings, n);
            std::array<float, rumination::tickSamples> inL {}, inR {};
            for (int i = 0; i < n; ++i)
            {
                const auto heard = input.tick ({ left[done + i], right[done + i] });
                inL[static_cast<std::size_t> (i)] = heard.left;
                inR[static_cast<std::size_t> (i)] = heard.right;
            }
            deck->process (inL.data(), inR.data(), left + done, right + done, n);
            for (int i = 0; i < n; ++i)
            {
                peakLeft = std::max (peakLeft, std::abs (left[done + i]));
                peakRight = std::max (peakRight, std::abs (right[done + i]));
            }
            done += n;
        }
        raise (shownPeaks[0], peakLeft);
        raise (shownPeaks[1], peakRight);
        tickPeak = std::max (peakLeft, peakRight);
        input.publish();

        // The pictures, about 30 times a second, the whole and the close-up in turn so no one block reads both. Reading
        // them is most of what this plugin does, so with the window closed it is once in 2 seconds: enough to open it on a
        // picture that is nearly right even where the host has stopped the sound. Opened, both are drawn straight away.
        const auto open = seen.load (std::memory_order_relaxed);
        if (open && ! wasSeen)
            untilPicture = 0;
        wasSeen = open;
        untilPicture -= samples;
        if (untilPicture <= 0)
        {
            untilPicture += static_cast<int> (open ? rate / 60.0 : rate);
            picture (settings, wholeNext);
            wholeNext = ! wholeNext;
        }
    }

    // Whether the window is open and showing the pictures. Message thread.
    void pageOpen (bool open) noexcept { seen.store (open, std::memory_order_relaxed); }

    // FINE held on the controller: Position and Size move about 2 ms a step (a 128-step knob), however long the
    // recording is; every other knob 12 times finer, as everywhere.
    float midiFineBy (std::string_view id) const noexcept
    {
        constexpr double perStep = 0.002 * 127.0;   // seconds across the knob's travel
        const auto recorded = std::max (0.05, recordedShown.load (std::memory_order_relaxed));
        if (id == param::position1.id)
            return static_cast<float> (recorded / perStep);
        if (id == param::size1.id)
        {
            // Size's knob is skewed (0.3): how many seconds its travel is worth where it is now.
            const auto n = std::max (1e-3, sizeShown.load (std::memory_order_relaxed));
            return static_cast<float> ((recorded - rumination::Window::shortest) / 0.3 * std::pow (n, 1.0 / 0.3 - 1.0) / perStep);
        }
        return 12.0f;
    }

    // The knobs a Reset moves, and the transport, count and Grain keys' moves.
    template <typename Out>
    void takeMoves (Out&& out) noexcept
    {
        resets.moves (out);
        const auto take = [] (std::atomic<int>& slot) { return slot.exchange (-1, std::memory_order_acq_rel); };
        if (const auto v = take (setRec); v >= 0)
            out (param::rec, static_cast<float> (v));
        if (const auto v = take (setPlay); v >= 0)
            out (param::play, static_cast<float> (v));
        if (const auto v = take (setRev); v >= 0)
            out (param::rev, static_cast<float> (v));
        if (const auto v = take (setSlices); v >= 0)
        {
            out (param::slices1, static_cast<float> (v));
            if (v > 0)
            {
                const auto& kept = banks[static_cast<std::size_t> (v - 1)];
                const auto used = kept.used.load (std::memory_order_acquire);
                out (param::off1, used ? static_cast<float> (kept.off.load (std::memory_order_relaxed)) : 0.0f);
                for (std::size_t k = 0; k < static_cast<std::size_t> (slots); ++k)
                    for (std::size_t i = 0; i < perSlice; ++i)
                        out (*locks[k][i], used ? kept.values[k * perSlice + i].load (std::memory_order_relaxed) : locks[k][i]->defaultValue);
            }
        }
        if (clearNow.exchange (false, std::memory_order_acq_rel))
        {
            out (param::off1, 0.0f);
            for (const auto& slice : locks)
                for (const auto* p : slice)
                    out (*p, p->defaultValue);
        }
        const auto place = [&out] (double position, double size, std::atomic<double>& gavePart, std::atomic<double>& gaveLength) {
            // Told to the audio thread first, so it knows the change isn't a turn of the knob.
            if (position >= 0.0)
            {
                gavePart.store (position / 100.0, std::memory_order_release);
                out (param::position1, static_cast<float> (position));
            }
            if (size >= 0.0)
            {
                gaveLength.store (size / 100.0, std::memory_order_release);
                out (param::size1, static_cast<float> (size));
            }
        };
        const auto heldPosition = holdPosition.exchange (-1.0, std::memory_order_acq_rel);
        place (heldPosition, holdSize.exchange (-1.0, std::memory_order_acq_rel), gavePosition, gaveSize);
        if (const auto v = take (setGrain); v >= 0)
            out (param::grain1, grainPresets[static_cast<std::size_t> (v)]);
        // A loop Rec marked: Position and Size go to it.
        if (const auto size = markedSize.exchange (-1.0, std::memory_order_acq_rel); size >= 0.0)
            place (markedPosition.load (std::memory_order_relaxed), size, gavePosition, gaveSize);
    }

    // For the page, from the message thread. Places are seconds into the whole buffer (0 the oldest): the plugin sends
    // the page 4 decimals, which as parts of 10 minutes would be steps of 60 ms. The page divides by 600.
    template <typename Out>
    void live (Out&& out)
    {
        writeDebug();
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
        send ("reading", shownReading);   // begin, size, head (s), heard, frozen, recorded (s), speed as played, ejects
        send ("picture", shownPicture);   // whole from and to, close-up from and to (s)
        send ("drift", shownDrift);       // the Rossler's x and y
        send ("mark", shownMark);         // Rec's start: armed, waiting for a hit, where it is (s into the buffer)
        send ("beats", shownBeats);       // SYNC: recording on to the bar, the host playing, the loop's beats (0: free), a
                                          // bar's, where in its bar it starts, and how long it will be; RTZ and Speed waiting
                                          // for the next bar; the grains at work; and stopped by the host, 1 or -1 when its
                                          // Play plays it again (-1 backwards), 2 when it holds a take until Play
        send ("wave", shownWave);
        send ("zoom", shownZoom);
    }

    // Kept with the project: "HMB2", each count's setup (2, 4, 8, 16: whether used, the mutes, every slice's settings),
    // then, frozen, "HMB1", the rate, channels and frames and the samples (16-bit, interleaved, oldest
    // first), then "HMB3", how many entries, and the beats they were recorded on (Timeline::Saved), then "HMB4" and whether
    // the host's Stop stopped it (1, or 2 backwards).
    void saveData (std::vector<std::uint8_t>& out) const
    {
        out.resize (4 + banks.size() * bankBytes);
        std::memcpy (out.data(), banksTag, 4);
        auto* at = out.data() + 4;
        for (const auto& kept : banks)
        {
            *at++ = kept.used.load (std::memory_order_acquire) ? 1 : 0;
            const auto off = kept.off.load (std::memory_order_relaxed);
            std::memcpy (at, &off, sizeof (off));
            at += sizeof (off);
            for (const auto& v : kept.values)
            {
                const auto value = v.load (std::memory_order_relaxed);
                std::memcpy (at, &value, sizeof (value));
                at += sizeof (value);
            }
        }
        rumination::Deck::Saved kept;
        if (! deck->saved (kept))
            return;
        const auto& saved = kept.tape;
        const auto frames = static_cast<std::uint64_t> (saved.samples.size() / static_cast<std::size_t> (saved.channels));
        const auto from = out.size();
        out.resize (from + headerBytes + saved.samples.size() * sizeof (std::int16_t));
        at = out.data() + from;
        std::memcpy (at, dataTag, 4);
        std::memcpy (at + 4, &saved.rate, sizeof (double));
        const auto channels = static_cast<std::int32_t> (saved.channels);
        std::memcpy (at + 12, &channels, sizeof (channels));
        std::memcpy (at + 16, &frames, sizeof (frames));
        std::memcpy (at + headerBytes, saved.samples.data(), saved.samples.size() * sizeof (std::int16_t));

        const auto entries = static_cast<std::uint32_t> (kept.beats.size());
        const auto after = out.size();
        out.resize (after + 8 + kept.beats.size() * sizeof (rumination::Timeline::Saved));
        at = out.data() + after;
        std::memcpy (at, beatsTag, 4);
        std::memcpy (at + 4, &entries, sizeof (entries));
        if (entries > 0)
            std::memcpy (at + 8, kept.beats.data(), kept.beats.size() * sizeof (rumination::Timeline::Saved));
        const auto way = withHost.load (std::memory_order_relaxed);
        out.insert (out.end(), hostTag, hostTag + 4);
        out.push_back (static_cast<std::uint8_t> (way < 0 ? 2 : way));
    }

    // A project's setups and frozen audio, back: the audio put in the buffer frozen, now or when the host prepares
    // (the rate may not be known yet). A project saved with no frozen audio records again rather than looping silence.
    void loadData (std::span<const std::uint8_t> in)
    {
        if (in.size() >= 4 + banks.size() * bankBytes && std::memcmp (in.data(), banksTag, 4) == 0)
        {
            const auto* at = in.data() + 4;
            for (auto& kept : banks)
            {
                const auto used = *at++ != 0;
                std::uint32_t off = 0;
                std::memcpy (&off, at, sizeof (off));
                at += sizeof (off);
                for (auto& v : kept.values)
                {
                    float value = 0.0f;
                    std::memcpy (&value, at, sizeof (value));
                    at += sizeof (value);
                    v.store (rumination::isSane (static_cast<double> (value)) ? value : 0.0f, std::memory_order_relaxed);
                }
                kept.off.store (off & 0xffffu, std::memory_order_relaxed);
                kept.used.store (used, std::memory_order_release);
            }
            in = in.subspan (4 + banks.size() * bankBytes);
        }
        withHost.store (0, std::memory_order_relaxed);
        opened.store (true, std::memory_order_release);
        // What this copy was about to move belongs to what it had before.
        for (auto* slot : { &setRec, &setPlay, &setRev, &setSlices, &setGrain })
            slot->store (-1, std::memory_order_relaxed);
        for (auto* slot : { &markedSize, &holdSize, &holdPosition })
            slot->store (-1.0, std::memory_order_relaxed);
        clearNow.store (false, std::memory_order_relaxed);
        heldTake = recTurnedOff = false;
        remark = true;   // Hold End starts again from the loop put back
        rumination::Deck::Saved kept;
        auto& saved = kept.tape;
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
                // Its beats; a project from before them opens as a free loop.
                in = in.subspan (headerBytes + count * sizeof (std::int16_t));
                std::uint32_t entries = 0;
                const auto hasBeats = in.size() >= 8 && std::memcmp (in.data(), beatsTag, 4) == 0;
                if (hasBeats)
                    std::memcpy (&entries, in.data() + 4, sizeof (entries));
                if (hasBeats && (in.size() - 8) / sizeof (rumination::Timeline::Saved) >= entries)
                {
                    if (entries > 0)
                    {
                        kept.beats.resize (entries);
                        std::memcpy (kept.beats.data(), in.data() + 8, entries * sizeof (rumination::Timeline::Saved));
                    }
                    in = in.subspan (8 + entries * sizeof (rumination::Timeline::Saved));
                    if (in.size() >= 5 && std::memcmp (in.data(), hostTag, 4) == 0)
                        withHost.store (in[4] == 1 ? 1 : in[4] == 2 ? -1 : 0, std::memory_order_relaxed);
                }
            }
        }
        if (saved.samples.empty())
        {
            setRec.store (1, std::memory_order_release);
            return;
        }
        if (prepared)
            deck->restore (kept);
        else
            pending = std::move (kept);
    }

private:
    template <std::size_t count>
    using Values = std::array<std::atomic<float>, count>;

    static constexpr const char* dataTag = "HMB1";
    static constexpr const char* banksTag = "HMB2";
    static constexpr const char* beatsTag = "HMB3";
    static constexpr const char* hostTag = "HMB4";
    static constexpr std::size_t bankBytes = 1 + sizeof (std::uint32_t) + static_cast<std::size_t> (slots) * perSlice * sizeof (float);
    static constexpr std::size_t headerBytes = 24;
    static constexpr std::size_t columns = 800;

    // The presses, once a block, on the way down: the tape-deck transport (Rec, Play and Rev one at a time, Stop stopping
    // them, Rec let go of playing, Eject recording again), the count keys, the Grain presets. The page only shows them.
    void presses (const Settings& s, int samples) noexcept
    {
        const auto pressed = [] (bool now, bool before) { return now && ! before; };
        if (opened.exchange (false, std::memory_order_acq_rel))
        {
            // A project opened, and set these as they were saved: none was pressed or let go of.
            was.rec = s.rec;
            was.play = s.play;
            was.rev = s.rev;
        }
        const auto recLetGo = was.rec && ! s.rec;
        if (pressed (s.stop, was.stop) || pressed (s.rec, was.rec) || pressed (s.play, was.play) || pressed (s.rev, was.rev) || pressed (s.eject, was.eject))
        {
            withHost.store (0, std::memory_order_relaxed);   // worked by hand
            heldTake = false;
        }
        if (pressed (s.stop, was.stop))
            moveTransport (s, 0, 0, 0);
        else if (pressed (s.rec, was.rec))
            moveTransport (s, 1, 0, 0);
        else if (pressed (s.play, was.play))
            moveTransport (s, 0, 1, 0);
        else if (pressed (s.rev, was.rev))
            moveTransport (s, 0, 0, 1);
        else if (recLetGo && ! recTurnedOff)
            moveTransport (s, 0, 1, 0);
        if (recLetGo)
            recTurnedOff = false;
        if (pressed (s.eject, was.eject))
            moveTransport (s, 1, 0, 0);
        followTransport (s);
        // A count key: the count being left keeps its setup (each slice's settings and the mutes), and the new one comes
        // back as it was left, or plain the first time.
        for (std::size_t i = 0; i < countKeys.size(); ++i)
            if (pressed (s.count[i], was.count[i]))
            {
                if (s.slices > 0)
                    keepBank (s, static_cast<std::size_t> (s.slices - 1));
                setSlices.store (s.slices == static_cast<int> (i) + 1 ? 0 : static_cast<int> (i) + 1, std::memory_order_release);
            }
        // Clear: this count's setup back to plain and unmuted (the page does the same with the window open).
        if (pressed (s.clear, was.clear))
            clearNow.store (true, std::memory_order_release);
        holdTheEnd (s, samples);
        for (std::size_t i = 0; i < grainKeys.size(); ++i)
            if (pressed (s.grain[i], was.grain[i]))
                setGrain.store (static_cast<int> (i), std::memory_order_release);
        was = s;
    }

    // With SYNC on, the host's Stop is Stop: a take ends on the bars it has, and is held. The host's Play plays again what
    // its Stop stopped playing, from the first sample: the controls only move after the block.
    void followTransport (const Settings& s) noexcept
    {
        keys = { s.rec, s.play, s.rev };
        const auto stops = hostWas && ! hostPlaying, starts = ! hostWas && hostPlaying;
        hostWas = hostPlaying;
        const auto moving = s.rec || s.play || s.rev;
        if (s.sync && stops && moving)
        {
            withHost.store (s.rev ? -1 : s.play ? 1 : 0, std::memory_order_relaxed);
            heldTake = s.rec;
            keys = {};
        }
        else if (const auto way = starts ? withHost.exchange (0, std::memory_order_relaxed) : 0; s.sync && way != 0 && ! moving)
            keys = { false, way > 0, way < 0 };
        else
            return;
        moveTransport (s, 0, keys.play ? 1 : 0, keys.rev ? 1 : 0);
    }

    void keepBank (const Settings& s, std::size_t bank) noexcept
    {
        auto& kept = banks[bank];
        for (std::size_t k = 0; k < static_cast<std::size_t> (slots); ++k)
            for (std::size_t i = 0; i < perSlice; ++i)
                kept.values[k * perSlice + i].store (s.lockValues[k][i], std::memory_order_relaxed);
        kept.off.store (s.off, std::memory_order_relaxed);
        kept.used.store (true, std::memory_order_release);
    }

    // Hold End (the button, or Alt held on the page): Position moves the start and the end stays where it was when
    // Hold End went on (or where Size last put it). Parts of all that is recorded, as the window takes them.
    //   Free: Size is moved as Position moves.
    //   On its beats: the deck keeps the end and picks the length (1, 2, 4... bars). Half a second after the last move, or let
    //   go of, Position and Size are moved to the loop there is, so it is the same loop without Hold End.
    // The knobs only move after the block, a while after in a host, so a change is a turn of a knob only if it isn't one of
    // those moves arriving.
    void holdTheEnd (const Settings& s, int samples) noexcept
    {
        const auto least = std::clamp (rumination::Window::shortest / std::max (0.05, recordedNow), 0.0, 0.5);
        const auto lengthOf = [least] (double size) { return least + std::clamp (size, 0.0, 1.0) * (1.0 - least); };
        const auto sizeOf = [least] (double length) { return std::clamp ((length - least) / std::max (1e-9, 1.0 - least), 0.0, 1.0); };
        const auto turned = [] (double now, double before, const std::atomic<double>& gave) {
            return std::abs (now - before) > 1e-9 && std::abs (now - gave.load (std::memory_order_acquire)) > 1e-5;
        };
        const auto positionTurned = turned (s.positionKnob, seenPosition, gavePosition), sizeTurned = turned (s.sizeKnob, seenSize, gaveSize);
        const auto positionWas = seenPosition, sizeWas = seenSize;
        seenPosition = s.positionKnob;
        seenSize = s.sizeKnob;

        if (pinFor > 0)
        {
            pinFor -= samples;
            if (positionTurned || pinFor <= 0 || std::abs (s.positionKnob - pinPosition) < 1e-5)
                pinPosition = -1.0;
            if (sizeTurned || pinFor <= 0 || std::abs (s.sizeKnob - pinSize) < 1e-5)
                pinSize = -1.0;
        }
        if (remark)
        {
            remark = holding = endStale = false;
            deckEnd = pinPosition = pinSize = -1.0;
            untilSettle = pinFor = 0;
            return;
        }
        if (! s.holdEnd && ! holding)
            return;

        const auto half = static_cast<int> (0.5 * rate);
        const auto settle = [&] (bool sizeToo) {
            pinFor = half;
            pinPosition = std::clamp (loopBegin - positionMoved, 0.0, 1.0);
            holdPosition.store (pinPosition * 100.0, std::memory_order_release);
            if (sizeToo)
            {
                pinSize = std::clamp (sizeOf (loopLength) - sizeMoved, 0.0, 1.0);
                holdSize.store (pinSize * 100.0, std::memory_order_release);
            }
            deckEnd = -1.0;
            untilSettle = 0;
        };
        if (! holding)
        {
            holding = true;
            endStale = false;
            heldEnd = loopOnBeats ? loopBegin + loopLength : std::min (1.0, positionWas + lengthOf (sizeWas));
            if (loopOnBeats && ! positionTurned && ! sizeTurned)
                settle (true);
        }
        if (sizeTurned)
        {
            // Size moves the end, from the start there is.
            if (deckEnd >= 0.0)
                settle (false);
            heldEnd = std::min (1.0, s.positionKnob + lengthOf (s.sizeKnob));
            endStale = true;
            untilSettle = half;
        }
        if (positionTurned && loopOnBeats)
        {
            if (endStale)
                heldEnd = loopBegin + loopLength;
            endStale = false;
            deckEnd = std::clamp (heldEnd, 0.0, 1.0);
            holdPosition.store (-1.0, std::memory_order_relaxed);   // this turn is newer than a move still on its way
            holdSize.store (-1.0, std::memory_order_relaxed);
            untilSettle = half;
        }
        else if (positionTurned)
        {
            const auto position = std::min (s.positionKnob, std::max (0.0, heldEnd - least));
            if (position < s.positionKnob)
                holdPosition.store (position * 100.0, std::memory_order_release);
            holdSize.store (sizeOf (heldEnd - position) * 100.0, std::memory_order_release);
        }
        else if (untilSettle > 0 && (untilSettle -= samples) <= 0 && loopOnBeats)
            settle (true);
        if (! s.holdEnd && ! positionTurned)   // let go of, once the deck has the last move
        {
            if (deckEnd >= 0.0 && loopOnBeats)
                settle (true);
            deckEnd = -1.0;
            untilSettle = 0;
            holding = false;
        }
    }

    // Rec turned off here isn't Rec let go of: it doesn't start Play when it arrives.
    void moveTransport (const Settings& s, int recording, int playing, int reversed) noexcept
    {
        if (recording == 0 && s.rec)
            recTurnedOff = true;
        setRec.store (recording, std::memory_order_release);
        setPlay.store (playing, std::memory_order_release);
        setRev.store (reversed, std::memory_order_release);
    }

    // Every tick: the modulation, counted from the start so the host's buffer size doesn't change it, and the deck's
    // settings.
    void control (const Settings& s, int n) noexcept
    {
        drift.advance (static_cast<double> (n) / rate, s.rate);
        targets.move (rumination::planeOf (drift));
        const auto at = [&] (Moved which) { return targets.value (which); };
        rumination::Deck::Settings d;
        d.record = keys.rec;
        d.play = keys.play;
        d.reverse = keys.rev;
        d.rtz = s.rtz;
        d.eject = s.eject;
        d.sync = s.sync;
        d.position = at (atPosition) / 100.0;
        d.size = at (atSize) / 100.0;
        positionMoved = d.position - s.positionKnob;
        sizeMoved = d.size - s.sizeKnob;
        if (pinPosition >= 0.0)
            d.position = pinPosition + positionMoved;
        if (pinSize >= 0.0)
            d.size = pinSize + sizeMoved;
        d.holdEnd = deckEnd;
        d.pitch = at (atPitch);
        d.speed = at (atSpeed);
        d.grain = at (atGrain);
        d.pan = std::clamp (at (atPan), -1.0, 1.0);
        d.send = std::clamp (at (atSend) / 100.0, 0.0, 1.0);
        d.boost = std::pow (10.0, std::clamp (at (atGain), 0.0, 36.0) / 20.0);
        d.level = std::clamp (at (atLevel) / 100.0, 0.0, 1.0);
        d.slices = sliceCounts[static_cast<std::size_t> (std::clamp (s.slices, 0, 4))];
        d.off = s.off;
        d.locks = s.locks;
        d.spaceType = s.spaceType + 1;
        d.spaceSize = at (atSpaceSize);
        d.spaceDecay = at (atSpaceDecay);
        d.spaceTone = std::clamp (at (atSpaceTone) / 100.0, 0.0, 1.0);
        d.spaceReturn = std::clamp (at (atSpaceReturn) / 100.0, 0.0, 1.0);
        d.balance = std::clamp (at (atBalance) / 100.0, 0.0, 1.0);
        d.inputUntilPlaying = true;
        deck->set (d);
        const std::array<double, 15> debugNow { at (atPosition), at (atSize), d.position, d.size, d.speed, d.grain,
                                                 s.rec ? 1.0 : 0.0, s.play ? 1.0 : 0.0, s.rev ? 1.0 : 0.0, static_cast<double> (s.edge),
                                                 static_cast<double> (d.slices), static_cast<double> (s.off), 0.0, 0.0, 0.0 };
        for (std::size_t i = 0; i < debugNow.size(); ++i)
            debugValues[i].store (debugNow[i], std::memory_order_relaxed);

        const auto& r = deck->read();
        if constexpr (debugLog)
            logTime (s, r, n);
        recordedNow = r.recorded;
        loopOnBeats = r.beats > 0.0 && r.recorded > 0.0;
        if (loopOnBeats)
        {
            loopBegin = 1.0 - (1.0 - r.begin) * bufferSeconds / r.recorded;
            loopLength = r.size * bufferSeconds / r.recorded;
        }
        recordedShown.store (r.recorded, std::memory_order_relaxed);
        sizeShown.store (std::pow (std::clamp (s.sizeKnob, 0.0, 1.0), 0.3), std::memory_order_relaxed);
        if (r.marked != lastMarked)
        {
            remark = true;   // Hold End takes the marked loop's end as its own
            lastMarked = r.marked;
            markedPosition.store (r.markedPosition * 100.0, std::memory_order_relaxed);
            markedSize.store (r.markedSize * 100.0, std::memory_order_release);
        }
        const std::array<double, 8> reading { r.begin * bufferSeconds, r.size * bufferSeconds, r.head * bufferSeconds,
                                              r.heard ? 1.0 : 0.0, r.frozen ? 1.0 : 0.0, r.recorded, r.speed,
                                              static_cast<double> (r.ejects) };
        for (std::size_t i = 0; i < reading.size(); ++i)
            put (shownReading[i], reading[i]);
        put (shownMark[0], r.armed ? 1.0 : 0.0);
        put (shownMark[1], r.waiting ? 1.0 : 0.0);
        put (shownMark[2], bufferSeconds - r.startAgo);
        put (shownBeats[0], r.waitingForBar ? 1.0 : 0.0);
        put (shownBeats[1], r.following ? 1.0 : 0.0);
        put (shownBeats[2], r.beats);
        put (shownBeats[3], r.barBeats);
        put (shownBeats[4], r.beatInBar);
        put (shownBeats[5], r.waitingBeats);
        put (shownBeats[6], r.restarting ? 1.0 : 0.0);
        put (shownBeats[7], r.joining ? 1.0 : 0.0);
        put (shownBeats[8], r.stretching ? 1.0 : 0.0);
        const auto again = withHost.load (std::memory_order_relaxed);
        put (shownBeats[9], s.sync && again != 0 ? static_cast<double> (again) : s.sync && heldTake ? 2.0 : 0.0);
        debugValues[12].store (r.begin * bufferSeconds, std::memory_order_relaxed);
        debugValues[13].store (r.size * bufferSeconds, std::memory_order_relaxed);
        debugValues[14].store (r.recorded, std::memory_order_relaxed);
        for (std::size_t k = 0; k < modulated.size(); ++k)
            put (shownMoved[k], targets.normalised (k));
        put (shownDrift[0], drift.outX());
        put (shownDrift[1], drift.outY());
    }

    // The whole recording (all that has sound in it), or a close-up of the window: a quarter of its length either side,
    // or while Position or Size moves (Edge) up to a second either side of the edge it moves. As the sketch.
    void picture (const Settings& s, bool whole) noexcept
    {
        const auto& tape = deck->tape();
        std::array<float, columns> peaks {};
        if (whole)
        {
            const auto from = std::max (0.0, 1.0 - std::max (1.0, tape.recordedSeconds()) / bufferSeconds);
            tape.peaks (peaks, from, 1.0);
            for (std::size_t i = 0; i < columns; ++i)
                put (shownWave[i], static_cast<double> (peaks[i]));
            put (shownPicture[0], from * bufferSeconds);
            put (shownPicture[1], bufferSeconds);
            return;
        }
        const auto& r = deck->read();
        const auto reach = std::min (1.0 / bufferSeconds, std::max (0.1 / bufferSeconds, 0.5 * r.size));
        const auto at = s.edge == 1 ? r.begin : r.begin + r.size;
        auto from = s.edge == 0 ? r.begin - 0.25 * r.size : at - reach;
        auto to = s.edge == 0 ? r.begin + 1.25 * r.size : at + reach;
        from = std::clamp (from, 0.0, 1.0);
        to = std::clamp (to, from, 1.0);
        tape.peaks (peaks, from, to);
        for (std::size_t i = 0; i < columns; ++i)
            put (shownZoom[i], static_cast<double> (peaks[i]));
        put (shownPicture[2], from * bufferSeconds);
        put (shownPicture[3], to * bufferSeconds);
    }

    // The time columns: SYNC, the song, the loop in it, and what has been counted.
    void logTime (const Settings& s, const rumination::Deck::Reading& r, int n) noexcept
    {
        debugSamples += n;
        const auto place = r.beats > 0.0 && r.size > 0.0 ? (r.head - r.begin) / r.size * r.beats : -1.0;
        const std::array<double, debugTimes> now {
            static_cast<double> (debugSamples) / rate, r.head * bufferSeconds, s.sync ? 1.0 : 0.0, r.following ? 1.0 : 0.0, r.bpm, r.songBeat,
            r.barStart, r.barBeats, r.beats, r.beatInBar, place, r.speed, r.frozen ? 1.0 : 0.0, r.armed ? 1.0 : 0.0, r.waiting ? 1.0 : 0.0,
            r.waitingForBar ? 1.0 : 0.0, r.startAgo, static_cast<double> (r.marked), static_cast<double> (r.starts), static_cast<double> (r.stops),
            static_cast<double> (r.jumps), static_cast<double> (r.cuts), s.holdEnd ? 1.0 : 0.0, s.rtz ? 1.0 : 0.0, static_cast<double> (tickPeak) };
        for (std::size_t i = 0; i < now.size(); ++i)
            debugTime[i].store (now[i], std::memory_order_relaxed);
    }

    // Debug, only when debugLog is true: while a file named hold-music-debug.csv is on the Desktop, each time the page
    // is sent its values (about 30 times a second, with the window open) a line is added to it: what the knobs are set
    // to, what the deck is told, and where it says the window is, at full precision. Message thread only. Delete the
    // file to stop.
    void writeDebug()
    {
        if constexpr (debugLog)
        {
            const auto* home = std::getenv ("HOME");
            if (home == nullptr)
                return;
            const auto path = std::string (home) + "/Desktop/hold-music-debug.csv";
            auto* file = std::fopen (path.c_str(), "r+");
            if (file == nullptr)
                return;
            std::fseek (file, 0, SEEK_END);
            if (std::ftell (file) == 0)
                std::fputs ("tick,position_knob_pct,size_knob_pct,deck_position,deck_size,speed,grain_s,rec,play,rev,edge,slices,off_bits,"
                            "window_begin_s,window_length_s,recorded_s,time_s,head_s,sync,following,bpm,song_beat,bar_start,bar_beats,loop_beats,"
                            "beat_in_bar,loop_place,speed_played,frozen,armed,waiting_hit,to_bar,start_ago_s,marked,starts,stops,jumps,cuts,"
                            "hold_end,rtz,out_peak\n",
                            file);
            std::fprintf (file, "%llu", static_cast<unsigned long long> (debugTick++));
            for (const auto& v : debugValues)
                std::fprintf (file, ",%.9g", v.load (std::memory_order_relaxed));
            for (const auto& v : debugTime)
                std::fprintf (file, ",%.9g", v.load (std::memory_order_relaxed));
            std::fputc ('\n', file);
            std::fclose (file);
        }
    }

    static void put (std::atomic<float>& shown, double value) noexcept { shown.store (static_cast<float> (value), std::memory_order_relaxed); }
    static void raise (std::atomic<float>& peak, float value) noexcept
    {
        auto now = peak.load (std::memory_order_relaxed);
        while (value > now && ! peak.compare_exchange_weak (now, value, std::memory_order_relaxed)) {}
    }

    std::uint32_t seed;
    double rate = 48000.0;
    rumination::Input input;
    // Large (the buffer is two copies of 10 minutes), so on the heap.
    std::unique_ptr<rumination::Deck> deck = std::make_unique<rumination::Deck>();
    rumination::Deck::Saved pending;
    rumination::Rossler drift;
    Targets targets { modulated };
    params::Resets<resetButtons.size()> resets { resetButtons };
    Settings was;
    bool prepared = false, wholeNext = true, recTurnedOff = false;
    std::atomic<double> markedPosition { 0.0 }, markedSize { -1.0 }, holdPosition { -1.0 }, holdSize { -1.0 };
    std::atomic<double> recordedShown { 0.0 }, sizeShown { 1.0 };
    std::atomic<bool> clearNow { false };
    double recordedNow = 0.0;
    // Hold End (holdTheEnd): the end held, the knobs as the last block had them, and as takeMoves last put them.
    double heldEnd = 1.0, seenPosition = 0.0, seenSize = 1.0;
    std::atomic<double> gavePosition { -1.0 }, gaveSize { -1.0 };
    bool holding = false, remark = false, endStale = false;
    int untilSettle = 0, pinFor = 0;                 // samples
    double deckEnd = -1.0;                           // the end as the deck is to hold it, on its beats
    double pinPosition = -1.0, pinSize = -1.0;       // in place of the knobs until they have been moved there
    double positionMoved = 0.0, sizeMoved = 0.0;     // by the modulation
    double loopBegin = 0.0, loopLength = 1.0;        // the loop as it is, parts of all that is recorded
    bool loopOnBeats = false;
    bool heldTake = false;                           // the host's Stop ended a take, held until Play
    // Each count's setup (2, 4, 8, 16): every slice's settings as the parameters hold them, and the mutes. Kept with
    // the project (saveData).
    struct Bank
    {
        std::array<std::atomic<float>, static_cast<std::size_t> (slots) * perSlice> values {};
        std::atomic<std::uint32_t> off { 0 };
        std::atomic<bool> used { false };
    };
    std::array<Bank, 4> banks {};
    std::uint32_t lastMarked = 0;
    // The host's transport: playing, and as it was; what its Stop stopped (1 playing, -1 backwards, 0 neither);
    // and the keys as this block takes them.
    struct Keys
    {
        bool rec = false, play = false, rev = false;
    };
    Keys keys;
    bool hostPlaying = false, hostWas = false;
    std::atomic<int> withHost { 0 };
    std::atomic<bool> opened { false };
    std::atomic<int> setRec { -1 }, setPlay { -1 }, setRev { -1 }, setSlices { -1 }, setGrain { -1 };
    int untilPicture = 0;
    std::atomic<bool> seen { false };
    bool wasSeen = false;

    Values<2> shownPeaks {};
    Values<modulated.size()> shownMoved {};
    Values<8> shownReading {};
    Values<4> shownPicture { 0.0f, 600.0f, 0.0f, 600.0f };
    Values<2> shownDrift {};
    Values<3> shownMark {};
    Values<10> shownBeats {};
    std::array<std::atomic<double>, 15> debugValues {};
    static constexpr std::size_t debugTimes = 25;
    std::array<std::atomic<double>, debugTimes> debugTime {};
    std::uint64_t debugTick = 0;
    std::int64_t debugSamples = 0;
    float tickPeak = 0.0f;   // the last block's loudest, for the log
    Values<columns> shownWave {}, shownZoom {};
};
}
