# Bracken 40

A circuit-level interpretation of the Goldentone Bassmaster 40, an Australian valve amplifier from the mid-1960s.

![The Bracken 40 window](docs/window.png)

Bracken 40 is an independent experiment in AI-assisted audio development. It explores how far a rare amplifier with limited documentation can be reconstructed from publicly available information alone.

> **This is not a clone.** The model is built from circuit drawings, not from recordings or captures of an amplifier. No original was available for comparison, and several component values are estimates.

## Features

- **Controls:** Volume, Treble and Bass. The original circuit has no Mid control. Bass operates inside the power amp's feedback loop, so it affects feel as well as tone.
- **Inputs:** Bass is fuller and breaks up sooner. Rhythm is leaner, brighter and quieter. Both suit guitar.
- **Circuits:** Vintage, Cream and Modern.
- **Cabinet:** loads one impulse response (IR) or blends two. A basic cab is built in.
- **Room:** an adjustable room sound from an Australian studio, with support for other room IRs.
- **Help:** every control has a pop-up description.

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

**Verification.** A separate calculation was used to check the tone response. The main, screen and preamp supply voltages fall within about 3% of readings from a real 60-watt Bassmaster. Around 100 automated tests run on each version.

**Refinement.** Claude Code carried out the research, circuit analysis, programming and testing. The author directed the design and judged each version by ear, in real recordings and in blind comparisons with commercial amp plugins.

## Limitations

The following are estimates:

- The finer details of the output transformer
- The mains transformer and rectifier, which affect the sag
- The inductance of the power supply choke
- The load presented by the original speakers
- The output valves, fitted to curves read by eye from a 1956 data sheet
- The built-in cab, derived from a speaker data sheet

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
- **Processor use:** about a fifth of one core on an Apple M5, and half or more on a slower PC. Turning off **High quality** reduces this by about 40%.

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

- `source/Amp.h` contains the circuit, `source/Valves.h` the valves, and `source/Cab.h` the cab and room.
- `skin/` contains the window.
- To run the tests, build `rigtest` and run it with an empty folder: `rigtest test some-folder`.

## Acknowledgements

- **[OzValveAmps](https://ozvalveamps.org)** and its contributors, for archived schematics and photographs.
- **[Brad's Guitar Garage](https://www.youtube.com/@BradsGuitarGarage)**, for a detailed three-part Bassmaster repair.
- **Techo Baz**, for videos showing the factory drawing and measured voltages.
- **Grace Chesworth, Amy Bastine and Thushara Abhayapala**, Australian National University, for the recording behind the built-in room (CC BY 4.0).
- **Kristjan Dempwolf and Udo Zölzer**, for published research on modelling the 12AX7 valve.
- **JUCE**, the plugin toolkit, and **Lato**, the typeface.

None of the above have endorsed this plugin. Full details are in [CREDITS.md](CREDITS.md).

## Licence

Released under the [GNU AGPLv3](LICENSE). Anyone sharing a modified version must also share its source code under the same licence.

Goldentone is a trade mark of its owners. This project is not affiliated with or endorsed by them. Information about the current company is at [goldentone.com.au](https://goldentone.com.au).
