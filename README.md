# SHEFFIELD 4X4 — UK Bassline Synthesizer (VST3)

A free, open-source bassline synth for Windows 10 + Ableton Live 12 Lite.
Black, charcoal and neon-green interface with green waveform displays, 2 oscillators + sub, 24 dB filter, envelopes, LFO,
distortion, delay, reverb, a 4x4 step sequencer and 12 UK bassline presets.

You do not need to know programming. Pick ONE of the two build routes below.

---------------------------------------------------------------------
## ROUTE A — Build in the cloud with GitHub (nothing big to install)

1. Make a free account at https://github.com  (Sign up).
2. Click the **+** (top right) > **New repository**. Name it `sheffield-4x4`,
   choose **Public** (free build minutes are unlimited for public repos),
   click **Create repository**.
3. On the new empty repo page click **uploading an existing file**.
4. Unzip this project on your PC. Open the unzipped folder, select EVERYTHING
   inside it (including the `.github` and `Source` folders) and drag it into the
   browser window. Wait for the upload bar, then click **Commit changes**.
   (If `.github` is not visible: in File Explorer, View > Show > Hidden items.)
5. Click the **Actions** tab. A job called "Build SHEFFIELD 4X4" starts by itself.
   Wait ~10-15 minutes until it has a green tick.
6. Click the finished job, scroll to **Artifacts** and download
   `SHEFFIELD-4X4-Windows-VST3`. Unzip it.
7. Right-click `install_vst3.bat` > **Run as administrator**.

## ROUTE B — Build on your own PC (all free tools)

Install these three things once (accept the default options):
1. **Visual Studio 2022 Community** — https://visualstudio.microsoft.com/vs/community/
   In the installer tick the workload **"Desktop development with C++"**, click Install
   (several GB, ~30 min).
2. **Git for Windows** — https://git-scm.com/download/win
3. **CMake** — https://cmake.org/download/  (Windows x64 Installer).
   On the options screen choose **"Add CMake to the system PATH for all users"**.

Restart the PC, then:
1. Unzip the project somewhere simple, e.g. `C:\SHEFFIELD4X4` (avoid very long paths).
2. Double-click **build_windows.bat**. The first run downloads JUCE and compiles
   everything (5-15 minutes). Wait for "SUCCESS!".
3. Right-click **install_vst3.bat** > **Run as administrator**.

---------------------------------------------------------------------
## Using it in Ableton Live 12 Lite

1. Open Live > **Settings > Plug-Ins**. Make sure **"Use VST3 System Folders"** is **On**,
   then press **Rescan**.
2. In the Browser (left) open **Plug-Ins** and find **SHEFFIELD 4X4**.
3. Drag it onto a **MIDI track** (create one with Ctrl+Shift+T).
4. Press a MIDI key or draw notes in a clip. Bass notes around C1–C2 (MIDI 24–48) work best.
5. Use the arrows or the menu at the top to choose a preset.

### The step sequencer
* Switch **SEQ ON**, then HOLD a key: the lowest key you hold is the root note.
* 16 steps (4x4) = sixteenth notes. Click a number to turn a step on/off.
* Under each step is a pitch bar (−24…+24 semitones). Double-click it to reset to 0.
* **GATE** = note length. At 100% notes are tied together (slides when MONO is on).
* It follows Ableton's tempo and transport.

### Other tips
* **MONO** + **GLIDE** = classic bassline slides.
* LFO **SYNC** locks wobbles to the song tempo (1/8, 1/16, triplets…).
* **SAVE / LOAD** store your own presets as `.s4x4` files in
  *Documents\SHEFFIELD 4X4 Presets*.
* Everything can be automated in Ableton.

---------------------------------------------------------------------
## Troubleshooting

| Problem | Fix |
|---|---|
| Not in Ableton's list | Run `install_vst3.bat` **as administrator**, then Settings > Plug-Ins > Rescan. Check the folder `C:\Program Files\Common Files\VST3\SHEFFIELD 4X4.vst3` exists. |
| No sound | The track must be a MIDI track with the plugin on it. With **SEQ ON** you must hold a key. |
| `git`/`cmake` not found | Install them (Route B) and run the .bat again. |
| Build error | Open an issue or copy the first red "error" line; usually Visual Studio's C++ workload is missing. |

## Project layout
```
CMakeLists.txt            build recipe (downloads JUCE automatically)
build_windows.bat         one-click local build
install_vst3.bat          copies the plugin into Windows' VST3 folder
.github/workflows/        cloud build (Route A)
Source/Parameters.h       every knob/menu/button (the parameter list)
Source/Synth.h            sound engine: oscillators, filter, envelopes, LFO, voices
Source/Presets.h          the 12 factory presets (edit/add your own here!)
Source/PluginProcessor.*  audio + MIDI + sequencer + effects chain
Source/PluginEditor.*     the window
Source/LookAndFeel.h      colours and knob drawing (Theme block at the top: change the green here)
```

## Licence note
Built on JUCE (https://juce.com), used here under its AGPLv3 open-source licence.
You may use and share this project as long as the source stays open under AGPLv3.
Selling a closed-source version needs a JUCE commercial licence.
