#pragma once

#include "../../params/Params.h"

// Hold Music's parameters: every control on the page (ui/index.html), with the sketch's ids, ranges, defaults and CCs
// (handoff/prototype.html, sketch v25). A percentage is 0 to 100 here and 0 to 1 on the page; they share positions.
// Every window knob and Level has an attenuverter (<id>_mod, no CC), moved by one Rossler at Rate (Modulation.h).
namespace capsule::param
{
// Input, in the header
inline constexpr params::FloatParameter inputLevel { "input_level", "Input", -24.0f, 12.0f, 0.0f, 1.0f, "dB", 1 };

// Window 1
inline constexpr params::FloatParameter position1 { "position_1", "Position 1", 0.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size1 { "size_1", "Size 1", 0.0f, 100.0f, 100.0f, 0.3f, "%", 1 };
inline constexpr params::FloatParameter pitch1 { "pitch_1", "Pitch 1", -24.0f, 24.0f, 0.0f, 1.0f, "st", 1 };   // whole semitones are heard
inline constexpr params::FloatParameter speed1 { "speed_1", "Speed 1", -2.0f, 2.0f, 1.0f, 1.0f, "x", 1 };
inline constexpr params::FloatParameter grain1 { "grain_1", "Grain 1", 0.01f, 0.5f, 0.1f, 0.5f, "s", 1 };
inline constexpr params::FloatParameter pan1 { "pan_1", "Pan 1", -1.0f, 1.0f, 0.0f, 1.0f, "", 1 };
inline constexpr params::FloatParameter level1 { "level_1", "Level 1", 0.0f, 100.0f, 100.0f, 1.0f, "%", 1 };

// Window 2
inline constexpr params::FloatParameter position2 { "position_2", "Position 2", 0.0f, 100.0f, 50.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size2 { "size_2", "Size 2", 0.0f, 100.0f, 4.0f, 0.3f, "%", 1 };
inline constexpr params::FloatParameter pitch2 { "pitch_2", "Pitch 2", -24.0f, 24.0f, 0.0f, 1.0f, "st", 1 };   // whole semitones are heard
inline constexpr params::FloatParameter speed2 { "speed_2", "Speed 2", -2.0f, 2.0f, 1.0f, 1.0f, "x", 1 };
inline constexpr params::FloatParameter grain2 { "grain_2", "Grain 2", 0.01f, 0.5f, 0.1f, 0.5f, "s", 1 };
inline constexpr params::FloatParameter pan2 { "pan_2", "Pan 2", -1.0f, 1.0f, 0.0f, 1.0f, "", 1 };
inline constexpr params::FloatParameter level2 { "level_2", "Level 2", 0.0f, 100.0f, 0.0f, 1.0f, "%", 1 };

// Window 3
inline constexpr params::FloatParameter position3 { "position_3", "Position 3", 0.0f, 100.0f, 75.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size3 { "size_3", "Size 3", 0.0f, 100.0f, 4.0f, 0.3f, "%", 1 };
inline constexpr params::FloatParameter pitch3 { "pitch_3", "Pitch 3", -24.0f, 24.0f, 0.0f, 1.0f, "st", 1 };   // whole semitones are heard
inline constexpr params::FloatParameter speed3 { "speed_3", "Speed 3", -2.0f, 2.0f, 1.0f, 1.0f, "x", 1 };
inline constexpr params::FloatParameter grain3 { "grain_3", "Grain 3", 0.01f, 0.5f, 0.1f, 0.5f, "s", 1 };
inline constexpr params::FloatParameter pan3 { "pan_3", "Pan 3", -1.0f, 1.0f, 0.0f, 1.0f, "", 1 };
inline constexpr params::FloatParameter level3 { "level_3", "Level 3", 0.0f, 100.0f, 0.0f, 1.0f, "%", 1 };

// Modulation and Mix
inline constexpr params::FloatParameter rate { "speed", "Rate", 0.01f, 2.0f, 0.15f, 0.4f, "", 1 };
// Down only the input, up only the windows, both at full in the middle.
inline constexpr params::FloatParameter balance { "balance", "Balance", 0.0f, 100.0f, 50.0f, 1.0f, "%", 1 };

// The attenuverters, -100 to 100 here and -1 to 1 on the page. They start at 0: nothing moves until turned.
inline constexpr params::FloatParameter position1Mod { "position_1_mod", "Position 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size1Mod { "size_1_mod", "Size 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pitch1Mod { "pitch_1_mod", "Pitch 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter speed1Mod { "speed_1_mod", "Speed 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter grain1Mod { "grain_1_mod", "Grain 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pan1Mod { "pan_1_mod", "Pan 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter level1Mod { "level_1_mod", "Level 1 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter position2Mod { "position_2_mod", "Position 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size2Mod { "size_2_mod", "Size 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pitch2Mod { "pitch_2_mod", "Pitch 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter speed2Mod { "speed_2_mod", "Speed 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter grain2Mod { "grain_2_mod", "Grain 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pan2Mod { "pan_2_mod", "Pan 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter level2Mod { "level_2_mod", "Level 2 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter position3Mod { "position_3_mod", "Position 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter size3Mod { "size_3_mod", "Size 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pitch3Mod { "pitch_3_mod", "Pitch 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter speed3Mod { "speed_3_mod", "Speed 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter grain3Mod { "grain_3_mod", "Grain 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter pan3Mod { "pan_3_mod", "Pan 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter level3Mod { "level_3_mod", "Level 3 Mod", -100.0f, 100.0f, 0.0f, 1.0f, "%", 1 };

inline constexpr params::SteppedParameter engine1 { "engine_1", "Engine 1", { "Clean", "Grain" }, 2, 0, 1 };
inline constexpr params::SteppedParameter engine2 { "engine_2", "Engine 2", { "Clean", "Grain" }, 2, 0, 1 };
inline constexpr params::SteppedParameter engine3 { "engine_3", "Engine 3", { "Clean", "Grain" }, 2, 0, 1 };
// Which window the close-up shows, and whether it looks right in on that window's start or end (FINE held). The page
// sets them; a project doesn't keep them.
inline constexpr params::SteppedParameter focus { "focus", "Focus", { "1", "2", "3" }, 3, 0, 1 };
inline constexpr params::SteppedParameter edge { "edge", "Edge", { "Window", "Start", "End" }, 3, 0, 1 };

inline constexpr params::BoolParameter inputMute { "input_mute", "Mute", false, 1 };
inline constexpr params::BoolParameter on1 { "on_1", "On 1", true, 1 };
inline constexpr params::BoolParameter play1 { "play_1", "Play 1", true, 1 };
inline constexpr params::BoolParameter rev1 { "rev_1", "Rev 1", false, 1 };
inline constexpr params::BoolParameter on2 { "on_2", "On 2", true, 1 };
inline constexpr params::BoolParameter play2 { "play_2", "Play 2", true, 1 };
inline constexpr params::BoolParameter rev2 { "rev_2", "Rev 2", false, 1 };
inline constexpr params::BoolParameter on3 { "on_3", "On 3", true, 1 };
inline constexpr params::BoolParameter play3 { "play_3", "Play 3", true, 1 };
inline constexpr params::BoolParameter rev3 { "rev_3", "Rev 3", false, 1 };
inline constexpr params::BoolParameter freeze { "freeze", "Freeze", false, 1 };
// Pressed: forgets what was recorded and lets go of Freeze.
inline constexpr params::BoolParameter clear { "clear", "Clear", false, 1 };
inline constexpr params::BoolParameter play { "play", "Play", true, 1 };
// On (or Ctrl or Alt held, on the page), Position moves the start and the end stays where it is. The page does it.
inline constexpr params::BoolParameter holdEnd { "hold_end", "Hold End", false, 1 };
// Pressed: which knobs each moves is in Capsule.h, as in the page.
inline constexpr params::BoolParameter w1Reset { "w1_reset", "Window 1 Reset", false, 1 };
inline constexpr params::BoolParameter w1ModReset { "w1_mod_reset", "Window 1 Mod Reset", false, 1 };
inline constexpr params::BoolParameter w2Reset { "w2_reset", "Window 2 Reset", false, 1 };
inline constexpr params::BoolParameter w2ModReset { "w2_mod_reset", "Window 2 Mod Reset", false, 1 };
inline constexpr params::BoolParameter w3Reset { "w3_reset", "Window 3 Reset", false, 1 };
inline constexpr params::BoolParameter w3ModReset { "w3_mod_reset", "Window 3 Mod Reset", false, 1 };
inline constexpr params::BoolParameter mixReset { "mix_reset", "Mix Reset", false, 1 };
// Held: CCs move knobs finely, as Shift does a drag.
inline constexpr params::BoolParameter fine { "fine", "Fine", false, 1 };

// Host parameter order: floats, then stepped, then bools. The framework's tests use the first knob: Position 1, whose
// default (0) is exactly the bottom of its travel.
inline constexpr std::array floats {
    &position1, &inputLevel, &size1, &pitch1, &speed1, &grain1, &pan1, &level1, &position2, &size2, &pitch2, &speed2, &grain2, &pan2, &level2, &position3, &size3, &pitch3, &speed3, &grain3, &pan3, &level3, &rate, &balance, &position1Mod, &size1Mod, &pitch1Mod, &speed1Mod, &grain1Mod, &pan1Mod, &level1Mod, &position2Mod, &size2Mod, &pitch2Mod, &speed2Mod, &grain2Mod, &pan2Mod, &level2Mod, &position3Mod, &size3Mod, &pitch3Mod, &speed3Mod, &grain3Mod, &pan3Mod, &level3Mod
};
inline constexpr std::array stepped { &engine1, &engine2, &engine3, &focus, &edge };
inline constexpr std::array bools { &inputMute, &on1, &play1, &rev1, &on2, &play2, &rev2, &on3, &play3, &rev3, &freeze, &clear, &play, &holdEnd, &fine, &w1Reset, &w1ModReset, &w2Reset, &w2ModReset, &w3Reset, &w3ModReset, &mixReset };
}
