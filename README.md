# Jamaican Smoke Delay

**0.5.1 alpha** · Windows x64 · Stereo VST3

Play the echoes like an instrument. Ride Feedback into self-oscillation, sweep the stepped high-pass filter, and turn Smoke to darken and compress the repeats. Two dispersive spring lines add a metallic tail.

[Download the Windows alpha](https://github.com/mba707/jamaican-smoke-delay/releases/download/v0.5.1-alpha/JamaicanSmokeDelay-0.5.1-alpha-win64.zip)

![Jamaican Smoke Delay editor](preview/editor.png)

## Install in REAPER

1. Quit REAPER and extract the release ZIP. The alpha is unsigned.
2. Copy only **JamaicanSmokeDelay.vst3** into `%LOCALAPPDATA%\Programs\Common\VST3`. Create the folder if necessary. Keep just one copy in your plug-in paths.
3. Open REAPER and search Track FX for **Jamaican Smoke Delay**. If missing, add that folder under Preferences > Plug-ins > VST and rescan. Click UI if you see generic sliders.

**Start with your monitors low.** Feedback can sustain or grow around the gold 85% mark. Cut Feedback sets regeneration to zero. The buffered echo and spring can still ring out.

## First session

Echo Blend defaults to 100% for a return. On an insert try 35% with High at 320 ms, Feedback at 70%, Spring at 20% and Smoke at 30%.

- **High** sets delay time. Tap twice 50 to 1000 ms apart to set it by ear.
- **DAW Sync** follows host tempo. Turn High to choose a note and click the feel selector for straight, dotted or triplet timing. Two valid taps return to manual timing. Synced delay tops out at eight seconds. The fallback tempo is 120 BPM.
- **Smoke** adds level-dependent saturation and progressive treble damping. Try 50% for warm repeats, then push higher for heavier compression.
- **Spring** blends the spring return. Set Echo Blend to zero and Cutoff to Off to isolate the spring section.

Drag vertically or use the wheel. Hold Shift for fine adjustments. Double-click a knob to reset it.

## Filter controls

![Filter controls](preview/filter.png)

Set Cutoff above Off. First places the filter before the delay and spring. Last processes their combined output. Use the wheel over Cutoff to step through the bank.

- Roots and Island offer eleven positions from 70 Hz to 7.5 kHz. Free gives continuous tuning. Choose 12 or 18 dB per octave.
- Push drives the filter. Trim adjusts its output. Emphasis sets resonance. Round soft-clips the filtered signal before Filter Blend.
- Flux changes tuning with level. Inertia slows the response. Colour adds compression. Switch Noise adds transients when tuning.
- Pulse Rate, Pulse Depth and Shape control the oscillator. Follow moves cutoff with the signal envelope. Rise and Fall set attack and release.

## Alpha limitations

Windows x64 only. The editor has a fixed size. The processor supports 32 to 192 kHz and 32- or 64-bit host buffers with float DSP interchange. Automation uses the last value in each block. The host receives a 30-second tail estimate. Self-oscillation can last longer.

## Build and test

Use PowerShell, Git and Python 3.12 x64 from the project root.

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
git clone https://github.com/steinbergmedia/vst3_pluginterfaces.git builds/sdk/pluginterfaces
git -C builds/sdk/pluginterfaces checkout 4f547e8e102b47de4a8b8aaf343c73b700786372
.\build-vst.ps1
.\.venv\Scripts\python.exe test_vst.py
.\.venv\Scripts\python.exe test_editor.py
```

The plug-in is written to `builds/release/JamaicanSmokeDelay.vst3`. For the separate offline DSP test bench, run `.\build.ps1`, then `.\.venv\Scripts\python.exe test_dsp.py` or launch Listen.cmd. The bench has a smaller control set.

Third-party notices for the VST3 interfaces and compiler runtime are in [notices](notices/).
