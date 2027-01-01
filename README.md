# Feedback Resonator

An audio plugin (LV2 and VST3, for Linux, macOS and Windows) that feeds back on itself through six strings tuned to a
chord, like a guitar left in front of its amplifier.

It sounds on its own, without any input, or it can be used as an effect: whatever comes in excites the strings.

<img src="screenshot.png" width="400" alt="The controls, as shown by the Jalv host">

It has no window of its own: the host draws the controls, so they look different in each one.

**Be careful with the volume.** Feedback can take a few seconds to start and then get loud quickly. There is a limiter at
the output, but start with the monitors low.

## Install

Download the file for your system from the last run in [Actions](../../actions/workflows/build.yml) (section
"Artifacts", you need to be logged in to GitHub), or [build it](#build). Then copy the whole `FeedbackResonator.lv2` or
`FeedbackResonator.vst3` folder to:

| | LV2 | VST3 |
|---|---|---|
| Linux | `~/.lv2` | `~/.vst3` |
| macOS | `~/Library/Audio/Plug-Ins/LV2` | `~/Library/Audio/Plug-Ins/VST3` |
| Windows | `%APPDATA%\LV2` | `C:\Program Files\Common Files\VST3` |

The builds are not signed. If macOS blocks a downloaded one:

    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/FeedbackResonator.vst3

## First sounds

1. Without input, raise `feedback` to 0.1 and wait a few seconds
2. Raise `tame` to 0.5 to hold it at a lower level
3. Choose other chords in `chord`, and open `detune` little by little
4. Move `deltime` and `damp`: they decide which notes of the chord win

To use it as an effect, leave `feedback` low (0.02, the default) and send it some audio.

## Controls

**Feedback**

| | |
|---|---|
| `gain in` | How much of the input goes into the strings. Set it to 0 to use the plugin only as an instrument |
| `feedback` | How much of the output goes back into the strings. From around 0.05 it starts to sound on its own |
| `amp` | Drive into the distortion. It is inside the loop, so it also makes the feedback stronger |
| `deltime` | The distance from the amplifier, in Hz: the loop takes 1/`deltime` seconds |
| `damp` | Cutoff of the distorted low pass filter |
| `mod` | Whammy bar: moves all the strings at once |
| `vol` | Output volume of the feedback system |
| `dry/wet` | 0 is only the input, as it arrives, and 1 only the feedback system |
| `tame` | Automatic gain inside the loop. The higher, the quieter the feedback, but without killing it. 0 is off |
| `notch` | Follows the loudest pitch in the loop and cuts it, so the feedback has to look for another one |

**Chord**

| | |
|---|---|
| `chord` | 35 guitar chords, in both notations: `Em / MI menor`. In `custom` the six `note` sliders are used instead |
| `string 1`..`string 6` | Read only: the note that each string is playing (`E2 / MI2`), without the bends |
| `base` | MIDI note that transposes everything. The names in `chord` are right when it is 40 (E2) |
| `detune` | Detunes all the strings, each one by a different amount (always the same). It is added to the bends |
| `scramble` | Shuffles the chord among the strings each time it is pressed, on or off. The order is not saved |
| `scale` | Moves each string to the nearest note of a scale, with `base` as its root. See [below](#playing-in-a-key) |

**Notes**: semitones above `base` for each string, when `chord` is in `custom`. If there is a `scale` they stick to it.

**Bends**: fine tuning of each string, up to 0.9 semitones. They also work on the chords of the menu.

**MIDI**: a note transposes the chord so that its first string plays that note, until the next one or until `base` is
moved. If there is a `scale`, the note is its root.

## Playing in a key

To go along with a voice or an instrument, set `base` to its tonic (48 is C3, 50 D3, 52 E3...) and choose its `scale`.
Any chord of the menu, or any notes, will then stay in that key. The bends and `detune` are added afterwards, so leave
them at 0 to be exactly in tune. If the voice is not tuned to 440 Hz, adjust `mod`: 0.01 is some 17 cents.

The scales are those of [Shell](https://github.com/enrike/Shell). There the root is the pitch of each recorded sound, so
set `base` to the note that was sung or played when recording it.

## Build

Needs CMake 3.15 or newer, a C++ compiler (gcc, clang / Xcode or Visual Studio) and internet the first time (CMake
downloads [DPF](https://github.com/DISTRHO/DPF)). The same on the three systems:

    cmake -S . -B build
    cmake --build build --config Release

The plugins appear in `build/bin`.

| | |
|---|---|
| `FeedbackResonatorDSP.hpp` | The sound. Plain C++ that does not depend on DPF, one struct for each UGen |
| `FeedbackResonatorPlugin.cpp` | Controls and MIDI |
| `DistrhoPluginInfo.h` | Name and identifiers |

## Where it comes from

It is a port of `Feedback1`, a SuperCollider class from [ehu](https://github.com/enrike/ehu), experimental tools made by
[ixi-audio.net](https://www.ixi-audio.net) under the Ikersoinu research group at the Art and Technology department of the
University of the Basque Country (EHU/UPV). Its synthdef is based on <https://sccode.org/1-U> by Nathaniel Virgo.

With the same settings it sounds like the original. The differences:

- There is no loop bus: other effects cannot be inserted into the loop
- The five reverb times are fixed. In SuperCollider they are random each time the SynthDef is compiled
- `gain in` is 1 by default, there it is 0
- `tame`, `dry/wet`, `detune` and `scale` are new
- It does not read the `.preset` files, presets are those of the host

The limiter delays the output 20 ms, as in SuperCollider. This is not reported to the host as latency, so that it does
not delay the rest of the tracks.

## License

[GPL v3](LICENSE). The DSP includes code ported from [SuperCollider](https://github.com/supercollider/supercollider) and
[sc3-plugins](https://github.com/supercollider/sc3-plugins). DPF has the ISC license.
