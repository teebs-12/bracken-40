# Bracken 40

A free guitar amp plugin for Mac and Windows. It's my own take on an old Australian valve amp, built from its circuit with a lot of help from Claude Code.

![The Bracken 40 window](docs/window.png)

> **This is not a recreation of any real amp.**
> **It's built from a true circuit, not from recordings or tone captures of one.**
> **I've never had the amp, or its original speakers. What I know of its sound comes from circuit drawings, data sheets and a handful of YouTube videos.**
> **Where nobody has published the figures, I've had to estimate, and those parts are listed below.**

## Why I made it

I wanted an amp I can't afford. It belongs to a vintage line of Australian valve amps that was discontinued decades ago, so they're hard to find, and I couldn't find a plugin of one.

So this is a hodgepodge: a design put together from what I could find on that line. It's my own interpretation, and it leans heavily on the research power of Claude Code. I decided what it should do and how it should feel. Claude Code did the digging, the circuit maths, the programming and the testing.

## What you get

- **Volume, Treble and Bass.** Bass works inside the power amp, so it changes the feel as well as the tone. There's no Mid knob, because the circuit doesn't have one, and it keeps its mids anyway.
- **Two inputs.** Bass is thick and breaks up sooner. Rhythm is leaner, brighter and quieter. Guitar works in both.
- **Three circuits:** Vintage, Cream and Modern.
- **Your own cab IRs.** Load one, or blend two. A basic cab is built in to start you off.
- **A room** you can blend in behind the amp, from a real studio in Australia, or load your own.
- **Pop-up notes.** Hover over any control to see what it does.

## The three circuits, and why there are three

**Vintage** is the circuit as it was drawn. Everything else starts from here, and it stays in the plugin untouched. Turned right up it sags a lot: past about 9 it gets quieter and more squashed.

**Cream** started as a fix for that sag. I'd seen a change to the power supply suggested in a repair video, but in the model it did almost nothing on its own. What worked was adding one resistor in front of a valve that was choking at full volume. It held together, and it sounded creamy. That's my taste, so it's where the plugin starts.

**Modern** came from playing it against amp plugins I own. Mine had a brittle edge, and it went from clean to broken up all at once. Theirs eased into it. Modern changes four parts in the circuit so the breakup arrives gradually, and soft notes stay rounder.

Cream and Modern are my additions. They were never in the original.

## How true is it?

**From the circuit:** the plugin works out the whole amp together, many thousands of times a second: the valves, the capacitors, the sagging power supply, the output transformer and the speaker pushing back on it. The resistor and capacitor values come from drawings. The supply voltages land close to ones measured on a real amp from the same line.

**Estimates:**
- The output transformer's finer details
- The mains transformer and rectifier, which affect the sag
- The size of the choke in the power supply (its resistance was measured on a real amp)
- How the original speakers load the amp
- The output valves, fitted to curves read by eye from a 1956 data sheet
- The built-in cab, which is a shape worked out from a speaker data sheet, not a recording

If you own one of these amps, it won't match yours exactly. I'd love to hear how far off it is.

## Install

Download the zip for your system from the [Releases page](https://github.com/teebs-12/bracken-40/releases/latest) and unzip it. Your recording software then needs to scan for new plugins, which usually happens when you restart it.

### Mac (macOS 11 or later, Apple and Intel)

1. Copy `Bracken 40.vst3` to `~/Library/Audio/Plug-Ins/VST3`. For Logic or GarageBand, copy `Bracken 40.component` to `~/Library/Audio/Plug-Ins/Components`.
   In Finder, press Cmd+Shift+G and paste the folder's path to get there.
2. I haven't paid for an Apple developer account, so your Mac will block the plugin at first. Open Terminal and paste the line for each one you copied:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Bracken 40.vst3"
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Bracken 40.component"
   ```

   That tells your Mac you trust this plugin. If you'd rather not, you can build it yourself (below).

### Windows (10 or later, 64-bit)

Copy the `Bracken 40.vst3` folder to `C:\Program Files\Common Files\VST3`. Windows may warn you that it's from an unknown publisher, because it isn't signed.

I've only played the Mac version. The Windows one has passed the automatic tests, so please [tell me how it goes](https://github.com/teebs-12/bracken-40/issues).

## Getting a good sound

- Aim for your guitar to peak between -12 and -6 dB, and leave **Input level** at 0.
- The built-in cab is basic. A good cab IR makes the biggest difference, especially one of a closed 2x12 with vintage alnico speakers.
- For more mids, use the Bass input with Treble around 4 to 5 and Bass around 2 to 4.
- Turn off **Amp loads pickup** if you recorded through a buffered pedal, a wireless or active pickups.
- It works your processor hard, because it solves the whole circuit live. It needs about a fifth of one core on my M5 Mac, and can need half or more on a slower PC. Turning off **High quality** saves about 40%.

## How it was made

1. **Research.** Claude Code collected drawings, data sheets, measurements and videos, and compared them, because some of the drawings disagree.
2. **The circuit.** It turned the drawings into maths that solves the whole amp at once. A second, separate calculation checked the tone.
3. **Listening.** I played it in my own recordings and said what was wrong. Claude Code looked for the cause in the circuit, and we went again.
4. **Cream and Modern** came out of that back and forth.
5. **Comparing.** I did blind tests against amp plugins I own. Mine won one round out of four, which is how Modern came about.
6. **Testing.** About 100 automatic checks run on every version: odd buffer sizes, every knob at both ends, clicks, missing files and more.

Plenty went wrong. The first version was far too loud and could clip. For a while my IRs seemed to do nothing, because the cab switch was off and nothing said so. An early Modern choked soft notes that came after loud ones. We made 30 presets, and I threw them all out.

## Build it yourself

You need [CMake](https://cmake.org) 3.25 or later, plus Xcode's command line tools on a Mac or Visual Studio 2022 on Windows. JUCE downloads by itself.

```
git clone https://github.com/teebs-12/bracken-40.git
cd bracken-40
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target AmpPlugin_VST3
```

Add `AmpPlugin_AU` for the Audio Unit on a Mac. The finished plugin is in `build/AmpPlugin_artefacts/Release`.

- `source/Amp.h` is the circuit, `source/Valves.h` the valves and `source/Cab.h` the cab and room.
- `skin/` is the window.
- To run the checks, build `rigtest` and run it with `test` and an empty folder: `rigtest test some-folder`.

## Thanks

- **[Brad's Guitar Garage](https://www.youtube.com/@BradsGuitarGarage)** on YouTube, for opening up old amps and explaining them so clearly. I learned a lot there.
- **Grace Chesworth, Amy Bastine and Thushara Abhayapala** at the Australian National University, for the studio recording behind the built-in room (CC BY 4.0).
- **Kristjan Dempwolf and Udo Zölzer**, for their published research on modelling the 12AX7 valve.
- **JUCE**, the toolkit it's built with, and **Lato**, the lettering.

None of them have endorsed this plugin. Full details are in [CREDITS.md](CREDITS.md).

## Licence

Free and open source, under the [GNU AGPLv3](LICENSE). You can use it in any music, including music you sell. If you share a changed version of the plugin, you need to share its code under the same licence.

This is an independent hobby project. It isn't connected to, or endorsed by, any amp maker.
