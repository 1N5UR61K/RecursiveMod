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

Tips
- **Envelope Follower:** it listens to the plugin's side-chain input. In the Recursive Mod window's
  top bar in Cubase, switch on side-chain, then send the audio track you want to follow to it
  (the track's Sends > Recursive Mod - Sidechain).
- **MIDI notes retrigger** the LFO, AD, Shape and Step Mod (when Timing is Free) and play Shape's
  One-Shot mode. Put MIDI notes on Recursive Mod's own instrument track to use that.
- **Min / Max** limit how far the CC moves. Min above Max flips it upside down.
- **14-bit CC** and **Pitch Bend** move in 16384 small steps instead of 128: smoother, if the
  target supports it.
- Everything is automatable in Cubase, including each modulator's Macro knob.
