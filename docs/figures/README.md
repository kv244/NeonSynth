# Manual figures

The figures in `docs/images/` for [the user manual](../NeonSynth-User-Manual.md), the scripts that make them, and how to remake them. The manual for NeonSynth v1.11.0. v1.11.0 changes the layout for the first time since v1.7: the header gains the preset bar and HOLD, the MODULATION panel GLIDE and LEGATO, and the sequencer a pattern row (LENGTH, KEY, SCALE, TOOLS, ENTER, UNDO), with TIE and SLD markers on each step. So Figure 1 (`ui-oscillator-running`) was retaken with v1.11.0 and gains regions 11–14, and Figure 8 now has its own capture, `ui-sequencer`, which shows a tie, two slides and LENGTH 12, with pointers 6–9 for them. The SOURCE panel did not change, so Figures 3 and 6 keep their v1.10.0 captures. The sound of default sessions did not change, so the rendered plots stay as they were. The cover was redrawn for v1.11.0.

How the v1.11.0 captures were set up: rather than setting controls with the mouse, the state was written into the Standalone's settings file (`~/.config/NeonSynth.settings`, `filterState`: JUCE's `copyXmlToBinary` of the session XML, in `MemoryBlock::toBase64Encoding`'s format) before starting it, so each capture shows exactly the stated settings. `ui-oscillator-running`: every parameter at its default except Sawtooth, LFO CUTOFF +1.5 oct, LFO RATE 2 Hz and RUN on; the frame with the playhead on step 9. `ui-sequencer`: the Rounded Bass factory preset's settings and pattern (slides on steps 8 and 12), plus a TIE on step 3 and LENGTH 12, RUN on; the frame with the playhead on step 9.

The v1.12.0 manual retakes `ui-oscillator-running` and `ui-shape`, which now show the CUSTOM, NAIVE and DRAW switches above the SHAPE strip and the HARMONICS tab, and adds three figures for the Fourier chapter. The captures were made the same way, but by script: the state is written into the Standalone's settings file from a Pedalboard instance (so `view` 2 and `draw` 1, the editor's own properties, and the `<Harmonics>` and `<Drawing>` children can be set too), the Standalone is started under `Xvfb :99` with a PulseAudio null sink, sized to 1924 × 1324 with `xdotool`, the pointer moved over the window's title and then off it (so no tooltip is left showing), and the plugin area grabbed with ImageMagick's `import` (1920 × 1290 at x 4, y 30). `ui-harmonics`: Sawtooth, CUSTOM on, HARMONICS 9, the SAW set, view 2. `ui-draw`: CUSTOM and DRAW on, view 2, a drawn cycle (high for 45% of the cycle, falling in 1%, then a ramp back up, with its mean removed) and the spectrum DRAW's analysis gives for it. `ui-oscillator-running` is the frame of a burst in which the playhead is on step 9. Figure 12 is rendered with `render_plots.py --only fig12-aliasing`, which keeps the other figures' records.

The README's picture, `ui-readme` (v1.13.0, not a manual figure), is made the same way: Sine with FM INDEX 2.4, RING RATIO 1.5 (TRACK on) and MIX 30%; CHARACTER Analog Warmth at MIX 40%; CUTOFF 6 kHz, RES 0.3, LFO CUTOFF +0.8 oct at 0.5 Hz, RELEASE 0.3 s; RUN on with KEY C, SCALE Minor pentatonic and the steps C3 D#3 F3 G3 A#3 C4 D#4 F4 G4 F4 D#4 C4 A#3 G3 F3 D#3 (velocities 110 80 95 80, repeated, with 120 on step 9); view 1 (SPECTRUM) and the RING tab (`sourceTab` 1). The v1.12.0 picture (CUSTOM with a vowel-like hump, HARMONICS view) is in the repository's history.

## v1.16.5 captures

Figure 1 was retaken with v1.16.5 and gains region 15, the page tabs; the header's regions (8, 9, 11, 12) moved to where v1.16.5's header puts them, and 14 now takes in the CHORD menu. Figure 21 is new. Both come from captures made by script, the way v1.12.0's were: `capture_state.py` writes the Standalone's settings file for a state and `capture.sh` grabs the plugin area. Three things were found on the way:

- **The state.** pedalboard's `raw_state` for the VST3 is the host's `VST3PluginState` XML; its `IComponent` element holds, in JUCE's base-64 (`MemoryBlock::toBase64Encoding`: the byte count, a dot, then six bits a character, least significant first, from `.A-Za-z0-9+`), the plugin's `copyXmlToBinary` block followed by JUCE's private data. Only the first block, header and XML, goes into the Standalone's `filterState`; the page is set as the `page` attribute of the root `Parameters` element.
- **Sound.** The Standalone opens an ALSA device; with PulseAudio running a null sink and `libasound2-plugins` installed, ALSA's default device reaches it, provided the Standalone is started with `PULSE_SERVER` pointing at the server's socket (the scripts give the Standalone its own `HOME`, where the client would otherwise not find it). Without a working device nothing renders and the scope, lights and playhead stay still.
- **The sequencer.** SYNC is on in a new instance, and the Standalone has no host transport, so RUN alone does not play: the captures set SYNC off.

Figures 3, 8, 14, 16 and 17 were retaken the same way, so every capture of a panel that changed since it was taken shows v1.16.5; figures 6, 11, 13, 15, 18 and 19 show panels that look as they do in v1.16.5 and keep their captures. `ui-shape`: Sawtooth, OVERTONE 100%, FOLD 100%. `ui-sequencer`: the default pattern (Rounded Bass's) with a TIE on step 3, slides on steps 8 and 12 and LENGTH 12, RUN on, the frame with the playhead on step 9.

The window was sized to 1924 × 1324 with `xdotool` and the plugin area grabbed with ImageMagick's `import -crop 1920x1290+4+30`, in a burst; `ui-oscillator-running` is the frame with the playhead on step 9.

## v1.17.3 figures

Figure 22 is new. Figures 10 and 20 were redrawn with two small black diamonds: **HEARD (SHAPE strip)**, in the voice after the filter and before the pan, and **SCOPE, SPECTRUM**, at the output after the clipper. Nothing else in them changed (Figure 10 still shows the v1.15.0 chain).

The captures for Figure 22 are not Standalone grabs. They come from the editor itself, rendered off screen by the screenshot tool, so they need no display audio device and are the same on every run:

```
xvfb-run -a build/ScreenshotTests_artefacts/Release/ScreenshotTests --heard DIR
```

For each of five cases the tool sets parameters, plays a note into the processor for about 1.3 s while the editor's timer runs, and writes a 736 × 580 px PNG of the SHAPE strip (the strip at 200%; the area is set in `writeHeardFigures` in `tests/ScreenshotTests.cpp`) and a `-scope` crop. The three used are copied untouched to `docs/images/captures/`: `ui-heard-open-soft` (Sawtooth, CUTOFF 20 kHz, SUSTAIN 50%, velocity 60), `ui-heard-resonant` (Sawtooth, CUTOFF 500 Hz, RES 80%, velocity 127) and `ui-heard-ring` (Sine, filter off, RING RATIO 1.5x, MIX 60%, velocity 127), all with a held low note (MIDI 45). `compose_ui.py --only fig22` lays them side by side and adds the titles, the arrows and the labels SHAPE and HEARD; the arrow positions are in `HEARD_PANELS` in pixels of each 736 × 580 capture. Figures 10 and 20 are remade with `signal_flow.py` and `signal_overview.py`.

## v1.18.2 figure

Figure 24 is new: the twelve limits presets (programs 124 to 135) as spectrograms, four rows of three. `limits_spectrograms.py` loads each preset by name through the VST3, with the plugin's Scale set to Off first (a preset with no scale of its own keeps the one set before it), plays the phrase written beside it in the script (the sequences on their own clock, SYNC off, at pedalboard's 120 BPM), and draws a Hann-windowed spectrogram (4096 points, 512-sample hop) from 40 Hz to 8 kHz on a log axis, each panel scaled from its own loudest point down 70 dB, in greys so it prints in grayscale; the labels and arrows are amber. The chance steps repeat from a reset, so a rerun draws the same figure. The PNG is reduced to 128 colours to keep it near 1 MB.

## What each figure is

| Figure | File | Kind | Made by |
|---|---|---|---|
| 1 Main window, sixteen numbered regions (retaken for v1.18.3 from `CodePanelTests --shot`, which writes `ui-oscillator-running.png`) | `fig01-interface` | Actual application capture | `CodePanelTests --shot DIR`, then `compose_ui.py --only fig01` |
| 2 The four waveforms and their spectra | `fig02-waveforms` | Plot derived from rendered audio | `render_plots.py` |
| 3 The SOURCE panel with the SHAPE strip (retaken for v1.16.5) | `fig03-shape-strip` | Actual application capture | `compose_ui.py --only fig03` |
| 4 Amplitude envelope | `fig04-envelope` | Plot derived from rendered audio | `render_plots.py` |
| 5 Low-pass filter, before and after | `fig05-filter` | Plot derived from rendered audio | `render_plots.py` |
| 6 The SOURCE panel for Sample and Granular | `fig06-sample-granular-ui` | Actual application capture | `compose_ui.py` |
| 7 Where Sample and Granular read | `fig07-sample-granular-schematic` | Explanatory schematic (over the pad's rendered waveform) | `render_plots.py` |
| 8 Step grid and gestures (retaken for v1.16.5) | `fig08-sequencer` | Actual application capture | `compose_ui.py --only fig08` |
| 9 The five LFO shapes | `fig09-lfo-shapes` | Plot derived from rendered audio | `render_plots.py` |
| 10 The signal path (v1.17.3 adds the HEARD and SCOPE taps) | `fig10-signal-path` | Explanatory schematic, drawn from the source code (not from audio) | `signal_flow.py` |
| 11 The HARMONICS view (v1.12.0) | `fig11-harmonics` | Actual application capture (`ui-harmonics`) | `compose_ui.py` |
| 12 A sawtooth at C#7, band-limited and NAIVE (v1.12.0) | `fig12-aliasing` | Plot derived from rendered audio | `render_plots.py` |
| 13 A drawn cycle and what plays (v1.12.0) | `fig13-draw` | Actual application capture (`ui-draw`) | `compose_ui.py` |
| 14 The SOURCE panel's RING tab (retaken for v1.16.5) | `fig14-ring-tab` | Actual application capture (`ui-ring`) | the v1.16.5 Standalone at 150%, defaults with the RING tab chosen (session property sourceTab = 1); the SOURCE panel cropped from the capture (610 × 830 at x 19, y 119) |
| 15 The OUTPUT panel with CHARACTER and MIX (v1.13.0) | `fig15-character` | Actual application capture | cropped from the same capture |
| 16 The FEEDBACK page with three routes working (retaken for v1.16.5) | `fig16-feedback-page` | Actual application capture (`ui-feedback`) | the v1.16.5 Standalone at 150%, page FEEDBACK (page = 1), a Square folded (FOLD 80%, DRIVE 6) with → PITCH −30%, → FOLD +80%, → DELAY +40%, TUNE 1.5, CUTOFF 3.5 kHz, RES 40%, RUN on with SYNC off; the page's panel cropped as figure 21 (1264 × 430 at x 631, y 521) |
| 17 The FX page with the chorus, the echo and the reverb working (retaken for v1.16.5) | `fig17-fx-page` | Actual application capture (`ui-fx`) | the v1.16.5 Standalone at 150%, page FX (page = 2), a Sawtooth, RUN on with SYNC off, CHORUS RATE 0.8 Hz, DEPTH 50%, MIX 40%, ECHO SYNC on at 1/8. (120 BPM), FEEDBACK 45%, TONE 6 kHz, PING-PONG on, MIX 30%, REVERB SIZE 60%, DAMPING 40%, MIX 25%; cropped as figure 16 |
| 18 The MODULATION panel's TOUCH tab (v1.16.2) | `fig18-touch-tab` | Actual application capture | the v1.16.2 Standalone at 150%, the TOUCH tab chosen, AT → CUTOFF +1.5 oct, PRES 62%; the panel cropped from the GUI capture, no callouts |
| 19 The CHORD header line and menu (v1.16.2) | `fig19-chord` | Actual application capture | the header line under the voice lights (VOICES 3, CHORD Maj7, C3 played) above the sequencer's pattern row with the CHORD menu; two crops of the v1.16.2 Standalone at 150%, stacked |
| 20 The signal flow at a glance (v1.16.5; v1.17.3 adds the HEARD and SCOPE taps) | `fig20-signal-overview` | Explanatory schematic, drawn from the source code (not from audio) | `signal_overview.py` |
| 21 The GRAIN page (v1.16.5) | `fig21-grain-page` | Actual application capture (`ui-grain`) | the v1.16.5 Standalone at 150%, page GRAIN (session property page = 3), Source Granular on the built-in pad, SCAN +0.50x, SIZE SPREAD 60%, PAN SPREAD 70%, RUN on with SYNC off; the page's panel cropped from the capture (1264 × 430 at x 631, y 521 of the 1920 × 1290 plugin area), no callouts |
| 22 The SHAPE strip with SHAPE and HEARD (v1.17.3) | `fig22-heard` | Actual application capture (`ui-heard-open-soft`, `ui-heard-resonant`, `ui-heard-ring`) | `compose_ui.py --only fig22` |
| 23 The code panel while CUTOFF is dragged (v1.18.0) | `fig23-code-panel` | Actual application capture | the display's crop of the built panel, scaled to 780 px wide |
| 24 The twelve limits presets as spectrograms (v1.18.2) | `fig24-limits-spectrograms` | Plot derived from rendered audio | `limits_spectrograms.py --vst3 PATH` (the record: `limits-spectrograms.json`) |
| 25 The visualizer filling a screen (v1.18.4) | `fig25-visualizer` | Actual application capture | the v1.18.4 Standalone, default preset with RUN on, the visualizer in full screen (F11) at 1920 × 1080, scaled to 1264 px wide |
| Covers | `cover`, here and in `docs/theory/images/` | Artwork: renders of the built synth and drawings from formulas, with the version and release date | `cover.py --date "<release date>"`, and again with `--book` (redraw both on every version bump; CI checks the version) |
| Fourier-series table (the book's §M3.1) | `fourier-table-<n>-<name>` in `docs/theory/images/` | Waveform thumbnails drawn from the table's own series; `--verify` checks every formula against an FFT (no audio, no plug-in) | `fourier_table.py` |
| Book Figure 2.1 Two tones with the same samples, and the fold (the book's §2.3; v1.18.4) | `aliasing-samples` in `docs/theory/images/` | Plot of the formulas (no audio, no plug-in); the script checks §2.3's table of folded frequencies before drawing | `aliasing_samples.py` |
| Book Figure 1.1 The DSP architecture and signal flow (the book's §1.1; v1.18.0, redrawn for v1.18.2's paths and v1.18.3's ARP) | `dsp-architecture` in `docs/theory/images/` | Explanatory schematic, drawn from the source code (not from audio), checked against the v1.18.3 source | `dsp_architecture.py` |

Every figure is written as an SVG (text as outlines) and a PNG at 300 dpi. All but the cover are drawn 160 mm wide, the print text width, with 9 pt labels and 10 pt panel titles in DejaVu Sans. Lines are told apart by style and label as well as by colour, so they read in grayscale. The captions in the manual carry the same kind label.

## Remaking them

```
pip install -r docs/figures/requirements.txt
python docs/figures/render_plots.py --vst3 path/to/NeonSynth.vst3 --revision <git revision>
python docs/figures/compose_ui.py
```

`render_plots.py` loads the plugin with Pedalboard, sends it MIDI and measures the audio. It asserts that every parameter landed (to 1%) and that both channels are identical, and writes the settings and measured values to `docs/images/render-settings.json`.

Common to all renders: 48 kHz, a fresh plugin instance each time, MIDI velocity 100, GAIN 0 dB, WIDTH 0% (so left and right are identical and the left is analysed), sequencer off, no normalisation. The rest is in the table below.

| Figure | Settings | Analysis |
|---|---|---|
| 2 | A4 (MIDI 69), ATK 5 ms, DEC 100 ms, SUS 100%, REL 150 ms, filter off, note held 1.9 s | Waveform: three cycles at 1.0 s. Spectrum: 1.0–1.5 s, Blackman-Harris window, 0 dBFS = full-scale sine. Same scales in every row. |
| 4 | Sine at A6 (MIDI 93), ATK 300 ms, DEC 300 ms, SUS 50%, REL 500 ms, filter off. Key down 0.1 s; key up 1.3 s, or 0.25 s for the early release | Peak of each 2 ms frame, scaled to the attack peak of the full note. Measured: sustain 50.1%, level at early release 50.0%. |
| 5 | Sawtooth at A3 (MIDI 57), ATK 5 ms, DEC 100 ms, SUS 100%, REL 150 ms, filter off then on at 1 kHz | 1.0–1.5 s. Measured: −3.1 dB at 1 kHz, −24.5 dB at 4 kHz (an ideal two-pole Butterworth gives −3.0 dB and −24.1 dB; the largest difference below 10 kHz is 2.7 dB). |
| 7 | Source Sample, built-in pad, ROOT C4, one-shot, played at C4 | The waveform behind panels a and c. Positions, grains and arrows are example drawings, not measurements. |
| 9 | Sine at A4 (MIDI 69), ATK 5 ms, DEC 100 ms, SUS 100%, REL 150 ms, filter off, LFO AMP 100%, RATE 2 Hz, note held 1.6 s; once per shape (Sine, Triangle, Square, Saw, Random) and once with LFO AMP 0% for the reference | Peak of each 2 ms frame, 0.3–1.3 s, scaled to the level with LFO AMP 0% (1 on the plot). The tremolo gain is 1 − AMP × (1 − LFO) / 2, so at 100% the level runs between 0 and 1. Measured: Sine 0.000–1.000, Triangle 0.003–1.000, Square 0.000–1.000, Saw 0.007–1.000, Random holds 0.238, 0.925, 0.53 in turn, stepping at 0.50 s and 1.00 s; period 0.499 s for the four regular shapes (2 Hz, within the 2 ms frames). |

The renders come from the Linux build of the VST3 at the revision above. The built-in pad is generated by code and is the same on every platform within the hash pinned in `tests/SampleDataTests.cpp`.

### The application captures

`docs/images/captures/` holds untouched screenshots of the Standalone, and `compose_ui.py` only adds numbered callouts, outlines and the keys. They were taken on Linux under a virtual display:

1. Build the Standalone at the version being documented (the v1.10.0 captures: branch `gui-crt` at `e5c3db2`, the version bump). Start `Xvfb :99 -screen 0 2400x1600x24`, with a PulseAudio null sink so the audio device opens.
2. Run the Standalone and size its window to 1924 × 1324 (`xdotool windowsize`). That makes the plugin area exactly 1920 × 1290, the 1280 × 860 design at 150%, the largest size the window allows; it is drawn at that size, not enlarged.
3. Grab the screen with `ffmpeg -f x11grab -draw_mouse 0`, with the pointer parked off the window, and crop to the plugin area (x 4–1924, y 30–1320).
4. States: `ui-oscillator-running`, from a fresh instance, has Sawtooth, LFO CUTOFF +1.50 oct and LFO RATE 2.00 Hz, and RUN on (the voices, scope, meters, LFO view, cutoff band and playhead are live); it is the frame of a 25 fps grab in which the playhead is on step 9. Then, from a second fresh instance with RUN off: `ui-shape` has Sawtooth with OVERTONE 100% and FOLD 100%; `ui-sample` then sets Source to Sample with START 45%, L.START 30%, L.END 79%; `ui-granular` then sets Source to Granular. Controls were set with the mouse (a click on a knob sets it by angle) and wheel, and each state was checked in the capture before it was used: a menu opens with the current item under the pointer, so its items are not always in the same place.

The scanlines are part of the v1.10 look and stay on in the captures (the SCANLINES button in the header turns them off; a fresh instance has them on). Each `ui-oscillator-running` frame of the 25 fps grab shows the playhead on one step for about four frames; pick one from the middle of the run on step 9.

Figure 1 has fourteen regions: 1 source and waveform menus, 2 the strip and its knob row, 3 the display, 4 the envelope with its AMP / FILTER tabs, 5 the filter, 6 OUTPUT (WIDTH, the GAIN fader and the meters), 7 MODULATION (LFO, BEND, VIBRATO), 8 the voice lights and their readout, 9 quick help, 10 the step sequencer, and since v1.11.0 11 the preset bar, 12 HOLD, 13 GLIDE and LEGATO, 14 the pattern row. A white strip left of the capture holds the markers for 1, 2, 10 and 14.

Boxes in `compose_ui.py` are in design pixels (the coordinates used by `NeonSynthEditor::layout()`) and scaled by 1.5 to the captures. If the layout changes, move the boxes there and retake the captures.

## The cover

`cover.py` draws both covers, A4 pages (210 × 297 mm, no margins); `cover_art.py` holds the pictures. Run `cover.py --date "<release date>"` for the user manual and `cover.py --book --date "<release date>"` for Volume 2.

- **User manual:** the editor's window playing Inharmonic Bell Garden, the four waveforms morphing into each other behind it, and the visualizer's landscape (Mountain Range) below.
- **Volume 2:** the editor's window on a running sawtooth, FM curves at many values of INDEX, four equations of the book, and the sawtooth's first 26 harmonics, one behind the other, with their sum in front. All but the window is drawn from formulas.

Three pictures come from the built synth and are kept in `docs/images/captures/`: `cover-window.webp` (the v1.18.4 editor at 200%), `cover-window-saw.webp` (at 150%) and `cover-landscape.webp` (the visualizer's scene drawn offscreen at 2480 × 2000 without its background, with more points along each line than the app draws). Their header shows the version, so retake them when the editor's look changes.

The cover's SVG is the picture as a JPEG at 300 dpi with the words over it as outlines, so the words print sharp; the PNG, at 150 dpi, is for reading on GitHub. The version comes from `CMakeLists.txt` and is written with the date to `cover.json`, which the builders' `--check` compares with the current version: redraw both covers at every version bump.

`--sheet FILE.pdf --pages N` writes a print shop's sheet instead: back cover, spine and front cover in one page, with 3 mm of bleed and the trim box set. `--spine MM` gives the spine's width; without it the script estimates 0.06 mm a page, so ask the print shop. This needs pypdf, from `docs/requirements-manual.txt`. The colours are RGB.

## Limits

- Small text inside the screenshots (note names, LOAD, PAD) is the instrument's own and is smaller than 9 pt at 160 mm, even though the capture is not enlarged. The callouts, keys and captions are 9 pt or larger.
- The SVG of a capture embeds the screenshot as a raster, so those files are large; the scanlines compress poorly, so the v1.10 captures and Figures 1, 6 and 8 are larger than before.
- Each cover's SVG is about 4.5 MB, nearly all of it the picture.
- Windows and Linux renders can differ in the last decimal places, which does not change anything visible in these plots.

## Social preview

`social_preview.py` draws `docs/images/social-preview.png` (1280 × 640), the card GitHub shows
when the repository is linked on social sites and in chat apps. It shows the README's capture
in the CRT frame with no version number, so it only needs redrawing when the look changes.
GitHub does not read it from the repository: upload it under **Settings → General → Social
preview** after redrawing it.
