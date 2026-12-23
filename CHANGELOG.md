# Changelog

## Unreleased

Rebuilt from the Hold Music sketch v42 (`source/capsules/hold-music/handoff/prototype.html`) on the library's slice deck
(`sound/Deck.h`, `page/deck.js`). Library from open-starter `starter-clock`. The behaviour is the library README's
The slice deck.

- **A 10 minute buffer, always recording, in stereo**, worked like a tape deck: Rec, Stop, Play, Rev, RTZ and Eject,
  one at a time. Recording, it passes the input through untouched. Rec let go of plays what was recorded.
- **One window** played in grains: Position, Size, Speed (apart from Pitch), Pitch, Grain with Tight, Normal and Smooth,
  Pan, FX Send and Level.
- **Slices**: cut the window into 2, 4, 8 or 16; each slice has its own Chance, Pitch, Retrig, Nudge, Level, FX Send and
  Rev, each with a Vary; Mute and All.
- **Space**: the library reverb (Room to Space) with Size, Decay, Tone and Return, fed by the FX Sends.
- **Mix**: Balance, then a ceiling.
- **Modulation**: one Rossler at Rate, an attenuverter on every window knob, the Space's and Balance.
- **Rec marks the loop**: the buffer never stops recording. The loop runs from the first hit after Rec is pressed (or
  one just before it) to Rec let go of, snapped to hits; Position and Size are set to it, and can be moved after.
- Position slides the window and keeps its length; Size is its length. ZOOM (key Z) zooms the close-up on the edge being
  moved; FINE and Shift make moves finer.
- **Each count keeps its own setup**: 2, 4, 8 and 16 each remember every slice's settings and the mutes, saved with
  the project. Reset Slice resets the selected slices; Clear (named for the count) clears this count only. Neither
  touches modulation or the window.
- FINE on the controller moves Position and Size about 2 ms a step, however long the recording. Hold End works from
  the controller with the window closed, and Alt held on the page.
- **SYNC** (left of Rec, on at the start, CC 88; lit in time, blinking while Logic is stopped): the loop keeps time with Logic, on the library's clock. Loops are 1, 2, 4, 8, 16 or 32 bars, whichever is nearest;
  let go of early, it records on to the bar. It follows starts, stops, cycles, jumps and tempo changes. Position steps in
  beats, Size through the same lengths. It can be turned on after recording. Off: free, as before. The beats are saved with the project.
- **Saved with the project**: every control, each slice's settings, and, frozen, the buffer itself.
- The transport, the count keys and the Grain keys work from a controller with the window closed. Picking slices and
  setting their knobs needs the window open.
- Default CCs in the fixed set (UC4 setup 15, groups HOL1 and HOL2), in panel order.

## 0.1.0

First build, from the Hold Music sketch (v9, `source/capsules/hold-music/handoff/prototype.html`), on the library from
open-starter `2c97d74`.

- **The standard input stage:** Input level and Mute, with a meter.

- **A 30 second buffer, always recording, in stereo.** Live, it passes the input through untouched.
- **Freeze** loops a part of what was just played, with Position, Size and Pitch. Moving the loop never bends the pitch.
- **The standard modulation, moved by a Rossler:** an attenuverter on every knob and fader but Input, Drift, Tempo, Trim
  and Mix, all at 0 to start. Drift is the Rossler's speed.
- **Clock:** Internal or the host's tempo, a Division, and Pulse (live ticks then held ticks).
- **Trigger:** Freeze and the zone freezes change at once, on a tick, on a hit, or on the first hit just after a tick.
  **Hits** sets how small a hit counts. **Snap** starts the loop on a hit. **Sync** keeps Size to the beat, and **Lock**
  keeps the loop on the clock's grid.
- **Zones:** three spectral zones after the buffer, each frozen on its own, with Tilt, Threshold and a level each. Off by
  default.
- **Reset** on every section with knobs, and **Reset Mod** on the Buffer and the Zones.
- Latency is always 2048 samples, with or without Zones, so the host never sees it change.
