# Recursive Mod: notes for Claude Code (read at the start of every session)

## About the owner
- Music producer and sound designer with **no programming background**. Uses Windows, GitHub Desktop and
  Cubase Pro 11. Plans to join the Apple Developer Program and release the apps there too.
- Wants Claude to make all technical decisions and just get on with it. Plain language, no jargon;
  numbered click-by-click steps when the owner has to do something.
- Build and test before saying something works. Say honestly what couldn't be tested (e.g. inside Cubase).

## What this is
**Recursive Mod** (started 9 Dec 2026): the modulation part of **Recursive** (`../strata fx/StrataFX`) as its
own plugin. 8 modulators (Recursive has 4): Off / LFO / Envelope Follower / Random / AD / Shape / Step Mod /
Macro. Each one sends its value out as **MIDI**: CC (0-119), 14-bit CC (CC 0-31 + 32), Pitch Bend or
Channel Pressure, on a chosen channel, scaled between Min and Max. No audio comes out.
- Why MIDI CC: the owner's Cubase 11 has no built-in modulators. The end goal is mainly AUv3 for hosts like
  AUM on iPad, where MIDI CC is how modulation tools work. A "host plugin that loads other plugins" was
  discussed and set aside.
- Formats: **VST3 + Standalone** (Standalone added 19 Dec at the owner's request). Later: AU, then AUv3.
- **Standalone** (`plugin/StandaloneApp.cpp`, JUCE 8.0.17-security, `JUCE_ASIO=1`): JUCE's standard window, audio input kept open
  (envelope followers; main input bus is on by default only in the standalone). MIDI goes out through the output chosen in
  Options > Audio/MIDI Settings (how Sourceweaver does it) AND through a virtual port "Recursive Mod Out" (macOS/Linux built in;
  Windows only if the virtualMIDI driver / loopMIDI is installed: `plugin/WinVirtualMidi.*`, copied from vox2midi). Windows has no
  built-in virtual MIDI. Not tested on Windows / with real ports (Linux container has no ALSA sequencer).
  `AU_MAIN_TYPE kAudioUnitType_MIDIProcessor` is already set for when AU is switched on.
- Built as an **instrument with MIDI output** (IS_SYNTH, NEEDS_MIDI_OUTPUT): that's how Cubase lets other
  MIDI tracks take its MIDI as input. Buses: stereo output (always silent), main input (off by default) and a
  **Sidechain** input that feeds the envelope followers (falls back to the main input).
- Plugin code `Rmod`, manufacturer `Srcy`, company "Recursive", bundle id `com.sourcery-audio.recursivemod`.
  Never change these (DAW sessions would lose the plugin).

## How it works
- `core/` (JUCE-free, reusable for AUv3):
  - `mod/modulators.*`: **copied from Recursive** (only the `module.h` include removed). Fix bugs in both.
  - `out/midi_out.h`: `OutputMapper` turns 0..1 into MIDI bytes and sends only when the value changes.
- `plugin/PluginProcessor.*`: runs every modulator every 64 samples (`kStep`), so at most one message per
  modulator per 64 samples. MIDI note-ons retrigger (same rules as Recursive). **Learn** (`setLearn`): only
  that slot sends, and everyone resends their value when it changes. Globals: `thru` (MIDI Thru), `retrig`
  (Notes Retrigger, v0.1.1; default **off** since v0.1.3: owner wants free running by default), `stopped` (Keep Running / Hold; Env Follower and Macro always run).
- **Cubase gotcha (owner, 10 Dec 2026):** a MIDI track set to "All MIDI Inputs" does NOT receive plugin MIDI
  outputs (only hardware ports), so Recursive Mod must be chosen by name. To also play notes: a second MIDI
  track into the same synth, or play through Recursive Mod with MIDI Thru (README "Playing notes...").
- Parameter IDs (never rename): `mod1_..mod8_` + Recursive's names (`type, sync, rate, note, wave, shape, phase,
  rndph, atk, rel, thresh, gain, model, speed, curve, skew, oneshot, snap, grid, steps, slope, slamt, macro`)
  plus output `out, ch, cc, min, max`; globals `thru`, `stopped`. Choice lists may only grow at the end.
  Recursive's `bip` (Unipolar/Bipolar) was left out: Min/Max does that job here.
- Drawn shapes / steps: state child `MODDATA` (same format as Recursive).
- **Undo / redo (v0.1.3)**, like Recursive: `RmodProcessor::undoManager`; every UI gesture on a parameter
  (`parameterGestureChanged`, `ParamAction`) and every `commitModData` (`ModDataAction`) = one step. DAW automation
  is not recorded; loading a state clears the history. Header Undo / Redo buttons + Ctrl+Z / Ctrl+Y / Ctrl+Shift+Z
  (`RmodView::keyPressed`, window must have focus). LEARN is not undoable (not a parameter).
- **Presets (v0.1.4)**, modelled on phraseFlow's: `plugin/Presets.*` = factory list (**append-only**, saved sessions remember
  the index; plain data: `Slot` = which `modN_` params, Shape curve preset, step levels; unlisted slots reset to Off; optional
  `retrig`) + user presets = apvts state XML in `Documents/RecursiveMod/Presets/*.rmpreset` (without thru/stopped/uiWidth).
  `RmodProcessor::loadFactory/loadUserPreset/saveUserPreset` -> `applyPreset` = ONE undo step (ParamAction + ModDataAction).
  A preset covers `mod1_..mod8_*`, MODDATA and (only when listed) `retrig`; never `thru`/`stopped`. `presetName/presetIndex/
  presetDirty` are saved in the state (old sessions load as an edited "Init"). Preset row under the header (`RmodView::kH` = 658).
  Ideas came from Live 12's LFO / Shaper MIDI / Envelope MIDI and Model:Cycles' LFO setup (wave, speed x multiplier, depth,
  reset on note = our Notes Retrigger, start phase). Test app: `presetChecks()` (`setUserFolderForTests` keeps it out of Documents).
- UI (`plugin/ModPanel.*`, `PluginEditor.*`): 8 tabs (type, output, live bar), left = Recursive's slot editor,
  right = `OutputPanel` (Send as, channel, CC menu with common CC names, Min/Max, live value, LEARN,
  how-to text). Synced timing: the Rate knob's place shows a knob on `note` (choice param, labelled "Rate"),
  not a menu (owner's request, v0.1.2). Footer shows the help text of whatever the mouse is over. Laid out at 880x624
  (`RmodView::kW/kH`) and scaled; fixed aspect ratio, 60-300%. `Theme.h` copied from Recursive.
  Software renderer forced (Direct2D lost text in Recursive on the owner's PC). Never copy `theme::`
  colours into file-level constants (start-up order: they can come out empty).

## Building (Windows)
- Configure (uses the JUCE 8.0.4 copy already on disk, no download):
  `cmake -B build -A x64 -T ClangCL "-DFETCHCONTENT_SOURCE_DIR_JUCE=C:/Users/Francisco/Desktop/plugZ/strata fx/StrataFX/build/_deps/juce-src"`
  (cmake.exe is inside Visual Studio: `C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`).
  Never pin a Visual Studio version.
- Build: `cmake --build build --config Release --target RecursiveMod_VST3 RecursiveModTest`
- VST3: `build/plugin/RecursiveMod_artefacts/Release/VST3/Recursive Mod.vst3`
- **Test:** run `build/tools/RecursiveModTest_artefacts/Release/RecursiveModTest.exe` from a scratch folder:
  checks the MIDI output (ranges, channels, 14-bit, pitch bend, learn, hold, thru, retrigger, side-chain
  envelope, save/load) and writes `ui_1..8.png` screenshots. Exit code = number of failures.
- No git on PATH: the owner commits with GitHub Desktop.

## Open items
1. v0.1 routing confirmed working in Cubase 11 when the input is set to Recursive Mod by name. v0.1.1 (Notes
   Retrigger switch + the two note setups) awaiting the owner's test; MIDI Learn and side-chain still untested.
2. `.github/workflows/build.yml` (added 10 Dec 2026): Windows VST3 + runs RecursiveModTest; macOS universal
   VST3 (unsigned, untested on a Mac). Downloads appear under each run's "Artifacts". First run not yet seen.
3. Later: AU (switch on in FORMATS + add `RecursiveMod_AU` to the macOS CI job), AUv3 for AUM.
