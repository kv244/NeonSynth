# NeonSynth: developer notes

Building, testing and the layout of the source. For playing the instrument, read the
[user manual](NeonSynth-User-Manual.md); for an overview, the [README](../README.md).

Paths in this file are relative to the repository root.

## Building

### Prerequisites

| Tool | Version |
|---|---|
| CMake | 3.22+ (JUCE 9.0.7 needs it) |
| JUCE | 9.0.7: fetched by CMake when no `JUCE_DIR` is given (v1.11.1), or a checkout of your own |
| git | any recent version (CMake uses it to fetch JUCE) |
| C++ compiler | MSVC 2022 / Clang 10+ / GCC 10+ with C++20 |

### Steps

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The same two commands work in PowerShell on Windows.

CMake finds JUCE in one of three ways, the first that applies:

| How | When |
|---|---|
| `-DJUCE_DIR="/path/to/JUCE"` | A checkout of your own: offline, shared between several build folders, or CI's cached copy |
| `./JUCE` | A checkout inside the project folder (it is not in `.gitignore`, so keep it out of your commits) |
| Fetched (FetchContent) | Neither of the above: the first configure clones JUCE into `build/_deps/`, pinned to the commit of the 9.0.7 release (`ae9ad0d`) rather than the tag, so what NeonSynth builds against cannot move. Later configures reuse it |

With your own checkout, use JUCE 9.0.7 (`git clone --depth=1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git`).

### Build outputs

| Format | Path |
|---|---|
| Standalone | `build/NeonSynth_artefacts/Release/Standalone/NeonSynth.exe` |
| VST3 | `build/NeonSynth_artefacts/Release/VST3/NeonSynth.vst3/` |

On Windows, Release builds link Microsoft's C++ runtime (VCRUNTIME140, MSVCP140) into the
binaries, so a PC needs no Visual C++ Redistributable (v1.18.3). The Universal CRT, part of
Windows 10 and 11, stays a DLL, so the maths functions, and with them the sound, are the same ones
as in earlier releases. Debug builds use the runtime DLLs that come with Visual Studio.

### Build structure and speed

v1.11.1 rebuilt the CMake file for speed; nothing that ships changed.

- **Two libraries for the tests.** With `-DNEONSYNTH_BUILD_TESTS=ON`, JUCE and the engine are compiled once and linked by every test program, instead of once per program: `neonsynth_test_juce` (the JUCE modules the tests use, configured as a console application would be) and `neonsynth_engine` (every file of `neonsynth_cpp_sources` in `CMakeLists.txt`, the same list the plugin compiles: 26 `.cpp` files in v1.15.0, with the fonts). Before, each of the 23 programs compiled the JUCE modules it used, and 12 of them the processor too. A new test now costs only its own file. The plugin keeps its own copy of both, because its JUCE is configured as a plugin, which a test program must not be.
- **The numbers.** A cold build of the plugin and every test (2 cores, no compile cache) took 32 min 10 s at v1.11.0 and 6 min (359 s) at v1.11.1, measured on 23 November 2026: about 5× faster.
- **`NEONSYNTH_LTO`** (on by default): link-time optimisation for the plugin's Release build. It is the slowest step of the plugin's build and changes nothing you hear (`-ffp-contract=off` and no fast-math keep the arithmetic exact either way). It stays on for releases and for the Windows CI job that runs the compare test and pluginval, so what ships is what is tested; the Linux build job turns it off (`-DNEONSYNTH_LTO=OFF`), and so can you for local work. With GCC the final step runs on every core (`-flto=auto`).
- **ccache.** The Linux CI jobs (the GCC build, the sanitizers and the Clang integrity build) compile through ccache (`-DCMAKE_CXX_COMPILER_LAUNCHER=ccache`), cached between runs, so a run recompiles only what changed. The same flags work locally.
- **After v1.11.1: three more options**, all on by default, none changing the generated code (the compare test stays bit-identical):
  - **`NEONSYNTH_PCH`**: JUCE's module headers are precompiled once for the plugin, once for the engine and once for all the test programs, instead of being parsed again for every source file. Only NeonSynth's own files use it; JUCE's module sources compile as before. With ccache, set `CCACHE_SLOPPINESS=pch_defines,time_macros,include_file_mtime,include_file_ctime` (CI does), or ccache skips the files that use it.
  - **`NEONSYNTH_FAST_LINKER`** (Linux, GCC or Clang): links with mold when it is installed (`apt install mold`), or with lld under Clang.
  - **`NEONSYNTH_SPLIT_DWARF`** (Linux, Debug and RelWithDebInfo): debug information stays in `.dwo` files beside the objects instead of going through the linker.
- **What they gain**, measured on 23 November 2026 (2 cores, no compile cache, plugin and every test):

  | | before | after |
  |---|---|---|
  | Development build (`-DNEONSYNTH_LTO=OFF`): cold | 379 s | 355 s |
  | — rebuild after editing one `.cpp` | 7 s | 2 s |
  | — rebuild after editing one DSP header | 72 s | 36 s |
  | Release build (LTO on): cold | 437 s | 394 s |
  | — rebuild after editing one DSP header | 210 s | 162 s |

  A cold build is mostly JUCE's own module sources, which no option here touches. A Release build is mostly the LTO links of the Standalone and the VST3 (two minutes or more each, both shipped), so for day-to-day work configure with `-DNEONSYNTH_LTO=OFF`.
- **The include firewall (v1.17.2).** The processor's header no longer pulls in the voice and the effects, so editing one DSP header recompiles only the files that use it (see [Project Structure](#project-structure)). Measured on a different machine from the table above (4 cores, cloud, development build, ccache off, all targets), after a one-line edit to the header:

  | header edited | before: objects, time | after: objects, time |
  |---|---|---|
  | `Chop.h` | 89, 58.7 s | 22, 17.9 s |
  | `Reverb.h` | 75, 55.2 s | 5, 5.9 s |
  | `NeonSynthVoice.h` | 78, 55.1 s | 11, 10.8 s |

  Not covered yet: `Wavetable.h` still recompiles about 90 objects, because `FourierState` holds the wavetables by value, and `Lfo.h` recompiles 44 (through `LfoView.h`). The numbers are from a different machine than the 2-core table, so do not compare the two directly. RenderBenchmark is unchanged within noise (Callgrind: +0.014% instructions; `NeonSynthVoice.o` is byte-identical).
- **Windows CI has no compile cache.** sccache cannot cache MSVC files that use a precompiled header, and the release build, which has no cache either way, uses the precompiled header; giving the Windows check a cache would mean building it differently from the release it guards.
- **JUCE by FetchContent** when no `JUCE_DIR` is given (see [Steps](#steps)).
- **Python dependencies with hashes.** Each `requirements*.txt` (`requirements-test.txt`, `docs/requirements-manual.txt`, `docs/figures/requirements.txt`) is compiled by pip-compile (pip-tools) from the `.in` file beside it, which lists only the top-level packages; every package in the `.txt`, dependencies included, is pinned with its hashes, so `pip install -r` refuses a file that differs. To change a version, edit the `.in` and recompile the `.txt`; the command is in the `.in` file's header, for example:

  ```bash
  pip install pip-tools
  pip-compile --generate-hashes --allow-unsafe --strip-extras --no-emit-index-url \
              --output-file requirements-test.txt requirements-test.in
  ```

- **Dependabot** (`.github/dependabot.yml`) proposes updates to the three Python requirement sets as pull requests once a month, at most three open per set; CI checks each like any other change.

---

## Sequencer engine notes

- Every step is placed on an exact sample, derived from the transport each block, so timing does not drift and does not depend on the host's buffer size. Without a host transport (the Standalone, or SYNC off) the internal clock is counted in samples since the last tempo change, not summed block by block (v1.11.0): a running sum gathered rounding error, which at one-sample blocks and 192 kHz put a step one sample late (`SweepTests`). The synth also starts every note on its exact sample (it renders up to each MIDI event rather than in 32-sample chunks).
- Small irregularities in the host's beat position — a tempo change inside a block, rounding — of up to 2 ms are treated as continuous playback; only a real jump (a loop or locate) releases held notes.
- With SYNC on in a DAW, the sequencer follows the DAW's transport: press play in the DAW to hear it.
- The sequencer and the keyboard never cut off each other's notes, even on the same pitch: the sequencer plays on its own MIDI channel, and keyboard input is moved to channel 1 whatever channel it arrives on.
- The pattern (16 × on / note / velocity / tie / slide) is saved in the plugin state with the session and presets. Sessions saved with earlier versions load with the default pattern; patterns saved before v1.11.0 have no tie or slide attributes, which read as off.
- LENGTH (1–16) wraps the step index; swing follows the absolute step count, so it stays on the beat with an odd length (v1.11.0).
- A tie holds the note in the queue past its gate until the next step fires. A slide is sent on channel 16 as four events at one sample: CC 68 = 127, the new note-on, the old note-off, CC 68 = 0. `PlayingSynthesiser` takes a channel-16 note-on while CC 68 is down as a legato step of the voice holding the old note; an overlap without the mark (gate 100%, swing) retriggers as before.
- The pattern tools (`PatternTools`), 32-level undo (`PatternHistory`) and step entry (`NoteEntry`) are pure functions and classes in `StepSequencer.h` for the message thread; the pattern row (`src/gui/PatternRow.h`, `.cpp`) wires them to the controls.
- The engine is `StepSequencer.h` (the class, its timing model and contracts) and `StepSequencer.cpp` (since v1.13.0: `process`, note starts and note-offs, the scale helpers); it depends only on `juce_audio_basics` and is covered by its own unit tests (`tests/StepSequencerTests.cpp`, see [Unit tests and benchmark](#unit-tests-and-benchmark)). The controls are described in the manual's sequencer chapter.

---

## Unit tests and benchmark

Configure with `-DNEONSYNTH_BUILD_TESTS=ON` to add the unit tests and the benchmark. `ctest` runs every unit test:

```bash
cmake -S . -B build -DNEONSYNTH_BUILD_TESTS=ON
cmake --build build --config Release --target unit_tests RenderBenchmark
ctest --test-dir build -C Release --output-on-failure
```

There are 60 programs. `ctest` knows 58 of them: the 13 unit tests in `NEONSYNTH_UNIT_TESTS`, which link only JUCE, and the 45 in `NEONSYNTH_ENGINE_TESTS`, which link the engine (every program in the table below except `RenderBenchmark`, which is run by hand; `UiFilm`, the other one left out, films the window for the teaser and is built only when named). A new test needs only its name in one of the two lists.

CI also configures with `-DNEONSYNTH_WARNINGS_AS_ERRORS=ON`, so a compiler warning in NeonSynth's own code fails the build. It is off by default, so a newer compiler cannot stop anyone from building locally. One warning is switched off for the project, `-Wfloat-equal` (GCC and Clang), because the code compares floats exactly on purpose; the CMake file says why.

| Program | What it checks |
|---|---|
| `StepSequencerTests` | Sequencer timing, gate, swing, rates, block-size independence, stop and loop handling, tolerance of small transport drift, triggers disabled, retriggering, step packing; a swung odd step with a long gate overlapping the next (the gate is a fraction of the nominal step) |
| `VoiceEnvelopeTests` | The voice envelope: identical to `juce::ADSR` with fixed settings, releases that survive parameter updates, sustain slew, retriggering, release-time changes |
| `OscillatorTests` | The oscillators: pitch and DC offset of every waveform, level at high pitch, band-limited saw step, waveform changes waiting for the cycle boundary, phase kept across pitch changes; the Random source's repeatability, range, step statistics (one level replaced per cycle), pitch, and band-limited steps; aliasing of square, saw and triangle against v1.5.0 at C7 and C8, harmonic levels, the phase-step limit |
| `ChopTests` | CHOP: Overtone 0% bit-identical to no CHOP, 100% silences and 200% inverts the chopped steps, Comb 1 / 2 / 8, band-limited edges, fading out as steps get too short, the Random source |
| `SculptTests` | Noise and Fold: bit-identical when neutral, repeatable noise at a steady level across the knob, fold aliasing against a plain fold, peak, DC, a flat response at partial mix |
| `SampleDataTests` | The sample: mono mix, −1 dBFS normalisation, 24-bit grid, 60 s cap, decimated copies (pitch kept, aliasing removed), exact FLAC round trip, file loading, the built-in pad, and the lock-free hand-off freeing replaced samples only when safe, including 2000 swaps under load |
| `SampleReaderTests` | Sample playback: pitch tracking (and across sample rates), which band-limited copy each pitch reads, no aliasing at +24 semitones, steady level through crossfaded loops, smooth off-cycle loops, One-shot ends, Loop until release, start offset, the sample reference count |
| `GranularTests` | The granular source: bit-identical renders from the same seed, grain counts at 5 / 50 / 200 per second, steady level across size and density, pitch, the 32-grain cap, scan speed and freeze, retrigger without cutting grains, stopping, the sample reference; a grain bent up past the end of a short sample renders identically for blocks of 32, 128, 512 and 1024 on every SIMD path and ends at the end of the file (v1.11.1) |
| `LfoTests` | The LFO: each shape's values, rate accuracy from 0.02 to 20 Hz at three sample rates, synced phase from a song position and across loop jumps, continuity across block sizes, Random's repeatability and steps, the 2 ms slew and the 10 ms shape crossfade |
| `ModulationTests` | Pitch bend, mod wheel and the modulation buffers: bend ranges, the 5 ms glide, events landing on their sample, controller 121, the 14-bit wheel, vibrato depth and rate, no buffers while idle (so old sessions stay bit-identical), the tremolo never above unity, depth smoothing, repeatability, blocks larger than the buffers |
| `PitchTests` | Pitch modulation in every source through whole voices: Oscillator, Random, Sample and Granular at +12 and −7 semitones, an all-1.0 buffer bit-identical to none, a 0 to +24 semitone sweep across the Sample source's copies without a click, moving a note between copies |
| `MidiModulationTests` | Pitch bend and the mod wheel through the whole processor: keyboard and sequencer notes (Replace and Layer) both bend, a bend mid-block starts on its sample, the wheel's vibrato, LFO CUTOFF moving the brightness |
| `RealtimeSafetyTests` | Hooks `operator new`/`delete` and fails if `processBlock` allocates or frees while rendering chords, the sequencer, every waveform and every source, the LFO on all three depths, pitch bend, the mod wheel and the Voices limit moving, as another thread keeps replacing the sample |
| `ParameterLayoutTests` | Every parameter's ID, place, type, range, skew, default and choices against `tests/parameter-layout.txt`: parameters may only be appended (hosts store sessions by ID and normalised value). After appending one, update the reference with `ParameterLayoutTests --write` |
| `EditorTests` | Opens the editor offscreen and drives it with mouse events: every parameter has a control (and a hint), each source shows its own controls with nothing overlapping, the RING tab, the window's size and limits, knobs, boxes and buttons write their parameter in one gesture and follow it, the voice lights, OUTPUT and MODULATION. Finds controls only by component ID, so it carries over to a new layout. On Linux the editor tests need an X display (`xvfb-run`). v1.14.0: split in four for size (with the three below), sharing `tests/EditorTestHelpers.h` |
| `EditorViewTests` | v1.14.0, split from `EditorTests`: the step grid, the CHOP strip, the sample markers, a replaced sample being freed once its notes end and a background load that is overtaken, the four envelope points and the AMP / FILTER tabs |
| `EditorLookTests` | v1.14.0, split from `EditorTests`: the view buttons, and the ? button (it opens the manual through a stub launcher: the installed PDF, else GitHub); Esc cancels a waiting MIDI learn, the SCANLINES switch (clicks pass through, the choice is saved), the CRT look's text contrast (4.5:1 on the glass) and that its backdrop and graticules are drawn once and reused; every view painted at 75%, 100% and 150% for every source (set `NEONSYNTH_SNAPSHOT_DIR` to keep the pictures); what is kept with the plugin's state |
| `HarmonicsViewTests` | v1.14.0, split from `EditorTests`: the HARMONICS view, the SPECTRUM's aliasing marks and DRAW one cycle (v1.12.0) |
| `PageTests` | v1.14.0, the editor's pages: PLAY by default with ENVELOPE, FILTER and MODULATION at exactly their v1.13 bounds; the tabs switch the page by a click and by Ctrl+1 to Ctrl+4 (v1.16.5: Ctrl+4 shows GRAIN, and a page number past the last opens the last page), each with a hint; the FEEDBACK panel is drawn in `neon::hot` only on FEEDBACK; SOURCE, the scope, OUTPUT, the header and the SEQUENCER stay on every page; nothing shown overlaps on either page; the header's items in order, none overlapping, inside the header band, every button's text at full size, at 75%, 100% and 150%; the page kept with the session (PLAY for a session without one). Shares `tests/EditorTestSupport.h`; needs an X display on Linux |
| `ScreenshotTests` | v1.14.0, each page rendered offscreen and compared with `tests/screenshots/<page>.png` (see [The editor's pages and the screenshot test](#the-editors-pages-and-the-screenshot-test)); `--write` regenerates the references. Needs an X display on Linux |
| `SessionStateTests` | Saving and loading sessions: round trips, the embedded sample, missing and changed files, and sessions saved by v1.2, v1.4, v1.5 and v1.10 (`tests/fixtures/state`): each loads with every newer parameter at its neutral default, plays, and renders the same once saved again |
| `StateFuzzTests` | About 1 600 damaged and hostile sessions (truncated or garbled XML, bad embedded-sample text, parameter values that are not numbers, deep nesting, huge patterns, long paths), seeded so a failure repeats; after each the plugin must still render finite audio, and the cases that crashed or hung v1.10.0 stay in the list |
| `PlayingTests` | GLIDE, LEGATO, HOLD and the voice side of SLIDE: the glide reaches its pitch in the set time, evenly in octaves, for intervals up and down, in every source; LEGATO keeps the envelope through overlapping keys and returns to the key still held, and does nothing above one voice; HOLD keeps keyboard notes, releases them when switched off, passes sequencer notes and latches Transpose; the slide MIDI glides the held voice, also to the same pitch, while unmarked overlaps retrigger as before; at the defaults the renders are identical to ones that never touch these controls; no clicks when switching them while notes sound |
| `PresetTests` | The factory data (158 presets, unique names, known categories, real parameter IDs and values in range, valid patterns and CHOP text); every factory preset loads, renders finite under −6 dBFS and ends in silence (it prints each one's peak); save and load round trips (parameters, ties and slides, CHOP, the embedded sample) and keep the window's view settings; the user folder, sorting and wrap-around stepping; the program list and the host's program notifications, and a restored session reporting its program; broken preset files refused; the preset bar's controls, menu and painting |
| `VoiceStealingTests` | Which voice a new note takes below 16 voices: a free voice, else the oldest on the same note, else the oldest released (key up and not held by the pedal), else the oldest; hand-written cases at 1, 4 and 15 voices, then seeded random sequences with repeated pitches and pedal moves checked against a reference `juce::Synthesiser`; at 16 voices JUCE's own choice is unchanged |
| `RouterTests` | The MIDI router on its own (v1.11.1), with no processor, host or parameters (28 checks): keyboard input moved to channel 1; HOLD keeping note-offs back and sending them at the block's first sample when it goes off, never touching the sequencer's notes, and latching the key in Transpose; the ENTER queue (note-ons with their velocities, in order, also in Replace mode; no note-offs; a full queue drops notes; nothing while disarmed); the internal clock putting steps on their exact samples whatever the block size, carrying on from the beat reached after a tempo change, restarting at beat 0, and following or ignoring a host transport with SYNC on or off |
| `SweepTests` | Every source and the sequencer at 44.1, 48, 88.2, 96 and 192 kHz with blocks of 1, 31, 64, 512 and 4096 samples and a changing sequence: finite output under the soft clipper's ceiling, the note at its pitch, audio identical sample for sample whatever the block sizes, sequencer steps on their exact sample on the internal clock and a host transport, and glide, tie, slide and LENGTH identical for every block plan |
| `FourierTests` | v1.12.0, the shared base: the four presets' tables against the textbook waves (Gibbs overshoot 9% of the jump), table n holding exactly harmonics 1..n, `harmonicsBelowNyquist()`, the triple-buffered `WavetableBank` (a held set is never rebuilt, also under a concurrent writer: the TSan job's race check), and `<Harmonics>` / `<Drawing>` in the session (round trips exactly, absent in sessions that never used them, damaged values ignored) |
| `FourierDspTests` | v1.12.0, NAIVE and CUSTOM in the oscillators: the naive waves equal the textbook formulas; with both off, output is bit-identical to a frozen copy of the v1.11.1 oscillators and CHOP; a band-limited custom wave at C8 has nothing folded within 165 dB, while NAIVE's folded partials land where predicted; HARMONICS changes, a glide across band edges and a new spectrum mid-note stay under the click threshold |
| `RingFmTests` | v1.13.0, the ring modulator and FM: a sine through the ring at RATIO 2 is exactly f0 and 3 f0 (nothing else above -100 dB); FM's sidebands follow the Bessel functions within 0.5 dB on the sine and on CUSTOM; the carrier's level stays within 1e-6 over a minute, steady and under vibrato; MIX 0 and INDEX 0 render bit-identically on every source whatever RATIO, HZ and TRACK say; TRACK follows a pitch bend; turning MIX and INDEX stays under the click threshold |
| `FeedbackTests` | v1.14.0, the feedback stage (`src/dsp/Feedback.h`): all amounts at 0 leave the stage off and render bit-identically on every source whatever TUNE says; the soft clip is odd, bounded and within 1e-4 of tanh; the Hermite tap delays a tone by a fractional length; 10 s of each route at +-full (DELAY +-98%) on every source with RES 100% and FOLD DRIVE 10 at 44.1, 48, 96 and 192 kHz is finite and has its DC under -60 dBFS; a held note at each route's full amount keeps the soft clipper engaged on at most 1% of samples, a released one is silent within RELEASE + 2 s; DELAY's comb peaks within 5 cents of f0 / TUNE (half that for negative amounts) from MIDI 36 to 96; turning each amount and TUNE stays under the click threshold; -> PITCH's aliasing at MIDI 48 and 96 is no worse than v1.13's FM at the same deviation. `FeedbackTests --quick` skips the 10 s renders |
| `ChorusTests` | v1.15.0, the chorus (`src/dsp/Chorus.h`): skipped at MIX 0 (with RATE and DEPTH moved, the processor's output bit-identical), active through its fade to 0; an impulse comes back 15 ms later at DEPTH 0; exactly dry while the lines fill after a stop or `reset()`; level within 0.5 dB of dry at MIX 100% (sines, a saw chord, pink noise); stereo correlation falling as DEPTH rises; no click when MIX, DEPTH or RATE move; finite at 44.1 to 192 kHz |
| `EchoTests` | v1.15.0, the echo (`src/dsp/Echo.h`): skipped at MIX 0; an impulse's repeats on the expected samples for every division at 60 to 180 BPM and for TIME 1 ms to 2 s, at 44.1 to 192 kHz; PING-PONG alternating L, R; at FEEDBACK 95% and TONE 20 kHz each repeat lower than the last and none above the loop's ceiling; the measured tail within `tailSeconds()`, also through the processor's reported tail; no click through a TIME sweep, a jump, a tempo change or the other controls moving; `reset()` silences it |
| `PitchEnvelopeTests` | v1.15.0, the pitch envelope (`src/dsp/PitchEnvelope.h` and the voice): the pitch at note start within 5 cents of the note plus AMOUNT (±12, ±48) and within 5 cents of the note after DECAY, on the Oscillator, Sample, Granular and Random sources; carried on by LEGATO and SLIDE, restarted by other notes; no click on a retrigger; AMOUNT 0 (and AMOUNT or DECAY moved mid-note) bit-identical; finite at 44.1 to 192 kHz |
| `ReverbTests` | v1.15.1, the reverb (`src/dsp/Reverb.h`): skipped at MIX 0; decay (T60) within 10% of 0.4 s, 1.55 s and 6 s at SIZE 0, 50 and 100%, measured by a late-tail fit; DAMPING makes the highs die sooner; the tail is under -120 dBFS after `tailSeconds()`; stable at 44.1 and 192 kHz and falls away after the input stops; the two sides are decorrelated; clicks when MIX and SIZE move; reset gives silence; the parameters are wired. |
| `VelocityTests` | v1.16.1, velocity response: VEL -> AMP and the FM, fold, pitch and feedback routes (`applyVelocity`); at their defaults the output is that of v1.15, and the extremes stay finite |
| `StepKeysTests` | v1.16.1, the computer keyboard's step keys through the editor and the synth (needs an X display on Linux) |
| `AftertouchTests` | v1.16.2, aftertouch (`src/dsp/Aftertouch.h`) through the processor: every route at 0 changes nothing, bit for bit; AT -> AMP at 100% is silent without pressure and never louder than the note with it; a note started under pressure hears it at once; polyphonic aftertouch reaches only its own key; AT -> CUTOFF opens a low-passed saw and AT -> VIBRATO moves the pitch, both finite; the PRES bar follows the last message |
| `ChordTests` | v1.16.2, CHORD (`src/plugin/Chord.h`): each type's notes and the Diatonic triads for each KEY and SCALE; the router's chord path (newest key wins, the chord ends with its key, not played from the sequencer or the step keys unless CHORD STEPS is on, the VOICES limit dropping the top notes, HOLD); CHORD STEPS (v1.17.0): steps and step keys as chord roots, shared notes kept at GATE 100%, a slide moving each voice of the chord, nothing left sounding after STEPS off or a stop |
| `MidiLearnTests` | v1.16.2, MIDI learn (`src/plugin/MidiLearn.h`, `.cpp`): learning a control, absolute and relative encoders, the controllers never learnt, saving and restoring the mapping, and the MiniLab 3 map |
| `GrainMovementTests` | v1.16.5, the grain cloud's new controls through the whole processor (`src/dsp/GrainMovement.h`, `StereoCloud.h`): PAN SPREAD 100% makes the two channels differ and keeps the cloud's level (within 1.5 dB), stays finite on a mono bus, and turning it up under a held note does not click; the per-grain places and lengths the GRAIN page reads from the telemetry; FREEZE holds the head while POSITION still moves it. That every default renders as v1.16.2 is `tests/compare_versions.py`'s and `GranularTests`' check (the generator is never called with both spreads at 0) |
| `GrainPageTests` | v1.16.5, the GRAIN page opened offscreen, sharing `EditorTestHelpers.h` with `EditorTests` (needs an X display on Linux): SIZE SPREAD, PAN SPREAD, FREEZE, SCAN SYNC, the view and the stereo field shown inside the page; the switches write their parameter in one gesture; the knobs return to 0 on a double-click; the readouts ("±40%", "60%", "0%"); HEAD and its tag for FREEZE, SCAN SYNC and neither; SOURCE's SCAN readout with SCAN SYNC ("1 bar >", "< 1/4") within a 7-knob slot, dimmed while FREEZE holds; a drag on the view moves POS in one gesture; on another source the controls are dimmed but live |
| `StepProbabilityTests` | v1.16.5, step chance, compiled into the `StepSequencerTests` program (`tests/StepProbabilityTests.cpp`, so that `StepSequencerTests.cpp` stays under 50 KB): the packing of bits 19 to 25 (older words read 100%); steps at 100% and steps that are off never draw; each of 16 steps' play rate over 10,000 cycles within 1.5 points of its chance, with 0% never and 100% always playing; a render from the same transport start repeats whatever the block sizes, a different start differs, and successive cycles vary; a tie or slide onto a skipped step ends there; the pattern tools, UNDO and ENTER carry the chance |
| `EditorMovementTests` | v1.16.5, compiled into the `EditorTests` program (`tests/EditorMovementTests.cpp`, so that `EditorTests.cpp` stays under 50 KB): Alt-drag and Ctrl-drag set a step's chance in one gesture (one UNDO step), Alt + wheel moves it by 5, Alt + click without a drag does nothing, the tag and the fill; and the LFO FEEDBACK knob on the FEEDBACK page with its readout and the tag on the loop picture |
| `PresetBarTests` | v1.17.1, compiled into the `PresetTests` program (`tests/PresetBarTests.cpp`, with the shared helpers in `tests/PresetTestHelpers.h`, so that `PresetTests.cpp` stays under 50 KB): the preset bar, its menu and stepping, and with a display its windows (SAVE, the replace question, the warnings, Load a preset file...) |
| `HeardCycleTests` | v1.17.3, the cycle behind SHAPE's HEARD trace (`src/plugin/HeardCycle.h`, `tests/HeardCycleTests.cpp`) |
| `ArpTests` | v1.18.3, the arpeggiator: its orders, octaves and pool alone (`src/sequencer/Arpeggiator.h`, in `tests/ArpRuleTests.cpp`), and the router playing it: the clocks, HOLD, CHORD, ENTER, every block size, no stuck notes |
| `ArpGuiTests` | v1.18.3, ARP in the window (needs an X display on Linux): the two menus' places and entries, none cut; what is dimmed and its hints; the header line in each state, and paged when too wide; the step grid's notes, boxes, dashes and STORED; ENTER's pause. `--write <folder>` saves pictures of it at 200% |
| `TooltipTests` | v1.18.3, every control and view has a mouse-over hint, with ARP on too, and the hints' look (needs an X display on Linux) |
| `VisualizerTests` | v1.18.4, the Standalone's visualizer (needs an X display on Linux): the feed, the scene and its detail levels, OpenGL's picture against the software's, the flash limit (`--every-preset` measures the whole factory bank; run it when presets are added), the software fallback, the window's place, full screen, that only the Standalone has it, and audio unchanged with it open. `--write <folder>` saves pictures of both renderers |
| `CycleAnalysisTests` | v1.12.0, DRAW's analysis: known harmonics come back within 1e-5, DC is dropped, a drawn square gives the SQUARE levels, levels above 1 are scaled down together, phases stay in range, the resynthesis matches the tables |
| `FavouritesTests` | v1.17.2, the favourites file (`src/state/Favourites.h`, `.cpp`) in a temporary folder, never the real Documents/NeonSynth: toggling marks and unmarking them, with `factory:` and `user:` keys kept apart and unusable keys refused; the file round trip (one line per entry, the "Favourites only" switch as its own line, no temporary file left); two instances sharing the file, each re-reading before a change; damaged files (binary, bad UTF-8, control characters, overlong lines, a BOM and CRLF) and a file over 64 KB taken as empty, a file that cannot be written; unknown lines kept in their places; marks kept after presets are appended to the bank; stepping through only the favourites, including with one and with none |
| `MidiLoggerTests` | v1.15.0, the MIDI logger alone (`src/plugin/MidiLogger.h`, `.cpp`): one line per event in the format `log_to_midi.py` reads, timed from the sample counter (a rate of 0 counts as 1 Hz); SysEx over 16 bytes cut and marked; nothing logged before `start()` or after `stop()`, `start()` truncating the file and failing on one that cannot be opened; the writer thread writing while logging goes on; a full FIFO's dropped events counted, none lost uncounted; the log path from `NEONSYNTH_MIDILOG`, `BASICSYNTH_MIDILOG` and the Standalone's `--midilog`, and the -2, -3 suffixes of later instances |
| `RenderBenchmark` | Times `processBlock` directly (no host) for idle, one note, 16 voices, 16 voices on each of the Sample, Random and Granular sources, 16 sculpted voices (CHOP, Noise and Fold all on), the LFO on the cutoff, the mod wheel's vibrato and a moving bend on the granular source (all on 16 voices), 16 sawtooth voices through the ring modulator and through FM (v1.13.0), `sculpt 16` with all three feedback routes at 50% (`feedback 16`, v1.14.0), `sculpt 16` through the chorus, the echo and both at MIX 50% (`chorus`, `echo`, `effects`, v1.15.0), 16 notes with a +24 semitone pitch drop retriggered every 250 ms (`pitch drop 16`, v1.15.0), a dense sequencer + chords load, aftertouch on 16 voices (`touch 16`, v1.16.2) and CHORD Maj7 played by four keys in turn (`chord maj7`, v1.16.2). `RenderBenchmark --grains [rounds]` (v1.11.1) times only the granular loads on each grain loop (see [Performance](#performance)) |

### The editor's pages and the screenshot test

Since v1.14.0 the middle row of the editor (x 428 to 1264, y 356 to 630: right of SOURCE, between the scope / OUTPUT and the SEQUENCER) is a *page*, chosen by the tabs after SCANLINES in the header or by Ctrl+1 to Ctrl+4. SOURCE, the scope, OUTPUT, the header and the SEQUENCER are on every page. Which page is shown is view state, not sound: the session property `page` (0 = PLAY, the default; 1 = FEEDBACK; 2 = FX; 3 = GRAIN), like `view`, `envelopeTab`, `sourceTab` and `scanlines`, never a parameter.

- `src/gui/Page.h`: the base class. A page is a transparent component covering exactly `Page::area`; it owns its controls and lays them out in `layoutPage()`, which the editor calls only while the page is shown; `place()` takes design coordinates, so a page's code keeps the editor's grid. It adds its panels (`paintPanels`) and titles and labels (`paintLabels`) to the editor's cached backdrop, and while shown the editor's 30 Hz timer calls its `refresh()`. A change to its backdrop (a tab's colour) goes through `backdropChanged()`.
- `src/gui/PlayPage.h`, `.cpp`: PLAY, the ENVELOPE, FILTER and MODULATION panels, moved out of the editor unchanged (same bounds, same pixels).
- `src/gui/FeedbackPage.h`, `.cpp`: FEEDBACK, one panel over the whole row in `neon::hot`; its controls go in `contentArea()`.
- `src/gui/PageBar.h`, `.cpp`: the tabs; each is a `TextButton` with the ID `<name>PageTab`.

Adding a page (v1.15's FX, v1.16's GRAIN): a class derived from `Page`; a slot in `NeonSynthEditor::pages` (raise `numPages`) made in the editor's constructor; a tab in the `pageBar` list in `NeonSynthEditor.h` (its name, hint and width; the order is the page's number and its Ctrl key); room for the tab in the header (`PageTests` checks the header still fits at 75%, 100% and 150%); and the page's reference in `ScreenshotTests`' `pages` list.

**The screenshot test** (`tests/ScreenshotTests.cpp`) renders the editor with `createComponentSnapshot` at 100% (1280 x 860) in a fixed state: a new processor's defaults, the page chosen through the session, no audio ever rendered (the scope is fed nothing and the voice lights stay idle). No window is opened and no window manager is needed. JUCE draws the text in software from the embedded fonts, so the image does not depend on the machine; for small differences between machines a pixel only counts as different when a channel differs by more than 24 of 255, and a page fails when more than 0.05% of its pixels differ. On a failure it prints the page, how many pixels differ, the largest difference and the box they lie in, and writes `<page>-actual.png` and `<page>-diff.png` (red on the dimmed reference) into `./screenshot-diffs` (`--out DIR` elsewhere); the `screenshots` job in `build.yml` keeps them as an artifact. The references are `tests/screenshots/play.png` and `feedback.png`. A change that moves anything on screen updates them in the same commit:

```bash
build/ScreenshotTests_artefacts/Release/ScreenshotTests --write   # Linux: under xvfb-run, or with DISPLAY set
```

### The integrity job

`tests/integrity.py` (Python 3.9+, standard library only) makes the checks a compiler cannot:

```bash
python tests/integrity.py            # every check; exits 1 if any finds a problem
python tests/integrity.py --list     # also prints what each check looked at
python tests/integrity.py --cppcheck # cppcheck, filtered (cppcheck 2.13 or newer)
```

| Check | What it requires |
|---|---|
| version | The same x.y.z in `CMakeLists.txt` (project and plugin), `installer.nsi`, the manual's "Applies to" line and its newest "What's new in this version" entry, the cover (`docs/images/cover.json`, written by `docs/figures/cover.py`), the newest CHANGELOG row and the release the README's sound diagram was last checked against (`docs/figures/dsp_architecture.py`, since v1.18.3) |
| parameters | Every parameter in `tests/parameter-layout.txt` is named in the manual by its label (since v1.17.1 the manual only; the help page is gone) in the window; `PARAMETER_TERMS` in the script lists the words that count, so a new parameter needs a line there |
| links | Every local path the manual, the README, this file and the companion books link to or quote in backticks exists, and so do links into this repository on GitHub that point at master, main or the version being released |
| constants | Each tuning constant several places depend on (the soft clipper's knee and ceiling, the voice count, the 5 ms hard-stop fade and others) is defined once |
| presets (v1.13.0) | The manual's factory bank table lists exactly the presets of `src/state/FactoryPresets.h`, in order, with the same program numbers, names and categories, and `numFactoryPresets` in `PresetManager.h` is their count |
| symbols (v1.13.0) | Every code name the manual, the README, this file and the companion books quote in backticks (`Chop::apply`, `prepareLegatoStep`, `filterEnvOctaves`) still exists: each part of a qualified name, and every camelCase or snake_case word, must appear in `src/`, `tests/`, the Python tools or `CMakeLists.txt` (`juce::` and `std::` names are not checked). A rename that leaves the documents behind fails here; the check cannot tell whether the prose around a name is still true, which stays the release review's job |
| sizes (v1.14.0) | No C++ or Python file in `src/` or `tests/` (and `CMakeLists.txt`) is over 50 KB (since v1.17.1; 100 KB before); one over 40 KB is printed as a warning so it is split first. The per-sample DSP headers (`src/dsp/*.h`) and `src/state/FactoryPresets.h` are exempt. `docs/` is not checked: the manual and the books stay single files |

`tests/doc_consistency.py` (v1.18.2, standard library only) reads the manual, the companion book, the README and this file against the code, for the kinds of stale text a reviewer's audit of v1.18.0 found: preset and parameter counts (and "programs 0 to N", "indices 0 to N") against `numFactoryPresets` and `tests/parameter-layout.txt`; any arrow chain of the output stages against the order `NeonSynthProcessor` runs them (CHARACTER, tremolo, chorus, echo, reverb, GAIN, clipper); each effect's MIX law (an effect whose code adds the wet signal to the full dry one must not be called a crossfade, and the other way round); the README Highlights and the manual naming every page tab and effect; the README's newest release row against `CMakeLists.txt`; and version-neutral running text: the documents say "NeonSynth", never the name followed by a release number, so a release need not edit them (Julian, 17 Dec 2026; history says "in v1.7.1", and only the version lines carry the release). Text under an older release's own heading (the manual's What's new), a book edition note, or a sentence that names only older versions counts as history and is skipped; a line can opt out with `<!-- history -->`. It cannot tell whether other prose is true. The Integrity workflow runs it on every pull request, and `release.yml` runs it before building a release (`python tests/doc_consistency.py --list` prints what it read from the code).

`.github/workflows/integrity.yml` runs it on every push and pull request, in three jobs: the seven checks above, cppcheck (`--enable=unusedFunction,style` on `src/` and `tests/`, with each filtered finding given its reason in the script), and a Clang build of the plugin and every test with the integrity warnings as errors (`-DNEONSYNTH_INTEGRITY=ON`), followed on a pull request by clang-tidy (`tests/clang-tidy.yaml`) on the C++ files it changes. Since v1.13.0 it also runs every Sunday at 18:43 UTC and on demand (Actions → Integrity → Run workflow), and those runs give clang-tidy every file in `src/` and `tests/`, so findings in files no pull request touches cannot build up.

### Private builds

A version that is not released to the public (the [roadmap](../ROADMAP.md) marks them) is finished and merged like any other, but **no
tag is pushed**: a `v*` tag publishes a release. Instead, on GitHub choose Actions, Private build, Run workflow, on
master. The installer, the manual and the companion book then wait in a draft at the top of the Releases page, which
only people with write access to the repository can see. Each run makes a new draft and leaves the earlier ones; don't
press Publish on any of them. The site, the update check and the download counts keep to public releases.

- The version's rows in the README and `CHANGELOG.md` say `[vX.Y.Z]` without a link, and "Private build" for the date.
- The code panel's source links name the build's commit (`NEONSYNTH_SOURCE_REF` in `CMakeLists.txt`), since there is no tag.
- The compare test's reference and the coverage baseline stay at the last public release until the next one.
- The code is public all the same, and so is the build's log.

### Sanitizers

`-DNEONSYNTH_SANITIZE=ON` (GCC or Clang, a Debug or RelWithDebInfo build, without warnings as
errors) builds the plugin and every test with AddressSanitizer and UndefinedBehaviorSanitizer;
`ctest` then runs each test with leak detection on and stops at the first report. CI runs this
as the `sanitizers` job on Ubuntu.

`-DNEONSYNTH_TSAN=ON` (v1.12.0; GCC or Clang, Debug) builds with ThreadSanitizer instead, so a
data race between the audio thread and the others fails the tests; it leaves out
`RealtimeSafetyTests`, which replaces `operator new` as TSan's runtime does. CI runs it as the
`tsan` job. `tests/tsan-suppressions.txt` may list reports inside JUCE only, each with its reason;
it is empty, as none was needed. With Clang, the sanitizer runtime is a separate package
(`libclang-rt-<version>-dev` on Ubuntu).

`-DNEONSYNTH_COVERAGE=ON` (v1.12.0, Clang) instruments the code for source-based coverage. The
`coverage` job runs the unit tests, merges their profiles with `llvm-profdata` and writes the line
coverage of each file in `src/` to the job summary, with the HTML report as an artifact. Since
v1.13.0 `tests/coverage_gate.py` also judges it, and a failure fails the check (GitHub's failure
email is the alert):

- **Floors.** Each folder of `src/`, and the engine (every folder but `gui`) taken together, keeps
  at least the line coverage in `tests/coverage-floors.txt`. They were set about two points under
  the figures of 28 Nov 2026: dsp 96.4%, sequencer 98.0%, state 95.6%, plugin 90.9%, gui 92.6%,
  engine 94.7%; state, plugin and engine went up a point at v1.13.0's release (94, 89, 93). Raise a
  floor when coverage rises; lower one only with the reason in the commit.
- **No silent drops.** An engine file more than 2 points under its figure in
  `tests/coverage-baseline.json` fails, even while its folder clears the floor: new code merged
  without tests. A file new since the baseline is judged by the floors alone. At each release,
  after looking at what changed, record a new baseline from the job's summary file:
  `python tests/coverage_gate.py coverage-summary.json --write-baseline`.
- **Locally.** `bash tests/coverage_local.sh` builds and measures the way the job does (Clang,
  Debug, `build-cov/`) and runs the gate; `--write-baseline` records the baseline from that run.
  It first clears stale builds, since a coverage build is about 3 GB (one filled the disk on
  29 Nov 2026): every `build*/` in another worktree whose branch is already merged into
  `origin/master`, except the latest release's `build/`, kept as the local reference for
  `tests/compare_versions.py`. `--dry-run` lists what it would clear; `--keep-stale` skips it.

The unit tests are what is measured. Code only the Python suite reaches (the MIDI log's file
writing, for one) shows as uncovered here.

### Performance

`RenderBenchmark` on the development machine, 48 kHz with 512-sample blocks (share of one CPU core in real time). Since v1.11.1 the test programs, RenderBenchmark included, are built without link-time optimisation (the plugin keeps it), and the voice and editor have .cpp files, so these figures are not directly comparable with those of earlier releases:

| Load | CPU |
|---|---|
| Idle | 0.01% |
| One note | 0.10% |
| 16 voices at full velocity | 1.7% |
| 16 voices playing the built-in sample, looped | 1.0% |
| 16 voices on the Random source | 1.1% |
| 16 sawtooth voices with CHOP (Overtone 100%, Comb 4), Noise 30% and Fold (Drive 5, 100%) | 5.0% |
| 16 voices on the granular source, 32 grains each (200 grains/s of 250 ms: the worst case) | 6.2% |
| Sequencer at 1/32, 240 BPM, plus an 8-note chord every 250 ms | 1.3% |

v1.13.0's stages, measured with RenderBenchmark on the Linux build machine (2 cores, another build running, so read them against `sculpt 16` and `saw 16` from the same run: 3.4% and 1.1% there), until they are measured on the development machine:

| Load (v1.13.0) | CPU, Linux |
|---|---|
| 16 sawtooth voices, RING at RATIO 1.41, MIX 100% (`ring 16`) | 1.7% |
| 16 sawtooth voices, FM at INDEX 3 (`fm 16`) | 1.8% |
| 16 voices with CHARACTER Analog Warmth at MIX 100% (`volterra 16`; the stage runs once, for the sum) | 2.6% |

v1.14.0's feedback stage, measured the same way on the Linux build machine (29 Nov 2026, another agent's build sharing it; `sculpt 16` was 3.8% in the same run):

| Load (v1.14.0) | CPU, Linux |
|---|---|
| `sculpt 16` with -> PITCH, -> FOLD and -> DELAY all at 50% (`feedback 16`) | 9.4% (5.6 points above `sculpt 16`; the plan's budget was 2, raised to 6 by Julian on 29 Nov 2026, with vectorising the voice loop across voices put on the roadmap; the cost applies only while a route is above 0) |

| Load (v1.15.0) | CPU, Linux |
|---|---|
| `sculpt 16` through the chorus at MIX 50% (`chorus`) | 3.4% (`sculpt 16` 3.4% in the same run: the chorus alone measured 0.08% of a core in isolation) |
| `sculpt 16` through the echo at MIX 50% (`echo`) | 3.7% (+0.3 points) |
| `sculpt 16` through both (`effects`) | 3.9% (+0.45 points; the plan's budget for the effects together was 1.5% of a core: they run once on the sum, not per voice) |
| 16 notes, pitch drop +24 st over 100 ms, retriggered every 250 ms (`pitch drop 16`) | 2.1% (16 voices: 1.5%; part of the difference is the retriggering) |

Measured on 30 Nov 2026 with two other builds sharing the machine, so each figure is compared with `sculpt 16` or `16 voices` from the same run; the CUSTOM budget check (custom / saw) read 1.11 and 1.35 in two runs minutes apart, which is that noise.

Each route alone, in an earlier run on the same machine (sculpt 16 at 3.7% there): -> PITCH +3.8 points, -> FOLD +2.4, -> DELAY +2.2. The cost is spread scalar work per voice and sample (the glides, the two soft clips, the DC blockers, the Hermite tap), not one hot spot (callgrind: about 200 extra instructions per voice-sample for -> DELAY alone). Reading the tap two samples late instead of one did not change it, so the one-sample loop does not make the voice latency-bound.

v1.16.2's aftertouch and CHORD, measured on a cloud machine (7 Dec 2026), each beside the same run's `16 voices` (1.76% there; 1.87% on v1.16.1 on the same machine, so the difference is noise):

| Load (v1.16.2) | CPU, cloud machine |
|---|---|
| 16 notes under channel pressure, with AT -> CUTOFF, AMP and VIBRATO all on (`touch 16`) | 2.9% |
| CHORD Maj7 played by four keys in turn, so one chord of four voices sounds (`chord maj7`) | 0.5% |

v1.16.5's stereo cloud, measured with `RenderBenchmark --granular`, which times the two scenarios together (`granular`: 16 notes on the granular source at 200 grains/s of 250 ms, so every voice runs its full 32 grains; `granular 16`: the same with PAN SPREAD 100% and SIZE SPREAD 50%):

| Load (v1.16.5) | CPU |
|---|---|
| `granular`, the mono cloud (PAN SPREAD 0) | 4.62% |
| `granular 16`, PAN SPREAD 100% (the stereo cloud) | 5.16% (+0.54 points; the plan's gate was at most 9% of a core) |

The stereo cloud renders two channels, so it costs more; it runs only while PAN SPREAD is above 0, and with it at 0 the voice is v1.16.2's. These figures come from one run on one machine, not from the development machine that the table at the top of this section was measured on (its 16 granular voices read 6.2%), so read the two against each other and not against that table.

The grain loop has three versions of the same arithmetic, picked at run time: AVX2 (8 samples per step, when the CPU has it), SSE2 (4 per step, every x86-64 CPU) and scalar. They render bit-identical audio, so a session sounds the same on every machine; `GranularTests` checks this. Per grain and output sample on the development machine (Core Ultra 9 185H): scalar 4.7 ns, SSE2 2.3 ns, AVX2 2.2 ns. The loop is bound by its four reads per sample, which is why the wider AVX2 registers gain little.

AVX2 can read those samples with the gather instruction or with scalar loads; both render bit-identical audio. `RenderBenchmark --grains [rounds]` (v1.11.1) times the two granular loads once per loop (AVX2 with gather, AVX2 with scalar loads, SSE2, scalar), taking turns `rounds` times (default 3) and keeping each loop's fastest round, so a busy moment on the machine does not decide it. On the development machine gather was about 6% faster, so it stays the default (`NEONSYNTH_GRAINS_AVX2_GATHER` in `GrainCloud.h`); run it on your own CPU before proposing a change:

```bash
build/RenderBenchmark_artefacts/Release/RenderBenchmark --grains 5
```

Timing the plugin through pedalboard is not a reliable CPU measure: render times there varied several-fold with the output level alone.

---

## Python Testing

The included `test_midi.py` script loads the VST3 directly from Python — no
MIDI ports, loopMIDI, or DAW required.

### Install dependencies

```bash
pip install -r requirements-test.txt     # pedalboard, mido, numpy (pinned)
```

### Run all tests

```bash
python test_midi.py
```

Expected output:

```
Loading plugin …
Parameters: ['source', 'waveform', 'cutoff', 'filter_enabled', 'attack', … ]

  PASS  Single note             RMS=0.0799
  PASS  Polyphony (4ch)         single=0.0799  chord=0.1596
  PASS  Polyphony (8ch)         RMS=0.2234
  PASS  Voice stealing          RMS=0.3051
  PASS  Release tail            tail RMS=0.052122
  PASS  Filter cutoff           HFR@1.5kHz  200Hz=0.0000  18kHz=0.0315
  PASS  Waveforms               Sine=0.0000  Square=0.0199  Triangle=0.0001  Sawtooth=0.0313
  PASS  Velocity scaling        vel20=0.0160  vel120=0.0959
  PASS  Sequencer plays         on RMS=0.1119  off RMS=0.000000
  PASS  Sequencer timing        12 notes, worst timing error 0 samples (0.000 ms)
  PASS  No stuck note           RMS after release=0.0000000
  PASS  Close events            notes at samples 4411 and 4431 (expected 4410, 4430)
  PASS  Headroom                16 voices +6 dB: -1.00 dBFS  single note: -12.14 dBFS
  PASS  Release mid-decay       tail RMS=0.0607  largest step=0.0093
  PASS  Sustain change          largest step=0.0093  peak after the change=0.050
  PASS  State round trip        one-step pattern: 1 note  no pattern: 12 notes (default)
  PASS  Sample state            embedded FLAC 39 KB, hash 7cc6a876420f1755; missing file kept; v1.4 state -> default pad
  PASS  Sample pitch            48: 130.8 Hz  60: 261.6 Hz  72: 523.2 Hz  one-shot ends
  PASS  Granular                RMS 0.055  peak 524.3 Hz  repeat renders identical
  PASS  Random                  RMS 0.077  correlation 0.93 at one period, 0.46 off it  repeat renders identical
  PASS  Chop state              open 0.079  default 0.056 (70%)  all chopped 0.00000  v1.5 state -> default
  PASS  Sculpt                  peak 523.3 Hz (harmonic 2 of C4)  above 2 kHz: 70.9% sculpted vs 7.5% plain
  PASS  Channel 16 key          held note RMS after the sequencer note ended=0.0975
  PASS  Log per instance        two instances wrote midi-2.log and midi-4.log

24/24 passed
```

### Old sessions still sound the same

`tests/compare_versions.py` renders a fixed set of sessions (every source, CHOP, Noise and
Fold, the filter, the sequencer, the clipper) through two builds and requires the audio to
be identical sample for sample. New parameters start at neutral defaults, so a
session saved with an earlier release must not change. Since v1.13.0 it also plays every
factory preset, chosen through the host's program list, in both builds: a preset the
earlier release lacks must render the same twice, and a preset changed on purpose is
listed in `PRESETS_CHANGED` with the reason, for that release only. CI builds the
previous release (v1.14.0) once from its tag, caches it, and compares every pull request
with it; at each release the reference moves to the release just tagged.

```bash
python tests/compare_versions.py old/NeonSynth.vst3 build/NeonSynth_artefacts/Release/VST3/NeonSynth.vst3
```

### Render and hear audio

The site's teaser video, `docs/demo/neonsynth.mp4`, is made by `docs/demo/teaser.py` (v1.18.3): `UiFilm`
plays a timeline through the synth and films its real window, a frame for every 1/30 s of sound, and the
script adds the camera, the captions and the end card. Every sound in it is the synth. Three to five minutes; needs
numpy, Pillow and ffmpeg:

```
cmake --build build --target UiFilm
xvfb-run -a -s "-screen 0 1600x1200x24" python docs/demo/teaser.py build/UiFilm_artefacts/Release/UiFilm
```

`docs/demo/make_demo.py` renders the first demo piece (`demos/neonsynth-demo.mp3`): six instances of the
VST3, one per part, summed and saved as a WAV file. It is also the fullest example of driving
the plugin from Python (parameters by name, MIDI at exact samples including the mod wheel and pitch
bend, automation every 25 ms, and a sequencer pattern with ties and slides written into the saved state).

```bash
python docs/demo/make_demo.py build/NeonSynth_artefacts/Release/VST3/NeonSynth.vst3 demo.wav
```

The Random and Granular parts reseed when the plug-in is reset, so two renders on the same build and buffer size are identical (see the book, section 21.8); the WAV is still not kept in git, where every re-render after a sound change would add another 8 MB of history. The WAV is in each release's demo zip (`demo-wavs.yml`), which the README links to through the site's `/download/demo-wavs/` page; the older single copy on the `demo` release stays for existing links.

Three longer compositions by Julian render the same way, one VST3 instance per part, and also write a
MIDI score of the piece (without `--vst` they write only the score; `--preview` renders shortened stages):

| Script | Piece |
| --- | --- |
| `render_machine_remembers.py` | *A Machine Remembers*: the base renderer, with the JUCE-state helpers the other two import |
| `render_machine_remembers_stereo.py` | The same piece with LFO tremolo, vibrato on CC1, a moving stereo balance and stereo cross-delays; keep it beside the base renderer |
| `render_phase_transitions.py` | *Phase Transitions*: six minutes in three stages, from Random dust and a chopped square to a sample and granular clouds made from the earlier stages |

```bash
python docs/demo/render_phase_transitions.py --vst build/NeonSynth_artefacts/Release/VST3/NeonSynth.vst3 --preview --out phase_preview
```

All three need numpy, mido and pedalboard for audio, and render with the v1.11 and v1.12 VST3s.

### The demos folder (v1.17.2)

`demos/` holds what the GitHub page plays: a 128 kbps MP3 of every demo piece (with its cue list where
the script writes one), a clip of every factory preset in `demos/presets/`, and `demos/README.md`, an
index written by the render. Re-render it all after a release that changes the sound or adds a demo:

```bash
python docs/demo/render_all.py build/NeonSynth_artefacts/Release/VST3/NeonSynth.vst3 --zip
```

`render_all.py` runs every script in `docs/demo` at full length (about 15 minutes), turns each master
into an MP3 in `demos/`, and renders the presets with `render_presets.py` (one phrase per category).
The 24-bit WAVs stay in `build/demo-wav`, out of git; with `--zip` they are packed into
`NeonSynth-demos-v<version>-wav.zip`. Since v1.18.3 you need `--zip` only to look at the pack yourself: at
each release `demo-wavs.yml` renders it with the released plug-in and attaches it. A new demo script gets a row in
`DEMOS` at the top of `render_all.py`. The favourites reel reads `docs/demo/demo-favourites.txt`, a
fixed list of hearted presets, so the render does not depend on your own Favourites.txt.

### MIDI Logging

You can enable logging of all received MIDI messages to a text file by passing the `--midilog <file>` option. Timestamps are in seconds of audio time since the plugin started processing, so they stay correct in offline renders that run faster than real time:

```bash
# Log MIDI events to a file during testing
python test_midi.py --midilog log.txt
```

> [!NOTE]
> `test_midi.py` turns the path into an absolute one and passes it to the plugin through the `NEONSYNTH_MIDILOG` environment variable, so `log.txt` lands in your current directory. In a DAW, set `NEONSYNTH_MIDILOG` (preferably to an absolute path) before starting the host. Each plugin instance writes its own file: the first uses the name as given, later ones add `-2`, `-3`, … before the extension (`log.txt`, `log-2.txt`, …). Formatting and disk writes happen on a background thread, never on the audio thread.

Example log output:
```text
[0.025s] Note on C3 Velocity 127 Channel 1
[0.028s] All notes off Channel 1
[0.029s] Note on C3 Velocity 120 Channel 1
[0.118s] Note off C3 Velocity 0 Channel 1
```

> [!NOTE]
> Logging writes raw UTF-8 text via `OutputStream::write()`. Earlier builds used
> `OutputStream::writeString()`, which null-terminates every call and left a stray
> `\0` byte glued to the front of each line after the first — logs captured with
> those builds still parse fine with `log_to_midi.py` below, which strips them.

### Converting a log to a .mid file

`log_to_midi.py` turns a captured `midi.log` into a Standard MIDI File that
Windows Media Player, a DAW, or a notation app can open directly:

```bash
python log_to_midi.py build/NeonSynth_artefacts/Release/Standalone/midi.log
# writes midi.mid next to the input file
```

Pass an explicit output path as a second argument to override the default.
Note on/off pairs and "All notes off" are converted to proper MIDI events at
a fixed 120 BPM tempo, with real time preserved via tick timing.

### What each test checks

| Test | What it verifies |
|---|---|
| Single note | Basic audio output — RMS above noise floor |
| Polyphony (4ch) | 4-voice chord is significantly louder than a single note |
| Polyphony (8ch) | All 8 voices fire simultaneously without dropouts |
| Voice stealing | 17th simultaneous note steals a voice without crashing or silence |
| Release tail | Audio persists after note-off for the 300 ms release (linear decay) |
| Filter cutoff | High-frequency energy is lower at 200 Hz cutoff than at 18 kHz |
| Waveforms | Sine, Square, Triangle, Sawtooth produce distinct harmonic content |
| Velocity scaling | Higher velocity produces proportionally louder output |
| Sequencer plays | With the sequencer on, the pattern plays with no MIDI input; with it off, the output is silent |
| Sequencer timing | At 120 BPM in 1/8 steps, every note of the default pattern starts on its step, to within 2 samples |
| No stuck note | A key pressed in Layer and released after switching to Transpose still stops |
| Close events | Two notes 20 samples apart each start on their own sample |
| Headroom | 16 full-velocity voices at +6 dB gain peak at −1 dBFS; a single note passes through unclipped |
| Release mid-decay | With Sustain 0, a note released during its decay fades over the Release time without a click |
| Sustain change | Changing Sustain while a note is held ramps the level instead of clicking |
| State round trip | The pattern is saved and restored; a state without a pattern loads the default |
| Chop state | CHOP's pattern is saved and restored, and changes the level as expected (none, every second step, all chopped); a state from before v1.6.0 gets the default pattern |
| Sculpt | A chopped, noisy, folded sawtooth keeps its pitch and puts far more of its energy above 2 kHz than the plain one |
| Granular | With Source = Granular and a C4 sine loaded, C5 peaks at 523 Hz, and two renders of the same MIDI are identical |
| Random | With Source = Random, C4 repeats itself one period later (pitched, not noise), and two renders of the same MIDI are identical |
| Sample pitch | With Source = Sample and a C4 sine loaded, C3 / C4 / C5 sound at 130.8 / 261.6 / 523.3 Hz; One-shot goes silent when the file ends |
| Sample state | A file named in the state loads and is embedded as FLAC; another instance restores it from the embedded copy after the file is deleted; a missing sample keeps its reference; a v1.4 state loads the built-in pad |
| Channel 16 key | A keyboard note on channel 16 survives the sequencer playing the same pitch |
| Log per instance | Two instances logging MIDI each write their own file |

### Using the API directly

You can also drive the synth from your own Python scripts:

```python
import pedalboard, mido, numpy as np

SR = 48000
VST3 = (
    r"build\NeonSynth_artefacts\Release\VST3"
    r"\NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3"
)

plugin = pedalboard.load_plugin(VST3)

# Set parameters by name, in their own units (print(plugin.parameters.keys()) lists them)
plugin.cutoff = 500.0          # Hz
plugin.waveform = "Square"

# Build MIDI messages (time field = offset in seconds)
msgs = [
    mido.Message("note_on",  note=60, velocity=100, time=0.0),
    mido.Message("note_off", note=60, velocity=0,   time=1.0),
]

# Render 2 seconds of audio → numpy array (channels, samples)
audio = plugin.process(msgs, 2.0, SR, reset=True)
print(audio.shape, audio.max())
```

#### Play a chord

```python
chord = [60, 64, 67, 72]   # C major
msgs  = []
for note in chord:
    msgs.append(mido.Message("note_on",  note=note, velocity=90, time=0.0))
for note in chord:
    msgs.append(mido.Message("note_off", note=note, velocity=0,  time=1.5))

audio = plugin.process(msgs, 2.5, SR, reset=True)
```

#### Sweep the filter

```python
# Low cutoff → dark tone
plugin.cutoff = 200.0
audio_dark = plugin.process(msgs, 2.5, SR, reset=True)

# High cutoff → bright tone
plugin.cutoff = 16000.0
audio_bright = plugin.process(msgs, 2.5, SR, reset=True)
```

---

## Architecture

### Signal path

![The signal path. Keyboard MIDI and the step sequencer go through MIDI routing to voice allocation (up to 16 voices, set by the VOICES limit). Inside each voice, the Oscillator plays band-limited (BLEP) or, with CUSTOM, from 32 harmonic tables handed over lock-free (NAIVE: no BLEP); Oscillator and Random pass through CHOP, Noise and Fold; all four sources then go through velocity times the amp envelope, drive and the filter (bypassed together by the filter's ON switch), and the pitch-based pan. The voices are summed, then tremolo, output gain and the soft clipper lead to the audio output and the displays. A shared modulation stage, worked out once per block, sends the pitch ratio to all four sources, the LFO cutoff to the filter and the tremolo to the mix.](images/fig10-signal-path.png)

Figure 10 of the [user manual](NeonSynth-User-Manual.md#signal-path) (source: `docs/images/fig10-signal-path.svg`). Each box is a stage in the order the code runs it. Solid arrows carry audio, dashed ones the shared modulation.

How to read it, top to bottom, with the code that does each part:

| Stage | What happens | Code |
|---|---|---|
| Notes in | Keyboard MIDI, filtered by the sequencer mode and by HOLD (which keeps note-offs back while it is on), is merged with the sequencer's own notes into one MIDI buffer for the block | `MidiRouter::buildPlayMidi` (`MidiRouter.cpp`), `StepSequencer::process` (`StepSequencer.cpp`) |
| Voice allocation | `LimitedSynthesiser` (the Voices limit and the stealing order) on `PlayingSynthesiser`, which moves a sounding voice to a new note for LEGATO and the sequencer's slides | `VoiceAllocator.h`, `PlayingSynthesiser.h` |
| Modulation | The LFO, pitch bend and the mod wheel are worked out once per block for all voices: a pitch ratio, a cutoff offset and a tremolo | `Modulation.h`, `Lfo.h` |
| Voices | Up to 16 voices (the VOICES limit). Each runs its source, at the note's pitch times the glide and the modulation's pitch ratio (the Oscillator band-limited, or with CUSTOM from the 32 tables of this block's `WavetableSet`; NAIVE drops band-limiting); Oscillator and Random then pass through CHOP, Noise and Fold. Then velocity times the amp envelope, drive and the filter (one stage, bypassed together by the filter's ON switch), and a pan set by pitch | `NeonSynthVoice.h` / `.cpp`, `Oscillator.h`, `Wavetable.h`, `FourierState.h`, `Chop.h`, `Sculpt.h`, `SampleReader.h`, `GrainCloud.h`, `VoiceEnvelope.h`, `CytomicSvf.h` |
| Output | The voices are summed, then tremolo, output gain and the soft clipper (under −1 dBFS, untouched below −6 dBFS) | `NeonSynthProcessor::processBlock`, `softClip` |
| Displays | The finished block is copied to the scope FIFO and each voice's state to the voice views | `pushScope`, `publishVoiceViews` |

### Threads

NeonSynth runs on three kinds of thread. The rule is that the audio thread never waits for the others.

| Thread | What runs there | Must not |
|---|---|---|
| Audio thread (the host's) | `processBlock`: reading parameters, the sequencer, the modulation, the voices, the soft clipper, filling the scope FIFO and the voice views, queuing MIDI for the log | Allocate, free, lock, throw, do I/O |
| Message thread | The editor and its views; the 30 Hz timer that drains the scope, reads the voice and modulation views and frees replaced samples; step edits in the sequencer grid (`setSequencerStep`), the pattern row's tools, undo and ENTER (`setSequencerPattern`); presets (`PresetManager`: loading, saving, the host's program calls, which some hosts make on another thread under the manager's lock); starting a sample load; telling the host the state changed (`updateHostDisplay`) | Block for long: it is the host's GUI thread too |
| Background threads | The sample loader (a one-thread `juce::ThreadPool`, "NeonSynth sample loader") reads and prepares a file; the MIDI log writer (a `juce::Thread`, "NeonSynth MIDI log", only when `NEONSYNTH_MIDILOG` is set) formats and writes the log | Touch the editor or call the host |

The host calls `getStateInformation` and `setStateInformation` on a thread of its choosing, usually the message thread; they hand over to `SessionState` (`save()` and `load()`), which uses `sampleInfoLock`, a lock the audio thread never takes.

How data crosses between them:

| Data | From → to | How |
|---|---|---|
| Parameters | Controls and host automation → audio thread | JUCE's parameter objects (atomic values), read once per block |
| The sample | Loader or message thread → audio thread | `SampleSlot.h`: an atomic pointer swapped by `publish()` and read once per block by `beginBlock()`. A replaced sample is retired and freed by `collectGarbage()` (on the next load, when the audio stops, or from the editor's timer) only after the audio thread has started a new block and no voice still plays it |
| Scope audio | Audio thread → editor timer | A lock-free `juce::AbstractFifo` of stereo frames (`pushScope` / `drainScope`) |
| MIDI log | Audio thread → log writer | A lock-free `juce::AbstractFifo` of fixed-size records in `MidiLogger.h`; when it is full, events are counted as dropped instead of waiting |
| Sequencer pattern | Message thread ↔ audio thread | One `std::atomic<uint32>` per step in `StepSequencer.h`; the playing step is an atomic too |
| CHOP pattern | Message thread → audio thread | One `std::atomic<uint16>`, bit k = step k |
| CUSTOM's wavetables (v1.12.0) | Message thread (or `setStateInformation`'s thread) → audio thread | `WavetableBank` in `Wavetable.h`: three preallocated sets in a lock-free triple buffer. The builder fills its back set and swaps it into the middle with one atomic exchange; the audio thread swaps the middle into its front once per block when a newer set is there. The audio thread never waits, allocates or reads a set being written; a voice that changes set removes the step with a 5 ms output offset instead of reading the old set again |
| CUSTOM's levels, phases and the drawing (v1.12.0) | Message thread ↔ the host's save and load | `FourierState`, under a `CriticalSection` that the audio thread never takes |
| Notes for ENTER | Audio thread → pattern row's timer | While ENTER is armed (an atomic flag), each keyboard note-on is pushed into a small lock-free `juce::AbstractFifo` (`MidiRouter::pushEnteredNote` / `popEnteredNote`) |
| Voice and modulation views | Audio thread → editor timer | Relaxed atomic stores once per block (`VoiceView`, `Modulation`'s LFO phase and value, bend and wheel positions, the sequencer's tempo); values may come from neighbouring blocks, which is fine for display |
| "Sample loaded" host notification | Loader thread → message thread | The loader triggers an `AsyncUpdater` member (`SessionState::HostNotifier`), which calls `updateHostDisplay` on the message thread; a notification still pending when the processor is destroyed is cancelled |

The source files are listed in [Project Structure](#project-structure).

---

## Project Structure

The plugin's sources are grouped by job under `src/` (v1.11.0); includes name the folder, as in `#include "dsp/Oscillator.h"`. Code that runs for every sample is header-only, so the compiler sees it inline; setup, per-note and per-block work and the GUI are in `.cpp` files (v1.11.1; v1.13.0 moved the views, the look and feel, the sequencer's per-block code, the preset manager and the rest of the voice's per-note code out of their headers too, so editing a method body recompiles one file). The list is `neonsynth_cpp_sources` in `CMakeLists.txt`; the plugin, the tests' engine library and the integrity build all compile it.

The include rule (v1.17.2): `src/plugin/NeonSynthProcessor.h` includes no header of a voice or an effect. The processor holds the synth, the voices, modulation, CHARACTER, the chorus, the echo and the reverb in `NeonSynthProcessor::Engine`, which is defined in `NeonSynthProcessor.cpp` and made in the constructor, so the header only forward-declares them. Its DSP-directory includes are `dsp/ChopSettings.h` (CHOP's settings, no per-sample code) and, through `state/FourierState.h`, `dsp/Wavetable.h` (the wavetables, which is why that header is not yet covered by the firewall). Any other file that uses a DSP header includes it itself. `getTailLengthSeconds`, `getEchoDelayMs`, `getModulation` and `effectsActive` are in `NeonSynthProcessor.cpp`.

| Folder | What lives there |
|---|---|
| `src/dsp` | Signal processing: oscillators, CHOP and the sculpt stages, sample playback, grains, the filter, the envelope, the LFO and modulation |
| `src/sequencer` | The step sequencer engine |
| `src/state` | Samples (loading, the prepared sample and its hand-off to the audio thread), presets and the saved session |
| `src/gui` | The editor, the CRT theme and look-and-feel, and every view |
| `src/plugin` | The processor, its parameters, the MIDI router (HOLD, ENTER, the internal clock), the voice allocator and synthesiser (the voice limit, LEGATO and slides), the voice and the MIDI log |

| File | Purpose |
|---|---|
| `src/dsp/Oscillator.h` | The band-limited oscillators (sine, square, triangle, sawtooth) with 4-point band-limited steps and corners, and the Random source's step wave; it includes `Chop.h` and `Blep4.h`, so code that includes it sees all three |
| `src/dsp/Blep4.h` | The 4-point band-limited step and corner residuals the oscillators and CHOP share (v1.11.1, moved from `Oscillator.h`) |
| `src/dsp/Chop.h` | CHOP (`Chop`): the 16-step chopper with OVERTONE and COMB (v1.11.1, moved from `Oscillator.h`; `ChopSettings` moved out in v1.17.2) |
| `src/dsp/ChopSettings.h` | CHOP's settings on their own (v1.17.2): `ChopSettings` and `ChopSettings::stepsPerPattern` (formerly `Chop::stepsPerPattern`), the depths and the pattern, so the session, the presets and the processor hold them without the per-sample CHOP |
| `src/dsp/Sculpt.h` | Noise and Fold: white-noise crossfade and a 2× oversampled sine wavefolder |
| `src/dsp/RingFm.h` | The ring modulator and FM (v1.13.0): `RingFmSettings` and `RingFmCarrier`, one quadrature sine carrier per voice that multiplies the voice (MIX) and gives the oscillators their phase offset (INDEX, through `PhaseModulation` in `Oscillator.h`) |
| `src/dsp/Wavetable.h` | CUSTOM (v1.12.0): `HarmonicSpectrum` (32 levels and phases, the textbook presets), `WavetableSet` (32 tables, table n = harmonics 1..n, cubic reads) and `WavetableBank` (the lock-free hand-off) |
| `src/dsp/CycleAnalysis.h` | DRAW (v1.12.0): a drawn 256-point cycle analysed into its first 32 harmonics by DFT, and their resynthesis for the strip |
| `src/dsp/SampleReader.h` | Plays a note from the sample: pitch, cubic interpolation, band-limited copies, crossfaded loops |
| `src/dsp/GrainCloud.h` | The granular source: grain scheduler, 32-grain pool, a Hann-shaped (4x(1−x))² window (within about 0.065 of sin²), scan, spray and jitter |
| `src/dsp/CytomicSvf.h` | The state-variable filter (low-pass, high-pass, band-pass, notch) with drive |
| `src/dsp/Lfo.h` / `src/dsp/Modulation.h` | The LFO and the shared per-block modulation buffers (pitch, cutoff, tremolo), pitch bend and the mod wheel |
| `src/dsp/VoiceEnvelope.h` | The voice's ADSR envelope (slewed sustain, release rate fixed at note-off) |
| `src/sequencer/StepSequencer.h`, `.cpp` | Step sequencer engine — timing, swing, gate, LENGTH, ties and slides, the scale lock, note-off queue, lock-free pattern; the pattern tools, undo history and step entry |
| `src/sequencer/Arpeggiator.h` | The arpeggiator's rules (v1.18.3): the keys held, the pool of notes they give, and which comes next in each order |
| `src/plugin/ArpSource.h` | The arpeggiator between the router and the sequencer (v1.18.3): hands each step its note, and publishes lock-free what the header and the step grid show |
| `src/state/SampleData.h` | A prepared sample: mono, normalised, 24-bit grid, with 1/2- and 1/4-rate copies |
| `src/state/SampleSlot.h` | Lock-free hand-off of the current sample to the audio thread; frees replaced samples only when safe |
| `src/state/SampleLoader.h` | Loads WAV, AIFF and FLAC files and embedded FLAC; renders the built-in pad |
| `src/state/PresetManager.h`, `.cpp` | Presets (v1.11.0): `.neonpreset` files (the session's XML with a category and a name), the user folder, the bank order, the host's program list, and what a session remembers of its preset |
| `src/state/SessionState.h`, `.cpp` | The saved session (v1.11.1, moved from the processor): writing and reading the state the host stores (its layout is in `StateFormat.h`), the embedded sample and its status, CHOP's pattern string, the nesting check |
| `src/state/FourierState.h` | CUSTOM's levels and phases and the drawn cycle (v1.12.0): saved as `<Harmonics>` and `<Drawing>` only when used, and the `WavetableBank` the voices read |
| `src/state/FactoryPresets.h` | The 158 factory presets, written as data in each parameter's own units, with their patterns, CHOP steps and CUSTOM harmonics |
| `src/gui/ShapeView.h`, `.cpp` | The SHAPE strip's drawing of one cycle, with CHOP step editing; with CUSTOM and DRAW on (v1.12.0), drawing a cycle; since v1.17.3 also the HEARD trace (the lowest voice's cycle after RING, the envelope, DRIVE and the filter, drawn at true scale over the dimmed built cycle) and its legend, both hidden with DRAW on |
| `src/gui/HarmonicsView.h`, `.cpp` | The HARMONICS view (v1.12.0): the 32 bars, phase rings, presets, BUILD and ZERO PHASE |
| `src/gui/SampleView.h`, `.cpp` | The sample's waveform in the editor, with draggable markers and live playheads |
| `src/gui/NeonSynthEditor.h`, `.cpp` | The editor — layout, controls, resizing, the 30 Hz timer that feeds the visualisers, the SCANLINES switch, the pages and their tabs (v1.14.0); the `.cpp` also defines `NeonSynthProcessor::createEditor()`, so the processor does not include the GUI |
| `src/gui/NeonSynthEditorLayout.cpp`, `NeonSynthEditorEvents.cpp` | The rest of the editor's code, split from `NeonSynthEditor.cpp` in v1.17.1 (code moved unchanged): layout and painting (the window scale, knob rows, `layout()`, `paintContent()`); and events (the ? button's manual, keys, sample files, the page, view and source switches, the readouts, the timer). `NeonSynthEditor.cpp` keeps the constructor and destructor |
| `src/gui/CrtTheme.h` | The retro CRT look's shared pieces (v1.10.0): palette, the embedded VT323 and IBM Plex Mono fonts, glow text, `CachedPainter` (draw once at the screen's pixel scale, then copy) and the scanline overlay |
| `src/gui/CrtFrame.h` | The CRT frame: bezel, tube glass, panels and their titles, the app's icon and the name in the header, the GAIN fader's groove and dB marks |
| `src/gui/CrtLookAndFeel.h`, `.cpp` | How every stock control is drawn in the CRT look: knobs, sliders, buttons, combo boxes and pop-up menus |
| `src/gui/LfoView.h` | The LFO's drawing in the MODULATION panel |
| `src/gui/SequencerView.h`, `.cpp` | The 16-step grid in the editor (editing, the velocity bar, the TIE / SLD markers, the faded steps beyond LENGTH, the ENTER cursor, the playhead) |
| `src/gui/PatternRow.h`, `.cpp` | The sequencer's pattern row (v1.11.0): LENGTH, KEY, SCALE, TOOLS, ENTER and UNDO |
| `src/gui/Page.h` | The page base class (v1.14.0): the middle row, its layout while shown, its share of the backdrop |
| `src/gui/PageBar.h`, `.cpp` | The page tabs in the header (v1.14.0): PLAY, FEEDBACK, FX and, since v1.16.5, GRAIN |
| `src/gui/PlayPage.h`, `.cpp` | The PLAY page (v1.14.0): the ENVELOPE, FILTER and MODULATION panels |
| `src/gui/FeedbackPage.h`, `.cpp` | The FEEDBACK page (v1.14.0): its panel in `neon::hot`, the place for the feedback controls |
| `src/gui/GrainPage.h`, `.cpp` | The GRAIN page (v1.16.5): SIZE SPREAD and PAN SPREAD, FREEZE and SCAN SYNC, the HEAD readout, dimming for other sources, and `scanText`, SOURCE's SCAN readout with SCAN SYNC |
| `src/gui/GrainView.h`, `.cpp` | The GRAIN page's view (v1.16.5): the sample with the spray band, the grains and the head, and the stereo field with a dot for each grain |
| `src/gui/StepChance.h`, `.cpp` | How the step grid shows and edits a step's chance (v1.16.5): the Alt / Ctrl gesture, the partial fill, the value tag |
| `src/gui/FeedbackLfoTag.h`, `.cpp` | LFO FEEDBACK's tag on the loop picture (v1.16.5): a sine with a dot on the LFO's present value, and the amount |
| `src/gui/PresetBar.h`, `.cpp` | The preset bar in the header (v1.11.0): <, the name and category with the preset menu, >, SAVE |
| `src/gui/NeonStyle.h` | The neon palette and the drawing helpers the views share: panel inset, graticule, phosphor glow, afterglow, readout formats |
| `src/gui/SignalHistory.h` | The newest output samples from the scope FIFO, and the display window's scaling with the sample rate |
| `src/gui/ScopeView.h` | The triggered oscilloscope, with afterglow |
| `src/gui/SpectrumView.h`, `.cpp` | The spectrum analyser and the filter's response curve, with afterglow |
| `src/gui/LevelMeter.h` | The block L/R meter with peak hold and the clip light |
| `src/gui/Visualizer.h`, `.cpp`; `VisualizerFeed`, `VisualizerWindow`, `VisualizerCanvas`, `VisualizerScene.h` | The Standalone's visualizer (v1.18.4): a second window fed by the editor's timer, its drawing threads and full screen |
| `src/gui/LandscapeScene.h`, `.cpp`; `LandscapeGl.h`, `.cpp` | The visualizer's landscape: the scene, its software drawing and its OpenGL drawing |
| `src/gui/AdsrView.h`, `.cpp` | The envelope graph with its draggable points and the voices' positions |
| `src/gui/VoiceLights.h` | The 16 voice lights; clicking one sets the voice limit |
| `src/dsp/Aftertouch.h` | Aftertouch (v1.16.2): the 20 ms glide of the pressure, the larger of channel and polyphonic pressure per voice, and the AT -> CUTOFF, AMP and VIBRATO amounts |
| `src/dsp/GrainMovement.h` | The grain cloud's new controls that the engine and the editor share (v1.16.5): SCAN SYNC's nine bands and crossing time, the bar-line restarts, and the constant-power pan gains |
| `src/dsp/StereoCloud.h` | The stereo cloud (v1.16.5): the side channel's filter and gain, used only while PAN SPREAD is above 0 |
| `src/plugin/Chord.h` | CHORD (v1.16.2): the chord types and Diatonic, as the notes a key plays |
| `src/plugin/MidiLearn.h`, `.cpp` | MIDI learn (v1.16.2): the map from controller numbers to parameters, learning, absolute and relative encoders, the MiniLab 3 map, saved with the session |
| `src/gui/TouchControls.h`, `.cpp` | The MODULATION panel's TOUCH tab (v1.16.2): the PRES bar, the pressure picture and the three AT knobs |
| `src/gui/ChordBox.h` | The CHORD menu in the sequencer's pattern row (v1.16.2) |
| `src/gui/ArpControls.h` | The ARP and ARP OCT menus between FIND and CHORD (v1.18.3), and the dimming of ARP OCT, MODE and CHORD STEPS while they have no effect |
| `src/gui/ChordReadout.h`, `.cpp` | The header line under the voice lights (v1.16.2): the chord's name and notes, with dropped notes in amber; while ARP is on, its notes with the sounding one lit (v1.18.3) |
| `src/gui/MidiLearnOverlay.h`, `.cpp` | MIDI learn's right-click menu, the CC tags and the armed control's dashed outline (v1.16.2) |
| `src/plugin/NeonSynthProcessor.h`, `.cpp` | `AudioProcessor` — `processBlock` (modulation, the voices, output gain, the soft clipper), the voice views, the scope FIFO, programs, and the glue between the parts below |
| `src/plugin/Parameters.h`, `.cpp` | The host parameters (v1.11.1): `createParameterLayout()`, every range and default, and the typed parameter pointers the processor reads each block |
| `src/plugin/MidiRouter.h`, `.cpp` | The MIDI the synth plays each block (v1.11.1): the keyboard's channel, the sequencer modes, HOLD, Transpose, the ENTER queue and the internal clock |
| `src/plugin/VoiceAllocator.h` | `LimitedSynthesiser`: the voice limit and the stealing order below 16 voices (v1.11.1, moved from the processor's header, unchanged) |
| `src/plugin/PlayingSynthesiser.h` | `juce::Synthesiser` with LEGATO (mono, overlapping keys) and the sequencer's slides (v1.11.0) |
| `src/plugin/NeonSynthVoice.h`, `.cpp` | Voice and sound classes — sound source, glide, filter, envelope, pan; the per-sample render loop in the header, preparation, note start and stop and parameter plumbing in the `.cpp` (v1.11.1) |
| `src/plugin/VoiceInfo.h` | What the processor's header and the editor know about a voice without including it (v1.17.2): the source enum, the pan centre, the number of grains the telemetry shows |
| `src/state/Favourites.h`, `.cpp` | Favourite presets (v1.17.2): the favourites store, one line per entry in `Documents/NeonSynth/Favourites.txt`, and the "Favourites only" switch. Message thread only; owned by `PresetBar`, its folder injectable for tests |
| `src/plugin/HeardCycle.h` | v1.17.3: one voice's cycle after the filter for SHAPE's HEARD trace, 256 phase bins, lock-free triple buffer |
| `src/plugin/MidiLogger.h`, `.cpp` | Real-time-safe MIDI logging (lock-free FIFO + background writer thread); the `.cpp` finds the log path and names each instance's file |
| `fonts/` | VT323 and IBM Plex Mono (SIL Open Font Licence, `OFL-*.txt`), compiled into the plugin as binary data |
| `docs/theory/` | The companion book, The DSP Behind NeonSynth (`DSP-Behind-NeonSynth.md`, with the Mathematical Compendium as its Part I since v1.17.1), its PDF and `build_book.py`, which checks it and prints it (maths as LaTeX, printed as MathML through pandoc); `build_book.py` and `build_manual.py` print in the same typeface (v1.18.2): `docs/fontface.py` defines it and `docs/fonts/` holds STIX Two Text (latin, latin-ext and greek subsets, regular, bold, italic) and STIX Two Math (SIL Open Font Licence; the subsets published by Fontsource, `@fontsource/stix-two-text` and `@fontsource/stix-two-math`), embedded in both PDFs; code stays in a monospace font |
| `tests/StepSequencerTests.cpp` | Unit tests for the sequencer engine (`-DNEONSYNTH_BUILD_TESTS=ON`) |
| `tests/VoiceEnvelopeTests.cpp` | Unit tests for the voice envelope |
| `tests/OscillatorTests.cpp` | Unit tests for the oscillators, including Random |
| `tests/ChopTests.cpp` | Unit tests for CHOP |
| `tests/SculptTests.cpp` | Unit tests for Noise and Fold |
| `tests/SampleDataTests.cpp` | Unit tests for the sample, its loader and the hand-off |
| `tests/SampleReaderTests.cpp` | Unit tests for sample playback |
| `tests/GranularTests.cpp` | Unit tests for the granular source |
| `tests/RealtimeSafetyTests.cpp` | Fails if `processBlock` allocates |
| `tests/RenderBenchmark.cpp` | CPU benchmark of `processBlock`; fails if any case renders a NaN or an infinity |
| `tests/UiFilm.cpp` | Plays a timeline of parameters and notes through the synth and films its window, for the teaser (`docs/demo/teaser.py`); not a test, built only when named (v1.18.3) |
| `tests/SessionStateTests.cpp`, `tests/fixtures/state/` | Session save and load, and the sessions saved by earlier releases |
| `tests/StateFuzzTests.cpp` | Damaged and hostile sessions |
| `tests/sanitizer-suppressions.txt` | The two JUCE-internal UBSan reports the sanitizer build tolerates, and why |
| `tests/ParameterLayoutTests.cpp`, `tests/parameter-layout.txt` | The parameter-layout test and its reference |
| `tests/EditorTests.cpp`, `EditorViewTests.cpp`, `EditorLookTests.cpp`, `HarmonicsViewTests.cpp`, `EditorTestHelpers.h` | Offscreen editor tests (controls, the views, painting, the CRT look's contrast and caches, HARMONICS and DRAW), split in four in v1.14.0, and their shared helpers and fixture |
| `tests/PageTests.cpp`, `tests/EditorTestSupport.h` | The editor's pages, tabs and header (v1.14.0), and the offscreen tests' shared helpers |
| `tests/ScreenshotTests.cpp`, `tests/screenshots/` | Each page rendered and compared with its reference PNG (v1.14.0) |
| `tests/PlayingTests.cpp` | GLIDE, LEGATO, HOLD and the voice side of slides |
| `tests/PresetTests.cpp` | Presets, the factory bank, programs and the preset bar |
| `tests/VoiceStealingTests.cpp` | The stealing order below 16 voices, against a reference synthesiser |
| `tests/SweepTests.cpp` | Sample rates and block sizes: identical audio and exact step timing |
| `tests/RouterTests.cpp` | The MIDI router alone: HOLD, the ENTER queue and the internal clock |
| `tests/AftertouchTests.cpp`, `tests/ChordTests.cpp`, `tests/MidiLearnTests.cpp` | Aftertouch, CHORD and MIDI learn (v1.16.2) |
| `tests/GrainMovementTests.cpp`, `tests/GrainPageTests.cpp`, `tests/StepProbabilityTests.cpp`, `tests/EditorMovementTests.cpp` | The grain controls, the GRAIN page, step chance and the editor's side of it, and LFO FEEDBACK (v1.16.5) |
| `tests/HeardCycleTests.cpp` | The cycle behind SHAPE's HEARD trace (`src/plugin/HeardCycle.h`, v1.17.3) |
| `tests/ArpTests.cpp`, `tests/ArpRuleTests.cpp`, `tests/ArpGuiTests.cpp` | The arpeggiator: the router, its rules, and the window (v1.18.3) |
| `tests/VisualizerTests.cpp` | The Standalone's visualizer, its flash limit included (v1.18.4) |
| `tests/MidiLoggerTests.cpp` | The MIDI logger alone: the log's lines, start and stop, the writer thread, a full FIFO, the log's path |
| `tests/integrity.py` | Versions, parameters described in the manual, links, constants defined once, the preset table, quoted code names, code file sizes, and filtered cppcheck |
| `tests/doc_consistency.py` | The manual, the book, README and this file against the code: counts, effect order, mix laws, pages and effects, version references (v1.18.2) |
| `tests/complexity_report.py` | Lines of code and the cyclomatic complexity of every plugin function, as Markdown (`pip install lizard`); CI runs it on every push and pull request |
| `tests/run_demos.py` | Runs every demo script in `docs/demo` in its short form against a VST3 and checks every WAV it writes is finite and audible (CI, Linux, since v1.13.0) |
| `tests/run_listings.py` | Runs the programming chapter's scripts (`docs/theory/listings`, Chapter 21 of the companion book) against a VST3; each asserts its own result, and every WAV it writes must be finite and audible (CI, Linux, v1.18.0). `build_book.py --check` compares the chapter with the files |
| `tests/compare_versions.py` | Renders a set of sessions through two VST3 builds and requires identical audio (CI compares against the previous release, factory presets included) |
| `tests/windows_imports.py` | Checks that the built VST3 and Standalone import no DLL of the Visual C++ Redistributable, which Windows does not come with (CI, Windows, and before every release; v1.18.3) |
| `CMakeLists.txt` | Build config — Standalone + VST3, where JUCE comes from, `NEONSYNTH_LTO`, the two test libraries and the test programs |
| `icon.png` | Application / plugin icon |
| `test_midi.py` | Automated Python test suite |
| `log_to_midi.py` | Converts a captured `midi.log` into a Standard MIDI File |
| `docs/NeonSynth-User-Manual.md` | The user manual |
| `docs/DEVELOPMENT.md` | This file |
| `docs/demo/` | The demo piece and the script that renders it from the VST3; three longer compositions and their renderers; `kosmische_suite.py` (writes a 5-track MIDI piece and renders it); `everything_at_once.py` (a two-pass, 15-part v1.16.2 render, one instance per part; `--dry-run` prints the score without a plug-in); `arp_demo.py` (the arpeggiator pass by pass: its orders, octaves, CHORD from one key, slides, chance and HOLD, with a cue list; v1.18.3); `chord_demo.py` (the same four keys through five CHORD settings, with a cue list; v1.17.0); `movement_demo.py` (A/B passes through the v1.15-v1.17 features); `grain_sources.py` (writes the five recordings in `demos/samples/grains/`), `grain_presets.py` (the same as `.neonpreset` files, each with its recording inside) and `granular_demo.py` (each of them as Sample, then as Granular, with a cue list; v1.18.4); `render_presets.py` (a clip of every factory preset) and `render_all.py` (renders everything into `demos/`; v1.17.2); `velocity_demo.py`, `factory_library_tour.py` and `favourites_reel.py` (v1.17.2; the reel's fixed list is `demo-favourites.txt`) |
| `demos/` | MP3s of every demo piece and factory preset for the GitHub page, with cue lists and a generated `README.md` index (v1.17.2); the WAVs go on the release |
| `docs/utilities/` | `analyze.py` (level, stereo and spectrum report for a WAV) and `testvst3.py` (lists the VST3's parameters) |
| `docs/build_manual.py` | Checks the manual against the release (version, cover, links) and prints it to PDF |
| `docs/figures/` | Scripts that draw the manual's figures and cover, with a README on remaking them |
| `docs/images/` | The manual's figures and cover (SVG and PNG), and the raw application captures |
| `docs/requirements-manual.in`, `.txt` | Python dependencies for the PDF build: the top-level list and the hash-pinned file compiled from it |
| `pyproject.toml` | Ruff lint configuration |
| `.github/workflows/test.yml` | CI on every PR — Windows build, unit tests, Python suite, the comparison with the reference release, pluginval (strictness 10, as at release), CPU benchmark |
| `.github/workflows/build.yml` | CI — CMake build and unit tests on Ubuntu (GCC, without LTO, through ccache); since v1.13.0 the Linux VST3 in a host: the Python suite, the demo scripts and pluginval (strictness 10); since v1.14.0 the `screenshots` job (each page against `tests/screenshots`, the diff images kept as an artifact on a failure); the sanitizer, ThreadSanitizer and coverage jobs |
| `.github/workflows/lint.yml` | CI — ruff lint of every Python file, and the code statistics report (lines of code, cyclomatic complexity per function) on the run's Summary page; the `open-issues` job (`scripts/open_issues.py`) warns about every open GitHub issue and lists them there, and never fails the run |
| `.github/workflows/manual.yml` | CI — checks the manual against the version and builds its PDF |
| `.github/workflows/integrity.yml` | CI — `tests/integrity.py`, cppcheck, and a Clang build with the integrity warnings plus clang-tidy on a pull request's changed files, on every push and pull request; weekly and on demand, clang-tidy on every file |
| `.github/workflows/release.yml` | Release on a version tag — manual check, all tests, pluginval (strictness 10), installer, GitHub Release with the manual PDF (the one committed as `docs/release/NeonSynth-User-Manual-<version>.pdf` if the tag's version has one, as v1.18.3 does; else printed by the job) and the companion book's PDF (since v1.17.1 one book: The DSP Behind NeonSynth, with the Mathematical Compendium as its Part I; v1.14.0 to v1.17.0 attached two): only its latest edition, as committed in `docs/theory` (the release stops unless there is exactly one PDF, the edition for the tag's own version) |
| `.github/workflows/private-build.yml` | The button for a version that stays private (Actions, Private build, Run workflow): runs `release.yml` with `private` set, so the same checks and tests, then puts the installer, the manual and the book in a draft release. See [Private builds](#private-builds) |
| `.github/workflows/demo-wavs.yml` | Called by release.yml after the release is published, or run by hand for a tag — takes the VST3 out of the release's installer, runs `docs/demo/render_all.py --zip`, attaches `NeonSynth-demos-v<version>-wav.zip` unless the release already has one, and starts the Pages workflow so the site's WAV card appears |
| `requirements-test.in`, `.txt` | Python dependencies for `test_midi.py` and the compare test: the top-level list and the hash-pinned file compiled from it |
| `.github/dependabot.yml` | Monthly update proposals for the three Python requirement sets |
| `installer.nsi` | NSIS installer script (VST3 + Standalone) |
| `LICENSE` | GNU Affero General Public License v3 |

---

## Upgrading from BasicSynth

Before v1.4 the plugin was called **BasicSynth**. It is now **NeonSynth** (`NeonSynth.vst3`, `NeonSynth.exe`). The plugin's internal ID is unchanged, so DAW projects saved with BasicSynth open with NeonSynth and keep their settings. The installer removes the old `BasicSynth.vst3` so your DAW doesn't list the plugin twice. The Standalone now stores its settings under the new name, so pick your audio and MIDI devices once more in **Options → Audio/MIDI Settings**. The `BASICSYNTH_MIDILOG` environment variable still works; `NEONSYNTH_MIDILOG` is the new name.
