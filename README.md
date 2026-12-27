# Bracken 40

A circuit-level interpretation of the Goldentone Bassmaster 40, an Australian valve amplifier from the mid-1960s.

![The Bracken 40 window](docs/window.png)

Bracken 40 is an independent experiment in AI-assisted audio development. It explores how far a rare amplifier with limited documentation can be reconstructed from publicly available information alone.

> **This is not a clone.** The model is built from circuit drawings, not from recordings or captures of an amplifier. No original was available for comparison, and several component values are estimates.

## What's new in v0.4.1

- **Real-time engine.** The amp now needs about an eighth of the processing time of v0.3.1, and the same amount on every note, so it is light enough to play live. The full circuit simulation now serves as a teacher: three small neural networks, one per circuit, were trained to reproduce it (see [Method](#method)).
- **The true circuit (optional).** Each circuit button has a small red lamp. Click it to hear that circuit through the full valve-circuit simulation instead of its network. It uses four to five times the processing, so it suits mixing best; for live playing, leave it off, or turn High quality off and use a larger buffer. Switching crossfades smoothly, and the plugin reports its new delay to the host.
- **Skins.** Four are built in: Fern green (the default), Pressed specimen, Dark combo and Claudius. Other skins can be imported from a `.brackenskin` file.
- **Resizable window,** from 55% to 200%. Each skin keeps its proportions, the window fills whatever size the host gives it, and the size is saved with the project.
- **Tuner,** and smoother blending between two cab IRs.
- **An upgrade, not a new plugin.** v0.4.1 replaces v0.3.1, and projects saved with v0.3.1 open with their settings, with the lamp off. The sound is very close to v0.3.1 but not identical.
- **v0.3.1 remains available** at the [`v0.3.1`](https://github.com/teebs-12/bracken-40/tree/v0.3.1) tag.

## Features

- **Controls:** Volume, Treble and Bass. The original circuit has no Mid control. Bass operates inside the power amp's feedback loop, so it affects feel as well as tone.
- **Inputs:** Bass is fuller and breaks up sooner. Rhythm is leaner, brighter and quieter. Both suit guitar.
- **Circuits:** Vintage, Cream and Modern, each with an optional true-circuit lamp.
- **Cabinet:** loads one impulse response (IR) or blends two. A basic cab is built in.
- **Room:** an adjustable room sound from an Australian studio, with support for other room IRs.
- **Help:** every control has a pop-up description.
- **Skins and window size:** right-click anywhere in the window, or click the version number, to change the skin, import one, or pick a size. The corner can also be dragged.

## Circuits

| Circuit | Description |
|---|---|
| **Vintage** | The circuit as drawn. Above about 9 on Volume, the power supply sags heavily and the output becomes quieter and more compressed. |
| **Cream** (default) | Adds a resistor ahead of a valve that choked at full volume, along with a power supply change. The amp stays firm near maximum. |
| **Modern** | Cream with four further part changes. Breakup arrives more gradually, and soft notes stay rounder. |

Cream and Modern are additions and were never part of the original design.

## Method

**Sources.** Published documentation on this amplifier is limited. The model draws on schematics archived by OzValveAmps, a factory drawing and voltage readings shown in YouTube repair videos, and published valve data. Where the drawings disagreed, they were cross-checked against each other.

**Modelling.** The circuit is simulated at component level, and its valves, power supply, output transformer and speaker load are solved together as one system. No recordings of the amplifier were used in the model. A few online clips served only as a listening reference.

**Real-time engine.** Solving the whole circuit for every sample is too heavy for live use, so from v0.4.0 the simulation serves as a teacher. For each circuit, a small recurrent neural network (a 48-unit GRU, following Wright et al., DAFx 2019) learned to reproduce it. The training material was dry guitar played through the simulation at about 250 knob settings per circuit, at input levels from quiet to very hot. The knobs are inputs to the network, so they move smoothly. The network runs at the same rate at any project sample rate, using the method of Carson et al. (DAFx 2024). Every sample costs the same, so loud notes take no more processing time than quiet ones.

**Verification.** A separate calculation was used to check the tone response. The main, screen and preamp supply voltages fall within about 3% of readings from a real 60-watt Bassmaster. The networks were checked against the full simulation in level-matched blind pairs. Their level was within 0.5 dB, and the remaining difference was 17 to 25 dB below the signal. One test guitar was never used in training. Nearly 200 automated tests run on each version, on Windows, Mac and Linux.

**Refinement.** Claude Code carried out the research, circuit analysis, programming and testing. The author directed the design and judged each version by ear, in real recordings and in blind comparisons with commercial amp plugins.

## Limitations

The following are estimates:

- The finer details of the output transformer
- The mains transformer and rectifier, which affect the sag
- The inductance of the power supply choke
- The load presented by the original speakers
- The output valves, fitted to curves read by eye from a 1956 data sheet
- The built-in cab, derived from a speaker data sheet

The real-time engine is a close approximation of the full simulation, not an exact copy. It is least accurate with Volume near 0, where the amp is almost silent.

The result is an interpretation of the circuit, not a replica of a particular amp. Feedback from owners of an original is welcome.

## Installation

Download the zip for your system from the [Releases page](https://github.com/teebs-12/bracken-40/releases/latest) and unzip it. After installing, restart your recording software or rescan for plugins.

### Mac (macOS 11 or later, Apple and Intel)

1. Copy `Bracken 40.vst3` to `~/Library/Audio/Plug-Ins/VST3`. For Logic or GarageBand, copy `Bracken 40.component` to `~/Library/Audio/Plug-Ins/Components`. In Finder, Cmd+Shift+G opens a folder by its path.
2. The plugin is not signed with an Apple developer account, so macOS will block it at first. To allow it, run the line for each file you copied in Terminal:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Bracken 40.vst3"
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Bracken 40.component"
   ```

### Windows (10 or later, 64-bit)

Copy the `Bracken 40.vst3` folder to `C:\Program Files\Common Files\VST3`. Windows may warn of an unknown publisher, because the plugin is not signed.

### Linux (64-bit Intel or AMD, Ubuntu 22.04 or newer, or similar)

Copy the `Bracken 40.vst3` folder to `~/.vst3`, creating that folder if it does not exist.

The Windows and Linux versions are tested automatically but have had little or no use on physical computers. Please [report any problems](https://github.com/teebs-12/bracken-40/issues).

## Recommended settings

- **Input:** guitar peaks between -12 and -6 dB, with **Input level** at 0.
- **Cabinet:** a good cab IR makes the largest difference, particularly a closed 2x12 with vintage alnico speakers.
- **More midrange:** use the Bass input with Treble around 4 to 5 and Bass around 2 to 4.
- **Amp loads pickup:** turn this off for guitars recorded through a buffered pedal, a wireless system or active pickups.
- **Processor use:** about 5% of one core on an Apple M5, including the cab and room. Leave **High quality** on: turning it off saves a little more, but adds harshness on high notes.

## Building from source

Requires [CMake](https://cmake.org) 3.25 or later, plus Xcode's command line tools on a Mac, Visual Studio 2022 on Windows, or GCC on Linux. JUCE downloads automatically.

On Ubuntu or Debian, install the libraries first:

```
sudo apt install build-essential git libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev
```

Then, on any system:

```
git clone https://github.com/teebs-12/bracken-40.git
cd bracken-40
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target AmpPlugin_VST3
```

For the Audio Unit on a Mac, add `AmpPlugin_AU`. The finished plugin is in `build/AmpPlugin_artefacts/Release`.

- `source/Realtime.cpp` and `source/Student.h` run the networks. Their trained weights are in `source/models/`.
- `source/Amp.h` contains the full circuit, `source/Valves.h` the valves, and `source/Cab.h` the cab and room. `tests/teacher.cpp` renders the circuit for training.
- `model/` contains the training scripts (Python with PyTorch): `corpus.py` and the `settings*.py` scripts build the training set, `train.py` trains one circuit, and `export_cpp.py` writes the weights into `source/models/`.
- `source/Editor.cpp` contains the window. `skins/` holds the built-in skins, the code that draws them (`skins/src`), and `skins/pack.py`, which packs a folder into a `.brackenskin` file.
- To run the tests, build `rigtest` and `uitest` and run each with an empty folder, such as `rigtest test some-folder`.

## Acknowledgements

- **[OzValveAmps](https://ozvalveamps.org)** and its contributors, for archived schematics and photographs.
- **[Brad's Guitar Garage](https://www.youtube.com/@BradsGuitarGarage)**, for a detailed three-part Bassmaster repair.
- **Techo Baz**, for videos showing the factory drawing and measured voltages.
- **Grace Chesworth, Amy Bastine and Thushara Abhayapala**, Australian National University, for the recording behind the built-in room (CC BY 4.0).
- **Kristjan Dempwolf and Udo Zölzer**, for published research on modelling the 12AX7 valve.
- **Alec Wright, Alistair Carson and colleagues** at Aalto University and the University of Edinburgh, for published research on real-time neural amp models.
- **JUCE**, the plugin toolkit, and the typefaces **PT Sans**, **Crimson Text**, **Arvo** and **Lato**.

None of the above have endorsed this plugin. Full details are in [CREDITS.md](CREDITS.md).

## Licence

Released under the [GNU AGPLv3](LICENSE). Anyone sharing a modified version must also share its source code under the same licence.

Goldentone is a trade mark of its owners. This project is not affiliated with or endorsed by them. Information about the current company is at [goldentone.com.au](https://goldentone.com.au).
