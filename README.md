# Recursive Mod

Recursive's modulators as their own plugin: 8 modulators (LFO, Envelope Follower, Random, AD,
drawn Shape, Step Mod, Macro), each sending its movement out as MIDI: a CC, a 14-bit CC,
Pitch Bend or Channel Pressure. Point that MIDI at any synth or effect and MIDI-learn a knob.

Formats: VST3 (Windows) for now. AU and AUv3 (for hosts like AUM) are planned.

## Install (Windows)

1. Open `build\plugin\RecursiveMod_artefacts\Release\VST3\`.
2. Copy the folder **Recursive Mod.vst3** into `C:\Program Files\Common Files\VST3`
   (Windows asks for permission: click Continue).
3. Start your DAW and let it rescan plugins.

## Using it in Cubase 11

1. **Add it:** Project > Add Track > Instrument, and pick **Recursive Mod** (under "Recursive").
2. **Pick a modulator:** click a MOD tab, choose a Type (for example LFO). On the right, under
   MIDI OUTPUT, it shows what it sends (by default Mod 1 = CC 20 on channel 1, Mod 2 = CC 21, and so on).
3. **Make a MIDI track** for the synth or effect you want to move: Project > Add Track > MIDI.
   - In the Inspector (left side), set **Input Routing** to **Recursive Mod**.
   - Set **Output Routing** to the synth or effect you want to move.
   - Click the track's **Monitor** button (the speaker icon) so the MIDI flows through.
4. **Learn the knob:** in Recursive Mod, click **LEARN** on the modulator you want (now only that one
   sends). In your synth, turn on its MIDI Learn and click the knob you want to move. As soon as it
   moves, turn MIDI Learn off in the synth, and click LEARN again in Recursive Mod to stop learning.
5. Repeat for the other modulators, each with its own CC number.

### Playing notes into the same synth
Cubase's **"All MIDI Inputs" only means your MIDI keyboards and ports**, never a plugin's MIDI output,
so Recursive Mod has to be picked by name. Two ways to keep playing notes too:

- **A. Two tracks into one synth (simplest).** Leave the synth's own track as it is (input = All MIDI
  Inputs, your notes and parts play as usual). The extra MIDI track from step 3 (input = Recursive Mod,
  output = that synth, Monitor on) adds the modulation. Cubase lets any number of MIDI tracks play the
  same synth.
- **B. Play through Recursive Mod.** Give Recursive Mod's own instrument track input = All MIDI Inputs
  and switch on its Monitor (or record-enable). Switch on **MIDI THRU** in Recursive Mod: your notes now
  come out of it together with the CCs, so the synth's track only needs input = Recursive Mod.
  Leave **NOTES RETRIGGER** off (the default) so the modulators keep running freely while you play.

Tips
- **Envelope Follower:** it listens to the plugin's side-chain input. In the Recursive Mod window's
  top bar in Cubase, switch on side-chain, then send the audio track you want to follow to it
  (the track's Sends > Recursive Mod - Sidechain).
- **Notes Retrigger** (off by default: the modulators run freely). Switch it on and MIDI notes restart
  the LFO, AD, Shape and Step Mod (when Timing is Free) and play Shape's One-Shot mode. Put MIDI notes
  on Recursive Mod's own instrument track to use that.
- **Presets** (the row under the title): click the name for the list, `<` `>` to step through, **Save** to keep your
  own. There are 30 factory presets in themes (Filter & Tone, Pan & Level, Pitch, Rhythm, Chaos & Drift, Follow & Macro,
  Note Envelopes, Showcase), and they use the usual CC numbers (74 cutoff, 71 resonance, 10 pan, 11 expression, 7 volume...)
  so they work on most synths straight away; change the CC number if yours differs. A preset holds all eight modulators
  (settings, outputs, curves, steps). A dot after the name means you changed it since loading. Loading one is one Undo step.
  It never touches MIDI Thru or "When the DAW is stopped"; only the two *Note Envelopes* presets switch Notes Retrigger on.
  Your own presets are files in `Documents\RecursiveMod\Presets` (you can copy them to another PC).
- **Undo / Redo:** the buttons at the top, or Ctrl+Z and Ctrl+Y (Ctrl+Shift+Z) while the window has
  focus. Every knob, menu and switch change and every drawn curve or step edit is one step.
- **Min / Max** limit how far the CC moves. Min above Max flips it upside down.
- **14-bit CC** and **Pitch Bend** move in 16384 small steps instead of 128: smoother, if the
  target supports it.
- Everything is automatable in Cubase, including each modulator's Macro knob.

## Standalone app
Recursive Mod also comes as a stand-alone program (`Recursive Mod.exe`). Open **Options > Audio/MIDI Settings**:
pick your audio device (on Windows choose **ASIO** under *Audio device type*) and, under *MIDI output*, the port that
should receive the modulation. Other programs see it as a MIDI input. On Mac and Linux it also creates its own port,
**Recursive Mod Out**. The audio input feeds the envelope followers; no sound comes out.
