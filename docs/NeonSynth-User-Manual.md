<!-- github-cover: shown on GitHub only; the PDF build draws its own full-page cover and drops this block -->
<p align="center"><img src="images/cover.png" alt="NeonSynth User Manual cover: the synth's window playing a preset, the four waveforms morphing into each other behind it, the visualizer's mountain landscape below, and the version and release date" width="420"></p>
<!-- /github-cover -->

# NeonSynth User Manual

NeonSynth is a learning synthesizer: a place to hear what a waveform sounds like, see what changes when you shape it, and explore the code that makes it happen. Its oscillator, sample, random, and granular engines provide different starting points for that exploration, with source code available to read, build, and modify ([NeonSynth project](https://github.com/kv244/NeonSynth)).

For sound designers and synthesists, begin with one note and one waveform, without stacked oscillator layers obscuring what you are hearing. For coders, follow the same sound into the C++ implementation, from waveform generation through envelope, filter, and output; the interface and the code become two views of the same instrument ([voice architecture](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthVoice.h)).

**Instrument:** NeonSynth, a project by NeonResearch ([www.neonresearch.id](https://www.neonresearch.id/))  
**Version:** NeonSynth v1.18, updated 28 December 2026 (what earlier versions of the manual added is listed under [Manual history](#manual-history))<br>
**Applies to:** NeonSynth v1.18.3, source tag `v1.18.3`  
**Formats:** VST3 instrument and standalone application; a Windows installer is supplied with each release ([latest release](https://github.com/kv244/NeonSynth/releases/latest)).  
**Volume:** 1 of 2, for sound designers and synthesists; no programming is needed. Volume 2, [The DSP Behind NeonSynth](theory/DSP-Behind-NeonSynth.md), is for programmers: the mathematics, the code, and how to script the plug-in from Python.

### Why I made NeonSynth

During COVID I felt a desperate need to learn something, just to stay sane. I had a background in traditional software development and a long-standing interest in music, so I decided to try my hand at synthesis, with both hardware and soft synths. It wasn't long before I learned that this isn't as easy as it sounds.

The amount of learning is staggering. There is music theory, but there is also digital signal processing (DSP), the maths behind it, and programming frameworks such as JUCE. So I set out on a journey that took a couple of years: a lot of reading about DSP and music, a lot of playing with real synths and MIDI, and in the end I was coding my own filters. Then I thought: why not try something bigger, something that would teach me sound programming from end to end?

That is what brought me to NeonSynth. It is AI-assisted, and given how much there is to learn, I couldn't have accomplished as much in just a few months without that help. But it is not 100% vibe coded: you need to know what you are asking for, and some real thinking went into what you find here.

First and foremost, this is a learning synth. Its purpose is to learn how synthesis is done in code, and to learn JUCE as well: DSP, real-time programming and some advanced C++.

It literally shows you the code it is running, but it is not a toy. It makes some impressive sounds, and it has advanced features, such as the Volterra stage behind CHARACTER, that you rarely find even in established soft synths.

I'm opening it to anybody who wants to play with it, and to anybody who wants to learn sound programming. It's free, and it will always be free. It also comes with solid manuals, which you can download. The synth, its code, the manuals and the DSP explanations together are the theoretical minimum: what you need to start writing your own software that produces, mixes and synthesizes sound.

It's been a fun journey, and I hope you enjoy it as much as I did.

<img src="images/signature.png" alt="Julian's signature" width="220">

**Julian**<br>
*June - December 2026, Bangkok/Singapore/Bucharest*

### About this manual

Each chapter was checked against the source code of a release, and is checked again when a later release changes what it describes. The table gives the release each chapter was last checked against.

Each feature section carries a short tag under its heading, so you can tell what to expect before you start. *(regular)* is what most synthesizers have, such as the oscillator waveforms, the envelope, the filter and the LFO. *(unusual)* is rare elsewhere or distinctive to NeonSynth, such as the SHAPE strip, CHARACTER or the CHORD keys. *(advanced)* needs more theory or practice to use well, such as granular synthesis or LFO FEEDBACK. The tag is a guide to where to begin, not a ranking of quality.

| Last checked against | Chapters |
|---|---|
| v1.18.4 | [The visualizer (Standalone)](#the-visualizer-standalone), [Quick help](#quick-help) (the ? menu), [Keyboard and mouse shortcuts](#keyboard-and-mouse-shortcuts) (F11 and Esc), [Sound-design starting points](#sound-design-starting-points) (the landscape recipe) and [Building from source](#building-from-source) (the JUCE version) |
| v1.18.3 | [ARP: the keys give the pitches](#arp-the-keys-give-the-pitches), [CHORD: one key plays a chord](#chord-one-key-plays-a-chord) (the silent-step mark), [The code panel: the C++ behind a control](#the-code-panel-the-c-behind-a-control) (how it stays and scrolls), [The factory bank](#the-factory-bank) (presets 144 to 157), [Sound-design starting points](#sound-design-starting-points) (the arpeggiator and snare recipes), [What NeonSynth cannot do, and why](#what-neonsynth-cannot-do-and-why), and the [parameter reference](#parameter-reference) (ARP and ARP OCT) |
| v1.18.2 | [The scale lock: KEY and SCALE](#the-scale-lock-key-and-scale) (FIND), [CHORD: one key plays a chord](#chord-one-key-plays-a-chord) (scale-only chords, the new names), [Chord names: what the header line says](#chord-names-what-the-header-line-says), [Scope, spectrum, voices, and meters](#scope-spectrum-voices-and-meters) (the voice lights), [The factory bank](#the-factory-bank) (presets 104 to 123), [Sound-design starting points](#sound-design-starting-points), [Troubleshooting](#troubleshooting) (CHORD), the [parameter reference](#parameter-reference) (Key, Scale and Chord), and [Signal path](#signal-path) (Figure 10 as history), [A/B compare: two versions of the sound](#ab-compare-two-versions-of-the-sound), [Record what you play (Standalone)](#record-what-you-play-standalone), [SLOW: the scope in slow motion](#slow-the-scope-in-slow-motion), [Finding your way around](#finding-your-way-around) (SCANLINES and HOLD moved, the ? menu), [Keyboard and mouse shortcuts](#keyboard-and-mouse-shortcuts), [Sound-design starting points](#sound-design-starting-points) (three recipes), [Troubleshooting](#troubleshooting), [Finding your way around](#finding-your-way-around) (Figure 1, retaken with A/B and the moved SCANLINES and HOLD) |
| v1.18.0 | [The code panel: the C++ behind a control](#the-code-panel-the-c-behind-a-control) (in [Output and visual feedback](#output-and-visual-feedback)), [Presets](#presets) (the factory bank, presets 102 and 103), [Finding your way around](#finding-your-way-around) (the display's tab row, and [Update check (Standalone)](#update-check-standalone)), [Getting started](#getting-started) ([Install the Windows release](#install-the-windows-release), the installer's not-code-signed notice), [Keyboard and mouse shortcuts](#keyboard-and-mouse-shortcuts) (the code panel), [Learning through the source code](#learning-through-the-source-code) |
| v1.17.3 | [Sculpting a waveform](#sculpting-a-waveform) ([The SHAPE strip](#the-shape-strip), HEARD and Figure 22), [Output and visual feedback](#output-and-visual-feedback) (the SCOPE's caption, apart from the code panel), the signal-flow Figures 10 and 20 (the HEARD and SCOPE markers) |
| v1.17.1 | [Finding your way around](#finding-your-way-around) (Figure 1 and [Quick help](#quick-help)) |
| v1.17.0 | [Step sequencer](#step-sequencer) (CHORD STEPS), [Sound-design starting points](#sound-design-starting-points), [Troubleshooting](#troubleshooting) (CHORD) |
| v1.16.5 | [Getting started](#getting-started), [Finding your way around](#finding-your-way-around) (apart from Figure 1 and Quick help), [Feedback](#feedback-a-sound-that-plays-itself) (LFO FEEDBACK), [Movement: sounds that change by themselves](#movement-sounds-that-change-by-themselves), [Technical reference](#technical-reference), including the [parameter reference](#parameter-reference) |
| v1.16.2 | [Movement: LFO, pitch bend and mod wheel](#movement-lfo-pitch-bend-and-mod-wheel) (aftertouch), [Step sequencer](#step-sequencer) (CHORD on the keys; the step keys since v1.16.1), [Saving, automation, and MIDI](#saving-automation-and-midi) (MIDI learn) |
| v1.16.1 | [Playing: HOLD, GLIDE and LEGATO](#playing-hold-glide-and-legato) (velocity) |
| v1.15.1 | [Space: chorus, echo and reverb](#space-chorus-echo-and-reverb) (the reverb; the chorus and echo since v1.15.0) |
| v1.15.0 | [Shaping a sound](#shaping-a-sound) (the PITCH tab) |
| v1.14.0 | [Feedback: a sound that plays itself](#feedback-a-sound-that-plays-itself), apart from LFO FEEDBACK |
| v1.13.0 | [Learning by listening](#learning-by-listening), [Choosing a sound source](#choosing-a-sound-source), [Sculpting a waveform](#sculpting-a-waveform), [Fourier: hearing the harmonics](#fourier-hearing-the-harmonics), [Sidebands and memory](#sidebands-and-memory), [Sample playback](#sample-playback), [Granular synthesis](#granular-synthesis), [Output and visual feedback](#output-and-visual-feedback), [Troubleshooting](#troubleshooting) |

What the project's checks confirm on every build:

- **The manual itself:** the manual check confirms that the manual names the version it ships with and that every link, image and section reference in it resolves; the integrity check confirms that every parameter is named in the manual and has a row in the [parameter reference](#parameter-reference), and that the factory bank table lists exactly the presets in the code.
- **Old sounds stay the same:** each release starts its new controls at neutral settings, and the compare test renders a fixed set of sessions and the factory bank through the previous release and the new one and requires them to be identical sample for sample. For v1.17.1: nothing in the sound changed, and the sessions and the factory bank render bit-identically to v1.17.0. For v1.17.0: with STEPS unlit, the sessions and the 59 earlier factory presets render as v1.16.5 does, and the 41 new presets must render the same twice. New features have test programs of their own (for v1.17.0: CHORD on the sequencer's steps and the step keys, slides between chords included; for v1.16.5: the grain controls, the GRAIN page, the step chance, measured over 10,000 cycles, and LFO FEEDBACK; for v1.16.2: aftertouch, CHORD and MIDI learn).
- **The factory bank:** each of the 160 factory presets loads, renders below −6 dBFS, under the output soft clipper, and ends in silence.
- **The recipes:** every recipe in the sound-design chapter was rendered through the plugin to confirm that it sounds, releases cleanly to silence and stays clear of the soft clipper: the first six through v1.6.0, the wind recipe through v1.9.0, and the later ones through the release that added them.
- **The plugin:** the release workflow runs pluginval at strictness 10 on the VST3 before it publishes.

This is not a certification of compatibility with every audio device or DAW.

Each figure is labelled by how it was made: **Actual application capture** (a screenshot of the running instrument, with numbered callouts added), **Plot derived from rendered audio** (measured from sound the plugin produced, with the settings stated), or **Explanatory schematic** (a drawing that explains an idea and is not a measurement). How to regenerate them is in [figures/README.md](figures/README.md).

The sound-design settings are starting points to set by hand; most of them are also in the factory bank (see [Presets](#presets)). Begin at a low listening level and adjust by ear.

## What's new in this version

Each release adds its entry at the top of this section; the full history, fixes and internal changes included, is in the [CHANGELOG](https://github.com/kv244/NeonSynth/blob/master/CHANGELOG.md).

### v1.18.3

- **Arpeggiator.** A new **ARP** menu in the pattern row plays the keys you hold one at a time: the sequencer's pattern gives the rhythm and your keys give the pitches. Choose Up, Down, Up-Down, Down-Up, As played or Random, and repeat the notes over up to four octaves with **ARP OCT**. It needs no RUN, works with CHORD (one key, one arpeggio) and with HOLD (keys keep adding up), and it is off at first. See [ARP: the keys give the pitches](#arp-the-keys-give-the-pitches).
- **Twelve new factory presets** (programs 144 to 155) play the arpeggiator: hold keys and listen. Three of them, Arp Cathedral, Grain Arp Storm and Arp Feedback Engine, stack as many stages as they can. See [The factory bank](#the-factory-bank).
- **Two drums** (programs 156 and 157, so the bank now holds 158): **Beater Kick** and **Tuned Snare**, an acoustic-style pair played from the keys, with a recipe, [A snare with a tuned drum](#a-snare-with-a-tuned-drum).
- **Three arpeggiator recipes** in [Sound-design starting points](#sound-design-starting-points): [Broken-chord pad](#broken-chord-pad), [One-finger chord arp](#one-finger-chord-arp) and [Acid arp from slides](#acid-arp-from-slides).
- **Silent steps are marked.** With STEPS lit, a step that is on but whose fixed chord has a note outside SCALE is drawn in red, its note struck through, with **SILENT** under it, and resting the mouse on it says why. See [CHORD: one key plays a chord](#chord-one-key-plays-a-chord).
- **The code panel stays.** It no longer fades after 2.5 seconds: it stays until you press **Esc** or click the **x** in its corner, and the wheel and a scroll bar move through the whole source file around the lines. See [The code panel: the C++ behind a control](#the-code-panel-the-c-behind-a-control).
- **Mouse-over hints** are set in slimmer, left-aligned type in bright green, and they zoom with the window. SCOPE, SPECTRUM, HARMONICS, the three displays and the Save window's name field, which had none, now have one.
- **Two new listening exercises:** one that makes CHARACTER [easy to hear](#listening-exercise-hear-character-clearly), and one for [the LFO](#listening-exercise-hear-the-lfo-clearly). The factory preset Bitecrushed Lead has a corrected description: its CHARACTER is subtle.
- **Fixes in the sound.** A note at SUSTAIN 0% now frees its voice when its key goes up, and a → DELAY comb that is still ringing rings on without a click. The comb's ring now falls 60 dB a second, so presets with → DELAY ring longer after the key. Raising REVERB MIX from 0 no longer replays the old room; SUSTAIN moved to 100% during the decay and AT → AMP moved on a held note no longer jump or click; the length of the tail that the DAW is told includes the echo's last repeat at FEEDBACK 0%; and raising ECHO MIX from 0 no longer costs a burst of CPU. The default sound is unchanged.
- **Two stuck notes fixed.** A key pressed again after CHORD was switched off while HOLD kept its chord, and the chord of a step key or step that SCALE had kept silent when STEPS was then switched off, could go on sounding. Neither does now.
- **With ARP off, the keys, the pattern and the step keys work as before.**

### v1.18.2 "Harmonies"

- **The header names the chord you hold.** With CHORD Off, the line under the voice lights names the keys your hand is holding, for example `Am7: A3 C4 E4 G4   vi7 in C Major`: the chord, its notes, and, with SCALE on, its roman numeral and key. An inversion is written as a slash chord (`Am7/C`), and a note outside SCALE is amber, with a line such as `Db Ab not in F Major`. Names are spelled for the key, with flats in F, B♭, E♭, A♭ and D♭ major and the scales built on the same notes. See [Chord names: what the header line says](#chord-names-what-the-header-line-says).
- **The voice lights show the scale.** A lit voice whose note is outside SCALE is amber, and note names are spelled for the key (Bb3 in F Major). See [Scope, spectrum, voices, and meters](#scope-spectrum-voices-and-meters).
- **FIND.** A new button to the right of UNDO. Hold some notes, press FIND, and a 12 × 12 map lights every scale and key that has all of them; a click on a lit cell sets KEY and SCALE and refills the steps. See [FIND: which scales have these notes](#find-which-scales-have-these-notes).
- **Scale-only chords.** With SCALE on and a fixed CHORD type, a key or a sequencer step whose chord has a note outside the scale is **silent**, and the header says so in amber. Diatonic always fits, and with SCALE Off nothing changes. CHORD types that the scale cannot make on any root are greyed in the menu. **This changes the sound of an older session or preset that combines a fixed CHORD with SCALE on:** notes outside the scale that used to play are now silent. See [CHORD: one key plays a chord](#chord-one-key-plays-a-chord).
- **Clearer names.** The CHORD menu now reads Off, Diatonic, Major triad, Minor triad, Dim triad, Aug triad, Sus2, Sus4, Dom 7, Major 7, Minor 7, Min7b5, Dim 7 and Add 9, so "Major triad" cannot be taken for SCALE's Major. Only the text changed: every stored choice is the same one. A host or DAW now lists the parameters as **Key** and **Scale** (they were Sequencer Key and Sequencer Scale); their IDs are unchanged, so automation and sessions keep working. In Python with pedalboard the attributes are `key` and `scale`; the old attribute names sequencer_key and sequencer_scale no longer exist.
- **20 new factory presets** (programs 104 to 123): eleven Bass and Percussion sounds that show how one waveform is built, five that teach scale-only chords and the header's names, and four Leads. See [The factory bank](#the-factory-bank).
- **Four new recipes** in [Sound-design starting points](#sound-design-starting-points): [Rhythm from silence: scale-only chords](#rhythm-from-silence-scale-only-chords), [Find the key of a chord you like: FIND](#find-the-key-of-a-chord-you-like-find), [Whole-tone shimmer](#whole-tone-shimmer) and [One chord in four inversions: Dim 7 in harmonic minor](#one-chord-in-four-inversions-dim-7-in-harmonic-minor). Two older recipes now say to set SCALE Off before a fixed CHORD type.
- **Corrections to the documentation.** The signal-path Figure 10 is labelled as history, with what it leaves out; the repository links point at the current release's files, and only the two links that belong to Figure 10's own v1.15.0 drawing keep that tag; the companion book's Lab 19 now says that HEARD, not SHAPE, shows ring modulation and FM, and its section on rendering from Python says exactly when two renders are identical.
- **Presets that play a fixed chord load with SCALE off.** A preset with a fixed CHORD type and no KEY or SCALE of its own now turns SCALE off when it loads, so it plays as it was made and none of its keys fall silent. See [The scale lock: KEY and SCALE](#the-scale-lock-key-and-scale).
- **Easier to read.** This manual and the companion book share one typeface (STIX Two Text) at 11 points and one teal, and both PDFs print at full size.
- **Twelve limits presets** (programs 124 to 135): each stacks as many stages as it can and still plays as music; Figure 24 shows them as spectrograms. See [The limits presets, seen](#the-limits-presets-seen). The repository's demos/samples folder holds them as twelve one-shots to load as a Sample or Granular source (see [Sample playback](#sample-playback)).
- **A/B compare.** Three buttons right of SAVE in the preset bar: **[A]**, **[B]** and a copy button that reads **[A>B]** (or **[B>A]** while B is heard). Click B and NeonSynth copies the sound you hear into B; change B, then click A and B to hear the two versions of the whole sound, pattern included. NeonSynth plays the louder one a little quieter, so that you judge the sound and not the level. Nothing is saved with the session. See [A/B compare: two versions of the sound](#ab-compare-two-versions-of-the-sound).
- **Record what you play (Standalone only).** The **?** menu gains **Record what you play...**. A strip over the logo shows the take; it starts with your first note or the sequencer's start, holds up to 1:00, keeps the release tail, and a save dialog writes a 24-bit WAV to Documents/NeonSynth/Recordings, with the preset beside it if you leave **Save the preset too** ticked. See [Record what you play (Standalone)](#record-what-you-play-standalone).
- **SLOW.** A **[SLOW]** button on the SCOPE view draws the cycle a voice plays, filter and all, once per RATE (1 to 20 times a second) as a bright trace with a beam, so you can watch FOLD, CHOP, RING and the filter work. PAUSE, STEP and PIN hold a cycle still and keep a reference to compare with. See [SLOW: the scope in slow motion](#slow-the-scope-in-slow-motion).
- **Two controls moved.** **HOLD** sits a little to the right in the header, and **SCANLINES** is now at the right end of the display's tab row, beside **[CODE]**; neither works differently. See [Finding your way around](#finding-your-way-around).
- **Eight new factory presets** (programs 136 to 143, so the bank now holds 144): three SLOW studies, three A/B twins and two sequences made to record. See [The factory bank](#the-factory-bank).
- **Three new recipes** in [Sound-design starting points](#sound-design-starting-points): [Record a pattern, freeze it into a pad](#record-a-pattern-freeze-it-into-a-pad), [Learn one control with A/B](#learn-one-control-with-ab) and [Watch FOLD, CHOP and the filter in slow motion](#watch-fold-chop-and-the-filter-in-slow-motion).
- **Publisher.** NeonSynth is published by NeonResearch: the installer's default folder and the VST3 manufacturer name change, and the plug-in ID does not. See [Install the Windows release](#install-the-windows-release).
- **Everything else sounds as it did:** no new host parameter, and sessions and presets render as before, except those that combine a fixed CHORD with SCALE on. A/B's level match acts only while B holds a sound.

### v1.18.0 "Show me the code"

- **The code panel.** While you move a control, a panel over the bottom of the display shows the few lines of C++ behind it, with the live value filled in as a C++ literal (35% shows as `0.35f`), and a link to those lines on GitHub at the release tag. **[CODE]** at the right end of the display's tab row switches it on and off; it is on by default and saved with the session. Host automation, preset loads, the LFO and envelopes and the sequencer never show it. Every host parameter has an entry. See [The code panel: the C++ behind a control](#the-code-panel-the-c-behind-a-control) and the [shortcuts](#keyboard-and-mouse-shortcuts).
- **Two new factory presets** to watch it with: Code: Cutoff by Hand (program 102) and Code: Fold by Hand (103). See [The factory bank](#the-factory-bank).
- **The companion book grows.** Volume 2, [The DSP Behind NeonSynth](theory/DSP-Behind-NeonSynth.md), gains Chapter 21, "Programming NeonSynth from Python", and a Fourier series table (Table M3.1). This manual is Volume 1. See [Learning through the source code](#learning-through-the-source-code).
- **Also in this release, from earlier work:** the Standalone's [update check](#update-check-standalone) (a background request at start for the latest release, a strip to download, skip or hide, and a ? menu to switch it off or check now; the plug-in never goes online); the installer's Welcome-page notice that it is not code-signed yet, with the SmartScreen and SHA-256 paragraph in [Install the Windows release](#install-the-windows-release); and the *(regular)*, *(unusual)* and *(advanced)* tags under each feature heading, explained in [About this manual](#about-this-manual).
- **Nothing changes in the sound:** no new controls and no new parameter, and sessions and the existing presets render exactly as they did in v1.17.3.

### v1.17.3 "Heard"

- **The SHAPE strip now draws two lines.** The faint one, named SHAPE in a small legend at the top right, is the cycle you built, as before. The bright one, named **HEARD**, is one cycle of what the lowest sounding voice actually plays: after RING (at its MIX), the envelope (times velocity), DRIVE and the FILTER (at its mix), and AT -> AMP, and before the voice's pan. It is drawn at true scale, so the envelope, velocity, drive and resonance show as real changes of size. See [The SHAPE strip](#the-shape-strip) and [Listening exercise: watch the heard line](#listening-exercise-watch-the-heard-line).
- **It moves with the sound:** HEARD updates about 30 times a second, lined up by the oscillator's phase, so the same place along the strip is the same point of the cycle in both lines. With RING at a RATIO that is not a whole number, each cycle differs, and fading copies of the last few cycles show the beat.
- **The scope has a caption:** "OUTPUT: all voices, after CHARACTER, FX and GAIN", because the scope shows everything HEARD leaves out. See [Scope, spectrum, voices, and meters](#scope-spectrum-voices-and-meters).
- **Two new recipes** in [Sound-design starting points](#sound-design-starting-points): [Watch a filter sweep shape the cycle](#watch-a-filter-sweep-shape-the-cycle) and [See the ring's beat](#see-the-rings-beat).
- **Not in this version:** HEARD does not include CHARACTER, the LFO's tremolo, the effects or GAIN, because they act on all voices added together, and it is not shown for the Sample and Granular sources.
- **Two new factory presets** to watch it with: Resonant Saw Sweep (program 100) and Ring Beat Organ (101). See [The factory bank](#the-factory-bank).
- **Nothing changes in the sound:** no new controls and nothing new in a saved session, and sessions and the existing presets render exactly as they did in v1.17.2.

### v1.17.2 "Favourites"

- **Favourite presets.** A heart on the preset bar marks the current preset as a favourite; the preset menu lists FAVOURITES at the top, and the **Favourites only** switch makes **<** and **>** step through favourites only. The list is kept in a text file shared by every copy of NeonSynth, so a favourite is the same in every instance and DAW. See [Favourites](#favourites).
- **Nothing changes in the sound:** sessions and presets render exactly as they did in v1.17.1.

### v1.17.1 "Upkeep"

- **The ? button now opens this manual.** The separate help page is gone. NeonSynth opens the PDF installed beside the Standalone when it finds one, and the manual on GitHub when it does not. See [Quick help](#quick-help).
- **Hints stay:** every control still shows its hint when you rest the pointer on it, and **Esc** still cancels a MIDI learn that is waiting.
- **One companion book:** the DSP book and the Mathematical Compendium are now one book, The DSP Behind NeonSynth, with the mathematics as its Part I. There is no separate Compendium PDF any more.
- **Nothing changes in the sound:** no new controls, presets or sounds, and sessions render exactly as they did in v1.17.0.

### v1.17.0 "The factory library"

- **41 new factory presets** (programs 59 to 99), so the bank now holds 100. Almost every control and menu choice now has a preset that makes it heard: the CHORD types, the LFO's Square, Saw and Random shapes and all its synced divisions, the PITCH envelope rising, slow and as a click, the sequencer's rates, SWING, its own TEMPO, the Replace and Transpose modes with HOLD and seven more scales, the sample's loop modes, the Notch filter, the four remaining CHARACTER sets, the echo on its own clock and the VEL beside FEEDBACK. See [The factory bank](#the-factory-bank).
- **CHORD STEPS:** a **STEPS** button beside the CHORD menu. Lit, every step of the pattern and every step key (Q to I, A to K) plays the chord with its own note as the root, and a slide moves each voice of one chord to its counterpart in the next; the header names the pattern's chord. Unlit, the default, CHORD acts on the MIDI keyboard only, as in v1.16.2. See [CHORD](#chord-one-key-plays-a-chord).
- **New recipes** in [Sound-design starting points](#sound-design-starting-points), from [One finger, many harmonies: CHORD](#one-finger-many-harmonies-chord) to [Sequenced chord progression](#sequenced-chord-progression), each the settings of one of the new presets written out by hand.
- **The [GRAIN] tab** dims while the source is not Granular, like the other controls that belong to one source; it still opens the page.
- **A fix:** in Transpose mode with HOLD on, a seventeenth latched key now replaces the oldest one instead of being ignored.
- **Not in this version:** favourite presets (planned for v1.17.2), and CHORD inversions and voicings.
- **Everything else sounds as it did:** with STEPS unlit, sessions and presets from v1.16.5 render identically.

### v1.16.5 "Movement"

- **A GRAIN page,** the fourth tab (**[GRAIN]**, or **Ctrl+4**), for the Granular source: a large view of the sample with the grains in it, a strip that shows where each grain lands between left and right, and four new controls. **SIZE SPREAD** gives each grain its own length and **PAN SPREAD** its own place in the stereo field. **FREEZE** holds the cloud's scan head where it is (POS still moves it). **SCAN SYNC** makes SCAN a note length: the time the head takes to cross the sample, to the tempo. At 0 and off the cloud is as before. See [Movement: sounds that change by themselves](#movement-sounds-that-change-by-themselves).
- **A chance on every step:** hold **Alt** (or **Ctrl**, **Cmd** on a Mac) and drag a step up or down to set how often it plays, from 0 to 100%. Each time the step comes round the chance is drawn again; the draws start from the transport's position, so a render from the same place repeats. At 100%, the default, a step plays as it always did. See [Chance: a step that plays sometimes](#chance-a-step-that-plays-sometimes).
- **LFO FEEDBACK:** a knob on the FEEDBACK page, from −100% to +100%, that lets the LFO swell and thin the three feedback routes together. At 0 it does nothing. See [LFO FEEDBACK: the loop that breathes](#lfo-feedback-the-loop-that-breathes).
- **Five new factory presets** (programs 54 to 58): Frozen Choir, Tempo Cloud, Generative Bells, Broken Arp and Breathing Feedback. New recipes for the same ideas are in [Sound-design starting points](#sound-design-starting-points).
- **The header** has a fourth tab, so the preset name box is a little narrower than before and the voice lights a little smaller; a long preset name is cut off with dots sooner.
- **Not in this version:** a chance for the steps of the SHAPE strip's CHOP pattern, PAN SPREAD and SIZE SPREAD for the Sample source, and a way to choose the seed of the chance draws.
- **Everything else sounds as it did:** with SIZE SPREAD, PAN SPREAD and LFO FEEDBACK at 0, FREEZE and SCAN SYNC off and every step at 100%, sessions and presets from v1.16.2 render identically.

### v1.16.2 "Hands: aftertouch, CHORD and MIDI learn"

- **Aftertouch:** the MODULATION panel has two tabs now, **LFO** (as before) and **TOUCH**. Pressing a held key harder can open the filter (**AT → CUTOFF**), swell the level (**AT → AMP**) and add vibrato (**AT → VIBRATO**); a **PRES** bar shows the last pressure received. At 0 each route is skipped, so nothing changes until you turn one up. See [Aftertouch: press a held key](#aftertouch-press-a-held-key).
- **CHORD:** a new menu in the sequencer's pattern row, beside KEY and SCALE. With a chord type chosen, one key plays the whole chord on its root; **Diatonic** plays the triad that belongs to the key in your KEY and SCALE. The header shows what is playing, for example "Cmaj7: C3 E3 G3 B3". See [CHORD: one key plays a chord](#chord-one-key-plays-a-chord).
- **MIDI learn:** right-click any control, choose **LEARN** and move a knob or fader on your controller; from then on it moves that control. The mapping is saved with the session, and **Load MiniLab 3 map** sets up Arturia's factory controls in one step. See [MIDI learn: map a knob to a control](#midi-learn-map-a-knob-to-a-control).
- **Three new factory presets** (programs 51 to 53): Pressure Swell, Minor Seventh Stabs and Dorian Organ Chords. **Swelling Brass Pad** (27) gained AT → CUTOFF and AT → VIBRATO, which change nothing without aftertouch.
- **Not in this version:** CHORD inversions and voicings, sequencer steps as chord roots, and MPE (a pressure of its own for each finger on an MPE controller).
- **Everything else sounds as it did:** with the three AT knobs at 0 and CHORD Off, sessions and presets from v1.16.1 render identically.

### v1.16.1 "Playing: velocity and step keys"

- **Velocity response:** how hard you strike a key can now change more than the loudness. The **VEL** knob beside AMP sets how much velocity changes the level (100%, the default, as before; 0, every note equally loud), and four more VEL knobs, each beside its destination, let harder notes raise the FM INDEX, the fold's DRIVE, the pitch envelope's AMOUNT and the FEEDBACK routes (or lower them, below 0). At their defaults nothing changes. See [Velocity: how hard you play](#velocity-how-hard-you-play).
- **Step keys:** the computer keyboard plays the sequencer's steps. **Q W E R T Y U I** play steps 1 to 8 and **A S D F G H J K** steps 9 to 16, each its step's note for as long as you hold the key, so you can try a pattern's notes by hand before you run it. See [Try the steps on the computer keyboard: step keys](#try-the-steps-on-the-computer-keyboard-step-keys).
- **Two new factory presets** (programs 49 and 50): Touch FM Keys and Accent Fold Bass.
- **Everything else sounds as it did:** with the AMP VEL at 100% and the other VEL knobs at 0, sessions and presets from v1.15.1 render identically.

### v1.15.1 "Space: reverb"

- **A reverb,** the third effect, on the FX page after ECHO: **SIZE** sets the room, from 0.4 s to 6 s for the sound to fall 60 dB, **DAMPING** how much sooner the highs die than the lows, and **MIX** how loud the room is. At MIX 0 it costs nothing. See [REVERB: SIZE, DAMPING, MIX](#reverb-size-damping-mix).
- **Three new factory presets** (programs 46 to 48): Hall Pad, Damped Room Keys and Swell Echo Wash.
- **Everything else sounds as it did:** with every MIX at 0, sessions and presets from v1.15.0 render identically.

### v1.15.0 "Space"

- **A new chapter, [Space: chorus and echo](#space-chorus-echo-and-reverb),** for the first effects: they act on all the voices together, after CHARACTER and before GAIN, on a new **FX** page.
  - **CHORUS** (RATE, DEPTH, MIX) adds two copies of the sound, each delayed by a few milliseconds that keep changing: thicker and wider, as an ensemble of players is.
  - **ECHO** repeats the sound: every **TIME** milliseconds, or with **SYNC** every note length of the tempo (1/2 to 1/16, dotted and triplet). **FEEDBACK** sets how many repeats, **TONE** how fast they darken, **PING-PONG** sends them left and right in turn, and **MIX** how loud they are.
  - **REVERB** is on the page, dimmed: it arrives in v1.15.1.
- **A pitch envelope** on the ENVELOPE panel's new **PITCH** tab: each note starts **AMOUNT** semitones away (up to 48 either way) and falls back to its pitch over **DECAY**. It makes the drop of a kick drum, a tom or a laser. See [PITCH: a drop at the start of each note](#pitch-a-drop-at-the-start-of-each-note).
- **Pages:** a third tab, **[FX]** (or **Ctrl+3**). See [Pages: PLAY, FEEDBACK and FX](#pages-play-feedback-fx-and-grain).
- **Five new factory presets** (programs 41 to 45): Analog Kick, Laser Zap, Dub Chord, Chorused Strings and Pitch-Drop Tom. Three earlier presets were changed on purpose, as asked: **Tubular Bells** (24) now has a soft ping-pong echo, and **Orchestra Hit** (26) and **Swelling Brass Pad** (27) a chorus. See [The factory bank](#the-factory-bank).
- **The SHAPE strip explains itself:** after you chop a step while OVERTONE is 0%, it says to turn OVERTONE up to hear the chop; with the Random source and DRAW on, it says that DRAW does nothing there and that clicks chop. See [What a click in the strip does](#what-a-click-in-the-strip-does-and-when-you-hear-it), with four examples.
- **Fixed:** on Windows, choosing a KEY or SCALE from its menu could set it without filling the steps with the scale. Choosing from the menu now always fills them, also when you pick the scale already shown (UNDO puts the old notes back).
- **Fixed:** with → DELAY on, the tail NeonSynth reports to the DAW now includes the comb's ringing, so an offline render no longer cuts it short. The tail also covers the echo's repeats (see [ECHO](#echo-time-or-sync-feedback-tone-ping-pong-mix)).
- **Everything else sounds as it did:** with every MIX and AMOUNT at 0, sessions and presets from earlier versions render identically.

### v1.14.0 "Feedback"

- **A new chapter, [Feedback: a sound that plays itself](#feedback-a-sound-that-plays-itself),** for the voice's feedback loop: each voice can send its own filtered output back into itself, so the sound moves and rings on its own.
  - **→ PITCH** swings the oscillator's phase with the voice's output (self-FM): edge and growl, then roughness.
  - **→ FOLD** pushes the fold's DRIVE up on one half of each wave and down on the other, so the fold changes from cycle to cycle: a growl.
  - **→ DELAY** sends it round a short delay tuned to the note, back into the filter: a comb that rings like a plucked string. **TUNE** sets the delay as a multiple of the note's period.
- **Pages:** the window has two pages now, **PLAY** and **FEEDBACK**, chosen with the new tabs in the header (or **Ctrl+1** and **Ctrl+2**). FEEDBACK holds the four new knobs and a live picture of the loop; SOURCE, the scope, OUTPUT and the SEQUENCER stay on both. See [Pages: PLAY and FEEDBACK](#pages-play-feedback-fx-and-grain).
- **Five new factory presets** (programs 36 to 40): Self-Oscillating Bell, Feedback Growl, Tuned Comb Pluck, Fold Scream and Breathing Drone. See [The factory bank](#the-factory-bank).
- **Everything else sounds as it did:** with the three feedback amounts at 0, sessions from earlier versions render identically.
- **For builders:** the editor's tests are split into smaller programs and checked against reference screenshots. See `docs/DEVELOPMENT.md`.

### v1.13.0 "Sidebands and memory"

- **A new chapter, [Sidebands and memory](#sidebands-and-memory),** for three new sound stages:
  - **RING** (a tab beside SHAPE in the SOURCE panel) multiplies each voice by a sine carrier, which splits every harmonic into a pair: whole-number ratios stay musical, the others ring like bells and metal. It works on all four sources. **TRACK** off holds the carrier at a fixed frequency (HZ), so every note gets the same metallic colour.
  - **INDEX**, on the same tab, uses that carrier for FM (phase modulation, as Yamaha's FM synths do) on the Oscillator and Random sources, CUSTOM included: the sideband levels follow the Bessel functions exactly.
  - **CHARACTER** (in the OUTPUT panel) is a nonlinear stage with memory after the voices are summed: six Volterra kernel sets, adapted from VolterraFilter, each colouring low and high notes differently. **MIX** blends it in; at 0 it is off.
- **Drawn CHOP depths:** drag over the SHAPE strip to give each of CHOP's 16 steps its own depth, so one cycle can hold a ramp or a staircase. A click still toggles a step; double-click resets.
- **The scale lock fills the pattern:** choosing a SCALE or KEY writes the scale's notes into the 16 steps, rising from octave 3 (UNDO puts the old notes back). See [Step sequencer](#step-sequencer).
- **The voice lights show the note** each voice is playing (C#4, A2 …), and the readout says how many voices can play (16 V, or MONO).
- **Every control has a hint** when you rest the pointer on it.
- **Twelve new factory presets** (programs 24 to 35), from Tubular Bells and an orchestra hit to FM pianos, a ring-modulated clang and a gated CHOP ramp. See [The factory bank](#the-factory-bank).
- **Everything else sounds as it did:** with MIX and INDEX at 0 and CHARACTER's MIX at 0, sessions from earlier versions render identically.
- **For hosts and scripts:** "Output Gain (dB)" is now called "Output Gain", with dB as its unit; automation and sessions are unaffected (they use its ID), and Python scripts still read it as output_gain_db. CHARACTER reports 60 samples of latency to the host while its MIX is above 0.

### v1.12.0 "Fourier"

- **A new chapter, [Fourier: hearing the harmonics](#fourier-hearing-the-harmonics),** with three new switches above the SHAPE strip, for the Oscillator source:
  - **NAIVE** switches band-limiting off, so you hear aliasing; the SPECTRUM marks in red where the folded harmonics land.
  - **CUSTOM** plays a wave built from up to 32 harmonics, which you set as bars in the new **HARMONICS** view. Presets give the textbook waves, **BUILD** adds the harmonics one at a time, and **ZERO PHASE** shows that the ear ignores phase. **HARMONICS** sets how many play and can be automated.
  - **DRAW** lets you draw one cycle in the SHAPE strip; it plays as its first 32 harmonics, clean at any pitch.
- **Granular:** a grain whose pitch JITTER raises it past a band-limit now reads the next band-limited copy of the sample, so it no longer aliases; SIZE and DENSITY glide over 20 ms when you turn or automate them, instead of stepping the level. Sessions that never move them during a note, or use no JITTER, sound as before.
- **Eight new factory presets** (programs 16 to 23) show the new switches: Drawbar Organ, Square Ladder, Octave Stack, Hollow Reed, Phase Matters, Aliased Arcade, Vowel Ah and Fold-back Siren. See [The factory bank](#the-factory-bank).
- **Everything else sounds as it did:** with the three switches off, sessions from earlier versions render identically.
- **For builders:** the code is now C++20, and rebuilds after an edit are two to three times faster (precompiled JUCE headers, the mold linker). See [Building from source](#building-from-source).

### v1.11.1

- **Nothing you hear or see changes,** with one exception: on the Granular source, a grain whose pitch is raised while it plays (pitch bend, vibrato, the LFO on pitch, or a glide up) so far that it would read past the end of the sample now ends there. Before, how it ended depended on the audio block size, so the same session could sound slightly different in two DAWs. Only notes bent up near the very end of a sample are affected. See [Pitch bend and mod wheel](#pitch-bend-and-mod-wheel).
- **Licence and warranty:** the fine print at the end of this manual now follows the AGPL-3.0-only licence the project uses, including its own no-warranty terms.
- **For builders:** CMake now downloads JUCE by itself when you do not point it at a copy, and the plugin and its tests build about five times faster. See [Building from source](#building-from-source).

### v1.11.0 "Playing"

- **HOLD** keeps keyboard notes sounding after you let go, until you switch it off; in Transpose mode it latches the key, so the pattern plays on. See [Playing: HOLD, GLIDE and LEGATO](#playing-hold-glide-and-legato).
- **GLIDE** slides each new note from the last one in a set time, and **LEGATO**, with one voice, makes overlapping keys glide without a new attack.
- **The step sequencer** gains a pattern LENGTH of 1 to 16 steps, TIE and SLD (slide) on each step, a KEY and SCALE lock, note entry from the keyboard (ENTER), pattern TOOLS, and UNDO. The velocity bar of each step can be dragged: velocity is the accent. See [Step sequencer](#step-sequencer).
- **Presets:** a preset bar in the header, your own presets in Documents/NeonSynth/Presets, and 46 factory presets, which are also the DAW's program list. See [Presets](#presets).
- **Changed:** a synced LFO set in bars follows the DAW's time signature (in 3/4 a bar is three beats), so such a session in a project that is not in 4/4 sounds different from v1.10. With fewer than 16 voices, the voice taken when all are busy is now the right one (a note held by the sustain pedal is no longer taken first).
- **Fixed:** Esc closes the help page in DAWs that keep the key to themselves; the internal clock no longer drifts by a sample with very small audio blocks.
- **The window:** the header, the MODULATION panel and the sequencer gained controls (Figures 1 and 8 show the v1.11.0 window); every other panel is where it was.

Earlier versions: [CHANGELOG](https://github.com/kv244/NeonSynth/blob/master/CHANGELOG.md).

## Contents

- [Why I made NeonSynth](#why-i-made-neonsynth)
- [What's new in this version](#whats-new-in-this-version)
- [Getting started](#getting-started)
  - [Install the Windows release](#install-the-windows-release)
  - [Make your first sound without a MIDI keyboard](#make-your-first-sound-without-a-midi-keyboard)
  - [Play from a MIDI controller](#play-from-a-midi-controller)
  - [Use NeonSynth in a DAW](#use-neonsynth-in-a-daw)
- [Learning by listening](#learning-by-listening)
  - [One sound source per voice, not one note at a time](#one-sound-source-per-voice-not-one-note-at-a-time)
  - [Listening exercise: meet the four waveforms](#listening-exercise-meet-the-four-waveforms)
  - [Listening exercise: hear what a filter removes](#listening-exercise-hear-what-a-filter-removes)
  - [Listening exercise: separate tone from articulation](#listening-exercise-separate-tone-from-articulation)
- [Finding your way around](#finding-your-way-around)
  - [The signal flow at a glance](#the-signal-flow-at-a-glance)
  - [Pages: PLAY, FEEDBACK, FX and GRAIN](#pages-play-feedback-fx-and-grain)
  - [Window size](#window-size)
  - [Accessibility](#accessibility)
  - [Scanlines](#scanlines)
  - [Quick help](#quick-help)
  - [Update check (Standalone)](#update-check-standalone)
- [Choosing a sound source](#choosing-a-sound-source)
  - [Oscillator waveforms](#oscillator-waveforms)
  - [Random is pitched, not a noise generator](#random-is-pitched-not-a-noise-generator)
  - [When a source change takes effect](#when-a-source-change-takes-effect)
- [Sculpting a waveform](#sculpting-a-waveform)
  - [The SHAPE strip](#the-shape-strip)
  - [CHOP: OVERTONE and COMB](#chop-overtone-and-comb)
  - [What a click in the strip does, and when you hear it](#what-a-click-in-the-strip-does-and-when-you-hear-it)
  - [NOISE](#noise)
  - [FOLD and DRIVE](#fold-and-drive)
  - [Listening exercise: chop, fold, and add noise](#listening-exercise-chop-fold-and-add-noise)
  - [Listening exercise: watch the HEARD line](#listening-exercise-watch-the-heard-line)
  - [Not in this version](#not-in-this-version)
  - [The RING tab: RATIO, HZ, TRACK, MIX and INDEX](#the-ring-tab-ratio-hz-track-mix-and-index)
- [Fourier: hearing the harmonics](#fourier-hearing-the-harmonics)
  - [NAIVE: hear aliasing](#naive-hear-aliasing)
  - [CUSTOM and the HARMONICS view](#custom-and-the-harmonics-view)
  - [DRAW: draw one cycle](#draw-draw-one-cycle)
  - [Listening exercise: build, break and draw a wave](#listening-exercise-build-break-and-draw-a-wave)
- [Sidebands and memory](#sidebands-and-memory)
  - [Ring modulation: every partial splits in two](#ring-modulation-every-partial-splits-in-two)
  - [FM: sidebands by the Bessel functions](#fm-sidebands-by-the-bessel-functions)
  - [CHARACTER: a stage with memory](#character-a-stage-with-memory)
  - [Listening exercise: hear CHARACTER clearly](#listening-exercise-hear-character-clearly)
  - [Drawn CHOP depths](#drawn-chop-depths)
  - [Listening exercise: split a harmonic, make a bell, count the sidebands](#listening-exercise-split-a-harmonic-make-a-bell-count-the-sidebands)
- [Feedback: a sound that plays itself](#feedback-a-sound-that-plays-itself)
  - [→ PITCH: the voice swings its own phase](#-pitch-the-voice-swings-its-own-phase)
  - [→ FOLD: a fold that moves with the wave](#-fold-a-fold-that-moves-with-the-wave)
  - [→ DELAY and TUNE: a comb tuned to the note](#-delay-and-tune-a-comb-tuned-to-the-note)
  - [LFO FEEDBACK: let the LFO move the routes](#lfo-feedback-let-the-lfo-move-the-routes)
  - [Listening exercise: find the edge](#listening-exercise-find-the-edge)
- [Space: chorus, echo and reverb](#space-chorus-echo-and-reverb)
  - [CHORUS: RATE, DEPTH, MIX](#chorus-rate-depth-mix)
  - [ECHO: TIME or SYNC, FEEDBACK, TONE, PING-PONG, MIX](#echo-time-or-sync-feedback-tone-ping-pong-mix)
  - [REVERB: SIZE, DAMPING, MIX](#reverb-size-damping-mix)
  - [What the scope and the meters show](#what-the-scope-and-the-meters-show)
  - [Listening exercise: one delay, four sounds](#listening-exercise-one-delay-four-sounds)
- [Shaping a sound](#shaping-a-sound)
  - [Envelope: ATTACK, DECAY, SUSTAIN, RELEASE](#envelope-attack-decay-sustain-release)
  - [PITCH: a drop at the start of each note](#pitch-a-drop-at-the-start-of-each-note)
  - [Filter](#filter)
- [Movement: LFO, pitch bend and mod wheel](#movement-lfo-pitch-bend-and-mod-wheel)
  - [The LFO](#the-lfo)
  - [Listening exercise: hear the LFO clearly](#listening-exercise-hear-the-lfo-clearly)
  - [Pitch bend and mod wheel](#pitch-bend-and-mod-wheel)
  - [Aftertouch: press a held key](#aftertouch-press-a-held-key)
  - [Voices: from mono to 16](#voices-from-mono-to-16)
  - [Listening exercise: three kinds of movement](#listening-exercise-three-kinds-of-movement)
- [Playing: HOLD, GLIDE and LEGATO](#playing-hold-glide-and-legato)
  - [HOLD](#hold)
  - [GLIDE](#glide)
  - [LEGATO](#legato)
  - [Listening exercise: a mono line that glides](#listening-exercise-a-mono-line-that-glides)
  - [Velocity: how hard you play](#velocity-how-hard-you-play)
  - [Listening exercise: notes that answer how hard you play](#listening-exercise-notes-that-answer-how-hard-you-play)
- [Sample playback](#sample-playback)
  - [Load a recording](#load-a-recording)
  - [What happens to an imported file](#what-happens-to-an-imported-file)
  - [Set the pitch, start, and loop](#set-the-pitch-start-and-loop)
  - [Choose a loop mode](#choose-a-loop-mode)
- [Granular synthesis](#granular-synthesis)
  - [Build a cloud from the sample](#build-a-cloud-from-the-sample)
  - [Freeze, scan, and scatter](#freeze-scan-and-scatter)
- [Step sequencer](#step-sequencer)
  - [Start and synchronise a pattern](#start-and-synchronise-a-pattern)
  - [Edit the step grid](#edit-the-step-grid)
  - [Velocity is the accent](#velocity-is-the-accent)
  - [Pattern length](#pattern-length)
  - [Ties and slides](#ties-and-slides)
  - [The scale lock: KEY and SCALE](#the-scale-lock-key-and-scale)
  - [FIND: which scales have these notes](#find-which-scales-have-these-notes)
  - [CHORD: one key plays a chord](#chord-one-key-plays-a-chord)
  - [Chord names: what the header line says](#chord-names-what-the-header-line-says)
  - [Enter notes from the keyboard: ENTER](#enter-notes-from-the-keyboard-enter)
  - [Try the steps on the computer keyboard: step keys](#try-the-steps-on-the-computer-keyboard-step-keys)
  - [Pattern tools and UNDO](#pattern-tools-and-undo)
  - [Listening exercise: a slide line and a pattern against the beat](#listening-exercise-a-slide-line-and-a-pattern-against-the-beat)
  - [Choose how the keyboard interacts](#choose-how-the-keyboard-interacts)
  - [ARP: the keys give the pitches](#arp-the-keys-give-the-pitches)
  - [Listening exercise: a chord, one note at a time](#listening-exercise-a-chord-one-note-at-a-time)
- [Movement: sounds that change by themselves](#movement-sounds-that-change-by-themselves)
  - [The GRAIN page](#the-grain-page)
  - [SIZE SPREAD and PAN SPREAD: no two grains alike](#size-spread-and-pan-spread-no-two-grains-alike)
  - [FREEZE and SCAN SYNC: where the head is, and how fast it goes](#freeze-and-scan-sync-where-the-head-is-and-how-fast-it-goes)
  - [Chance: a step that plays sometimes](#chance-a-step-that-plays-sometimes)
  - [Why a seed makes a random pattern repeat](#why-a-seed-makes-a-random-pattern-repeat)
  - [LFO FEEDBACK: the loop that breathes](#lfo-feedback-the-loop-that-breathes)
  - [Listening exercise: a cloud that opens, holds and follows the beat](#listening-exercise-a-cloud-that-opens-holds-and-follows-the-beat)
- [Output and visual feedback](#output-and-visual-feedback)
  - [Gain and stereo width](#gain-and-stereo-width)
  - [CHARACTER and MIX](#character-and-mix)
  - [Scope, spectrum, voices, and meters](#scope-spectrum-voices-and-meters)
  - [The code panel: the C++ behind a control](#the-code-panel-the-c-behind-a-control)
  - [SLOW: the scope in slow motion](#slow-the-scope-in-slow-motion)
- [Presets](#presets)
  - [The preset bar](#the-preset-bar)
  - [Favourites](#favourites)
  - [Save your own](#save-your-own)
  - [A/B compare: two versions of the sound](#ab-compare-two-versions-of-the-sound)
  - [Presets in a DAW](#presets-in-a-daw)
  - [The factory bank](#the-factory-bank)
  - [The limits presets, seen](#the-limits-presets-seen)
  - [The grain presets: a recording inside each](#the-grain-presets-a-recording-inside-each)
- [Saving, automation, and MIDI](#saving-automation-and-midi)
  - [Save the sound and pattern](#save-the-sound-and-pattern)
  - [Keep sample-based sessions portable](#keep-sample-based-sessions-portable)
  - [Record what you play (Standalone)](#record-what-you-play-standalone)
  - [The visualizer (Standalone)](#the-visualizer-standalone)
  - [Automate controls](#automate-controls)
  - [MIDI learn: map a knob to a control](#midi-learn-map-a-knob-to-a-control)
  - [MIDI scope and limitations](#midi-scope-and-limitations)
- [Sound-design starting points](#sound-design-starting-points)
  - [Rounded sequencer bass](#rounded-sequencer-bass)
  - [Slow sampled pad](#slow-sampled-pad)
  - [Frozen granular texture](#frozen-granular-texture)
  - [Moving granular atmosphere](#moving-granular-atmosphere)
  - [Five things only grains can do](#five-things-only-grains-can-do)
  - [Evolving random pluck](#evolving-random-pluck)
  - [Chopped, folded lead](#chopped-folded-lead)
  - [Gusting wind](#gusting-wind)
  - [Frozen choir](#frozen-choir)
  - [Cloud that follows the bar](#cloud-that-follows-the-bar)
  - [Generative bells](#generative-bells)
  - [Broken arpeggio](#broken-arpeggio)
  - [Breathing feedback](#breathing-feedback)
  - [Stacking stages: pitch out of noise](#stacking-stages-pitch-out-of-noise)
  - [Record a pattern, freeze it into a pad](#record-a-pattern-freeze-it-into-a-pad)
  - [Learn one control with A/B](#learn-one-control-with-ab)
  - [Watch FOLD, CHOP and the filter in slow motion](#watch-fold-chop-and-the-filter-in-slow-motion)
  - [Broken-chord pad](#broken-chord-pad)
  - [One-finger chord arp](#one-finger-chord-arp)
  - [Acid arp from slides](#acid-arp-from-slides)
  - [A snare with a tuned drum](#a-snare-with-a-tuned-drum)
  - [A landscape for the big screen](#a-landscape-for-the-big-screen)
  - [Ridges that drift](#ridges-that-drift)
  - [A mountain for every note](#a-mountain-for-every-note)
- [What NeonSynth cannot do, and why](#what-neonsynth-cannot-do-and-why)
  - [Limits that come from sound itself](#limits-that-come-from-sound-itself)
  - [Limits chosen to keep one waveform in view](#limits-chosen-to-keep-one-waveform-in-view)
  - [Listening exercise: hear four limits](#listening-exercise-hear-four-limits)
- [Troubleshooting](#troubleshooting)
  - [No sound](#no-sound)
  - [A control seems to do nothing](#a-control-seems-to-do-nothing)
  - [Sample sounds different or will not load](#sample-sounds-different-or-will-not-load)
  - [Notes overlap, cut short, or sound distorted](#notes-overlap-cut-short-or-sound-distorted)
  - [Crackles or dropouts](#crackles-or-dropouts)
  - [NeonSynth is missing from the DAW](#neonsynth-is-missing-from-the-daw)
- [Learning through the source code](#learning-through-the-source-code)
  - [An instrument you can inspect](#an-instrument-you-can-inspect)
  - [A guided reading path](#a-guided-reading-path)
  - [Make a small change, then test it](#make-a-small-change-then-test-it)
  - [Working with AI coding tools](#working-with-ai-coding-tools)
- [Technical reference](#technical-reference)
  - [Signal path](#signal-path)
  - [Behaviour worth remembering](#behaviour-worth-remembering)
  - [Parameter reference](#parameter-reference)
  - [Keyboard and mouse shortcuts](#keyboard-and-mouse-shortcuts)
  - [Optional MIDI diagnostics](#optional-midi-diagnostics)
  - [Building from source](#building-from-source)
  - [Reporting a reproducible problem](#reporting-a-reproducible-problem)
  - [Manual history](#manual-history)

## Getting started

### Install the Windows release

Download `NeonSynth-x.y.z-Windows-Setup.exe` (x.y.z is the version, 1.18.3 for this manual) from the [latest release page](https://github.com/kv244/NeonSynth/releases/latest); older releases stay on the [releases page](https://github.com/kv244/NeonSynth/releases). The installer provides the VST3 instrument and an optional standalone application (see [Installation](../README.md#installation) in the README).

The installer is not code-signed yet (signing is planned for v1.19.2), so Windows SmartScreen may warn about an unknown publisher; choose **More info**, then **Run anyway**. The installer's first page says so too. To check the file, compare its SHA-256 (in PowerShell: `Get-FileHash NeonSynth-x.y.z-Windows-Setup.exe`) with the one shown beside it on the release page.

| Component | Default location |
|---|---|
| VST3 instrument | `C:\Program Files\Common Files\VST3\NeonSynth.vst3` |
| Standalone application | `C:\Program Files\NeonResearch\NeonSynth\NeonSynth.exe` |
| This manual as a PDF (optional) | `C:\Program Files\NeonResearch\NeonSynth\NeonSynth-User-Manual-x.y.z.pdf`, with a Start menu shortcut |

These are the documented default installation locations; the standalone installation directory can be changed in the installer.

Up to v1.18.2 the default folder was `C:\Program Files\AudioDSP\NeonSynth`. From v1.18.2 the publisher is NeonResearch: installing over an older version moves the Standalone and the manual from the AudioDSP folder to the NeonResearch folder, removes the old folder and its Start menu group, and keeps a folder you chose yourself.

### Make your first sound without a MIDI keyboard

Use this sequence for an uncomplicated standalone check. The built-in sequencer generates the notes, so no external MIDI input is required.

1. Launch `NeonSynth.exe`.
2. Open **Options → Audio/MIDI Settings**.
3. Select your audio output device and enable its output channels.
4. Set **Source** to **Oscillator** and **Waveform** to **Sawtooth**.
5. Leave **GAIN** at 0 dB and begin with your speakers or headphones turned down. A single note peaks around −12 dBFS, and the output soft clipper keeps even 16 loud voices below −1 dBFS, so set the listening level on your monitors rather than with GAIN.
6. Select sequencer mode **Layer**, turn **SYNC** off, and set **TEMPO** to approximately 120 BPM.
7. Press **RUN**.

The factory pattern should now provide a repeating starting point. **RUN** is off on a new instance, so the instrument is initially silent unless it receives MIDI notes; in standalone operation, the sequencer can use its own clock.

Once sound is present, move **Cutoff** to hear the brightness change, then try the other waveforms. Press **RUN** again to stop the pattern; notes already sounding are released rather than held indefinitely.

For a ready-made sound instead, click **>** in the preset bar at the top of the window: the factory presets in the Sequence category start the sequencer themselves (see [Presets](#presets)).

### Play from a MIDI controller

In standalone mode, enable the controller in **Options → Audio/MIDI Settings**, leave **RUN** off, and play the keyboard. In a DAW, load NeonSynth on an instrument/MIDI track, route the controller to that track, and enable the host's monitoring or record-arm function as required by the host.

**Arturia MiniLab 3.** It works with NeonSynth out of the box: its keys, velocity, pitch strip and mod strip need no setup beyond the MIDI input above (the mod strip is the vibrato of the [mod wheel](#pitch-bend-and-mod-wheel)). For its faders and knobs, right-click any control and choose **Load MiniLab 3 map** (see [MIDI learn](#midi-learn-map-a-knob-to-a-control)).

The main editor does not provide an on-screen piano keyboard. If you have no hardware controller, play the sequencer's steps from the computer keyboard (see [step keys](#try-the-steps-on-the-computer-keyboard-step-keys)), run the sequencer, or route a virtual MIDI keyboard into the instrument.

### Use NeonSynth in a DAW

Rescan your DAW's VST3 instruments if NeonSynth does not appear after installation, then look for the **NeonResearch** manufacturer. Versions up to v1.18.2 were listed under **AudioDSP**; it is the same plug-in with the same plug-in ID, so saved projects and their presets open as before. With **SYNC** enabled, press **RUN** in NeonSynth and start the DAW transport to hear its sequence; the **HOST** tempo readout indicates that the host clock is being used.

NeonSynth is an instrument, not an effect for processing a live audio input. To use recorded audio as a sound source, load it into the Sample or Granular engine.

## Learning by listening

### One sound source per voice, not one note at a time

In Oscillator mode, each voice starts with one selected waveform, making it straightforward to compare shapes without a second oscillator or layered patch complicating the result. NeonSynth remains polyphonic: it can play up to 16 notes simultaneously; “one source per voice” does not mean “only one note at a time,” and the Granular engine builds its selected source from multiple grains. What this choice rules out, and why, is in [What NeonSynth cannot do, and why](#what-neonsynth-cannot-do-and-why).

The exercises below deliberately use one held note at first. Listen before looking at the display, then use Scope and Spectrum to connect what you hear with what you see.

### Listening exercise: meet the four waveforms

Use the following setup to minimise distractions. This is an educational comparison, not a factory preset or a loudness-calibrated test.

1. Turn **RUN** off and select **Source → Oscillator**.
2. Turn the **FILTER** off, set **WIDTH** to 0%, and leave **GAIN** at 0 dB, with your monitors turned down.
3. Set **ATTACK** to approximately 5 ms, **DECAY** to 100 ms, **SUSTAIN** to 100%, and **RELEASE** to 150 ms.
4. Hold a comfortable mid-range note, such as A4, using a similar playing velocity for each comparison.
5. Compare **Sine**, **Triangle**, **Square**, and **Sawtooth** without changing the note or envelope.
6. Repeat the comparison in **SCOPE**, then in **SPECTRUM**.

If one option sounds louder, lower the listening level rather than treating extra loudness as an improvement; focus on differences in character.

Ask yourself: which sounds smoothest, which feels hollow, and which has the most edge? These are listening prompts, not right-or-wrong labels; the point is to develop your own recognition of each shape.

![Four rows, one for each of Sine, Triangle, Square and Sawtooth. Each row shows three cycles of the waveform on the left and its harmonic spectrum on the right. The sine has one spectral line; the triangle and square have odd harmonics only, falling away quickly in the triangle; the sawtooth has every harmonic.](images/fig02-waveforms.png)

Figure 2. The four waveforms at A4 (440 Hz). *Plot derived from rendered audio:* each row was rendered through the v1.7.0 plugin at 48 kHz with the settings of the exercise above (ATTACK 5 ms, DECAY 100 ms, SUSTAIN 100%, RELEASE 150 ms, filter off, WIDTH 0%, GAIN 0 dB, velocity 100). The waveform is the first 6.8 ms of the steady note; the spectrum is analysed from 1.0 to 1.5 s with a Blackman-Harris window. All rows share the same scales and none is normalised, so heights are directly comparable. Under each row the figure repeats the listening prompt.

### Listening exercise: hear what a filter removes

Keep the note and envelope unchanged, choose Sawtooth, then enable the filter and slowly move Cutoff down and back up. Switch to Sine and repeat the sweep, observing both the audible change and the spectrum display.

This isolates the relationship between the source and the filter: you are changing one stage while leaving the others alone. Bypass the filter periodically so your ear has an unfiltered reference.

Then return to Sawtooth, set the cutoff near 800 Hz and raise **RES** slowly. A narrow band around the cutoff grows louder until, near the top of the range, the filter whistles on its own: that whistle is a sine at the cutoff frequency, and it moves when you move Cutoff, not when you play another key.

### Listening exercise: separate tone from articulation

Keep one waveform and one cutoff setting, then compare a fast attack with a slow one; next compare short and long releases. Finally, lower Sustain and adjust Decay, listening to how the same source can behave like a pluck or a sustained instrument.

Only after those differences become familiar should you add chords, sequencing, and other source engines. This is a suggested learning order rather than a restriction on the instrument.

## Finding your way around

![The NeonSynth window with sixteen numbered regions: 1 source and waveform menus, 2 the strip with the CUSTOM, NAIVE and DRAW switches above it and its knobs, 3 the display with its SCOPE, SPECTRUM and HARMONICS tabs, SCANLINES and CODE, and SLOW in the scope's corner, 4 envelope graph and knobs with the AMP, FILTER and PITCH tabs, 5 filter, 6 output with the width slider, CHARACTER, gain fader and meters, 7 modulation with its LFO and TOUCH tabs, 8 voice lights, 9 the ? button, which opens the manual, 10 the step sequencer, 11 the preset bar, 12 HOLD, 13 GLIDE and LEGATO, 14 the sequencer's pattern row with the CHORD menu, 15 the page tabs PLAY, FEEDBACK, FX and GRAIN, 16 A/B compare.](images/fig01-interface.png)

Figure 1. The main window (v1.18.3 at 150%, the PLAY page, Source set to Oscillator, Sawtooth, with the sequencer running, and LFO CUTOFF at +1.5 octaves at 2 Hz, so the green band under CUTOFF and the dot in the LFO view show). *Actual application capture; the numbered outlines and the key below the picture were added.* Regions 1–16 are explained in the key, and the window is described panel by panel in the table below. The header holds the icon and the name with the version under it, the preset bar (11), A/B compare (16), HOLD (12), the four page tabs (15), the voice lights (8) and the ? button (9), which opens this manual.

The window looks like an old computer monitor: glowing phosphor text and traces on a dark green screen, behind a grey bezel, with faint scanlines across it. It has six panels, each outlined in its own colour. SOURCE, on the left, is where the sound starts: what plays, and how it is shaped before the envelope. The middle column shows the sound (scope or spectrum) above the envelope and filter. On the right, OUTPUT sets and measures the level, and MODULATION below it makes the sound move. SEQUENCER runs along the bottom. Above them all, the header holds the preset bar, HOLD, SCANLINES, the page tabs (v1.14.0; FX since v1.15.0; GRAIN since v1.16.5), the voice lights and the ? button, which opens the manual. Colours carry the same meaning everywhere: cyan for the source and output, amber for the envelope and sequencer, magenta for the filter and the granular controls, and green for modulation.

| Panel | What you do there |
|---|---|
| SOURCE | Pick the sound source and waveform. For Sample and Granular, load audio, choose the loop mode, and set the markers on the waveform; for Oscillator and Random, the SHAPE strip and its knobs chop, fold and add noise to the wave. The **RING** tab in the title row (v1.13.0) swaps the knob row for the ring modulator and FM. |
| Display | Switch between SCOPE, SPECTRUM and HARMONICS to see the mix. **SCANLINES** (v1.18.2, it was in the header) and **[CODE]** sit at the right end of the tab row; on the SCOPE, **[SLOW]** draws one cycle in slow motion (see [SLOW](#slow-the-scope-in-slow-motion)). **[CODE]** (v1.18.0) shows or hides the code panel, which names the lines of C++ behind a control while you move it (see [The code panel](#the-code-panel-the-c-behind-a-control)). |
| ENVELOPE | Set the shape of each note: drag the points on the graph or turn ATTACK, DECAY, SUSTAIN and RELEASE. The **AMP** tab shapes the level, the **FILTER** tab the filter's own envelope, the **PITCH** tab (v1.15.0) a drop in pitch at the start of each note. |
| FILTER | Switch the filter in with ON, set its CUTOFF and mode, and the RES, DRIVE, ENV and VEL knobs. |
| OUTPUT | Set WIDTH, colour the whole sound with CHARACTER and its MIX, raise or lower the volume with the GAIN fader beside the meters, and watch the left and right levels. |
| MODULATION | Set the LFO (shape, rate, sync) and how far it moves the pitch, cutoff and level; set the pitch-bend range and the mod wheel's vibrato; set **GLIDE** and switch **LEGATO**. The **TOUCH** tab (v1.16.2) swaps the LFO for the aftertouch controls. |
| Header | The name, NeonSynth, with the version you are running in small type under it (the same number as in the installer and the manual, so a question or a screenshot says which release it is). Choose, step through and save presets in the preset bar, and mark favourites with its heart; latch your keys with **HOLD**, which sits right of **SAVE**, **[A]**, **[B]** and the copy button (v1.18.2; see [A/B compare](#ab-compare-two-versions-of-the-sound)); switch between the **PLAY**, **FEEDBACK**, **FX** and **GRAIN** pages; see which of the 16 voices are sounding, click a light to set how many voices can play, and open this manual with **?**. In the Standalone, **?** also starts a recording (see [Record what you play](#record-what-you-play-standalone)); a strip over the logo shows it. It opens the [visualizer](#the-visualizer-standalone) too. The scanlines are switched in the display's tab row. While a chord plays, a line under the voice lights names it. |
| SEQUENCER | Start a pattern, edit its steps, and set timing and keyboard interaction. The pattern row above the grid sets the pattern's **LENGTH**, its **KEY** and **SCALE**, and holds **TOOLS**, **ENTER** and **UNDO**, and the **CHORD** menu (v1.16.2) with **STEPS** beside it, which lets the pattern and the step keys play chords too. **ARP** and **ARP OCT** (v1.18.3), left of CHORD, play the keys you hold one at a time in the pattern's rhythm. |

### The signal flow at a glance

![The signal flow. Top, inside each voice: SOURCE (Oscillator, Random, Sample or Granular), then SHAPE (CHOP, NOISE, FOLD; Oscillator and Random only), RING, AMP (the envelope times velocity), FILTER (drive, mode, cutoff, resonance), and PAN by pitch. FM takes the ring's carrier back to the source's phase. A tap after the filter feeds back to the source's phase, the fold and, through a delay, after the amp envelope. Under each stage, what moves it: the pitch by GLIDE, the pitch envelope, LFO PITCH, pitch bend, the mod wheel and AT VIBRATO; the fold by its VEL and the feedback; the FM INDEX by its VEL; the level by AMP VEL; the filter by its envelope, its VEL, LFO CUTOFF and AT CUTOFF; and AT AMP after the feedback tap and before the HEARD tap. Bottom, once for all voices: SUM, CHARACTER, TREMOLO (LFO AMP), CHORUS, ECHO, REVERB, GAIN and the soft CLIPPER, then the output and the displays. Two diamond markers show where the displays read: HEARD (SHAPE strip) in the voice after the filter and before PAN, and SCOPE, SPECTRUM at the output after the clipper.](images/fig20-signal-overview.png)

Figure 20. Where a note goes, from the sound source to the output, and where each kind of movement acts (drawn at v1.16.5, with the v1.17.3 markers added; its stages and their order are the current ones). *Explanatory schematic,* drawn from the [voice](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthVoice.h) and the [processor](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthProcessor.cpp) in the order they run their stages. Amber marks velocity and the envelopes, cyan the LFO, the wheels and aftertouch, red the feedback routes, violet the effects of the FX page. Read it left to right along the top row, one voice, then along the bottom row, where the voices are added together and pass through the effects. For the full current diagram, with every route, see Figure 1.1 in [the companion book](theory/DSP-Behind-NeonSynth.md#11-from-notes-to-samples); Figure 10 in [Signal path](#signal-path) is an older drawing of one voice, kept as history. Two small black diamonds mark where the displays read the sound (v1.17.3): the SHAPE strip's HEARD line reads inside the voice, after the filter and AT → AMP and before PAN (see [The SHAPE strip](#the-shape-strip) and Figure 22), and the SCOPE and SPECTRUM read at the very output, after CHARACTER, tremolo, the effects, GAIN and the clipper.

In words: each voice plays its **source**; for the Oscillator and Random, the **SHAPE** strip chops, adds noise and folds it; **RING** multiplies it by a sine carrier (the same carrier drives **FM**, which moves the Oscillator's and Random's phase); the **amp envelope** shapes its level, scaled by velocity; the **filter** colours it; and the voice is panned by its pitch. A tap after the filter feeds the **FEEDBACK** page's three routes. All sounding voices are then added together and pass, in this order, through **CHARACTER**, the LFO's **tremolo**, **CHORUS**, **ECHO**, **REVERB**, **GAIN** and the soft clipper.

### Pages: PLAY, FEEDBACK, FX and GRAIN

Since v1.14.0 the window has pages; v1.15.0 adds the third and v1.16.5 the fourth. The tabs in the header, **[PLAY]**, **[FEEDBACK]**, **[FX]** and **[GRAIN]**, swap the middle row of the window, right of SOURCE, between the scope and OUTPUT above and the SEQUENCER below: **PLAY** shows the ENVELOPE, FILTER and MODULATION panels as before, **FEEDBACK** shows the voice's feedback loop (see [Feedback: a sound that plays itself](#feedback-a-sound-that-plays-itself)), **FX** the effects on the summed voices (see [Space: chorus, echo and reverb](#space-chorus-echo-and-reverb)), and **GRAIN** the granular source's spreads, FREEZE and SCAN SYNC, with a view of the grains (see [The GRAIN page](#the-grain-page)). SOURCE, the scope, OUTPUT, the header and the SEQUENCER are on every page, so you can play the sequencer and watch the spectrum while you turn the feedback or the echo up. **Ctrl+1** to **Ctrl+4** switch pages from the keyboard. The page shown is saved with the session, like SCANLINES; it is a view setting, so a DAW cannot automate it and it never changes the sound.

### Window size

The window is laid out on a 1280 × 860 grid. It opens at full size (100%) when your screen has room for that plus a title bar, and at 75% otherwise. Drag the resize corner at the bottom right to set any size from 75% to 150%. The proportions stay fixed and everything scales together, text included, so nothing moves or hides as the window changes size. The size is not saved with the session: each time the window opens it chooses again.

Labels are at least 12 pixels at 100%, so they stay readable at 75%. On a small laptop screen, 75% is the comfortable size; on a large monitor, 150% makes the step grid and envelope points easier to grab.

### Accessibility

What works without a mouse, what does not yet, and what helps with a small or distant screen:

- **Keyboard:** the pages (Ctrl+1 to Ctrl+4), pattern undo (Ctrl+Z), the step keys (Q to I and A to K) and Esc (cancels a waiting MIDI learn, or closes the code panel) work from the keyboard once the window has it; see [Keyboard and mouse shortcuts](#keyboard-and-mouse-shortcuts). Everything else needs a mouse or another pointer: NeonSynth sets no keyboard focus order of its own, and its knobs, sliders, envelope graphs and step grid cannot be operated from the keyboard in this version.
- **Without the window:** every host parameter can be set and automated from the DAW's own parameter list or generic editor, which hosts usually make keyboard and screen-reader friendly, and MIDI learn maps any of them to a controller; see the [parameter reference](#parameter-reference) for what each one does. The step pattern, the CHOP pattern, the harmonics and the drawn cycle are not host parameters and need the window.
- **Screen readers:** NeonSynth has not been tested with one, and its controls are not given names for one, so a screen reader cannot be relied on in this version.
- **Size and reading:** the window scales from 75% to 150% (960 × 645 to 1920 × 1290 pixels), text included; see [Window size](#window-size). Labels are at least 12 pixels at 100%. Values are shown as text next to every knob, not only as a position. **SCANLINES** can be switched off for a plainer screen, **[SLOW]** is off until you switch it on, and **[CODE]** switches off the panel that appears over the display when you move a control. Esc closes that panel. A/B, SLOW and the recorder's strip are mouse controls and have no keyboard shortcut; the recorder's save dialog is the exception (Return saves).
- **Colour:** each panel has its own colour, but the controls are labelled in words and their values shown as text, so no setting is told by colour alone.

### Scanlines

**SCANLINES**, at the right end of the display's tab row (v1.18.2; it was in the header), switches the faint horizontal lines across the screen on or off. They are on in a new instance. The choice is saved with the session, like the SCOPE / SPECTRUM choice; it is a view setting, not a parameter, so a DAW cannot automate it and it never changes the sound. Clicks pass straight through the lines to the controls under them.

### Quick help

Click **?** in the top-right corner of the window. In the Standalone, **?** opens a small menu. Its first choices, **Record what you play...** and **Show the recordings folder** (v1.18.2; see [Record what you play](#record-what-you-play-standalone)), open the recorder. **Open the visualizer** (v1.18.4) opens [a second window](#the-visualizer-standalone) that draws the wave as a landscape. **Open the user manual** opens this manual: the PDF installed beside the Standalone when it finds one, and the manual on GitHub when it does not. The last two choices control the update check, described in the next section. In the plug-in, **?** opens the manual directly. To learn what a control does, rest the pointer on it for its hint, in green beside the pointer. Every control and every display has one.

### Update check (Standalone)

*(regular)*

The Standalone can tell you when a newer release of NeonSynth is out. It checks once each time it starts. The check runs in the background, so playing is never held up. If a newer full release exists, a strip appears over the top of the SCOPE, for example "NeonSynth vX.Y.Z is out". The strip has three buttons:

- **DOWNLOAD** opens the release page on GitHub in your browser.
- **SKIP THIS VERSION** hides the notice for that version. NeonSynth will not show it again at start.
- **×** hides the strip until the next start.

The strip never takes the computer keyboard, so playing is not interrupted. Pre-releases and drafts are never announced. If you are offline, or the check fails for any reason, NeonSynth stays silent.

To check by hand, click **?** and choose **Check for updates now**. NeonSynth then shows either "NeonSynth vX.Y.Z is the latest" or "Could not reach GitHub" for 6 seconds. This choice also shows a version you skipped earlier.

To switch off the check at start, click **?** and untick **Check for updates at start**. It is on by default.

**What is sent.** The check asks GitHub for the latest release. The request sends only NeonSynth's name and version, which GitHub asks every program to send. It sends nothing else about you or your computer; like any web page, GitHub sees your internet address. The plug-in never goes online, and the check never changes the sound.

**Where the settings are.** The settings are kept in Documents/NeonSynth/Update check.txt, a plain text file beside Favourites.txt. It holds "check-at-start: off" when the check is switched off, and "skip: 1.18.3" for a skipped version. Every Standalone on the computer shares this file. The settings are not saved in sessions or presets.

## Choosing a sound source

**Source** selects one of four engines, not four layers mixed together. The selected engine feeds a common envelope, filter, and output path.

| Source | Description | Useful starting applications |
|---|---|---|
| Oscillator | Plays Sine, Square, Triangle, or Sawtooth. | Bass, leads, simple sustained tones. |
| Sample | Plays the loaded recording at pitches determined by MIDI notes and ROOT. | Pitched recordings, looped pads, short sampled sounds. |
| Granular | Builds a cloud of short fragments from the loaded sample. | Frozen textures, moving atmospheres, scattered fragments. |
| Random | Plays a pitched, evolving waveform made from 16 random steps per cycle. | Changing digital tones and animated timbres. |

The applications above are suggested uses rather than built-in patch categories.

### Oscillator waveforms

*(regular)*

Select **Oscillator** first, then choose **Sine**, **Square**, **Triangle**, or **Sawtooth** from **Waveform**. The waveform selector is dimmed when another source is selected because it does not choose the waveform of that other engine.

For a first comparison, follow the one-note exercise above with the filter bypassed. Then enable it and repeat the comparison, so you can distinguish the waveform itself from the effect of filtering.

### Random is pitched, not a noise generator

*(unusual)*

The Random source repeats a 16-step shape at the note's frequency while gradually replacing its step values. Its pitch remains defined while its timbre changes, rather than behaving as an unpitched white-noise source.

### When a source change takes effect

The engine is selected at note-on, so changing **Source** does not immediately convert every held note into the newly selected engine. Release and retrigger notes, or let the sequencer trigger its next steps, to hear the new selection.

## Sculpting a waveform

With **Source** set to **Oscillator** or **Random**, three stages can reshape the wave before it reaches the envelope: **CHOP** cuts or flips parts of every cycle, **NOISE** blends in white noise, and **FOLD** folds the wave back on itself. All three start neutral, so they change nothing until you turn them up. They do not apply to Sample or Granular.

![The SOURCE panel with a sawtooth: in the SHAPE strip every second step is shaded amber and cut to the centre line at OVERTONE 100%, the wave between them is folded at FOLD 100%, and the five sculpting knobs and VEL are below.](images/fig03-shape-strip.png)

Figure 3. The SOURCE panel with the SHAPE strip: a sawtooth, OVERTONE 100% and FOLD 100% (v1.16.5 at 150%; the CUSTOM, NAIVE and DRAW switches above the strip came in v1.12.0, the SHAPE and RING tabs in v1.13.0, the VEL knob beside DRIVE in v1.16.1). *Actual application capture.* The shaded steps are chopped, so the wave is cut to the centre line there; the folded curve between them is the sawtooth after FOLD. Every second step is chopped, which is the pattern a new instance starts with.

### The SHAPE strip

*(unusual)*

While Oscillator or Random is selected, the sample strip becomes the **SHAPE** strip. It draws two lines, named in a small legend at the top right (v1.17.3).

The faint line, **SHAPE**, is the cycle you built: one cycle of the wave as it leaves the FOLD stage, with CHOP applied. Noise is left out of it, because a single cycle of noise would mislead more than it shows. It is the ideal shape rather than the exact samples, so the band-limited edges you hear are drawn as clean corners.

The bright line, **HEARD**, is one cycle of what the lowest sounding voice actually plays. It is taken after RING (at its MIX), the amp envelope (times velocity), DRIVE and the FILTER (at its mix), and AT -> AMP, and before the voice's pan. It is drawn at true scale, the same ±1 as the built cycle, so the envelope, velocity, drive and resonance show as real changes of size, and the difference between the two lines is what those stages do, each at its own mix. NOISE, FM and pitch modulation show in HEARD too, which the built cycle leaves out.

HEARD updates about 30 times a second. It is lined up by the oscillator's phase, so a given place along the strip is the same point of the cycle in both lines; the filter's phase lag shows as a shift, which is part of what a filter does. With RING at a RATIO that is not a whole number, each cycle differs from the last, so fading copies of the last few cycles are drawn and show the beat. A very high note, with a period under 256 samples, is drawn from fewer points, joined by straight lines.

HEARD leaves out CHARACTER, the LFO's tremolo, the effects and GAIN, because those act on all voices added together; the SCOPE shows them (see [Scope, spectrum, voices, and meters](#scope-spectrum-voices-and-meters)). With no voice sounding, only the built cycle shows, at full brightness; while HEARD shows, the built cycle dims to about a third over 0.2 s. With DRAW on, HEARD and the legend are hidden. For the Sample and Granular sources the strip is not the SHAPE strip, and nothing changes. HEARD adds no control and nothing to a saved session, and it does not change the sound.

Figure 22 shows both lines in three cases.

![Three captures of the SHAPE strip, side by side, each with the faint SHAPE line and the bright HEARD line labelled. Left, an open sawtooth at velocity 60 with SUSTAIN 50%: SHAPE is a full rising ramp and HEARD is a flatter, smaller ramp. Middle, a sawtooth through a low-pass filter at 500 Hz with RES 80%: SHAPE is the same ramp and HEARD swings up and down around it, ringing. Right, a sine through RING at RATIO 1.5x and MIX 60%: SHAPE is one clean sine cycle and HEARD is a smaller wave with a different shape, with faint ghosts of earlier cycles.](images/fig22-heard.png)

Figure 22. The SHAPE strip with a note sounding: the faint line SHAPE is the cycle you built and the bright line HEARD is what the lowest voice plays (v1.17.3 at 200%). *Actual application capture:* each panel is the strip as the editor draws it after about 1.3 s of a held low note, with arrows and the labels SHAPE and HEARD added. Left: an open sawtooth (CUTOFF 20 kHz) at velocity 60 with SUSTAIN 50%. HEARD is the same ramp, but smaller, because velocity and the sustain level scale it. Middle: a sawtooth through the low-pass FILTER at 500 Hz with RES 80%. The resonance makes HEARD ring around the built ramp. Right: a sine through RING at RATIO 1.5x and MIX 60%, the filter off. The ring changes the shape, and since 1.5 is not a whole number every cycle differs, so the fading ghosts of earlier cycles show the beat.

The cycle is divided into the steps of CHOP's pattern. A shaded step is chopped, and since v1.13.0 the shading rises as high as the step's depth; it stays faint while OVERTONE is 0%, because chopping then changes nothing.

- **Click a step** to chop it fully, or to open it again.
- **Drag** to draw depths: each step the pointer passes takes the pointer's height, the top fully chopped and the bottom open, in 16 levels. A step at half height is cut half as far as a fully chopped one, so a rising line across the strip gives a cycle that fades in or out step by step (v1.13.0).
- **Double-click** to go back to every second step chopped.
- With COMB above 1 the pattern repeats along the cycle, so editing any copy of a step changes every copy.

The pattern is shared by all voices and saved with the session, like the sequencer's steps. It is not a host parameter, and an edit cannot be undone; click or draw again instead. A session with partly chopped steps also stores the nearest on/off pattern, which is what an earlier version plays when it opens the session. A new instance, or a session saved before v1.6.0, starts with every second step chopped, so turning up OVERTONE does something straight away. Pattern edits and PAD loads are not host parameters, so a DAW may not ask to save them when you close the project; save the project yourself after making them.

With Random selected, the drawing follows the 16 levels of the lowest Random note sounding, so you can watch them drift as they are re-rolled. With no Random note sounding it shows a fixed example set.

LOAD, PAD and drag-and-drop still work here, so a sample can be loaded before you switch Source; the sample name and loop selector are dimmed because they don't affect these sources.

### CHOP: OVERTONE and COMB

*(unusual)*

CHOP is modelled on the OSC CHOP of the Roland S-1. Every cycle is cut into 16 equal steps, and each chopped step is multiplied by 1 − OVERTONE:

| OVERTONE | Chopped steps |
|---|---|
| 0% | Unchanged (the default) |
| 50% | Half as loud |
| 100% | Silent |
| 200% | Turned upside down, at full level |

A step drawn part of the way up (v1.13.0) gets that share of the cut: it is multiplied by 1 − OVERTONE × depth, where depth runs from 0 (open) to 1 (fully chopped). At OVERTONE 100%, a step drawn at half height plays at half level.

**COMB** (1–32) repeats the 16-step pattern COMB times within one cycle, so the cuts come faster and the tone turns metallic. A pattern edit or a COMB change takes effect at the start of the next cycle, so it never cuts a cycle in two; OVERTONE glides over 10 ms, so sweeping it doesn't click.

Each cut is band-limited like the oscillator's own edges. At high notes with a high COMB the steps become only a few samples long, too short to cut cleanly, so CHOP fades out instead of aliasing: by about two samples per step it has no effect.

### What a click in the strip does, and when you hear it

The SHAPE strip does two jobs: it sets CHOP's steps, and, for a drawn wave, it is where you draw. Which one a click does depends on the source and two switches:

| Source | CUSTOM | DRAW | A click or drag in the strip | Caption on the strip |
|---|---|---|---|---|
| Oscillator | off or on | off | Chops steps (click) or draws their depths (drag) | none |
| Oscillator | off | on | Chops steps, as with DRAW off | "DRAW: switch CUSTOM on to draw a cycle" |
| Oscillator | on | on | Draws one cycle (see [DRAW: draw one cycle](#draw-draw-one-cycle)) | "Draw one cycle; it plays as its first 32 harmonics" |
| Random | either | on | Chops steps: DRAW does nothing on Random | "DRAW is for the Oscillator with CUSTOM; here clicks chop" |
| Random | either | off | Chops steps | none |

Chopping a step marks it, and **OVERTONE** decides what the mark does. At 0%, the initial value, a chopped step plays exactly as before: the strip shades it faintly, the wave in the strip does not change, and you hear nothing new. The first time you chop a step with OVERTONE at 0%, the strip says "OVERTONE is 0%: turn it up to hear the chop" (since v1.15.0); the hint goes when OVERTONE is raised. Turn OVERTONE up and the chopped steps drop out of the wave in the strip and in the sound.

Four examples, each from the initial patch (a Sawtooth, OVERTONE 0%). Its pattern already chops every second step, shaded faintly in the strip; a double-click in the strip brings that pattern back.

1. **Gaps in a saw.** Play a low note and raise OVERTONE to 100%: every second step falls silent, the strip shows the saw in 8 slices with gaps between them, and the tone turns hollow and buzzy, as the gaps add a faster pattern to every cycle. Click step 2 to open it again and hear the pattern change.
2. **Flip instead of silence.** Raise OVERTONE to 200%: the chopped steps come back at full level, upside down. The level stays the same but the wave has changed shape, so the tone changes again.
3. **CHOP on Random.** Choose the Random source. Its 16 steps now drift between random levels, and CHOP works on them in the same way: with OVERTONE at 100%, chopped steps are silent whatever level Random gives them, so a sequence of chopped steps becomes a fixed rhythm inside a drifting tone. DRAW, if it is on, does nothing here (the strip says so), as a drawn cycle can only replace the Oscillator's wave.
4. **Draw depths, then hear them.** With OVERTONE at 100%, drag across the strip from bottom left to top right: each step is chopped a little more than the one before, and every cycle fades out. At OVERTONE 50%, the same drawing only halves the last steps: OVERTONE scales every depth you drew.

### NOISE

*(regular)*

**NOISE** (0–100%) crossfades from the wave to white noise. The crossfade keeps the level steady across the knob: 50% is an even blend, and 100% is noise alone, with no pitch left. The noise follows CHOP, so a chopped step silences the wave but not the noise. Each voice has its own seeded noise, so the same notes render the same audio every time.

### FOLD and DRIVE

*(unusual)*

**FOLD** (0–100%) mixes in a wavefolder, and **DRIVE** (1–10) sets how hard it folds. The folder is a sine curve: at DRIVE 1 it only flattens the peaks a little, and each step up folds the wave back on itself more times, adding brighter harmonics. FOLD at 0% switches the stage off, so DRIVE then does nothing.

The fold runs at twice the sample rate and is filtered back down, which keeps the new harmonics from folding back below the note as aliasing. A DC blocker follows it, because a chopped or Random wave can fold into a lopsided shape. While FOLD is above 0% the stage delays the sound by about 0.3 ms at 48 kHz, far too little to hear; moving FOLD to or from 0% crossfades over 10 ms rather than clicking.

FOLD comes before the envelope, so a note's timbre stays the same as it fades out.

### Listening exercise: chop, fold, and add noise

Play C3 with the filter bypassed, the spectrum showing, and Source set to Oscillator.

1. **Chop a sawtooth.** Choose Sawtooth and turn OVERTONE from 0% to 100%: every second step falls silent and the spectrum gains a cluster of harmonics around the 8th. Continue to 200%: the chopped steps flip upside down, the fundamental drops away and the tone jumps up, much like a ring modulator.
2. **Comb it.** At OVERTONE 100%, step COMB through 1, 2, 4 and 8. The cuts move up the spectrum and the tone turns bell-like and metallic. Click a few steps to make the pattern uneven and hear the colour change.
3. **Fold a sine.** Return OVERTONE to 0%, choose Sine, set FOLD to 100% and sweep DRIVE from 1 to 10. A sine folds into odd harmonics only (3rd, 5th, 7th …), climbing higher as DRIVE rises, much like a West Coast synthesizer's wavefolder.
4. **Mix in noise.** Set FOLD back to 0% and turn NOISE up slowly. With a little noise the pitch stays clear with a breathy edge; by 100% it is gone.

### Listening exercise: watch the HEARD line

Play and hold C3 with the Sawtooth, the filter on and CUTOFF fully open, and look at the SHAPE strip. The two lines almost agree: HEARD is the built ramp, a little smaller while the envelope is still moving.

1. **Close the filter.** Turn CUTOFF down. The bright line rounds off, the corners of the ramp soften, and the whole line shifts a little along the strip: that is the filter's phase lag. Now raise RES: the rounded line starts to ring after each jump, a small wave that dies away before the next one. The spectrum shows the same thing as a peak at the cutoff.
2. **Ring it.** Return the filter to open, choose the RING tab, set RATIO to 2x and turn MIX from 0% to 100%. The bright line moves from the built cycle to a different one, and at 100% only the sum and difference partials are left. Then set RATIO to 1.5x: each cycle now differs from the last, and the fading copies show the beat.
3. **Play soft and hard.** Release the key and play a soft note, then a hard one. HEARD is smaller for the soft note, because velocity scales it; the faint line stays the same size. Turn DRIVE up in the filter and the bright line grows denser and flatter on top.

HEARD shows one voice. To see all of them together, with CHARACTER, the effects and GAIN, look at the SCOPE.

### Not in this version

Every voice shares one chop pattern; there are no per-voice patterns. Pattern edits can't be undone, the noise is white only, and the three stages do not apply to Sample or Granular. The SHAPE strip's HEARD line follows the lowest sounding voice only, and leaves out CHARACTER, the LFO's tremolo, the effects and GAIN.

### The RING tab: RATIO, HZ, TRACK, MIX and INDEX

*(regular)*

The SOURCE panel's title row has two tabs (v1.13.0). The first, named after the strip (SHAPE, SAMPLE or GRAINS), shows the source's own knobs; **RING** shows the ring modulator's and FM's five controls in the same row. Both work from one hidden sine wave per voice, the carrier, which is never heard on its own. Which tab is showing is saved with the session, like the envelope's tab.

- **TRACK** (on by default): the carrier follows each note's pitch, glide, bend, vibrato and the LFO included. Off, every note uses the same carrier, set by HZ. Whichever of RATIO and HZ is not in use is dimmed.
- **RATIO** (0.5x–8x, default 1x; 2x at the knob's centre): the carrier as a multiple of the note's pitch, with TRACK on. Whole numbers keep the sound harmonic; values in between, such as 1.41x, give bells and clangs.
- **HZ** (1 Hz–5 kHz, default 440 Hz; every octave the same knob travel): the carrier's frequency with TRACK off.
- **MIX** (0–100%): ring modulation, on every source. The sound is multiplied by the carrier, so each partial splits into two, at the sum and the difference of its frequency and the carrier's; at 100% only those products are heard. It comes after FOLD and before the envelope and filter. Products above half the sample rate fold back down as aliasing (they are made after the band-limiting), and the SPECTRUM marks them in red for the Oscillator source.
- **INDEX** (0–10; 3 at the knob's centre): FM depth, for the Oscillator and Random sources (including CUSTOM). The carrier swings the phase the wave is read at, by up to INDEX radians either way, which adds sidebands either side of every harmonic; their levels follow the Bessel functions of INDEX. Sample and Granular ignore it, so it is dimmed for them. INDEX is the same for the whole note (it has no envelope in v1.13).

MIX and INDEX glide over 10 ms, so turning them never clicks. At MIX 0% and INDEX 0 both stages are switched off and the voice sounds exactly as in v1.12. While either is on, the SPECTRUM marks the carrier's frequency with a dashed line.

## Fourier: hearing the harmonics

Every pitched sound is a sum of sine waves at whole multiples of its note: the **harmonics**. A sawtooth has all of them, each quieter than the last; a square has only the odd ones. This chapter turns that idea into three things you can hear and see, all on the **Oscillator** source (v1.12.0):

- **NAIVE** switches band-limiting off, so you hear what happens to harmonics above half the sample rate.
- **CUSTOM** plays a wave you build from up to 32 harmonics, in the **HARMONICS** view.
- **DRAW** lets you draw one cycle in the SHAPE strip; NeonSynth plays it as its first 32 harmonics.

The three switches sit in the row above the SHAPE strip, where the sample's name is shown for the Sample source. All three start off, so a session that never uses them sounds exactly as it did.

![The HARMONICS view: the SINE, SAW, SQUARE, TRIANGLE, ZERO PHASE and BUILD buttons along the top, a row of rings each with its phase dot on the left (180 degrees), and 32 bars falling away like a sawtooth's, the first nine lit and the rest dimmed, with the HARMONICS slider reading 9 of 32.](images/fig11-harmonics.png)

Figure 11. The HARMONICS view with CUSTOM on, the SAW set and HARMONICS at 9, as BUILD passes through it (v1.12.0 at 150%). *Actual application capture.* Only the first nine harmonics play; the dimmed bars wait for their turn. Every phase dot is on the left: the SAW set's harmonics all start at 180°.

### NAIVE: hear aliasing

*(unusual)*

A digital oscillator can only represent frequencies below half its sample rate, the **Nyquist** frequency: 24 kHz at 48 kHz. A textbook sawtooth or square jumps instantly, and an instant jump has harmonics without end. Those above Nyquist do not disappear: they fold back down, to |k × note − m × sample rate|, as tones that are not harmonics of the note at all. That is **aliasing**. NeonSynth's oscillators normally smooth every jump and corner so that almost nothing folds back (band-limiting, since v1.6.0); **NAIVE** turns that off.

- With NAIVE on, Square, Sawtooth and Triangle are the textbook shapes, and Random's steps and CHOP's cuts are hard edges. Sine has no harmonics to fold, so it is unchanged. With CUSTOM on, all the harmonics you set play, even those above Nyquist.
- The level does not change, so you can switch back and forth and compare.
- The switch takes effect at the start of the next cycle, so it never clicks.
- The wavefolder and the filter's DRIVE keep their own anti-aliasing, so NAIVE is about the oscillator alone.

With NAIVE on, the **SPECTRUM** marks in red where the harmonics above Nyquist land after folding, for the lowest note sounding: a red diamond for each, at the level that harmonic has. The red marks line up with the extra peaks in the analyser, the ones that are not on the note's harmonics.

![Two spectra of a sawtooth at C#7 (2217 Hz) on a linear frequency axis up to 24 kHz. Above, band-limited: the note's ten harmonics, and folded traces no higher than −48 dBFS. Below, NAIVE: the same harmonics plus a dense comb of folded partials between them, the strongest at about −39 dBFS, with harmonics 11 to 22 numbered where they land.](images/fig12-aliasing.png)

Figure 12. A sawtooth at C#7 (2217 Hz), band-limited and NAIVE. *Plot derived from rendered audio* (48 kHz; grey lines mark the note's own harmonics). With NAIVE on, harmonic 11 (24.4 kHz) folds to 23.6 kHz, harmonic 12 to 21.4 kHz, and so on down, each between two of the note's harmonics. Band-limiting leaves small traces too, but 10 dB and more lower, and mostly near the top of the range, where the ear is least sensitive.

### CUSTOM and the HARMONICS view

*(unusual)*

**CUSTOM** replaces the WAVEFORM menu with a wave made of up to 32 harmonics. Choose **HARMONICS** beside SCOPE and SPECTRUM to see and set them (Figure 11):

| Control | What it does |
|---|---|
| Bars 1–32 | The level of each harmonic, 0–100%. Drag a bar, or drag across several to set each one the pointer passes; double-click a bar to set it to 0. Bars beyond the HARMONICS count are dimmed. |
| Phase rings | The ring above each bar shows its phase as a dot on a circle: right is 0°, top is 90°. Phases come from the presets and from a drawn cycle; the bars do not change them. |
| SINE, SAW, SQUARE, TRIANGLE | Set the textbook levels and phases of that wave. |
| ZERO PHASE | Sets every phase to 0 and keeps the levels. |
| BUILD | Steps HARMONICS from 1 up to 32, about three a second, lighting each bar as it joins; click again to stop. |
| HARMONICS | How many of the 32 play, counted from the fundamental. It is a host parameter, so a DAW can automate it or record a BUILD. |

A level of 100% is the fundamental of a full-height square wave, so the SQUARE preset plays at the same level as the Square waveform. The SAW preset's fundamental is 50%: a sawtooth's fundamental is half a square's.

**Clean at any pitch.** The custom wave is played from 32 wavetables, one for each number of harmonics. Each voice plays the table that stops below Nyquist at its pitch, and crossfades over 5 ms to the next when the pitch moves (a glide, a bend, vibrato or the LFO), so a custom wave never aliases unless NAIVE is on. A change to HARMONICS crossfades the same way, and a change to the levels or phases glides over 5 ms, so neither clicks. Switching CUSTOM on or off takes effect at the next cycle, as a WAVEFORM change does.

Everything after the oscillator treats a custom wave like any other: CHOP, NOISE, FOLD, the filter and the envelopes. The SHAPE strip draws the custom wave. The 32 levels and phases are saved with the session (they are not host parameters); a session saved before v1.12.0 loads with the SAW set and CUSTOM off.

### DRAW: draw one cycle

*(unusual)*

With **CUSTOM** and **DRAW** on, the pointer draws in the SHAPE strip instead of setting CHOP's steps. Drag across the strip to draw one cycle; a quick drag fills in the points it skipped. When you let go, NeonSynth measures the drawing's first 32 harmonics, sets the bars to them and plays them. Double-click the strip to start again from a sine.

![On the left, the SOURCE panel with CUSTOM and DRAW on and the caption "Draw one cycle; it plays as its first 32 harmonics": a cycle that stays high, falls almost at once and ramps back up, played with ripples beside the fall and a rounded overshoot at its foot. On the right, the HARMONICS view with the 32 levels that drawing produced.](images/fig13-draw.png)

Figure 13. A drawn cycle and what plays (v1.12.0 at 150%). *Actual application capture.* The drawing falls in about 1% of the cycle; 32 harmonics cannot make a fall that steep, so the wave that plays rings beside it and overshoots at its foot, the Gibbs ripple again. The drawn line, faint magenta, shows only where the two differ.

What plays is the 32-harmonic version of your drawing, not the drawing itself. A smooth shape comes back almost unchanged; a sharp corner comes back rounded, with ripples beside it. The strip shows your line faintly behind the wave that plays, so you can see the difference. Changing the bars, a preset or ZERO PHASE afterwards drops the drawing, since it no longer describes what plays. The drawing is saved with the session.

With DRAW off, or CUSTOM off, or with the Random source (whose wave cannot be replaced by a drawing), clicks in the strip set CHOP's steps as before; the strip's caption says which (see [What a click in the strip does](#what-a-click-in-the-strip-does-and-when-you-hear-it)).

### Listening exercise: build, break and draw a wave

Play C4 with the filter off, Source set to Oscillator.

1. **Build a sawtooth.** Switch CUSTOM on, choose HARMONICS, click SAW, then BUILD. The first bar alone is a pure sine; each harmonic that joins makes the tone brighter and the cycle in the SHAPE strip more like a ramp. At 32 the readout says *Gibbs: 9% overshoot at the jump*: the ripple beside each jump never goes away, however many harmonics you add. That is the Gibbs phenomenon, and it is why a band-limited sawtooth is never quite straight.
2. **Hear that phase does not matter.** Click TRIANGLE, listen, then click ZERO PHASE. In the strip the straight sides bend into rounded humps; the sound does not change. (SQUARE would show nothing here: its phases are already 0.) The ear hears the harmonics' levels, not how they line up.
3. **Make it alias.** Click SAW again and play high, around C7, with the SPECTRUM showing. Switch NAIVE on and play a slow rising run: the note goes up, but the red folded partials move down, a whistle against the melody. Switch NAIVE off and they are gone.
4. **Draw a wave.** Switch DRAW on and draw a shape with a flat top and a steep fall. When you let go, the bars show its harmonics and the faint line shows how far 32 harmonics are from your drawing. Draw a smooth hill and it comes back almost exactly.

## Sidebands and memory

Everything so far makes **harmonic** sounds: partials at whole multiples of the note, so the ear hears one pitch. This chapter adds the two oldest ways of making sounds that are not like that, and a third stage that colours a sound by remembering it (v1.13.0):

- **RING** multiplies each voice by a hidden sine wave, the carrier. Every partial splits into a pair, one above and one below, and unless the carrier's frequency is a whole multiple of the note, the pairs fall between the harmonics: bells, gongs and metal.
- **INDEX** uses the same carrier for **FM**, swinging the phase the wave is read at. That adds a family of partials, the **sidebands**, either side of every harmonic, as many as INDEX is high: the sound of Yamaha's DX7.
- **CHARACTER** is a nonlinear stage after the voices are mixed. Unlike FOLD or DRIVE it has a **memory** of the last 64 samples, so it treats low and high notes differently.

All three start off: at RING MIX 0%, INDEX 0 and CHARACTER MIX 0% a session sounds exactly as it did before v1.13.0. The controls are described in [The RING tab](#the-ring-tab-ratio-hz-track-mix-and-index) and [CHARACTER and MIX](#character-and-mix); this chapter is about what they do to the sound.

![The SOURCE panel with the RING tab chosen: the SHAPE strip shows a sine, and the knob row under it holds RATIO at 1.00x, HZ at 440 Hz dimmed, a lit TRACK switch, MIX at 0%, INDEX at 0.00 and its VEL at 0.00.](images/fig14-ring-tab.png)

Figure 14. The SOURCE panel with the RING tab chosen (v1.16.5 at 150%; the VEL knob beside INDEX came in v1.16.1). *Actual application capture.* HZ is dimmed because TRACK is on: the carrier follows the note at RATIO times its pitch.

### Ring modulation: every partial splits in two

*(regular)*

Multiplying two sines gives their sum and their difference, and nothing else:

```equation
cos a · cos b = ½ [ cos(a − b) + cos(a + b) ]
```

So with RING MIX at 100%, each partial at frequency f, played against a carrier at f<sub>c</sub>, becomes two partials, at f + f<sub>c</sub> and |f − f<sub>c</sub>|, each half as loud (−6 dB); the original partial and the carrier are both gone. A sine at A3 (220 Hz) ring-modulated at RATIO 2 (a 440 Hz carrier) becomes 660 Hz and 220 Hz: exactly the note and its third harmonic, measured at −6.02 dB each, with everything else 150 dB down. Between 0% and 100%, MIX blends the plain voice with the product.

Whether the result sounds pitched depends only on RATIO:

| RATIO | The products land at | What you hear |
|---|---|---|
| A whole number (1, 2, 3 …) | Whole multiples of the note | A harmonic sound, brighter or hollower (at 1 a sine becomes its octave, plus a steady offset) |
| A half (0.5, 1.5 …) | Odd multiples of half the note | A harmonic sound an octave down: the products are harmonics of note ÷ 2 |
| Anything else (1.41, 2.76 …) | Between the harmonics | A bell, a gong, struck metal: the ear no longer finds one pitch |

With **TRACK off**, the carrier stays at HZ whatever you play, so the products move the opposite way from the note on one side: play up a scale and the difference partials fall. At a low HZ (30–100 Hz) that is the talking-robot buzz of Fixed Robot (program 29); at a few hundred hertz, every note rings with the same metallic colour.

Ring modulation acts after the oscillator's band-limiting, so a product above half the sample rate folds back down as aliasing: nothing removes it. A bright wave with a high RATIO, played high, folds the most; the SPECTRUM marks those folded products in red for the Oscillator source, as it marks NAIVE's, and draws the carrier as a dashed line. To keep them few, use a lower RATIO, play lower, or let the filter take out the highs (it comes after the ring).

### FM: sidebands by the Bessel functions

*(regular)*

**INDEX** sends the same carrier to the oscillator's phase instead: the wave is read up to INDEX radians ahead of and behind where it would be, at the carrier's rate. This is phase modulation, the form Yamaha's FM synthesizers use, and for a sine carrier it gives the same spectrum as frequency modulation. Each harmonic grows sidebands at ± 1, 2, 3 … times the carrier's frequency, with levels set by the Bessel functions of INDEX:

```equation
sin(ωt + I sin(ω_c t)) = Σ_{n=−∞}^{∞} J_n(I) sin((ω + n ω_c) t)
```

The higher INDEX, the more sidebands carry energy, about INDEX + 1 on each side. At INDEX 2.4 the original frequency disappears altogether (J<sub>0</sub>(2.4) ≈ 0), as long as no other sideband lands on it (at RATIO 0.5, 1 and 2 one does, so it only dips), and at INDEX 5 the strongest sidebands are three and four steps out. NeonSynth's sidebands match the Bessel functions exactly (measured to within 0.001 dB at INDEX 1, 2.4 and 5), which makes the RING tab a good place to see the formula above on the SPECTRUM.

RATIO sets how far apart the sidebands are. At RATIO 1 they land on the harmonics, so FM only changes the brightness: the electric pianos and brass of FM Electric Piano and FM Brass (programs 30 and 32). At RATIO 0.5 they also fill in the frequencies halfway between, so the pitch drops an octave: FM Bass (program 31). At other ratios the sound turns inharmonic, as with RING.

FM works on the Oscillator and Random sources, CUSTOM included. The band-limiting follows the swinging phase, which keeps the main sidebands clean, but the outer sidebands reach about (INDEX + 1) × the carrier's frequency, and at high notes they pass half the sample rate and fold back as aliasing. Measured on a sine at 48 kHz with the filter off, the folded part stays 70 dB or more below the sound up to C6 at RATIO 1, whatever the INDEX; at C7 it rises to −54 dB at INDEX 6 and −17 dB at INDEX 10 (−24 and −4 dB at RATIO 1.41), which is why a high INDEX sounds harsh and grainy at the top of the keyboard. Keep INDEX lower for high notes, or close the filter a little. Sample and Granular ignore INDEX (it is dimmed for them). INDEX stays the same for the whole note (VEL can set it per note, at its start); a real FM piano also lets its brightness fade, which the factory presets imitate with the filter envelope.

### CHARACTER: a stage with memory

*(unusual)*

FOLD and the filter's DRIVE are **memoryless**: each output sample depends only on the input sample at that moment, so they treat every frequency alike. CHARACTER is a **Volterra** stage: each output sample is a weighted sum over the last 64 input samples, of the input itself, of x·|x| and of x³:

```equation
y[n] = Σ_{i=0}^{63} h1[i] x[n−i] + Σ h2[i] x[n−i] |x[n−i]| + Σ h3[i] x[n−i]³
```

The first sum alone is a filter; the other two add harmonics; and because all three remember, the colour depends on the frequency as well as the level. Both x·|x| and x³ are odd functions, so CHARACTER adds **odd** harmonics (the 3rd, 5th, 7th …), never even ones. Its harmonics grow faster than the note: the x·|x| part rises 12 dB for every 6 dB more input, the x³ part 18 dB. So a soft note passes nearly clean and a loud chord grows gritty, the way a real circuit behaves.

The six kernel sets are adapted from the author's VolterraFilter plugin (under the MIT licence; its notice is at the end of this manual), scaled so that a low note passes at the same level whichever set you choose: MIX then changes the colour, not the loudness. What each one does, measured at MIX 100% on a 220 Hz sine:

| CHARACTER | Its 3rd harmonic at −6 / −18 dBFS | Its filter | In short |
|---|---|---|---|
| Analog Warmth | −61 / −70 dB | A gentle low-pass, −6 dB at 5 kHz | Rounder and a little darker; the quietest colour |
| Tape Slap | −56 / −82 dB | A dark low-pass, −16 dB at 5 kHz | Dull and soft, with grit only on loud notes |
| Glass Harmonic | −66 / −82 dB | A dip between 5 and 10 kHz | A glassy, slightly hollow top |
| Metallic Klang | −30 / −42 dB | Flat | The strongest odd harmonics: hard and brassy |
| Sub Octave | −32 / −43 dB | A soft low-pass | A strong odd-harmonic saturator; despite its name it adds no sub-octave |
| Bitecrusher | −38 / −64 dB | Nearly flat | Bright and biting when loud, clean when soft; on loud chords it raises the level well above full scale (see below) |

CHARACTER runs at three times the sample rate, because its cube makes harmonics up to three times as high and they would otherwise fold back as aliasing (measured at least 88 dB down for a full-scale 5 kHz sine; high notes alias more, and for a full-scale sine near 8 kHz Sub Octave's aliasing is 77 dB down, 82 dB at −6 dBFS). That costs 60 samples of delay, which NeonSynth reports to the DAW while MIX is above 0%. It runs once for the whole instrument, after the voices are mixed, so a chord is coloured as a chord: notes that share the stage also make intermodulation products, as they would through one amplifier.

### Listening exercise: hear CHARACTER clearly

CHARACTER is easy to miss. Its harmonics grow faster than the note, so soft or single notes pass nearly clean; many presets use only part of its MIX; and a bright wave such as a sawtooth already has strong harmonics that hide the new ones. The clearest test is the opposite: pure sines, played as a loud chord. Load **Sub Octave Saturator** (program 89), a sine bass with CHARACTER at MIX 100% and no other effect.

1. **Hold a loud chord.** Turn HOLD on so that your hands are free, and play C2, G2, C3, E3 and G3 hard. Without CHARACTER this sound is five sines and nothing else, so every other line on the SPECTRUM comes from CHARACTER.
2. **Take it away and bring it back.** Drag MIX, the bar under the CHARACTER menu, from 100% down to 0% and up again. At 0% the chord is smooth and hollow; at 100% it gains an edge and gets slightly louder (about 1 dB).
3. **Play it softly.** Switch HOLD off and play the same chord as gently as you can. The effect nearly disappears. Measured on this chord, the strongest new partial is 29 dB below the loudest note at full velocity (127), and 39 dB below it at velocity 30.
4. **Make it stronger.** Play the loud chord again and choose Metallic Klang in the CHARACTER menu, the set with the strongest odd harmonics. The strongest new partial rises to about 25 dB below the loudest note.

Two more presets to compare, again moving MIX between its preset value and 0%:

- **Klang Brass** (program 88) plays Metallic Klang on a square wave. The square has odd harmonics of its own, so a single note hardly changes, but a loud chord turns rougher and about 2 dB louder.
- **Glass Choir** (program 34) shows the other half of CHARACTER, its filter. MIX darkens the sound by the same amount whether you play softly or loudly, because a filter doesn't depend on the level.

**Bitecrushed Lead** (program 90) is not a good first test: its sawtooth hides nearly all that CHARACTER adds, and moving MIX changes very little, even on a loud chord.

### Drawn CHOP depths

*(unusual)*

CHOP's steps can now be chopped part of the way, each one by its own depth (see [The SHAPE strip](#the-shape-strip)). A chopped step plays at 1 − OVERTONE × depth, so with OVERTONE at 100% a step at half depth is halved. A ramp of depths across the 16 steps turns each cycle into a small envelope, and since CHOP works on every cycle, that shape becomes timbre at audio rates and rhythm at slow, sequenced ones (Gated Ramp, program 35).

### Listening exercise: split a harmonic, make a bell, count the sidebands

Play A3 with a Sine, the filter off, and the SPECTRUM showing. Choose the RING tab.

1. **Split one partial.** Set RATIO to 3 and turn MIX up to 100%. The single line at 220 Hz becomes two, at 440 and 880 Hz: the difference and the sum with the 660 Hz carrier, and 220 Hz itself is gone. Turn MIX back to 50% and it returns beside them.
2. **Make a bell.** Switch the Waveform to Sawtooth, keep MIX at 100% and turn RATIO slowly from 1 to 2. At whole and half numbers the sound locks into a pitch; between them it rings like metal. Stop at 1.41 and play a few notes: each has its own clang (this is Ring Clang, program 28).
3. **Count the sidebands.** Back to a Sine, MIX at 0%, RATIO still at 1.41. Raise INDEX slowly: first one pair of sidebands appears, then two, then more, each new pair one step of the carrier (310 Hz) further out; those that would fall below 0 Hz come back up from it. At about 2.4 the note's own line at 220 Hz vanishes for a moment, as J<sub>0</sub> crosses zero. Now set RATIO to 1 and sweep INDEX again: every sideband lands on a harmonic of the note, and one of them on 220 Hz itself, so that line falls and rises at other settings of INDEX.
4. **Hear memory.** Load Sampled Pad (program 6), choose CHARACTER Metallic Klang and raise its MIX to 100%. Play a note softly, then a chord loudly: the soft note is barely touched, the loud chord grows edges. Then try the same with the filter's DRIVE instead, which colours every note alike.
5. **Draw a ramp.** Choose the SHAPE tab, a Sawtooth, OVERTONE at 100%, and drag a line from the top left of the strip to the bottom right. Each cycle now fades in; play a low note to hear it as a buzz, then load Gated Ramp to hear the same idea sequenced.

## Feedback: a sound that plays itself

Every sound so far runs one way: the source makes a wave, and the stages after it shape it. Since v1.14.0 each voice can also listen to itself. It takes its own output just after the filter, the **tap**, and sends it back to three places earlier in the voice. A sound that feeds on itself changes from moment to moment by its own rules, so it moves, rings or growls even when you hold one key and touch nothing. This is how analogue synthesists made unstable, living tones, and it is the idea behind a plucked string, which rings because its own vibration keeps returning along it.

The three routes are on the **FEEDBACK** page (the **[FEEDBACK]** tab in the header, or Ctrl+2; see [Pages: PLAY, FEEDBACK and FX](#pages-play-feedback-fx-and-grain)). → PITCH and → FOLD run from −100% to +100% and → DELAY from −98% to +98%; at 0 each is off: with all three at 0 the voice is exactly as it was before v1.14.0.

![The FEEDBACK page: on the left a picture of the voice's chain, OSC, CHOP, NOISE, FOLD, AMP, a plus sign, DRIVE, FILTER, a dot marked tap, and PAN, with three lit lines running back from the tap: one above to OSC labelled PITCH -30%, one above to FOLD labelled FOLD +80%, and one below through a box reading 1.50 x period into the plus sign, labelled DELAY +40%. On the right six knobs: PITCH at -30%, FOLD at +80%, DELAY at +40%, TUNE at 1.50, VEL at 0% and LFO at 0%.](images/fig16-feedback-page.png)

Figure 16. The FEEDBACK page with three routes working (v1.16.5 at 150%; VEL came in v1.16.1, LFO FEEDBACK in v1.16.5, both at 0 here). *Actual application capture.* Each line from the tap lights up as its amount grows; a route at 0 is drawn dashed.

### → PITCH: the voice swings its own phase

*(unusual)*

**→ PITCH** feeds the tap into the oscillator's phase, the same input **INDEX** uses for FM (see [FM: sidebands by the Bessel functions](#fm-sidebands-by-the-bessel-functions)). The difference is the modulator: FM uses a clean sine carrier, while → PITCH uses the voice's own filtered sound, so every change in the sound changes how it is modulated. A little adds edge and a slight growl; more makes the tone rough and restless. Positive and negative amounts sound different, because the filter's phase decides which way the loop pushes. At 100% the phase swings by about a third of a cycle on an ordinary note, and by half a cycle at most when the filter rings or the comb builds the level up.

→ PITCH works on the Oscillator and Random sources, as INDEX does; on Sample and Granular its knob is dimmed and does nothing. To keep the high notes clean, the feedback is smoothed above about 3 kHz, so → PITCH is a little gentler on very high notes.

### → FOLD: a fold that moves with the wave

*(unusual)*

**→ FOLD** moves the fold's **DRIVE** up and down with the tap, sample by sample: with a positive amount the drive rises while the voice's filtered output is above zero and falls while it is below, so one half of each wave folds harder than the other; a negative amount swaps the halves. The fold's output stays within its range, so folding harder adds harmonics, not level. Because the tap is the voice's own sound, the shape keeps changing with it: a growl on a bass, a scream on a lead. It needs **FOLD** above 0 to be heard (see [FOLD and DRIVE](#fold-and-drive)), and like → PITCH it works on the Oscillator and Random sources.

### → DELAY and TUNE: a comb tuned to the note

*(unusual)*

**→ DELAY** sends the tap round a short delay and back into the voice, just before the filter's drive. A sound that returns after a fixed time reinforces the frequencies whose waves line up with it: a **comb** of peaks, evenly spaced. **TUNE** sets the delay as a multiple of the note's period, so the comb follows the note: at TUNE 1 the peaks sit on the note's harmonics and the sound rings at its own pitch, like a string. The TUNE knob snaps to whole and half ratios (0.25, 0.5, 1, 1.5, 2 … 4; hold **Shift** for any value, double-click for 1; automation from a DAW can set any value): 0.5 rings an octave higher, 2 an octave lower, and 1.5 rings partly between the harmonics, which sounds like a bell.

- **Positive amounts** ring on every harmonic of the comb. With a short, percussive note (a fast ATTACK and DECAY, SUSTAIN at 0) you hear a plucked string: the click starts the comb and the comb rings on after the note has ended.
- **Negative amounts** ring an octave lower, on the odd harmonics only: hollow, like a clarinet. This is clearest on short notes; a held wave has little energy at those frequencies.
- **CUTOFF damps the ringing** (with the filter ON in its low-pass mode), because the filter is inside the loop: each trip round the loop passes through the filter again, so a lower cutoff loses the highs faster, exactly as a real string loses its brightness as it rings. In high-pass mode CUTOFF thins the low end of the ringing instead; with the filter OFF nothing damps it but the amount.

→ DELAY works on all four sources. It stops at ±98% so that the comb always dies away, but near the limit that takes a while: at 98% each trip round the loop keeps 98% of the sound, so while a key is held the ringing takes about 340 trips to fall 60 dB, about 5 seconds for C2 at TUNE 1 and four times as long at TUNE 4 (a lower CUTOFF shortens it). Once the amp envelope has ended, after RELEASE, the ringing is faded out at 60 dB per second, and the voice ends within about 1.8 seconds. NeonSynth includes that time in the tail it reports to the DAW, so an offline render does not cut it off.

### LFO FEEDBACK: let the LFO move the routes

*(advanced)*

Since v1.16.5 the **LFO** knob on the FEEDBACK page, beside the VEL knob, lets the MODULATION panel's LFO swell and thin all three routes together: each route's amount is multiplied by 1 + LFO × the knob, so at +100% a route is twice what you set when the LFO is at its peak and nothing when it is at its trough, and a negative setting turns it round. A route you have set to 0 stays off. At 0, the knob's initial value, nothing changes. A short tag on the loop picture shows the amount. See [LFO FEEDBACK: the loop that breathes](#lfo-feedback-the-loop-that-breathes), and the preset **Breathing Feedback** (program 58).

### Listening exercise: find the edge

1. Load **Tuned Comb Pluck** (program 38) and play a few notes. Lower **CUTOFF** and hear the ringing grow shorter and darker. Set **→ DELAY** to −95%: each note now rings an octave lower and sounds hollow.
2. Set **TUNE** to 1.5, then 0.5, then 2 while you play. Watch the box under the loop picture follow it.
3. Load **Feedback Growl** (program 37) and hold a low note. Turn **→ FOLD** slowly from 0 to 100%: the growl grows with it. Then try −60%: the other half of each wave now folds harder, a different growl.
4. Choose the Oscillator source with a Sine and set **→ PITCH** to 20%, then 50%, then 80% while you hold a note, watching the SPECTRUM. Find the point where the tone stops being steady and starts to rattle: that is the edge of instability. Lower the **CUTOFF** and hear the edge move: the filter decides how much comes back.
5. Set → PITCH to 30% and → FOLD to 30% on a held note. Set the LFO to Sine at 0.2 Hz, then turn **LFO** (LFO FEEDBACK) up to +80%: the growl swells and clears every five seconds. Turn it to −80% and the breathing runs the other way.

## Space: chorus, echo and reverb

Everything so far happens inside a voice. Since v1.15.0 the sound of all the voices together can pass through two effects, and both are made of the same simple thing: a **delay**, the sound played back a moment later. A delay of a few milliseconds that keeps moving, added to the sound, makes it thicker and wider: a **chorus**. A delay of a tenth of a second or more, fed back into itself, makes the sound repeat: an **echo**. A third effect, the **reverb**, is a great many short delays mixed together, so the sound fills a room; it is added in v1.15.1 (see [REVERB](#reverb-size-damping-mix)).

The effects are on the **FX** page (the **[FX]** tab in the header, or **Ctrl+3**; see [Pages: PLAY, FEEDBACK and FX](#pages-play-feedback-fx-and-grain)), in the order they work: CHORUS, then ECHO, then REVERB. They act after CHARACTER and the LFO's tremolo and before **GAIN** and the output's soft clipper, so GAIN still sets the final level and the output still never passes −1 dBFS. Each has a **MIX** knob, the right-most in its box, and a light that is on while its MIX is above 0. At MIX 0 an effect is off and costs nothing; with all three at 0 NeonSynth sounds exactly as it did before v1.15.0.

![The FX page: three boxes from left to right joined by arrows. CHORUS, its light on, shows two wavy lines, one solid and one dashed, and the knobs RATE 0.80 Hz, DEPTH 50% and MIX 40%. ECHO, its light on, shows a strip of bars that shrink from left to right, alternately up and down, the SYNC and PING-PONG switches lit, a menu reading 1/8. in place of the TIME knob, and FEEDBACK 45%, TONE 6.0 kHz and MIX 30%; under it the hint reads repeats every 1/8. (375 ms), L and R in turn. REVERB, its light on, shows its decay as a solid line for the lows and a dashed one for the highs, and SIZE 60%, DAMPING 40% and MIX 25%.](images/fig17-fx-page.png)

Figure 17. The FX page with the chorus, the echo and the reverb working (v1.16.5 at 150%). *Actual application capture.* The echo's strip draws its repeats as they fade, on a 48 dB scale: left repeats upward, right ones downward.

### CHORUS: RATE, DEPTH, MIX

*(regular)*

The chorus adds two copies of the sound, one on each side, each delayed by between 5 and 25 milliseconds. The delays keep moving, swung by a slow wave, and a moving delay changes the pitch a little as it moves (the copy is played back slightly faster while its delay shrinks, slightly slower while it grows), so each copy drifts in and out of tune with the original. Several voices slightly out of step and out of tune is what an ensemble sounds like, and why the effect is called a chorus.

| Control | What it does | Range | Initial value |
|---|---|---|---|
| RATE | How fast the delays swing. Slow is a gentle shimmer; 5 Hz is closer to vibrato. | 0.05–5 Hz | 0.6 Hz |
| DEPTH | How far they swing: 0 holds both copies at 15 ms, 100% swings them over the whole 5–25 ms. More is wider and more detuned. | 0–100% | 50% |
| MIX | From the sound alone (0, off) to the two copies alone (100%). 40 to 60% is the classic chorus. | 0–100% | 0 |

The two copies swing a quarter of a cycle apart, so when one side's delay is growing the other's is near its turn: the left and right sides differ, and a sound in the middle spreads across the stereo field. The picture above the knobs shows the two delays over four seconds, the left solid and the right dashed. MIX fades between the sound and the copies rather than adding them, so the chorus is never louder than the sound itself; at about 50%, broad sounds such as chords lose about 3 dB of power, as the two halves partly cancel.

### ECHO: TIME or SYNC, FEEDBACK, TONE, PING-PONG, MIX

*(regular)*

The echo plays the sound back after a fixed time, then feeds each repeat back in to be repeated again, each a little quieter and a little darker than the last.

| Control | What it does | Range | Initial value |
|---|---|---|---|
| SYNC | On: the time between repeats is a note length at the tempo (the DAW's, or the sequencer's TEMPO in the Standalone), chosen in the menu that takes TIME's place. Off: it is TIME. | on / off | on |
| Note length (SYNC on) | 1/2, 1/4. (dotted), 1/4, 1/4T (triplet), 1/8., 1/8, 1/8T, 1/16., 1/16. | | 1/8. |
| TIME (SYNC off) | The time between repeats. | 1 ms–2 s | 350 ms |
| FEEDBACK | How much of each repeat comes back: 0 gives one repeat, 50% repeats that fall 6 dB each time, 95% (the most) a long trail. | 0–95% | 35% |
| TONE | A low-pass filter inside the loop: each repeat passes through it once more, so a lower TONE darkens the trail faster, like a tape echo. | 500 Hz–20 kHz | 6 kHz |
| PING-PONG | On: the repeats take turns, left, right, left. Off: each repeat is on both sides. | on / off | on |
| MIX | How loud the repeats are. The sound itself stays at its own level whatever MIX is. | 0–100% | 0 |

The readout under TIME shows the time in milliseconds even with SYNC on, and the hint under the knobs says it in words ("repeats every 1/8. (375 ms), L and R in turn"). When the time changes, from the knob or from the tempo, the repeats glide to the new time over about a twentieth of a second instead of jumping, so they bend in pitch for a moment, as a tape echo does when its heads move. A soft limiter inside the loop keeps the repeats below full scale whatever you set, and every setting dies away: even at 95% each repeat is at least 0.45 dB quieter than the one before.

That can take a long time. At 95% the repeats need about 270 trips to fall below −120 dBFS, which at a dotted eighth at 120 BPM (375 ms) is about 100 seconds. NeonSynth tells the DAW how long its sound may go on after the last note (its *tail*), and with the echo on that tail follows FEEDBACK and the time, up to about 14 minutes at 95% and a 3-second echo; a DAW exporting a project waits for it, so the end of an export is not cut off. The reverb adds to the tail too, when its MIX is above 0: twice its decay time plus a tenth of a second, from about 0.9 s at SIZE 0% to 12.1 s at 100%. Lower FEEDBACK, or set the echo's or the reverb's MIX to 0, if an export runs on longer than you want.

### REVERB: SIZE, DAMPING, MIX

*(regular)*

The reverb makes the sound fill a room. The sound comes back again and again, from many short reflections that each arrive a little quieter, and the highs die sooner than the lows, as they do in a real room. It is the last of the effects, after ECHO and before GAIN.

| Control | What it does | Range | Initial value |
|---|---|---|---|
| SIZE | How big the room is. It sets the decay time, the time for the room to fall 60 dB, from 0.4 s at 0% to 6 s at 100% (on a logarithmic scale), and it scales the length of the reflections, so a larger room also rings longer. | 0–100% | 50% |
| DAMPING | How much sooner the highs die. At 0% the highs and lows die at nearly the same rate (the highs are let through up to 18 kHz); at 100% the highs are cut back to 1.5 kHz and die much sooner than the lows. | 0–100% | 40% |
| MIX | How loud the room is. The reverb adds the room to the sound; it does not fade the sound out. 0 is off, 50% adds half the room, 100% adds the full room, which sits about 6 dB under the dry sound. | 0–100% | 0 |

The picture under the knobs sketches the decay over three seconds: the lows fall as a solid line over one decay time, and the highs as a dashed line that falls several times sooner, the more DAMPING is up. It is a sketch of the behavior, not an exact curve. SIZE and DAMPING glide to new values over about a twentieth of a second, so turning them does not click, and the reflections move with SIZE rather than jumping. MIX adds the room on top of the sound, as the echo's MIX adds its repeats (the chorus's MIX is the one that fades between the sound and its copies): the sound itself stays at its own level whatever MIX is, so raising MIX only makes the sound bigger and louder, never drier or quieter. At MIX 0 the reverb is skipped and the sound is exactly what it was in v1.15.0; at 50% you hear the full sound plus half the room; at 100% the full sound plus the full room.

### What the scope and the meters show

The scope, the spectrum and the meters show the sound after the effects, as you hear it: the chorus's widening and the echo's repeats are there to see. In the Standalone on a one-channel (mono) output device, the effects still work in stereo and the two sides are added together at the end, so the sound is the same, only summed: PING-PONG's alternation is then heard as plain repeats.

### Listening exercise: one delay, four sounds

1. Load **Chorused Strings** (program 44) and hold a chord. Turn the chorus **MIX** down to 0 and back to 50%: the sound narrows to the centre and thins, then spreads again. Raise **DEPTH** to 100% and **RATE** to 5 Hz: the shimmer becomes a wobble, the copies now detuned like a vibrato.
2. Load **Dub Chord** (program 43) and play a chord on the off-beat. Raise **FEEDBACK** towards 90% and lower **TONE** to 800 Hz: the trail grows long and dark. Switch **PING-PONG** off and hear the repeats return to the middle.
3. With the echo still on, switch **SYNC** off and turn **TIME** down slowly to 20 ms, then 5 ms, with FEEDBACK at 80%. Below about 30 ms the repeats are too close to hear apart and fuse into a tone: the echo has become a comb, the same effect as → DELAY on the FEEDBACK page, only on all the voices at once and not tuned to the note (see [→ DELAY and TUNE](#-delay-and-tune-a-comb-tuned-to-the-note)).
4. Load **Tubular Bells** (program 24) and play a few notes: its echo is set low (MIX 18%) to give the bells room around them rather than to be heard as repeats.

## Shaping a sound

### Envelope: ATTACK, DECAY, SUSTAIN, RELEASE

*(regular)*

The amplitude envelope sets how each note grows, settles, and fades. Attack, Decay, and Release are times; Sustain is a level, not a duration.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| ATTACK | Time to rise to the attack peak. | 1 ms–5 s | 10 ms |
| DECAY | Time to move from the peak to the sustain level. | 1 ms–5 s | 100 ms |
| SUSTAIN | Level maintained while the note remains held. | 0–100% | 70% |
| RELEASE | Fade time after note release. | 1 ms–10 s | 300 ms |

The initial values are those of a new instance, not settings inherited from a saved session.

For a pluck, try a short attack, a moderate decay, and low sustain; for a pad, try a slower attack and longer release. If a sample ends first, a long envelope cannot create audio beyond the available sample, unless playback is looped.

The envelope graph shows the shape and the positions of sounding voices. It is also a control: drag its four points to set the envelope by eye.

| Point | Drag | Sets |
|---|---|---|
| A, the peak | left or right | ATTACK: further right is a slower attack |
| D, the end of the decay | left or right | DECAY |
| S, the sustain level | up or down | SUSTAIN: the height of the held part |
| R, the end of the release | left or right | RELEASE |

The value appears in the top-right corner of the graph while you drag. Double-click a point to return it to its initial value. Each drag reaches the DAW as one gesture, like turning the knob, so it records cleanly as automation. Dragging the empty part of the graph does nothing. Sustain changes are smoothed, and a note released during Attack or Decay still begins its release from the level it has reached.

![Two level-against-time graphs. Top: a note held for 1.2 s rises linearly to a peak in 300 ms, falls to the sustain level of 50% in 300 ms, holds, and falls to zero in 500 ms after the key is released. Bottom: a note released after 150 ms, during the attack, falls from the level it had reached, 50%, to zero in 500 ms.](images/fig04-envelope.png)

Figure 4. The amplitude envelope. *Plot derived from rendered audio:* a sine at A6 was rendered at 48 kHz with ATTACK 300 ms, DECAY 300 ms, SUSTAIN 50% and RELEASE 500 ms, and the plot shows the peak level in each 2 ms frame, scaled so that 1 is the attack peak. Both curves are measured, not drawn: the sustain measures 50.1% and the early release starts from 50.0%. The labels and the dotted key-down and key-up lines were added.

### PITCH: a drop at the start of each note

*(regular)*

The **PITCH** tab on the ENVELOPE panel (v1.15.0) holds a third envelope, for pitch, with only two controls: each note starts **AMOUNT** semitones away from its pitch and falls back to it over **DECAY**. The fall is fast at first and slows as it nears the note, the way a struck drumhead's pitch falls as its vibration dies, and the way the ear expects a drop to sound.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| AMOUNT | How far from its pitch each note starts: up (+) or down (−). 0 is off. | −48 to +48 semitones | 0 |
| DECAY | How long the pitch takes to get back to the note (to within a thousandth of AMOUNT). | 1 ms–5 s | 100 ms |

A large AMOUNT with a short DECAY is the thump of a drum machine's kick (+36 semitones over 60 ms: **Analog Kick**, program 41) or a tom (**Pitch-Drop Tom**, 45); a long DECAY makes a laser or a siren (**Laser Zap**, 42); a few semitones over 10 to 30 ms adds a click of attack to a pluck or a bass. The graph on the tab draws the drop: drag its square point up or down for AMOUNT and its round point left or right for DECAY, or double-click a point to reset it, as on the AMP and FILTER tabs.

The pitch envelope moves the note's pitch together with GLIDE, the bend and the vibrato, so it works on all four sources, and on everything that follows the note: the FM carrier, the ring modulator's carrier with TRACK on, and → DELAY's comb. A new note restarts it; a LEGATO note or a sequencer SLIDE step does not, so a sliding line keeps its smooth glide. AMOUNT and DECAY are read when a note starts: turning them changes the next note, not the one already sounding.

### Filter

*(regular)*

Enable **ON** to use the filter; disable it to bypass it (the change crossfades over 10 ms). The filter is a two-pole state-variable filter, 12 dB per octave, one per voice. With its new controls at their initial values it is the plain low-pass of earlier versions, and a session saved before v1.8.0 sounds exactly as it did.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| CUTOFF | The frequency where the filter starts to act. | 20 Hz–20 kHz | 2 kHz |
| Mode | What the filter keeps: **Low-pass** the lows, **High-pass** the highs, **Band-pass** a band around the cutoff, **Notch** everything except that band. | four choices | Low-pass |
| RES | Resonance: boosts the frequencies at the cutoff. From about 98% the filter rings on its own. | 0–100% | 0% |
| DRIVE | Soft-clips the sound before the filter, so new harmonics meet the resonance. | 0–100% | 0% |
| ENV | How far the filter envelope moves the cutoff, in octaves; negative values close the filter. | −5 to +5 octaves | 0 |
| VEL | How far a full-velocity note raises the cutoff, in octaves (softer notes less). | 0 to +4 octaves | 0 |

The engine limits the actual cutoff to 20 Hz and to 45% of the audio sample rate. All four modes come from the same two internal states of the filter: low-pass and high-pass are its two ends, band-pass the middle, and notch the low-pass and high-pass added together. Changing mode while a note plays crossfades over 10 ms.

**Resonance.** At 0% the filter is flat up to the cutoff (Butterworth). Raising RES lowers its damping: about Q 2 at 50% and Q 10 at 90%, so a narrow peak forms at the cutoff. From about 98% the damping is below zero and the filter oscillates by itself, a sine at the cutoff frequency. A limiter built into the filter holds that ringing at roughly the level of the note, the same at every cutoff from 100 Hz to 5 kHz, and makes it follow the note's amplitude envelope, so it fades with the release and ends in silence. The ringing pitch follows CUTOFF, not the key you play.

**Drive.** DRIVE pushes the sound into a soft clipper in front of the filter, by up to 20 dB. Peaks at the note's own level stay where they are, quieter parts are raised, so the sound becomes denser and brighter rather than louder; with resonance up, the new harmonics excite the peak. Drive is smoothed and anti-aliased. It is separate from the SHAPE strip's DRIVE, which sets how hard the wavefolder folds.

**Filter envelope.** Click **FILTER** in the ENVELOPE panel to show the filter's own envelope: the same graph and four knobs (ATTACK, DECAY, SUSTAIN, RELEASE; initially 10 ms, 300 ms, 50%, 300 ms), drawn in magenta, which start with every note and release with it. **ENV** sets how many octaves the envelope's peak adds to CUTOFF. With ENV at 0 the envelope does nothing, whatever its times. Click **AMP** to return to the level envelope.

**Velocity.** **VEL** opens the filter for harder notes: a full-velocity note adds the VEL amount in octaves, a half-velocity note half of it. It is set when the note starts.

For a classic pluck, try Sawtooth, CUTOFF about 200 Hz, RES 40%, ENV +4 octaves, and the filter envelope at 5 ms, 300 ms, 0%, 300 ms. For a dark pad that opens slowly, use a negative ENV with a slow filter attack. The SPECTRUM display draws the filter's response, peak included, for the current mode, cutoff and resonance; drive and the limiter do not change the drawn curve.

![Top: three cycles of a sawtooth at 220 Hz with the filter off (a straight ramp with a sharp drop) and with the filter on at a 1 kHz cutoff (the same ramp with rounded corners). Bottom: the spectrum of both, the filtered one falling below the unfiltered one above the 1 kHz cutoff mark.](images/fig05-filter.png)

Figure 5. What the low-pass filter removes. *Plot derived from rendered audio:* a sawtooth at A3 (220 Hz) rendered at 48 kHz, velocity 100, once with the filter bypassed and once with the cutoff at 1 kHz; the same scales are used in every panel and nothing is normalised. The measured attenuation is about 3 dB at the cutoff and about 24 dB at 4 kHz, which is what a two-pole low-pass (12 dB per octave) gives.

## Movement: LFO, pitch bend and mod wheel

A sound that never changes soon sounds static, however rich it is. The green MODULATION panel (region 7 in Figure 1) makes it move: an LFO that sweeps the pitch, the cutoff or the level by itself, and the pitch bend and mod wheels of your keyboard or controller. Every control in it starts at a value where it does nothing, so a session saved before v1.9.0 sounds exactly as it did.

### The LFO

*(regular)*

An LFO, low-frequency oscillator, is a wave too slow to hear as a note, from one cycle every 50 seconds to 20 cycles a second. Instead of being heard, it moves a control up and down. NeonSynth has one LFO for the whole instrument, and it runs freely: every note shares it, so the notes of a chord move together, and a note that starts later joins the wave wherever it is.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| Shape | **Sine** and **Triangle** swing smoothly; **Square** jumps between two values; **Saw** rises, then drops back; **Random** holds a new random value for each cycle (sample and hold). | five choices | Sine |
| RATE | Cycles per second. | 0.02–20 Hz | 1 Hz |
| SYNC | Replaces RATE with a note length, so the LFO follows the tempo. | 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8, 1/16, 1/8T, 1/16T | off (1/4 when on) |
| PITCH | How far the LFO moves the pitch of every note, up and down. | −12 to +12 semitones | 0 |
| CUTOFF | How far it moves the filter's cutoff, up and down. The filter must be ON to hear it. | −5 to +5 octaves | 0 |
| AMP | How deep it dips the level (tremolo). | 0–100% | 0% |

With all three depths at 0 the LFO does nothing, and the LFO view in the panel is drawn dimmed. A negative depth turns the shape upside down: a rising saw becomes a falling one. The view draws one cycle of the shape with a dot at the current point, and while CUTOFF is not 0 a green band under the filter's CUTOFF slider shows how far the LFO swings it.

**Sync.** With SYNC on and a DAW playing, the LFO takes its position from the song position, so it lands on the beat after you jump or loop. When the transport is stopped, and in the Standalone, it runs freely at the tempo: the DAW's when there is one, otherwise the sequencer's TEMPO.

**Bars follow the time signature.** 4 bars, 2 bars and 1 bar follow the DAW's time signature: in 3/4 a bar is three beats, in 7/8 three and a half. The note lengths (1/2 to 1/16T) are always in beats. With no DAW, a bar is four beats. If the time signature changes during the song, the bar lengths count from the DAW's last bar line.

**Without clicks.** The sudden jumps of Square, Random and Saw are smoothed over 2 ms, enough to stop a click on the level or a resonant filter, too short to soften the rhythm. Changing the shape crossfades over 10 ms, and the three depths glide over 20 ms when you turn them.

**Tremolo only dips.** AMP lowers the level from where it is and never raises it: at 100% the level swings between full and silence, at 50% between full and half. So turning AMP up never pushes the output into the soft clipper.

![Five rows, one for each LFO shape at 2 Hz with AMP at 100%: the level of a held sine note rises and falls as a smooth wave for Sine, as straight ramps for Triangle, jumps between full and silence for Square, rises steadily then drops for Saw, and steps between held levels for Random.](images/fig09-lfo-shapes.png)

Figure 9. The five LFO shapes, heard as tremolo. *Plot derived from rendered audio:* a sine at A4 held, filter off, rendered at 48 kHz with LFO AMP at 100% and RATE 2 Hz (a cycle every 0.5 s); the level is the peak of each 2 ms frame, with 1 the level when AMP is 0 (the dashed line), and every row has the same scales. The measured cycle is 0.499 s; Sine, Triangle, Square and Saw reach from 0.00 to 1.00 (Triangle's lowest point 0.003, Saw's 0.007), and Random held 0.24, then 0.93, then 0.53, changing at each new cycle. The level never rises above the dashed line, and the 2 ms smoothing shows as the slight slope on each jump.

### Listening exercise: hear the LFO clearly

The clearest preset for hearing the LFO is **Wub** (program 107): a sawtooth bass through a resonant low-pass, with a Triangle LFO on CUTOFF at ±2.5 octaves, synced to 1/8. Nothing else in it moves once the note has settled, so all the movement you hear is the LFO.

1. **Hold one low note.** Play C2 and keep it down, or turn HOLD on to free your hands. The sound opens and closes in a steady wobble: four times a second at the initial TEMPO of 120 BPM. In a DAW it follows the song's tempo.
2. **Take the LFO away.** Drag the MODULATION panel's CUTOFF to 0. The wobble stops and the note stands still. Bring it back to +2.5 and the wobble returns. Measured on this note, the part of the sound above 500 Hz rises and falls by about 35 dB with the LFO, and by nothing without it.
3. **Watch it.** The green band under the filter's CUTOFF slider shows how far the LFO swings the cutoff, and on the SPECTRUM the high harmonics rise and fall with it. The filter's curve there stays still, because it shows the CUTOFF knob's own setting.
4. **Slow it down.** Switch the LFO's SYNC off. RATE takes over at 1 Hz, slow enough to follow each sweep up and down.
5. **Change the shape.** Choose Square: the smooth sweep becomes a jump between dark and bright.

Wub moves the filter. To hear the LFO's other two depths as clearly, hold a note or a chord with these presets, and bring the depth to 0 to compare:

- **PITCH: Square Octave Flip** (program 65). The note jumps between an octave below and an octave above the key you hold.
- **AMP: Square Trance Gate** (program 66). The LFO chops a held chord fully on and off, four times a second at 120 BPM.

### Pitch bend and mod wheel

*(regular)*

Pitch bend and the mod wheel respond to MIDI: the pitch-bend wheel and the modulation wheel (controller 1) of any keyboard or controller, on any MIDI channel, and the same messages recorded in a DAW. Both reach every note that is sounding, keyboard notes and the sequencer's alike, so holding a key in Transpose mode and bending bends the whole pattern.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| BEND | How far the pitch-bend wheel moves the pitch at its ends, up and down. | 0–24 semitones | ±2 semitones |
| VIBRATO | How deep the mod wheel's vibrato is with the wheel at the top. | 0–100 cents | 30 cents |

The bend glides over 5 ms so a wheel that sends coarse steps doesn't sound stepped. The mod wheel adds a vibrato at 5.5 Hz, a typical rate for a singer or a violinist, from none at the bottom of the wheel to VIBRATO at the top; it is separate from the LFO, so you can have both. A **Reset All Controllers** message (controller 121) centres the bend and returns the wheel to zero.

Beside each knob a small bar shows where the wheel is. If you move a wheel and its bar stays still, the controller's messages aren't reaching NeonSynth: check its MIDI channel and the DAW's MIDI routing.

All four sources follow the pitch. A Sample note bent far upwards switches to one of its prepared lower-rate copies with a short crossfade, so it stays clean; Granular starts new grains at the bent pitch and moves the running ones with it. A running grain bent up so far that it would read past the end of the sample ends there (v1.11.1).

Earlier versions ignored pitch bend and the mod wheel. A project that contains such messages, recorded with an older version, now responds to them.

### Aftertouch: press a held key

*(regular)*

Many keyboards sense how hard you press a key after it is down. That is aftertouch, and it arrives as MIDI in two forms: **channel pressure**, one value for the whole keyboard, and **polyphonic aftertouch**, one value for each key. Since v1.16.2 NeonSynth uses both. Click **TOUCH** in the MODULATION panel's title row (the **LFO** tab, shown at first, is the panel as it was) to see its controls (Figure 18).

![The MODULATION panel with the TOUCH tab chosen: the line "aftertouch: press a held key harder", the PRES bar at 62%, a picture of recent pressure, and three knobs, CUTOFF at +1.50 oct, AMP at 0% and VIBRATO at 30 ct; below them the BEND, VIBRATO and GLIDE knobs, LEGATO and the pitch bend and mod wheel bars.](images/fig18-touch-tab.png)

Figure 18. The MODULATION panel with the TOUCH tab chosen (v1.16.2 at 150%). *Actual application capture.* The PRES bar and the picture show the pressure received: the picture draws the last 2 seconds, and the dot is the pressure now. Here AT → CUTOFF is at +1.5 octaves and the other two routes are at their defaults.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| PRES | The last pressure received, as a bar and a percentage. It is a display, not a control. | 0–100% | 0% |
| AT → CUTOFF | How far full pressure moves the filter's cutoff, in octaves. Negative values close it. The filter must be ON to hear it. | −5 to +5 octaves | 0 |
| AT → AMP | A swell: the level becomes 1 − depth × (1 − pressure). At 0% pressure does nothing to the level; at 100% a note with no pressure is silent and full pressure plays it at its own level. | 0–100% | 0% |
| AT → VIBRATO | How deep the vibrato is at full pressure, at the same 5.5 Hz as the mod wheel's. | 0–100 cents | 0 |

A route set to 0 is skipped. **AT → AMP never makes a note louder than it would be without aftertouch:** it only turns the level down from the note's own, by less and less as you press. That is also why, at 100%, a key that sends no pressure at all is silent; use 50% or 75% to keep such notes audible. The routes add to the mod wheel's vibrato and to the LFO, and they work on all four sources.

**Two kinds of pressure.** Channel pressure reaches every sounding voice on the keyboard's channel. With polyphonic aftertouch each voice follows its own key. When both arrive, a voice uses the larger of the two. Pressure glides over 20 ms, so a keyboard that sends coarse steps doesn't sound stepped. A note that starts while you are already pressing hears the pressure at once, without waiting for the next message.

**Keyboard notes only.** Channel pressure reaches notes from your keyboard (MIDI channel 1 inside the plugin, see [MIDI scope and limitations](#midi-scope-and-limitations)), not the sequencer's notes, which travel on channel 16. If PRES stays still when you press, the messages aren't arriving: check that the keyboard sends aftertouch and the DAW's MIDI routing, as for the wheels.

*Not in this version:* MPE, in which each finger of an MPE controller has a pressure and a bend of its own on a channel of its own; NeonSynth treats an MPE controller as an ordinary keyboard.

### Voices: from mono to 16

*(regular)*

The 16 voice lights at the top of the window also set how many voices can play. Click a light: click the fourth for four voices, the first for one. With one voice NeonSynth is monophonic (the readout beside the lights says MONO; with more, it says 4 V for four, and so on): each new note takes over the voice that is playing, unless **LEGATO** is on (see [Playing: HOLD, GLIDE and LEGATO](#playing-hold-glide-and-legato)). The lights above the limit are drawn as faint dots. Notes already sounding on them finish normally, so lowering the limit never cuts a note off. The limit is the automatable parameter **Voices**; the initial value is 16.

**Which voice a new note takes.** With fewer than 16 voices, a new note takes a free voice. If none is free, it reuses the oldest voice already playing that note, otherwise the oldest note already released (one held by the sustain pedal counts as held), otherwise the oldest note. At 16 voices the choice is the one NeonSynth has always made. v1.11.0 fixed two faults in this order: a note held by the sustain pedal counted as released, and of two voices on the same note the newer one was taken. A project that uses fewer than 16 voices can therefore sound different from v1.10 where a note is stolen.

### Listening exercise: three kinds of movement

1. Choose Oscillator and Sawtooth, switch the filter ON, and set CUTOFF to about 800 Hz with RES at 40%. Set the LFO to Sine at 0.5 Hz and CUTOFF to +2 octaves, then hold a chord: the sound opens and closes slowly. Raise RATE to 6 Hz for a wobble, then try Square (the tone jumps between dark and bright) and Random (a different brightness on each step).
2. Return CUTOFF to 0. Set AMP to 60% with Triangle at 5 Hz: that is tremolo. Return AMP to 0 and set PITCH to 0.3 semitones at 6 Hz: the LFO's vibrato. Compare it with the mod wheel's.
3. Turn SYNC on, choose 1/8, and run the sequencer with CUTOFF at +2 octaves: the sweeps now land on the steps.
4. With a keyboard that has aftertouch, click the TOUCH tab, switch the filter ON with CUTOFF at 500 Hz, and set AT → CUTOFF to +2 octaves and AT → AMP to 70%. Hold a chord and press harder: the sound swells and opens. Load the preset **Pressure Swell** (Pad) for the same idea with vibrato.

## Playing: HOLD, GLIDE and LEGATO

Three controls change how a note follows the one before it. **HOLD** sits in the header (region 12 in Figure 1); **GLIDE** and **LEGATO** are in the second row of the MODULATION panel, beside BEND and VIBRATO (region 13). All three start where they change nothing, so a session saved before v1.11.0 sounds as it did.

| Control | Meaning | Range | Initial value |
|---|---|---|---|
| HOLD | Keeps keyboard notes sounding after you let go of the keys, until HOLD is switched off. | on / off | off |
| GLIDE | How long a voice takes to slide from the last note it played to the new one. The readout shows **off**, a time in ms, or seconds above 1 s. | 0–2000 ms | 0 (off) |
| LEGATO | With the voice limit at 1 (MONO): a key pressed while another is held glides to the new note without restarting the envelopes. | on / off | off |

### HOLD

*(regular)*

HOLD works like a sustain pedal for the keyboard. While it is on, keys keep sounding after you let go. Switching it off releases them all at once; a key you are still holding keeps sounding until you let it go. The sequencer's own notes are not affected.

In Transpose mode HOLD latches the key: press a key, let it go, and the pattern keeps playing at that key's offset until you press another key or switch HOLD off.

With [ARP](#arp-the-keys-give-the-pitches) on, HOLD keeps released keys in the arpeggio, and new keys add to them, up to 16, until HOLD goes off (with CHORD on, the newest key's chord replaces the last).

### GLIDE

*(regular)*

With GLIDE above 0, each voice slides from the last note it played to the new one. The slide is even in pitch, and it takes the same time whatever the interval: an octave and a semitone both take the GLIDE time. Every source glides: the oscillator, Random, the sample and the grains.

- A voice's first note never glides: it has no note to come from.
- With several voices, each glides from its own last note, so a chord can arrive from several directions at once. For one clear line, set the voice limit to 1.
- Keyboard notes glide whenever GLIDE is above 0. The sequencer's steps glide only into a step after one marked **SLD**, like a 303; the other steps keep their attack whatever GLIDE is set to (see [Ties and slides](#ties-and-slides)).

### LEGATO

*(regular)*

LEGATO acts only with the voice limit at 1, MONO. A key pressed while another is held does not start a new note: the sounding note glides to the new key at GLIDE time, and its envelopes carry on from where they are, with no new attack. Letting go of that key returns to the key still held, the same way. The last key up releases the note as usual. At GLIDE 0 the pitch jumps, but the envelope still does not restart.

With more than one voice LEGATO does nothing: there would be no telling which voice a key belongs to.

### Listening exercise: a mono line that glides

1. Choose Oscillator and Sawtooth, switch the filter ON with CUTOFF about 1.5 kHz, and set ATTACK 5 ms, DECAY 300 ms, SUSTAIN 60%, RELEASE 200 ms. Turn RUN off.
2. Click the first voice light, so the readout says MONO. Set GLIDE to about 150 ms.
3. Play C3, then G3, as separate notes: each note glides up from the last one and attacks again.
4. Switch LEGATO on and play the same two notes overlapping: hold C3, press G3, then let go of G3. The pitch slides up and back with a single attack, like a slurred phrase. Set GLIDE to 0 and repeat: the pitch now jumps, still without a new attack.
5. Switch LEGATO off, set the voice limit back to 16 and GLIDE to 0, and press **HOLD**. Play a chord and let go: it keeps sounding. Switch HOLD off to release it.

### Velocity: how hard you play

*(regular)*

Since v1.16.1 a note's velocity, how hard its key was struck (or, for the sequencer, its step's velocity bar), can change more than its loudness. Five **VEL** knobs each sit beside the control they act on, as the filter's VEL already did (v1.8.0). Their defaults are where velocity did what it did before v1.16.1, so older sessions and presets sound the same.

| Control | Where | What a full-velocity note does | Range | Initial value |
|---|---|---|---|---|
| VEL beside AMP | ENVELOPE panel, AMP tab | How far velocity moves the note's loudness. 100% is velocity as it always was (a note at half velocity is half as loud); 0% makes every note equally loud, as on an organ. | 0–100% | 100% |
| VEL beside INDEX | SOURCE panel, RING tab | Adds this many radians to the FM INDEX: harder notes get brighter. Below 0, harder notes get duller. Oscillator and Random only, like INDEX. | −10 to +10 | 0 (off) |
| VEL beside DRIVE | SOURCE panel, SHAPE strip (the fold) | Adds this many steps to the fold's DRIVE: harder notes fold more, and grow grittier. Below 0, they fold less. It is heard only while FOLD is above 0. | −9 to +9 | 0 (off) |
| VEL beside AMOUNT | ENVELOPE panel, PITCH tab | Adds this many semitones to the pitch envelope's AMOUNT: harder notes start further away and drop further. | −48 to +48 | 0 (off) |
| VEL beside FEEDBACK | FEEDBACK page, after → PITCH, → FOLD, → DELAY and TUNE | Scales the three feedback routes (→ PITCH, → FOLD, → DELAY) by 1 + VEL × velocity: at +100% a full-velocity note feeds back twice as hard, at −100% it switches them off. A route at 0 stays off. | −100% to +100% | 0 (off) |

In each case a note at half velocity gets half the amount. The results stay inside each destination's own range: an INDEX cannot go below 0 or above 10, and a route is never scaled below 0. The amp and the pitch envelope take the velocity once, when the note starts; the FM, fold and feedback amounts follow their knobs while the note sounds, still scaled by that note's velocity.

Keyboard notes and the sequencer's notes are treated alike: a step's velocity bar is its velocity, so a pattern's accents can now make its loud steps brighter or grittier as well as louder. The step keys play a step at its velocity too.

### Listening exercise: notes that answer how hard you play

1. Choose Oscillator and Sine, open the RING tab, and set INDEX to 1 and RATIO to 1. Set the VEL beside INDEX to +6. Play softly, then hard: the soft notes stay almost pure, the hard ones bark. Set it to −6 and play again: now soft notes are the bright ones.
2. Set the VEL beside AMP to 0%. Every note is now equally loud, but the hard ones are still brighter: velocity has become a tone control alone.
3. Return the VEL beside AMP to 100% and the FM VEL to 0. On the PITCH tab set AMOUNT to 0 and its VEL to +24, DECAY 80 ms: soft notes start almost on pitch, hard ones fall from up to two octaves above, like a struck drum.
4. Run the sequencer and drag a few steps' velocity bars up and down: the accents now move the pitch drop as well as the level.

## Sample playback

*(regular)*

![The SOURCE panel with Sample and with Granular selected. Panel a, Source Sample: numbered outlines on the LOAD, PAD and loop menu, the waveform, and the ROOT, START, L.START, L.END and XFADE knobs. Panel b, Source Granular: the same for the waveform with its POS line and SPRAY band, and the ROOT, POS, SCAN, SIZE, DENS, SPRAY and JITTER knobs.](images/fig06-sample-granular-ui.png)

Figure 6. The SOURCE panel with **Source** set to **Sample** (a) and to **Granular** (b), with the built-in pad loaded (v1.10.0 at 150%). *Actual application capture; the numbered outlines and keys were added.* The same strip serves both sources, and the knob row changes with the source. Figure 7 draws what these controls do.

### Load a recording

Click **LOAD**, or drag one WAV, AIFF, or FLAC file onto the window, then select **Source → Sample**. The sample label shows the name, duration, and sample rate; its tooltip exposes the full path when available, and the adjacent status area reports loading problems.

Click **PAD** to restore the built-in sample. This is a four-second pad rooted at MIDI note 60, labelled C4, and provides a ready-made source for both Sample and Granular operation.

**Ready-made samples (v1.18.2).** The repository's [demos/samples](https://github.com/kv244/NeonSynth/tree/master/demos/samples) folder holds twelve more sources to load: one held C4 of each limits preset (programs 124 to 135), dry, as mono FLAC. Load one, set **ROOT** to C4 (60) and it plays in tune. The long, changing ones (Event Horizon, Tuned Cloud Cathedral, Clangor Choir, Comb Nebula and Total Signal Path) make the richest grain clouds; the shorter ones, such as Inharmonic Bell Garden, Tectonic Sub and Chaos Fold Lead, suit Sample playback. Seven of them hold their preset's chord on C, so set CHORD to Off when you play them, or each key plays a chord of chords. The folder's README lists them all.

**Recordings made for grains (v1.18.4).** The [demos/samples/grains](https://github.com/kv244/NeonSynth/tree/master/demos/samples/grains) folder holds five more mono FLAC files for the Granular source, used in [Five things only grains can do](#five-things-only-grains-can-do). Set **ROOT** to C3 (48) for talking-machine-C3 and harmonic-ladder-C3, and to C4 (60) for drum-bar-120-C4, rising-notes-C4 and struck-bell-C4.

### What happens to an imported file

NeonSynth averages the input channels to mono, keeps at most the first 60 seconds, and normalises the resulting sample to a −1 dBFS peak before preparing its internal 24-bit representation. Importing a stereo file therefore does not preserve its original stereo image; stereo output is subsequently created through voice panning.

This processing does not overwrite the original file. Empty or effectively silent input is rejected, including a stereo recording that cancels to silence when its channels are averaged.

### Set the pitch, start, and loop

The Sample control row contains the following parameters. Percentage positions are fractions of the prepared sample's full length.

| Control | Range / initial value | Function |
|---|---|---|
| ROOT | MIDI 0–127 / 60 (C4) | The key that plays the sample at its original playback rate. |
| START | 0–100% / 0% | Where a new note starts reading. |
| L.START | 0–100% / 0% | Beginning of the repeat region. |
| L.END | 0–100% / 100% | End of the repeat region. |
| XFADE | 5–50 ms / 10 ms | Requested crossfade duration at the loop join. |

ROOT tells the instrument how to map the recording; it does not analyse the recording's musical pitch. Set it to match your source, then play above or below it to transpose playback.

Drag the cyan start marker or the amber loop brackets in the waveform display, or use the corresponding knobs. Clicking away from the markers sets the start position, and white lines show the read positions of active Sample voices.

### Choose a loop mode

| Mode | Behaviour |
|---|---|
| One-shot | Reads forward to the end without looping. Note release still invokes the amplitude envelope's Release stage. |
| Loop | Repeats the selected region while the voice sounds, including its release tail. |
| Loop until release | Repeats while the key is held, then exits looping and continues towards the end while the envelope releases. |

These modes control sample playback, not whether the amplitude envelope applies; a short Release can make the sound fade before the file's end is heard.

For a smooth sustained sound, begin with a steady section of the recording and adjust XFADE by ear. Root, start, loop, and crossfade settings are captured when a Sample note begins, so retrigger the note after editing them; an already sounding note continues with its captured settings.

## Granular synthesis

### Build a cloud from the sample

*(advanced)*

Select **Source → Granular** after loading a recording or restoring **PAD**. The engine plays many short, smoothly windowed fragments of that sample, and the Sample knob row changes to ROOT, POS, SCAN, SIZE, DENS, SPRAY, and JITTER.

| Control | Range | Initial value | What to listen for |
|---|---|---|---|
| ROOT | MIDI 0–127 | 60 (C4) | The sample's pitch reference. |
| POS | 0–100% | 50% | The source region around which fragments are selected. |
| SCAN | −2× to +2× | 0×, frozen | Movement of the grain-selection position through the file. With SCAN SYNC (v1.16.5) its size picks a note length to cross the file in. |
| SIZE | 5–500 ms | 80 ms | Short fragments versus longer pieces of the recording. |
| DENS | 1–200 grains/s | 30 grains/s | Sparse events versus overlapping clouds. |
| SPRAY | 0–100% | 10% | How widely fragment positions scatter around the selection position. |
| JITTER | 0–100 cents | 0 cents | Random pitch variation, up to the chosen amount in either direction. |

### Freeze, scan, and scatter

*(advanced)*

At **SCAN = 0**, the selection position does not advance automatically, but the grains still play and new grains continue to be generated. Positive SCAN moves selection forward through the file; negative SCAN moves it backwards, which is not the same as reversing audio playback inside each grain.

![Explanatory drawing in five parts over the waveform of the built-in pad. a: where a Sample note reads, from START, and loops between L.START and L.END. b: the loop crossfade, two curves that trade places over the XFADE time. c: where Granular takes grains, a band of SPRAY around POS, with SCAN below zero moving the selection backwards. d: the window shape of one grain. e: the read position over time in One-shot, Loop and Loop until release modes.](images/fig07-sample-granular-schematic.png)

Figure 7. Where Sample and Granular read. *Explanatory schematic:* the positions, the spray range and the grains are example values drawn to explain the controls, not a measurement of a playing voice. The waveform behind panels a and c is real: it is the built-in pad as rendered through the plugin. The crossfade curves are the equal-power cosine and sine curves the loop uses, and the grain is drawn with the window shape the engine applies.

Drag the magenta position marker to explore different regions, then add SPRAY to vary which nearby fragments are chosen. Grain settings shape newly generated grains rather than rewriting fragments already playing, so changes unfold across the cloud instead of replacing it abruptly.

Granular mode uses the sample as a whole rather than the Sample engine's loop region; the loop-mode selector is dimmed in this mode. ROOT is shared with Sample playback, but Sample START, loop boundaries, and XFADE are not granular loop controls.

**What only grains can do.** Sample playback ties speed to pitch, and it can only run through a file. Grains let you set pitch (the key), speed (SCAN), place (POS) and order (SPRAY) separately. Try this with the recipes in [Five things only grains can do](#five-things-only-grains-can-do), or listen to the [granular demo piece](https://github.com/kv244/NeonSynth/blob/master/demos/granular-demo.mp3).

Each voice supports up to 32 simultaneous grains; further grain onsets are skipped while all slots are busy. The display shows up to eight grain positions per voice, so visible ticks are a guide to activity, not a complete grain counter.

Since v1.16.5 the **GRAIN** page ([GRAIN] in the header, or Ctrl+4) adds four controls to the cloud: **SIZE SPREAD** and **PAN SPREAD**, which make each grain different in length and in place; **FREEZE**, which holds the head; and **SCAN SYNC**, which makes SCAN a note length that follows the tempo. The page also draws the sample with the grains on it. All four are off at 0, and the cloud is then exactly as described above. They are described in [Movement: sounds that change by themselves](#movement-sounds-that-change-by-themselves).

## Step sequencer

### Start and synchronise a pattern

*(regular)*

The sequencer repeats a pattern of up to 16 steps, with one note, velocity, and enabled/disabled state per step, and a tie and a slide mark. It generates notes internally for NeonSynth; it is not a MIDI-output sequencer for controlling other instruments. With [ARP](#arp-the-keys-give-the-pitches) on (v1.18.3), the same steps give the rhythm and the keys you hold give the pitches.

| Control | Operation |
|---|---|
| RUN | Enables or stops sequencing; initially off. |
| SYNC | Uses the host tempo and transport when the host supplies them; initially on. |
| TEMPO | Internal clock, 40–240 BPM; initially 120 BPM. |
| Rate | 1/8, 1/16, 1/32, 1/8T, or 1/16T; initially 1/16. |
| Mode | Layer, Replace, or Transpose; initially Layer. |
| SWING | 0–100%; delays alternate steps by up to half a step; initially 0%. |
| GATE | 5–100% of the nominal step duration; initially 50%. |
| LENGTH | 1–16 steps: the pattern repeats after this many; initially 16. |
| KEY / SCALE | The scale lock: a key (C to B) and one of 12 scales, or off; initially C, off. |
| CHORD | One key plays a chord: Off or one of 13 chord types, Diatonic first (v1.16.2); initially Off. |
| ARP | The arpeggiator: Off, Up, Down, Up-Down, Down-Up, As played or Random (v1.18.3); initially Off. |
| ARP OCT | 1 to 4 octaves for the arpeggio (v1.18.3); initially 1. |

When **SYNC** is enabled in a compatible DAW, the sequence follows the host's transport position and stops when the host stops. In standalone operation, or when no usable host timing is available, it uses TEMPO instead; turning SYNC off explicitly selects the internal clock.

For a straightforward 16-step loop in 4/4, begin with **1/16**, zero swing, and a 50% gate. The **T** rate options provide triplet subdivisions; reducing GATE shortens the interval before note-off, but a long envelope release can still make successive notes overlap.

### Edit the step grid

*(regular)*

| Gesture | Result |
|---|---|
| Click a step | Switches it on or off. |
| Drag up or down | Changes pitch in semitone steps, or in scale notes with the scale lock on. |
| Drag the velocity bar up or down | Changes velocity, the step's accent. |
| Shift-drag or right-drag | Changes velocity from anywhere in the cell. |
| Click **TIE** or **SLD** | Switches the step's tie or slide on or off. |
| Mouse wheel | Raises or lowers pitch by one semitone (or one scale note) per wheel event. |
| Shift + mouse wheel | Changes velocity in increments of four. |
| Alt-drag, or Ctrl-drag (Cmd-drag on a Mac) | Changes the step's chance to play, one point for each pixel, up for more (v1.16.5). |
| Alt + mouse wheel | Changes the chance in increments of five (v1.16.5). |

The grid supports MIDI notes 0–127 and enabled-step velocities 1–127. Each step shows its note name, bright when the step is on and dim when it is off; the step playing now is a solid amber block with dark text, and the row of small blocks along each cell's bottom shows its velocity. Below the velocity bar, the bottom edge of each cell carries two small markers, **TIE** on the left and **SLD** on the right, lit when set; a set tie also draws a short line into the gap to the next cell, so a tied run reads as one long note. Steps beyond the pattern's LENGTH are drawn faded. A step with a chance below 100% is lit only up to that height, with a line at the top (see [Chance: a step that plays sometimes](#chance-a-step-that-plays-sometimes)). With **STEPS** lit, a step that is on but whose chord does not fit the scale is marked silent in red (v1.18.3; see [CHORD: one key plays a chord](#chord-one-key-plays-a-chord)). With ARP on, the note on a step is not what it plays: see [what the grid shows](#arp-the-keys-give-the-pitches).

![The 16-step grid and the pattern row above it, with numbered pointers to an enabled step, a disabled step, a note name, a velocity bar, the playhead, a set TIE marker, a set SLD marker, a faded step beyond LENGTH and the pattern row, and a list of the mouse and wheel gestures.](images/fig08-sequencer.png)

Figure 8. The step grid (v1.16.5 at 150%, sequencer running). *Actual application capture; the numbered pointers and the gesture key were added.* Pointers 1–5 show an enabled step, a disabled step, a note name, a velocity bar and the playhead; 6, a step with its TIE set, and the line it draws into the gap; 7, a step with its SLD set; 8, a step beyond LENGTH, drawn faded; 9, the pattern row (LENGTH, KEY, SCALE, TOOLS, ENTER, UNDO, and CHORD at its right). The gestures are those in the table above, as coded in the step view: one semitone (or scale note) for every 6 pixels of vertical drag, velocity changes of one for each pixel of a drag on the velocity bar, a Shift-drag or a right-drag, and steps of four for Shift with the wheel; the chance gestures of v1.16.5 are in the key as well.

To create a new pattern, first switch unwanted steps off, drag the remaining steps to their pitches, and adjust their velocities for accents. A step that is off keeps its note, so switching it on again brings it back.

### Velocity is the accent

*(regular)*

There is no separate accent switch: a step's velocity is its accent. Drag the velocity bar at the bottom of a cell up for a louder step and down for a softer one. Velocity sets the step's level and, through the filter's **VEL** knob, how far the step opens the filter, so with VEL at 2 octaves or so a loud step is both louder and brighter, as an accent on a 303 is.

### Pattern length

*(regular)*

**LENGTH**, the first menu in the pattern row (it shows **16 steps** in a new instance), sets after how many steps the pattern repeats, from 1 to 16. Steps beyond the length are faded and silent, but they keep their notes, so making the pattern longer again brings them back.

An odd length drifts against the beat: a 5-step or 7-step pattern lands on a different step at each bar line, and comes round to the start again only after 5 or 7 beats' worth of sixteenths. SWING still follows the beat, not the pattern: it delays every second step in time, whichever step of the pattern falls there.

### Ties and slides

*(regular)*

Each step has two marks along its bottom edge. Click one to set it; click again to clear it.

- **TIE** holds the step's note into the next step without restarting it. The next step's own note is ignored. A run of ties is one long note, ending at the last step's GATE.
- **SLD** (slide) makes the note overlap the next step's, so the voice glides to the next note at GLIDE time, with no new attack, whatever the keyboard mode. At GLIDE 0 it is a plain legato step: the pitch changes, the envelope does not restart.

A few cases follow from these two rules. A slide into a step that is off makes a full-length note: it ends where the next step starts. A slide to the same pitch is a tie. A step with both marks set is a tie. The step slid into keeps the level of the step before it, because its note does not start again. A tie or a slide on the last step of the pattern goes on into the first.

Only a slide makes a sequencer step glide: steps without SLD before them keep their attack whatever GLIDE is set to. So a pattern sounds as it did before v1.11.0 until you set a mark.

### The scale lock: KEY and SCALE

*(regular)*

The **KEY** and **SCALE** menus in the pattern row lock the notes you set to a scale. With a scale chosen, dragging, the mouse wheel, ENTER and the randomise tool all land on notes of the scale, and a drag moves one scale note per 6 pixels. Choosing a scale or a key in the menus also fills the 16 steps with the scale (v1.13.0): its notes in order, rising from the key's root in octave 3 and on up through the octaves as needed (C major runs from C3 to D5, a pentatonic to D6). Only the notes change; each step keeps whether it plays, its velocity, and its tie and slide. **UNDO** puts the old notes back. A scale set by your DAW's automation, a session or a preset leaves the steps as they are. Changing preset keeps your KEY and SCALE unless the new preset has a scale of its own (v1.17.0; see [The preset bar](#the-preset-bar)), or plays a fixed CHORD type: such a preset loads with SCALE off, as it was made, so scale-only chords never silence any of its keys (v1.18.2).

The 13 choices of SCALE are Off (shown as **Scale off**, every note allowed), Major, Dorian, Phrygian, Lydian, Mixolydian, Natural minor, Locrian, Harmonic minor, Major pentatonic, Minor pentatonic, Blues and Whole tone. A host lists the two parameters as **Key** and **Scale**.

KEY and SCALE do more than snap steps. They colour the voice lights and the header line (a note outside the scale is amber, names are spelled for the key), they choose the notes of the Diatonic CHORD, and with SCALE on they decide whether a fixed CHORD type plays at all (see [CHORD](#chord-one-key-plays-a-chord) and [Chord names](#chord-names-what-the-header-line-says)).

### FIND: which scales have these notes

*(unusual)*

**FIND** is the amber button to the right of UNDO, in the pattern row. It answers "what key and scale is this in?" for the notes you are holding.

1. Hold some notes on the keyboard (a MIDI keyboard, the on-screen keys, or keys HOLD keeps down; not the sequencer's notes). A chord, a few notes of a melody, anything.
2. Click **FIND**. A map opens above the pattern row: twelve rows, one for each scale from Major to Whole tone, and twelve columns, one for each key from C to B, the same names as the KEY and SCALE menus. A **lit cell** is a key and scale that has every note you hold; a dot is one that does not. The top line of the map lists your notes and counts the scales that have them (for example `26 scales have them all`, or `no scale has them all` in amber).
3. Click a lit cell. KEY and SCALE are set, the 16 steps are refilled with that scale, as when you choose a scale in the menus, and the map closes. **UNDO** puts the old notes back on the steps. Moving the pointer over a lit cell first shows the scale's notes, for example `F Lydian: F G A B C D E`.

The map is **live**: it follows the keys you hold while it is open, so you can play and watch the lit cells change. When you let every key go it keeps the last set, so you can play, release and then choose. Octaves do not matter, only the pitch classes. The cell for the current KEY and SCALE has a ring around it (none with SCALE Off). **Esc**, or a click anywhere else, closes the map without changing anything.

FIND **never changes anything by itself**: nothing happens until you click a lit cell. It also cannot decide for you: one note fits 78 of the 144 key and scale pairs, and a major triad 25 or 26, because many scales share a chord. Add notes to narrow it: a dominant seventh chord (D F♯ A C) is in only 8. With a cluster such as C, C♯, D and D♯, no scale has all four, and the map says so. Keys are named with sharps, as the KEY menu names them, so a flat key such as B♭ appears as A♯ in its column.

### CHORD: one key plays a chord

*(unusual)*

The **CHORD** menu, at the right of the pattern row beside KEY and SCALE, turns every key you press into a chord (Figure 19). It is **Off** at first.

![The header line under the voice lights, "Cmaj7: C3 E3 G3 (B3 dropped: VOICES 3)", with the first three notes lit on the voice lights; below it the sequencer's two rows, with the CHORD menu showing Maj7 at the right of the pattern row.](images/fig19-chord.png)

Figure 19. The header line and the CHORD menu (v1.16.2 at 150%). *Actual application capture.* Maj7 (the menu now calls it Major 7) is chosen and the voice limit is 3, so the chord's top note, B3, is dropped; the voice lights show C3, E3 and G3, and the header line says why in amber.

| Choice | Notes |
|---|---|
| Off | Keys play single notes. The header line names the chord you hold (see [Chord names](#chord-names-what-the-header-line-says)). |
| Diatonic | A triad built on the key you press from the scale chosen in KEY and SCALE (see below). |
| Major triad, Minor triad, Dim triad, Aug triad | The triads: root, third and fifth (a diminished triad has a flat fifth, an augmented one a sharp fifth). They are called "triad" so that "Major triad" is not mistaken for SCALE's Major. |
| Sus2, Sus4 | The root and fifth with the second or the fourth in place of the third. |
| Dom 7, Major 7, Minor 7, Min7b5, Dim 7 | Four-note chords: dominant seventh, major seventh, minor seventh, half-diminished and diminished seventh. |
| Add 9 | A major triad with the ninth added. |

Sessions and presets saved with the older labels (Major, Minor, Dim, Aug, 7, Maj7, Min7, Dim7, Add9) open on the same chords: only the names changed.

**How a chord plays.** One key plays the whole chord with the key as its root, at the velocity you struck it. The newest key wins: press a second key while the first is down and the first chord ends and the second begins. When you let go of that key the chord ends; while an older key is still down nothing returns to it. The chord uses the voices as separate notes, so the voice lights show every note, and the header line under them names the chord and lists its notes, for example "Cmaj7: C3 E3 G3 B3".

**Few voices.** If the VOICES limit (the voice lights) is smaller than the chord, the top notes are dropped so the root and the lower notes still play. The header line marks the dropped notes in amber and says so, as in Figure 19.

**Diatonic.** The notes of the triad are taken from the scale in KEY and SCALE: the key you press, then the note two steps of the scale above it, then four steps. In D Dorian that gives Dm on D, G on G and C on C, because the thirds are the scale's own. With SCALE off, the scale is major on the KEY. A key whose note is not in the scale counts its degrees from the next scale note above it.

**CHORD and SCALE.** Diatonic reads KEY and SCALE to choose its notes, so every Diatonic chord is in the scale. The other types are fixed shapes: Major triad is always root, major third and fifth, whatever the scale. With **SCALE Off** they play whatever you press: Major triad on E plays E, G♯ and B. With **SCALE on** a fixed chord plays only if **every one of its notes is in the scale**; if one is not, that key is **silent**. In C Major, Major triad therefore sounds on C, F and G only, and the keys D, E, A and B stay silent, because a major triad on them has a note outside C Major. Choose Diatonic, or SCALE Off, when every key should play. This is the scale-only rule, and it applies to the keys, and, with **STEPS** lit, to the pattern's steps and the step keys (below).

When a chord is silenced, the header line says why, in amber: `D: D3 F#3 A3   Major triad not in C Major: silent`. The name and the notes outside the scale are amber, the other notes dim, and the line goes when you let go of the key. The voice lights stay dark, since nothing plays.

**Why some keys and steps are silent, and how to avoid it.** A fixed type needs all its notes in the scale, not only the root. With KEY D, SCALE Major, CHORD Minor 7 and STEPS lit, only E, F♯ and B sound. D is silent although it is the key note: D minor 7 is D F A C, and D Major has F♯ and C♯. (Dom 7 in D Major sounds on A only.) To hear every note of the scale, set CHORD to **Diatonic**. To keep Minor 7 on every key, set SCALE to **Off**. A sample can seem to play on one note only, but its **ROOT** is not the cause: ROOT only sets which key plays it at its original pitch.

**The silent mark on the step grid** (v1.18.3). With STEPS lit, a step that is on but whose chord does not fit is drawn in red instead of amber, with a red frame, its note struck through and **SILENT** under it. A step that is off stays dim amber, with no strike and no word; neither off steps nor steps beyond LENGTH are marked. A step tied into follows the chord of the step where the tie began, since its own note is ignored. The mark shows whether or not the sequencer runs, and changes at once with CHORD, STEPS, KEY, SCALE or the step. In Transpose mode it follows the key you hold. Rest the mouse on a marked step to see why, for example: "Silent: Dm7 has F and C, which are not in D Major. To hear this step: set CHORD to Diatonic, set SCALE to Off, or drag the step to another note."

Some chord types cannot sound in a scale on any root, so the CHORD menu **greys** them for the scale you have chosen, and ends with a dimmed line, "greyed: not in scale". Off and Diatonic are never greyed, and nothing is greyed with SCALE Off.

| SCALE | Greyed CHORD types |
|---|---|
| Major, Dorian, Phrygian, Lydian, Mixolydian, Natural minor, Locrian | Aug triad, Dim 7 |
| Harmonic minor | Add 9 |
| Major pentatonic, Minor pentatonic | Dim triad, Aug triad, Dom 7, Major 7, Min7b5, Dim 7 |
| Blues | Aug triad, Dom 7, Major 7, Dim 7 |
| Whole tone | Everything but Aug triad |

A greyed type can still be the current setting, because a preset, your DAW's automation or a later change of SCALE put it there. The closed menu then shows it dimmed, its keys are silent, and the header explains. The list shows which types a scale can make, not on which roots: in A Dorian, Minor 7 sounds on A, B and E only, and in D Mixolydian, Sus2 sounds on C, D, E, G and A.

**Older sessions.** A session or preset from before the scale-only rule that has a fixed CHORD type with SCALE on used to play every key's chord, notes outside the scale included. It now plays only the chords that fit, so it can sound different. To hear it as before, set SCALE to Off. Sessions with SCALE Off, or with Diatonic, are unchanged. SCALE never moves the keys you play: it snaps the sequencer's steps and the notes ENTER writes, so a step's chord is built on its snapped note.

**With HOLD and GLIDE.** With **HOLD** on, the chord is held until the next key you press, as a single note is. With **GLIDE** above 0, each note of the new chord slides from its counterpart in the last chord, so a chord change moves smoothly rather than jumping. With ARP on, the chord's notes sound one at a time (see [ARP](#arp-the-keys-give-the-pitches)).

**Where it works: the keys, and STEPS.** With the **STEPS** button beside the CHORD menu unlit (the default), CHORD acts on the MIDI keyboard only: the sequencer's own notes and the step keys play single notes. The keys play chords with the sequencer off and in **Layer** mode, where they play alongside the pattern. In **Replace** and **Transpose** mode the keys do not play notes, so they make no chord; see [Choose how the keyboard interacts](#choose-how-the-keyboard-interacts). While the sequencer runs with CHORD on and STEPS unlit, the line under the voice lights says so in dim text. **ARP** changes this: with ARP on, the keys feed the arpeggiator in every mode, CHORD gives it the newest key's chord, and STEPS has no effect (see [ARP](#arp-the-keys-give-the-pitches)).

Light **STEPS** and every step of the pattern, and every step key (Q to I, A to K), plays the chord with its own note as the root, at the step's velocity:

- **RUN:** each step plays its chord for the step's gate; a step whose fixed chord leaves the scale (SCALE on) is silent, marked so in the grid (v1.18.3), and its gap is part of the rhythm. Ties hold the chord into the next step. A step marked **SLD** slides each note of its chord to its counterpart in the next one, so C major to A minor moves C to A, E to C and G to E on the same three voices. Notes that two neighbouring chords share go on sounding when the gate is 100%.
- **Modes:** in Layer the keys and the pattern both play chords. In Replace only the pattern plays them. In Transpose the pattern's chords move with the key you hold: each step is transposed first, then its chord is built, so with Diatonic the chord changes quality as it moves through the scale.
- **Step keys:** each key holds its own chord for as long as you hold it, like a pad, and two keys held together play two chords.
- **The header** names the pattern's latest chord, and holds the name until the next chord, so it does not blink with the gate. It clears when the sequencer stops. A silenced step shows the amber reason line until the next chord, and a silenced step key until you let it go.

With STEPS unlit the sequencer's notes and the step keys play single notes, so earlier sessions and presets sound as they did. Switching STEPS off, or CHORD to Off, while a chord sounds still ends every note of it.

*Not in this version:* inversions and voicings (a chord always stands on its root, with its notes in the order listed). The header can still name an inversion that you play yourself, as a slash chord.

### Chord names: what the header line says

*(unusual)*

The line under the voice lights, on the right of the header, names what you play. With **CHORD Off** it names the keys your hand holds (a MIDI keyboard, the on-screen keys, keys HOLD keeps down; not the sequencer's notes). With CHORD on it names the chord NeonSynth plays, in the same words. With ARP on, the line lists the arpeggio's notes and lights the one that is sounding (see [ARP](#arp-the-keys-give-the-pitches)). Its parts, left to right:

1. **The name**, in bright green, when the notes make one of the CHORD types: `Am7:`. It is named from the notes alone. The lowest note is tried as the root first, then the others from the bottom up, and the first type in the CHORD menu's order that matches wins. If the lowest note is not the root the name is a **slash chord**: C, E, G and A held together read `Am7/C`, because there is no sixth chord in the menu. Three or four different notes can be named; one or two notes, clusters and five or more different notes show their notes alone.
2. **The notes**, with their octaves (middle C is C4): `A3 C4 E4 G4`. With SCALE on, a note **outside the scale is amber**.
3. **What it is in the key** (SCALE on), dimmer, after three spaces: its **roman numeral** and the key, `vi7 in C Major`. The numeral appears only for the seven-note scales (Major to Harmonic minor) and only when the chord's root is in the scale. The root's degree gives the numeral, upper case for a chord with a major third (major, augmented, sus, dominant seventh, major seventh, add 9) and lower case for one with a minor third: `V7`, `ii`, `vi7`; a diminished chord has `°`, a half-diminished one `ø7`, a diminished seventh `°7` and an augmented one `+`: `vii°`, `viiø7`, `III+`. In the pentatonic scales, Blues and Whole tone there is no numeral, only `in C Major pentatonic`. If some notes are outside the scale the context is amber and lists them: `Db Ab not in F Major`.

| You hold or play | KEY, SCALE | The line says |
|---|---|---|
| A3 C4 E4 G4 | C, Major | `Am7: A3 C4 E4 G4   vi7 in C Major` |
| C3 E3 G3 A3 | C, Off | `Am7/C: C3 E3 G3 A3` |
| Bb2 D3 F3 A3 | F, Major | `Bbmaj7: Bb2 D3 F3 A3   IVmaj7 in F Major` |
| Db3 F3 Ab3 | F, Major | `Db: Db3 F3 Ab3   Db Ab not in F Major` (the notes outside the scale in amber) |
| The key D3 with CHORD Diatonic | C, Major | `Dm: D3 F3 A3   ii in C Major` |
| The key C3 with CHORD Diatonic | C, Off | `C: C3 E3 G3   Diatonic, SCALE off, using C Major` |
| The key D3 with CHORD Major triad | C, Major | `D: D3 F#3 A3   Major triad not in C Major: silent` (amber) |

**Spelling.** Note names follow the key signature: **flats** when the scale's parent major is F, B♭, E♭, A♭ or D♭, **sharps** otherwise. The parent major is the major scale that has the same notes: D Dorian's is C Major, so its notes are sharps; D Natural minor's is F Major, so its notes are flats. Whole tone has no parent major and uses sharps; with SCALE Off KEY is read as a major key, so the default C gives sharps. The key itself is spelled the same way, so with KEY at A♯ and SCALE Major the header says `Bb Major`, while the KEY menu keeps its own names (C, C♯, D, D♯ and so on, always sharps) and the step grid keeps sharps too. The flat sign is written as a plain `b`, since the window's fonts have no ♭.

**Fit.** If the line is longer than the space, the context is dropped first and then the text is squeezed a little; it is never cut. After you let go, the line stays while a voice light still glows. A MIDI learn that is waiting takes the line over, as before, and with CHORD on, the sequencer running and STEPS unlit, the line shows the STEPS hint when there is nothing to name.

### Enter notes from the keyboard: ENTER

*(regular)*

1. Click **ENTER** to switch it on.
2. Click the step to start from. The step being entered is outlined in cyan.
3. Play keys. Each key fills one step, with the velocity you played (snapped to the scale if one is on), and moves to the next step.

Entry stops at the last step of LENGTH or when you click ENTER off. A step's tie and slide marks stay as they were. While ENTER is on, a click on a step chooses where entry starts instead of switching the step on or off. With ARP on, ENTER pauses the arpeggiator until you switch ENTER off, so that your keys write steps.

### Try the steps on the computer keyboard: step keys

*(unusual)*

The computer keyboard plays the pattern's steps, laid out like the grid's two halves:

| Keys | Steps |
|---|---|
| Q W E R T Y U I | 1 to 8, the grid's left half |
| A S D F G H J K | 9 to 16, the grid's right half |

A key plays its step's note (or, with CHORD on and **STEPS** lit, its chord: see [CHORD](#chord-one-key-plays-a-chord)), at the step's velocity, for as long as you hold it, like a pad, and the step lights up in the grid as the playing step does. It plays whether or not the sequencer is running, in every mode (Layer, Replace and Transpose), and also for a step that is switched off: an off step keeps its note, so you can try it before you switch it on. The note is the one the step had when you pressed the key; changing the step while you hold it changes the next press, not the sounding note. HOLD and ENTER do not take step keys: they are for the MIDI keyboard. The arpeggiator does not take them either: with ARP on, a step key still plays the step's own stored note, as a single note even with STEPS lit.

Step keys work only while NeonSynth's window has the keyboard. In the Standalone it has it whenever it is the active window. In a DAW, click anywhere in the plugin window first; most DAWs keep letter keys for themselves otherwise (Ableton Live's computer MIDI keyboard uses A to K, for one), and while the plugin window has the keyboard those keys play steps instead. Keys held with **Ctrl**, **Alt** or **Cmd** are left alone, so Ctrl+Z and the page shortcuts work as before, and while a text field has the keyboard (a preset name, say) the letters go into it.

A short workflow:

1. Set the steps' notes, by dragging, with the wheel, with ENTER, or by choosing a KEY and SCALE.
2. Play them on the keys: try the sound on each note, hold two or three at once to hear them together, and change any step that sounds wrong.
3. Switch on the steps you want and press **RUN**.

### Pattern tools and UNDO

*(regular)*

**TOOLS** opens a menu of changes to the whole pattern. Each acts on the steps inside LENGTH and leaves the others alone.

| Tool | Result |
|---|---|
| Shift left / Shift right | Every step moves one place; the step pushed off one end comes in at the other. |
| Octave up / Octave down | Every note moves an octave. If any note would leave the MIDI range, nothing changes. |
| Reverse | The steps play backwards; each tie and slide stays between the same two notes, and each step keeps its chance. |
| Randomise (in the scale) | A new pattern: about three steps in four on, notes from the key's note in octave 3 up to an octave higher, in the scale if one is on, with varied velocities and no ties or slides. Each step keeps its chance (v1.16.5). |
| Clear | Every step off, with no ties or slides. The notes and velocities stay, for when you switch steps on again. |

**UNDO**, or Ctrl+Z (Cmd+Z on a Mac) while the plugin window has the keyboard, steps the pattern back, up to 32 times. Each drag on the grid, each tool and each ENTER run is one step of undo. UNDO is greyed out when there is nothing to undo. Some DAWs keep Ctrl+Z for their own undo; use the UNDO button there.

The pattern's steps are saved state rather than host parameters, so a DAW's own undo does not undo them. LENGTH, KEY and SCALE are host parameters, so the DAW's undo and automation do reach those.

### Listening exercise: a slide line and a pattern against the beat

1. Load the factory preset **Rounded Bass** (Sequence): it switches RUN on itself. In a DAW with SYNC on, start the transport too.
2. Listen for steps 8 and 12: their SLD marks are lit, and the next note glides in with no new attack. Turn GLIDE from 60 ms up to 300 ms and back to 0: the slides lengthen, then become plain legato steps. Click SLD on another step to add a slide; set VEL to 2 octaves and drag a few velocity bars up and down to accent the line.
3. Click TIE on step 1: steps 1 and 2 become one long note.
4. Set LENGTH to 7 steps. The pattern now drifts against the beat, starting on a different sixteenth at each bar. Try 5, then 12. Return to 16 and the faded steps come back as they were.
5. Click UNDO a few times to step back through your changes to the steps.

### Choose how the keyboard interacts

- **Layer:** Keyboard notes play alongside the pattern.
- **Replace:** The running sequencer supplies notes; incoming keyboard note-ons do not play additional notes.
- **Transpose:** Hold a key to trigger the pattern at an offset relative to MIDI note 60, labelled C4; the most recently pressed held key determines the offset. With **HOLD** on, the key is latched: the pattern keeps playing after you let it go.

These behaviours apply while RUN is on; with the sequencer off, keyboard note input plays normally. With [ARP](#arp-the-keys-give-the-pitches) on, none of the three applies: the keys go to the arpeggiator and the MODE menu is dimmed. In Transpose mode, hold C4 for the unshifted pattern, C5 for an octave up, or C3 for an octave down, remembering that some hosts use different octave names for the same MIDI note numbers.

If RUN is lit but Transpose mode is silent, hold a key and, with host synchronisation active, start the DAW transport. This mode intentionally waits for keyboard input rather than free-running independently.

### ARP: the keys give the pitches

*(regular)*

An arpeggiator plays a chord one note at a time. In NeonSynth it shares the work with the step sequencer: **the pattern gives the rhythm, and your keys give the pitches.** Hold C, E and G, and each step that plays takes the next of those notes in place of its own. The step still decides when its note sounds, how loud it is, how long it lasts, and whether it ties, slides or plays at all.

The two menus are in the pattern row, between FIND and CHORD. You do not need **RUN**: with ARP on, the pattern runs while you hold a key and stops when you let the last one go.

| Control | Operation |
|---|---|
| ARP | Off, Up, Down, Up-Down, Down-Up, As played or Random; initially Off. |
| ARP OCT | 1 oct, 2 oct, 3 oct or 4 oct: repeats the notes over that many octaves, going up; initially 1. Dimmed while ARP is Off. A note above MIDI note 127 is left out. |
| HOLD (in the header) | Keeps the keys in the arpeggio after you let go; more keys add to it, up to 16. |
| CHORD | The arpeggio is made from the chord of the newest key. |
| Rate, SWING, GATE, LENGTH, TEMPO, SYNC | As for the sequencer. |
| MODE and CHORD STEPS | No effect while ARP is on, and dimmed. |

**The seven choices.** In each row you hold C3, E3 and G3, with ARP OCT at 1.

| ARP | The notes that play |
|---|---|
| Off | No arpeggio: the keys play as they always have. |
| Up | C3 E3 G3, C3 E3 G3, ... from the lowest. |
| Down | G3 E3 C3, G3 E3 C3, ... from the highest. |
| Up-Down | C3 E3 G3 E3, C3 E3 G3 E3, ... up and back, without sounding the top or bottom note twice. |
| Down-Up | G3 E3 C3 E3, G3 E3 C3 E3, ... the same, starting at the top. |
| As played | The order you pressed the keys: press G, then C, then E, and you hear G3 C3 E3, G3 C3 E3, ... |
| Random | A random one of the three on each step, for example E3 E3 C3 G3 C3. A render from the same start repeats exactly. |

With **ARP OCT** at 2, Up plays C3 E3 G3 C4 E4 G4 and starts again.

**Rhythm.** Only a step that plays moves the arpeggio on. A step that is off is a rest, and a step skipped by its chance is a rest too: the note that would have played comes on the next step that does. A step tied into holds the same note. A slide glides to the next arpeggio note, at GLIDE time. The velocity is the step's, so your accents stay where you drew them; how hard you play the keys makes no difference.

**The default pattern is not straight.** Its steps 2, 6, 10 and 14 are off, so an arpeggio over it rests there. For an even stream of notes, click those four steps on, and check that no step has TIE set and every chance is 100%.

**Changing keys.** Add or lift a key while the arpeggio runs and it carries on: the next note is the one that follows the last note played, in the new set (in Up, the first note above it). It goes back to its first note when you let every key go and press again, and when the sequencer or the host starts, stops, jumps or loops.

**HOLD.** With **HOLD** on, the keys stay in the arpeggio after you let go, and **new keys keep adding up**: play a second chord and you get both chords' notes, not a swap. It holds up to 16 keys; a 17th replaces the oldest. To start a new chord, switch HOLD off: every key that your fingers are not holding leaves the arpeggio. Then switch it on again.

**CHORD: one key, one arpeggio.** With CHORD on, the notes are the chord of the newest key: CHORD Major triad and the key C3 give C3 E3 G3; CHORD Diatonic in C Major and the key D3 give D3 F3 A3. A new key brings its own chord in place of the last one, with HOLD too. All the chord's notes play, even if the VOICES limit is smaller than the chord, because they sound one at a time. A fixed chord type that SCALE does not allow is silent, as it is without ARP, and the header says why. **STEPS** has no effect while ARP is on.

**The clock.** RUN is not needed: holding a key runs the pattern.

| SYNC | What sets the time |
|---|---|
| Off | The pattern starts with your first key and runs at TEMPO. |
| On, the host playing | The notes fall on the host's beat. |
| On, the host stopped, or no host (the Standalone) | The pattern starts at once, on your first key, at the host's tempo if it gives one and at TEMPO if not. When the host's transport then starts, the next step lands on its beat grid; the note that is sounding finishes its GATE and nothing is cut off. |

**With RUN on**, the pattern keeps time from the moment RUN is lit (or the host's transport starts), so your first key joins it at the next step instead of starting it at step 1. With SYNC on and the host stopped, a held key plays just as with RUN off. With no key held it is silent: the steps' own notes do not play.

**The header line** under the voice lights lists the notes of the arpeggio, one octave of them (low to high for Up, Up-Down and Random, high to low for Down and Down-Up, your own order for As played), and the note that is sounding is lit as a solid block, in the octave it sounds. The line starts with the chord's name (`C:`) when the notes make one, or with `ARP:`; `x2 oct` at the end shows ARP OCT; with SCALE on, a note outside the scale is amber and the key follows, as in [Chord names](#chord-names-what-the-header-line-says). If there are more notes than fit, the line shows the group that holds the lit note, with `+N` for those hidden before and after. With no key held it reads `ARP: hold keys for the pitches. The pattern gives the rhythm` (with CHORD on, `ARP: hold a key for its chord. The pattern gives the rhythm`).

**The step grid** keeps its on and off cells, velocity, TIE, SLD and chance, but the note names change:

| A step shows | Meaning |
|---|---|
| A note name | The arpeggio note this step played on this pass through the pattern (a step tied into shows the held note). |
| A hollow box | The step is on and has not played yet on this pass, or its chance skipped it. |
| A dash | The step is off. |
| Its own note, while you hold its step key | The step key plays the stored note. |
| Its own note with `STORED` under it | You are dragging or wheeling the step's note. The stored note is what plays with ARP Off and from the step key. |

**ENTER** pauses the arpeggiator: while ENTER is on, the keys write steps as they do with ARP Off, and the grid shows the stored notes. The arpeggiator returns when ENTER ends.

NeonSynth sends no MIDI, so a DAW cannot record the arpeggio's notes: record its audio, or record the keys you play and let NeonSynth arpeggiate them again on playback.

### Listening exercise: a chord, one note at a time

1. Start from the default sound and the default pattern. Leave RUN off. Choose **ARP Up**.
2. Hold C3, E3 and G3. You hear C, a rest, E, G, and round again: the rest is step 2.
3. Click steps 2, 6, 10 and 14 on. The stream is now even. Watch the lit note move along the header line and the names appear on the steps.
4. Try Down, Up-Down and As played. For As played, lift all the keys and press them again in another order.
5. Set **ARP OCT** to 2, then 3. The same three keys now span more of the keyboard.
6. Switch **HOLD** on, tap C3, E3 and G3, and let go. Tap B3: it joins the arpeggio. Switch HOLD off and the arpeggio stops.
7. Click steps 3 and 11 off and drag a few velocity bars down. The pitches still come from your keys; the groove is the pattern's.

## Movement: sounds that change by themselves

Most of NeonSynth's movement so far has come from something you turn: an LFO, the mod wheel, your fingers on the keys. v1.16.5 adds four kinds that go on by themselves once you set them: the grains of a cloud that differ from one another, a cloud that holds still or follows the tempo, a step that plays only some of the time, and a feedback loop that swells and thins with the LFO. None of them adds a new source. Each acts on something you already have, and each is off at its default, so a sound from v1.16.2 is unchanged until you turn one up. Do not confuse this chapter with [Movement: LFO, pitch bend and mod wheel](#movement-lfo-pitch-bend-and-mod-wheel), which is about the controls you move.

### The GRAIN page

*(advanced)*

The **[GRAIN]** tab is the fourth in the header, and **Ctrl+4** shows it (see [Pages: PLAY, FEEDBACK, FX and GRAIN](#pages-play-feedback-fx-and-grain)). It belongs to the Granular source: with another source chosen the [GRAIN] tab itself is dimmed (since v1.17.1), as are the page's controls; the tab still opens the page and the controls still work, and their hints say that they act on Granular. The knobs ROOT, POS, SCAN, SIZE, DENS, SPRAY and JITTER stay in the SOURCE panel on every page; the GRAIN page does not repeat them, so each control is in one place. Instead the page draws what they do:

- **The view** is the sample's waveform with the cloud on it. The magenta line is the head, the place the grains are taken from. The band around it is SPRAY: it spans POS ± SPRAY/2 of the sample, so at 20% it reaches a tenth of the sample either side. Each grain is a column as wide as the grain is long, with a window-shaped cap, coloured by where it was placed: cyan for left, green for the centre, amber for right. Drag on the view to move the head to the mouse: POS follows, and while a cloud plays (the head is POS plus how far SCAN has carried it) POS moves by as much as the head does, so the head does not jump. The caption in the corner gives the SIZE and SPRAY the grains were drawn from.
- **The strip below it** is the stereo field, L at the left and R at the right. Each grain is a dot at its place. The triangle on the floor is the voice's own place (the pan that WIDTH gives the note, so it moves with the pitch you play), and the band around it shows how far PAN SPREAD lets grains stray.
- **HEAD**, under the switches, says where the head is as a percentage of the sample, and adds "held" with FREEZE on, or the note length and direction with SCAN SYNC on.

The view shows up to eight grains of each voice, as the display in the SOURCE panel does; it is a guide to what the cloud is doing, not a count of every grain.

![The GRAIN page: the built-in pad's waveform with the head as a magenta line and the SPRAY band around it, the grains as light columns near the head, and the caption SIZE 80 ms ±60%, SPRAY 10%; below it the stereo strip from L to R with four grains as dots and the voice's own place as a triangle inside a wide PAN SPREAD band; on the right the SIZE SPREAD knob at ±60% and PAN SPREAD at 70%, the FREEZE and SCAN SYNC switches with their explanations, and HEAD at 54%.](images/fig21-grain-page.png)

Figure 21. The GRAIN page (v1.16.5 at 150%) with the Granular source on the built-in pad, SCAN +0.50x, SIZE SPREAD 60% and PAN SPREAD 70%, the sequencer running. *Actual application capture,* cropped to the page's panel, no callouts.

### SIZE SPREAD and PAN SPREAD: no two grains alike

*(advanced)*

In the cloud as it was, every grain was SIZE long and, apart from SPRAY and JITTER, alike. With the two new knobs each grain is drawn separately when it starts.

**SIZE SPREAD** (0 to 100%) gives each grain its own length, anywhere from SIZE × (1 − spread) to SIZE × (1 + spread), held to the cloud's limits of 5 to 500 ms. At 50% and a SIZE of 80 ms the grains run from 40 to 120 ms. A cloud of grains of one length has a slight regularity, because every grain's window rises and falls at the same rate; with a spread the texture loses it and sounds more like a crowd than a machine.

**PAN SPREAD** (0 to 100%) gives each grain its own place between the speakers. The voice has a place of its own, set by WIDTH and the pitch of the note (see [Gain and stereo width](#gain-and-stereo-width)); each grain lands at that place plus or minus a random offset of up to PAN SPREAD times the distance from the centre to an edge, held to the two edges. At 100% a grain can land anywhere from hard left to hard right. The place is turned into two gains by the same constant-power law the voice uses, so the power of a grain is the same wherever it lands: the cloud's total level hardly changes as you turn PAN SPREAD up (the project's tests hold the cloud within 0.5 dB at any PAN SPREAD, and the whole voice within 1.5 dB). What changes is the picture: a mono-sounding cloud opens into a field.

Two things to know. While PAN SPREAD is above 0, any part of the voice that is not the cloud sits in the centre: the → DELAY comb's return, and a Sample note still fading out after a source change. If a voice playing a spread cloud is taken for a note on another source, that note sits in the centre only until the old cloud's last grains end, then glides to its own place over 20 ms. And the stereo cloud costs more than the mono one: it renders two channels, so it is used only while PAN SPREAD is above 0. In the project's benchmark (`RenderBenchmark --granular`), 16 voices of 32 grains each, the worst case, took 4.62% of a core with PAN SPREAD at 0 and 5.16% with PAN SPREAD at 100% and SIZE SPREAD at 50%.

At 0 each knob does nothing at all, not even draw a random number, so the grains of a cloud from v1.16.2 come in exactly the same order with the same sizes and places.

### FREEZE and SCAN SYNC: where the head is, and how fast it goes

*(advanced)*

**FREEZE** holds the head where it is. New grains keep coming, from that place, so the cloud goes on sounding like one moment of the recording, spread by SPRAY. It is not the same as SCAN at 0, because FREEZE keeps the SCAN knob's value: switch FREEZE off and the head carries on from where it stopped, at the speed SCAN is set to. **POS still moves the head while it is frozen**, so you can scrub: drag the head on the GRAIN page or turn POS and the cloud follows. While FREEZE is on, SCAN's readout is dimmed to show that it is set but held.

**SCAN SYNC** turns SCAN from a speed into a note length. The size of the SCAN knob chooses one of nine divisions, the same nine the LFO has, as the time the head takes to cross the whole sample at the tempo, chosen as the synced LFO's is: the DAW's tempo whenever it reports one, with the transport playing or stopped, otherwise (in the Standalone) the sequencer's TEMPO; its sign is the direction. The knob's range is cut into nine equal bands, with the slowest at the centre and the fastest at the ends, so turning it away from 0 in either direction always makes the head faster:

| SCAN, away from 0 (×) | Time to cross the sample | Shown as |
|---|---|---|
| 0 to 0.22 | 4 bars | 4 bars |
| 0.22 to 0.44 | 2 bars | 2 bars |
| 0.44 to 0.67 | 1 bar | 1 bar |
| 0.67 to 0.89 | a half note | 1/2 |
| 0.89 to 1.11 | a quarter note | 1/4 |
| 1.11 to 1.33 | an eighth note | 1/8 |
| 1.33 to 1.56 | an eighth-note triplet | 1/8T |
| 1.56 to 1.78 | a sixteenth note | 1/16 |
| 1.78 to 2 | a sixteenth-note triplet | 1/16T |

1/8T comes before 1/16 because an eighth-note triplet (a third of a beat) is longer than a sixteenth (a quarter of a beat), so the head's speed rises all the way along the knob. Exactly 0 holds the head, as it did, and the SCAN readout says "frozen". Otherwise the readout in the SOURCE panel shows the division and the direction: **1 bar >** goes forward, **< 1/4** goes backward.

While the host plays, the head returns to the start of its path (the place POS gives) on each bar line, or, for the 2-bar and 4-bar divisions, every 2 or 4 bars counted from the start of the song, so a cloud swept in 1 bar is always in the same place on the downbeat. If the time signature changes during the song, the bars count from the DAW's last bar line, as the LFO's do. Without a host, or with the transport stopped, there are no bar lines to follow: the head moves at the same speed and never restarts.

### Chance: a step that plays sometimes

*(regular)*

Every step of the sequencer has a **chance** to play, from 0 to 100%. A new step has 100%, the step as it always was. At 70% the step plays seven times in ten, decided afresh each time it comes round.

**To set it,** hold **Alt** and drag a step up or down: up for more, one point for each pixel, so one swipe covers the whole range. Alt + the mouse wheel changes it by 5. If your window manager takes Alt-drag to move the window (many Linux ones do), hold **Ctrl** instead (**Cmd** on a Mac); it is the same gesture. A small tag in the cell shows the number while you drag. Alt-click without a drag does nothing: it does not switch the step on or off.

**What you see:** at 100% a step looks as it always did. Below 100% the lit part of the cell fills only from the bottom up to the chance, with a line at its top, so a step at 30% is lit a third of the way up. A step that is switched off and has a chance below 100% shows only the line, faintly; its chance is kept, like its note.

**What you hear:** each time a step that is on and below 100% comes round, one number is drawn and the step plays if it is under the chance. A step that is skipped sends no note at all. Steps at 100%, and steps that are off, do not draw, so a pattern without chances plays exactly as before.

**Ties and slides.** A tie or a slide that runs into a step which its chance skips ends there: the held note stops at the start of that step, as a slide into a step that is off does. (A tie into a step that is merely switched off is different: the note carries on through it, as it did before v1.16.5. A step that is skipped is one that is on but did not play.) A skipped step's own TIE and SLD do nothing that time, because it starts no note to hold. So when a tied-into step drops out, the note before it is cut short rather than ringing on into the gap; the preset Broken Arp is built to let you hear this.

**The chance belongs to the step.** The pattern tools carry it with the step: shift and reverse move it with the note, and randomise and clear leave it where it is. UNDO steps it back like any other edit, and it is saved with the pattern in a session or a preset.

### Why a seed makes a random pattern repeat

A step's chance needs random numbers, and a computer has none to give. It has a **generator**: a rule that takes a number, called its state, and works out the next from it, so that the results look random while they are entirely determined by where it started. NeonSynth uses a very small one, a **xorshift** generator, that makes each new state by shifting the old one and mixing the pieces together with exclusive-or (the book *The DSP Behind NeonSynth* explains it in its chapter on sequencing). From the state it takes a number from 0 to 99, and the step plays if the number is less than its chance.

The state it starts from is the **seed**. Whenever playback starts, or jumps to another place, NeonSynth sets the seed from a fixed constant and the transport's position, counted in samples. Two things follow:

- **A render repeats.** Start the transport from the same place and the generator gives the same numbers in the same order, so the same steps play, whatever the buffer size, the computer or the day. Bounce the same song twice and the two files are identical. That matters when you mix: a take you like can be made again.
- **The cycles differ.** The generator is not reseeded at the end of a pattern, so the second time round the pattern it is on different numbers, and so is the third. Within one pass the pattern varies from cycle to cycle, as chance should; a different start position, a different pass.

Because a jump reseeds from where it lands, a DAW that loops a region jumps back to the same position at the end of each pass, so each pass plays the same steps as the last, while the pattern inside one pass still varies from cycle to cycle. To hear fresh variations each time, start the transport at a different place.

When ARP runs on its own clock (RUN off with no playing host to follow: the Standalone, a stopped host, or SYNC off), that clock starts at beat 0 with each first key, but a key press does not reseed the chance draws: they go on from where they were, so each press can bring different steps, as ARP Random does. The exception is SYNC off while the host is playing: then chance and Random are seeded from the host's position at that key, so a render from the same place repeats.

How near a step comes to its chance, over a long time, is a matter of arithmetic: see Chapter M14 of the companion book, The DSP Behind NeonSynth, on chance (the mean and the spread of a step's play count). One consequence of the draws: a step at 100% takes no number, so the numbers go only to the steps below 100%. Change one step's chance to or from 100% and every later draw meets a different step, so other steps may play differently on the same pass; changing a chance between two values below 100% does not shift the numbers. For the listener the rule is simple: a step at 50% plays about half the time, but a short stretch can run anywhere; a step at 90% will sometimes miss twice in a row.

### LFO FEEDBACK: the loop that breathes

*(advanced)*

The FEEDBACK page's routes (→ PITCH, → FOLD and → DELAY, see [Feedback: a sound that plays itself](#feedback-a-sound-that-plays-itself)) are set by hand and stay where you put them. The **LFO** knob on that page, **LFO FEEDBACK**, lets the MODULATION panel's LFO move all three together. It runs from −100% to +100% and is 0 at first.

At each moment, each route's amount is multiplied by 1 + LFO × the knob, where LFO is the LFO's value from −1 to +1. At +100% a route is doubled when the LFO is at its peak, and is gone when the LFO is at its trough; at +40% it ranges from 0.6 times to 1.4 times what you set. A negative amount turns this round: the routes thin as the LFO rises. The result is held to each route's own range (100% for → PITCH and → FOLD, 98% for → DELAY), so a route already at its limit can only dip; and a route set to 0 stays at 0 and stays switched off, whatever the knob says.

The LFO is the one on the PLAY page, with its shape, its RATE and its SYNC. Its PITCH, CUTOFF and AMP depths do not matter here: it moves the feedback even with all three at 0. A small tag on the loop picture shows a sine with a dot riding the LFO's present value and the amount, "+40%", and a line down to the routes; it is hidden at 0.

Nothing here changes the tap or the loop; it is an amount that moves. But the sound can move a good deal, because a loop is sensitive to its amounts: a route that growls at 70% can be a clean tone at 20%. Set the routes where you want the sound at its richest, choose a slow Sine or Triangle LFO, and bring LFO FEEDBACK up from 0.

### Listening exercise: a cloud that opens, holds and follows the beat

1. Choose **Granular** with the built-in pad (PAD), and set SIZE to 150 ms and DENS to 40. Click **[GRAIN]** (or press Ctrl+4). Hold a chord and watch the dots in the strip: with PAN SPREAD at 0 they all sit under the triangle. Turn **PAN SPREAD** up to 100% and listen to the cloud open from the centre into the whole field. Turn **SIZE SPREAD** up to 60% and hear the regularity of the grains fade.
2. Set SCAN to +0.15×, so that the head drifts. Press **FREEZE**: the head stops where it was, and the cloud holds one moment. Drag the head on the view, or turn POS, to move to another vowel of the pad. Switch FREEZE off and the head carries on from there.
3. Switch **SCAN SYNC** on, then set SCAN to +0.33× (the readout says "2 bars >"). In a DAW with the transport running, hold a chord through a few bars: the head crosses the pad once in two bars and goes back to the start on the beat. Turn SCAN to −0.33×, then to +1.0× ("1/4 >"), and hear the sweep reverse and become a rhythm.
4. Load **Generative Bells** (program 56) with the sequencer running. Its softer steps have chances of 40 to 70%, drawn as part-filled cells: listen to a line that is different each time round. Alt-drag one step down to 0%, where it never plays, and another up to 100%, where it always does. Stop, start again from the same place, and the same steps play.
5. Load **Broken Arp** (program 57). Step 3 is tied into step 4, which plays six times in ten: when step 4 is skipped, the note from step 3 ends where step 4 would have begun.
6. Load **Breathing Feedback** (program 58) and hold a note. Listen to the growl swell and clear at the LFO's pace (RATE 0.2 Hz, five seconds a cycle); turn **LFO** on the FEEDBACK page from +80% to −80%, and the breathing goes the other way round.

## Output and visual feedback

### Gain and stereo width

*(regular)*

**GAIN** is the vertical fader beside the meters: it sets the output level from −48 dB to +6 dB, initially 0 dB, with the value shown under it. Drag it, nudge it with the mouse wheel, or double-click it to return to 0 dB. **WIDTH**, the slider at the top of the panel, controls pitch-based voice placement from 0% to 100%, initially 60%. At zero width, voices are centred; increasing width places notes below C4 towards the left and notes above C4 towards the right, reaching the extremes two octaves either side at full width.

WIDTH is not the chorus or the echo (those are on the FX page, see [Space: chorus, echo and reverb](#space-chorus-echo-and-reverb)), nor a stereo image restored from an imported recording. A single C4 note remains centred even at full width, so try notes on either side of it or a chord when evaluating the control.

### CHARACTER and MIX

*(unusual)*

![The OUTPUT panel: WIDTH at 60%, the CHARACTER menu showing Analog Warmth, its MIX bar at 0%, and the GAIN fader and the meters below, shorter than before.](images/fig15-character.png)

Figure 15. The OUTPUT panel with CHARACTER and its MIX (v1.13.0 at 150%). *Actual application capture.* GAIN and the meters moved down to make room. What each CHARACTER does is in [Sidebands and memory](#sidebands-and-memory).

**CHARACTER**, the menu under WIDTH (v1.13.0), colours all the voices together, after they are mixed and before the LFO's tremolo and GAIN. Unlike FOLD or the filter's DRIVE, it treats each frequency differently, because it remembers the last fraction of a millisecond of the sound. It offers six kinds: Analog Warmth, Tape Slap, Glass Harmonic, Metallic Klang, Sub Octave and Bitecrusher. **MIX**, the bar under the menu, blends from the plain sound (0%, initially) to the coloured sound (100%). At 0% the stage is switched off and costs nothing. Above 0% it delays the whole output by 60 samples (1.25 ms at 48 kHz), and NeonSynth tells the DAW so that it can compensate. Changing CHARACTER crossfades over 10 ms, so it doesn't click.

**Bitecrusher and loud chords.** Bitecrusher's cube grows fast above full scale: below about 0 dBFS it barely changes the level, but on dense, loud chords it adds several decibels before the output's soft clipper. Measured with 16 sawtooth notes at full velocity, the peak rose from +5.9 to +10.2 dBFS, and with 16 square waves stacked in octaves and fifths from +8.4 to +15.4 dBFS. The clipper still holds the output at −1 dBFS and nothing distorts out of control, but the sound leans on the clipper and turns harder. Lowering GAIN does not tame it, because GAIN comes after CHARACTER: play softer, use fewer voices, or lower CHARACTER's MIX.

### Scope, spectrum, voices, and meters

- **SCOPE:** Displays the output waveform and uses the lowest active note as its pitch reference. Since v1.17.3 it carries the caption "OUTPUT: all voices, after CHARACTER, FX and GAIN", to tell it from the SHAPE strip's HEARD line, which shows one voice before those stages.
- **SPECTRUM:** Displays frequency content with the filter's response curve for the current mode, cutoff and resonance. When resonance raises a peak above the top of the display, the curve is lowered so the peak stays in view. With NAIVE on, red marks show where harmonics above Nyquist fold back to (see [NAIVE: hear aliasing](#naive-hear-aliasing)).
- **HARMONICS:** CUSTOM's 32 harmonic levels and phases, its presets and BUILD (see [CUSTOM and the HARMONICS view](#custom-and-the-harmonics-view)).
- **VOICES:** Provides one light per voice, with brightness following its envelope; a lit voice shows the note it plays, such as C#4 (middle C is C4; v1.13.0). With SCALE on, a lit voice whose note is **outside the scale is amber** instead of green, and fades the same way; note names are spelled for the key (Bb3 in F Major, where C♯4 would otherwise read C#4). The readout beside the lights says how many may play (16 V, or MONO). Click a light to set how many voices can play (see [Voices: from mono to 16](#voices-from-mono-to-16)); the lights above the limit are drawn as faint dots.
- **Envelope graph:** Shows the note shape with moving voice-position dots.
- **L/R meter:** Shows output levels, peak hold, and a clip indicator; click to reset the meter.

The scope and spectrum show the stereo mid signal, `(L + R) / 2`, rather than separate left/right traces.

The output soft clipper leaves signals below −6 dBFS unchanged and constrains peaks to below approximately −1 dBFS. Its indicator signals peak shaping, not a guarantee against clipping later in the DAW chain or excessive listening volume; lower GAIN when you want less peak shaping.

### The code panel: the C++ behind a control

*(unusual)*

![The display with the SCOPE tab and [CODE] at the right end of the tab row. Over the bottom of the display, the code panel is titled CUTOFF. Its header reads newCutoffHz, an arrow and 2517.9f. Four lines of code follow, numbered 181 to 184, with 2517.9f in place of the cutoff. A link under them names src/dsp/CytomicSvf.h, lines 181 to 184.](images/fig23-code-panel.png)

Figure 23. The code panel while CUTOFF is dragged (the PLAY page), with the x that closes it and the scroll bar at the right. *Actual application capture.* The panel covers the bottom of the display; nothing else moves.

While you move a control, a panel rises from the bottom of the display, over SCOPE, SPECTRUM or HARMONICS, and shows the lines of C++ that use the control's value. It is a way to see where a knob goes in the program. You do not need to read the code to use it.

What you see:

- **The header.** The control's name on the left. On the right, the name the code gives the value, an arrow and the value.
- **The value in the code.** In the lines, the value stands where the code holds it, in a box. It is written as the code holds it, not as the knob shows it: 35% is `0.35f`, and 24 ms is `0.024f`, because the code counts in fractions and seconds. Where the knob's own readout differs, it is shown beside the value in brackets.
- **The link.** The line at the bottom gives the file, the line numbers and the release, such as `src/dsp/CytomicSvf.h  L181-L184  @ v1.18.3`. Click it to open those lines on GitHub, at the tag of the release you are running, so the lines match your copy.
- **The colour.** The panel's frame has the colour of the control's section: cyan, magenta, amber, green, red or violet, as in [Finding your way around](#finding-your-way-around).

When it shows: while you drag, turn the wheel over, click or pick from a menu a control, and while a controller you taught with [MIDI learn](#midi-learn-map-a-knob-to-a-control) moves one. A different control replaces it at once.

To close it, press **Esc**, or click the **x** in its top right corner if your DAW keeps Esc for itself. It stays until you do (from v1.18.3; before that it faded after 2.5 seconds), and the next control you move brings it back. If Esc does nothing, click anywhere in the NeonSynth window first, so that the window has the keyboard.

To see the code around those lines, turn the **wheel** over the panel, or use the scroll bar at its right edge (from v1.18.3). The first turn opens the panel to eight rows, and you can then read the whole source file, from its first line to its last. The lines behind the control keep full brightness and a coloured bar at their left; the rest of the file is dimmer. Moving the same control leaves the file where you scrolled it, and moving another control shows that control's own lines.

When it does not show: host automation, loading a preset, the LFO and the envelopes moving a control by themselves, and the sequencer playing never show it. Drawing on the HARMONICS bars does not either, because the panel would cover your hand. Changing the page or the view hides it, and so does MIDI learn while it waits for a controller. A control with no code behind it, such as the step grid, the pattern row and the preset bar, shows nothing. Every one of the host parameters has an entry.

**[CODE]**, at the right end of the tab row, switches the panel off and on. It is on in a new instance. The choice is saved with the session, like SCANLINES. It is a view setting, not a parameter, so a DAW cannot automate it and MIDI learn cannot map it, and it never changes the sound. The panel takes no key but Esc, and that only while it shows, so the step keys go on playing.

Two factory presets are built to try it with. **Code: Cutoff by Hand** (program 102) holds a resonant saw with the filter nearly shut: turn CUTOFF slowly and watch `g = tan(pi * cutoffHz / sampleRate)` take your value while the sound opens. **Code: Fold by Hand** (103) is a sine through FOLD at MIX 100% and DRIVE 1, where it barely bends: raise DRIVE and watch `fastSin(halfPi * c * x)` take it as `c`, while the sine's peaks fold back on the SHAPE strip.

The code is explained in Volume 2, [The DSP Behind NeonSynth](theory/DSP-Behind-NeonSynth.md); the same book says how the panel is made (§20.7).

### SLOW: the scope in slow motion

*(advanced)*

The scope draws the sum of all voices too fast to follow. **SLOW** draws one cycle of one voice at a pace you can watch. Click **[SLOW]**, at the lower right of the SCOPE view, and the scope is replaced by a trace of the cycle that the lowest sounding voice plays: the same HEARD cycle that the [SHAPE strip](#the-shape-strip) draws, after RING, the envelope, DRIVE and the filter, but larger and at your pace. It needs a note: with none sounding, it says "play a note: SLOW draws its cycle". With the Sample or Granular source it says that they have no single cycle, because only the Oscillator and Random sources have one.

What you see and what you set:

- **The beam.** The bright trace is drawn from left to right by a beam, once every 1/RATE seconds. When it reaches the right end, the next sweep takes the newest cycle the voice has played.
- **RATE**, 1 to 20 sweeps a second (4 in a new instance). At 1 you see each cycle for a second; at 20 it looks like a steady, shimmering wave. It does not change the sound.
- **The ghost.** A faint cyan copy, labelled "before", is the cycle the last sweep drew. Turn a control and the gap between the two lines is what the control just changed.
- **PAUSE** holds the cycle still, with the beam parked at the right. **STEP**, while paused, takes the next cycle the editor receives (not every consecutive cycle) and keeps the one you were looking at as "before".
- **PIN** keeps the cycle on screen as an amber reference, labelled "pinned", while you change the sound; it replaces "before" as the ghost until you release it.
- **CHOP's ticks.** The 15 steps of the CHOP pattern are marked along the cycle, so you can see which part of the wave each one cuts.

The trace is what [HEARD](#listening-exercise-watch-the-heard-line) shows, so it leaves out what HEARD leaves out: CHARACTER, the LFO's tremolo, the effects, GAIN and the other voices. It is for looking at one sound's shape, not at the mix.

**[SLOW]** is a view setting, like [CODE]: it, and RATE, are saved with the session, it is off in a new instance, and a DAW cannot automate it. It never changes the sound. While it is on, the code panel sits a little higher so that the bar stays visible. Three factory presets are made for it: **Slow Staircase** (136), **Slow Fold Bloom** (137) and **Slow Ringing Stack** (138). See [Watch FOLD, CHOP and the filter in slow motion](#watch-fold-chop-and-the-filter-in-slow-motion).

## Presets

### The preset bar

*(regular)*

The preset bar in the header (region 11 in Figure 1) shows the current preset and, when the whole name fits, its category. **<** and **>** step through the factory presets, then your own, and wrap around (or, with **Favourites only** on, through your favourites: see [Favourites](#favourites)). Between **<** and the name is a heart: click it to mark the current preset as a favourite, or to unmark it. A filled magenta heart means a favourite, an outline means not. The heart is disabled while the name box shows **DEFAULT**, and for a preset file loaded from outside your preset folder; its hover text says what to do first (**SAVE** gives the sound a name, or puts the file in the folder), and then it can be a favourite.

The name box is narrow, so a long name is cut off with two dots (**..**), and the category is left out when the name does not fit beside it. Click the name for the menu:

- **FAVOURITES**: the presets you have marked, at the top of the menu, each with a heart, and the **Favourites only** item;
- **FACTORY**: the factory bank, grouped by category;
- **USER**: your presets, sorted by name;
- **Load a preset file...**: a preset from anywhere on your computer;
- **Show the preset folder**: opens the folder your presets are saved in (once you have saved one).

A new instance, or a session saved before v1.11.0, shows **DEFAULT**: no preset has been loaded.

A preset changes the sound, not the window: loading one never changes SCOPE or SPECTRUM, the envelope tab or SCANLINES. It sets every parameter, the pattern, CHOP's pattern and CUSTOM's harmonics (the SAW set for a preset that does not use CUSTOM); a parameter a factory preset does not list goes to its initial value, so each preset sounds the same whatever was loaded before it. One exception, since v1.17.0: KEY and SCALE. If you have chosen a scale and the preset brings none of its own (its SCALE is off, as in most factory presets), your KEY and SCALE stay, so you can try preset after preset in your scale; the preset's pattern still plays its own notes. A preset that has a scale (Broken Radio, Dorian Organ Chords, Generative Bells and the CHORD Diatonic presets) sets its KEY and SCALE, because it needs them to sound as designed. A project or session your DAW reopens gets back exactly the KEY and SCALE it was saved with. Factory presets use the built-in pad, so loading one replaces a sample you had loaded; the Sequence and Percussion presets switch RUN on, and the others switch it off.

### Favourites

*(regular)*

A favourite is a preset you come back to often. Load it, then click the heart in the preset bar. Click the heart again to take it out of your favourites. The **FAVOURITES** section at the top of the preset menu lists them, the factory presets first in their bank order and then your own by name, and each one has a heart beside it. With none marked, the section says **(none yet: click the heart in the bar)**.

**Favourites only** is the item below that section. Choose it to hide every preset that is not a favourite: the menu then lists only favourites, and **<** and **>** step through the favourites alone, wrapping round. If the current preset is not a favourite, **>** goes to the next favourite after it, and **<** to the one before. Choose the item again to show every preset. While **Favourites only** is on, the hovers on **<** and **>** read **Previous favourite** and **Next favourite**. With no favourites marked, nothing is hidden (the menu says **(none yet: all presets show)**), and **<** and **>** step through all presets as they do otherwise.

Favourites are kept in a plain text file, **Documents/NeonSynth/Favourites.txt**, beside **MIDI learn.txt** (in your Documents folder: `~/Documents` on Linux and macOS, the Documents folder on Windows). It has one line for each favourite: `factory:` and the preset's name, or `user:` and the preset file's name, where a user preset's name is its file name without `.neonpreset`. A factory and a user preset with the same name have separate hearts. Every instance of NeonSynth and every DAW shares the file, and the **Favourites only** setting is kept in it too. Copying the NeonSynth folder backs up your presets and your favourites together.

A damaged file does not stop NeonSynth: a file over 64 KB counts as empty, and otherwise lines that are not text (binary data, control characters, or more than 512 characters) are dropped and the rest are kept, including lines this version does not know, so they still work in a later one. If the file cannot be written, the preset bar says **Could not save the favourites in** followed by the file's path, and nothing changes.

Favourites are not saved in a DAW project or in a preset file. They are matched by name, so a factory preset added in a later release never moves a mark. If you rename a user preset file outside NeonSynth, its heart is lost; rename the file back and the heart returns. One case follows from matching by name: when you reopen a DAW project, NeonSynth knows only the name of the preset that was loaded, not the folder it came from. If that preset came from outside your preset folder and a preset with the same file name is in your preset folder, the heart shows the mark of the one in your folder, and clicking it marks or unmarks that one.

### Save your own

Click **SAVE**, type a name, choose a category (Bass, Lead, Pad, Keys, Sequence, Percussion, FX, or none) and click **SAVE** again. If a preset of that name exists, NeonSynth asks before replacing it. The preset stores the current sound: every parameter, the pattern, CHOP's pattern and the sample, embedded as in a session (see [Keep sample-based sessions portable](#keep-sample-based-sessions-portable)).

Presets are saved as `.neonpreset` files in **Documents/NeonSynth/Presets**, a folder created on the first save. To remove or rename one, use the folder: **Show the preset folder** opens it.

A preset file is an ordinary NeonSynth session, so you can send one to someone, and they load it with **Load a preset file...** or by copying it into their own preset folder. A damaged file is refused with a message, and the current sound stays as it was.

### A/B compare: two versions of the sound

*(regular)*

**[A]**, **[B]** and a copy button sit right of **SAVE** in the preset bar. They let you change a sound and compare it with how it was, by ear and at the same loudness.

How it works:

1. A new instance hears **A**, with B empty. Set a sound you like.
2. Click **[B]**. NeonSynth stores the sound you hear and copies it into B, which is then the sound you hear. Change something in B, for example one knob.
3. Click **[A]** and **[B]** by turns. Each click puts back the whole sound of that version: every control, the step pattern, the CHOP and harmonic tables and the sample, as a preset holds them. The version you leave keeps your edits.

The version you hear is the live one: every edit, preset load and SAVE acts on it. The other waits as a stored copy. Because a click loads a stored sound as a preset load does, **UNDO** starts afresh after it, and the window's own settings (the page, the display's view, SCANLINES, [CODE] and [SLOW]) do not change.

**The copy button** says **[A>B]** while A is heard and **[B>A]** while B is. It copies what you hear onto the other version. Right-click **[A]**, **[B]** or the copy button for **Copy A to B**, **Copy B to A** and **Clear B**; Clear B empties B, and while B was heard, A is loaded and heard.

**Loudness match.** A louder sound nearly always seems better, so NeonSynth evens the level out. It plays a short test chord (C major, 1.5 seconds) through each version, measures its level, and plays the louder version quieter by the difference, at the very end of the signal chain, with a smooth change. It never makes a version louder. The match is on whenever B holds a sound, and with B empty nothing in the signal changes. When a trim is in force, the hint of the lit button says so, for example "B: played 1.8 dB quieter, to match A's loudness". The measure is repeated for the sound you hear once you have left it alone for a second. A sound that makes no sound for the chord (for example a sequencer mode that ignores the keyboard) is not matched.

What it does not do: it measures a chord, not the pattern or your playing, so a version that is loud only on high notes can still seem louder. It matches the level at the chain's end, so your own **GAIN** is part of what is matched.

**What is kept.** A and B live in the plug-in instance while it lives, and survive closing the window. They are not saved with the session, a project or a preset, and they are not parameters, so a DAW cannot automate them. To keep a version, load it, then **SAVE** it as a preset. Three factory presets are made as A/B starting points: **Twin Drive Bass** (139), **Twin Character Keys** (140) and **Twin Chorus Pad** (141). See [Learn one control with A/B](#learn-one-control-with-ab).

### Presets in a DAW

The factory presets are also the DAW's program list, so a host's program menu can choose them. A saved project remembers which preset it came from and shows it in the preset bar when it opens; whatever you changed after loading the preset is kept, because the project saves the sound itself. Favourites are not part of the project either: they are kept in the shared **Favourites.txt** file (see [Favourites](#favourites)).

On a fresh instance, choosing program 0 (Glass Bell) from a DAW's program list does nothing until another program has been chosen: the VST3 plugin wrapper ignores a change to the program it takes to be current already. Use the preset bar instead, or choose another program first.

Each release adds its new factory presets after the others, so a preset's program number never changes. A VST3 host that stores the program choice on its own, as a position in the list (an automation lane on the Program parameter, say), rather than in the project's saved plugin state, can land on a different preset after an update that added presets, because the same position now falls further along a longer list. Projects keep NeonSynth's whole state and open as they were; if a host's program automation picks the wrong preset after an update, choose the preset again and re-record that automation.

### The factory bank

| # | Name | Category | What it is |
|---|---|---|---|
| 0 | Glass Bell | Keys | A folded sine whose filter envelope mellows it as it fades; play from C6 up. |
| 1 | Comb Chime | Keys | A triangle with CHOP COMB 3 and a light fold: a metallic chime with a soft ring. |
| 2 | Marimba Chop | Keys | A square with CHOP COMB 4 and a 450 ms decay: wooden, hollow mallet notes. |
| 3 | Warm Sub | Bass | A sine with a touch of fold, cutoff 900 Hz, centred: a round sub bass for C1 to C3. |
| 4 | Folded Growl | Bass | A sawtooth folded hard (DRIVE 8) under a 1.5 kHz low-pass: a gritty bass. |
| 5 | Chopped Lead | Lead | The chopped, folded lead below, mono, with LEGATO and GLIDE 80 ms: overlapping keys glide. |
| 6 | Sampled Pad | Pad | The built-in pad looped through its middle half, with a slow attack and a 2 s release; hold chords. |
| 7 | Shimmer Cloud | Pad | Dense 40 ms grains of the pad, slowly scanned; play octaves or fifths. |
| 8 | Frozen Cloud | Pad | 150 ms grains held at one point of the pad; move POS to explore. |
| 9 | Rounded Bass | Sequence | The rounded sequencer bass below on the default bassline, with two SLD steps and GLIDE 60 ms. |
| 10 | Random Pluck | Sequence | Random-source plucks in 1/8 with velocity accents; each note differs. |
| 11 | Broken Radio | Sequence | A noisy, folded Random wave locked to A minor pentatonic, LENGTH 12 against the bar. |
| 12 | Closed Hat Loop | Percussion | Noise high-passed at 7 kHz with a 50 ms decay, in 1/16 with accents on the beat. |
| 13 | Wind Sweep | FX | Band-passed noise that rises into a whistle, with Random LFO gusts; hold low notes. |
| 14 | Gale | FX | Wind Sweep louder and wilder: a howling, gritty storm; add a fifth above. |
| 15 | Drifting Cloud | FX | 100 ms grains scanning forward through the pad: a moving atmosphere. |
| 16 | Drawbar Organ | Keys | CUSTOM: harmonics 1, 2, 3, 4, 6 and 8, like an organ's drawbars; add the mod wheel for vibrato. |
| 17 | Square Ladder | Keys | CUSTOM: harmonics 1, 4, 9, 16 and 25 only, a bell that is still in tune; play from C4 up. |
| 18 | Octave Stack | Bass | CUSTOM: harmonics 1, 2, 4 and 8, octaves with no fifths; mono. |
| 19 | Hollow Reed | Lead | CUSTOM: odd harmonics only, the hollow tone of a clarinet, with a slow LFO vibrato. |
| 20 | Phase Matters | Lead | A sawtooth's 16 levels with scattered phases, folded at 80%. Press ZERO PHASE in the HARMONICS view: the tone changes, because FOLD hears the shape; with FOLD at 0% it would not. |
| 21 | Aliased Arcade | Lead | NAIVE: a square with no band-limiting and the filter off, so high notes alias into chiptune grit; play from C6 up and watch the red marks in the SPECTRUM. |
| 22 | Vowel Ah | Pad | CUSTOM: a hump at harmonics 6 to 9 over a soft slope, like a sung vowel; it moves with the note, so it sounds most like a voice around C3. |
| 23 | Fold-back Siren | FX | NAIVE: a sawtooth swept an octave up and down by the LFO; as it rises, the aliased harmonics fall. Hold a note from C6 up. |
| 24 | Tubular Bells | Keys | CUSTOM: strike partials 2, 3 and 4 over a weak hum, as a tube's strike note is heard, with fainter high partials; a bright strike that mellows and a long ring with a slow beat. Play from C4 to C6 (v1.13.0). |
| 25 | Acid Line | Sequence | A 303-style line on a resonant sawtooth: a snappy filter envelope, accented steps (higher velocity) open the filter further, and SLIDE steps glide into the next note. Press play; change the cutoff and resonance while it runs (v1.13.0). |
| 26 | Orchestra Hit | Keys | CUSTOM: a bright brass-and-strings stab with a noisy bite, after the sampled orchestra hit of 1980s pop. Twenty-four harmonics give the brass, a touch of NOISE the bite, and the filter envelope snaps shut in 300 ms. Play short chords (v1.13.0). |
| 27 | Swelling Brass Pad | Pad | A sawtooth that swells open: the amp envelope rises over 1.2 s and the filter envelope opens over 1.8 s, with a slow LFO vibrato and a breath of NOISE, after the brassy pads of early-1980s film scores. Hold chords; the mod wheel adds more vibrato (v1.13.0). Since v1.16.2 aftertouch also opens the filter (AT → CUTOFF 1.5 octaves) and adds vibrato (AT → VIBRATO 25 cents); without aftertouch it sounds as before. |
| 28 | Ring Clang | Percussion | RING at RATIO 1.41 and MIX 100% on a short square with NOISE: every harmonic splits into a pair that no longer lines up, so each note clangs like struck metal (v1.13.0). |
| 29 | Fixed Robot | FX | RING with TRACK off at 70 Hz: the carrier stays put whatever you play, so every note gets the same metallic buzz (v1.13.0). |
| 30 | FM Electric Piano | Keys | FM at RATIO 1 and INDEX 1.6 on a sine; the filter envelope closes after the strike, standing in for the index envelope an FM piano has. Play chords (v1.13.0). |
| 31 | FM Bass | Bass | FM at RATIO 0.5 and INDEX 3: the sidebands fall an octave below the note, a growling sub with a snappy filter attack (v1.13.0). |
| 32 | FM Brass | Lead | FM at RATIO 1 and INDEX 2.5, the filter opening over 120 ms as a brass patch's index swells, with a light vibrato (v1.13.0). |
| 33 | Warm Console | Pad | Sampled Pad's settings through CHARACTER Analog Warmth at MIX 60%: rounder and darker, with a little saturation (v1.13.0). |
| 34 | Glass Choir | Pad | Vowel Ah's CUSTOM wave through CHARACTER Glass Harmonic at MIX 70% (v1.13.0). |
| 35 | Gated Ramp | Sequence | CHOP with drawn depths falling from 100% to 0% across the 16 steps, so the sawtooth's level ramps up within every cycle; sequenced. Draw your own shape in the SHAPE strip (v1.13.0). |
| 36 | Self-Oscillating Bell | Keys | A sine with → PITCH at 45% and → DELAY at 55% with TUNE 1.5: the voice rings against itself, a bell with a metallic edge (v1.14.0). |
| 37 | Feedback Growl | Bass | A folded sawtooth with → FOLD at 60% (and a little → PITCH): the drive moves with each wave, so the fold changes cycle by cycle and the bass growls (v1.14.0). |
| 38 | Tuned Comb Pluck | Keys | A click of sawtooth into → DELAY at 95%, TUNE 1: the comb tuned to the note rings on like a plucked string; lower CUTOFF to damp it (v1.14.0). |
| 39 | Fold Scream | Lead | A square folded hard, → FOLD at 80% and → PITCH at -30%: a lead that screams (v1.14.0). |
| 40 | Breathing Drone | Pad | A sawtooth through → DELAY at 80%, its comb damped and freed by a slow LFO on the cutoff inside the loop; play chords (v1.14.0). |
| 41 | Analog Kick | Percussion | A sine whose pitch drops three octaves in 60 ms (the PITCH envelope): an analog drum machine's kick; play C1 to C2 (v1.15.0). |
| 42 | Laser Zap | FX | A square that starts four octaves up and falls in a quarter second, with a quick ping-pong echo (v1.15.0). |
| 43 | Dub Chord | Keys | A short filtered chord stab into a synced dotted-1/8 ping-pong echo that darkens each repeat; play chords on the off-beat (v1.15.0). |
| 44 | Chorused Strings | Pad | Slow sawtooth strings widened by the chorus, after the string machines of the 1970s; hold chords (v1.15.0). |
| 45 | Pitch-Drop Tom | Percussion | A sine and a little noise falling an octave in 180 ms, with a short echo: a tuned electronic tom; play C2 to C3 (v1.15.0). |
| 46 | Hall Pad | Pad | Slow pad chords in a large hall: SIZE 80%, DAMPING 30%, MIX 40%; play C3 to E4 and hold. |
| 47 | Damped Room Keys | Keys | Short keys in a small room with the highs damped: SIZE 25%, DAMPING 70%, MIX 30%; play C4. |
| 48 | Swell Echo Wash | FX | A long wash that swells into a large room: SIZE 90%, DAMPING 50%, MIX 35%; play C3 and hold (v1.15.1). |
| 49 | Touch FM Keys | Keys | An FM electric piano that answers your touch: VEL on INDEX +5 and the filter's VEL +1.5 octaves, so soft notes stay round and hard ones bark; play C3 to C5 at different strengths (v1.16.1). |
| 50 | Accent Fold Bass | Sequence | A folded triangle bassline with every step equally loud (AMP's VEL 0%): the accented steps fold harder and drop from 7 semitones above, so velocity becomes a tone control (v1.16.1). |
| 51 | Pressure Swell | Pad | Quiet until you press: aftertouch swells each note up, opens the filter two octaves and adds vibrato, as on a CS-80 (AT → AMP 75%); for a keyboard with aftertouch (v1.16.2). |
| 52 | Minor Seventh Stabs | Keys | One key plays a minor seventh chord (CHORD Minor 7): short square stabs with an echo, for house and dub chords from single fingers (v1.16.2). |
| 53 | Dorian Organ Chords | Keys | CHORD Diatonic in D Dorian: every white key plays its own triad of the mode (D gives Dm, G gives G, C gives C); hear how one scale's chords change colour (v1.16.2). |
| 54 | Frozen Choir | Pad | FREEZE holds the head on one vowel of the pad and PAN SPREAD (85%) scatters its grains across the field, with SIZE SPREAD 50% and a reverb; hold chords and move POS to scrub (v1.16.5). |
| 55 | Tempo Cloud | FX | SCAN SYNC: the head crosses the whole pad in two bars at the host's tempo and restarts on the bar line, with SIZE SPREAD 30%, PAN SPREAD 50% and a synced echo; hold a chord through a few bars (v1.16.5). |
| 56 | Generative Bells | Sequence | A major-pentatonic bell line (RING at RATIO 3.5) whose softer steps play by chance, 40 to 70%, through a ping-pong echo: every cycle differs, while a render from the same start repeats (v1.16.5). |
| 57 | Broken Arp | Sequence | A sawtooth arpeggio with ties and slides, whose off-beat steps drop out by chance; a tie into a skipped step ends there (v1.16.5). |
| 58 | Breathing Feedback | FX | → PITCH 40% and → FOLD 35% with LFO FEEDBACK +80% from a slow sine: the tone breathes from clean to growling and back; hold a note (v1.16.5). |
| 59 | One-Finger Strings | Pad | CHORD Major 7: one key plays a whole major-seventh string pad that slowly opens and closes (LFO on the cutoff); hold single keys from C3 to C4 (v1.17.0). |
| 60 | Rave Minor Stab | Keys | CHORD Minor triad on a sawtooth with a snapping filter envelope and a room: the early-1990s rave stab from one finger; play short notes from C3 to C4 (v1.17.0). |
| 61 | Major Key Progression | Keys | CHORD Diatonic in C major on FM keys: C, F, G and A play I, IV, V and vi, so one finger at a time plays a pop progression; every white key gives its own triad (v1.17.0). |
| 62 | Harmonic Minor Pulse | Sequence | Layer mode: a 1/16 bass pulse in A harmonic minor while your keys add Diatonic chords over it; E gives E major (the scale's raised G#), the chord that pulls back to Am. Play A, D, E and F from A3 up (v1.17.0). |
| 63 | Pressure Chord Swell | Pad | CHORD Sus4 with aftertouch: one key plays an open, unresolved chord that swells and brightens as you press (AT AMP 60%, AT CUTOFF 2.5 octaves); for a keyboard with aftertouch (v1.17.0). |
| 64 | Grain Chord Cloud | Pad | CHORD Add 9 on the grain cloud: each of the chord's four notes is its own slowly scanning cloud, and PAN SPREAD scatters them across the stereo field; hold one key (v1.17.0). |
| 65 | Square Octave Flip | Lead | LFO Square on PITCH ±12 semitones, SYNC 1/4: the note jumps an octave below and an octave above every eighth note, so the key you hold is never heard; hold one key (v1.17.0). |
| 66 | Square Trance Gate | Pad | LFO Square on AMP 100%, SYNC 1/8: a held chord chopped on and off in sixteenths, the trance gate; hold chords (v1.17.0). |
| 67 | Saw Ramp Wah | Keys | LFO Saw on CUTOFF ±2 octaves with RES 55%, SYNC 1/8T: the filter rises through each triplet eighth, then snaps shut; hold chords (v1.17.0). |
| 68 | Backwards Swell | Pad | LFO Saw on AMP 100%, SYNC 1/2: every half bar fades in from silence and cuts off, like tape played backwards; hold chords (v1.17.0). |
| 69 | Sample-and-Hold Burble | Bass | LFO Random on CUTOFF ±2.5 octaves with RES 70%, SYNC 1/16: a new filter setting on every sixteenth, the classic sample-and-hold burble; hold low notes (v1.17.0). |
| 70 | Computer Bleeps | FX | LFO Random on PITCH ±12 semitones, SYNC 1/16T, on a square: a new pitch, in no scale, every triplet sixteenth, the film computer thinking; hold one key (v1.17.0). |
| 71 | Saw Siren | FX | LFO Saw on PITCH ±12 semitones, SYNC 1 bar: the note climbs two octaves through each bar and drops back, a rising siren; hold one key (v1.17.0). |
| 72 | Random Drift Pad | Pad | LFO Random on CUTOFF ±1.5 octaves, SYNC 2 bars: the pad holds one brightness, then jumps to a new one every two bars, sample and hold slowed down; hold chords (v1.17.0). |
| 73 | Four-Bar Tide | Pad | LFO Sine on CUTOFF ±2 octaves, SYNC 4 bars: the pad opens and closes once every four bars, in time with the phrase; hold chords (v1.17.0). |
| 74 | Rising Chirp | FX | PITCH AMOUNT −24, DECAY 80 ms: each note starts two octaves below and rises into its pitch, a chirp, Laser Zap backwards; play short notes from C5 up (v1.17.0). |
| 75 | Swoop-Up Lead | Lead | PITCH AMOUNT −12, DECAY 600 ms: every note scoops up an octave into its pitch, as a singer or a slide guitar might; play slow melodies (v1.17.0). |
| 76 | Pitch-Click Pluck | Keys | PITCH AMOUNT +24, DECAY 8 ms: the drop is too short to hear as a sweep and becomes the click of a pluck's attack; set AMOUNT to 0 to hear the click go (v1.17.0). |
| 77 | Swung Blues Bass | Sequence | E blues on a round sawtooth bass: RUN on, Rate 1/16, SWING 60%, KEY E, SCALE Blues. Every second step is late, so the line shuffles; turn SWING to 0 to hear it straighten (v1.17.0). |
| 78 | Phrygian Triplets | Sequence | E Phrygian on a folded triangle: RUN on, Rate 1/8T, KEY E, SCALE Phrygian. Three plucks to a beat, and the flat second (F over E) that gives the mode its Spanish colour (v1.17.0). |
| 79 | Lydian Rolls | Sequence | F Lydian on a sine with a little ring modulation: RUN on, Rate 1/32, KEY F, SCALE Lydian. A fast, glassy roll whose raised fourth (B over F) floats; 1/32 is twice as fast as 1/16 (v1.17.0). |
| 80 | Mixolydian Shuffle | Sequence | G Mixolydian on an organ-like square: RUN on, Rate 1/16T, KEY G, SCALE Mixolydian. Six notes to a beat, with the flat seventh (F over G) of rock and blues (v1.17.0). |
| 81 | Locrian Clock | Sequence | B Locrian on its own clock: RUN on, SYNC off, TEMPO 76, Mode Transpose, KEY B, SCALE Locrian. Hold C4 to start it; it keeps its slow tempo whatever the DAW's, and the flat fifth (F over B) never settles (v1.17.0). |
| 82 | Whole-Tone Dream | Sequence | C whole tone in Replace mode: RUN on, Mode Replace, Rate 1/8, KEY C, SCALE Whole tone. Six notes a whole step apart, no home note, a dream sequence; while it runs the keyboard plays nothing (v1.17.0). |
| 83 | Latched Transpose | Sequence | Mode Transpose with HOLD on, KEY A, SCALE Natural minor: tap a key once and an A natural minor riff keeps playing from it (C4 as written, D4 a step up) until you tap another (v1.17.0). |
| 84 | Pad One-Shot | Keys | The built-in pad read once from START 30% to its end, ROOT C3 (Sample, One-shot): C3 plays the recording at its own pitch, higher keys read it faster and end sooner (v1.17.0). |
| 85 | Pad Release Tail | Pad | Loop until release on the built-in pad: it loops the middle half (L.START 25%, L.END 75%) while you hold the key, then reads on to the recording's end as the 3 s RELEASE fades; hold chords, then let go (v1.17.0). |
| 86 | Notch Sweep | Pad | A sawtooth through the Notch filter, its cutoff swept by a slow Triangle LFO (RATE 0.15 Hz, CUTOFF +2 octaves): a hole moving up and down through the harmonics, like a phaser; hold chords (v1.17.0). |
| 87 | Tape Slap Keys | Keys | CHARACTER Tape Slap at MIX 100% and a slapback echo on its own clock (SYNC off, TIME 110 ms, FEEDBACK 10%, PING-PONG off): dull, soft keys with a 1950s echo (v1.17.0). |
| 88 | Klang Brass | Lead | CHARACTER Metallic Klang at MIX 100% on a soft square: the strongest odd harmonics, so loud notes turn hard and brassy while soft ones stay round (v1.17.0). |
| 89 | Sub Octave Saturator | Bass | CHARACTER Sub Octave at MIX 100% on a sine bass: despite its name it adds no octave below, but odd harmonics that thicken the sine as you play harder (v1.17.0). |
| 90 | Bitecrushed Lead | Lead | A bright sawtooth lead with CHARACTER Bitecrusher at MIX 80%: a subtle colour, because the sawtooth's own harmonics hide most of what it adds; loud chords bring out a little more (v1.17.0). |
| 91 | Velocity Growl | Bass | The VEL beside FEEDBACK at +100%: the → PITCH and → FOLD routes feed back up to twice as hard on hard notes, so a soft note is round and a hard one growls (v1.17.0). |
| 92 | Major Triad Brass | Keys | CHORD Major triad: one key plays a major triad (root, major third, fifth) on brassy sawtooths, with an echo synced to 1/4; play short notes (v1.17.0). |
| 93 | Diminished Tension | Keys | CHORD Dim triad: a minor third and a flat fifth, the tense chord of a film's suspense, with an echo synced to 1/4T; play slow chords (v1.17.0). |
| 94 | Augmented Dream | Pad | CHORD Aug triad: two major thirds stacked, a sharp fifth that floats with no home, with a long echo synced to 1/2 and a reverb; hold single keys (v1.17.0). |
| 95 | Sus2 Pluck | Keys | CHORD Sus2: the root, the second and the fifth, an open chord with no third, plucked through an echo synced to the dotted 1/16 (v1.17.0). |
| 96 | Dominant Seventh Keys | Keys | CHORD Dom 7: a major triad with a flat seventh, the chord that wants to move on (the blues' chord), on FM keys with an echo synced to the dotted 1/4 (v1.17.0). |
| 97 | Half-Diminished Pad | Pad | CHORD Min7b5: a diminished triad with a minor seventh, the jazz ii of a minor key, as a soft pad with an echo synced to 1/8T; hold single keys (v1.17.0). |
| 98 | Silent Film Dim7 | Keys | CHORD Dim 7: four notes a minor third apart, the villain's chord of silent films, with a fast Triangle tremolo (LFO AMP 50% at 7 Hz); strike single keys (v1.17.0). |
| 99 | Sequenced Chord Progression | Sequence | CHORD Diatonic with STEPS lit: four steps play C, Am, F and G in C major, and F slides into G voice by voice; it starts on load, then try SCALE Dorian (v1.17.0; the recipe in [Sequenced chord progression](#sequenced-chord-progression)). |
| 100 | Resonant Saw Sweep | Lead | A slow LFO sweeps a resonant low-pass over a saw: hold a low key and watch the SHAPE strip, where the bright HEARD line rounds off and rings while the faint saw stays put (v1.17.3; see [Watch a filter sweep shape the cycle](#watch-a-filter-sweep-shape-the-cycle)). |
| 101 | Ring Beat Organ | Keys | RING at RATIO 1.5 and MIX 60% on a sine: the cycle beats against the carrier, so the HEARD line changes from cycle to cycle while the built sine stands still (v1.17.3; see [See the ring's beat](#see-the-rings-beat)). |
| 102 | Code: Cutoff by Hand | Lead | With [CODE] on, hold a low key and turn CUTOFF slowly: the panel shows g = tan(pi * cutoffHz / sampleRate) with your cutoff filled in, and the resonant saw opens as g grows (v1.18.0; see [The code panel](#the-code-panel-the-c-behind-a-control)). |
| 103 | Code: Fold by Hand | Keys | With [CODE] on, hold a key and raise FOLD DRIVE from 1: the panel shows fastSin(halfPi * c * x) with your drive as c; past 1 the sine's peaks fold back and the SHAPE strip grows new ripples (v1.18.0; see [The code panel](#the-code-panel-the-c-behind-a-control)). |
| 104 | Drive Sub | Bass | A plain sine pushed into FILTER DRIVE: the saturation adds odd harmonics, so a pure sub can be heard on small speakers; play C1 to C2 (v1.18.2). |
| 105 | Reese | Bass | A saw thickened by a slow, deep CHORUS: the copies drift apart in pitch and beat against each other, the moving growl of drum and bass; hold C1 to C2 (v1.18.2). |
| 106 | Acid | Bass | A saw through a resonant low-pass whose envelope snaps shut, with glide on the slid steps of the pattern: the 303 squelch; it starts on load, try turning CUTOFF and RESONANCE (v1.18.2). |
| 107 | Wub | Bass | A triangle LFO synced to 1/8 opens and closes a resonant low-pass over a saw: the wobble of dubstep, locked to the tempo; hold a low key (v1.18.2). |
| 108 | Pluck Bass | Bass | A saw whose filter envelope opens and shuts within 150 ms: the note starts bright and goes dark at once, a plucked bass; play C1 to C3 (v1.18.2). |
| 109 | Crush Bass | Bass | A saw through CHARACTER Bitecrusher at 60%: the steps in its wave add gritty digital overtones above the low-passed body; play C1 to C2 (v1.18.2). |
| 110 | 808 Kick | Percussion | A sine that falls 18 semitones in 120 ms and then rings for a second, with a little drive: the long, booming 808 kick; play C1 to C2 (v1.18.2). |
| 111 | Snare | Percussion | The Random source plus noise under a band-pass: a burst of unpitched rattle with no tone to it; it plays a backbeat with a quiet ghost note on load (v1.18.2). |
| 112 | Open Hat | Percussion | Noise through a high-pass with a 300 ms decay: the hiss of an open hi-hat; it plays on the off-beats on load, to sit against the Closed Hat Loop (v1.18.2). |
| 113 | Cowbell | Percussion | Two squares a fifth apart, ring-modulated at RATIO 1.48 and band-passed: the clanking two-tone cowbell of the 808; play C4 to C5 (v1.18.2). |
| 114 | Clap | Percussion | Band-passed noise burst repeated by a 20 ms echo: the repeats are the hands landing one after another; it plays on beats 2 and 4 with a late ghost clap on load (v1.18.2). |
| 115 | Dorian Gaps | Sequence | CHORD Minor 7 with STEPS in A Dorian: only A, B and E make a Minor 7 inside the scale, so steps whose chord leaves the scale stay silent and the gaps are the rhythm; watch the header turn amber on them (the recipe in [Rhythm from silence: scale-only chords](#rhythm-from-silence-scale-only-chords)) (v1.18.2). |
| 116 | Mixolydian Sus2 | Pad | CHORD Sus2 in D Mixolydian: C, D, E, G and A make Sus2 chords inside the scale; F and B would leave it and stay silent, the header says why; hold the keys (v1.18.2). |
| 117 | Dim7 Harmonic | Sequence | Dim 7 CHORD STEPS in A Harmonic minor: G#, B, D and F are one diminished chord in four inversions and sound; A, C and E would leave the scale and stay silent; watch the header (the recipe in [One chord in four inversions: Dim 7 in harmonic minor](#one-chord-in-four-inversions-dim-7-in-harmonic-minor)) (v1.18.2). |
| 118 | Whole Tone Aug | Pad | CHORD Aug triad in C Whole tone, the one scale that holds Aug triads: C, D, E, F#, G# and A# shimmer as two chords; any other key is silent and the header says it is not in C Whole tone (the recipe in [Whole-tone shimmer](#whole-tone-shimmer)) (v1.18.2). |
| 119 | Lydian Numerals | Sequence | CHORD Diatonic STEPS walk up F Lydian, one chord per step; watch the header name each chord with its roman numeral (I II iii iv° V vi vii) and the lit voices stay in the scale (v1.18.2). |
| 120 | Pulse Chorus | Lead | A square through a slow, deep CHORUS: the detuned copies phase against each other so the pulse seems to widen and narrow, as PWM does, while a triangle LFO moves the filter; mono, play C3 to C5 (v1.18.2). |
| 121 | Touch FM Lead | Lead | FM at RATIO 2 that answers your touch: soft notes are a pure flute, hard ones bark (FM VEL +6, AMP VEL 70%, FILTER VEL 1); mono with a little glide, play C3 to C5 at different strengths (v1.18.2). |
| 122 | Fold Touch | Lead | A triangle folded harder the harder you play (FOLD VEL +6 from a gentle DRIVE of 1.2): soft notes are mellow, hard ones grow bright ripples; play C3 to C5 at different strengths (v1.18.2). |
| 123 | Glide Singer | Lead | A mono saw with LEGATO and a 140 ms GLIDE: overlapping notes slide like a voice; press the key after it sounds and aftertouch adds vibrato (AT VIBRATO 80%); play C3 to C5 (v1.18.2). |
| 124 | Event Horizon | Pad | CUSTOM odd harmonics with FM at RATIO 2, a comb of half a period (→ DELAY 70%, TUNE 0.5) that rings on the even harmonics and that LFO FEEDBACK swings in and out every 12 s, then Glass Harmonic, chorus, echo and a huge hall; press to open the filter, and listen for the even harmonics swelling and fading (v1.18.2). |
| 125 | Tuned Cloud Cathedral | Pad | A wide grain cloud given pitch by → DELAY at 85% with TUNE 1, ringed an octave up, under CHORD Minor 7, Tape Slap and a long hall: the comb pulls notes out of the cloud; lower → DELAY and hear it dissolve back into air (v1.18.2). |
| 126 | Probability Acid Storm | Sequence | E Phrygian acid on a sawtooth: harder steps fold more (FOLD VEL) and open the filter (FILTER VEL), some steps play only by chance, → FOLD and → PITCH feedback, Bitecrusher and a ping-pong 1/8T echo; it starts on load and no two bars are the same (v1.18.2). |
| 127 | Inharmonic Bell Garden | Sequence | Fibonacci CUSTOM harmonics ringed at RATIO 2.76, so whole-number partials become an inharmonic bell, with → DELAY at TUNE 1.5, a PITCH envelope strike, CHORD Aug triad on STEPS in C Whole tone, steps by chance, echo and hall; listen to the chords never settle (v1.18.2). |
| 128 | Chaos Fold Lead | Lead | A folded square whose → FOLD and → PITCH feedback is redrawn seven times a second by a Random LFO on LFO FEEDBACK, so each moment has a different amount of chaos; mono with LEGATO and GLIDE, a pitch blip on each attack; play C3 to C5 (v1.18.2). |
| 129 | Clangor Choir | Pad | A CUSTOM vowel through a ring at a fixed 97 Hz (TRACK off) under CHORD Add 9: each note of the chord gets different sidebands, so one shape clangs differently in every key; band-pass, Metallic Klang, tremolo and chorus; hold chords (v1.18.2). |
| 130 | Comb Nebula | FX | Random source plus NOISE into → DELAY at 96%, TUNE 1: noise becomes plucked strings at each note's pitch; CHORD Sus4, and the PITCH envelope starts the whole comb two octaves down and lifts it to the note over three seconds, into a 1/2 echo and a vast hall (recipe: [Stacking stages: pitch out of noise](#stacking-stages-pitch-out-of-noise)) (v1.18.2). |
| 131 | Tectonic Sub | Bass | A sawtooth with FM at RATIO 0.5 (a sub-harmonic), FOLD driven by velocity, → FOLD feedback, a 12-semitone PITCH thump, a hard filter envelope and CHARACTER Sub Octave; mono with LEGATO; play C1 to C2 softly, then hard, and hear the fold open (v1.18.2). |
| 132 | Harmonic Minor Machine | Sequence | The built-in pad looped as the source, CHORD Diatonic on STEPS in A Harmonic minor: Am, F, Dm and E, where the scale's G# makes E major; ringed an octave up, a comb at 40%, chorus, echo and hall; listen for the G# in the fourth chord (v1.18.2). |
| 133 | Pressure Beast | Lead | Pressure does three jobs at once, AT CUTOFF opens the filter, AT AMP swells the level and AT VIBRATO widens the pitch, while velocity sets the FM and the feedback (FM VEL, VEL beside FEEDBACK); hold a note and lean into the key; for a keyboard with aftertouch (v1.18.2). |
| 134 | Carved Fourier Pulse | Sequence | CUSTOM harmonics cut by drawn CHOP depths at COMB 3 inside each note, a D Dorian 1/16T line and a synced 1/8 LFO on the cutoff: three rhythms at three time scales, the cycle, the step and the bar; it starts on load (v1.18.2). |
| 135 | Total Signal Path | FX | Nearly every stage at once: CUSTOM, CHOP, NOISE, FOLD, RING and FM, all three feedback routes swung by LFO FEEDBACK, both envelopes, CHORD Min7b5, aftertouch, CHARACTER, chorus, echo and reverb; hold chords and turn stages off one at a time to hear each leave (v1.18.2). |
| 136 | Slow Staircase | Keys | One held note whose cycle is cut into 16 steps by drawn CHOP depths, from none to full and back: turn SLOW on (RATE 2 to 4) and watch the triangle lose a little more of itself at each step, a staircase inside one cycle; hold C3 (v1.18.2). |
| 137 | Slow Fold Bloom | Lead | A pure sine folded back on itself (FOLD 100%, DRIVE 6): turn SLOW on and watch each cycle sprout extra ripples where the wave is folded; lower FOLD DRIVE and the ripples smooth out into the sine again; hold C3 (v1.18.2). |
| 138 | Slow Ringing Stack | FX | RING at 1.5, FOLD, CHOP and a resonant low-pass stacked on one sawtooth: turn SLOW on and watch the filter ring after each edge of the cycle, then how the fold, the ring and the chop each reshape what it rings on; turn the stages off one at a time; hold C2 (v1.18.2). |
| 139 | Twin Drive Bass | Bass | An A/B starting point: a sawtooth through a resonant low-pass with filter DRIVE at 0. Store this as A, then in B turn only DRIVE up to 70%: A/B matches the loudness, so what you hear change is the growl added to the resonance; play C1 to C2 (v1.18.2). |
| 140 | Twin Character Keys | Keys | An A/B starting point: a plain triangle key with CHARACTER on Glass Harmonic at MIX 0. Store this as A, then in B turn only CHARACTER MIX up to 100%: the same note gains bright glassy overtones at the same loudness; play C4 to C5 (v1.18.2). |
| 141 | Twin Chorus Pad | Pad | An A/B starting point: a sawtooth pad with the CHORUS set slow and deep but its MIX at 0. Store this as A, then in B turn only CHORUS MIX up to 60%: the loudness stays the same while the pad starts to move and widen; hold chords (v1.18.2). |
| 142 | Record Loop Dorian | Sequence | A D Dorian pluck line, one bar of 1/16 at 120 BPM that starts on load and loops every 2 s: press Record in the Standalone for four bars, then load the take as a Sample or Granular source and play it at any pitch (v1.18.2). |
| 143 | Record Loop Stack | Sequence | Stacked stages on a four-second A minor pentatonic line (1/8 at 120 BPM, it starts on load): a sawtooth with FM, a ring at RATIO 2, FOLD, a comb at 30%, Tape Slap, chorus, echo and hall; record one pass of the line and load the take as a Granular source for a cloud of it (v1.18.2). |
| 144 | Broken Chord Pad | Pad | ARP Up-Down over two octaves on a slow triangle pad: hold a triad such as C3 E3 G3 and listen for the chord rising and falling note by note, each one ringing under the next into the reverb; switch HOLD on to tap the keys and let go (v1.18.3). |
| 145 | One-Finger Min7 Arp | Keys | CHORD Minor 7 with ARP Up over two octaves: hold one key, such as A2, and listen for its minor seventh chord climbing in sixteenths; press another key and the same shape moves there (v1.18.3). |
| 146 | Sliding Acid Arp | Bass | ARP As played on a squelching sawtooth: hold C2, then G2, then D#2 and listen for your order, the accented steps opening the filter and the slide steps bending into the next note at GLIDE; turn CUTOFF and RES while it runs (v1.18.3). |
| 147 | Random Bell Arp | Sequence | FM bells, ARP Random over three octaves, with steps that play by chance and a ping-pong echo: hold a triad such as C4 E4 G4 and listen for a melody that keeps changing from its three notes (v1.18.3). |
| 148 | Falling Glass Arp | Keys | CUSTOM glass harmonics with ARP Down over four octaves: hold a triad high up, such as C3 E3 G3, and listen for the chord tumbling from the top; with one key it falls in octaves (v1.18.3). |
| 149 | Rolling Octave Bass | Bass | ARP Down-Up on a rounded square bass with ties: hold one low key, such as E2, for a driving pulse, or add its fifth and octave and listen for the line rolling down and back up (v1.18.3). |
| 150 | Four-Octave Climber | Lead | A square lead with ARP Up over four octaves: hold one key, such as C2, and listen for it climbing octave by octave with a slide into every top note; hold a triad for a long run, and turn the mod wheel for vibrato (v1.18.3). |
| 151 | Fold Ladder | Lead | A sine whose step velocity folds it harder (FOLD VEL), ARP Down over two octaves: hold a triad and watch the SCOPE redraw a different wave on each step, plain on the soft ones and rippled on the accents (v1.18.3). |
| 152 | Tuned Tick Arp | Percussion | Short pitched knocks, noise and a falling sine into a comb tuned to each note, ARP Random over two octaves: hold a triad such as C3 E3 G3 and listen for a shuffled hand-drum pattern that keeps to the chord (v1.18.3). |
| 153 | Arp Cathedral | Pad | Limits: CHORD Add 9, ARP Up-Down over three octaves, CUSTOM harmonics, CHOP, FOLD, RING, a comb, LFO, chorus, a synced ping-pong echo and a huge reverb: hold one key and listen for a whole moving choir from one finger (v1.18.3). |
| 154 | Grain Arp Storm | FX | Limits: the grain cloud arpeggiated Down-Up over three octaves, with chance steps, SIZE and PAN SPREAD, a comb, LFO FEEDBACK, Metallic Klang, echo and reverb: hold a triad and listen for a storm that still follows your chord (v1.18.3). |
| 155 | Arp Feedback Engine | Sequence | Limits: ARP As played over two octaves through FM, FOLD, all three feedback routes, a pitch drop, velocity routes, Sub Octave, an LFO and a synced echo, with ties, slides and chance: hold keys one at a time, C2 G2 D#2, and listen for the engine changing on every step (v1.18.3). |
| 156 | Beater Kick | Percussion | A sine that drops two octaves, with a flick of noise through a filter that shuts in 30 ms: an acoustic kick, beater click first and drum after; play C1 to C2, harder for more click (v1.18.3). |
| 157 | Tuned Snare | Percussion | A tuned drum and its wires: a band-pass starts on a triangle's falling note and opens onto the noise, so the drum speaks first and the rattle outlasts it; play C3 to C4 to tune it (v1.18.3). |
| 158 | Marching Ridges | Pad | A triangle through RING at RATIO 2.01, just off a whole number, so each cycle differs a little from the last: in the Standalone's visualizer the ridges drift diagonally, and at RATIO 2.00 they stand still; hold C2 (v1.18.4). |
| 159 | Mountain Range | Sequence | A sine whose velocity sets both its level and its folds (FOLD VEL), one slow note per step: in the Standalone's visualizer each note rises as its own mountain, taller and with more peaks on the accents (v1.18.4). |

The numbers are the DAW's program numbers. Presets 16 to 23 are new in v1.12.0, 24 to 35 in v1.13.0, 36 to 40 in v1.14.0 and 41 to 45 in v1.15.0, 46 to 48 in v1.15.1, 49 and 50 in v1.16.1, 51 to 53 in v1.16.2, 54 to 58 in v1.16.5, 59 to 99 in v1.17.0, 100 and 101 in v1.17.3 and 102 and 103 in v1.18.0 and 104 to 123 in v1.18.2 and 124 to 143 in v1.18.2, 144 to 157 in v1.18.3, and 158 and 159 in v1.18.4; each release adds its presets after the others, so the earlier ones keep their numbers.

Programs above 127 (the limits presets, the v1.18.2 SLOW, A/B and Record presets, the v1.18.3 arpeggiator and drum presets and the v1.18.4 visualizer presets, 128 to 159) cannot be reached by MIDI Program Change, which carries only 0 to 127, and NeonSynth ignores bank select (CC 0 and 32). Choose them from the host's program list or the preset menu.

### The limits presets, seen

Presets 124 to 135 push NeonSynth as far as it goes: each one stacks as many stages as it can and still plays as music. Figure 24 shows each of them as a **spectrogram**, a picture of the sound over time. Time runs left to right in seconds; pitch runs bottom to top, from 40 Hz to 8 kHz on a log scale, so each octave takes the same height; and the darker a point, the louder that frequency is at that moment. A steady note is a stack of horizontal lines, its harmonics, evenly spaced on a linear scale and closer together towards the top on this one. A hit is a vertical stroke, and noise is a grey fog with no lines in it. Each panel is played the way its row in the table above says, and is scaled to its own loudest moment, so the panels show shape, not level.

![Twelve spectrograms in four rows of three, one per limits preset, programs 124 to 135, time in seconds across and frequency from 40 Hz to 8 kHz up, darker meaning louder. Each has one amber label with an arrow. 124 Event Horizon: a dense stack of horizontal lines that changes at the second chord, labelled second chord, key pressed. 125 Tuned Cloud Cathedral: grey fog with horizontal lines through it, labelled comb lines: pitch out of the cloud. 126 Probability Acid Storm: rows of short vertical strokes of different heights, labelled accent: the fold opens. 127 Inharmonic Bell Garden: stacks of lines unevenly spaced, labelled partials off the harmonic ladder. 128 Chaos Fold Lead: dark fog with a stepped melody line through it, labelled the melody under the chaos. 129 Clangor Choir: a band of lines that rearranges at each new chord, labelled new key, new sidebands. 130 Comb Nebula: lines that curve up from low to their pitch over a few seconds, twice, labelled the comb rises into tune. 131 Tectonic Sub: blocks of strokes, the tall ones on the hard notes, labelled hard note: more harmonics. 132 Harmonic Minor Machine: four chord blocks repeating, labelled E major: its G sharp, 208 Hz. 133 Pressure Beast: two notes whose upper lines wobble more and reach higher while the key is pressed, labelled pressure: vibrato. 134 Carved Fourier Pulse: a regular grid of short marks, labelled CHOP and the steps: a grid. 135 Total Signal Path: three chords, the loud middle one reaching highest, labelled hard note, pressed.](images/fig24-limits-spectrograms.png)

Figure 24. The twelve limits presets as spectrograms (v1.18.2). *Plot derived from rendered audio.* Each panel: the preset's program number and name, one phrase played through the VST3 at 48 kHz, and an amber label on the thing to look for. Made by `docs/figures/limits_spectrograms.py`.

What to look for, panel by panel:

- **124 Event Horizon.** Four notes of a Major 7 chord give a dense, even stack of lines. At 8 s the second chord, on A, starts lower and the stack moves down with it; that key is pressed, so AT CUTOFF and AT VIBRATO act on it.
- **125 Tuned Cloud Cathedral.** The grain cloud alone would be fog. The comb (→ DELAY 85%, TUNE 1) draws sharp lines through it at the chord's pitches: it pulls notes out of noise.
- **126 Probability Acid Storm.** Each step is a short stroke. The accented steps reach higher, because velocity drives the fold (FOLD VEL) and the filter (FILTER VEL); the gaps move because some steps play by chance.
- **127 Inharmonic Bell Garden.** The harmonics of a note are evenly spaced; here the ring at RATIO 2.76 adds partials between them, so the stacks are uneven: the ear hears a bell, not a string.
- **128 Chaos Fold Lead.** Feedback redrawn seven times a second fills the picture with fog, but the melody still runs through it as a stepped dark line: chaos on top, a playable line underneath.
- **129 Clangor Choir.** The ring's fixed 97 Hz is added to and taken from every note, so each new chord (C, F♯, A, D) rearranges the band of lines instead of moving it up or down.
- **130 Comb Nebula.** The PITCH envelope starts every string two octaves low; the lines curve up into tune over three seconds, once per note.
- **131 Tectonic Sub.** Soft notes stay low; the hard ones (velocity 120 and 127) are tall strokes, because velocity raises both the fold and the FM.
- **132 Harmonic Minor Machine.** Four chord blocks repeat. In the fourth, E major, the line at 208 Hz is G♯, the raised seventh of A harmonic minor.
- **133 Pressure Beast.** While the key is pressed the upper lines wobble (AT VIBRATO) and reach higher (AT CUTOFF), then settle when the pressure is let go.
- **134 Carved Fourier Pulse.** CHOP cuts each cycle and the sequencer cuts each step, so the sound becomes a regular grid of short marks.
- **135 Total Signal Path.** The soft first chord stays low; the second, played hard and then pressed, reaches the top of the picture; the third falls back.

### The grain presets: a recording inside each

*(advanced)*

New in v1.18.4. Seven presets show what granular synthesis can do that plain sample playback cannot. Each is a `.neonpreset` file with its own recording inside, so there is no sample to load. They are not in the factory bank, whose sample-based presets all use the built-in pad, and so they have no program number.

**To load one,** download it from the [presets folder](https://github.com/kv244/NeonSynth/tree/master/demos/samples/grains/presets) in the repository, click the preset name in the preset bar and choose **Load a preset file...**. To keep them in the menu, under **USER**, copy the files into **Documents/NeonSynth/Presets**.

| Preset | Category | Play | What you hear | Then try |
|---|---|---|---|---|
| Talking Machine Slow | FX | C3, held about 9 s | A synthetic voice says "neon synth" five times slower than it was made, at the same pitch. SCAN is +0.20×, so the head creeps through the word. | Turn SCAN to +1.00× for normal speed, or below 0 to go through the word from its end. |
| Talking Machine Choir | Pad | C3, D♯3, G3 and C4 together | The head stands still inside the "o" (POS 30%, SCAN 0), and one vowel becomes a held choir. | Turn POS: about 15% is the "ee", about 65% the "i" of "synth". |
| Drum Bar One Tempo | Percussion | C4, E4 and G4 together | One bar of drums at three pitches, all in one tempo, 120 BPM. | SCAN +0.67× plays it at 80 BPM with the pitches unmoved. Raise SIZE and the hits smear. |
| Rising Notes Cloud | Pad | C4, held | One note out of a tune of eight, held still. | Raise **SPRAY** slowly to 100%: the grains come from the whole tune, and it becomes a chord of its own notes. |
| Struck Bell Held | Keys | C4, or any key | The instant a bell is struck, held for as long as the key. | Turn POS up: the bell is further into its ring, and darker. |
| Struck Bell Backwards | FX | C4, held about 4.5 s | The bell's ring climbs back to the strike (POS 90%, SCAN −1.00×), though each grain still plays forwards. It starts quietly and grows. | Let go at the strike; held longer, the head wraps round to the end of the ring and climbs again. |
| Harmonic Ladder | Lead | A tune around C3 | A tone with about eight harmonics, the same on every key. | Turn **POS**: it is a tone control that counts harmonics, from 1 at the bottom to 32, a sawtooth, at the top. |

**To hear the difference,** change Source from **Granular** to **Sample** and play the same keys: the recording then speeds up and slows down with the pitch, and the drum chord falls apart into three tempos. ROOT is already set for each recording.

Each file is an ordinary preset, so you can change it and **SAVE** it under a name of your own; the recording is saved with it. Played on the keys in the table, they peak between about −16 and −9 dBFS, below the point where the output soft clipper starts to act. The settings, one by one, are in the recipe [Five things only grains can do](#five-things-only-grains-can-do), and how the cloud works is in [Granular synthesis](#granular-synthesis).

## Saving, automation, and MIDI

### Save the sound and pattern

In a DAW, save your project or use the host's plugin-state/preset facilities to retain NeonSynth's settings. Its saved state includes the parameters (the LFO, BEND, VIBRATO, Voices, HOLD, GLIDE, LEGATO, LENGTH, KEY, SCALE, the AT routes, CHORD, ARP and ARP OCT among them), the MIDI learn mapping, the 16-step pattern with its ties and slides, CHOP's pattern, the selected Scope/Spectrum view, the preset it came from, and sample information; individual step values are saved state rather than separate automatable host parameters.

To keep a sound for use in other projects, save it as a preset with **SAVE** in the preset bar (see [Presets](#presets)). Verify a saved project by closing and reopening it before relying on it for an important session.

### Keep sample-based sessions portable

Custom samples are stored inside the plugin state as prepared mono 24-bit FLAC when the encoded payload is no larger than 10 MiB. Larger samples, or samples whose embedded encoding is unavailable, depend on their saved file path instead.

On restoration, NeonSynth tries the embedded audio first, then the saved path; if neither can be loaded, it uses the built-in pad and retains the missing-file reference. Hearing a pad instead of your recording can therefore indicate a missing sample rather than a lost pattern or envelope setting.

For dependable archiving, keep original samples with the DAW project even when embedding appears to work. For a missing recording, load the intended file again, retrigger notes, and resave the session.

### Record what you play (Standalone)

*(regular)*

The Standalone can record what it plays to a WAV file, with the sound as a preset beside it. The plug-in has no recorder: in a DAW, record the track as usual. The recorder takes the final output, after GAIN, the soft clipper and the A/B level match, so the file is what you hear.

1. Click **?** and choose **Record what you play...**. A strip over the logo, at the top left, shows **REC** and "play to start": NeonSynth is armed. The recorder reserves its 1:00 of memory now, so nothing is slowed later.
2. Play. The take begins at the first note the synth plays (keys, MIDI in, the sequencer, a chord, a held key) or at the sequencer's start, whichever comes first, so there is no silence at the start. The strip counts down "m:ss left" of the 1:00 limit.
3. Click **STOP** in the strip, or choose **Stop recording** in the **?** menu, which has taken the place of the Record entry. The recording does not stop at once: the **release tail** is kept, so the last notes die away, until the sound has stayed under -80 dBFS for 0.1 seconds, or the 1:00 limit is reached. Stop again ("Stop now (cut the tail)") cuts the tail. At 1:00 the take ends by itself.
4. The **SAVE THE TAKE** dialog opens, with the take's length. **NAME** starts as "NeonSynth 2026-12-20 14-05-31" (the date and time of the first note) and takes any name that a file can have; a name already in the folder saves as the name followed by 2, and the dialog says so. **FOLDER** is Documents/NeonSynth/Recordings (created on the first take); **CHANGE...** picks another, which is remembered. **Save the preset too** is ticked by default. **DISCARD** throws the take away; **SAVE** (or Return) writes it. Esc and a click outside the dialog do nothing, so a take cannot be lost by a slip.
5. The file is a 24-bit stereo WAV at the session's sample rate, and, with the tick, the preset with the same name and the `.neonpreset` extension beside it, holding the sound as it was **when the take ended**. The strip then shows SAVED, with **SHOW**, which reveals the WAV in its folder, for a few seconds. If the file cannot be written (a full disk), the strip says NOT SAVED and the reason.

**Show the recordings folder** in the **?** menu opens the folder. A take can be loaded back as a sample (see [Record a pattern, freeze it into a pad](#record-a-pattern-freeze-it-into-a-pad)); a sample longer than 60 seconds is cut, and a take never exceeds that. The recording does not change the sound, and nothing about it is saved in a session: only the folder you chose is remembered, in the Standalone's settings. Two factory presets are made to record: **Record Loop Dorian** (142) and **Record Loop Stack** (143).

### The visualizer (Standalone)

*(unusual)*

![A dark window filled by a landscape of thin wavy lines seen in perspective. The newest line, in front, is thick and bright teal with a soft glow, and the older lines behind it fade through blue to violet and magenta. Small teal and amber star-shaped glints sit on the lines.](images/fig25-visualizer.png)

Figure 25. The visualizer filling a screen. *Actual application capture* of the Standalone at 1920 × 1080, shown smaller.

The visualizer is a second window that draws the wave as a landscape in three dimensions, made to be dragged to a second screen or a projector. Only the Standalone has it. The plug-in in a DAW does not.

**To open it,** click **?** and choose **Open the visualizer**. It is an ordinary window that you can move and resize.

**How to read the picture:**

- **Left to right** is one cycle of the wave.
- **Front to back** is time. There are 48 lines, one every 1/30 of a second, so the picture holds the last 1.6 seconds. The newest line is the bright one in front, and each line moves back as newer ones arrive.
- **Height** is the wave. A steady sound makes long, straight ridges. A filter sweep changes the shape of the ground as it travels back.
- **The glints and the dust are decoration.** Glints light up near the crests, dust rises from the front line, and each new note throws up a burst of dust. They carry no measurement. The camera also sways slowly from side to side.

**What it shows** depends on the source:

- **Oscillator and Random:** the cycle of the lowest sounding voice, the same one as the SHAPE strip's [HEARD line](#the-shape-strip). CHARACTER, the LFO's tremolo, the effects and GAIN are not in it, and when no voice sounds the lines go flat.
- **Sample and Granular:** one period of the output, taken at the pitch of the lowest note. This is the finished sound, effects included. With no note sounding, it shows a fixed 21 ms of the output instead.

**It is not a measuring instrument.** The height follows the loudest recent cycle, so quiet notes stay lower than loud ones, but a quiet patch still fills the picture. (A very quiet sound, below about 5% of full scale, stays small.) Very fine detail is rounded off, and a wave that keeps jumping is followed more slowly, so that the picture does not flicker. To judge a wave, use the [SHAPE strip](#the-shape-strip), the [SCOPE](#scope-spectrum-voices-and-meters) and [SLOW](#slow-the-scope-in-slow-motion).

**On a second screen or a projector:**

1. Drag the window to that screen.
2. Press **F11** or double-click the picture. It fills the screen.
3. Press **Esc** or **F11**, or double-click, to get the window back.

While the picture fills the screen you can click another program, such as your slides, and the picture stays where it is unless that program's window covers it. The keys work when the visualizer has the keyboard, so click the picture first if Esc does nothing. The mouse pointer hides after 2 seconds without moving, and NeonSynth holds off the screen saver until you leave full screen.

The window's place and size are kept in Documents/NeonSynth/Visualizer.txt. If the screen it was on is gone, it comes back on the main screen. It closes when you close the synth.

The visualizer only looks. It does not change the sound, and nothing about it is saved in a session or a preset.

The picture is drawn with OpenGL 3.2. If OpenGL does not start, NeonSynth draws it in software instead, at no more than 720 lines, stretched to the window. If the computer cannot keep up, it draws less dust, then none, then no glints. The lines always stay.

> **A note on flashing.** The picture was measured against the general flash limit of WCAG 2.3.1, a web accessibility guideline: no more than three flashes a second over more than 25% of any third-by-third window of the picture. All 160 factory presets were played at 7.5 notes a second, and the worst reached 20.6%. This is a measurement of one guideline, not a medical guarantee. If you have photosensitive epilepsy, be careful with any moving picture, this one included. Before you project it, warn your audience.

For the programmer, Volume 2 explains how the window is drawn (§20.11 of [The DSP Behind NeonSynth](theory/DSP-Behind-NeonSynth.md)), and the comments in [`src/gui/VisualizerWindow.h`](https://github.com/kv244/NeonSynth/blob/master/src/gui/VisualizerWindow.h) and [`src/gui/VisualizerFeed.h`](https://github.com/kv244/NeonSynth/blob/master/src/gui/VisualizerFeed.h) say why it behaves this way.

### Automate controls

*(regular)*

Use the DAW's automation facilities for the exposed parameters, including source, waveform, envelope, the filter's controls and its envelope, the LFO and its three depths, BEND, VIBRATO, Voices, HOLD, GLIDE, LEGATO, output controls, sample settings, granular settings, the five sculpting knobs, and the sequencer's timing/mode controls, LENGTH, KEY and SCALE, the three AT routes, CHORD, ARP and ARP OCT. The Scope/Spectrum choice, the preset, individual sequencer steps with their ties and slides, and CHOP's steps are not independent automation parameters.

Automation follows each control's playback semantics: a source or Sample-loop change takes effect at a subsequent note, while granular changes shape newly generated grains. Do not expect every automated change to rewrite audio already sounding.

### MIDI learn: map a knob to a control

*(regular)*

Since v1.16.2 you can tell NeonSynth which knob or fader on your controller moves which control, without the DAW. **Right-click any control** (a knob, a slider, a switch or a menu) for a small menu:

| Choice | Result |
|---|---|
| LEARN | Arms the control. Move a knob or fader on your controller: the first controller that sends a message is mapped to it. |
| FORGET | Removes this control's mapping. |
| Load MiniLab 3 map | Maps the Arturia MiniLab 3's knobs and faders in one step (see below). |
| Forget all | Removes every mapping. |

A control that has a mapping shows a small **CC** tag with its controller number. An armed control is drawn with a dashed outline and a "?", and the header line says that NeonSynth is waiting for a controller. Press **Esc**, or wait 10 seconds, to cancel.

**Knobs that send absolute or relative values.** Most knobs send a position from 0 to 127 (absolute), and the control follows it. Some encoders turn endlessly and send only how far they were turned (relative), around 64 for "up one" and "down one", or 1 and 127. NeonSynth tells them apart while you learn: the first message after learning moves nothing, and if the next message has the same value, the controller is taken to be relative. Both kinds work. A knob that moves a control as host automation would, so the DAW can record it, and the control follows your hand.

**What is saved.** The mapping is saved with the session: the project in a DAW, the Standalone's own session. Loading a preset keeps it, because a preset is a sound and your controller is not part of the sound. The last mapping you make also becomes the starting mapping of a new instance, kept in the file **Documents/NeonSynth/MIDI learn.txt**, so a new instance responds to your controller at once.

**Never learnt.** Some controllers keep their usual meaning and cannot be mapped: CC 0 and 32 (bank select), CC 1 and 33 (the mod wheel), CC 64 to 69 (the pedals; CC 68 is also how the sequencer marks a slide) and CC 120 to 127 (the channel mode messages, such as Reset All Controllers).

**The MiniLab 3 map.** **Load MiniLab 3 map** assumes the controller sends Arturia's factory controller numbers:

| Control on the MiniLab 3 | CC | Moves |
|---|---|---|
| Faders 1 to 4 | 82, 83, 85, 17 | ATTACK, DECAY, SUSTAIN, RELEASE |
| Knobs 1 to 8 | 74, 71, 76, 77, 93, 18, 19, 16 | CUTOFF, RESONANCE, the filter's ENV, the filter's DRIVE, LFO RATE, LFO → CUTOFF, GLIDE, WIDTH |

If your unit was set up differently in Arturia's MIDI Control Center, use LEARN on each control instead.

### MIDI scope and limitations

NeonSynth responds to MIDI note pitch and velocity, with up to 16 simultaneous voices (or fewer, set with the voice lights) and voice stealing when that pool is occupied. Incoming keyboard channels are consolidated internally so keyboard notes and sequencer notes do not cut each other off solely because they share a pitch.

It also responds to pitch bend, the modulation wheel (controller 1, with controller 33 for 14-bit wheels) and Reset All Controllers (controller 121), on any channel; see [Pitch bend and mod wheel](#pitch-bend-and-mod-wheel). The sustain pedal (controller 64) holds keyboard notes, as HOLD does. Channel pressure and polyphonic aftertouch move the three AT routes (see [Aftertouch: press a held key](#aftertouch-press-a-held-key)). Other controllers are ignored unless you have mapped them with [MIDI learn](#midi-learn-map-a-knob-to-a-control). The sequencer's notes travel inside the plugin on MIDI channel 16, and a slide is marked there with controller 68 (Legato Footswitch): 127, the new note-on, the old note-off, then 0, all at one sample. That is internal to the sequencer; keyboard input is moved to channel 1, so a controller 68 from your keyboard or the DAW does not make slides.

The DAW can also choose a factory preset through its program list (see [Presets in a DAW](#presets-in-a-daw)). NeonSynth has no external MIDI output. This includes the arpeggiator's notes, so a DAW cannot record them. To move a control from a controller, use MIDI learn (above), or map the controller's knobs in the DAW, through its automation. MPE is not in this version: an MPE controller is played as an ordinary keyboard.

## Sound-design starting points

These are suggested settings to make by hand, so you can hear what each control adds. The factory presets now include these recipes, some with a v1.11.0 control added (see [The factory bank](#the-factory-bank)): Rounded Bass, Sampled Pad, Frozen Cloud, Drifting Cloud, Random Pluck, Chopped Lead and Wind Sweep. A preset's level and details can differ a little from the recipe here: Rounded Bass adds two slides and GLIDE, Chopped Lead plays mono with LEGATO and GLIDE, and Wind Sweep opens further, with more resonance, than the gusting wind below. Each recipe was rendered with GAIN at 0 dB (the first six through v1.6.0, the wind through v1.9.0): all of them peak between about −20 and −10 dBFS, below the point where the output soft clipper starts to act, so leave GAIN at 0 dB, keep your monitors modest, and adjust each sound to the recording, notes, and mix you are using. The five recipes added in v1.16.5, from [Frozen choir](#frozen-choir) to [Breathing feedback](#breathing-feedback), are the settings of the five new factory presets (programs 54 to 58) written out for you to set by hand; it is those presets that the project's preset test renders, below −6 dBFS and ending in silence, and the hand-set versions here were not rendered separately. Each uses a feature that is new in that release. The three recipes added in v1.17.0, [One finger, many harmonies: CHORD](#one-finger-many-harmonies-chord), [Chords over a pulse](#chords-over-a-pulse) and [A chord you press into](#a-chord-you-press-into), are the settings of the factory presets Major Key Progression (program 61), Harmonic Minor Pulse (62) and Pressure Chord Swell (63), written out for you to set by hand; the hand-set versions here were not rendered separately. The four recipes added in v1.17.0 for the LFO's shapes and the PITCH envelope, [A gate from a square wave](#a-gate-from-a-square-wave), [A filter that ramps and snaps](#a-filter-that-ramps-and-snaps), [Sample and hold](#sample-and-hold) and [A pitch that rises into the note](#a-pitch-that-rises-into-the-note), are the settings of the factory presets Square Trance Gate (program 66), Saw Ramp Wah (67), Sample-and-Hold Burble (69) and Rising Chirp (74), written out for you to set by hand; the hand-set versions here were not rendered separately. The three recipes added in v1.17.0 for the sequencer, [A shuffle from SWING](#a-shuffle-from-swing), [A sequence on its own clock](#a-sequence-on-its-own-clock) and [Play the riff from any key](#play-the-riff-from-any-key), are the settings of the factory presets Swung Blues Bass (program 77), Locrian Clock (81) and Latched Transpose (83), written out for you to set by hand; the hand-set versions here were not rendered separately. The four recipes added in v1.17.0 for the sample's loop modes, the Notch filter, the echo's own clock and velocity on FEEDBACK, [A loop that lets go](#a-loop-that-lets-go), [A hole in the spectrum](#a-hole-in-the-spectrum), [Slapback: an echo on its own clock](#slapback-an-echo-on-its-own-clock) and [Play harder, growl more](#play-harder-growl-more), are the settings of the factory presets Pad Release Tail (program 85), Notch Sweep (86), Tape Slap Keys (87) and Velocity Growl (91), written out for you to set by hand; the hand-set versions here were not rendered separately. The last recipe, [Sequenced chord progression](#sequenced-chord-progression), uses CHORD STEPS (v1.17.0) and is the factory preset Sequenced Chord Progression (program 99). The three arpeggiator recipes added in v1.18.3, [Broken-chord pad](#broken-chord-pad), [One-finger chord arp](#one-finger-chord-arp) and [Acid arp from slides](#acid-arp-from-slides), were rendered through the plugin with exactly the settings given: each peaks between about −15 and −12 dBFS and falls silent when its keys are released (HOLD off). [A snare with a tuned drum](#a-snare-with-a-tuned-drum), also new in v1.18.3, is the factory preset Tuned Snare (program 157) written out for you to set by hand. [A landscape for the big screen](#a-landscape-for-the-big-screen), for the v1.18.4 visualizer, is the factory preset Resonant Saw Sweep (program 100) written out for you to set by hand; the hand-set version here was not rendered separately. [Ridges that drift](#ridges-that-drift) and [A mountain for every note](#a-mountain-for-every-note), also for the visualizer, are the factory presets Marching Ridges (program 158) and Mountain Range (159) written out in the same way. The recipe [Five things only grains can do](#five-things-only-grains-can-do) was added in v1.18.4.

### Rounded sequencer bass

- **Source:** Oscillator; Waveform: Sawtooth.
- **Envelope:** ATTACK 5 ms, DECAY 180 ms, SUSTAIN 35%, RELEASE 100 ms.
- **Filter:** On; Cutoff approximately 700 Hz.
- **Output:** WIDTH 0%.
- **Sequencer:** Layer, 1/16, GATE 40%; start with the default pattern.

Try raising Cutoff gradually while the pattern runs, then compare Square with Sawtooth. For a softer phrase, increase Release slightly before increasing Gate.

### Slow sampled pad

- **Source:** Sample; press PAD and set ROOT to C4.
- **Loop:** Loop; START 0%, L.START approximately 25%, L.END approximately 75%, XFADE 20 ms.
- **Envelope:** ATTACK 800 ms, DECAY 600 ms, SUSTAIN 75%, RELEASE 2 s.
- **Filter:** On; Cutoff approximately 3 kHz.
- **Output:** WIDTH 70%; RUN off.

Play a chord and hold it long enough to hear the sustain region, then release it. Retrigger the notes after changing the loop boundaries.

### Frozen granular texture

- **Source:** Granular; begin with PAD or a short textured recording.
- **Cloud:** POS 50%, SCAN 0, SIZE 150 ms, DENS 35/s, SPRAY 10%, JITTER 5 cents.
- **Envelope:** ATTACK 500 ms, DECAY 300 ms, SUSTAIN 80%, RELEASE 2 s.
- **Filter:** On; Cutoff approximately 4 kHz.

Hold a note and move POS slowly to explore the recording. Keep SCAN at zero initially so you can hear position changes without automatic movement. A single held note is the quietest of these recipes, about 8 dB below the others; play a chord or raise GAIN if you need more level.

### Moving granular atmosphere

- **Source:** Granular; load a recording with contrasting sections.
- **Cloud:** POS 20%, SCAN +0.20×, SIZE 100 ms, DENS 45/s, SPRAY 25%, JITTER 12 cents.
- **Envelope:** ATTACK 300 ms, DECAY 500 ms, SUSTAIN 70%, RELEASE 1.5 s.
- **Output:** WIDTH approximately 60%; RUN off.

Try a negative SCAN value to move selection backwards through the recording, then reduce DENS for a more fragmented texture. Reduce the number of held notes if the processing load becomes excessive.

### Five things only grains can do

Load each file from [demos/samples/grains](https://github.com/kv244/NeonSynth/tree/master/demos/samples/grains) and set its ROOT. First play it with Source **Sample** (One-shot; Loop for the drums), then switch to **Granular** with the settings below. All five share ATTACK 20 ms, SUSTAIN 100%, RELEASE 250 ms, the filter off, JITTER 0 cents and PAN SPREAD 40%.

- **talking-machine-C3** (1.9 s, a synthetic voice saying "neon synth" on one note; ROOT C3). To make it slower without making it lower, set POS 0%, SCAN +0.20×, SIZE 70 ms, DENS 70/s and SPRAY 1%: it speaks five times slower at the same pitch, whereas with Sample an octave down is also half the speed. To stop on a vowel, set SCAN 0, POS 30%, SIZE 90 ms, DENS 60/s, SPRAY 3% and ATTACK 200 ms, then hold C3, D#3, G3 and C4: the "o" becomes a choir.
- **drum-bar-120-C4** (one bar, 2 s, at 120 BPM; ROOT C4). Hold C4, E4 and G4. With Sample (Loop) you hear three tempos that drift apart. With Granular at POS 0%, SCAN +1.00×, SIZE 35 ms, DENS 120/s and SPRAY 0% you hear three pitches and one tempo, and SCAN +0.67× plays it at 80 BPM without changing the pitch. With SCAN SYNC on and SCAN at +0.55× (1 bar) it follows the DAW's tempo, whatever that is. Short grains keep the hits sharp; a longer SIZE smears them.
- **rising-notes-C4** (the eight notes C D E G A C D E, half a second each; ROOT C4). Hold C4. At POS 44%, SCAN 0, SIZE 220 ms, DENS 45/s and SPRAY 2% you hear one note of the tune held. Raise SPRAY slowly to 100%: grains now come from the whole tune, and it becomes a chord of its own notes.
- **struck-bell-C4** (5 s; ROOT C4). At POS 1%, SCAN 0, SIZE 60 ms, DENS 90/s and SPRAY 1% the instant of the strike is held for as long as the key. Then set POS 90%, SCAN −1.00×, SIZE 80 ms and DENS 60/s: the ring climbs back to the strike in about four and a half seconds, although each grain still plays forwards.
- **harmonic-ladder-C3** (8 s, a tone that gains one harmonic every quarter of a second, from 1 to 32, each at level 1/k, so that it ends as a sawtooth; ROOT C3). Set SCAN 0, SIZE 90 ms, DENS 60/s and SPRAY 1%, play a tune and turn POS: it is a tone control that counts harmonics, and it counts the same on every key. With Sample, every key climbs at its own speed. The file is the Fourier series of a sawtooth, the same sum you build in [CUSTOM](#custom-and-the-harmonics-view).

**Or load them as presets.** Seven preset files hold these recordings with the settings already made: see [The grain presets: a recording inside each](#the-grain-presets-a-recording-inside-each).

The demo script [granular_demo.py](https://github.com/kv244/NeonSynth/blob/master/docs/demo/granular_demo.py) renders these settings, automating the SPRAY and POS moves and setting the parts to equal loudness; the SCAN SYNC variant was not rendered.

### Evolving random pluck

- **Source:** Random.
- **Envelope:** ATTACK 3 ms, DECAY 250 ms, SUSTAIN 0%, RELEASE 120 ms.
- **Filter:** On; Cutoff approximately 2.5 kHz.
- **Sequencer:** 1/8 or 1/16; GATE 35%; a few velocity accents.

Let the pattern repeat before deciding how much variation you want. Try opening the filter for more of the waveform's changing character.

### Chopped, folded lead

- **Source:** Oscillator; Waveform: Sawtooth.
- **Shape:** OVERTONE 100%, COMB 2, the default pattern (every second step chopped); NOISE 5%; DRIVE 3, FOLD 50%.
- **Envelope:** ATTACK 5 ms, DECAY 300 ms, SUSTAIN 60%, RELEASE 200 ms.
- **Filter:** On; Cutoff approximately 6 kHz.
- **Output:** WIDTH 30%.

Play a single-note melody around C4. Click steps open or closed in the SHAPE strip while you play to hear the colour change, then try OVERTONE 200% for a harder, ring-modulated edge.

### Gusting wind

- **Source:** Oscillator (any waveform); Shape: NOISE 100%.
- **Envelope:** ATTACK 2.5 s, SUSTAIN 100%, RELEASE 3 s.
- **Filter:** On; Band-pass; CUTOFF 400 Hz; RES 40%; ENV +1.5 octaves; VEL 1 octave. Filter envelope (FILTER tab): ATTACK 3 s, DECAY 4 s, SUSTAIN 30%, RELEASE 3 s.
- **Modulation:** LFO Random at 0.2 Hz, CUTOFF +1 octave.
- **Output:** WIDTH 80%.

Hold one low note for several seconds: the wind rises into a whistle as the filter envelope opens, then settles while the Random LFO pushes it in gusts. Play harder for a stronger blow. A second held note adds a second gust and about 3 dB, so lower GAIN a little if you play two. Rendered through v1.9.0 with one note held for 8 seconds, it peaks at about −12 dBFS and releases to silence.

### Frozen choir

- **Source:** Granular; PAD.
- **Cloud:** POS 35%, SCAN +0.15×, SIZE 180 ms, DENS 40/s, SPRAY 12%, JITTER 6 cents.
- **GRAIN page:** SIZE SPREAD 50%, PAN SPREAD 85%, FREEZE on.
- **Envelope:** ATTACK 1.2 s, DECAY 500 ms, SUSTAIN 85%, RELEASE 3 s.
- **Filter:** On; Cutoff approximately 5 kHz.
- **FX:** REVERB SIZE 70%, MIX 30%.
- **Output:** WIDTH 80%.

Hold a chord for several seconds: with FREEZE on the head stays on one vowel of the pad, and the grains, no two the same length, are scattered across the stereo field. Turn POS to scrub to another vowel while you hold. Turn PAN SPREAD to 0 and back to hear the choir close into the middle and open again; switch FREEZE off to let the head drift at SCAN's speed.

### Cloud that follows the bar

- **Source:** Granular; PAD.
- **Cloud:** POS 0%, SCAN +0.33× with SCAN SYNC on (the SCAN readout shows "2 bars >"), SIZE 60 ms, DENS 60/s, SPRAY 5%, JITTER 4 cents.
- **GRAIN page:** SIZE SPREAD 30%, PAN SPREAD 50%.
- **Envelope:** ATTACK 300 ms, DECAY 400 ms, SUSTAIN 80%, RELEASE 1.5 s.
- **FX:** ECHO with SYNC on at 1/8, FEEDBACK 30%, MIX 15%.
- **Output:** WIDTH 60%.

Start the host's transport and hold a chord for a few bars: the head crosses the pad once in two bars and goes back to the start on the bar line, so the cloud's swell repeats with the music. Try SCAN +0.7× (the readout says "1/2 >"), a faster sweep, and −0.33× to run it backwards. With the transport stopped the sweep runs at the DAW's tempo (in the Standalone at the sequencer's TEMPO) and does not restart on a bar line.

### Generative bells

- **Source:** Oscillator; Sine. **RING:** RATIO 3.5, MIX 15%.
- **Envelope:** ATTACK 2 ms, DECAY 1.2 s, SUSTAIN 0%, RELEASE 1.5 s.
- **Filter:** On; Cutoff approximately 6 kHz.
- **Sequencer:** 1/8, GATE 30%, SCALE Major pentatonic. Steps 1 to 16: C5, E5, G5, off, A5, G5, E5, D5, C5, D5, E5, off, G4, A4, C5, off. Alt-drag the chances of steps 2, 8 and 14 to 50%, of steps 3 and 11 to 70%, of steps 6 and 10 to 40%, and of steps 7 and 15 to 60%; leave the others at 100%. Choose SCALE before you set the notes, because choosing a scale refills the steps.
- **FX:** ECHO with SYNC on at 1/8 dotted, FEEDBACK 40%, TONE 5 kHz, PING-PONG on, MIX 30%; REVERB MIX 20%.
- **Output:** WIDTH 70%; GAIN −8 dB.

Press RUN. The steps at 100% are the line's backbone and the others come and go, so the tune is recognisable but is never the same two cycles running. Stop and start from the same place (in a DAW, the same bar) and you hear the same sequence again. Raise the lower chances to 90% for a line that rarely changes, or lower them to 20% for a sparse one.

### Broken arpeggio

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 200 ms, SUSTAIN 40%, RELEASE 120 ms.
- **Filter:** On; Cutoff approximately 1.8 kHz, RES 30%, ENV +2 octaves, filter DECAY 250 ms.
- **Output:** WIDTH 20%. **GLIDE:** 50 ms.
- **Sequencer:** 1/16, GATE 50%. Steps 1 to 16: A3, C4, E4, E4, A4, G4, E4, C4, F3, A3, C4, C4, E4, D4, C4, A3. TIE on steps 3 and 11, SLD on steps 5 and 13. Alt-drag the chances of steps 2 and 10 to 75%, 4 and 12 to 60%, 6 and 14 to 70%, and 8 and 16 to 50%.

Press RUN. The arpeggio keeps its shape but loses steps at random. Step 3 is tied into step 4: when step 4 is skipped, the held note ends where step 4 would have begun instead of ringing on, so the gap sounds like a gap. Slides into a skipped step end the same way, and a slide into a step that is played still glides at GLIDE time.

### Breathing feedback

- **Source:** Oscillator; Sawtooth. **Shape:** FOLD 40%, DRIVE 2.5.
- **Envelope:** ATTACK 400 ms, DECAY 500 ms, SUSTAIN 80%, RELEASE 1.2 s.
- **Filter:** On; Cutoff approximately 3.5 kHz.
- **Feedback page:** → PITCH 40%, → FOLD 35%, LFO 80% (LFO FEEDBACK).
- **Modulation:** LFO Sine at 0.2 Hz; PITCH, CUTOFF and AMP depths at 0.
- **Output:** WIDTH 50%; GAIN −3 dB.

Hold one note for ten seconds or more. The two routes are scaled by 1 + the LFO × 0.8, so each swings between a fifth and 1.8 times the amount you set, once every five seconds, and the tone breathes from nearly clean to rough and back. Set LFO to 0 to hear the fixed tone the routes make on their own, to −80% to run the breathing the other way round, or raise RATE to 4 Hz for a growl that pulses.

### One finger, many harmonies: CHORD

- **Source:** the factory preset Major Key Progression (program 61), or any keys sound with the sequencer off.
- **Sequencer:** CHORD Diatonic; KEY C; SCALE Major. The preset already sets these.

Play C, A, F and G one at a time with one finger. You hear I, vi, IV and V (C, Am, F and G), each key sounding its own triad. Then set SCALE to Dorian and play the same four keys: the same fingers now give Cm, Adim, F and Gm, so one scale change recolours the whole progression. Then set SCALE to Off and CHORD to Major triad and play the keys again, then to Minor 7: each key plays a chord of that type on its own root, and the chords move in parallel, which is the sound of a chord button on an organ. (Leave SCALE on and a fixed type plays only the keys whose chord is wholly in the scale: in C Major, Major triad sounds on C, F and G and nothing else; see [CHORD](#chord-one-key-plays-a-chord).) With **STEPS** unlit, CHORD works from the keyboard only, in **Layer** mode or with the sequencer off, and if two keys are down the newest one wins; to have the sequencer play the progression, see [Sequenced chord progression](#sequenced-chord-progression).

The demo script in `docs/demo/chord_demo.py` renders exactly this comparison: `python docs/demo/chord_demo.py path/to/NeonSynth.vst3` writes a WAV file in that folder, with a cue list in a text file of the same name that gives the start of each pass (CHORD Off, Major triad, Minor 7, Diatonic in C major and Diatonic in C Dorian, the first three with SCALE Off), so you can read along while you listen.

### Chords over a pulse

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 2 ms, DECAY 300 ms, SUSTAIN 20%, RELEASE 200 ms.
- **Filter:** On; Cutoff approximately 900 Hz, RES 25%, ENV +2.5 octaves, filter DECAY 200 ms, filter SUSTAIN 0%.
- **FX:** REVERB SIZE 50%, MIX 15%.
- **Sequencer:** Layer, 1/16, GATE 35%, KEY A, SCALE Harmonic minor, CHORD Diatonic. Steps 1 to 16: A1, A1, A2, A1, A1, A1, E2, A1, F1, F1, F2, F1, E1, E1, G#1, B1.

Press RUN and play from A3 up. Diatonic chords in A harmonic minor are Am on A, Dm on D, E major on E and F on F. E is the one to listen for: the scale's raised G# makes it major, and that major chord pulls back to Am. The pulse keeps going underneath, so each chord lands against the bass. Hold a chord on E, then move to A, and hear the pull.

### A chord you press into

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 50 ms, DECAY 500 ms, SUSTAIN 100%, RELEASE 1.5 s.
- **Filter:** On; Cutoff approximately 450 Hz, RES 22%.
- **CHORD:** Sus4. **Aftertouch:** AT → AMP 60%, AT → CUTOFF 2.5 octaves.
- **FX:** a chorus at RATE 0.3 Hz, DEPTH 40%, MIX 30%; REVERB SIZE 70%, DAMPING 40%, MIX 30%.
- **Output:** WIDTH 70%; GAIN −12 dB.

Hold one key on a keyboard with aftertouch. Sus4 stacks the root, the fourth and the fifth, with no third, so the chord sounds open and unresolved. As you press harder it swells and the filter opens by up to two and a half octaves; ease off and it closes again. Without aftertouch the chord plays at 40% of its level (AT → AMP 60% takes that much away until you press), with the filter at its set cutoff.

### A gate from a square wave

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 300 ms, DECAY 500 ms, SUSTAIN 90%, RELEASE 1 s.
- **Filter:** On; Cutoff approximately 3 kHz, RES 15%.
- **Modulation:** LFO Square, SYNC on, DIVISION 1/8; AMP 100%; PITCH and CUTOFF depths at 0.
- **FX:** a chorus with MIX 30%.
- **Output:** WIDTH 80%; GAIN −13 dB.

Hold a chord. The level jumps between full and silence, so the chord is chopped on and off in sixteenths: the trance gate. A synced LFO follows the host's tempo, or with no host playing, free-runs at the tempo (the Standalone's is the sequencer's TEMPO), so start the transport to hear the gate lock to the beat. Switch SHAPE to Saw and each half bar becomes a fade-in that cuts off, the idea of the factory preset Backwards Swell (use DIVISION 1/2 for the half bars); switch SHAPE to Sine for a soft tremolo instead of a gate.

### A filter that ramps and snaps

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 5 ms, DECAY 400 ms, SUSTAIN 80%, RELEASE 300 ms.
- **Filter:** On; Cutoff approximately 700 Hz, RES 55%.
- **Modulation:** LFO Saw, SYNC on, DIVISION 1/8T; CUTOFF +2 octaves; PITCH and AMP depths at 0.
- **Output:** WIDTH 40%; GAIN −13 dB.

Hold a chord. The cutoff rises through each triplet eighth and then snaps shut, over and over, and the high RES makes the rise ring like a wah pedal swept by hand. The jump back is smoothed over 2 ms, which is short enough to keep the snap. Try DIVISION 1/16 for a faster ramp. Then set the CUTOFF depth to −2 octaves: the ramp falls instead, from open to closed, and snaps back open.

### Sample and hold

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 5 ms, DECAY 200 ms, SUSTAIN 90%, RELEASE 150 ms.
- **Filter:** On; Cutoff approximately 900 Hz, RES 70%, DRIVE 20%.
- **Modulation:** LFO Random, SYNC on, DIVISION 1/16; CUTOFF +2.5 octaves; PITCH and AMP depths at 0.
- **Output:** WIDTH 0%; GAIN −10 dB.

Hold a low note. Random holds one value for each LFO cycle and jumps to a new one at the next, so the filter takes a new setting on every sixteenth and stays there: the burble of a classic sample-and-hold. The values are chosen at random, so no two bars are the same. Set the CUTOFF depth to 0 and the PITCH depth to 12 semitones, with the waveform on Square, and the same steps become random pitches in no scale (Computer Bleeps). Or go back to CUTOFF at 1.5 octaves and choose DIVISION 2 bars, and the filter holds one brightness for two bars before it moves (Random Drift Pad).

### A pitch that rises into the note

- **Source:** Oscillator; Square.
- **Envelope:** ATTACK 1 ms, DECAY 150 ms, SUSTAIN 0%, RELEASE 100 ms.
- **Filter:** On; Cutoff approximately 6 kHz.
- **Pitch envelope:** the PITCH tab on the ENVELOPE panel; AMOUNT −24 semitones, DECAY 80 ms.
- **Output:** WIDTH 20%; GAIN −6 dB.

Play short notes from C5 up. A negative AMOUNT starts each note below its pitch, here two octaves below, and it rises into the note in 80 ms: a chirp. Set AMOUNT to +24 for the opposite, a note that falls from two octaves above (Laser Zap's direction). Then set the waveform to Sawtooth, SUSTAIN to 80%, AMOUNT to −12 semitones and DECAY to 600 ms, and play slow notes: each scoops up an octave into its pitch, as a singer or a slide guitar might (Swoop-Up Lead). Finally set AMOUNT to +24 with DECAY 8 ms: the drop is too short to hear as a sweep and becomes a click at the start of the note (Pitch-Click Pluck), which goes when you set AMOUNT to 0.

### A shuffle from SWING

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 200 ms, SUSTAIN 40%, RELEASE 100 ms.
- **Filter:** On; Cutoff approximately 900 Hz, RES 25%, ENV +1.5 octaves, filter DECAY 150 ms, filter SUSTAIN 0%.
- **Output:** WIDTH 0%; GAIN −8 dB.
- **Sequencer:** Layer, 1/16, GATE 50%, SWING 60%, KEY E, SCALE Blues. Steps 1 to 16: E2, E2, G2, off, A2, A#2, B2, off, D3, B2, A2, G2, E2, off, D2, E2. Choose KEY and SCALE first, then set the notes, because choosing a scale refills the steps.

Press RUN. SWING delays every second step, so the sixteenths no longer fall evenly and the line leans into a shuffle. Listen for the flat fifth (A# over E), the blue note, as it passes between A and B. Set SWING to 0%, then 30%, then 60% while the pattern runs: you hear it straight, lazy, then a full shuffle. At 100% each delayed step is half a step late.

### A sequence on its own clock

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 300 ms, SUSTAIN 30%, RELEASE 200 ms.
- **Filter:** On; Cutoff approximately 700 Hz, RES 35%, ENV +2 octaves, filter DECAY 250 ms, filter SUSTAIN 0%.
- **Output:** WIDTH 20%; GAIN −8 dB.
- **Sequencer:** Transpose, 1/16, GATE 50%, SYNC off, TEMPO 76, KEY B, SCALE Locrian. Steps 1 to 16: B2, off, C3, B2, F3, off, E3, D3, B2, off, C3, D3, F3, E3, C3, off. Choose KEY and SCALE first, then set the notes, because choosing a scale refills the steps.

Press RUN and hold C4: in Transpose mode the pattern plays while a key is held, as written for C4. With SYNC off the sequence uses the internal clock, so it plays at 76 BPM whatever tempo the DAW is set to, and it does not follow the DAW's transport. Listen for the flat fifth (F over B): Locrian has no stable fifth above its home note, so the line never settles. Set the DAW to 120 BPM and start it with a drum loop: the pattern keeps its own slow pulse against the beat, a polytempo. Then turn SYNC on and hear the pattern lock to the DAW instead.

### Play the riff from any key

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 200 ms, SUSTAIN 40%, RELEASE 120 ms.
- **Filter:** On; Cutoff approximately 1.2 kHz, RES 30%, ENV +2 octaves, filter DECAY 180 ms, filter SUSTAIN 0%.
- **Output:** WIDTH 20%; GAIN −8 dB.
- **Sequencer:** Transpose, 1/16, GATE 45%, KEY A, SCALE Natural minor. HOLD on. Steps 1 to 16: A2, off, A3, A2, C3, off, E3, A2, G2, off, G3, G2, F2, off, E3, E2. Choose KEY and SCALE first, then set the notes, because choosing a scale refills the steps.

Press RUN, then tap C4 once and let go. In Transpose mode the pattern plays at an offset from MIDI note 60, labelled C4, and with HOLD on the key is latched, so the riff keeps playing after you let go, as written, until you tap another key or switch HOLD off. Tap D4 for the riff a step up, then F4 for a fourth up. Switch HOLD off and the riff plays only while a key is held. Some hosts use different octave names for the same MIDI note numbers.

### A loop that lets go

- **Source:** Sample; press PAD and set ROOT to C4.
- **Sample:** Loop mode Loop until release; START 0%, L.START 25%, L.END 75%, XFADE 20 ms.
- **Envelope:** ATTACK 500 ms, DECAY 500 ms, SUSTAIN 85%, RELEASE 3 s.
- **Filter:** On; Cutoff approximately 4 kHz.
- **Output:** WIDTH 70%; GAIN −8 dB.

Hold a chord for several seconds and then let go. While the keys are down the pad repeats its middle half, so it can sustain as long as you like. When you release, the read position leaves the loop and carries on to the end of the recording while the 3 s release fades it, so the tail is the rest of the pad's own sound and not a repeat. Set the loop mode to Loop and play the same notes: the release now keeps repeating the middle until it fades. Then try One-shot: the pad reads straight through once and ends by itself, however long you hold.

### A hole in the spectrum

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 600 ms, DECAY 500 ms, SUSTAIN 90%, RELEASE 1.5 s.
- **Filter:** On; Mode Notch; Cutoff approximately 1 kHz, RES 40%.
- **Modulation:** LFO Triangle, SYNC off, RATE 0.15 Hz; CUTOFF +2 octaves; PITCH and AMP depths at 0.
- **Output:** WIDTH 70%; GAIN −11 dB.

Hold a chord and watch the SPECTRUM. A Notch keeps everything except a band around the cutoff, so a dip appears in the row of harmonics and slides up and down as the LFO moves the cutoff, like a phaser. Listen for the sound thinning where the dip passes and thickening again after it. Switch the mode to Low-pass and then to Band-pass with the same sweep and the same chord: Low-pass removes everything above the moving point, and Band-pass keeps only a narrow strip, so the notch is the one that leaves the sound whole apart from one hole.

### Slapback: an echo on its own clock

- **Source:** Oscillator; Triangle, with FOLD MIX 20% and DRIVE 2.
- **Envelope:** ATTACK 2 ms, DECAY 600 ms, SUSTAIN 30%, RELEASE 300 ms.
- **Filter:** On; Cutoff approximately 5 kHz.
- **Output:** CHARACTER Tape Slap, MIX 100%; WIDTH 30%; GAIN −8 dB.
- **Echo:** SYNC off, TIME 110 ms, FEEDBACK 10%, TONE at its initial value, PING-PONG off, MIX 35%.

Play short notes and chords. With SYNC off the repeat time is TIME and does not follow any tempo, so the single quick repeat sits on both sides, close behind each note, as the slapback of an early rock and roll record. Tape Slap adds its own dull, soft colour. Try TIME 80 ms for a tighter slap that almost thickens the note, then 200 ms for one you hear as a separate repeat. Then turn PING-PONG on: with FEEDBACK 10% there is still one repeat, but it now lands on one side only, and the sound opens out.

### Play harder, growl more

- **Source:** Oscillator; Sawtooth; FOLD MIX 50%, DRIVE 2.5.
- **Envelope:** ATTACK 4 ms, DECAY 300 ms, SUSTAIN 60%, RELEASE 150 ms.
- **Filter:** On; Cutoff approximately 2 kHz.
- **Feedback:** → PITCH 25%, → FOLD 35%, and the VEL beside FEEDBACK +100%.
- **Output:** WIDTH 0%; GAIN −3 dB.

Play a low note softly, then the same note hard. The soft note is round, and the hard one growls, because the VEL beside FEEDBACK scales both routes by 1 + VEL × velocity, so a full-velocity note feeds back twice as hard. Set the VEL to 0% and both notes sound alike. Then set it to −100%: the routes switch off on hard notes, so a hard note goes clean and only soft notes carry the growl.

### Sequenced chord progression

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 10 ms, DECAY 400 ms, SUSTAIN 60%, RELEASE 300 ms.
- **Filter:** On; Cutoff approximately 1.8 kHz, RES 20%.
- **Sequencer:** KEY C, SCALE Major; CHORD Diatonic with **STEPS** lit; LENGTH 4 steps, 1/8, TEMPO 90 BPM, GATE 90%. Steps 1 to 4 on, with the notes C3, A2, F2 and G2; mark step 3 **SLD**.
- **Playing:** GLIDE 120 ms.
- **FX:** CHORUS MIX 30%. **Output:** WIDTH 60%; GAIN −6 dB (three voices a step, so a little lower than a single line).

Press RUN. Four notes play a whole progression, C, Am, F and G, and the header names each chord as it comes. The change from F to G slides: each voice of F glides to its counterpart in G, on the same three voices. Change SCALE to Dorian and the same four steps play the mode's own chords, Cm, Adim, F and Gm; set SCALE to Off and change CHORD to Major 7 and every step plays a major seventh, whatever its note; with SCALE on, a fixed type plays only the steps whose chord fits the scale (see [Rhythm from silence: scale-only chords](#rhythm-from-silence-scale-only-chords)). Switch STEPS off to hear the bare line the chords stand on.

### Watch a filter sweep shape the cycle

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 5 ms, DECAY 200 ms, SUSTAIN 90%, RELEASE 300 ms.
- **Filter:** On; Low-pass; CUTOFF 8 kHz, RES 60%.
- **Output:** WIDTH 0%; GAIN −8 dB.

Hold C3 and look at the SHAPE strip while you turn CUTOFF slowly down from 8 kHz to 300 Hz. The bright HEARD line starts as the ramp, then its corners round off, it shifts along the strip with the filter's phase lag, and near the low end it becomes a wobbling sine-like wave, as the high partials go. The faint line does not move, so the gap between the two is what the filter takes away. Raise RES to 90% and the bright line rings after every jump. Switch the mode to High-pass for the opposite: the slow slope goes and the jumps stay. Release the key and the SHAPE strip shows only the built cycle again.

### See the ring's beat

- **Source:** Oscillator; Sine.
- **Envelope:** ATTACK 5 ms, DECAY 200 ms, SUSTAIN 90%, RELEASE 300 ms.
- **Filter:** Off.
- **RING tab:** TRACK on, RATIO 2x, MIX 0%.
- **Output:** WIDTH 0%; GAIN −10 dB.

Hold C3 and turn MIX up to 100% at RATIO 2x. HEARD changes from the built sine to the product of two sines, the same shape every cycle, a ring at a whole ratio. Now set RATIO to 1.5x. Each cycle no longer matches the one before, so the bright line redraws differently every time and the fading copies of recent cycles spread into a band: that is the beat of the sum and difference partials against the note. Try 1.41x for the clangorous version, and drag MIX back to 0% to watch the bright line settle back onto the faint one.

### Rhythm from silence: scale-only chords

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 4 ms, DECAY 350 ms, SUSTAIN 20%, RELEASE 250 ms.
- **Filter:** On; Cutoff approximately 2.2 kHz, RES 15%.
- **FX:** CHORUS MIX 25%; ECHO MIX 18%.
- **Sequencer:** KEY A, SCALE Dorian, CHORD Minor 7 with **STEPS** lit; Layer, 1/16, TEMPO 112 BPM, GATE 60%. Steps 1 to 16, all on: C3, A2, A2, B2, E3, D3, A2, G2, A2, F#2, B2, E3, C3, A2, D3, B2, at velocities from 70 to 100.
- **Output:** WIDTH 60%; GAIN −10.5 dB (four voices a step).

Press RUN. Each step wants a Minor 7 chord on its note, and a chord plays only if all its notes are in A Dorian. Only A, B and E make a Minor 7 inside the scale (Am7, Bm7 and Em7), so the steps on C, D, G and F♯ stay silent: six of the sixteen. Those gaps are the rhythm, and you did not draw them. Watch the header: on a silent step it turns amber and says what is missing, for example `Cm7: C3 D#3 G3 A#3   Minor 7 not in A Dorian: silent`. Set SCALE to Off and every step sounds, each a Minor 7 on its own note (the Off choice leaves your notes alone). To move the gaps, change the notes: drag a gap step up or down to A, B or E and it fills, and a step dragged off those notes goes silent. (Choosing another scale in the SCALE menu refills the steps with that scale, as it always does; UNDO brings your pattern back.) This is the recipe of the factory preset Dorian Gaps (program 115).

### Find the key of a chord you like: FIND

- **Source:** any, with the sequencer off.
- **Sequencer:** KEY and SCALE as they come; CHORD Off.

Hold D, F♯, A and C together, a dominant seventh chord, on the keyboard. The header names it `D7`. Click **FIND** beside UNDO: the map lights eight cells, G Major, A Dorian, B Phrygian, C Lydian, D Mixolydian, E Natural minor, F♯ Locrian and G Harmonic minor. The first seven are one scale seen from each of its notes, which is why they share a chord; G Harmonic minor is the odd one out, with its raised seventh. Now let go of the keys: the map keeps the notes. Move the pointer over D Mixolydian to read its notes, `D Mixolydian: D E F# G A B C`, and click it. KEY becomes D and SCALE Mixolydian, and the 16 steps are refilled with D Mixolydian, so a pattern that fits the chord is one RUN away. **UNDO** puts the old steps back.

Try a single note and the map lights 78 of its 144 cells, which is why one note cannot tell you the key; then add notes one at a time and watch the lit cells thin out. Then load the factory preset Lydian Numerals (program 119), which sets F Lydian, hold F, A and C, and click FIND: 26 cells light, because every major triad is in 26 scales, and the ringed cell is F Lydian, the one the preset is in.

### Whole-tone shimmer

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 600 ms, DECAY 800 ms, SUSTAIN 80%, RELEASE 2 s.
- **Filter:** On; Cutoff approximately 2.6 kHz.
- **FX:** CHORUS RATE 0.8 Hz, DEPTH 60%, MIX 50%; ECHO MIX 20%; REVERB SIZE 80%, MIX 35%.
- **Sequencer:** KEY C, SCALE Whole tone, CHORD Aug triad.
- **Output:** WIDTH 90%; GAIN −10.5 dB.

Hold single keys. Whole tone is the one scale that can make an augmented triad (root, major third, sharp fifth; the CHORD menu greys it in every other scale), and it makes it on each of its six notes, as two chords: C, E and G♯ whenever you play C, E or G♯, and D, F♯ and A♯ whenever you play D, F♯ or A♯. Alternate the two for a chord that has no home and never resolves, softened by the chorus and the room. Any other key is silent, and the header says `Aug triad not in C Whole tone: silent`, so a wrong key costs nothing but a rest. Set KEY to C♯ and the six keys that were silent play, with the six that played now silent: there are only two whole-tone scales, and KEY D gives the first one again. (Choosing a KEY refills the pattern's steps, which does not matter here with the sequencer off; UNDO restores them.) This is the factory preset Whole Tone Aug (program 118).

### One chord in four inversions: Dim 7 in harmonic minor

- **Source:** Oscillator; Triangle.
- **Envelope:** ATTACK 4 ms, DECAY 300 ms, SUSTAIN 30%, RELEASE 300 ms.
- **Filter:** On; Cutoff approximately 3.5 kHz.
- **FX:** ECHO MIX 20%.
- **Sequencer:** KEY A, SCALE Harmonic minor, CHORD Dim 7 with **STEPS** lit; Layer, 1/16, TEMPO 100 BPM, GATE 70%. Steps 1 to 16, all on: A2, G#2, B2, C3, D3, E3, F3, G#2, B2, A2, D3, E3, F3, C3, G#2, B2.
- **Output:** WIDTH 60%; GAIN −14 dB.

Press RUN. A diminished seventh chord is four notes a minor third apart, so G♯, B, D and F make the same chord whichever of them is the root. In A harmonic minor those four are the only roots whose Dim 7 stays in the scale (the raised G♯ is what makes it), so the steps on them sound, and the steps on A, C and E, whose chords would leave the scale, are silent. The header names each chord by its lowest note and says where it stands: `G#dim7` is vii°7, `Bdim7` is ii°7, `Ddim7` is iv°7 and `Fdim7` is vi°7, four numerals for one set of pitches, which is why it can resolve in so many directions. Choose Natural minor in the SCALE menu and the Dim 7 entry in the CHORD menu is greyed: no root of that scale makes a Dim 7, so no step can sound while that scale is chosen. (The menu also refills the steps with the scale; UNDO brings yours back.) This is the factory preset Dim7 Harmonic (program 117).

### Stacking stages: pitch out of noise

- **Source:** Random. **Shape:** NOISE 15%.
- **Feedback page:** → DELAY 96%, TUNE 1.
- **Envelope:** ATTACK 10 ms, DECAY 3 s, SUSTAIN 60%, RELEASE 4 s. **PITCH tab:** AMOUNT −24 semitones, DECAY 3000 ms.
- **Filter:** On; Cutoff 6 kHz.
- **Sequencer:** CHORD Sus4 (SCALE Off, as it comes).
- **FX:** ECHO SYNC 1/2, FEEDBACK 60%, MIX 30%; REVERB SIZE 90%, MIX 45%.
- **Output:** WIDTH 100%.

Start from the default sound. Choose the **Random** source and turn **NOISE** up to about 15%: hold a note and hear a pitched buzz with a hiss over it. Now open the FEEDBACK page and raise **→ DELAY** to 96%, with **TUNE** at 1 (its initial value). The delay is one period of the note long, so it reinforces exactly the frequencies the note's own harmonics sit on, and 96% of the sound goes round the loop again: the hiss that goes in rings at the note's pitch, and each key now plucks a string out of noise. Play a few notes and listen for the pluck.

Next open the PITCH tab on the ENVELOPE panel, set **AMOUNT** to −24 semitones and **DECAY** to 3000 ms. The comb follows the note's pitch, so the whole ringing string starts two octaves down and slides up to the note over about three seconds. Set AMOUNT to +24 for the slide the other way round. Then set the CHORD menu to Sus4 (SCALE stays Off) so that each key plays three strings at once, and add the echo and the reverb from the list above to let the slides smear into a nebula. This is the factory preset Comb Nebula (program 130).

### Record a pattern, freeze it into a pad

*(Standalone only for the recording.)*

- **Start:** load **Record Loop Dorian** (142) or build a short CHORD STEPS pattern: CHORD on a Minor 7 or Sus2 with **STEPS** lit, SCALE to match, a few steps on, 1/8, 90 to 100 BPM.
- **Record:** **?** > **Record what you play...**, press **RUN**, let the pattern play for two or four bars, click **STOP** and let the tail ring out. Save the take with a name you will find.
- **Load it back:** set Source to **Sample**, press **LOAD** and choose the WAV from Documents/NeonSynth/Recordings. Set ROOT to **C4** and stop the sequencer.
- **Freeze it:** change Source to **Granular**, set SIZE to about 200 ms, DENS high, POS in the middle of the take, then press **FREEZE** on the GRAIN page. Raise PAN SPREAD to 60% and set the REVERB's MIX to 35%.

Play one key. The chords you recorded are now a single held cloud that never moves on; scrub POS to move through the progression, or switch FREEZE off and set SCAN to make it travel.

### Learn one control with A/B

- **Start:** load **Twin Drive Bass** (139): a sawtooth through a resonant low-pass, filter DRIVE at 0.
- **A:** the sound as loaded. **B:** click **[B]**, then turn only DRIVE up to 70%.

Hold a low note and click **[A]** and **[B]** by turns. A/B has made them equally loud, so what you hear is the colour DRIVE adds, not a louder sound. Make a second change in B (RES, say), click A, and notice what you can no longer say about each change alone: that is why changing one thing at a time, and comparing, finds what a control does. The same method works with **Twin Character Keys** (140), where only CHARACTER's MIX changes, and **Twin Chorus Pad** (141), where only CHORUS MIX does. **[A>B]** copies the version you like onto the other, so you can go on from it.

### Watch FOLD, CHOP and the filter in slow motion

- **Source:** Oscillator; Sine.
- **Envelope:** ATTACK 5 ms, DECAY 200 ms, SUSTAIN 90%, RELEASE 300 ms.
- **Filter:** Off.
- **SOURCE:** FOLD 100%, DRIVE 1.

Hold C3, click **[SLOW]** on the SCOPE and set RATE to 2. The trace is a sine. Raise FOLD DRIVE slowly: the peaks fold back into ripples, one more for each step up. Click **PIN** to keep the amber reference, set the filter On, Low-pass, CUTOFF 2 kHz and RES 70%, and watch the ripples soften and the line ring after each fold. With the Sawtooth, draw a few CHOP depths and see the 15 ticks mark which parts of the wave they cut. The presets **Slow Staircase** (136), **Slow Fold Bloom** (137) and **Slow Ringing Stack** (138) set this up for you.

### Broken-chord pad

- **Source:** Oscillator; Triangle.
- **Envelope:** ATTACK 120 ms, DECAY 800 ms, SUSTAIN 60%, RELEASE 2 s.
- **Filter:** On; Cutoff approximately 2.5 kHz.
- **FX:** CHORUS MIX 30%; ECHO SYNC on at 1/8 dotted, FEEDBACK 35%, MIX 20%; REVERB SIZE 75%, MIX 35%.
- **Sequencer:** RUN off, SYNC off, 1/8, GATE 100%, TEMPO 90 BPM; the default pattern.
- **Arpeggiator:** ARP Up-Down, ARP OCT 2 oct. HOLD on.
- **Output:** WIDTH 80%; GAIN −8 dB.

Tap C3, E3, G3 and B3 and let go. The four notes rise through two octaves and fall again, each one still ringing under the next, so the chord is heard as a chord and as a line. On the default pattern's rests, steps 2, 6, 10 and 14, no new note starts: the arpeggio waits a step while the release and the reverb carry the last note across. Then tap D4 and hear it join the others, because HOLD keeps adding up. For a new chord, switch HOLD off, switch it on again and tap the new notes.

### One-finger chord arp

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 250 ms, SUSTAIN 20%, RELEASE 150 ms.
- **Filter:** On; Cutoff approximately 1.5 kHz, RES 25%, ENV +2 octaves, filter DECAY 200 ms, filter SUSTAIN 0%.
- **Sequencer:** RUN off, 1/16, GATE 50%, KEY C, SCALE Major, CHORD Diatonic; the default pattern with steps 2, 6, 10 and 14 switched on.
- **Arpeggiator:** ARP Up, ARP OCT 2 oct.
- **FX:** ECHO MIX 20%. **Output:** WIDTH 50%; GAIN −6 dB.

Play C, A, F and G, one finger, one key at a time. Each key gives its own triad, spread over two octaves in sixteenths: I, vi, IV and V. Choosing a KEY or SCALE refills the steps' notes and leaves which steps are on, and the arpeggio takes its pitches from your key in any case. Change ARP to Down-Up for a rolling figure, or CHORD to Minor 7 with SCALE Off to move the same shape in parallel.

### Acid arp from slides

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 3 ms, DECAY 300 ms, SUSTAIN 40%, RELEASE 80 ms.
- **Filter:** On; Low-pass; Cutoff approximately 450 Hz, RES 70%, ENV +3 octaves, filter DECAY 180 ms, filter SUSTAIN 0%, VEL 2 octaves.
- **Playing:** GLIDE 80 ms.
- **Sequencer:** RUN off, 1/16, GATE 45%; the default pattern, with SLD on steps 4, 8, 11 and 16.
- **Arpeggiator:** ARP As played, ARP OCT 2 oct. HOLD on.
- **Output:** WIDTH 0%; GAIN −8 dB.

Tap C2, G2, D#2 and A#2 in that order and let go. The notes come out in your order, then again an octave up, and the steps with SLD bend each note into the next without a new attack. The default pattern's accent on step 13 opens the filter further, through VEL. Its other accents, on steps 1, 5 and 9, are not heard here: each of those steps is slid into, and a slide keeps the velocity and envelopes of the note it came from. Turn Cutoff and RES while it runs.

### A snare with a tuned drum

- **Source:** Oscillator; Triangle; NOISE 65%.
- **Envelope:** ATTACK 1 ms, DECAY 220 ms, SUSTAIN 0%, RELEASE 200 ms. **PITCH:** AMOUNT +7 semitones, DECAY 30 ms.
- **Filter:** On; Band-pass; Cutoff approximately 3.2 kHz, RES 0%, DRIVE 25%, ENV −3 octaves, filter ATTACK 1 ms, filter DECAY 90 ms, filter SUSTAIN 0%, filter RELEASE 50 ms.
- **Playing:** VOICES 2. **FX:** REVERB SIZE 12%, MIX 8%. **Output:** WIDTH 0%; GAIN +6 dB.

Play C3 to C4 to tune the drum. A snare is two sounds: a drum with a pitch, gone in a few hundredths of a second, and the wires rattling under it for longer. NeonSynth has one amplitude envelope for both, so the filter tells them apart. ENV is negative: on the hit it pulls the band-pass down to about 400 Hz, near the drum, and as it decays the filter climbs back to 3.2 kHz, where only the noise is. Set ENV to 0 and the drum almost disappears. For a kick, turn the idea round, as **Beater Kick** (program 156) does: a sine, a low-pass near 120 Hz, ENV +3.5 octaves and VEL 3 octaves, so the noise gets through only as the beater lands, and more of it the harder you play.

### A landscape for the big screen

- **Source:** Oscillator; Sawtooth.
- **Envelope:** ATTACK 10 ms, DECAY 300 ms, SUSTAIN 90%, RELEASE 400 ms.
- **Filter:** On; Low-pass; CUTOFF 900 Hz, RES 85%.
- **LFO:** Triangle; RATE 0.25 Hz; CUTOFF +2 octaves.
- **Output:** WIDTH 30%; GAIN −10 dB.

In the Standalone, open the [visualizer](#the-visualizer-standalone) and hold a low key, such as C2, for several seconds. The LFO takes four seconds to open and close the filter. The resonance puts ripples on the wave, and they grow finer as the filter opens and wider as it closes. The older shapes travel back, so the front 1.6 seconds of that movement lie in front of you as a slowly changing ground of ridges and valleys. The finest ripples are rounded off. To compare, switch the filter off, set the LFO's CUTOFF to 0, choose Sine, set FOLD to 100% and raise the fold's DRIVE slowly from 1: new ridges appear in front and push the smooth ones to the back.

### Ridges that drift

- **Source:** Oscillator; Triangle. **RING:** TRACK on, RATIO 2.01, MIX 100%.
- **Envelope:** ATTACK 400 ms, DECAY 500 ms, SUSTAIN 100%, RELEASE 1.5 s.
- **Filter:** On; Low-pass; CUTOFF 3 kHz, RES 0%.
- **FX:** CHORUS MIX 25%; REVERB SIZE 60%, MIX 20%. **Output:** GAIN −3 dB.

Open the [visualizer](#the-visualizer-standalone) and hold C2. The ridges run diagonally across the picture. At RATIO 2 the ring's sine would fit exactly twice into each cycle, and every cycle would look the same. At 2.01 it runs one hundredth of a cycle ahead each time, so after a hundred cycles, about 1.5 seconds at C2, it is back where it started. Set RATIO to 2.00 and the ridges straighten; set it to 2.02 and they drift twice as fast. Higher keys drift faster too, because their hundred cycles pass sooner. You hear the same drift as a slow movement in the tone.

### A mountain for every note

- **Source:** Oscillator; Sine; FOLD 100%, DRIVE 1, FOLD VEL +5.
- **Envelope:** ATTACK 60 ms, DECAY 420 ms, SUSTAIN 0%, RELEASE 300 ms.
- **Filter:** On; Low-pass; CUTOFF 1.5 kHz, RES 20%, ENV +2.5 octaves, filter ATTACK 1 ms, filter DECAY 300 ms, filter SUSTAIN 0%.
- **Playing:** VOICES 1. **FX:** REVERB SIZE 50%, MIX 15%. **Output:** GAIN −3.5 dB.
- **Sequencer:** RUN on, 1/8, GATE 90%, TEMPO 75 BPM (in a DAW, switch SYNC off to keep that tempo). Steps 1 to 8, and again 9 to 16: C2 127, G2 60, C3 95, G2 45, D#2 110, A#2 60, D#3 90, C3 40 (the number is the velocity).

Each note rises in 60 ms and dies away before the next, so in the [visualizer](#the-visualizer-standalone) it stands as a mountain of its own, with about four in view. Velocity does two things at once: it sets the height, and through FOLD VEL it folds the sine harder, so an accent is both taller and has more peaks. Set FOLD VEL to 0 and only the height is left. It plays by itself, which makes it a good sound to leave running on a projector.

## What NeonSynth cannot do, and why

Knowing where an instrument stops teaches as much as knowing what it does, because behind every limit there is a reason. This chapter lists the limits you are most likely to meet, says why each is there, and, where there is one, gives the nearest thing you can do instead. The reasons are of two kinds:

- **Sound itself.** No digital synthesizer can do it, or not without a trade.
- **What NeonSynth is.** It could be built, but it would hide the one waveform that NeonSynth is made to show.

Features that are only missing so far are not listed here; what is planned is in the [roadmap](https://github.com/kv244/NeonSynth/blob/master/ROADMAP.md). A limit is not a fault either: when something described in this manual does not work, see [Troubleshooting](#troubleshooting); the known faults are in the project's [issue list](https://github.com/kv244/NeonSynth/issues).

### Limits that come from sound itself

**It cannot play anything above half the sample rate.** Digital sound is a row of numbers, and a frequency needs at least two of them in each cycle to be told apart from a lower one. At 48 kHz that puts the ceiling at 24 kHz. Whatever is made above it does not vanish: it folds back down as a wrong note, which is aliasing. NeonSynth's oscillators are smoothed so that almost nothing folds, but *almost* is the honest word. RING and a high INDEX create new frequencies after that smoothing, and high notes can push some of them over the ceiling. **Instead:** play lower, or use less INDEX. Switch **NAIVE** on to hear what the smoothing saves you from (see [NAIVE: hear aliasing](#naive-hear-aliasing)).

**It cannot play a perfectly sharp corner.** A square wave's instant jump needs harmonics without end, and the ceiling above cuts them off. What is left overshoots a little at each jump, and adding harmonics makes the ripple narrower but not lower. **Instead:** watch it happen with **BUILD** on the HARMONICS view. This is also why a shape you make with **DRAW** comes back with its corners rounded: it plays as 32 harmonics (see [DRAW: draw one cycle](#draw-draw-one-cycle)).

**One repeating wave cannot make a bell.** A wave that repeats exactly can hold only whole multiples of its note: 1, 2, 3 times its frequency and so on. That is what repeating means, and it is why every shape you build with WAVEFORM, CHOP, FOLD or DRAW has a clear pitch. A bell's partials lie in between, at 2.76 times the note for example, so its wave never repeats. **Instead:** bring in a second motion that does not fit the first. **RING** or **INDEX** at a RATIO such as 1.41 puts partials between the harmonics, and **NOISE** fills the gaps with everything at once.

**Its picture of a wave cannot tell you exactly how it sounds.** The ear hears how strong each harmonic is, and hardly notices how the harmonics line up, but the line-up changes the shape completely. Two waves that look nothing alike can therefore sound the same. **Instead:** read the SHAPE strip and the scope together with the SPECTRUM or the HARMONICS view. **ZERO PHASE** shows the difference in one click (see [CUSTOM and the HARMONICS view](#custom-and-the-harmonics-view)).

**A filter cannot add what is not there.** It turns frequencies down, and RES lifts those near the cutoff, but it cannot brighten a sine, because a sine has nothing above its one frequency to let through. (With RES near the top the filter rings by itself, which is a new sound and not a brighter version of the old one.) **Instead:** make harmonics first, with **FOLD**, **DRIVE**, **INDEX** or a richer waveform, and then filter them.

**The Sample source cannot change a recording's pitch and keep its length.** To play a recording an octave higher, it reads it twice as fast, so it lasts half as long. Pitch and time are tied together, as on a tape machine. **Instead:** use **Granular**, which unties them at a price. It cuts the recording into short grains, plays each grain at the pitch of your key, and moves through the file at the speed set by **SCAN**. The price is the texture of the grains, which you can hear.

**A very short sound cannot have an exact pitch.** Pitch is a count of cycles, and a few milliseconds hold too few of them to count. The blur is roughly one divided by the length: a grain of 5 ms is smeared over about 200 Hz, close to the whole frequency of C4, 262 Hz. The same trade limits every spectrum display, which can say exactly *which* frequency or exactly *when*, but not both. **Instead:** raise **SIZE** when a grain cloud should sing a clear note, and lower it when you want clicks and dust.

**It cannot clean up a sound in no time at all.** To remove the frequencies that would fold back, a filter has to look at a short stretch of the wave, so the result comes out a little late. **FOLD** delays the sound by about 0.3 ms at 48 kHz, and **CHARACTER** by 60 samples, 1.25 ms at 48 kHz. **Instead:** nothing is needed. Both are too short to hear as a delay, and NeonSynth reports CHARACTER's to the DAW, which can line the track up.

**It cannot get louder without end.** A digital output has a highest number, and past it the tops of the wave are cut flat. NeonSynth's last stage bends the peaks smoothly from −6 dBFS up and never lets them pass −1 dBFS, so a loud chord with GAIN up gets denser rather than louder. **Instead:** turn GAIN down and your monitors up.

### Limits chosen to keep one waveform in view

**It cannot stack oscillators: no second oscillator, no unison, no sub-oscillator.** Many synthesizers get their size by playing several slightly detuned copies of a wave at once. The copies drift in and out of step, so the shape of the sum never stands still, and you could no longer look at the SHAPE strip and say *this shape makes this sound*. Unison would also use up the voices: with four copies for each note, 16 voices are only four notes. **Instead:** **CHORUS** thickens a sound after the voices are added together, and leaves the wave in each voice alone. To layer two sounds, put NeonSynth on two tracks of your DAW.

**It cannot do hard sync.** In hard sync one oscillator restarts another in the middle of its cycle, so it needs two, and here there is one. **Instead:** **FOLD** and **INDEX** also give bright, tearing sounds that change as you turn them.

**It cannot play two different sounds at once.** One instance has one Source and one set of knobs for all its notes, so there are no layers, no keyboard splits and no drum kit with a different sound on each key. If two notes could have two different settings, one set of knobs could not show both. **Instead:** use one instance for each sound; a kick on one track and a snare on another is the usual way to work in a DAW.

**It cannot imitate an acoustic instrument closely.** A real piano has a different sound for each key and for each strength of touch, and good imitations use a recording of each. The Sample source holds **one** recording, in mono, of up to 60 seconds, and stretches it over the whole keyboard. Far from its ROOT it no longer sounds like the original, because the body of an instrument, or the mouth of a singer, stays the same size when the note changes, and a sped-up recording shrinks it. A CUSTOM vowel has the same limit: its bright harmonics move with the key, while a singer's stay near the same frequencies. **Instead:** stay within a few notes of ROOT, or treat the change as a sound of its own.

**It cannot write a song.** The sequencer has 16 steps with one note each, and one pattern. There are no chained patterns and no song mode, because they would double the sequencer's part of the window and turn NeonSynth into a groovebox. **Instead:** arrange in your DAW. Inside NeonSynth, **CHORD** with **STEPS** gives each step a chord, a chance below 100% keeps the pattern from repeating exactly, and Transpose mode moves it with your keys.

**It cannot play more than 16 notes at once.** All 16 voices are built when NeonSynth loads, because asking the computer for memory while sound is playing can cause a dropout. A 17th note therefore has to take a voice from another. **Instead:** shorten RELEASE, so that old notes give their voices back sooner.

### Listening exercise: hear four limits

1. **Pitch and time, tied.** Set **Source** to **Sample**, click **PAD** and choose **One-shot**, with ROOT at C4 and START at 0%. Hold C4: the pad lasts about four seconds. Hold C5: it is an octave higher and lasts about two.
2. **Untied.** Now choose **Granular**, with POS at 0% and SCAN at +1.00×. Hold C4, then C5, and watch the magenta line: it takes the same four seconds to cross the sample on both keys, then starts again. Only the pitch changes, and the slight graininess is what you paid for it.
3. **Between the harmonics.** Set **Source** to **Oscillator** and **Sine**, with the filter off. On the **RING** tab, set TRACK on, MIX to 50% and RATIO to 2.00×, and hold C4: the new partial is at 3 times the note, a harmonic, and the sound stays one clear note. Move RATIO to 1.41×: the partials are now at 0.41 and 2.41 times the note, and it clangs. No single repeating wave at C4 could hold them.
4. **A voice with no mouth.** Load the preset **Vowel Ah** (program 22). Around C3 it sounds like a sung vowel, because its strong harmonics, 6 to 9, lie at about 800 to 1200 Hz. Play C5: the same harmonics are now four times higher, at about 3100 to 4700 Hz, and the voice is gone. A singer's mouth would have kept them near where they were.

## Troubleshooting

### No sound

Work through the signal path rather than changing several settings at once. In standalone mode, confirm the output device and enabled channels; in a DAW, confirm the instrument track, monitoring, and MIDI routing.

- **No voice lights:** Check that MIDI notes are arriving, or select Layer, turn SYNC off, and press RUN for an internal-clock test.
- **RUN on but silent:** Check for Transpose mode waiting for a held key, or SYNC waiting for the DAW transport. With ARP on, the pattern is silent until you hold a key.
- **Voice lights but little output:** Raise Cutoff, check GAIN and the LFO's AMP depth (at 100% on a slow Square, every other half-cycle is silent), and check for a very slow Attack or zero Sustain after the decay has completed.
- **Very low notes barely audible:** Try a higher octave or Sawtooth/Square instead of Sine/Triangle, particularly on laptop speakers.

### A control seems to do nothing

- **Waveform dimmed:** Select Oscillator; it does not change Sample, Granular, or Random.
- **Cutoff dimmed:** Enable the filter.
- **ENV or VEL does nothing:** Check that the filter is ON; ENV moves the cutoff only while its envelope changes, so a sustain at 100% leaves it fixed once the decay ends.
- **A high whistle that does not follow the keys:** RES is near the top, so the filter is ringing at the cutoff frequency. Lower RES, or move CUTOFF to tune it.
- **Loop selector dimmed:** You are using Granular, whose controls do not use the Sample loop mode.
- **Source or loop edits not heard:** Release and retrigger the note.
- **WIDTH not obvious:** Try a chord spanning notes below and above C4.
- **→ PITCH or → FOLD dimmed:** they act on the Oscillator and Random sources only; on Sample and Granular use → DELAY. **→ FOLD** also needs **FOLD** above 0 to be heard.
- **→ DELAY barely changes a held note:** the comb rings most on short notes; shorten the DECAY and set SUSTAIN to 0, or raise CUTOFF so less of the ringing is lost on each trip round the loop (a lower CUTOFF damps it).
- **The echo goes on after I stop, or an export runs long:** at high FEEDBACK the repeats take a long time to die away, and NeonSynth reports that time to the DAW so an export does not cut them off. The reverb's room (up to about 12 s at SIZE 100%) is reported too, whenever its MIX is above 0. Lower FEEDBACK or TONE, or set the echo's or the reverb's MIX to 0.
- **The chorus, the echo or the reverb does nothing:** its MIX is at 0 (its light on the FX page is off).
- **Turning the pitch AMOUNT changes nothing on a held note:** the pitch envelope is read when a note starts; play a new note. A LEGATO or SLIDE note does not restart it either.
- **OVERTONE has no effect:** No steps are chopped; click some steps in the SHAPE strip.
- **DRIVE has no effect:** FOLD is at 0%, which switches the folder off.
- **SHAPE knobs have no effect:** They act on Oscillator and Random only.
- **LFO does nothing:** All three depths (PITCH, CUTOFF, AMP) are at 0, which the dimmed LFO view shows; LFO CUTOFF also needs the filter ON.
- **Pitch bend or mod wheel has no effect:** Watch the bars beside BEND and VIBRATO while you move the wheel. If they stay still, the messages aren't arriving (check the MIDI routing); if they move, check that BEND or VIBRATO is not at 0.
- **Aftertouch does nothing:** the three AT knobs on the TOUCH tab are at 0, or PRES stays still when you press, so no pressure is arriving (check that the keyboard sends aftertouch, and the MIDI routing). AT → CUTOFF also needs the filter ON, and the sequencer's notes do not follow channel pressure.
- **A key plays silence with AT → AMP up:** at 100% a note without pressure is silent; lower AT → AMP.
- **ARP on, but nothing plays:** hold a key. If the header turns amber, a fixed CHORD has a note outside SCALE. If every step of the pattern is off, or each one's chance is 0%, there is no rhythm to play.
- **The arpeggio has gaps:** steps that are off or skipped by chance are rests; the default pattern's steps 2, 6, 10 and 14 are off.
- **ARP OCT, MODE or STEPS is dimmed:** ARP OCT works only with ARP on; MODE and STEPS have no effect with ARP on.
- **The arpeggio gets longer with every chord:** HOLD is on, and new keys add to the held ones. Switch HOLD off, then on again.
- **ARP does nothing while I play:** ENTER is on; the arpeggiator waits until it ends.
- **The DAW does not record the arpeggio's notes:** NeonSynth sends no MIDI; record the audio.
- **A key or step makes no sound with CHORD on:** SCALE is on and the chord, a fixed type such as Major triad, has a note outside the scale. The header line says so in amber (`... not in C Major: silent`). Set SCALE to Off, choose Diatonic, or choose a type the scale can make (the CHORD menu greys the ones it cannot). With **STEPS** lit, such a step is marked **SILENT** in red in the grid (v1.18.3), and resting the mouse on it says why. It can look as if a sample plays on one note only, whatever **ROOT** is; see [CHORD](#chord-one-key-plays-a-chord).
- **CHORD plays a single note:** CHORD is Off, or the sequencer is running in Replace or Transpose mode, where the keys do not play notes. With ARP on, a chord's notes play one at a time. The sequencer's own notes and the step keys (Q to I, A to K) play chords only with **STEPS** lit, beside the CHORD menu; the line under the voice lights says so while the pattern runs. With fewer voices than the chord has notes, the top ones are dropped (the header line says so).
- **A learnt knob does nothing, or a control moves by itself:** the knob's first message after learning only starts it, so move it again. A control mapped by mistake: right-click it and choose FORGET.
- **SIZE SPREAD, PAN SPREAD, FREEZE or SCAN SYNC does nothing:** the GRAIN page's controls act on the Granular source only (they and the [GRAIN] tab are dimmed on the others); with Granular chosen, SIZE SPREAD and PAN SPREAD at 0 change nothing. Spreads apply to new grains, so hold a note a moment to hear a change.
- **The head does not restart on the bar line with SCAN SYNC:** no host is playing. With the host's transport stopped the head sweeps at the DAW's tempo, in the Standalone at the sequencer's TEMPO, and never restarts.
- **A step does not always play:** its chance is below 100%, which the part-filled cell shows. Alt-drag it up to 100% (or hold Ctrl or Cmd and drag, if your window manager takes Alt-drag). A step at 0% never plays.
- **LFO FEEDBACK does nothing:** the three routes are at 0, which keeps them off whatever the LFO does, or the LFO knob on the FEEDBACK page is at 0.
- **Only one note plays at a time:** The voice limit is set to MONO; click a higher voice light.
- **A step that should glide doesn't:** A sequencer step glides only when the step before it has **SLD** set, and only as long as GLIDE is above 0; at GLIDE 0 a slide changes pitch without a new attack but does not glide. Steps without SLD before them never glide, whatever GLIDE is.
- **LEGATO does nothing:** LEGATO acts only with the voice limit at 1 (MONO); click the first voice light. Overlap the keys: press the new key before letting go of the old one.
- **Notes keep sounding after I let go:** HOLD is on, or a sustain pedal is down; switch HOLD off.
- **Ctrl+Z undoes something in the DAW, not the pattern:** Some DAWs keep Ctrl+Z for their own undo. Use the **UNDO** button in the pattern row; it steps back through the last 32 changes to the pattern.
- **Some steps don't play:** They are beyond LENGTH (drawn faded); set LENGTH back to 16 steps.
- **A note won't move to where I drag it:** The scale lock is on, so the drag jumps between scale notes; set SCALE to Scale off for every note.
- **Choosing program 0 in the DAW does nothing:** On a fresh instance the VST3 wrapper ignores it (see [Presets in a DAW](#presets-in-a-daw)); use the preset bar.
- **There is no Record entry in the ? menu:** The recorder is part of the Standalone; the plug-in has none. Record the track in your DAW.
- **A recording starts late or not at all:** It starts with the first note NeonSynth plays or when the sequencer starts, not when you click Record. Play a key or press RUN.
- **[SLOW] shows no cycle:** SLOW follows a sounding Oscillator or Random voice; play a note, and set the source to one of those.
- **A and B do not seem different:** with the version you changed equal to the other, nothing differs; B must hold a change. The level is matched on purpose.
- **The window looks striped or a little dim:** Those are the scanlines; click **SCANLINES** in the display's tab row to turn them off.

These are expected behaviours, not faults.

### Sample sounds different or will not load

Import processing folds channels to mono, normalises the peak, and limits duration to 60 seconds; this can explain a changed stereo image, changed level, or shortened recording. Check the displayed status, try a supported WAV/AIFF/FLAC file with clearly audible content, and check the source file's mono compatibility if stereo cancellation is suspected.

If a reopened project plays the default pad, reload the intended file and save the project again. A missing external sample can cause the engine to fall back to the pad when no usable embedded copy is available.

### Notes overlap, cut short, or sound distorted

A long Release can overlap several sequencer steps, while a very short Release can fade out a one-shot sample before it reaches its end. More notes than the voice limit allows require voice stealing (see [Voices: from mono to 16](#voices-from-mono-to-16) for which voice is taken), and high combined levels can engage the output soft clipper.

Try shortening Release, reducing the number of simultaneous notes, or lowering GAIN. When shaping a sampled sustain, select a steady loop region and compare different crossfade settings before assuming the recording itself is unsuitable.

### Crackles or dropouts

As a troubleshooting approach, increase the audio buffer size, reduce the number of held notes and granular density/size, and compare with a single Oscillator voice. Heavy granular settings can keep many grains active in every voice; the repository's benchmark figures are development-machine measurements, not a performance guarantee for your system.

### NeonSynth is missing from the DAW

Check the VST3 installation location and run the DAW's plugin rescan. This release is configured for VST3 and Standalone, not AU, AAX, or VST2; before version 1.4 it was called BasicSynth, and the installer removes the old BasicSynth VST3 bundle to prevent duplicate listings.

## Learning through the source code

### An instrument you can inspect

The source is available in the public [NeonSynth repository](https://github.com/kv244/NeonSynth), alongside the build instructions, tests, and support utilities. Treat the instrument as an executable explanation: hear a change, find its control in the code, and trace how its value affects the samples being produced.

The [code panel](#the-code-panel-the-c-behind-a-control) (v1.18.0) is a shortcut into the source: move a control, and it names the file and the lines. Volume 2, [The DSP Behind NeonSynth](theory/DSP-Behind-NeonSynth.md), explains the code behind them.

You do not need to understand the whole application before investigating one part. Start with the relationship between a single waveform and a single voice, then work outwards towards polyphony, sample playback, and the sequencer.

### A guided reading path

| Start here | What to look for | Connect it to the instrument |
|---|---|---|
| `src/dsp/Oscillator.h` / `src/dsp/Chop.h` | Waveform generation, phase and band-limiting; CHOP in a file of its own. | Compare Sine, Triangle, Square, and Sawtooth on the same note. |
| `src/dsp/Sculpt.h` / `src/gui/ShapeView.cpp` | Noise, the oversampled wavefolder, and the SHAPE strip's drawing. | Sweep DRIVE while watching the drawing and the spectrum. |
| `src/dsp/Wavetable.h` / `src/dsp/CycleAnalysis.h` / `src/state/FourierState.h` | CUSTOM's Fourier series: 32 tables summed from sines, handed lock-free to the audio thread; a drawn cycle analysed into harmonics (v1.12.0). | BUILD a square and watch the table count climb; draw a corner and see the Gibbs ripple. |
| `src/gui/HarmonicsView.cpp` | The HARMONICS view: bars, phase rings, presets, BUILD. | Click ZERO PHASE and compare what you see with what you hear. |
| `src/dsp/VoiceEnvelope.h` | Envelope stages and their time/level behaviour. | Move ATTACK, DECAY, SUSTAIN, and RELEASE while watching the graph. |
| `src/plugin/NeonSynthVoice.h` / `src/plugin/NeonSynthVoice.cpp` | One note's source, envelope, filter, panning, and glide: the per-sample rendering in the header, note start and stop and the parameter plumbing in the `.cpp`. | Follow a note from source generation to stereo placement; set GLIDE and watch it slide. |
| `src/plugin/PlayingSynthesiser.h` | LEGATO and the sequencer's slides: moving a sounding voice to a new note. | Play overlapping keys at MONO with LEGATO on and off. |
| `src/plugin/VoiceAllocator.h` | The VOICES limit and which voice a new note takes when all are busy. | Set VOICES to 4 and play a fifth note while the pedal is down. |
| `src/plugin/Parameters.cpp` | Every parameter's range and default, in `createParameterLayout()`. | Match a displayed control to its stored value. |
| `src/plugin/MidiRouter.cpp` | MIDI routing: the keyboard channel, the sequencer modes, HOLD, the ENTER queue, the step keys' queue and the internal clock. | Switch HOLD and the sequencer mode while a pattern runs. |
| `src/plugin/NeonSynthProcessor.cpp` | One audio block: modulation, the voices, output gain and the soft clipper. | Push GAIN up on a chord and watch the meters stop short of 0 dB. |
| `src/state/SessionState.cpp` | Saving and restoring a session, the embedded sample and CHOP's pattern. | Save a session with a loaded sample, delete the file and reopen it. |
| `src/state/SampleData.h` / `src/state/SampleLoader.h` | File preparation, mono conversion, normalisation, and embedded audio. | Compare an imported recording with its prepared sample. |
| `src/dsp/SampleReader.h` | Pitch mapping and crossfaded loop playback. | Investigate ROOT, loop boundaries, and XFADE. |
| `src/dsp/GrainCloud.h` | Grain scheduling, windows, scan positions, and SIMD paths. | Connect SIZE, DENS, and SCAN to individual fragments. |
| `src/sequencer/StepSequencer.h` and `.cpp` / `src/gui/SequencerView.cpp` | Timing engine, ties and slides, the scale lock, the pattern tools and undo, versus the editable grid. | See how a visual step becomes a timed note event. |
| `src/gui/PatternRow.cpp` | The pattern row: LENGTH, KEY, SCALE, TOOLS, ENTER and UNDO wired to the grid. | Follow an ENTER run from a played key to a written step. |
| `src/gui/StepKeys.cpp` | The step keys: computer keys to steps, held notes, releases. | Hold Q and W on two steps with the same note and let go of one. |
| `src/state/PresetManager.cpp` / `src/state/FactoryPresets.h` / `src/gui/PresetBar.cpp` | Preset files, the factory bank written as data, and the preset bar. | Change a factory preset's value by ear and rebuild. |
| `src/gui/ScopeView.h` / `src/gui/NeonSynthEditor.cpp` | Display processing and control attachments. | Understand how sound and parameter state reach the screen. |
| `tests/` | Focused engine tests and the render benchmark. | Read the expected behaviour before changing its implementation. |

Since v1.11.0 the source files are grouped by what they do: `src/dsp` (sound), `src/sequencer`, `src/state` (samples, presets and the saved session), `src/gui` (the window) and `src/plugin` (the processor, its parameters, the MIDI router and the voice). Since v1.11.1 the processor's jobs are in files of their own, and the editor and the voice have `.cpp` files for their setup work; since v1.13.0 every view, the look and feel, the sequencer's per-block code and the preset manager have one too. The code that runs for every sample stays in headers.

It is an editorial guide, not a requirement to read every file in this order.

### Make a small change, then test it

A useful first experiment is to change a default envelope time in `createParameterLayout()` (in `src/plugin/Parameters.cpp`), rebuild, and open a fresh instance to hear the result. Existing saved sessions can restore their own settings, so they are not a reliable way to check that a new default has taken effect ([parameter definitions](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/Parameters.cpp), [state restoration](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/state/SessionState.cpp)).

For a deeper exercise, inspect why a waveform change waits for a cycle boundary or how grain size and density affect overlap. Make one change at a time, work on a branch, and run the relevant tests before comparing the result with the original; the developer notes' [Unit tests and benchmark](DEVELOPMENT.md#unit-tests-and-benchmark) section lists what each test checks.

Source availability is an invitation to inspect and experiment, not a promise that every edit is safe for real-time audio. In particular, avoid adding file I/O, blocking work, or heap allocation to the audio callback; the project includes a real-time-safety test specifically checking rendering-time allocation/deallocation.

### Working with AI coding tools

Use AI assistance to ask focused questions about an existing function, propose a small change, or help explain a failing test. Keep responsibility for the result: compare the answer with the actual implementation, compile it, test it, and listen at a safe level rather than assuming plausible code will produce correct audio.

The project identifies Claude-assisted development, but Claude is not a runtime requirement for playing the instrument. Build dependencies are described under [Building](../README.md#building) in the README.

## Technical reference

### Signal path

Keyboard notes pass HOLD on their way in, and the voice allocator (built on JUCE's synthesiser as `PlayingSynthesiser`) moves a sounding voice to a new note for LEGATO and for the sequencer's slides instead of starting another. The voice engine places its amplitude envelope before the filter and panner; voices are then summed, followed by output gain and soft clipping. The filter's drive and its limiter scale with the envelope, so the filter behaves as if the envelope came after it. This is the implemented path, rather than a generic synthesis diagram; the text version below and Figure 20 show it as it is now ([voice engine](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthVoice.h), [filter](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/dsp/CytomicSvf.h), [MIDI routing](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/MidiRouter.cpp), [processor](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthProcessor.cpp)).

![The signal path. Keyboard MIDI (with HOLD) and the step sequencer go through MIDI routing to voice allocation (up to 16 voices, set by the VOICES limit). Inside each voice, the Oscillator plays band-limited (BLEP) or, with CUSTOM, from 32 harmonic tables handed over lock-free (NAIVE: no BLEP), and the Oscillator and Random can be phase-modulated (FM); Oscillator and Random pass through CHOP, Noise and Fold; all four sources then go through the ring modulator, velocity times the amp envelope, drive and the filter (bypassed together by the filter's ON switch), and the pitch-based pan. A tap after the filter feeds three return routes: to the oscillator's phase (PITCH) and the fold's drive (FOLD), and through a delay of TUNE times the note's period (DELAY) into a summing point after the amp envelope. The voices are summed, then CHARACTER, tremolo, the chorus, the echo, output gain and the soft clipper lead to the audio output and the displays. Two diamond markers show where the displays read: HEARD (SHAPE strip), in the voice after the filter and before the pan, and SCOPE, SPECTRUM, at the output after the clipper. A shared modulation stage, worked out once per block, sends the pitch ratio (with each voice's GLIDE, and the pitch envelope) to all four sources, the LFO cutoff to the filter and the tremolo to the mix.](images/fig10-signal-path.png)

Figure 10. **History: the signal path as it was drawn for v1.15.0**, kept for its detail of one voice; it is not the current path. The current path is Figure 20 in [The signal flow at a glance](#the-signal-flow-at-a-glance), the text version below this figure, and Figure 1.1 in [the companion book](theory/DSP-Behind-NeonSynth.md#11-from-notes-to-samples). **What the drawing leaves out:** the reverb, which comes after the echo and before GAIN; velocity's routes to the amplitude, FM index, fold drive, pitch envelope and feedback; aftertouch's three routes (cutoff, amplitude, vibrato); CHORD and the scale-only check in the MIDI routing; the GRAIN page's size and pan spread, FREEZE and SCAN SYNC; step chance; and LFO FEEDBACK. **The order after the voices, now and as the text version below gives it:** voices → CHARACTER → tremolo → chorus → echo → reverb → GAIN → soft clipper. What the drawing shows: the Oscillator plays its waveform band-limited (BLEP), or with CUSTOM on the 32 harmonic tables built from the HARMONICS view or a drawn cycle, handed to the voices without locks (grey arrow); NAIVE drops the band-limiting. New in v1.13.0: RING, one sine carrier per voice that multiplies every source and also drives FM, the phase offset of the Oscillator and Random; and CHARACTER, the Volterra stage on the summed voices. New in v1.14.0 (red): the voice's feedback loop, from the tap after the filter back to the oscillator's phase (→ PITCH), the fold's drive (→ FOLD) and, through DELAY × TUNE, into the sum after the amp envelope (→ DELAY); each is off at 0. New in v1.15.0 (violet): the chorus and the echo on the summed voices, after the tremolo and before GAIN, and the pitch envelope, which multiplies each voice's pitch; each is off at 0. The diamond markers (v1.17.3) show where the SHAPE strip's HEARD line reads, in the voice after the filter and before the pan, and where the SCOPE and SPECTRUM read, after the clipper. HOLD is in the MIDI routing and GLIDE in each voice's pitch; LEGATO and slides (in voice allocation) are in the text version below. *Explanatory schematic,* drawn from the source code as it was at v1.15.0, so these two links keep that tag, the one the drawing was made from (the current [processor](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthProcessor.cpp) and [voice](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthVoice.h) add the stages listed above): each box is a stage in the order the [processor](https://github.com/kv244/NeonSynth/blob/v1.15.0/src/plugin/NeonSynthProcessor.cpp) and the [voice](https://github.com/kv244/NeonSynth/blob/v1.15.0/src/plugin/NeonSynthVoice.h) ran them then. Solid arrows carry audio, dashed ones the shared modulation, which is worked out once per block for all voices. Drive and the filter form one stage: switching the filter OFF bypasses both. The same path, as it is now, in text:

```text
MIDI keyboard / DAW notes → HOLD ─┐
                                  ├─> voice allocation, up to 16 voices
Internal step sequencer ──────────┘   (LEGATO and slides move a sounding voice to the new note)

Shared by all voices, once per block:
LFO, pitch bend, mod wheel vibrato → pitch ratio, LFO cutoff, tremolo

Per voice:
selected source (pitch × glide × pitch ratio × pitch envelope, v1.15.0; the Oscillator plays WAVEFORM or, with CUSTOM, its wavetable; NAIVE drops band-limiting; Oscillator and Random read at a phase offset by FM INDEX) → (Oscillator and Random only: CHOP → noise → fold) → ring modulator (× the carrier at RATIO × pitch or HZ; MIX) → amplitude envelope → + delay return → drive → filter (mode, resonance; cutoff + filter envelope + velocity + LFO)/bypass → tap → pitch-based pan
Feedback (each 0 = off; with LFO FEEDBACK each amount × (1 + LFO × depth), v1.16.5): tap → PITCH (the oscillator's phase, with FM's) and → FOLD (the fold's drive), Oscillator and Random only; tap → delay of TUNE × the note's period → DELAY → the + after the amplitude envelope, every source

Combined output:
voice sum → CHARACTER (Volterra, 3× oversampled; MIX) → tremolo → chorus (MIX) → echo (MIX) → reverb (MIX, v1.15.1) → output gain → soft clipper → mono/stereo output and visualisers
(each MIX 0 = that stage skipped; on a mono output the effects run in stereo and the two sides are summed after the clipper)
```

### Behaviour worth remembering

| Feature | Implementation detail |
|---|---|
| Source changes | Selected when a note starts. |
| Sample playback settings | Captured when a note starts. |
| Granular settings | Shape subsequent grains; position remains live. |
| Oscillator waveform changes | Applied at a cycle boundary. |
| Feedback amounts and TUNE | Glide over 10 ms. A new note starts with a clear loop, except a LEGATO step or a sequencer slide, where the same voice glides on and keeps its ringing. With → DELAY on, a note rings on after its envelope ends and fades out before the voice is freed; its voice light goes out when the envelope ends (v1.14.0). |
| CHOP pattern, depths and COMB | Applied at a cycle boundary; OVERTONE glides over 10 ms. |
| Ring MIX and FM INDEX | Glide over 10 ms; at 0 the stage is skipped. The carrier keeps its phase from note to note. |
| Chorus | MIX glides over 20 ms, RATE over 50 ms, DEPTH over 200 ms; switched on, it fills its delay lines for 25 ms before fading in, so it never replays old sound. At MIX 0 it is skipped (v1.15.0). |
| Reverb | MIX glides linearly over 20 ms and adds the room to the sound (output = sound + MIX × room); at MIX 0 it is skipped, so the output is exactly the sound. The reported tail is twice the decay time (0.4 s at SIZE 0% to 6 s at 100%) plus 0.1 s. |
| Echo | FEEDBACK, TONE, MIX and the PING-PONG routing glide over 20 ms; a new time (knob or tempo) glides over about 50 ms, at most an octave up in pitch while it does. Switched on again, its old repeats are cleared. The reported tail follows FEEDBACK and the time (with SYNC, at the slowest tempo, 40 BPM). At MIX 0 it is skipped (v1.15.0). |
| Pitch envelope | AMOUNT and DECAY are read when a note starts; a new note restarts it, a LEGATO note or a SLIDE step does not. Worked out exactly every 8 samples and in a straight line (in semitones) between. At AMOUNT 0 it is skipped (v1.15.0). |
| CHARACTER | MIX and a change of set crossfade over 10 ms; at MIX 0 the stage is skipped and no latency is reported, above 0 it reports 60 samples. |
| Filter cutoff, resonance, drive, gain, and panning | Smoothed to reduce abrupt changes. |
| Filter mode | Crossfaded over 10 ms. |
| LFO | One for the whole instrument, free-running; shape changes crossfade over 10 ms, depths glide over 20 ms, and jumps are smoothed over 2 ms. Bar divisions follow the host's time signature. |
| Aftertouch | Channel pressure and each key's polyphonic pressure are read at their exact sample; a voice uses the larger, glided over 20 ms. AT → AMP is 1 − depth × (1 − pressure), never above 1. Each route at 0 is skipped (v1.16.2). |
| CHORD | A key's note-on becomes the chord's note-ons at the same sample; the newest key wins and its note-off ends the chord. Keyboard notes only, unless STEPS is lit (v1.16.2). With SCALE on, a fixed type whose chord has a note outside the scale plays nothing. |
| ARP (v1.18.3) | Keys feed the arpeggiator, not the synth; note-offs always pass. Keys and steps are applied in sample order, so a key pressed one sample before a step counts for that step, and the output is the same at any block size. Random uses a seeded generator. |
| MIDI learn | A learnt controller moves its control as host automation would, at the block it arrives in (v1.16.2). |
| Grain spreads (v1.16.5) | SIZE SPREAD and PAN SPREAD draw a number for each new grain only while above 0; at 0 the random generator is not called, so the grains come exactly as in v1.16.2. Each grain's pan is its offset around the voice's own place through the voice's constant-power law. |
| Stereo cloud (v1.16.5) | Used only while PAN SPREAD is above 0, and until the cloud's last grains end after it: the cloud is rendered as mid and side, the side through a copy of the voice's gain, ring and filter. The → DELAY comb's return and a fading Sample note stay in the centre. When the cloud ends (also when its voice is taken for a note on another source) the voice's own pan returns over 20 ms. |
| FREEZE and SCAN SYNC (v1.16.5) | FREEZE stops the head's scan; POS still moves it. With SCAN SYNC the head crosses the whole sample in the chosen division of the host's tempo, and with a host playing restarts on each bar line (every cycle for 2 and 4 bars). |
| Step chance (v1.16.5) | One draw, from a xorshift generator, each time a step that is on and below 100% comes round; none for a step at 100% or off. The generator is seeded from a fixed constant and the transport's start position in samples whenever playback starts or jumps. A skipped step sends no note and ends a tie or slide into it. |
| LFO FEEDBACK (v1.16.5) | Each feedback route's amount is multiplied by 1 + LFO × the knob (never below 0) and held to the route's range; a route at 0 stays skipped. At 0 the multiplication is not made. |
| Pitch bend and mod wheel | Read from the incoming MIDI at their exact sample, for every sounding voice; the bend glides over 5 ms, the wheel over 20 ms. |
| Voices limit | New notes use only the first N voices; voices above the limit finish their notes. Below 16, a full pool steals the oldest voice on the same note, else the oldest released, else the oldest. |
| GLIDE | Even in pitch (octaves), the same time for any interval; latched by each note that glides. A voice's first note does not glide. |
| LEGATO and slides | The sounding voice takes the new note: pitch glides, envelopes, source and velocity carry on. |
| HOLD | Keyboard note-offs are kept back while it is on and sent together, at the start of a block, when it goes off. |
| Internal clock | Counted in samples since the last tempo change, so it does not drift, even with one-sample blocks. |
| Sequencer events | Scheduled at sample offsets and rendered at their MIDI event positions; the pattern wraps after LENGTH steps, while swing follows the step's position in time. |
| Presets | A `.neonpreset` file is a session; loading one goes through the same checks as restoring a session. |
| Random / granular variation | Seeded for reproducible renders from the same reset state and event sequence. |
| Imported sample audio | Prepared mono audio; original file is not modified. |

These details follow the [voice allocator](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/PlayingSynthesiser.h) and its [voice limit](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/VoiceAllocator.h), the [MIDI router](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/MidiRouter.cpp) (HOLD and the internal clock), [sequencer](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/sequencer/StepSequencer.h), [presets](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/state/PresetManager.h), the [voice engine](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthVoice.h), [modulation](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/dsp/Modulation.h), [LFO](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/dsp/Lfo.h), [processor](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/plugin/NeonSynthProcessor.cpp), [grain engine](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/dsp/GrainCloud.h), and [sample preparation](https://github.com/kv244/NeonSynth/blob/v1.18.3/src/state/SampleData.h).

### Parameter reference

Every control a host can automate, in the order the plugin lists them: the number is its place in that list. **In the window** is where the control is and how it is labelled; **Host name** is what a DAW shows in its automation lanes; **ID** is the name stored in sessions and presets; **pedalboard** is the name a Python script uses with [pedalboard](https://github.com/spotify/pedalboard) (as `test_midi.py` does). Range and default are the values the plugin stores; a range of 0–1 is shown in the window as 0–100%. **Sources** says which sources a control acts on; "All" means every source. New parameters are only ever added at the end, so the numbers do not change between releases.

The table is written by `docs/build_parameter_reference.py` from `tests/parameter-layout.txt`, the list the parameter layout test writes from the code and checks on every build, and the integrity check fails if a parameter has no row.

<!-- parameter-reference:start (written by docs/build_parameter_reference.py; do not edit by hand) -->

| # | In the window | Host name | ID | pedalboard | Range | Default | Unit | Sources |
|---|---|---|---|---|---|---|---|---|
| 0 | SOURCE: waveform menu | Waveform | `waveform` | `waveform` | Sine, Square, Triangle, Sawtooth | Sine | choice | Oscillator |
| 1 | FILTER: CUTOFF | Cutoff | `cutoff` | `cutoff` | 20 to 20000 | 2000 | Hz | All |
| 2 | FILTER: ON | Filter Enabled | `filterEnabled` | `filter_enabled` | off / on | on | on/off | All |
| 3 | ENVELOPE (AMP): ATTACK | Attack | `attack` | `attack` | 0.001 to 5 | 0.01 | s | All |
| 4 | ENVELOPE (AMP): DECAY | Decay | `decay` | `decay` | 0.001 to 5 | 0.1 | s | All |
| 5 | ENVELOPE (AMP): SUSTAIN | Sustain | `sustain` | `sustain` | 0 to 1 | 0.7 | 0–1, shown as % | All |
| 6 | ENVELOPE (AMP): RELEASE | Release | `release` | `release` | 0.001 to 10 | 0.3 | s | All |
| 7 | OUTPUT: GAIN | Output Gain | `gain` | `output_gain_db` | −48 to 6 | 0 | dB | All |
| 8 | OUTPUT: WIDTH | Stereo Width | `width` | `stereo_width` | 0 to 1 | 0.6 | 0–1, shown as % | All |
| 9 | SEQUENCER: RUN | Sequencer On | `seqOn` | `sequencer_on` | off / on | off | on/off | All |
| 10 | SEQUENCER: SYNC | Sequencer Sync | `seqSync` | `sequencer_sync` | off / on | on | on/off | All |
| 11 | SEQUENCER: TEMPO | Sequencer Tempo | `seqTempo` | `sequencer_tempo` | 40 to 240 | 120 | BPM | All |
| 12 | SEQUENCER: Rate | Sequencer Rate | `seqRate` | `sequencer_rate` | 1/8, 1/16, 1/32, 1/8T, 1/16T | 1/16 | choice | All |
| 13 | SEQUENCER: SWING | Sequencer Swing | `seqSwing` | `sequencer_swing` | 0 to 1 | 0 | 0–1, shown as % | All |
| 14 | SEQUENCER: GATE | Sequencer Gate | `seqGate` | `sequencer_gate` | 0.05 to 1 | 0.5 | fraction of a step, shown as % | All |
| 15 | SEQUENCER: keyboard mode (Layer, Replace, Transpose) | Sequencer Mode | `seqMode` | `sequencer_mode` | Layer, Replace, Transpose | Layer | choice | All |
| 16 | SOURCE: Source menu | Source | `source` | `source` | Oscillator, Sample, Granular, Random | Oscillator | choice | All |
| 17 | SOURCE: ROOT | Sample Root | `smpRoot` | `sample_root` | 0 to 127 | 60 | MIDI note | Sample, Granular |
| 18 | SOURCE (Sample): START | Sample Start | `smpStart` | `sample_start` | 0 to 1 | 0 | 0–1, shown as % | Sample |
| 19 | SOURCE (Sample): loop menu | Sample Loop | `smpLoop` | `sample_loop` | One-shot, Loop, Loop until release | Loop | choice | Sample |
| 20 | SOURCE (Sample): L.START | Sample Loop Start | `smpLoopStart` | `sample_loop_start` | 0 to 1 | 0 | 0–1, shown as % | Sample |
| 21 | SOURCE (Sample): L.END | Sample Loop End | `smpLoopEnd` | `sample_loop_end` | 0 to 1 | 1 | 0–1, shown as % | Sample |
| 22 | SOURCE (Sample): XFADE | Sample Crossfade | `smpXfade` | `sample_crossfade` | 5 to 50 | 10 | ms | Sample |
| 23 | SOURCE (Granular): POS | Grain Position | `grPos` | `grain_position` | 0 to 1 | 0.5 | 0–1, shown as % | Granular |
| 24 | SOURCE (Granular): SCAN | Grain Scan | `grScan` | `grain_scan` | −2 to 2 | 0 | × the sample's speed | Granular |
| 25 | SOURCE (Granular): SIZE | Grain Size | `grSize` | `grain_size` | 5 to 500 | 80 | ms | Granular |
| 26 | SOURCE (Granular): DENS | Grain Density | `grDensity` | `grain_density` | 1 to 200 | 30 | grains per second | Granular |
| 27 | SOURCE (Granular): SPRAY | Grain Spray | `grSpray` | `grain_spray` | 0 to 1 | 0.1 | 0–1, shown as % | Granular |
| 28 | SOURCE (Granular): JITTER | Grain Pitch Jitter | `grJitter` | `grain_pitch_jitter` | 0 to 100 | 0 | cents | Granular |
| 29 | SOURCE (SHAPE): OVERTONE | Chop Overtone | `chopOvertone` | `chop_overtone` | 0 to 200 | 0 | % | Oscillator, Random |
| 30 | SOURCE (SHAPE): COMB | Chop Comb | `chopComb` | `chop_comb` | 1 to 32 | 1 | × | Oscillator, Random |
| 31 | SOURCE (SHAPE): NOISE | Noise | `noiseLevel` | `noise` | 0 to 100 | 0 | % | Oscillator, Random |
| 32 | SOURCE (SHAPE): DRIVE | Fold Drive | `foldDrive` | `fold_drive` | 1 to 10 | 3 | drive | Oscillator, Random |
| 33 | SOURCE (SHAPE): FOLD | Fold Mix | `foldMix` | `fold_mix` | 0 to 100 | 0 | % | Oscillator, Random |
| 34 | FILTER: mode menu | Filter Mode | `filterMode` | `filter_mode` | Low-pass, High-pass, Band-pass, Notch | Low-pass | choice | All |
| 35 | FILTER: RES | Filter Resonance | `filterRes` | `filter_resonance` | 0 to 100 | 0 | % | All |
| 36 | FILTER: DRIVE | Filter Drive | `filterDrive` | `filter_drive` | 0 to 100 | 0 | % | All |
| 37 | FILTER: ENV | Filter Env Amount | `filterEnvAmt` | `filter_env_amount` | −5 to 5 | 0 | octaves | All |
| 38 | ENVELOPE (FILTER): ATTACK | Filter Attack | `filterAttack` | `filter_attack` | 0.001 to 5 | 0.01 | s | All |
| 39 | ENVELOPE (FILTER): DECAY | Filter Decay | `filterDecay` | `filter_decay` | 0.001 to 5 | 0.3 | s | All |
| 40 | ENVELOPE (FILTER): SUSTAIN | Filter Sustain | `filterSustain` | `filter_sustain` | 0 to 1 | 0.5 | 0–1, shown as % | All |
| 41 | ENVELOPE (FILTER): RELEASE | Filter Release | `filterRelease` | `filter_release` | 0.001 to 10 | 0.3 | s | All |
| 42 | FILTER: VEL | Filter Velocity | `filterVel` | `filter_velocity` | 0 to 4 | 0 | octaves | All |
| 43 | MODULATION (LFO): shape menu | LFO Shape | `lfoShape` | `lfo_shape` | Sine, Triangle, Square, Saw, Random | Sine | choice | All |
| 44 | MODULATION (LFO): RATE | LFO Rate | `lfoRate` | `lfo_rate` | 0.02 to 20 | 1 | Hz | All |
| 45 | MODULATION (LFO): SYNC | LFO Sync | `lfoSync` | `lfo_sync` | off / on | off | on/off | All |
| 46 | MODULATION (LFO): RATE, as a note length with SYNC on | LFO Division | `lfoDivision` | `lfo_division` | 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8, 1/16, 1/8T, 1/16T | 1/4 | choice | All |
| 47 | MODULATION (LFO): PITCH | LFO Pitch | `lfoPitch` | `lfo_pitch` | −12 to 12 | 0 | semitones | All |
| 48 | MODULATION (LFO): CUTOFF | LFO Cutoff | `lfoCutoff` | `lfo_cutoff` | −5 to 5 | 0 | octaves | All |
| 49 | MODULATION (LFO): AMP | LFO Amp | `lfoAmp` | `lfo_amp` | 0 to 100 | 0 | % | All |
| 50 | MODULATION: BEND | Pitch Bend Range | `bendRange` | `pitch_bend_range` | 0 to 24 | 2 | semitones | All |
| 51 | MODULATION: VIBRATO (mod wheel) | Vibrato Depth | `vibrato` | `vibrato_depth` | 0 to 100 | 30 | cents | All |
| 52 | Header: voice lights (click to set) | Voices | `voiceCount` | `voices` | 1 to 16 | 16 | voices | All |
| 53 | Header: HOLD | Hold | `hold` | `hold` | off / on | off | on/off | All |
| 54 | MODULATION: GLIDE | Glide | `glide` | `glide` | 0 to 2000 | 0 | ms | All |
| 55 | MODULATION: LEGATO | Legato | `legato` | `legato` | off / on | off | on/off | All |
| 56 | SEQUENCER: LENGTH | Sequencer Length | `seqLength` | `sequencer_length` | 1 to 16 | 16 | steps | All |
| 57 | SEQUENCER: KEY | Key | `seqKey` | `key` | C, C#, D, D#, E, F, F#, G, G#, A, A#, B | C | choice | All |
| 58 | SEQUENCER: SCALE | Scale | `seqScale` | `scale` | Off, Major, Dorian, Phrygian, Lydian, Mixolydian, Natural minor, Locrian, Harmonic minor, Major pentatonic, Minor pentatonic, Blues, Whole tone | Off | choice | All |
| 59 | SOURCE: NAIVE | Naive | `naive` | `naive` | off / on | off | on/off | Oscillator, Random |
| 60 | SOURCE: CUSTOM | Custom | `custom` | `custom` | off / on | off | on/off | Oscillator |
| 61 | SOURCE: HARMONICS (with CUSTOM) | Harmonics | `harmonics` | `harmonics` | 1 to 32 | 32 | harmonics | Oscillator |
| 62 | SOURCE (RING): RATIO | Ring Ratio | `ringRatio` | `ring_ratio` | 0.5 to 8 | 1 | × the note's pitch | All |
| 63 | SOURCE (RING): HZ | Ring Hz | `ringHz` | `ring_hz` | 1 to 5000 | 440 | Hz | All |
| 64 | SOURCE (RING): TRACK | Ring Track | `ringTrack` | `ring_track` | off / on | on | on/off | All |
| 65 | SOURCE (RING): MIX | Ring Mix | `ringMix` | `ring_mix` | 0 to 100 | 0 | % | All |
| 66 | SOURCE (RING): INDEX | FM Index | `fmIndex` | `fm_index` | 0 to 10 | 0 | radians | Oscillator, Random |
| 67 | OUTPUT: CHARACTER menu | Character | `characterType` | `character` | Analog Warmth, Tape Slap, Glass Harmonic, Metallic Klang, Sub Octave, Bitecrusher | Analog Warmth | choice | All |
| 68 | OUTPUT: CHARACTER MIX | Character Mix | `characterMix` | `character_mix` | 0 to 100 | 0 | % | All |
| 69 | FEEDBACK page: → PITCH | Feedback Pitch | `fbPitch` | `feedback_pitch` | −100 to 100 | 0 | % | Oscillator, Random |
| 70 | FEEDBACK page: → FOLD | Feedback Fold | `fbFold` | `feedback_fold` | −100 to 100 | 0 | % | Oscillator, Random |
| 71 | FEEDBACK page: → DELAY | Feedback Delay | `fbDelay` | `feedback_delay` | −98 to 98 | 0 | % | All |
| 72 | FEEDBACK page: TUNE | Feedback Tune | `fbTune` | `feedback_tune` | 0.25 to 4 | 1 | × the note's period | All |
| 73 | FX page: CHORUS RATE | Chorus Rate | `chorusRate` | `chorus_rate` | 0.05 to 5 | 0.6 | Hz | All |
| 74 | FX page: CHORUS DEPTH | Chorus Depth | `chorusDepth` | `chorus_depth` | 0 to 100 | 50 | % | All |
| 75 | FX page: CHORUS MIX | Chorus Mix | `chorusMix` | `chorus_mix` | 0 to 100 | 0 | % | All |
| 76 | FX page: ECHO SYNC | Echo Sync | `echoSync` | `echo_sync` | off / on | on | on/off | All |
| 77 | FX page: ECHO TIME, as a note length with SYNC on | Echo Division | `echoDivision` | `echo_division` | 1/2, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16 | 1/8. | choice | All |
| 78 | FX page: ECHO TIME | Echo Time | `echoTime` | `echo_time` | 1 to 2000 | 350 | ms | All |
| 79 | FX page: ECHO FEEDBACK | Echo Feedback | `echoFeedback` | `echo_feedback` | 0 to 95 | 35 | % | All |
| 80 | FX page: ECHO TONE | Echo Tone | `echoTone` | `echo_tone` | 500 to 20000 | 6000 | Hz | All |
| 81 | FX page: ECHO PING-PONG | Echo Ping-Pong | `echoPingPong` | `echo_ping_pong` | off / on | on | on/off | All |
| 82 | FX page: ECHO MIX | Echo Mix | `echoMix` | `echo_mix` | 0 to 100 | 0 | % | All |
| 83 | ENVELOPE (PITCH): AMOUNT | Pitch Env Amount | `pitchEnvAmount` | `pitch_env_amount` | −48 to 48 | 0 | semitones | All |
| 84 | ENVELOPE (PITCH): DECAY | Pitch Env Decay | `pitchEnvDecay` | `pitch_env_decay` | 1 to 5000 | 100 | ms | All |
| 85 | FX page: REVERB SIZE | Reverb Size | `reverbSize` | `reverb_size` | 0 to 100 | 50 | % | All |
| 86 | FX page: REVERB DAMPING | Reverb Damping | `reverbDamping` | `reverb_damping` | 0 to 100 | 40 | % | All |
| 87 | FX page: REVERB MIX | Reverb Mix | `reverbMix` | `reverb_mix` | 0 to 100 | 0 | % | All |
| 88 | ENVELOPE (AMP): VEL | Amp Velocity | `ampVel` | `amp_velocity` | 0 to 100 | 100 | % | All |
| 89 | SOURCE (RING): VEL, beside INDEX | FM Velocity | `fmVel` | `fm_velocity` | −10 to 10 | 0 | radians | Oscillator, Random |
| 90 | SOURCE (SHAPE): VEL, beside DRIVE | Fold Velocity | `foldVel` | `fold_velocity` | −9 to 9 | 0 | drive | Oscillator, Random |
| 91 | ENVELOPE (PITCH): VEL, beside AMOUNT | Pitch Velocity | `pitchVel` | `pitch_velocity` | −48 to 48 | 0 | semitones | All |
| 92 | FEEDBACK page: VEL | Feedback Velocity | `feedbackVel` | `feedback_velocity` | −100 to 100 | 0 | % | All |
| 93 | MODULATION (TOUCH): AT → CUTOFF | AT Cutoff | `atCutoff` | `at_cutoff` | −5 to 5 | 0 | octaves | All |
| 94 | MODULATION (TOUCH): AT → AMP | AT Amp | `atAmp` | `at_amp` | 0 to 100 | 0 | % | All |
| 95 | MODULATION (TOUCH): AT → VIBRATO | AT Vibrato | `atVibrato` | `at_vibrato` | 0 to 100 | 0 | cents | All |
| 96 | SEQUENCER: CHORD menu | Chord | `chord` | `chord` | Off, Diatonic, Major triad, Minor triad, Dim triad, Aug triad, Sus2, Sus4, Dom 7, Major 7, Minor 7, Min7b5, Dim 7, Add 9 | Off | choice | All |
| 97 | GRAIN page: SIZE SPREAD | Grain Size Spread | `grSizeSpread` | `grain_size_spread` | 0 to 100 | 0 | % | Granular |
| 98 | GRAIN page: PAN SPREAD | Grain Pan Spread | `grPanSpread` | `grain_pan_spread` | 0 to 100 | 0 | % | Granular |
| 99 | GRAIN page: FREEZE | Grain Freeze | `grFreeze` | `grain_freeze` | off / on | off | on/off | Granular |
| 100 | GRAIN page: SCAN SYNC | Grain Scan Sync | `grScanSync` | `grain_scan_sync` | off / on | off | on/off | Granular |
| 101 | FEEDBACK page: LFO FEEDBACK | LFO Feedback | `lfoFeedback` | `lfo_feedback` | −100 to 100 | 0 | % | All |
| 102 | SEQUENCER: STEPS, beside CHORD | Chord Steps | `chordSteps` | `chord_steps` | off / on | off | on/off | All |
| 103 | SEQUENCER: ARP menu | Arp | `arp` | `arp` | Off, Up, Down, Up-Down, Down-Up, As played, Random | Off | choice | All |
| 104 | SEQUENCER: ARP OCT menu | Arp Octaves | `arpOct` | `arp_octaves` | 1 to 4 | 1 | octaves | All |

<!-- parameter-reference:end -->

Some controls are not host parameters. They are saved with the session, but a DAW cannot automate them and MIDI learn cannot reach them:

- the step pattern: each step's note, on/off, velocity, TIE, SLIDE and chance;
- the SHAPE strip's CHOP pattern and its drawn depths;
- the HARMONICS view's levels and phases, and the drawn cycle of DRAW;
- the loaded sample;
- the MIDI learn mappings;
- view settings: the page shown (PLAY, FEEDBACK, FX, GRAIN), the SOURCE panel's and the MODULATION panel's tab, SCOPE / SPECTRUM / HARMONICS, SCANLINES and [CODE].

### Keyboard and mouse shortcuts

Every shortcut and gesture in one place, gathered from the chapters that explain them. Keyboard shortcuts work while NeonSynth's window has the keyboard: in a DAW, click the plugin window first, because many DAWs keep keys for themselves. On a Mac, Cmd stands for Ctrl.

**Keyboard**

| Keys | What they do | See |
|---|---|---|
| Ctrl+1, Ctrl+2, Ctrl+3, Ctrl+4 | Show the PLAY, FEEDBACK, FX or GRAIN page. | [Pages](#pages-play-feedback-fx-and-grain) |
| Ctrl+Z | Undo the last pattern edit (up to 32). Some DAWs keep Ctrl+Z for their own undo; use **UNDO** there. | [Pattern tools and UNDO](#pattern-tools-and-undo) |
| Q W E R T Y U I | While held, play steps 1 to 8 at their note and velocity. | [Step keys](#try-the-steps-on-the-computer-keyboard-step-keys) |
| A S D F G H J K | While held, play steps 9 to 16. | [Step keys](#try-the-steps-on-the-computer-keyboard-step-keys) |
| Esc | Cancel a MIDI learn that is waiting for a controller. | [MIDI learn](#midi-learn-map-a-knob-to-a-control) |
| Esc | Close the code panel. | [The code panel](#the-code-panel-the-c-behind-a-control) |
| Enter / Esc | In the preset SAVE window: save, or cancel. | [Save your own](#save-your-own) |
| Return | In the recorder's save dialog: save the take. Esc does nothing there; use DISCARD. | [Record what you play](#record-what-you-play-standalone) |
| F11 | In the visualizer's window: fill the screen, or come back. | [The visualizer](#the-visualizer-standalone) |
| Esc | In the visualizer filling a screen: come back to the window. | [The visualizer](#the-visualizer-standalone) |

The step keys play in the synth's window, not in the visualizer's. Keys held with Ctrl, Alt or Cmd do not play steps, and while a text field has the keyboard (a preset name) letters go into it.

**Mouse, everywhere**

| Gesture | What it does | See |
|---|---|---|
| Drag a knob or slider | Changes its value. | |
| Mouse wheel over a knob or slider | Nudges its value. | |
| Move any control that has code behind it | Shows the code panel over the display until you press Esc or click its x; turn the wheel over it to scroll through the source file, and click its link to open the lines on GitHub. **[CODE]** switches it off. | [The code panel](#the-code-panel-the-c-behind-a-control) |
| Click **[A]** or **[B]** | Hear that version of the sound; the first click on B copies the sound into B. | [A/B compare](#ab-compare-two-versions-of-the-sound) |
| Right-click **[A]**, **[B]** or the copy button | Opens Copy A to B, Copy B to A and Clear B. | [A/B compare](#ab-compare-two-versions-of-the-sound) |
| Click **[SLOW]** on the SCOPE | Draws the heard cycle in slow motion, with PAUSE, STEP, PIN and RATE. | [SLOW](#slow-the-scope-in-slow-motion) |
| Right-click any control | Opens its MIDI learn menu: LEARN, FORGET, Load MiniLab 3 map and Forget all. | [MIDI learn](#midi-learn-map-a-knob-to-a-control) |
| Double-click the GAIN fader | Returns it to 0 dB. | [Gain and stereo width](#gain-and-stereo-width) |
| Click the heart in the preset bar | Marks or unmarks the current preset as a favourite. Disabled until a preset is loaded. | [Favourites](#favourites) |
| Double-click a knob that has a neutral setting | Returns it there: each VEL knob (AMP VEL to 100%, the others to 0), the PITCH tab's AMOUNT (0), the three AT knobs (0), the GRAIN page's knobs (0), LFO FEEDBACK (0) and TUNE (1). Other knobs have no double-click. | |
| Drag the resize corner | Sets the window from 75% to 150%. | [Window size](#window-size) |

**Mouse, in a view**

| Where | Gesture | What it does |
|---|---|---|
| Step grid | Click a step | Switches it on or off (with ENTER on, chooses where entry starts). |
| Step grid | Drag up or down | Changes the note, by semitone, or by scale note with a scale on. |
| Step grid | Drag the velocity bar, Shift-drag or right-drag | Changes the velocity. |
| Step grid | Alt-drag, or Ctrl-drag | Changes the step's chance to play (v1.16.5). |
| Step grid | Mouse wheel; with Shift; with Alt or Ctrl | Note by one; velocity by 4; chance by 5. |
| Step grid | Click TIE or SLD | Switches the tie or slide. |
| SHAPE strip | Click a step; drag; double-click | Chops the step; draws CHOP depths; back to every second step chopped. |
| SHAPE strip, CUSTOM and DRAW on | Drag; double-click | Draws one cycle; clears the drawing. |
| HARMONICS view | Drag a bar, or across several; double-click a bar | Sets their levels; sets that bar to 0. |
| ENVELOPE graph (AMP, FILTER) | Drag a point; double-click a point | Changes the time or level; resets it. |
| ENVELOPE graph (PITCH) | Drag the square point up or down, the round one left or right; double-click | AMOUNT; DECAY; resets the point. |
| GRAIN page view | Drag | Moves the head to the pointer (POS follows). |
| FEEDBACK page, TUNE | Drag or wheel; with Shift | Snaps to whole and half ratios (the wheel in bigger steps); any ratio, in fine steps. |
| Voice lights | Click a light | Sets how many voices can play. |
| The window | Drop an audio file anywhere on it | Loads it as the sample. |
| Visualizer (Standalone) | Double-click | Fills the screen, or comes back to the window. |

### Optional MIDI diagnostics

Launch the standalone application with `--midilog`, or set `NEONSYNTH_MIDILOG` before starting a host, to log received MIDI messages. Use an absolute path to avoid uncertainty about the working directory; logging is a diagnostic facility, not an audio recorder (see [MIDI Logging](DEVELOPMENT.md#midi-logging) in the developer notes).

```powershell
& "C:\Program Files\NeonResearch\NeonSynth\NeonSynth.exe" --midilog "C:\Users\YourName\Documents\NeonSynth-midi.log"
```

The included `log_to_midi.py` utility converts a captured text log into a MIDI file, while `test_midi.py` can render demonstration audio when its optional dependencies are installed. These are developer/support tools rather than controls in the instrument editor.

### Building from source

The repository specifies C++20, CMake 3.22 or newer, and JUCE 9.0.7. Since v1.11.1 you do not need to download JUCE yourself: when you do not name a copy, CMake fetches JUCE 9.0.7 from GitHub the first time you configure (this needs git and a network connection). A copy you already have can still be named with `-DJUCE_DIR`. Follow the [build instructions](../README.md#building) when setting up your development environment.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Use the repository's build instructions for platform dependencies and optional tests. The supplied Windows release should not be taken as evidence that prebuilt macOS or Linux installers are available.

### Reporting a reproducible problem

Record the application version, operating system, standalone/DAW context, audio sample rate and buffer size, selected source, RUN/SYNC/mode settings, and a short sequence of actions that reproduces the issue. For sample problems, include the file format, length, channel count, displayed status message, and whether it fails on first load or after reopening a saved session.

Keep a copy of the project and source sample before experimenting with a workaround. A small reproducible example is more useful than a screenshot of unexplained silence.

### Manual history

This manual is for v1.18. The manual carries the version of the release it ships with, with no separate edition number; the full history of changes is in the [CHANGELOG](https://github.com/kv244/NeonSynth/blob/master/CHANGELOG.md).

| Release | What the manual added |
|---|---|
| v1.18.4 | The visualizer section with Figure 25 and its note on flashing, and one sound-design recipe |
| v1.18.3 | Julian's introduction, [Why I made NeonSynth](#why-i-made-neonsynth); the arpeggiator section and its listening exercise, three arpeggiator recipes, the arpeggiator entries in the window table, the sequencer, CHORD, HOLD and Troubleshooting, and the silent-step mark |
| v1.18.2 "Harmonies" | The chord names in the header line, the amber voice lights, FIND, scale-only chords and the greyed CHORD types, the CHORD menu's new labels and the Key and Scale host names, 20 more factory presets (104 to 123) and four recipes; Figure 10 labelled as history, the repository links moved to the current release, the two older recipes that set a fixed CHORD with SCALE on corrected, fixed-CHORD presets loading with SCALE off, and one typeface with the book; the limits presets and Figure 24; A/B compare, the recorder, SLOW, the new places of HOLD and SCANLINES, three recipes and the factory presets 136 to 143 |
| v1.18.0 "Show me the code" | The code panel section with Figure 23, the [CODE] switch in the display's tab row and the shortcuts, the two code presets (102 and 103), the update check and the installer's not-code-signed notice, the (regular), (unusual) and (advanced) feature tags, and the pointers to Volume 2's Chapter 21 and Table M3.1 |
| v1.17.3 "Heard" | The SHAPE strip's second line, HEARD, with its legend, Figure 22, a listening exercise, two recipes, the scope's caption, and the HEARD and SCOPE markers in Figures 10 and 20 |
| v1.17.2 | Favourite presets: the heart in the preset bar, the FAVOURITES menu section and Favourites only; a print layout for the PDF: each chapter starts on a new right-hand page, and the Contents give page numbers |
| v1.17.1 "Upkeep" | Quick help reduced to "? opens this manual"; the Esc row of the shortcuts table points to MIDI learn only; the header and Figure 1 captions name the ? button as opening the manual; the companion book is now one book, The DSP Behind NeonSynth |
| v1.17 "The factory library" | The 41 new factory presets, CHORD STEPS and their sound-design recipes |
| v1.16.5 "Movement" | The GRAIN page, step chance and LFO FEEDBACK; later a parameter reference, a signal-flow overview, a shortcuts table, an accessibility note, a fuller contents list, new captures of the window and the GRAIN page |
| v1.15.1 to v1.16.2 | The reverb (v1.15.1); velocity and the step keys (v1.16.1); aftertouch, CHORD and MIDI learn (v1.16.2) |
| v1.15.0 "Space" | The chorus and the echo on the FX page, and the pitch envelope |
| v1.14.0 "Feedback" | The feedback loop and the FEEDBACK page |
| v1.13.0 "Sidebands and memory" | RING, FM and CHARACTER |
| v1.12.0 "Fourier" | CUSTOM, NAIVE, DRAW and the HARMONICS view |
| v1.11.0 "Playing" | Presets, HOLD, GLIDE, LEGATO and the pattern row |

<p class="fineprint"><strong>Licence.</strong> Copyright © 2026 Razvan Julian Petrescu. NeonSynth is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License, version 3 only (SPDX: AGPL-3.0-only), as published by the Free Software Foundation (<a href="https://github.com/kv244/NeonSynth/blob/v1.18.3/LICENSE">LICENSE</a>). This manual is part of the NeonSynth source repository and is distributed under the same licence. If you distribute NeonSynth or a program built from it, the licence requires you to make its complete corresponding source available under the same terms; the repository at the release's tag is that source for the official releases. NeonSynth is built on <a href="https://juce.com">JUCE</a>, used under JUCE's AGPLv3 option. The two fonts compiled into the plugin, VT323 and IBM Plex Mono, are under the SIL Open Font License 1.1; their licences are installed next to the plugin. Releases up to and including v1.3.0 were published under the MIT license; from v1.4.0 the project is licensed under the AGPLv3.</p>

<p class="fineprint"><strong>Third-party code.</strong> CHARACTER's kernel sets and its pruned Volterra filter (v1.13.0, src/dsp/Volterra.h) are adapted from VolterraFilter, Copyright © 2026 Razvan Julian Petrescu, under the MIT License: Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software. THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.</p>

<p class="fineprint"><strong>No warranty.</strong> As sections 15 and 16 of the licence set out, NeonSynth and this manual are provided “as is”, without warranty of any kind, express or implied, including the implied warranties of merchantability and fitness for a particular purpose, to the extent permitted by applicable law. The entire risk as to their quality and performance is with you. Unless required by applicable law or agreed to in writing, no copyright holder or other party who modifies or conveys the program is liable to you for damages, including any general, special, incidental or consequential damages (such as loss of data, damage to equipment or hearing) arising out of the use of or inability to use the program, even if advised of the possibility of such damages. The licence's own text is the binding version. Audio software can produce sudden loud sounds: keep monitoring levels low while experimenting.</p>
