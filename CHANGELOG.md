# Changelog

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
