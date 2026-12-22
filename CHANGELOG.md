# Changelog

## Unreleased

Rebuilt from the Hold Music sketch v25 (`source/capsules/hold-music/handoff/prototype.html`): Sloth No More's freeze,
on its own, with three windows. Library and framework from open-starter `starter-capsule-data`.

- **A 10 minute buffer, always recording, in stereo.** Live, it passes the input through untouched.
- **Freeze** keeps what was just played. **Clear** empties the buffer and lets go of Freeze.
- **Three windows** on the frozen buffer, each with Position, Size, Pitch, Speed, Grain, Pan and Level, On, Play and Rev,
  and an engine: **Clean** (Speed changes the time and keeps the pitch, hits stay sharp and on time) or **Grain**.
  Window 1 plays the whole buffer; 2 and 3 start small and silent.
- A window loops exactly its length, with a 10 ms join.
- **Play** stops every window and starts them again together. **Hold End** moves the start and keeps the end.
- **FINE** for every knob, and for the edges on the screen: the whole buffer and a close-up of the edge being moved.
  Edges can be dragged.
- **The standard modulation, moved by a Rossler:** an attenuverter on every window knob and fader, all at 0. Rate is
  the Rossler's speed. **Balance** goes from the input to the windows.
- **Frozen, the buffer is saved with the project** and comes back frozen where it was left, at any sample rate.
- Reset and Reset Mod for each window, Reset for the mix.
- No latency. Zones, Clock and Trigger are gone.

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
