# Roadmap

_Copy of 30 December 2026. This is a short public copy of the project's working roadmap, which is kept
outside this repository; where the two differ, the working roadmap is right. Please don't edit this file
to change the plan._

NeonSynth is a synth for understanding individual waveforms, and every planned feature has to show, shape
or make playable a single waveform. Target weeks run Monday to Sunday. They are aims, not promises: if a
release slips, the later ones move with it.

What has already shipped is in [CHANGELOG.md](CHANGELOG.md).

## Coming releases

Some versions are private test builds: their code is on master, but there is no download. What they bring
reaches everyone with the next public release.

| Release | Target week | What it brings |
| --- | --- | --- |
| v1.18.3 | 28 Dec 2026 to 3 Jan 2027 | Arpeggiator driven by the step sequencer, DSP fixes, and a new introduction to the manual |
| v1.18.4 (private build) | 4 to 10 Jan 2027 | [Visualizer](#the-visualizer-v1184): the live waveform as a 3D landscape, in a window of its own for a second screen or projector (Standalone only) |
| v1.18.5 "Library II" (private build) | 11 to 17 Jan 2027 | 20 more presets, a separate ratio for FM, a smoothed LFO, a headroom meter, and fixes for issues [#160](https://github.com/kv244/NeonSynth/issues/160), [#161](https://github.com/kv244/NeonSynth/issues/161) and [#162](https://github.com/kv244/NeonSynth/issues/162) |
| v1.18.6 "Two LFOs" (private build) | 18 to 24 Jan 2027 | A second LFO with its own shape, rate and depths, and 18 more presets |
| v1.18.7 (private build) | 25 to 31 Jan 2027 | 20 more presets, groundwork for the modulation matrix, and a fix to how older presets load |
| **v1.18.8 "Matrix"** | 1 to 7 Feb 2027 | A small modulation matrix: six slots, each with a source, a destination and an amount; also everything from v1.18.4 to v1.18.7 |
| v1.19.0 "Analysis" (private build) | 8 to 14 Feb 2027 | Spectrogram view, resynthesis of a sample's cycle into harmonics, and ear training |
| **v1.19.1** | 1 to 7 Mar 2027 | Early general release (installer not yet code-signed), with a remade website and a fully reviewed manual; also everything from v1.19.0 |
| v1.19.2 | March 2027 | Full general release, with a code-signed Windows installer |
| v1.19.3 | March 2027 | First public macOS build, signed and notarised |

### The visualizer (v1.18.4)

![Glowing teal wave in front of a landscape of earlier cycles fading to violet, with small stars on the ridges](docs/images/visualizer-preview.jpg)

_Drawn by a test program from one of NeonSynth's own sounds. The finished window may look different._

Each line is one cycle of the wave you are hearing. The newest is in front, and older ones move back and
fade from teal to violet, so a steady tone makes smooth ridges and a filter sweep reshapes the ground. The
window can be dragged to a second screen or projector and made full screen, for a class or an audience.
It belongs to the Standalone app; the VST3 plugin does not change.
The first public release with it is v1.18.8.

## Later, without dates

| Release | What it brings |
| --- | --- |
| v2.0 "Three schools" | East Coast, West Coast and Berlin approaches to synthesis in one plugin, chosen with a switch |
| v2.0.1 | Linux build |
| v2.1.5 | Audio input, for analysing live sound |
