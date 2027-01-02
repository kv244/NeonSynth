# NeonSynth demos

Rendered from NeonSynth v1.18.3 by `python docs/demo/render_all.py path/to/NeonSynth.vst3`;
do not edit by hand. Each piece is a 128 kbps MP3 made by the script named beside it, from the
VST3 alone (no other instruments or effects). The full-quality 24-bit WAVs are attached to the
release on GitHub. A cue list (.txt) gives the start time of each part where the piece has parts.

## Pieces

| Listen | Length | Script | What it is |
|---|---|---|---|
| [Hear it in action](neonsynth-demo.mp3) | 0:42 | [make_demo.py](../docs/demo/make_demo.py) | The first demo piece: six parts, one VST3 instance each, from a Random-source bass to a granular cloud |
| [One finger, many harmonies](chord-demo.mp3) ([cues](chord-demo.txt)) | 0:58 | [chord_demo.py](../docs/demo/chord_demo.py) | The same four keys through five CHORD settings, from single notes to Diatonic in C major and C Dorian |
| [The keys give the pitches](arp-demo.mp3) ([cues](arp-demo.txt)) | 1:26 | [arp_demo.py](../docs/demo/arp_demo.py) | The arpeggiator: its six orders, two and four octaves, CHORD from one key, slides, chance and HOLD adding up (v1.18.3) |
| [Movement, pressure and chords](movement-demo.mp3) ([cues](movement-demo.txt)) | 3:05 | [movement_demo.py](../docs/demo/movement_demo.py) | Six A/B passes: grain spread, grain freeze, aftertouch, CHORD STEPS, LFO FEEDBACK, reverb and echo |
| [What only grains can do](granular-demo.mp3) ([cues](granular-demo.txt)) | 1:32 | [granular_demo.py](../docs/demo/granular_demo.py) | Five recordings, each with Source Sample and then Granular: speech slowed without going lower, a drum chord in one tempo, a tune turned into its own chord, a bell held at the strike, POS as a tone control (v1.18.4) |
| [A Machine Remembers](a-machine-remembers.mp3) | 8:50 | [render_machine_remembers.py](../docs/demo/render_machine_remembers.py) | A composition by Julian, one instance per part, with its MIDI score |
| [A Machine Remembers (stereo edition)](a-machine-remembers-stereo.mp3) | 8:50 | [render_machine_remembers_stereo.py](../docs/demo/render_machine_remembers_stereo.py) | The same piece with LFO tremolo, vibrato, a moving stereo balance and stereo cross-delays |
| [Phase Transitions](phase-transitions.mp3) | 6:08 | [render_phase_transitions.py](../docs/demo/render_phase_transitions.py) | Six minutes in three stages, from Random dust and a chopped square to samples and grain clouds made from the earlier stages |
| [Everything at Once](everything-at-once.mp3) | 2:32 | [everything_at_once.py](../docs/demo/everything_at_once.py) | Two passes, 15 parts, every family of features playing at the same time |
| [Kosmische Suite](kosmische-suite.mp3) | 3:21 | [kosmische_suite.py](../docs/demo/kosmische_suite.py) | A five-track suite in the Berlin-school style: sequencer, pad, bass, lead and percussion |
| [Touch and velocity](velocity-demo.mp3) ([cues](velocity-demo.txt)) | 0:24 | [velocity_demo.py](../docs/demo/velocity_demo.py) | Velocity as a tone control: Touch FM Keys soft to hard, then Accent Fold Bass, whose accents come from the fold (v1.16.1) |
| [Factory library tour](factory-library-tour.mp3) ([cues](factory-library-tour.txt)) | 2:36 | [factory_library_tour.py](../docs/demo/factory_library_tour.py) | The 41 presets added in v1.17.0 (programs 59-99), each on the same held chord, with start times and peaks in the cue list |
| [Favourites reel](favourites-reel.mp3) ([cues](favourites-reel.txt)) | 0:16 | [favourites_reel.py](../docs/demo/favourites_reel.py) | Four hearted presets (docs/demo/demo-favourites.txt) on the same held chord: the v1.17.2 favourites |
| [Ringtone](ringtone.mp3) | 0:04 | [ringtone.py](../docs/demo/ringtone.py) | Four seconds for a phone: nine parts, the last a grain cloud made from the ringtone's own hook |
| [Phone alarm](alarm.mp3) | 0:24 | [alarm.py](../docs/demo/alarm.py) | Twenty-four seconds for a phone: a pure sine beep that gains overtones, folds and company until you get up |

## Factory presets

One clip per preset, numbered as in the preset menu, played with a phrase that suits its
category ([render_presets.py](../docs/demo/render_presets.py) says which). Each clip is
normalised to -1 dBFS, so the clips are equally loud side by side.

| # | Preset | Category | Length |
|---|---|---|---|
| 1 | [Glass Bell](presets/001-glass-bell.mp3) | Keys | 0:07 |
| 2 | [Comb Chime](presets/002-comb-chime.mp3) | Keys | 0:06 |
| 3 | [Marimba Chop](presets/003-marimba-chop.mp3) | Keys | 0:05 |
| 4 | [Warm Sub](presets/004-warm-sub.mp3) | Bass | 0:06 |
| 5 | [Folded Growl](presets/005-folded-growl.mp3) | Bass | 0:05 |
| 6 | [Chopped Lead](presets/006-chopped-lead.mp3) | Lead | 0:05 |
| 7 | [Sampled Pad](presets/007-sampled-pad.mp3) | Pad | 0:12 |
| 8 | [Shimmer Cloud](presets/008-shimmer-cloud.mp3) | Pad | 0:12 |
| 9 | [Frozen Cloud](presets/009-frozen-cloud.mp3) | Pad | 0:12 |
| 10 | [Rounded Bass](presets/010-rounded-bass.mp3) | Sequence | 0:09 |
| 11 | [Random Pluck](presets/011-random-pluck.mp3) | Sequence | 0:09 |
| 12 | [Broken Radio](presets/012-broken-radio.mp3) | Sequence | 0:09 |
| 13 | [Closed Hat Loop](presets/013-closed-hat-loop.mp3) | Percussion | 0:09 |
| 14 | [Wind Sweep](presets/014-wind-sweep.mp3) | FX | 0:07 |
| 15 | [Gale](presets/015-gale.mp3) | FX | 0:07 |
| 16 | [Drifting Cloud](presets/016-drifting-cloud.mp3) | FX | 0:06 |
| 17 | [Drawbar Organ](presets/017-drawbar-organ.mp3) | Keys | 0:05 |
| 18 | [Square Ladder](presets/018-square-ladder.mp3) | Keys | 0:07 |
| 19 | [Octave Stack](presets/019-octave-stack.mp3) | Bass | 0:05 |
| 20 | [Hollow Reed](presets/020-hollow-reed.mp3) | Lead | 0:05 |
| 21 | [Phase Matters](presets/021-phase-matters.mp3) | Lead | 0:05 |
| 22 | [Aliased Arcade](presets/022-aliased-arcade.mp3) | Lead | 0:05 |
| 23 | [Vowel Ah](presets/023-vowel-ah.mp3) | Pad | 0:12 |
| 24 | [Fold-back Siren](presets/024-fold-back-siren.mp3) | FX | 0:06 |
| 25 | [Tubular Bells](presets/025-tubular-bells.mp3) | Keys | 0:08 |
| 26 | [Acid Line](presets/026-acid-line.mp3) | Sequence | 0:09 |
| 27 | [Orchestra Hit](presets/027-orchestra-hit.mp3) | Keys | 0:05 |
| 28 | [Swelling Brass Pad](presets/028-swelling-brass-pad.mp3) | Pad | 0:12 |
| 29 | [Ring Clang](presets/029-ring-clang.mp3) | Percussion | 0:03 |
| 30 | [Fixed Robot](presets/030-fixed-robot.mp3) | FX | 0:04 |
| 31 | [FM Electric Piano](presets/031-fm-electric-piano.mp3) | Keys | 0:06 |
| 32 | [FM Bass](presets/032-fm-bass.mp3) | Bass | 0:05 |
| 33 | [FM Brass](presets/033-fm-brass.mp3) | Lead | 0:05 |
| 34 | [Warm Console](presets/034-warm-console.mp3) | Pad | 0:12 |
| 35 | [Glass Choir](presets/035-glass-choir.mp3) | Pad | 0:12 |
| 36 | [Gated Ramp](presets/036-gated-ramp.mp3) | Sequence | 0:09 |
| 37 | [Self-Oscillating Bell](presets/037-self-oscillating-bell.mp3) | Keys | 0:07 |
| 38 | [Feedback Growl](presets/038-feedback-growl.mp3) | Bass | 0:06 |
| 39 | [Tuned Comb Pluck](presets/039-tuned-comb-pluck.mp3) | Keys | 0:05 |
| 40 | [Fold Scream](presets/040-fold-scream.mp3) | Lead | 0:05 |
| 41 | [Breathing Drone](presets/041-breathing-drone.mp3) | Pad | 0:13 |
| 42 | [Analog Kick](presets/042-analog-kick.mp3) | Percussion | 0:03 |
| 43 | [Laser Zap](presets/043-laser-zap.mp3) | FX | 0:04 |
| 44 | [Dub Chord](presets/044-dub-chord.mp3) | Keys | 0:08 |
| 45 | [Chorused Strings](presets/045-chorused-strings.mp3) | Pad | 0:12 |
| 46 | [Pitch-Drop Tom](presets/046-pitch-drop-tom.mp3) | Percussion | 0:04 |
| 47 | [Hall Pad](presets/047-hall-pad.mp3) | Pad | 0:14 |
| 48 | [Damped Room Keys](presets/048-damped-room-keys.mp3) | Keys | 0:06 |
| 49 | [Swell Echo Wash](presets/049-swell-echo-wash.mp3) | FX | 0:08 |
| 50 | [Touch FM Keys](presets/050-touch-fm-keys.mp3) | Keys | 0:06 |
| 51 | [Accent Fold Bass](presets/051-accent-fold-bass.mp3) | Sequence | 0:09 |
| 52 | [Pressure Swell](presets/052-pressure-swell.mp3) | Pad | 0:11 |
| 53 | [Minor Seventh Stabs](presets/053-minor-seventh-stabs.mp3) | Keys | 0:10 |
| 54 | [Dorian Organ Chords](presets/054-dorian-organ-chords.mp3) | Keys | 0:10 |
| 55 | [Frozen Choir](presets/055-frozen-choir.mp3) | Pad | 0:14 |
| 56 | [Tempo Cloud](presets/056-tempo-cloud.mp3) | FX | 0:06 |
| 57 | [Generative Bells](presets/057-generative-bells.mp3) | Sequence | 0:11 |
| 58 | [Broken Arp](presets/058-broken-arp.mp3) | Sequence | 0:09 |
| 59 | [Breathing Feedback](presets/059-breathing-feedback.mp3) | FX | 0:05 |
| 60 | [One-Finger Strings](presets/060-one-finger-strings.mp3) | Pad | 0:13 |
| 61 | [Rave Minor Stab](presets/061-rave-minor-stab.mp3) | Keys | 0:09 |
| 62 | [Major Key Progression](presets/062-major-key-progression.mp3) | Keys | 0:11 |
| 63 | [Harmonic Minor Pulse](presets/063-harmonic-minor-pulse.mp3) | Sequence | 0:09 |
| 64 | [Pressure Chord Swell](presets/064-pressure-chord-swell.mp3) | Pad | 0:12 |
| 65 | [Grain Chord Cloud](presets/065-grain-chord-cloud.mp3) | Pad | 0:14 |
| 66 | [Square Octave Flip](presets/066-square-octave-flip.mp3) | Lead | 0:05 |
| 67 | [Square Trance Gate](presets/067-square-trance-gate.mp3) | Pad | 0:11 |
| 68 | [Saw Ramp Wah](presets/068-saw-ramp-wah.mp3) | Keys | 0:06 |
| 69 | [Backwards Swell](presets/069-backwards-swell.mp3) | Pad | 0:11 |
| 70 | [Sample-and-Hold Burble](presets/070-sample-and-hold-burble.mp3) | Bass | 0:05 |
| 71 | [Computer Bleeps](presets/071-computer-bleeps.mp3) | FX | 0:04 |
| 72 | [Saw Siren](presets/072-saw-siren.mp3) | FX | 0:04 |
| 73 | [Random Drift Pad](presets/073-random-drift-pad.mp3) | Pad | 0:12 |
| 74 | [Four-Bar Tide](presets/074-four-bar-tide.mp3) | Pad | 0:13 |
| 75 | [Rising Chirp](presets/075-rising-chirp.mp3) | FX | 0:03 |
| 76 | [Swoop-Up Lead](presets/076-swoop-up-lead.mp3) | Lead | 0:05 |
| 77 | [Pitch-Click Pluck](presets/077-pitch-click-pluck.mp3) | Keys | 0:05 |
| 78 | [Swung Blues Bass](presets/078-swung-blues-bass.mp3) | Sequence | 0:09 |
| 79 | [Phrygian Triplets](presets/079-phrygian-triplets.mp3) | Sequence | 0:10 |
| 80 | [Lydian Rolls](presets/080-lydian-rolls.mp3) | Sequence | 0:10 |
| 81 | [Mixolydian Shuffle](presets/081-mixolydian-shuffle.mp3) | Sequence | 0:09 |
| 82 | [Locrian Clock](presets/082-locrian-clock.mp3) | Sequence | 0:13 |
| 83 | [Whole-Tone Dream](presets/083-whole-tone-dream.mp3) | Sequence | 0:10 |
| 84 | [Latched Transpose](presets/084-latched-transpose.mp3) | Sequence | 0:09 |
| 85 | [Pad One-Shot](presets/085-pad-one-shot.mp3) | Keys | 0:06 |
| 86 | [Pad Release Tail](presets/086-pad-release-tail.mp3) | Pad | 0:13 |
| 87 | [Notch Sweep](presets/087-notch-sweep.mp3) | Pad | 0:11 |
| 88 | [Tape Slap Keys](presets/088-tape-slap-keys.mp3) | Keys | 0:06 |
| 89 | [Klang Brass](presets/089-klang-brass.mp3) | Lead | 0:05 |
| 90 | [Sub Octave Saturator](presets/090-sub-octave-saturator.mp3) | Bass | 0:06 |
| 91 | [Bitecrushed Lead](presets/091-bitecrushed-lead.mp3) | Lead | 0:05 |
| 92 | [Velocity Growl](presets/092-velocity-growl.mp3) | Bass | 0:05 |
| 93 | [Major Triad Brass](presets/093-major-triad-brass.mp3) | Keys | 0:12 |
| 94 | [Diminished Tension](presets/094-diminished-tension.mp3) | Keys | 0:12 |
| 95 | [Augmented Dream](presets/095-augmented-dream.mp3) | Pad | 0:14 |
| 96 | [Sus2 Pluck](presets/096-sus2-pluck.mp3) | Keys | 0:09 |
| 97 | [Dominant Seventh Keys](presets/097-dominant-seventh-keys.mp3) | Keys | 0:13 |
| 98 | [Half-Diminished Pad](presets/098-half-diminished-pad.mp3) | Pad | 0:12 |
| 99 | [Silent Film Dim7](presets/099-silent-film-dim7.mp3) | Keys | 0:11 |
| 100 | [Sequenced Chord Progression](presets/100-sequenced-chord-progression.mp3) | Sequence | 0:12 |
| 101 | [Resonant Saw Sweep](presets/101-resonant-saw-sweep.mp3) | Lead | 0:05 |
| 102 | [Ring Beat Organ](presets/102-ring-beat-organ.mp3) | Keys | 0:06 |
| 103 | [Code: Cutoff by Hand](presets/103-code-cutoff-by-hand.mp3) | Lead | 0:05 |
| 104 | [Code: Fold by Hand](presets/104-code-fold-by-hand.mp3) | Keys | 0:06 |
| 105 | [Drive Sub](presets/105-drive-sub.mp3) | Bass | 0:05 |
| 106 | [Reese](presets/106-reese.mp3) | Bass | 0:06 |
| 107 | [Acid](presets/107-acid.mp3) | Bass | 0:08 |
| 108 | [Wub](presets/108-wub.mp3) | Bass | 0:05 |
| 109 | [Pluck Bass](presets/109-pluck-bass.mp3) | Bass | 0:05 |
| 110 | [Crush Bass](presets/110-crush-bass.mp3) | Bass | 0:05 |
| 111 | [808 Kick](presets/111-808-kick.mp3) | Percussion | 0:03 |
| 112 | [Snare](presets/112-snare.mp3) | Percussion | 0:10 |
| 113 | [Open Hat](presets/113-open-hat.mp3) | Percussion | 0:09 |
| 114 | [Cowbell](presets/114-cowbell.mp3) | Percussion | 0:03 |
| 115 | [Clap](presets/115-clap.mp3) | Percussion | 0:10 |
| 116 | [Dorian Gaps](presets/116-dorian-gaps.mp3) | Sequence | 0:11 |
| 117 | [Mixolydian Sus2](presets/117-mixolydian-sus2.mp3) | Pad | 0:13 |
| 118 | [Dim7 Harmonic](presets/118-dim7-harmonic.mp3) | Sequence | 0:12 |
| 119 | [Whole Tone Aug](presets/119-whole-tone-aug.mp3) | Pad | 0:07 |
| 120 | [Lydian Numerals](presets/120-lydian-numerals.mp3) | Sequence | 0:14 |
| 121 | [Pulse Chorus](presets/121-pulse-chorus.mp3) | Lead | 0:05 |
| 122 | [Touch FM Lead](presets/122-touch-fm-lead.mp3) | Lead | 0:06 |
| 123 | [Fold Touch](presets/123-fold-touch.mp3) | Lead | 0:05 |
| 124 | [Glide Singer](presets/124-glide-singer.mp3) | Lead | 0:07 |
| 125 | [Event Horizon](presets/125-event-horizon.mp3) | Pad | 0:14 |
| 126 | [Tuned Cloud Cathedral](presets/126-tuned-cloud-cathedral.mp3) | Pad | 0:14 |
| 127 | [Probability Acid Storm](presets/127-probability-acid-storm.mp3) | Sequence | 0:10 |
| 128 | [Inharmonic Bell Garden](presets/128-inharmonic-bell-garden.mp3) | Sequence | 0:11 |
| 129 | [Chaos Fold Lead](presets/129-chaos-fold-lead.mp3) | Lead | 0:06 |
| 130 | [Clangor Choir](presets/130-clangor-choir.mp3) | Pad | 0:14 |
| 131 | [Comb Nebula](presets/131-comb-nebula.mp3) | FX | 0:14 |
| 132 | [Tectonic Sub](presets/132-tectonic-sub.mp3) | Bass | 0:05 |
| 133 | [Harmonic Minor Machine](presets/133-harmonic-minor-machine.mp3) | Sequence | 0:11 |
| 134 | [Pressure Beast](presets/134-pressure-beast.mp3) | Lead | 0:07 |
| 135 | [Carved Fourier Pulse](presets/135-carved-fourier-pulse.mp3) | Sequence | 0:10 |
| 136 | [Total Signal Path](presets/136-total-signal-path.mp3) | FX | 0:14 |
| 137 | [Slow Staircase](presets/137-slow-staircase.mp3) | Keys | 0:06 |
| 138 | [Slow Fold Bloom](presets/138-slow-fold-bloom.mp3) | Lead | 0:05 |
| 139 | [Slow Ringing Stack](presets/139-slow-ringing-stack.mp3) | FX | 0:06 |
| 140 | [Twin Drive Bass](presets/140-twin-drive-bass.mp3) | Bass | 0:06 |
| 141 | [Twin Character Keys](presets/141-twin-character-keys.mp3) | Keys | 0:06 |
| 142 | [Twin Chorus Pad](presets/142-twin-chorus-pad.mp3) | Pad | 0:11 |
| 143 | [Record Loop Dorian](presets/143-record-loop-dorian.mp3) | Sequence | 0:10 |
| 144 | [Record Loop Stack](presets/144-record-loop-stack.mp3) | Sequence | 0:11 |
| 145 | [Broken Chord Pad](presets/145-broken-chord-pad.mp3) | Pad | 0:15 |
| 146 | [One-Finger Min7 Arp](presets/146-one-finger-min7-arp.mp3) | Keys | 0:11 |
| 147 | [Sliding Acid Arp](presets/147-sliding-acid-arp.mp3) | Bass | 0:08 |
| 148 | [Random Bell Arp](presets/148-random-bell-arp.mp3) | Sequence | 0:13 |
| 149 | [Falling Glass Arp](presets/149-falling-glass-arp.mp3) | Keys | 0:13 |
| 150 | [Rolling Octave Bass](presets/150-rolling-octave-bass.mp3) | Bass | 0:09 |
| 151 | [Four-Octave Climber](presets/151-four-octave-climber.mp3) | Lead | 0:10 |
| 152 | [Fold Ladder](presets/152-fold-ladder.mp3) | Lead | 0:11 |
| 153 | [Tuned Tick Arp](presets/153-tuned-tick-arp.mp3) | Percussion | 0:10 |
| 154 | [Arp Cathedral](presets/154-arp-cathedral.mp3) | Pad | 0:13 |
| 155 | [Grain Arp Storm](presets/155-grain-arp-storm.mp3) | FX | 0:13 |
| 156 | [Arp Feedback Engine](presets/156-arp-feedback-engine.mp3) | Sequence | 0:10 |
| 157 | [Beater Kick](presets/157-beater-kick.mp3) | Percussion | 0:03 |
| 158 | [Tuned Snare](presets/158-tuned-snare.mp3) | Percussion | 0:03 |
| 159 | [Marching Ridges](presets/159-marching-ridges.mp3) | Pad | 0:12 |
| 160 | [Mountain Range](presets/160-mountain-range.mp3) | Sequence | 0:14 |

## At the limits

The limits presets (125 to 136 in the preset menu), each played the way it is meant to be heard: a phrase
written for it, or its own sequence, then its tail ([render_limits.py](../docs/demo/render_limits.py)).
These are the clips on the GitHub page. Normalised to -1 dBFS like the preset clips.

| # | Preset | Length |
|---|---|---|
| 125 | [Event Horizon](limits/125-event-horizon.mp3) | 0:24 |
| 126 | [Tuned Cloud Cathedral](limits/126-tuned-cloud-cathedral.mp3) | 0:26 |
| 127 | [Probability Acid Storm](limits/127-probability-acid-storm.mp3) | 0:18 |
| 128 | [Inharmonic Bell Garden](limits/128-inharmonic-bell-garden.mp3) | 0:20 |
| 129 | [Chaos Fold Lead](limits/129-chaos-fold-lead.mp3) | 0:14 |
| 130 | [Clangor Choir](limits/130-clangor-choir.mp3) | 0:21 |
| 131 | [Comb Nebula](limits/131-comb-nebula.mp3) | 0:24 |
| 132 | [Tectonic Sub](limits/132-tectonic-sub.mp3) | 0:17 |
| 133 | [Harmonic Minor Machine](limits/133-harmonic-minor-machine.mp3) | 0:20 |
| 134 | [Pressure Beast](limits/134-pressure-beast.mp3) | 0:19 |
| 135 | [Carved Fourier Pulse](limits/135-carved-fourier-pulse.mp3) | 0:14 |
| 136 | [Total Signal Path](limits/136-total-signal-path.mp3) | 0:23 |

## Samples to load

The limits presets (programs 124 to 135) as one-shots to use as a source: each plays one held
C4 (MIDI 60), dry (no echo, reverb or sequencer), as mono 24-bit FLAC normalised to -1 dBFS
([render_one_shots.py](../docs/demo/render_one_shots.py)). Click LOAD (or drag the file onto
the window), choose Source Sample or Granular, and set ROOT to C4 (60) so it plays in tune.
Seven of them hold the preset's chord on C, so set CHORD Off when you play them back.

| # | Sample | Best as | Length |
|---|---|---|---|
| 124 | [Event Horizon](samples/124-event-horizon-C4.flac) | Granular | 0:11 |
| 125 | [Tuned Cloud Cathedral](samples/125-tuned-cloud-cathedral-C4.flac) | Granular | 0:12 |
| 126 | [Probability Acid Storm](samples/126-probability-acid-storm-C4.flac) | Sample or Granular | 0:06 |
| 127 | [Inharmonic Bell Garden](samples/127-inharmonic-bell-garden-C4.flac) | Sample (a bell) | 0:02 |
| 128 | [Chaos Fold Lead](samples/128-chaos-fold-lead-C4.flac) | Sample or Granular | 0:06 |
| 129 | [Clangor Choir](samples/129-clangor-choir-C4.flac) | Granular | 0:10 |
| 130 | [Comb Nebula](samples/130-comb-nebula-C4.flac) | Granular or Sample | 0:10 |
| 131 | [Tectonic Sub](samples/131-tectonic-sub-C4.flac) | Sample or Granular | 0:06 |
| 132 | [Harmonic Minor Machine](samples/132-harmonic-minor-machine-C4.flac) | Sample or Granular | 0:07 |
| 133 | [Pressure Beast](samples/133-pressure-beast-C4.flac) | Sample or Granular | 0:07 |
| 134 | [Carved Fourier Pulse](samples/134-carved-fourier-pulse-C4.flac) | Sample or Granular | 0:06 |
| 135 | [Total Signal Path](samples/135-total-signal-path-C4.flac) | Granular | 0:09 |

## Recordings made for grains

Five files for Source Granular, each built so that one thing grains can do, and sample playback
cannot, is easy to hear ([grain_sources.py](../docs/demo/grain_sources.py)); the piece
[What only grains can do](granular-demo.mp3) plays them. Mono 24-bit FLAC, -1 dBFS. Set ROOT as
shown. The full settings are in the user manual, under "Five things only grains can do".

| Recording | ROOT | Length | Try |
|---|---|---|---|
| [talking-machine-C3](samples/grains/talking-machine-C3.flac) | C3 (48) | 1.9 s | POS 0%, SCAN +0.20x: five times slower, no lower. SCAN 0, POS 30%: a choir on the "o" |
| [drum-bar-120-C4](samples/grains/drum-bar-120-C4.flac) | C4 (60) | 2.0 s | POS 0%, SCAN +1.00x, SIZE 35 ms, DENS 120, SPRAY 0%: hold a triad, three pitches in one tempo |
| [rising-notes-C4](samples/grains/rising-notes-C4.flac) | C4 (60) | 4.0 s | SCAN 0, POS 44%, SIZE 220 ms: hold one key and raise SPRAY to 100%, and the tune becomes a chord |
| [struck-bell-C4](samples/grains/struck-bell-C4.flac) | C4 (60) | 5.0 s | SCAN 0, POS 1%: the strike, held. POS 90%, SCAN -1.00x: from the ring back to the strike |
| [harmonic-ladder-C3](samples/grains/harmonic-ladder-C3.flac) | C3 (48) | 8.0 s | SCAN 0, SPRAY 1%: POS is a tone control, from 1 harmonic to 32 |

As presets, with the recording and the settings inside ([grain_presets.py](../docs/demo/grain_presets.py)):
download one and choose **Load a preset file...** in the preset menu, or copy it to
Documents/NeonSynth/Presets.

- [Drum Bar One Tempo](samples/grains/presets/Drum%20Bar%20One%20Tempo.neonpreset)
- [Harmonic Ladder](samples/grains/presets/Harmonic%20Ladder.neonpreset)
- [Rising Notes Cloud](samples/grains/presets/Rising%20Notes%20Cloud.neonpreset)
- [Struck Bell Backwards](samples/grains/presets/Struck%20Bell%20Backwards.neonpreset)
- [Struck Bell Held](samples/grains/presets/Struck%20Bell%20Held.neonpreset)
- [Talking Machine Choir](samples/grains/presets/Talking%20Machine%20Choir.neonpreset)
- [Talking Machine Slow](samples/grains/presets/Talking%20Machine%20Slow.neonpreset)
