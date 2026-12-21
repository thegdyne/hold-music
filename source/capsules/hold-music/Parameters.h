#pragma once

#include "../../params/Params.h"

// Hold Music's parameters: every control on the page (ui/index.html), with the sketch's ids, ranges, defaults and CCs
// (handoff/prototype.html), and FINE. A percentage is 0 to 100 here and 0 to 1 on the page; the plugin doesn't see
// that, as they share positions.
namespace capsule::param
{
// Buffer
inline constexpr params::FloatParameter position { "position", "Position", 0.0f, 100.0f, 96.7f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size { "size", "Size", 0.04f, 30.0f, 1.0f, 0.3f, "s", 1 };
inline constexpr params::FloatParameter pitch { "pitch", "Pitch", -24.0f, 24.0f, 0.0f, 1.0f, "st", 1 };   // whole semitones are heard
inline constexpr params::FloatParameter driftRate { "drift_rate", "Drift", 0.02f, 2.0f, 0.15f, 0.4f, "", 1 };
inline constexpr params::FloatParameter positionMod { "position_mod", "Position Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter sizeMod { "size_mod", "Size Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };

// Clock
inline constexpr params::FloatParameter tempo { "tempo", "Tempo", 40.0f, 200.0f, 120.0f, 1.0f, "BPM", 1 };

// Zones
inline constexpr params::FloatParameter splitLow { "split_low", "Low/Mid", 100.0f, 1000.0f, 250.0f, 0.3f, "Hz", 1 };
inline constexpr params::FloatParameter splitHigh { "split_high", "Mid/High", 1000.0f, 12000.0f, 3000.0f, 0.3f, "Hz", 1 };
inline constexpr params::FloatParameter tilt { "tilt", "Tilt", -12.0f, 12.0f, 0.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter threshold { "threshold", "Threshold", -96.0f, 24.0f, -96.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter levelLow { "level_low", "Low Level", -60.0f, 6.0f, 0.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter levelMid { "level_mid", "Mid Level", -60.0f, 6.0f, 0.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter levelHigh { "level_high", "High Level", -60.0f, 6.0f, 0.0f, 1.0f, "dB", 1 };

// Output
inline constexpr params::FloatParameter trim { "trim", "Trim", -24.0f, 12.0f, 0.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter mix { "mix", "Mix", 0.0f, 100.0f, 100.0f, 1.0f, "%", 1 };

inline constexpr params::SteppedParameter division { "division", "Division", { "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bar", "4 Bar" }, 7, 2, 1 };
inline constexpr params::SteppedParameter clockMode { "clock_mode", "Clock", { "Internal", "Host" }, 2, 0, 1 };
// Ticks let through, then ticks held.
inline constexpr params::SteppedParameter pattern { "pulse_pattern", "Pattern", { "1:1", "1:3", "2:2", "1:7", "4:4" }, 5, 1, 1 };

inline constexpr params::BoolParameter freeze { "freeze", "Freeze", false, 1 };
inline constexpr params::BoolParameter pulse { "pulse", "Pulse", false, 1 };
inline constexpr params::BoolParameter quantise { "quantise", "Quantise", true, 1 };
inline constexpr params::BoolParameter zones { "zones", "Zones", false, 1 };
inline constexpr params::BoolParameter freezeLow { "freeze_low", "Freeze Low", false, 1 };
inline constexpr params::BoolParameter freezeMid { "freeze_mid", "Freeze Mid", false, 1 };
inline constexpr params::BoolParameter freezeHigh { "freeze_high", "Freeze High", false, 1 };
// Pressed: which knobs each moves is in Capsule.h, as in the page.
inline constexpr params::BoolParameter bufferReset { "buffer_reset", "Buffer Reset", false, 1 };
inline constexpr params::BoolParameter bufferModReset { "buffer_mod_reset", "Buffer Mod Reset", false, 1 };
inline constexpr params::BoolParameter clockReset { "clock_reset", "Clock Reset", false, 1 };
inline constexpr params::BoolParameter zonesReset { "zones_reset", "Zones Reset", false, 1 };
inline constexpr params::BoolParameter outputReset { "output_reset", "Output Reset", false, 1 };
// Held: CCs move knobs finely, as Shift does a drag.
inline constexpr params::BoolParameter fine { "fine", "Fine", false, 1 };

// Host parameter order: floats, then stepped, then bools.
inline constexpr std::array floats {
    &position, &size, &pitch, &driftRate, &positionMod, &sizeMod, &tempo,
    &splitLow, &splitHigh, &tilt, &threshold, &levelLow, &levelMid, &levelHigh, &trim, &mix
};
inline constexpr std::array stepped { &division, &clockMode, &pattern };
inline constexpr std::array bools { &freeze, &pulse, &quantise, &zones, &freezeLow, &freezeMid, &freezeHigh, &fine,
    &bufferReset, &bufferModReset, &clockReset, &zonesReset, &outputReset };
}
