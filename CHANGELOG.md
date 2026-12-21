# Changelog

## 0.1.0

First build, from the Hold Music sketch (v4, `source/capsules/hold-music/handoff/prototype.html`).

- **A 30 second buffer, always recording, in stereo.** Live, it passes the input through untouched.
- **Freeze** loops a part of what was just played, with Position, Size and Pitch. Moving the loop never bends the pitch.
- **Drift:** a Rossler attractor, moving Position and Size through their attenuverters.
- **Clock:** Internal or the host's tempo, a Division, Pulse (live ticks then held ticks), and Quantise for the freezes.
- **Zones:** three spectral zones after the buffer, each frozen on its own, with Tilt, Threshold and a level each. Off by
  default.
- **Reset** on every section with knobs, and **Reset Mod** on the Buffer.
- Latency is always 2048 samples, with or without Zones, so the host never sees it change.
