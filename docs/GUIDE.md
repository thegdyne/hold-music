# Hold Music: how to play it, and how it works

It’s a tape deck that is always recording. Press **REC** on something you like and it becomes a loop, in time with your DAW, the software you record in. Then slow it down, turn it round, or cut it into slices and give each one its own behaviour.

![The Hold Music panel](images/panel.png)

It needs sound coming in.

- **To turn a knob or fader,** drag it up or down. Hold Shift for fine movement. Double-click it to put it back.
- **To type a value,** double-click the control’s name or number, type, and press Enter.
- **If a control is dim,** it does nothing at the moment. Move it and the screen says why.
- **If something blinks,** it’s waiting, usually for your DAW.
- **The line at the top of the screen** always says what it’s doing and what to press next.

## Set it up

In most DAWs, put it on the track you want to loop, like any other effect. **In Logic** it goes on a track of its own and listens through the side chain: [three steps in the README](../README.md#set-it-up).

In the standalone app, put headphones on, then go to **Options**, **Audio/MIDI Settings**, and untick **Mute audio input**.

## Make a loop

It opens recording, with **SYNC** on.

**With a DAW:**

1. Check **REC** is lit. Stopping your DAW turns it off, so press it again if you’ve already had a run.
2. Start your DAW from the beginning of the part you want.
3. Press **REC** near the end of the part. It loops, in time.

You don’t have to be exact. The loop is 1, 2, 4, 8, 16 or 32 bars, whichever is nearest. Press a little early and it records on to the bar. Press a little late and it goes back to it.

<img src="images/guide-rec.svg" width="400" alt="REC pressed just before bar 8 ends records on to the bar line. Pressed just after, the loop goes back to it. Both loops are 8 bars">

**Without one,** or with the DAW stopped:

1. Press **EJECT**, to start from nothing.
2. Play. The loop starts at your first hit, not when you pressed the button.
3. Press **REC** on the beat where it should come round again.

While the loop plays, you only hear the loop. Press **STOP** and you hear yourself again.

**For another take,** press **REC** within a beat before the part, and again near its end. The loop goes quiet while you record. There’s no overdubbing: a new take doesn’t add to the old one.

## Bend it

1. Turn **Speed** down to 0.50x. It’s half as fast, at the same pitch. Below 0 it goes backwards, and at 0 it holds still on one moment.
2. Turn **Pitch**. It’s higher or lower, at the same speed.
3. If drums sound smeared, press **TIGHT**. If a voice or a held note sounds choppy, press **SMOOTH**.
4. When you’re done, double-click **Speed** and **Pitch**. Don’t use **RESET** on **Window**: it puts **Position** and **Size** back too, so **you lose the loop**.

## Slice it

1. With a loop playing, press **8** under **CUT INTO**. It sounds the same, but there are now eight slices.
2. Press slice **3**, or click it on the screen. The knobs below now belong to that slice only.
3. Turn **Retrig** to 4. Its first quarter plays four times.
4. Press slice **5**, then the **REV** in the slices row, not the one in the transport. It plays backwards in its place.
5. Press slice **7** and turn **Chance** to 50%. Half the time it isn’t there.
6. Press **ALL** and turn the small **VAR** knob beside **Pitch** up a little. Now every slice comes out at a slightly different pitch each time round.

<img src="images/guide-slices.svg" width="400" alt="One loop cut into four. As recorded, then with one slice retriggered, one reversed and one nudged late">

**CLEAR 8** puts all eight back to plain. Pressing **8** again takes the slicing off but keeps your settings for when you come back. **2**, **4**, **8** and **16** each remember their own, so you can jump between four versions of the same loop.

## How it fits together

<img src="images/guide-signal-flow.svg" width="400" alt="Signal flow: the input is always recorded. The window plays a part of the recording, through the slices, then Gain, Pan and Level, with a send to Space. Balance sets the loop against the input">

### The recording and the window

**The recording never stops,** even while a loop is playing. It’s the last ten minutes of whatever came in. **REC** only marks where the loop begins and ends.

**The window** is the part you hear. The strip along the top of the screen is the whole recording, with a box where the window is. Below it is a close-up.

After a new take, the old one is still in the strip, to the left, until it’s ten minutes old or you press **EJECT**.

- **Position** slides the window along, keeping its length.
- **Size** sets its length.
- **Or drag its ends** in the close-up.
- **HOLD END** keeps the end still while **Position** moves the start. Holding Alt does the same.
- **ZOOM** goes right in on the edge you’re moving.

### The transport

- **SYNC** keeps the loop with your DAW through stops, starts and changes of tempo. When the DAW stops, so does the loop, and it comes back in on its bar when the DAW does. Off, the loop runs free.
- **IN MUTE** silences what comes in, so it isn’t heard or recorded.
- **REC**, **STOP**, **PLAY** and **REV** work one at a time.
- **RTZ** goes back to the loop’s start: on the next bar if you’re in time with a DAW, straight away if not.
- **EJECT** empties the recording and starts again. There’s no undo.

**A loop only has beats if your DAW was playing when you recorded it.** Without them it plays free, even with **SYNC** lit.

With them, some knobs move in steps, to stay in time. **Speed** goes 0, 0.25, 0.5, 1 and 2, either way. **Size** goes 1, 2, 4, 8 bars and up, or in beats below a bar. **Position** goes a beat at a time. Turn **SYNC** off and they’re smooth again.

### Speed and Pitch

On tape, slower means lower. Here they’re separate, because the loop is played in **grains**: short, overlapping pieces, each at the right pitch, laid out closer together or further apart. That’s called granular stretching.

**Grain** is how long the pieces are, and **TIGHT**, **NORMAL** and **SMOOTH** are three good places for it. Short suits drums. Long suits voices and pads. It does nothing at **Speed** 1, **Pitch** 0 and the tempo you recorded at, because then you’re hearing the recording itself.

### The slices

| Knob | What it does to the slice |
| --- | --- |
| **Chance** | How likely it is to play, each time round |
| **Pitch** | Higher or lower, on top of the window’s **Pitch** |
| **Retrig** | Repeats its start 2, 3, 4 or 8 times |
| **Nudge** | Starts it early or late, by up to half a slice |
| **Level** | How loud it is |
| **FX Send** | Sends more of it to **Space** |
| **REV** | Plays it backwards |

**VAR**, on all but **Chance**, is how much that setting changes by itself from round to round. It leans towards small changes. For **Retrig** and **REV** it’s how often.

- **Nothing is selected when you first cut,** so pick a slice before you turn anything.
- **To pick several,** hold Shift. **ALL** picks every one.
- **MUTE** mutes what’s picked. On the screen, Alt-drag across slices to mute several.
- **UNSELECT** picks none, **INVERT** swaps to the others, and **RESET SLICE** puts back only what’s picked.

### Level, Space and Balance

- **Gain** lifts a take that came in quiet, by up to 36 dB. Once it’s at full level it gets crunchier, not louder. **Level** comes after it, so you can have it crushed and quiet.
- **Space** is a reverb with seven types. It’s silent until something is sent to it: turn up **FX Send** on the window, on a slice, or both.
- **Balance** is all loop at the top, loop and input in the middle, all input at the bottom. It only counts while a loop plays. The rest of the time you hear yourself in full.

## Let it move by itself

Beside most knobs is a small one marked **MOD**. Turn it up and that control starts to drift either side of where you set it. Left of noon, it goes the other way.

They all follow the dot under **MODULATION** on the screen. It’s the Rössler system, three equations that make one smooth loop which is never quite the same twice. **Rate** is how fast: about seven seconds a turn to begin with. Each control follows a different point on the loop, so neighbours move nearly together, and ones further apart don’t.

**A little goes a long way.** 100% is the control’s whole range. On **Pitch**, 5% is already up to two semitones either way.

**RESET MOD** puts a section’s small knobs back to 0.

## Three to try

Make a loop first. Before each one, clear up: if a **CUT INTO** number is lit, press **CLEAR**, then that number. Press **NORMAL**, and **RESET MOD** on **Window**. Double-click any knob or fader you moved.

**Never the same bar twice.** Use a bar or two of drums. Press **16**, then **ALL**. Turn **Chance** to 90%, and the **VAR** knobs beside **Retrig** and **REV** to about 15%. It keeps the beat and changes the details.

**A bed to play over.** Use a chord or a few long notes. Set **Speed** to 0.25x and press **SMOOTH**. Turn the window’s **FX Send** to 60%, and pull **Balance** down to the middle. The loop becomes a slow wash, and you can hear yourself on top of it.

**Stuck on a word.** Use a voice. Turn **SYNC** off. Press **SMOOTH**, set **Speed** to 0, and turn its **MOD** to 10%. It holds on one sound, then creeps forwards and back over it. **RTZ** takes you back to the start of the loop. Turn **SYNC** on again afterwards.

## Saving

**The recording is saved with your project,** and comes back as you left it. Three things to know:

- **It has to be a loop when you save,** playing or stopped. If **REC** is lit, the settings are saved but the sound isn’t.
- **It saves the whole recording, not only the loop.** That’s about 11 MB a minute, so ten minutes adds over 100 MB. Pressing **EJECT** before the take you want keeps it small.
- **There’s one recording.** To keep a loop you like before moving on, record the output onto a track.

## If you get lost

- **The loop is the wrong length:** there are no 3, 5 or 6 bar loops with **SYNC** on. Between 4 and 8, it goes back to 4 if you press before bar 6 is up, and records on to 8 after that. For other lengths, turn **SYNC** off.
- **It says it has no beats:** your DAW wasn’t playing when you recorded. Start it, then take it again.
- **I can’t hear the loop:** is **PLAY** or **REV** lit? Then check **Level** and **Balance**.
- **I can’t hear myself:** bring **Balance** down to the middle.
- **I hear everything twice, in Logic:** set the track you’re looping to **No Output**.
- **It’s recording silence:** **IN MUTE** is on. In Logic, check the side chain.
- **Pressing PLAY in my DAW doesn’t start it:** it only restarts what the DAW stopped. If you pressed **STOP** here, or stopped the DAW while **REC** was lit, press **PLAY** here.
- **I pressed RESET and the loop went:** it’s still in the recording. Drag the ends of the window back in, or take it again.

**From the keyboard:** Space plays and stops, R is **REC**, Z is **ZOOM**. The arrows pick slices, and M mutes the one you’re on.

**From a MIDI controller:** press **CC** at the top to see each control’s number. Right-click a control to change it. While **FINE** is held, knobs move in fine steps.

## Where it came from

It began as one part of [Sloth No More](https://github.com/thegdyne/sloth-no-more), the four-second **Freeze**, taken out and made into an instrument of its own. The reason to do it was saving: a loop you’ve caught ought to be there when you open the project tomorrow.

It went through a lot of versions. One had three windows playing at once. That was hard to follow, so it came down to one window, and the slices took over the job of making a loop interesting. The transport is modelled on old tape decks, because everybody already knows how to work one.

Two ideas took some finding. A buffer that’s always listening is a fine thing, but it doesn’t tell you where the loop is, so **REC** became a marker instead of a switch. And setting the end of a loop by hand was slow and never quite right. That’s why the clock is underneath everything, and why you can press **REC** a little early or a little late and still be in time.
