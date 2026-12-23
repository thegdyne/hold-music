# Hold Music

A 10 minute buffer that never stops listening, worked like a tape deck, by Rumination Lab. Press Rec on something you like and it
becomes a loop, in time with your DAW. Then slow it down, reverse it, pitch it, cut it into slices and give each slice its own
behaviour.

![The Hold Music panel](docs/images/panel.png)

For macOS (AU and VST3), Windows and Linux (VST3 and a standalone app). Free and open source.

## Install

### macOS 11 or newer, Apple Silicon or Intel

Paste this into Terminal, then quit and reopen your DAW:

```bash
curl -fsSL https://raw.githubusercontent.com/thegdyne/hold-music/main/scripts/install-mac.sh | bash
```

It installs the AU and the VST3 for you only, with no password. Logic uses the AU; Ableton and Bitwig
can use the VST3. The plugin isn't signed by Apple. If you download the zip with a browser instead,
macOS will block it until you clear that.

### Windows 10 or 11, 64-bit

1. Download the Windows zip from the
   [latest release](https://github.com/thegdyne/hold-music/releases/latest). Right-click it,
   Properties, tick Unblock, then extract it.
2. Copy `Hold Music.vst3` into `C:\Program Files\Common Files\VST3` and rescan in your DAW, or
   run `Hold Music.exe` on its own.

It isn't signed. If Windows warns you, press More info, then Run anyway. The window needs Microsoft's
WebView2, which Windows 11 includes.

### Linux (x86_64, glibc 2.38 or newer: Ubuntu 24.04, Mint 22, Fedora 40)

From the [latest release](https://github.com/thegdyne/hold-music/releases/latest):

- **Ubuntu and Mint:** install the `.deb`, which has the standalone app and the VST3:
  `sudo apt install ./hold-music_0.1.0_amd64.deb`
- **Other systems, for Bitwig and the like:** unpack the VST3 into `~/.vst3`:
  `mkdir -p ~/.vst3 && tar -xzf hold-music-0.1.0-vst3-linux.tar.gz -C ~/.vst3`.
  The window needs WebKitGTK 4.1 (`webkit2gtk4.1` on Fedora).

## Set it up

**In Bitwig, Ableton and most DAWs,** put it on the track you want to loop, as you would any effect.

**In Logic** it is a MIDI-controlled effect, so that a controller can work it. It goes on a track of its own and listens to
yours through the side chain:

1. Make a new software instrument track. In its Instrument slot, choose **AU MIDI-controlled Effects**, **Rumination Lab**,
   **Hold Music**.
2. In the plugin window's header, set **Side Chain** to the track you want to loop.
3. Set that track's output to **No Output**, so you hear it through Hold Music only. If you leave it on, you hear it twice while
   recording, and it carries on over the loop.

## Make a loop

It opens recording, with **SYNC** on.

1. Start your DAW from the beginning of the part you want.
2. Press **REC** near the end of the part. The loop is the nearest of 1, 2, 4, 8, 16 or 32 bars: a little early and it
   records on to the bar, a little late and it goes back to it. It plays straight away, in time.
3. For another, press **REC** just before the part and again near its end.
4. Turn **Speed** and **Pitch**. They don't affect each other.
5. Press **8** under Cut Into, pick a slice, and turn its **Retrig** or **Pitch**.

Save your project and the loop is saved in it.

A control that does nothing at the moment is dim. Move it and the screen says why. One that blinks is waiting, usually for the
next bar.

## The controls

- **Input:** the level going in, with a meter. Double-click it for 0 dB.
- **Transport:** **SYNC**, **IN MUTE** (silences the input, so it isn't heard or recorded), **REC**, **STOP**, **PLAY**, **REV**, **RTZ** (back to the loop's start) and **EJECT** (empties the
  buffer and records again). Space plays and stops, R records.
- **SYNC** keeps the loop in time with your DAW through starts, stops, cycles and tempo changes. When your DAW stops, so does the
  loop, and it plays again from its bar when your DAW does. Off, the loop is free: it runs from your first hit to the hit you let go on.
  A loop recorded while your DAW was stopped has no beats, and stays free.
- **Window**, the part of the buffer you hear: **Position**, **Size**, **Speed** (-2 to 2, 0 holds one spot), **Pitch**, **Grain**
  (Tight, Normal or Smooth stretching), **Pan**, **FX Send**, **Gain** and **Level**.
  - **Gain** brings up a take that came in quiet, by up to 36 dB. Past full level it saturates: crunchier, not louder. Level
    comes after it, so you can have it crushed and quiet.
  - **Hold End** keeps the end still while Position moves the start. Holding Alt does the same.
  - **ZOOM** goes right in on the edge you are moving.
  - You can drag the loop's start and end on the screen.
- **Slices:** cut the loop into 2, 4, 8 or 16. Each slice has its own **Chance**, **Pitch**, **Retrig**, **Nudge**, **Level**, **FX
  Send** and **Rev**, and a **VAR** beside all but Chance for how much it changes from round to round. Shift-click picks several, **All** picks
  every one, **Mute** mutes them. Each count remembers its own setup.
- **Space:** a reverb, from Room to Space, for what the FX Sends give it.
- **Modulation:** the small **MOD** knob beside a control says how far the chaos on the screen moves it. **Rate** is how fast.
- **Balance:** only the loop at the top, the loop and the input in the middle. It works while a loop plays; the rest of the time you
  hear the input in full.
- **FINE** (CC 99): while it is held, the knobs on your MIDI controller move in fine steps.

Hold Shift while dragging for fine control, and double-click to send a control to its neutral point.
Double-click a control's name or number to type a value. Right-click a control to learn a MIDI CC.
Every control, its range and default: [docs/CONTROLS.md](docs/CONTROLS.md). Default CCs:
[source/capsules/hold-music/midi-map.json](source/capsules/hold-music/midi-map.json).

## Build it

It is a JUCE plugin made from [Open Starter](https://github.com/thegdyne/open-starter) and
[Pamplejuce](https://github.com/sudara/pamplejuce).

- macOS: `scripts/build-local.sh` builds and installs the AU and the VST3, and validates the AU.
  `scripts/package-mac.sh` makes the release zip.
- Tests: `scripts/auto-test.sh` tests every push to `hold-music-next` on your own Mac: the unit tests, then the plugin played in a
  test host.
- Linux: [docs/LINUX.md](docs/LINUX.md), or `scripts/release.sh` for the `.deb` and the tarball.
- Windows: `.github/workflows/windows.yml`, run by hand from the Actions tab.
- How the code works: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Contributing:
  [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence

[AGPL-3.0](LICENSE).
