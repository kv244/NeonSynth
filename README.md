# NeonSynth

[![Test](https://github.com/kv244/NeonSynth/actions/workflows/test.yml/badge.svg)](https://github.com/kv244/NeonSynth/actions/workflows/test.yml)
[![Build](https://github.com/kv244/NeonSynth/actions/workflows/build.yml/badge.svg)](https://github.com/kv244/NeonSynth/actions/workflows/build.yml)
[![Lint](https://github.com/kv244/NeonSynth/actions/workflows/lint.yml/badge.svg)](https://github.com/kv244/NeonSynth/actions/workflows/lint.yml)
[![Release](https://github.com/kv244/NeonSynth/actions/workflows/release.yml/badge.svg)](https://github.com/kv244/NeonSynth/actions/workflows/release.yml)
[![Latest release](https://img.shields.io/github/v/release/kv244/NeonSynth)](https://github.com/kv244/NeonSynth/releases/latest)

A virtual analog synthesizer with the look of an old phosphor monitor, built with JUCE and C++20,
a project by **[NeonResearch](https://www.neonresearch.id/)**.

NeonSynth is a learning synthesizer for sound designers, synthesists and coders: every control shows what it does to the sound,
and the **[user manual](docs/NeonSynth-User-Manual.md)** teaches it by ear and maps it to the C++ source.

**[Project site](https://kv244.github.io/NeonSynth/)**: the download, sound demos (including a tour of the
160 factory presets), the manual, the companion book and synth news, on one page.

![NeonSynth playing a sequence of augmented chords on all 16 voices: the folded and ring-modulated wave as SHAPE and as HEARD, the live spectrum under the resonant filter curve, the code panel showing the C++ lines behind CUTOFF with the live value 2468.3f filled in, a Random LFO moving the cutoff, and steps that play by chance](docs/images/hero-v1.18.png)

**[Hear it in action: every demo as WAV](https://kv244.github.io/NeonSynth/download/demo-wavs/)**: all the demo pieces, a clip
of every factory preset and the twelve "At the limits" clips, as 48 kHz 24-bit WAV in one zip (about 900 MB), attached to the
latest release. Every sound is NeonSynth, the drums included. To listen without the big download, play the same demos as MP3
in the [`demos` folder](demos/README.md) or a selection on the [website](https://kv244.github.io/NeonSynth/#sounds).

**Works with the Arturia MiniLab 3 out of the box**: select it as a MIDI input (in a DAW, route it to NeonSynth's track)
and the keys, velocity, pitch strip and mod strip play. For the faders and knobs, right-click any control and choose
**Load MiniLab 3 map** ([what each one moves](docs/NeonSynth-User-Manual.md#midi-learn-map-a-knob-to-a-control)).

**[Watch it played live](https://youtu.be/wh0MDSjokBQ)**: a video of the author playing NeonSynth with an Arturia MiniLab 3 keyboard.

**[Follow NeonSynth on Facebook](https://www.facebook.com/NeonSynthVST)**: new releases, sounds and how they are built.

## Highlights

- **Four sound sources**: a band-limited oscillator (sine, square, triangle, sawtooth), your own sample,
  a granular cloud of that sample, and Random, a pitched wave of 16 drifting steps.
- **Waveform sculpting**: CHOP cuts or flips steps of every cycle (after the Roland S-1), NOISE fades the
  wave into white noise, and FOLD folds it back on itself.
- **Fourier**: build a wave from up to 32 harmonics (and hear it BUILD one harmonic at a time), draw one
  cycle and hear its harmonics, and switch band-limiting off (NAIVE) to hear and see aliasing.
- **Sidebands and memory**: a ring modulator that splits every harmonic into a pair (bells and metal at
  ratios between the whole numbers), FM from the same carrier with sidebands that follow the Bessel
  functions exactly, and CHARACTER, a Volterra stage with memory (six kernel sets) that colours loud and
  soft, low and high differently. CHOP's 16 steps can each be drawn to their own depth.
- **Feedback**: each voice can feed its own filtered output back into itself: into the oscillator's phase
  (self-FM), into the fold's drive, and round a delay tuned to the note (a comb that rings like a plucked
  string), on a FEEDBACK page with a live picture of the loop. The window has pages (PLAY, FEEDBACK, FX, GRAIN).
- **Space**: a chorus (two copies on moving delays, swinging in quadrature for width) and an echo (free or
  synced to nine note lengths, feedback darkened by a TONE filter in the loop, ping-pong) on the summed
  voices, and a reverb (eight delay lines in a feedback network, with SIZE, DAMPING and MIX), on an FX
  page; and a pitch envelope on every note (a drop of up to 48 semitones for kicks, toms
  and lasers), on the ENVELOPE panel's PITCH tab.
- **Envelope, filter and output**: an ADSR you can drag on its own graph; a state-variable filter with four
  modes, resonance up to self-oscillation, drive, its own envelope and velocity; up to 16 voices panned by
  pitch (click the voice lights for fewer, down to mono), and a soft clipper that keeps the output under −1 dBFS.
- **Movement**: one LFO (sine, triangle, square, saw, random; free or synced to the tempo, with bars that
  follow the DAW's time signature) on pitch, cutoff and level; pitch bend with a range of up to 24 semitones;
  and a mod-wheel vibrato, all from MIDI.
- **Grains and chance**: a GRAIN page (Ctrl+4) where each grain gets its own size and its own pan (SIZE SPREAD,
  PAN SPREAD), FREEZE holds the scan head while POSITION still scrubs it, and SCAN SYNC crosses the sample in an
  LFO division at the host tempo; each sequencer step has a chance to play (Alt + drag); and LFO FEEDBACK breathes the feedback routes.
- **Playing**: HOLD keeps your keys sounding (and latches the key in Transpose mode), GLIDE slides each voice
  to its next note in every source, and LEGATO joins overlapping keys in mono without a new attack.
  How hard you play can set the level and also the FM index, the fold, the pitch envelope and the feedback
  (a VEL knob beside each). Aftertouch, channel or polyphonic, moves the cutoff, the level or a vibrato, on
  the MODULATION panel's TOUCH tab. MIDI learn: right-click any control to tie it to a knob or fader on
  your controller, with a ready map for the Arturia MiniLab 3.
- **16-step sequencer**: sample-accurate, synced to the DAW or its own tempo, with swing, gate and three
  keyboard modes; a LENGTH of 1 to 16 steps, TIE and SLD (303-style slides) on every step, velocity as the
  accent, a KEY and SCALE lock with 12 scales (choosing one fills the steps with it), ENTER to fill steps from your keyboard, pattern TOOLS
  (shift, octave, reverse, randomise in the scale, clear) and 32 levels of UNDO. The computer keyboard
  plays the steps (Q to I for steps 1-8, A to K for 9-16).
  CHORD turns one key into a chord (13 types; Diatonic follows the scale), and with STEPS lit the
  sequencer's steps and the step keys play chords too, sliding voice by voice from one to the next.
  The header names the chord you hold, with its roman numeral in the scale, and FIND shows every key and
  scale that has the notes you hold.
- **Presets**: a preset bar with 160 factory presets in seven categories (also the DAW's program list), and
  SAVE for your own, as `.neonpreset` files you can send to someone; a heart marks your favourites, and
  the preset menu lists them first.
- **You see what you hear**: the SHAPE strip draws the cycle you built and, beside it, HEARD, one cycle of
  what the voice actually plays after the ring, envelope, drive and filter; oscilloscope, spectrum with the filter curve (and NAIVE's folded harmonics in red), the harmonics as bars, envelope with a dot per voice,
  the LFO's shape and position, the bend and mod-wheel positions, voice lights showing each voice's note and a stereo meter, a hint on every control and a ? button that opens the manual, in a window that scales from 75% to 150%. It looks like an old
  phosphor monitor: glowing traces with a short afterglow, a bezel, and scanlines you can switch off.
- **Show me the code**: a panel shows the C++ behind any control you move, with its live value and a link to the source on GitHub.
- **Visualizer** (Standalone, from v1.18.4): the wave as a 3D landscape in a window of its own, for a second screen or a projector.
- **Sessions keep everything**: the sample, the sequencer pattern, CHOP's drawn depths and a custom wave are saved with the
  DAW project, along with the preset it came from, and every parameter can be automated.

## How the sound is made

![NeonSynth's DSP architecture, top to bottom: keyboard MIDI and the step sequencer go through MIDI routing (HOLD, CHORD, which stays silent out of SCALE, and ARP, whose steps play the held keys) to up to 16 voices; a shared modulation stage (pitch bend, mod-wheel vibrato, the LFO) moves pitch, cutoff and level. In each voice one source plays: the Oscillator or Random (with FM, CHOP, noise and the 2x oversampled fold), the Sample or Granular; then the ring modulator, velocity and the amp envelope, drive and the filter, whose output feeds three feedback routes (to PITCH, FOLD and a tuned DELAY), an output DC blocker, aftertouch amp and the pitch-based pan (Granular's PAN SPREAD gives each grain its own). The voices are summed, then CHARACTER, tremolo, chorus, echo and reverb, GAIN, a soft clipper and A/B compare's loudness match; the displays and the Standalone's recorder read the output.](docs/theory/images/dsp-architecture.png)

The **[user manual](docs/NeonSynth-User-Manual.md)** explains every control, with listening exercises,
sound-design starting points, troubleshooting and a tour of the C++ source. Each release also carries it
as a PDF.

For the theory behind it, the companion book lives in [`docs/theory`](docs/theory):
**[The DSP Behind NeonSynth](docs/theory/DSP-Behind-NeonSynth.md)**, a textbook for sound designers, synthesists and
programmers. Its Part I, the Mathematical Compendium (a separate LaTeX book until v1.17.1), derives the
mathematics: band-limited edges, the zero-delay-feedback filter and its self-oscillation limiter,
anti-aliased drive, granular synthesis, resampling, modulation, glide and the sequencer's clock, Fourier
series and wavetables, ring modulation, FM, Volterra series, feedback loops, delay-based effects and the
pitch envelope. Part II connects each control to that mathematics, its code and its tests; Part III covers
JUCE, development and scripting the plug-in from Python; Part IV holds twenty-two listening laboratories. Like the manual, it is checked
against the release it names, and each release carries it as a PDF.

## Installation

Windows 10 or 11, 64-bit. Download `NeonSynth-x.y.z-Windows-Setup.exe` from the
**[latest release](https://github.com/kv244/NeonSynth/releases/latest)** and run it.
A macOS version, signed and notarised, is planned for v1.19.3 (target: March 2027; see the [roadmap](ROADMAP.md)). Dates are aims, not promises.

| Installed | Where |
|---|---|
| VST3 instrument | `C:\Program Files\Common Files\VST3\NeonSynth.vst3` |
| Standalone application (optional) | `C:\Program Files\NeonResearch\NeonSynth\NeonSynth.exe` |
| User manual as a PDF (optional) | `C:\Program Files\NeonResearch\NeonSynth\NeonSynth-User-Manual-x.y.z.pdf`, with a Start menu shortcut |

In a DAW, rescan your VST3 plugins and look for **NeonSynth** under the manufacturer **NeonResearch**. In the
Standalone, choose your audio output and MIDI input under **Options → Audio/MIDI Settings**; with no MIDI
keyboard, press **RUN** and the sequencer plays. The installer is not code-signed yet, so Windows SmartScreen
may ask you to confirm. At start the Standalone checks GitHub for a newer release (the plugin never goes
online); the ? menu switches that off. The manual's first chapters cover setup in detail.

## Building

You need CMake 3.22 or newer, a C++20 compiler (MSVC 2022, Clang 10 or GCC 10 or newer) and git.
[JUCE 9.0.7](https://github.com/juce-framework/JUCE/releases/tag/9.0.7) comes by itself: the first
configure downloads it (CMake's FetchContent, pinned to the 9.0.7 commit) into the build folder.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

To build against a JUCE checkout you already have (offline, or shared between builds), add
`-DJUCE_DIR="/path/to/JUCE"`; a checkout in `./JUCE` is picked up without it.

The VST3 and the Standalone land in `build/NeonSynth_artefacts/Release/`. The
**[developer notes](docs/DEVELOPMENT.md)** cover the unit tests, the Python test suite, the benchmark,
MIDI logging and the layout of the source.

## Contributing and security

- **[Contributing](CONTRIBUTING.md)**: how to build and test a change, the real-time rules, and what a
  pull request must keep (old sessions sound the same, new parameters go last, every feature shows in
  the window).
- **[Architecture](docs/DEVELOPMENT.md#architecture)**: the signal path and which thread does what.
- **[Security](SECURITY.md)**: how to report a file that crashes or hangs the plugin, privately.
- **[Changelog](CHANGELOG.md)**: every release.

## Recent releases

| Version | Date | What changed |
|---|---|---|
| [v1.18.4] | Private build | The visualizer (Standalone): the wave as a 3D landscape in a window of its own, for a second screen or a projector; two new factory presets made for it (160 in all); the Standalone takes the keyboard without a click first; a manual chapter on what NeonSynth cannot do, and why; the companion book on VST3 modules, aliasing and how the visualizer is drawn |
| [v1.18.3](https://github.com/kv244/NeonSynth/releases/tag/v1.18.3) | 2 Jan 2027 | An arpeggiator driven by the step sequencer: hold keys and the pattern plays them one at a time (ARP and ARP OCT); 14 new factory presets (158 in all), twelve for the arpeggiator and a kick and a snare; steps that SCALE keeps silent are marked in red; the code panel stays until Esc and scrolls through the whole source file; fixes to the envelope, feedback, echo and reverb, and to two notes that could stay on |
| [v1.18.2](https://github.com/kv244/NeonSynth/releases/tag/v1.18.2) | 20 Dec 2026 | "Harmonies": the header names the chord you hold (with its roman numeral in the scale), FIND shows every key and scale that has the notes you hold, scale-only chords, A/B compare with loudness match, Record what you play (Standalone), SLOW (the scope in slow motion), 40 new factory presets (144 in all) including twelve limits presets, and a corrected, easier-to-read manual and companion book |
| [v1.18.0](https://github.com/kv244/NeonSynth/releases/tag/v1.18.0) | 17 Dec 2026 | "Show me the code": a live code panel (the C++ behind a control, with its live value and a link to the source), the Python programming chapter in the companion book, two teaching presets, and the Standalone update check |
| [v1.17.3](https://github.com/kv244/NeonSynth/releases/tag/v1.17.3) | 13 Dec 2026 | "Heard": the SHAPE strip draws a second, bright line, HEARD: one cycle of what the lowest voice actually plays after RING, the envelope, DRIVE and the filter, beside the faint cycle you built; the SCOPE gains a caption; two new factory presets; the companion book gains eight theory and intuition callouts. No change to the sound |
| [v1.17.2](https://github.com/kv244/NeonSynth/releases/tag/v1.17.2) | 9 Dec 2026 | "Favourites": a heart on the preset bar and a Favourites list in the preset menu; faster rebuilds; a deduplicated companion book; the manual's PDF laid out for print. No change to the sound |
| [v1.17.1](https://github.com/kv244/NeonSynth/releases/tag/v1.17.1) | 8 Dec 2026 | "Upkeep": the [?] help page gives way to the user manual (the ? button opens the installed PDF, else the manual on GitHub); The DSP Behind NeonSynth and the Mathematical Compendium merged into one companion book; the largest source files split. No change to the sound |
| [v1.17.0](https://github.com/kv244/NeonSynth/releases/tag/v1.17.0) | 8 Dec 2026 | "The factory library": 41 new factory presets (the bank now holds 100), so almost every control and menu choice has a preset that makes it heard, with a coverage report that lists any control none does; CHORD STEPS makes every sequencer step a chord root; the GRAIN tab dims when the source is not Granular |
| [v1.16.5](https://github.com/kv244/NeonSynth/releases/tag/v1.16.5) | 7 Dec 2026 | "Movement": a GRAIN page with SIZE SPREAD, PAN SPREAD, FREEZE and tempo-synced SCAN; a chance to play on every sequencer step; LFO FEEDBACK moves the feedback routes with the LFO; five new factory presets |
| [v1.16.2](https://github.com/kv244/NeonSynth/releases/tag/v1.16.2) | 7 Dec 2026 | "Hands": aftertouch (channel and polyphonic) to cutoff, level and vibrato on a TOUCH tab; CHORD, thirteen chord types played from one key; MIDI learn on any control, with a map for the Arturia MiniLab 3; three new factory presets |
| [v1.16.1](https://github.com/kv244/NeonSynth/releases/tag/v1.16.1) | 6 Dec 2026 | "Playing: velocity and step keys": VEL → AMP and four velocity routes to timbre (FM index, fold, pitch envelope, feedback); the computer keyboard plays the sequencer's steps; reviewer fixes for sample loading and the echo's tail; two new factory presets |
| [v1.15.1](https://github.com/kv244/NeonSynth/releases/tag/v1.15.1) | 6 Dec 2026 | "Space: reverb": a reverb (a feedback delay network of eight lines) with SIZE, DAMPING and MIX, the third effect on the FX page; three new factory presets |
| [v1.15.0](https://github.com/kv244/NeonSynth/releases/tag/v1.15.0) | 30 Nov 2026 | "Space": a chorus and an echo (free or synced, ping-pong, a darkening TONE in the loop) on the summed voices, on a new FX page; a pitch envelope per note on the ENVELOPE panel's PITCH tab; five new factory presets, and an echo or a chorus on three earlier ones; the reported tail now covers → DELAY's ringing and the echo's repeats |
| [v1.14.0](https://github.com/kv244/NeonSynth/releases/tag/v1.14.0) | 30 Nov 2026 | "Feedback": each voice feeds its filtered output back into its oscillator's phase, its fold's drive and a comb tuned to the note; the window gains pages (PLAY / FEEDBACK) with a live picture of the loop; five new factory presets; the editor checked against reference screenshots in CI |
| [v1.13.0](https://github.com/kv244/NeonSynth/releases/tag/v1.13.0) | 29 Nov 2026 | "Sidebands and memory": RING (a per-voice sine carrier on any source) and FM by phase from the same carrier, on a RING tab; CHARACTER, a Volterra stage with memory after the voices, six kernel sets from VolterraFilter; drawn CHOP depths; the scale lock fills the pattern; note names in the voice lights; a hint on every control; twelve new factory presets; message-thread code moved into .cpp files and much more checked in CI |
| [v1.12.0](https://github.com/kv244/NeonSynth/releases/tag/v1.12.0) | 27 Nov 2026 | "Fourier": NAIVE to hear aliasing, CUSTOM waves of up to 32 harmonics in a new HARMONICS view with BUILD and ZERO PHASE, and DRAW to draw one cycle; eight new factory presets that use them; two granular fixes; C++20 and faster builds |

Every release is in the **[changelog](CHANGELOG.md)**, linked to its GitHub release with the installer
(and, from v1.6.0, the manual as a PDF).

## JUCE or Qt for the GUI

JUCE and Qt are both C++ frameworks that can draw a window, but they are built for different jobs. JUCE is an
audio framework that includes a GUI; Qt is a general application framework with no audio-plugin support.
NeonSynth uses JUCE. This section says when each one is the right choice and why NeonSynth chose as it did.
It compares JUCE 9.0.7, which NeonSynth builds with, and Qt 6.12, the current Qt release in November 2026.

### When JUCE is the right choice

- **Audio plugins** (VST3, AU, AAX, LV2) whose window opens inside a DAW. The host embeds the editor, and JUCE
  is designed for exactly that.
- **Standalone audio programs** where the sound engine and the window are one codebase: synths, effects,
  tuners, small recorders.
- **Custom-drawn, single-window interfaces**: knobs, meters, scopes, waveforms. JUCE gives a canvas and a few
  audio-minded controls and expects you to draw the rest.
- **Controls that must be automatable.** JUCE ties a knob to a plugin parameter, including the begin and end
  of a drag that a DAW records.
- **One dependency, one file to ship.** JUCE compiles into the binary; there is nothing else to install.

### When Qt is the right choice

- **General desktop applications** with many standard parts: forms, tables, trees, docking panels, menus,
  several windows, rich text. Qt's widget set is large and mature; JUCE's is small.
- **Data-heavy interfaces**: lists and tables backed by models, databases, file browsers.
- **Designer-led or declarative interfaces.** QML, Qt Designer and Qt Design Studio let a designer build and
  animate the UI; JUCE's UI is C++ code.
- **Touch screens and embedded devices**: instrument panels, kiosks, the screen of a hardware unit.
- **Wide reach**: strong accessibility, translation tooling, right-to-left text and input methods.
- **Programs where audio is one feature among many.** Qt handles the application, and a separate audio
  library handles the sound.

### Where they overlap

A standalone audio application can go either way. Large ones with many windows and lists (a DAW, a sample
librarian) lean to Qt with a separate audio engine; instrument-like ones lean to JUCE. A plugin window in Qt
is possible but uncommon: Qt expects to own the application object and the event loop, a plugin is a guest in
the host's process, and the bridge between the two is yours to write and maintain.

### The decision for NeonSynth: JUCE

1. **It is a plugin first.** NeonSynth ships as a VST3 with a Standalone beside it. JUCE provides the plugin
   format, the audio thread and the window from one codebase, and the window behaves correctly inside a host.
2. **Every control is a parameter.** Knobs, switches and choices are attached to automatable parameters;
   the editor tests check that each drag reaches the host as one gesture.
3. **The interface is drawn by hand.** The scope, spectrum, envelope, sample view and step grid are all custom
   paint code. Qt's main advantage, its ready-made widgets, would go unused.
4. **It ships as one file.** JUCE is compiled in, so the installer copies a `.vst3` and an `.exe` and nothing
   else. Qt would add its libraries next to the plugin, in a folder shared with other plugins.
5. **The licence matches.** JUCE is available under AGPLv3, which is NeonSynth's own licence.

What this costs: no visual designer, no layout managers beyond FlexBox and Grid (NeonSynth lays everything out
on a fixed 1280 x 860 grid and scales it), and thinner accessibility than Qt offers. Qt would be the better
choice for a standalone companion tool built from standard widgets, such as a preset librarian.

### At a glance

| | JUCE 9 GUI | Qt 6 |
|---|---|---|
| Made for | Audio plugins and audio programs | General applications, desktop to embedded |
| Window inside a DAW | Built in | Not designed for it |
| Automatable parameters | Built in (attachments) | You write the binding |
| Ready-made widgets | Few, audio-minded | Many, mature |
| Design tools | None; C++ (or HTML in a WebView) | QML, Qt Designer, Qt Design Studio |
| Rendering | Own 2D renderer (Direct2D, CoreGraphics, software; OpenGL optional) | Software for Widgets; GPU for Qt Quick |
| Shipping | Compiled in, one file | Libraries shipped alongside |
| Licence | AGPLv3 or commercial | LGPLv3 for most modules, GPLv3 for some, or commercial |

Sources: [JUCE 9 announcement](https://forum.juce.com/t/juce-9-is-available-now/69175), JUCE 9.0.0's
`CHANGE_LIST.md` and `LICENSE.md`, [Qt licensing](https://doc.qt.io/qt-6/licensing.html). Licence terms change;
check the linked pages before relying on them.

## License

Copyright (C) 2026 Razvan Julian Petrescu. Portions assisted by Claude (Anthropic).

NeonSynth is free software: you can redistribute it and/or modify it under the terms of the
[GNU Affero General Public License version 3](LICENSE) (AGPL-3.0-only), as published by the Free
Software Foundation. It is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See the license for details.

NeonSynth is built on [JUCE](https://juce.com), which it uses under JUCE's AGPLv3 option. If you
distribute NeonSynth, or software built from it, you must make the complete corresponding source
available under the same license; this repository is that source for the official releases.

Releases up to and including v1.3.0 were published under the MIT license; from v1.4.0 the project
is licensed under the AGPLv3.

The two fonts compiled into the plugin since v1.10.0 are under the SIL Open Font License 1.1:
[VT323](https://github.com/google/fonts/tree/main/ofl/vt323) by Peter Hull
([`fonts/OFL-VT323.txt`](fonts/OFL-VT323.txt)) and
[IBM Plex Mono](https://github.com/IBM/plex) by IBM ([`fonts/OFL-IBMPlexMono.txt`](fonts/OFL-IBMPlexMono.txt)).
The installer copies both licences next to the plugin.
The companion book's maths is printed in [STIX Two Math](https://github.com/stipub/stixfonts) by the STIX Fonts
Project, also under the SIL Open Font License 1.1 ([`docs/fonts/OFL-STIXTwoMath.txt`](docs/fonts/OFL-STIXTwoMath.txt)).
