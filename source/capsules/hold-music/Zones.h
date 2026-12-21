#pragma once

#include "../../library/rumination-lab/sound/SpectralNodes.h"
#include "../../library/rumination-lab/sound/Spectrum.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

// Three spectral zones, Low, Mid and High, after the buffer. Tilt and the bin gate from the library, then each zone's
// Locked freeze on its own bins (Spectral Five's, one zone at a time), then each zone's level. The splits crossfade over
// half an octave. A zone frozen later doesn't change one already held: each bin is captured once, and keeps its
// pitch plan until no zone holds it. The sketch has the same (handoff/prototype.html, processSpectralFrame).
namespace capsule
{
class Zones
{
public:
    static constexpr int size = 2048;
    static constexpr std::size_t count = size / 2 + 1, shownBins = 64;

    struct Settings
    {
        std::array<bool, 3> freeze {};   // already on the clock: the capsule quantises them
        float low = 250.0f, high = 3000.0f, tilt = 0.0f, threshold = -96.0f;
        std::array<float, 3> levelDb {};
    };

    void prepare (double newRate)
    {
        rate = newRate;
        spectrum.prepare (size);
        tiltNode.prepare (size, rate);
        gateNode.prepare (size, rate);
        hops = rumination::hopLength (size, rate);
        for (auto* list : { &weightLow, &weightMid, &weightHigh, &energy, &turn, &wander, &step, &planTurn })
            list->assign (count, 0.0f);
        for (auto& side : sides)
        {
            side.last.assign (count, {});
            side.held.assign (count, 0.0f);
            side.phase.assign (count, 0.0f);
        }
        turning.assign (count, {});
        peak.assign (count, 0);
        planPeak.assign (count, 0);
        held.assign (count, 0);
        capture.assign (count, 0);
        on = was = {};
        amount = {};
        for (auto& value : shownHeld)
            value.store (false, std::memory_order_relaxed);
        lastLow = lastHigh = -1.0f;
        for (auto& value : shown)
            value.store (-120.0f, std::memory_order_relaxed);
    }

    void set (const Settings& s) noexcept
    {
        settings = s;
        on = s.freeze;
        tiltNode.set ({ s.tilt, 1000.0f, false });
        gateNode.set ({ s.threshold, 0.35f, false, s.threshold <= -95.5f });
    }

    rumination::Frame tick (rumination::Frame in) noexcept
    {
        return spectrum.tick (in, [this] (rumination::Bins left, rumination::Bins right) { frame (left, right); });
    }

    // For the page: the output's level in 64 bins from 0 Hz up, log spaced, in dB, and which zones are held.
    void show (std::array<float, shownBins>& out) const noexcept
    {
        for (std::size_t i = 0; i < shownBins; ++i)
            out[i] = shown[i].load (std::memory_order_relaxed);
    }
    bool isHeld (std::size_t zone) const noexcept { return shownHeld[zone].load (std::memory_order_relaxed); }
    // Where a frequency sits across the page's spectrum, 0 to 1, log spaced as shown.
    float across (float hz) const noexcept
    {
        const auto bin = static_cast<double> (hz) * static_cast<double> (size) / rate;
        return static_cast<float> (std::clamp (std::log (std::max (bin, 1.0)) / std::log (static_cast<double> (count - 1)), 0.0, 1.0));
    }

private:
    using Complex = std::complex<float>;

    struct Side
    {
        std::vector<Complex> last;
        std::vector<float> held, phase;
    };

    void frame (rumination::Bins left, rumination::Bins right) noexcept
    {
        track (left, right);
        weigh();
        plan();
        tiltNode.apply (left, right);
        gateNode.apply (left, right);
        apply (sides[0], left);
        apply (sides[1], right);
        for (std::size_t i = 0; i < shownBins; ++i)
        {
            const auto along = static_cast<double> (i) / static_cast<double> (shownBins - 1);
            const auto k = std::clamp<std::size_t> (static_cast<std::size_t> (std::lround (std::pow (static_cast<double> (count - 1), along))), 1, count - 1);
            shown[i].store (20.0f * std::log10 (std::abs (left[k]) + 1.0e-5f), std::memory_order_relaxed);
        }
    }

    // How far each bin's phase really turns per hop: its true pitch. Both sides share it, so the image holds still.
    void track (rumination::Bins left, rumination::Bins right) noexcept
    {
        const auto since = [] (Complex now, Complex before) {
            return Complex { now.real() * before.real() + now.imag() * before.imag(), now.imag() * before.real() - now.real() * before.imag() };
        };
        for (std::size_t k = 0; k < count; ++k)
        {
            turning[k] = turning[k] * 0.75f + since (left[k], sides[0].last[k]) + since (right[k], sides[1].last[k]);
            sides[0].last[k] = left[k];
            sides[1].last[k] = right[k];
        }
    }

    void weigh() noexcept
    {
        if (std::abs (settings.low - lastLow) <= 0.0f && std::abs (settings.high - lastHigh) <= 0.0f)
            return;
        lastLow = settings.low;
        lastHigh = settings.high;
        const auto smooth = [] (double x) { const auto t = std::clamp (x, 0.0, 1.0); return t * t * (3.0 - 2.0 * t); };
        const auto binHz = rate / static_cast<double> (size);
        for (std::size_t k = 0; k < count; ++k)
        {
            const auto hz = std::max (1.0, static_cast<double> (k) * binHz);
            const auto t1 = smooth (std::log2 (hz / settings.low) / 0.5 + 0.5), t2 = smooth (std::log2 (hz / settings.high) / 0.5 + 0.5);
            weightHigh[k] = static_cast<float> (t2);
            weightMid[k] = static_cast<float> ((1.0 - t2) * t1);
            weightLow[k] = static_cast<float> ((1.0 - t2) * (1.0 - t1));
        }
    }

    float weight (std::size_t zone, std::size_t k) const noexcept
    {
        return zone == 0 ? weightLow[k] : zone == 1 ? weightMid[k] : weightHigh[k];
    }

    // Once a hop: which bins to capture now, and which are free again.
    void plan() noexcept
    {
        std::array<bool, 3> starting {};
        auto any = false;
        for (std::size_t z = 0; z < 3; ++z)
        {
            starting[z] = on[z] && ! was[z];
            any = any || starting[z];
            was[z] = on[z];
            amount[z] += ((on[z] ? 1.0f : 0.0f) - amount[z]) * 0.5f;
            if (amount[z] < 1.0e-3f && ! on[z])
                amount[z] = 0.0f;
            shownHeld[z].store (amount[z] > 0.5f, std::memory_order_relaxed);
        }
        if (any)
            findPeaks();
        for (std::size_t k = 0; k < count; ++k)
        {
            auto take = false, used = false;
            for (std::size_t z = 0; z < 3; ++z)
            {
                if (weight (z, k) <= 0.0f)
                    continue;
                take = take || (starting[z] && held[k] == 0);
                used = used || on[z] || amount[z] > 0.0f;
            }
            capture[k] = static_cast<std::uint8_t> (take ? 1 : 0);
            if (take)
            {
                held[k] = 1;
                wander[k] = 0.0f;
            }
            else if (! used)
                held[k] = 0;
        }
        if (any)
            for (std::size_t k = 0; k < count; ++k)
                if (capture[k] != 0)
                {
                    peak[k] = capture[planPeak[k]] != 0 ? planPeak[k] : k;
                    turn[k] = planTurn[k];
                }
        // Each peak's turn, plus a slow wander of about 2 cents so the held sound isn't static.
        constexpr auto cent = 0.5f * std::numbers::pi_v<float> * std::numbers::ln2_v<float> / 1200.0f;
        const auto kick = 0.3f * std::sqrt (hops), settle = 0.004f * hops;
        for (std::size_t k = 0; k < count; ++k)
            if (held[k] != 0 && peak[k] == k)
                wander[k] += random() * kick - wander[k] * settle;
        for (std::size_t k = 0; k < count; ++k)
            step[k] = turn[peak[k]] + wander[peak[k]] * static_cast<float> (peak[k]) * cent;
    }

    // Every bin belongs to a peak, split at the quietest bin between two. Into planPeak and planTurn, so a zone frozen
    // later doesn't change one already held.
    void findPeaks() noexcept
    {
        for (std::size_t k = 0; k < count; ++k)
        {
            energy[k] = std::abs (turning[k]);
            planTurn[k] = energy[k] > 0.0f ? std::arg (turning[k]) : 0.5f * std::numbers::pi_v<float> * static_cast<float> (k % 4);
            planPeak[k] = k;
        }
        auto found = false;
        std::size_t last = 0;
        for (std::size_t k = 1; k + 1 < count; ++k)
        {
            const auto e = energy[k];
            const auto isPeak = e > energy[k - 1] && e >= energy[k + 1] && (k < 2 || e > energy[k - 2]) && (k + 2 >= count || e >= energy[k + 2]);
            if (! isPeak)
                continue;
            std::size_t from = 0;
            if (found)
            {
                from = last + 1;
                for (auto j = last + 1; j < k; ++j)
                    if (energy[j] < energy[from])
                        from = j;
                for (auto j = last + 1; j < from; ++j)
                    planPeak[j] = last;
            }
            for (auto j = from; j < k; ++j)
                planPeak[j] = k;
            last = k;
            found = true;
        }
        if (found)
            for (auto j = last + 1; j < count; ++j)
                planPeak[j] = last;
    }

    void apply (Side& side, rumination::Bins bins) noexcept
    {
        constexpr auto circle = 2.0f * std::numbers::pi_v<float>;
        const std::array levels { std::pow (10.0f, settings.levelDb[0] / 20.0f), std::pow (10.0f, settings.levelDb[1] / 20.0f), std::pow (10.0f, settings.levelDb[2] / 20.0f) };
        for (std::size_t k = 0; k < count; ++k)
        {
            auto level = std::abs (bins[k]);
            auto direction = level > 0.0f ? bins[k] / level : Complex { 1.0f, 0.0f };
            if (capture[k] != 0)
            {
                side.held[k] = level;
                side.phase[k] = std::arg (bins[k]);
            }
            else if (held[k] != 0)
            {
                const auto turned = side.phase[k] + step[k];
                side.phase[k] = turned - circle * std::round (turned / circle);
            }
            const auto f = held[k] != 0 ? weightLow[k] * amount[0] + weightMid[k] * amount[1] + weightHigh[k] * amount[2] : 0.0f;
            if (f > 0.0f)
            {
                // Blended as directions, so a phase wrapping round can't flip the result.
                const Complex heldDirection { std::cos (side.phase[k]), std::sin (side.phase[k]) };
                const auto between = direction * (1.0f - f) + heldDirection * f;
                const auto length = std::abs (between);
                direction = length > 1.0e-6f ? between / length : heldDirection;
                level = level * (1.0f - f) + side.held[k] * f;
            }
            level *= weightLow[k] * levels[0] + weightMid[k] * levels[1] + weightHigh[k] * levels[2];
            bins[k] = direction * level;
        }
    }

    // -1 to 1.
    float random() noexcept
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return static_cast<float> (static_cast<double> (seed) / 2147483648.0 - 1.0);
    }

    double rate = 48000.0;
    float hops = 1.0f, lastLow = -1.0f, lastHigh = -1.0f;
    Settings settings;
    rumination::Spectrum spectrum;
    rumination::SpectralTilt tiltNode;
    rumination::SpectralGate gateNode;
    std::array<Side, 2> sides;
    std::vector<Complex> turning;
    std::vector<float> weightLow, weightMid, weightHigh, energy, turn, wander, step, planTurn;
    std::vector<std::size_t> peak, planPeak;
    std::vector<std::uint8_t> held, capture;
    std::array<bool, 3> on {}, was {};
    std::array<float, 3> amount {};
    std::uint32_t seed = 123456789;
    std::array<std::atomic<float>, shownBins> shown {};
    std::array<std::atomic<bool>, 3> shownHeld {};
};
}
