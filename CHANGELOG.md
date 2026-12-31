# Changelog

## Unreleased

- **Lighter:** the waveform is drawn as it was with the window open, and hardly at all with it closed. That was most of what the plugin
  did, and nearly all of its slowest moments. Finding its 285 controls takes far less too. It sounds the same.
- **Linux:** a message to the panel is always sent whole. One cut short could kill the panel.

## 0.1.1

- **Light on Linux:** the panel is drawn with far less work. On Linux it could lag, and take most of a processor core.
- Two copies in a project no longer drift, or roll their Vary, together: each has its own seed.

## 0.1.0

The first release.

- **A 10 minute buffer, always recording, in stereo,** worked like a tape deck: Rec, Stop, Play, Rev, RTZ and Eject.
- **SYNC:** loops of 1, 2, 4, 8, 16 or 32 bars, in time with the DAW through starts, stops, cycles, jumps and tempo changes. Off, the
  loop is free and snaps to your hits.
- **One window** onto it: Position, Size, Speed, Pitch, Grain, Pan, FX Send, Gain and Level. Speed and Pitch don't affect each other, and hits
  stay sharp when stretched. Hold End, and ZOOM on the edge being moved. Gain
  lifts a quiet take after it is recorded, and saturates when pushed.
- **Slices:** 2, 4, 8 or 16, each with its own Chance, Pitch, Retrig, Nudge, Level, FX Send and Rev, a Vary for each, and Mute. Each
  count remembers its own setup.
- **Space:** a reverb from Room to Space, fed by the FX Sends.
- **Modulation:** one Rossler, with a MOD knob on every window knob, the Space and Balance.
- **Balance:** only the loop, or the loop and the input. While nothing plays the input is heard in full.
- **A panel that says what works:** what does nothing at the moment is dim and says why, and what is waiting for the bar blinks.
- **Saved with the project:** every control, each slice's settings and the recording itself.
- **MIDI:** default CCs for every main control, FINE on CC 99, and MIDI learn.
