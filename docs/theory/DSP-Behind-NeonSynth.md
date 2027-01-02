<!-- NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu. SPDX-License-Identifier: AGPL-3.0-only.
     Source of "The DSP Behind NeonSynth". Build the PDF with: python docs/theory/build_book.py
     Maths is LaTeX: $...$ inline, and $$ ... $$ blocks on lines of their own for display equations;
     a label after the opening $$, as in (eq:phase), numbers a display equation within its chapter,
     and \eqref{} with that label cites it.
     build_book.py prints the maths as MathML (pandoc). Diagrams and pseudocode are ```text blocks. -->

<div class="titleblock" markdown="1">

![NeonSynth: architecture, signal flow, verification](images/banner.svg)

# The DSP Behind NeonSynth

*A companion textbook for sound designers, synthesists and programmers, with the Mathematical Compendium*

**Volume 2 of the NeonSynth documentation, for programmers.** Volume 1, the [NeonSynth User Manual](../NeonSynth-User-Manual.md), is for sound designers and synthesists: it says what each control does.

Edition v1.18.4 • 9 January 2027 • Target instrument: NeonSynth v1.18.4<br>
A project by NeonResearch • [www.neonresearch.id](https://www.neonresearch.id/)

</div>

## Why I made NeonSynth

During COVID I felt a desperate need to learn something, just to stay sane. I had a background in traditional software development and a long-standing interest in music, so I decided to try my hand at synthesis, with both hardware and soft synths. It wasn't long before I learned that this isn't as easy as it sounds.

The amount of learning is staggering. There is music theory, but there is also digital signal processing (DSP), the maths behind it, and programming frameworks such as JUCE. So I set out on a journey that took a couple of years: a lot of reading about DSP and music, a lot of playing with real synths and MIDI, and in the end I was coding my own filters. Then I thought: why not try something bigger, something that would teach me sound programming from end to end?

That is what brought me to NeonSynth. It is AI-assisted, and given how much there is to learn, I couldn't have accomplished as much in just a few months without that help. But it is not 100% vibe coded: you need to know what you are asking for, and some real thinking went into what you find here.

First and foremost, this is a learning synth. Its purpose is to learn how synthesis is done in code, and to learn JUCE as well: DSP, real-time programming and some advanced C++.

It literally shows you the code it is running, but it is not a toy. It makes some impressive sounds, and it has advanced features, such as the Volterra stage behind CHARACTER, that you rarely find even in established soft synths.

I'm opening it to anybody who wants to play with it, and to anybody who wants to learn sound programming. It's free, and it will always be free. It also comes with solid manuals, which you can download. The synth, its code, the manuals and the DSP explanations together are the theoretical minimum: what you need to start writing your own software that produces, mixes and synthesizes sound.

It's been a fun journey, and I hope you enjoy it as much as I did.

<img src="../images/signature.png" alt="Julian's signature" width="220">

**Julian**<br>
*June - December 2026, Bangkok/Singapore/Bucharest*

## Scope and verification

This book connects NeonSynth's controls, sounds, mathematics, implementation, and tests. It covers the four sources, waveform sculpting, ring modulation and FM, envelopes and the pitch envelope, velocity and aftertouch, modulation by the LFO (LFO FEEDBACK included), pitch bend and the mod wheel, glide, legato and hold, CHORD, resonant multi-mode filtering with drive, the voice's feedback loops, the CHARACTER stage, the chorus, the echo and the reverb, stereo placement, output protection, voice allocation, sequencing (with pattern length, ties, slides and the scale lock), presets, visualizers, and the JUCE development workflow.

The v1.18.4 edition follows v1.18.4, the visualizer release. A new section, §20.10, takes the VST3 as what it is on Windows, a DLL, with a small host in C that CI compiles and runs, and another, §20.11, describes how the visualizer is drawn, and why with OpenGL. §2.3, on Nyquist and aliasing, is rewritten at length, with Figure 2.1. The former Appendices A (filters as difference equations) and B (sidebands, beats and FM) are merged into Part I as §M1.8, §M1.9 and §M6.2 to §M6.4, and the remaining appendices are now A to E. The ZERO PHASE lab starts from TRIANGLE. The DSP is unchanged, and the release adds two factory presets. Every repository link now points at v1.18.4.

The v1.18.3 edition follows v1.18.3, the arpeggiator release. It opens with an introduction by Julian, "Why I made NeonSynth". A new section, §17.10, describes ARP: the pool of held keys and its orders, how the pattern's rhythm runs against the pitch cycle, why key events and steps are applied in sample order, and the clock when the host is stopped. The implementation index names its files and the parameter layout gains `arp` and `arpOct`; the code panel's scrolling file is described in Chapter 20, and Figure 1.1 is redrawn. With ARP Off the routing is unchanged apart from two stuck-note fixes; the DSP fixes of the release (the envelope at SUSTAIN 0, the ring of the comb, the reverb and the echo's tail) do not change the default sound.

The v1.18.2 edition follows v1.18.2, "Harmonies". From this edition on, the book is named by the release it describes, not by a count (Julian, 20 December 2026); the editions before it keep their ordinal names below, and this one would have been the sixteenth. The release names the chord the hand holds in the header, FIND shows every scale that has the notes held, and with SCALE on a fixed CHORD whose notes leave the scale is silent; it adds A/B compare with its loudness match (§20.8), the Standalone's recorder (§20.9) and SLOW, which draws the HEARD cycle in slow motion (Chapter 18). v1.18.1 was never released: its text is part of this edition. §17.9 gains the scale-only chords and the naming functions of `Harmony.h`, the CHORD menu's new labels and the host names Key and Scale are used throughout, Lab 19's trap now sets SHAPE against HEARD, the oscilloscope and the spectrum, and §21.8 says exactly when two renders from Python are identical and when they are not (measured, with the numbers). The text is set in one typeface (STIX Two Text) at 11 points, and the PDF prints at full size. The audio is unchanged apart from the scale-only chords. Every repository link now points at v1.18.2.

The fifteenth edition follows v1.18.0, "Show me the code". The release adds a live code panel to the editor: while a control moves, it shows the C++ lines behind it with the live value filled in, and links to those lines at the release tag (§20.7). The edition also carries the text written for it ahead of the release. The book is now Volume 2 of the documentation and the user manual Volume 1 (Julian, 30 November 2026); each names the other on its title page and in its opening. A new chapter, Chapter 21, "Programming NeonSynth from Python", closes Part III with eight scripts that load the plug-in, set parameters by name, send MIDI, render in chunks, save and restore a session, load a sample, set CUSTOM's harmonics and mix stems, with a section on how `docs/demo/render_all.py` renders the demos; the scripts are files in `docs/theory/listings`, run against the built VST3 in CI and compared with the chapter by `build_book.py --check`. Appendix E collects the references, which the text cites inline as [Author year]. Part IV moved up by one chapter (Chapters 22 to 25, then 21 to 24), and every cross-reference follows. It adds Table M3.1, the Fourier series of the common waveforms with their 1/n and 1/n² falloffs, in §M3.1. The audio is unchanged. Every repository link now points at v1.18.0.

The fourteenth edition follows v1.17.3, "Heard". The release gives the SHAPE strip a second line, HEARD: one cycle of what the lowest sounding voice plays, after RING, the amplitude envelope, DRIVE and the filter, taken by a read-only tap in the voice through a lock-free triple buffer (`src/plugin/HeardCycle.h`). The audio is unchanged, and the book does not yet describe HEARD, so the edition adds no chapter for it; the user manual does. The edition's own changes since the v1.17.2 tag are in the book itself: eight theory and intuition callout boxes now stand in their chapters (§7.2 on interpolation in sample playback, the introduction to Chapter 8 on granular synthesis, §9.3 on FM, §12.1 on the state-variable filter, §14.2 on CHARACTER's odd harmonics, §15.3 on the echo, §15.9 on the reverb, and §16.1 on pitch-dependent pan), the print layout follows the manual's (Parts and Contents open on right-hand pages, and each chapter starts on a new page), and the book has a new cover. Repository links stay at the v1.17.0 tags.

The thirteenth edition follows v1.17.2, "Favourites". The release adds favourite presets and a faster build (an include firewall), and the ? button opens the installed manual on Windows; none of these changes how a voice sounds, and the edition adds no chapter. The book itself is deduplicated: Part II cites Part I's derivations instead of restating them (157 passages moved or removed, 123 to 95 pages), and the edition carries two reviewers' errata and notation fixes. Repository links stay at the v1.17.0 tags.

The twelfth edition merges the two companion books (Julian, 8 December 2026). The Mathematical Compendium, until now a separate LaTeX document with ten editions of its own, becomes Part I, "Mathematics", ahead of the chapters it underpins: the old Appendix A, the mathematics primer, is its first chapter (M1, "Foundations"), and the Compendium's thirteen sections follow as Chapters M2 to M14, in the order the signal meets them. Part II, "Architecture and DSP", keeps Chapters 1 to 19 as they were, each pointing to its Part I chapters; the JUCE and development chapter follows as Part III (Chapter 20, was 24), ahead of the listening laboratories, now Part IV (Chapters 22 to 25; then Chapters 21 to 24, and were 20 to 23 before); the reference appendices close the book as A to F (they were B to G; the references were added after them for Volume 2, below; in v1.18.4 the first two, on filters and modulation, moved into Chapters M1, M6 and M7, and the others became A to E). All maths is now set as maths, in one notation: the display equations that were plain text, and the Compendium's, are typeset the same way, and Part I's equations are numbered by chapter, (M2.1). The edition notes below cite chapters and sections by their present numbers, and appendices by the eighth edition's letters with today's beside them; where a note tells how its own edition renumbered the book, the numbers of that time are marked "then". The programming chapter joined the book for v1.18 as Chapter 21, at the end of Part III, which moved the laboratories to Chapters 22 to 25. The twelfth edition follows v1.17.1, "Upkeep", whose other changes (the ? button opening the user manual instead of a help page, the editor's code split into three files) add no mathematics; repository links stay at the v1.17.0 tags.

The eleventh edition follows v1.17.0, "The factory library". It adds no new mathematics and no chapter: the release grows the factory bank to 100 presets, each built from techniques the chapters already describe, and lets the sequencer's steps and the step keys play CHORD's chords (CHORD STEPS), which changes which notes start, not how a voice sounds (the user manual describes both). The text is as in the tenth edition, revised for v1.16.5; every repository link now points at v1.17.0.

The tenth edition follows v1.16.1, "Playing: velocity and step keys". Its new controls change how notes are played rather than the signal path: velocity can now scale the amplitude (VEL → AMP) and, bipolar, the FM index, the fold drive, the pitch envelope's amount and the feedback routes, and the computer keyboard plays the sequencer's steps (the user manual describes both). The chapters are as in the ninth edition; every repository link then pointed at v1.16.1.

The patch release v1.16.5, "Movement", adds two sections to this edition and no chapter: §8.1 on the grain cloud's pan spread, the constant-power pan laws and the stereo cloud's measured cost, and §17.8 on the sequencer's step chance, xorshift generators and why the seed comes from the transport's start; the Mathematical Compendium has a matching section on the play count of a chance (now Chapter M14).

The ninth edition follows v1.15.1, "Space: reverb", which adds the reverb to chapter 15 (§15.9) and three presets (§15.7). The eighth edition followed v1.15.0, "Space". One chapter is new and takes its place in the signal path, after CHARACTER and before the output stage: the chorus and the echo, the first effects on the summed voices, as delay lines read at a fractional, moving point (Chapter 15). It covers Hermite interpolation of a moving delay, the Doppler shift a moving delay makes and the quadrature sweep that widens the chorus, the linear crossfade and its −3 dB, the echo as a feedback comb many periods long (the loop of §13.5 at another length), its poles, its decay per repeat and the tail it reports to the host, the low-pass and the clipper inside its loop, the synced divisions and the glide of its time. The chapters after it move up by one (Stereo and output protection became Chapter 16, as it still is; Part II, then the laboratories, started at Chapter 20, and Part IV, then the JUCE chapter, was Chapter 24: the laboratories are now Part IV, Chapters 22 to 25, and JUCE Part III, Chapter 20), and Part II then had twenty-two laboratories (Lab 22, now in Chapter 24). Also new: the pitch envelope, an exponential drop in semitones interpolated in straight lines, with its error bound (§11.9); the FX page and the PITCH tab among the displays (Chapter 18); the effects and the pitch envelope in the signal path (§1.1) and the cost table (§1.4); and a Section 12 in the Mathematical Compendium (now Chapter M12). The appendices are reordered so the mathematics comes first (Julian, 30 November 2026): filters as difference equations and modulation follow the mathematics primer as Appendices B and C (they were E and F), then troubleshooting, the feature-to-source index and model → algorithm as D, E and F (they were B, C and D); MIDI stays G, and every reference to them, older edition notes included, uses the new letters (the eighth edition's; the twelfth moved each one letter earlier, to A to F, as the notes below say where they name one; v1.18.4 moved the first two, filters and modulation, into Part I, and the others two letters earlier still). The reverb drawn dimmed on the FX page is not part of v1.15.0. Every repository link points at v1.15.0.

The seventh edition follows v1.14.0, "Feedback". One chapter is new and takes its place in the signal path, after the filter whose output it taps: each voice's output fed back into the voice by three routes, to the oscillator's phase (self-FM), to the fold's drive, and round a delay line tuned to the note (a comb filter with the filter inside its loop, the Karplus–Strong arrangement), with the one-sample delay every digital loop needs, the tanh that bounds its gain, and the DC blockers a nonlinear loop needs (Chapter 13). The chapters after it move up by one (CHARACTER became Chapter 14, as it still is; Part II, then the laboratories, started at Chapter 19, and Part IV, then the JUCE chapter, was Chapter 23), and Part II then had twenty-one laboratories (Lab 21). Also new: the FEEDBACK page and its live loop picture among the displays (Chapter 18), the feedback stage in the signal path (§1.1) and the cost table (§1.4), comb filters in Appendix B (§B.3; now §M1.9), and a Section 11 in the Mathematical Compendium (now Chapter M11). Every repository link points at v1.14.0; the editor's ENVELOPE, FILTER and MODULATION panels now live in `src/gui/PlayPage.cpp`, and Appendix E (now B) names it.

The sixth edition follows v1.13.0, "Sidebands and memory". Two chapters are new and take their places in the signal path: ring modulation and FM by phase from one sine carrier per voice (Chapter 9), and CHARACTER, a pruned Volterra series with 64 taps of memory, oversampled three times, on the summed voices (Chapter 14); the chapters after each move up by one, and Part II, then the laboratories, had twenty of them (Labs 19 and 20). Also new: CHOP's drawn depths (Chapter 4), the scale fill (§17.4), ring modulation and phase modulation in Appendix C (§C.4, §C.5; now §M6.2, §M6.3), and a Section 10 in the Mathematical Compendium (now Chapter M6). v1.13.0 moved message-thread code out of the headers into `.cpp` files (more of the voice into `NeonSynthVoice.cpp`; new `StepSequencer.cpp`, `PatternRow.cpp`, `PresetManager.cpp`, `PresetBar.cpp`, and a `.cpp` beside each view); every repository link points at v1.13.0 and names the file that now holds the code, and the references that already named the wrong file in the fifth edition (the MIDI routing, the glide, the editor, parameters and state) are corrected.

The fifth edition follows v1.12.0, "Fourier". New material: aliasing as folding and what the NAIVE switch removes (§2.6); the Fourier series, the presets as series and the Gibbs phenomenon (§2.7); CUSTOM's cumulative wavetables, band-limited by choosing a table, with their crossfades (§2.8); the DFT behind DRAW (§2.9); two granular fixes (Chapter 8); a lock-free triple buffer (Chapter 19); and Lab 18. Every repository link points at v1.12.0, where v1.11.1 has moved some code into files of its own (`Chop.h`, `Blep4.h`, `MidiRouter.cpp`, `VoiceAllocator.h`).

The fourth edition followed v1.11.0, "Playing". The source now lives in five folders (`src/dsp`, `src/sequencer`, `src/state`, `src/gui`, `src/plugin`), and every repository link points there. New material: glide as straight-line motion in octaves (§11.7), legato and the note stack, and HOLD (§11.8); voice stealing as a stated policy (§1.5); the sequencer's LENGTH, TIE, SLIDE, scale lock, pattern tools and its internal clock (§17.2–17.7); LFO bars under a time signature (§11.1); and presets as untrusted input (Chapter 19).

Equations and pseudocode are explanatory reformulations, not copied source listings. Listening settings are experiments rather than factory presets. Product comparisons establish documented feature families, not identical proprietary algorithms.

Primary project material: [repository](https://github.com/kv244/NeonSynth/tree/v1.18.4), [release manual source](https://github.com/kv244/NeonSynth/blob/v1.18.4/docs/NeonSynth-User-Manual.md), [developer notes](https://github.com/kv244/NeonSynth/blob/v1.18.4/docs/DEVELOPMENT.md), and [figure-generation notes](https://github.com/kv244/NeonSynth/blob/v1.18.4/docs/figures/README.md).

## How to use the book

This book is Volume 2 of NeonSynth's documentation. Volume 1, the [user manual](../NeonSynth-User-Manual.md), is for sound designers and synthesists, and needs no programming; it says what each control does, and this book does not repeat it. This volume is for programmers: the mathematics, the code and the tests behind each control, and (Chapter 21) how to drive the plug-in from Python. Where the book relies on a published source, the text cites it as [Author year] and Appendix E gives the entry.

Sound designers and synthesists can begin with Chapters 1–2 of Part II, then follow the listening laboratories of Part IV. Programmers should read the shared voice architecture (Chapter 1) first, turn to Chapter 21 to script the plug-in, use the source index (Appendix B) to locate each implementation, and turn to Part I for the mathematics: each Part II chapter names the Part I chapters that derive it, and Part I can also be read on its own, from Chapter M1.

For every topic, distinguish three things: the ideal mathematical model, the practical algorithm, and the behavior measured from a particular build. A correct model does not prove a correct implementation; an attractive display does not replace a measurement.

## Glossary

- **ADAA (Antiderivative Anti-Aliasing):** A technique that reduces aliasing in memoryless nonlinearities by evaluating the continuous-time integral (antiderivative) of the waveshaping curve across each sample interval rather than sampling the curve instantaneously.
- **Aliasing:** Frequency folding that occurs when continuous or discrete signals contain components above the Nyquist frequency (F<sub>s</sub> / 2), causing those components to appear as lower, unintended frequencies.
- **Bessel functions J<sub>n</sub>:** The functions that give the level of each sideband when a sine modulates the phase of another: sideband n of a carrier phase-modulated with index β has amplitude J<sub>n</sub>(β) (§M6.3, §9.3).
- **BLAMP (Band-Limited Ramp):** A polynomial residual added near waveform slope discontinuities (such as triangle corners) to attenuate high-frequency harmonics before sampling.
- **BLEP (Band-Limited Step):** A polynomial residual added near instantaneous amplitude jumps (such as sawtooth resets or square transitions) to attenuate aliasing.
- **Chorus:** A copy of a sound delayed by a few milliseconds, the delay swept slowly up and down, mixed with the sound itself. The moving delay detunes the copy a little (a Doppler shift), and the sum is a comb whose notches move. NeonSynth's sweeps two copies, one per side, 90° apart (§15.2).
- **Comb filter:** A filter that adds a signal to a delayed copy of itself. Fed back (y[n] = x[n] + g y[n − τ]) it has resonant peaks at every multiple of F<sub>s</sub>/τ for g > 0, or at the odd multiples of F<sub>s</sub>/2τ for g < 0, which ring longer the closer |g| is to 1 (eq. \eqref{eq:comb}, §M11.3); NeonSynth's → DELAY is one, tuned to the note (§13.5, §M1.9), and its echo is another, many periods long (§15.3).
- **DC blocker:** A one-pole high-pass filter, y[n] = x[n] − x[n − 1] + r y[n − 1] with r just below 1 (eq. \eqref{eq:dcblock}), that removes a constant offset while passing everything above a few hertz. NeonSynth's are at about 10 Hz: one on CHARACTER's output, and since v1.14.0 one in each feedback route and one on a fed-back voice's output (§13.7).
- **DFT (Discrete Fourier Transform):** The sum that measures how much of each harmonic a sampled cycle contains, as a cosine part and a sine part; from them come the harmonic's amplitude and phase. DRAW uses it on a 256-point cycle (§2.9).
- **Doppler shift:** The change of pitch heard when the distance between a source and a listener changes. A delay line read at a delay d(t) that changes does the same: a frequency f comes out at f (1 − d′(t)), higher while the delay shortens (eq. \eqref{eq:doppler}, §15.1).
- **Echo (feedback delay):** A delay line whose output is fed back into its input, scaled by FEEDBACK, so that a sound comes back again and again, each repeat quieter. It is a feedback comb whose delay is long enough to be heard as repeats in time rather than as a pitch (§15.3).
- **Feedback and loop gain:** Feeding a system's output back to its input. Going once round the loop multiplies a signal by the loop gain; a linear loop whose gain stays below 1 at every frequency decays, one at 1 or above grows. A digital loop needs at least one sample of delay, and NeonSynth's routes bound their gain with a tanh (§13.1–13.2).
- **FM (Frequency Modulation) and PM (Phase Modulation):** Moving an oscillator's frequency, or the phase it is read at, with another signal. For a sine modulator the two give the same family of sidebands; NeonSynth's FM is phase modulation, and its INDEX is the peak phase deviation in radians (§M6.3, §9.3).
- **Fractional delay:** A delay that is not a whole number of samples, read by interpolating between the stored samples. NeonSynth's comb, chorus, echo and reverb use a four-point, third-order Hermite (Catmull–Rom) interpolator (§13.5, §15.1, §15.9).
- **Gibbs phenomenon:** The overshoot, about 9% of the jump, that a truncated Fourier series makes beside a discontinuity; adding harmonics narrows it but does not lower it (§2.7).
- **Glide (Portamento):** A continuous pitch movement from one note to the next instead of a jump. NeonSynth moves the pitch in a straight line in octaves, so every interval takes the GLIDE time.
- **Group delay and latency:** The delay a filter imposes, in samples; a linear-phase FIR filter of K taps delays every frequency by the same amount, (K − 1)/2 samples. A plugin with latency reports it to the host, which shifts the track back to match (CHARACTER: its two 181-tap filters at the 3× rate delay by 2 × 90 = 180 high-rate samples, 60 at the base rate; the 64-tap kernels are the sound itself and add none; eq. \eqref{eq:latency}, §14.4).
- **HOLD (Latch):** Keyboard note-offs held back until the switch is turned off, as a sustain pedal would; in Transpose mode it latches the pattern.
- **Homogeneity (Degree-1):** The scaling property f(αx) = αf(x) for α > 0. In NeonSynth's resonant filter limiter, scaling both the audio signal and the limiter ceiling L together scales the output proportionally, allowing the filter to track the preceding amplitude envelope seamlessly.
- **Karplus–Strong:** Plucked-string synthesis by a short burst of noise circulating in a delay line one period long, with a low-pass filter in the loop so that the high harmonics die first. NeonSynth's → DELAY with the voice's filter in its loop is the same arrangement (§13.6).
- **Legato:** Playing a new note while the previous one still sounds so that it continues instead of restarting: the envelopes run on and only the pitch moves. NeonSynth's LEGATO does this for overlapping keys with one voice, and SLIDE does it for sequencer steps.
- **LFO (Low-Frequency Oscillator):** A periodic signal too slow to be heard as a pitch (here 0.02 to 20 Hz), used as a control signal that moves another parameter such as pitch, cutoff, or level.
- **Nyquist frequency:** Half the sample rate, the highest frequency a sampled signal can represent; a partial above it folds back below it (§2.3, §2.6).
- **Notch (Band-Reject):** A filter response that attenuates a narrow frequency band around the cutoff while passing lower and higher frequencies; formed in a state-variable filter by summing the low-pass and high-pass outputs (LP + HP).
- **Note priority / note stack:** The rule a monophonic instrument uses to choose which of several held keys sounds. NeonSynth keeps the held keys in order of pressing and gives priority to the last one (last-note priority with return).
- **Odd function:** A function with f(−x) = −f(x), such as x<sup>3</sup> and x|x|. Applied to a sine it makes odd harmonics only, which is why CHARACTER cannot make a 2nd harmonic or a sub-octave (§14.2).
- **Oversampling:** Running a stage at a multiple of the sample rate, between an interpolating and a decimating low-pass filter, so that the frequencies a nonlinearity creates have room above the audio band instead of folding back into it (§6.2, §14.3).
- **Pitch envelope:** A control shape that moves a note's pitch during the note. NeonSynth's starts each note AMOUNT semitones away and falls back exponentially, 60 dB in DECAY (§11.9).
- **Polymeter:** Two cycles of different lengths running against the same pulse, such as a 7-step pattern over 16-step bars; they realign after the least common multiple of the two lengths (eq. \eqref{eq:polymeter}).
- **Ring modulation:** Multiplying a signal by a carrier. Each partial at f becomes two, at f + f<sub>car</sub> and |f − f<sub>car</sub>|, and the original partial is gone; with a carrier that is not a whole multiple of the note the sidebands fall between the harmonics and the sound clangs (§M6.2, §9.2).
- **Sample-and-Hold:** Taking a value at one instant and holding it until the next; NeonSynth's Random LFO shape holds a new random value for each LFO cycle.
- **Scale lock (Scale quantisation):** Snapping a note to the nearest member of a chosen scale. In NeonSynth it acts when a step's note is set; since v1.13.0, choosing a SCALE or KEY in the menus also fills the 16 steps with the scale (§17.4).
- **Self-FM (feedback FM):** Phase modulation of an oscillator by its own output, a sample or two late, as in the DX7's feedback operator: a sine gains harmonics as the feedback rises. NeonSynth's → PITCH is self-FM of the whole voice (§13.3).
- **Self-Oscillation:** Sustained sinusoidal oscillation produced by a resonant filter when its damping k, set directly by RESONANCE (k = 1/Q only while k > 0), reaches or drops below zero, stabilized at a bounded amplitude by a nonlinear limiter.
- **Slide and Tie:** Two timing rules between consecutive sequencer steps. A tie holds a note into the next step without a new attack; a slide holds it into the next step and glides to that step's pitch, as on the Roland TB-303.
- **Wavetable:** One cycle of a wave stored as a table of samples and read at any pitch by stepping through it; CUSTOM keeps 32, one per number of harmonics (§2.8).
- **TPT / ZDF (Topology-Preserving Transform / Zero-Delay Feedback):** A discretization method using trapezoidal integration that preserves the continuous-time analog state-variable topology and solves implicit feedback loops algebraically without inserting unit sample delays.
- **Tremolo and Vibrato:** Periodic modulation of level (tremolo) and of pitch (vibrato). In NeonSynth the LFO's AMP depth makes tremolo; the mod wheel and the LFO's PITCH depth make vibrato.
- **Van der Pol Damping:** Amplitude-dependent nonlinear damping (k<sub>eff</sub>) that increases resistance as oscillation amplitude grows, smoothly bounding self-oscillation into a stable limit cycle without hard clipping.
- **Volterra series:** A polynomial with memory: a sum of a linear filter, a filter acting on products of two input samples, one on products of three, and so on. CHARACTER keeps only the diagonal of each term, a filter of x, one of x|x| and one of x<sup>3</sup>, 64 taps each (§14.1).

## Notation Table

The symbols below hold throughout the book, and each has one meaning in it. A symbol used inside a single Part I chapter is defined where it first appears and holds only there (for example J and S, a step's height and a corner's slope change, in Chapter M2). Four letters in the table are also used locally in this way, each with its meaning stated where it appears: u (a grain's progress in Chapter M5, the LFO's random draws u<sub>k</sub> in Chapter M7), c (a step's chance in Chapter M14), o (CHOP's Overtone in Chapter M6) and T (a period in Section M6.5). The carrier of an AM or FM signal is never written f<sub>c</sub>, which is always the filter's cutoff. Where Part I and Part II once used a letter for two things, one of them was renamed: the echo's time in samples is N<sub>e</sub>, not D, which is the filter's drive; the ring's MIX is M<sub>r</sub>, the reverb's M<sub>v</sub>, the fold's M<sub>F</sub> (its drive D<sub>F</sub>, not c, which is the carrier), and the chorus's and echo's M<sub>c</sub> and M<sub>e</sub>; the routes' soft clip takes its argument w, not u, which is the unit roundoff; the tremolo's gain is tr[n], not g[n], which is a feedback gain; and the echo's loop signal and soft clip carry the subscript e (ℓ<sub>e</sub>, clip<sub>e</sub>), its low-pass is H<sub>T</sub>, and the dummy variable of the saturating curves (the drive's, the echo's and the output clipper's, whose curve is Φ) is ζ.

| Symbol | Meaning | Units / Domain |
|---|---|---|
| φ[n], Δφ | The oscillator's phase and its increment per sample (Chapter M2; written t and Δt in Chapters M3, M6 and M11, where φ<sub>k</sub> is a harmonic's phase) | Cycles (0 ≤ φ < 1; Δφ ≤ 0.49) |
| frac(x) | The fractional part, x − ⌊x⌋ | 0 ≤ frac(x) < 1 |
| B<sub>3</sub>, R<sub>BLEP</sub>, R<sub>BLAMP</sub> | The cubic B-spline kernel and the step and ramp residuals derived from it (Chapter M2) | Dimensionless |
| F<sub>s</sub> | Audio sample rate | Hz (samples/second) |
| f, f<sub>c</sub>, f<sub>0</sub> | Frequency, filter cutoff frequency, fundamental frequency | Hz |
| ω, ω<sub>c</sub> | Normalized or analog angular frequency | rad/sample or rad/s |
| x[n], y[n] | Discrete-time input and output at sample index n | Dimensionless amplitude |
| Q | Filter quality factor (resonance sharpness), Q = 1/k while k > 0 | Dimensionless (Q > 0) |
| k | Filter damping factor, set directly by RESONANCE (Chapter M9); k = 1/Q only for k > 0, and k ≤ 0 from 98% | Dimensionless (1.414 down to −0.0275) |
| k<sub>eff</sub>, q, c<sub>V</sub>, B<sub>V</sub> | The van der Pol damping k<sub>eff</sub> = k + B<sub>V</sub>q/(B<sub>V</sub> + q), with q = c<sub>V</sub>A²/L², c<sub>V</sub> = 0.1, B<sub>V</sub> = 2 and A the sensed amplitude (Chapter M9) | Dimensionless |
| L | Filter limiter ceiling (max(velocityLevel × ampEnv, 10<sup>−6</sup>)) | Dimensionless amplitude |
| D | Filter pre-drive linear gain (10<sup>drive_dB/20</sup>) | Linear gain (1 to 10) |
| s<sub>1</sub>, s<sub>2</sub> | State-variable filter integrator states | Dimensionless state |
| m[n] | LFO output at sample n | −1 to +1 |
| r[n] | Pitch ratio at sample n (2<sup>semitones/12</sup>) | Dimensionless (r > 0) |
| o[n] | Glide offset from the voice's base note | Octaves |
| T<sub>g</sub> | Glide time (the GLIDE control) | Seconds (0 to 2) |
| L<sub>p</sub> | Pattern length (the LENGTH control) | Steps (1 to 16) |
| u | Unit roundoff of IEEE-754 double (2<sup>−53</sup>) | Dimensionless |
| ULP | Unit in the last place (floating-point precision spacing) | IEEE-754 float32 / float64 |
| c[n], f<sub>car</sub> | The ring modulator's and FM's carrier, sin(2π f<sub>car</sub> n / F<sub>s</sub>), and its frequency (RATIO × the note's pitch, or HZ) | −1 to +1; Hz |
| M<sub>r</sub>, I | Ring MIX; FM INDEX, the peak phase deviation | 0 to 1; radians (0 to 10) |
| h<sub>1</sub>, h<sub>2</sub>, h<sub>3</sub> | CHARACTER's three 64-tap kernels, on x, x·\|x\| and x<sup>3</sup> | Dimensionless |
| d<sub>k</sub> | CHOP step k's drawn depth | 0 to 15 |
| w[n] | The feedback tap: the voice's filter output, read by the routes one sample later | Dimensionless amplitude |
| S(w) | The routes' soft clip, tanh(w / 0.25) (0.25 is a voice's level at full velocity) | −1 to +1 |
| tr[n] | The tremolo's gain, 1 − A (1 − m[n]) / 2 (Chapter M7) | 1 − A to 1 |
| a<sub>P</sub>, a<sub>F</sub>, a<sub>D</sub> | The → PITCH, → FOLD and → DELAY amounts | −1 to +1 (DELAY −0.98 to +0.98) |
| τ | The comb's delay: the note's period × TUNE, plus the loop's phase correction | Samples (3 up to 200 ms) |
| p[n], τ<sub>p</sub> | The pitch envelope's offset, and its time constant DECAY / ln 1000 | Semitones (−48 to +48); seconds |
| d(t) | A moving delay: a chorus copy's, or the echo's while its time glides | Seconds or samples |
| M<sub>c</sub>, M<sub>e</sub> | CHORUS MIX, ECHO MIX | 0 to 1 |
| T, N<sub>e</sub> | The echo's time (a division at the tempo, or TIME), and the same in samples, N<sub>e</sub> = T F<sub>s</sub> | Seconds (0.001 to 3); samples |
| g | ECHO FEEDBACK, the gain round the echo's loop (as in §13.2 and §M1.9, a comb's feedback gain) | 0 to 0.95 |
| M<sub>v</sub>, T<sub>60</sub> | The reverb's MIX; a time to fall 60 dB: the room's, which its SIZE sets (Chapter M12), or a comb's ring (Chapter M11) | 0 to 1; seconds (0.4 to 6) |

## Contents

<div class="contents" markdown="1">

**Part I — Mathematics**

- [M1. Foundations](#m1-foundations)
- [M2. Band-limited edges: BLEP and BLAMP](#m2-band-limited-edges-blep-and-blamp)
- [M3. Fourier series, folding and wavetables](#m3-fourier-series-folding-and-wavetables)
- [M4. Sample resampling and interpolation](#m4-sample-resampling-and-interpolation)
- [M5. Granular synthesis](#m5-granular-synthesis)
- [M6. Sidebands and memory: ring modulation, FM, CHOP and CHARACTER](#m6-sidebands-and-memory-ring-modulation-fm-chop-and-character)
- [M7. Modulation: the LFO, pitch bend and vibrato](#m7-modulation-the-lfo-pitch-bend-and-vibrato)
- [M8. The TPT (zero-delay feedback) filter](#m8-the-tpt-zero-delay-feedback-filter)
- [M9. The van der Pol self-oscillation limiter](#m9-the-van-der-pol-self-oscillation-limiter)
- [M10. ADAA drive](#m10-adaa-drive)
- [M11. Feedback: the one-sample loop, self-FM and the tuned comb](#m11-feedback-the-one-sample-loop-self-fm-and-the-tuned-comb)
- [M12. Space: the echo, the chorus and the pitch envelope](#m12-space-the-echo-the-chorus-and-the-pitch-envelope)
- [M13. Glide, the internal clock and bar length](#m13-glide-the-internal-clock-and-bar-length)
- [M14. Chance: the play count of a step](#m14-chance-the-play-count-of-a-step)

**Part II — Architecture and DSP**

- [1. Architecture and complexity](#1-architecture-and-complexity)
- [2. Oscillators, harmonics, and edge correction](#2-oscillators-harmonics-and-edge-correction)
- [3. The evolving Random source](#3-the-evolving-random-source)
- [4. CHOP and periodic amplitude modulation](#4-chop-and-periodic-amplitude-modulation)
- [5. Noise and equal-power mixing](#5-noise-and-equal-power-mixing)
- [6. Wavefolding and oversampling](#6-wavefolding-and-oversampling)
- [7. Sample playback and resampling](#7-sample-playback-and-resampling)
- [8. Granular synthesis](#8-granular-synthesis)
- [9. Ring modulation and FM](#9-ring-modulation-and-fm)
- [10. Envelopes, velocity, and continuity](#10-envelopes-velocity-and-continuity)
- [11. Modulation: the LFO, pitch bend and the mod wheel](#11-modulation-the-lfo-pitch-bend-and-the-mod-wheel)
- [12. Multi-mode resonant filtering and drive](#12-multi-mode-resonant-filtering-and-drive)
- [13. Feedback: the voice into itself](#13-feedback-the-voice-into-itself)
- [14. CHARACTER: a Volterra series with memory](#14-character-a-volterra-series-with-memory)
- [15. Space: chorus, echo and reverb](#15-space-chorus-echo-and-reverb)
- [16. Stereo and output protection](#16-stereo-and-output-protection)
- [17. Sequencing](#17-sequencing)
- [18. Displays and measurement](#18-displays-and-measurement)
- [19. State, real-time engineering, and verification](#19-state-real-time-engineering-and-verification)

**Part III — JUCE and development**

- [20. Framework features and development flow](#20-framework-features-and-development-flow)
- [21. Programming NeonSynth from Python](#21-programming-neonsynth-from-python)

**Part IV — Listening laboratories**

- [22. Experimental method](#22-experimental-method)
- [23. Reading dependencies map](#23-reading-dependencies-map)
- [24. Twenty-two guided laboratories](#24-twenty-two-guided-laboratories)
- [25. Final sound-design exercise](#25-final-sound-design-exercise)

**Appendices**

- [Appendix A. Troubleshooting by signal path](#appendix-a-troubleshooting-by-signal-path)
- [Appendix B. Versioned feature-to-source index](#appendix-b-versioned-feature-to-source-index)
- [Appendix C. Model → Algorithm → Verified Behavior](#appendix-c-model--algorithm--verified-behavior)
- [Appendix D. MIDI messages](#appendix-d-midi-messages)
- [Appendix E. References](#appendix-e-references)

</div>

# Part I — Mathematics

This part states the mathematics once, in full. Chapter M1 is the primer every chapter leans on; Chapters M2 to M14 follow the signal path, in the order of Part II, and derive each stage's model, its stability and its error bounds. Part II describes what each stage does and how it sounds, and cites these chapters instead of repeating them. Equations are numbered by chapter, (M2.1), and the M distinguishes them from Part II's chapters.

## M1. Foundations

> **The rest of Part I.** This chapter is the primer: the mathematics every chapter leans on, stated briefly. Chapters M2 to M14 then work out, in full, the mathematics of each stage of NeonSynth (derivations, proofs, and the stability and error bounds), in the order the signal meets them. Until v1.17.1 they were a separate book, the Mathematical Compendium.

### M1.1 Notation and complex numbers

x[n] and y[n] denote input and output at integer sample n. F<sub>s</sub> is sample rate, f is hertz, and angular frequency is ω = 2πf / F<sub>s</sub> radians per sample.

A complex number z = a + jb, with j<sup>2</sup> = −1, represents a point in a plane:

$$
\begin{gathered}
\mathrm{magnitude} = \sqrt{a^2 + b^2},\quad \mathrm{angle} = \operatorname{atan2}(b, a) \\
z = r e^{j\theta},\quad e^{j\theta} = \cos\theta + j \sin\theta
\end{gathered}
$$

A rotating complex vector contains cosine and sine projections. Multiplication multiplies magnitudes and adds angles, simplifying cascaded filter gain/phase calculations.

Fourier coefficients contain phase even when only magnitude is displayed. Identical magnitude spectra do not require identical waveforms. This also explains why all-pass processing can preserve level while altering alignment.

### M1.2 Fourier series

A periodic waveform can be written:

$$
x(t) = a_0 + \sum_{k \ge 1} \left[a_k \cos(2\pi k f_0 t) + b_k \sin(2\pi k f_0 t)\right]
$$

For an appropriately phased unit square:

$$
x(t) = \frac{4}{\pi}\left[\sin(\omega_0 t) + \frac{\sin(3\omega_0 t)}{3} + \frac{\sin(5\omega_0 t)}{5} + \cdots\right]
$$

Sharp edges require substantial high-frequency content. Ideal formulas are targets; corrected oscillators are finite-rate approximations. See [Introduction to Digital Filters](https://www.dsprelated.com/freebooks/filters/) for the broader mathematical background.

### M1.3 Sampling ambiguity

$$
e^{j2\pi (f + m F_s) n / F_s} = e^{j2\pi f n / F_s}
$$

for integer m. Sampling cannot distinguish these frequencies from samples alone. At 48 kHz, a 30 kHz real sinusoid aliases to 18 kHz, with phase depending on convention.

The same problem occurs when synthesis or nonlinear processing generates out-of-band frequencies internally.

### M1.4 DFT, windowing, and normalization

$$
X[k] = \sum_{n=0}^{N-1} x[n]\, e^{-j2\pi k n / N},\quad f[k] = \frac{k F_s}{N}
$$

For real signals, negative-frequency information is redundant. Windowing multiplies samples by w[n] before analysis. For a suitable bin-centered sinusoid away from DC/Nyquist:

$$
\mathrm{amplitude} \approx \frac{2\,|X_{\mathrm{windowed}}[k]|}{\sum w[n]}
$$

Noise density requires a different normalization and interpretation. Zero-padding samples the same finite-record spectrum more densely; it does not create new resolving information.

### M1.5 Convolution and LTI systems

An impulse is zero except at one sample. The impulse response h describes a linear time-invariant system ([Oppenheim–Schafer 2010] is the textbook for it and for the z-transform of the sections that follow):

$$
y[n] = \sum_m h[m]\, x[n - m]
$$

Time invariance means delaying input only delays output. A modulated filter is not strictly LTI; fixed-response formulas describe frozen settings, not every modulation detail.

### M1.6 The z-transform

The z-transform represents sequences algebraically:

$$
X(z) = \sum_n x[n]\, z^{-n}
$$

A sample delay becomes z<sup>−1</sup>. For a one-pole smoother with zero initial state:

$$
y[n] = (1 - a)\,x[n] + a\,y[n - 1],\quad H(z) = \frac{1 - a}{1 - a z^{-1}}
$$

Evaluating a stable system at z = e<sup>jω</sup> gives frequency response, which for an impulse response h is

$$ (eq:freqresp)
H(e^{j\omega}) = \sum_k h[k]\, e^{-j\omega k}
$$

The complex result describes gain and phase: |H| is the gain at ω, and the angle of H is the phase shift. See [frequency-response analysis](https://www.dsprelated.com/freebooks/filters/Frequency_Response_Analysis.html).

### M1.7 Poles, zeros, stability

Zeros are numerator roots and poles denominator roots. For a causal finite-order rational transfer function in reduced form, bounded-input/bounded-output stability requires poles strictly inside the unit circle. See [pole-zero analysis](https://www.dsprelated.com/freebooks/filters/Pole_Zero_Analysis_I.html).

For the smoother, the pole is a, so |a| < 1. Near one, decay is slow. This fixed-coefficient criterion is not a complete proof for arbitrary time-varying coefficient sequences.

For the DC blocker, with its pole $r_{\mathrm{dc}}$ just below 1:

$$ (eq:dcblock)
y[n] = x[n] - x[n-1] + r_{\mathrm{dc}}\,y[n-1], \qquad H(z) = \frac{1 - z^{-1}}{1 - r_{\mathrm{dc}} z^{-1}}
$$

A zero at z = 1 rejects DC; a nearby pole controls the low-frequency transition.

### M1.8 Filters as difference equations: FIR and IIR

A digital filter turns an input sequence x[n] into an output sequence y[n] by a fixed rule. With the convention a<sub>0</sub> = 1, every linear, time-invariant filter in this book is a difference equation:

$$ (eq:diffeq)
y[n] = \sum_{k \ge 0} b_k\, x[n - k] - \sum_{k \ge 1} a_k\, y[n - k]
\qquad\Longleftrightarrow\qquad
H(z) = \frac{\sum_{k \ge 0} b_k\, z^{-k}}{1 + \sum_{k \ge 1} a_k\, z^{-k}}
$$

Since such a filter is linear and time-invariant (§M1.5), a sine going in comes out as a sine of the same frequency, changed only in amplitude and phase. What it does to each frequency, eq. \eqref{eq:freqresp}, therefore describes it completely.

- **FIR** (finite impulse response): every a<sub>k</sub> with k ≥ 1 is zero. Each output is a weighted sum of recent inputs, and an impulse dies out after the last tap. An FIR filter can have exactly linear phase.
- **IIR** (infinite impulse response): past outputs are fed back, so an impulse rings on, decaying for ever if the filter is stable (§M1.7). For the same amount of computation an IIR filter can reach a steeper slope.

NeonSynth has both. Its simplest FIR filter is the three-tap treble compensation, eq. \eqref{eq:treble}: its taps are symmetric about the middle one, which is what makes its phase linear, and its gain is worked out in §M2.1. The smallest IIR filter is the one-pole smoother of §M1.6, slow to respond when its pole a is close to 1. The state-variable filter of Chapter M8 is a two-pole IIR filter whose feedback runs through two integrators with states s<sub>1</sub> and s<sub>2</sub>.

### M1.9 Comb filters: one delayed term

A **feedforward comb** adds one delayed copy of the input, and a **feedback comb** one delayed copy of the output:

$$ (eq:twocombs)
\begin{aligned}
y[n] = x[n] + g\,x[n - \tau]: \quad & H(z) = 1 + g z^{-\tau} \qquad \text{zeros at } z^{\tau} = -g \\
y[n] = x[n] + g\,y[n - \tau]: \quad & H(z) = \frac{1}{1 - g z^{-\tau}} \qquad \text{poles at } z^{\tau} = g
\end{aligned}
$$

In the notation of eq. \eqref{eq:diffeq} the feedback comb has a<sub>τ</sub> = −g and every other a<sub>k</sub> zero. It is an IIR filter with τ poles, evenly spaced round the circle of radius |g|<sup>1/τ</sup>, and is stable exactly when |g| < 1. A positive g puts peaks at every multiple of F<sub>s</sub>/τ, including 0 Hz; a negative g puts them at the odd multiples of F<sub>s</sub>/(2τ), half-way between, with a trough at 0 Hz. The impulse response is g<sup>m</sup> at n = mτ and zero between, so a sound circulating in the loop loses −20 log<sub>10</sub>|g| dB per trip. The poles, the heights of the peaks and the decay time are derived in §M11.3.

Three of NeonSynth's stages are combs:

- **→ DELAY** is a feedback comb with τ one period of the note times TUNE, a fractional delay, and the voice's filter and a DC blocker inside the loop (§M11.3, §13.5–13.7).
- **The echo** is a feedback comb with g = FEEDBACK and τ the echo's time, thousands of samples rather than one period of a note, with a one-pole low-pass and a soft clip inside the loop (§M12.1, §15.3–15.4).
- **The chorus** at MIX M<sub>c</sub> is a feedforward comb with the gains 1 − M<sub>c</sub> and M<sub>c</sub>, y[n] = (1 − M<sub>c</sub>) x[n] + M<sub>c</sub> x[n − τ]. Its τ moves with the sweep, so its notches move (§M12.3, §15.2).

*Background reading for §M1.8 and §M1.9: Audio Engineering Explained (Elsevier, 2010), Chapter 16, DSP Technology.*

### M1.10 Select the right model

| Tool | Useful for | Limitation |
|---|---|---|
| Fourier series | Periodic waves and masks | Not complete for evolving randomness |
| FFT | Recorded blocks | Window/duration matter |
| Convolution | LTI filters | Not general nonlinear processing |
| z-transform | Delay and recursion | State/convergence assumptions matter |
| Pole analysis | Fixed-filter stability | Modulation and van der Pol damping need nonlinear analysis |
| Statistical power | Noise/grain overlap | Correlation changes sums |


## M2. Band-limited edges: BLEP and BLAMP

To suppress aliasing from discontinuities in naive periodic waveforms, NeonSynth applies polynomial residuals derived from a centered, unit-area 4-point cubic B-spline kernel $B_3(x)$ supported on $[-2,2]$ (`Blep4.h`, `Blep4`; applied in `Oscillator.h`).

### M2.1 Phase accumulation and waveform latching

The phase accumulator retains phase across notes and advances per sample $n$ according to:

$$ (eq:phase)
\phi[n+1] = \operatorname{frac}\!\left(\phi[n] + \Delta\phi\right), \qquad \Delta\phi = \min\!\left(\frac{f}{F_s},\, 0.49\right)
$$

where $f$ is the oscillator frequency, $F_s$ is the host sample rate, and the phase increment $\Delta\phi$ is strictly capped at 0.49 cycles per sample to remain below the Nyquist limit (0.5). Since v1.9.0 the per-sample pitch ratio $r[n]$ multiplies $f/F_s$ before the cap (Chapter M7, eq. \eqref{eq:oscstep}). Calling `setWaveform()` stores a pending shape that is latched unconditionally at the phase wrap $\phi \ge 1.0$. Across a waveform switch, the downstream 3-tap treble-compensation FIR filter (active on all non-sine waveforms; the sine bypasses it but keeps its history) preserves its state history:

$$ (eq:treble)
y_{\mathrm{comp}}[n] = (1+2a)\,x[n-1] - a\bigl(x[n] + x[n-2]\bigr), \qquad a = 0.27
$$

Its taps are symmetric about the middle one, so its response factors into a pure one-sample delay and a real gain:

$$ (eq:treblegain)
H(e^{j\omega}) = e^{-j\omega}\left[(1 + 2a) - 2a \cos\omega\right]
$$

The bracket is never below 1, so every frequency is delayed by exactly one sample and no phase is distorted. With $a = 0.27$ the gain is:

| Frequency | Gain | Gain in dB |
|---|---|---|
| 0 (DC) | 1.00 | 0.0 |
| $F_s/8$ | 1.16 | +1.3 |
| $F_s/4$ | 1.54 | +3.8 |
| $3F_s/8$ | 1.92 | +5.7 |
| $F_s/2$ (Nyquist) | 2.08 | +6.4 |

The filter leaves low frequencies alone and lifts the top octave by up to 6.4 dB.

### M2.2 Residual formulation and boundary conditions

Let $d \in [0,2]$ denote the unsigned fractional sample distance from a discontinuity, and let $s \in \{-1,+1\}$ indicate the pre-edge versus post-edge sign for step discontinuities. Because a BLEP step residual is odd-symmetric across an amplitude jump whereas a BLAMP ramp residual is even-symmetric across a slope corner, the corrected sample is formed by adding signed step residuals and unsigned corner residuals to the naive waveform:

$$ (eq:residuals)
y[n] = y_{\mathrm{naive}}[n] + \sum_{\text{edges}} s \cdot J \cdot R_{\mathrm{BLEP}}(d) + \sum_{\text{corners}} \kappa \cdot R_{\mathrm{BLAMP}}(d)
$$

where $J$ is the amplitude jump height and $\kappa$ is the slope change per sample.

-   **BLEP (Band-Limited Step):** The first integral of the 4-point cubic B-spline kernel:

    $$ (eq:blep)
    R_{\mathrm{BLEP}}(d) = \int_d^2 B_3(x)\,dx, \qquad R_{\mathrm{BLEP}}(0) = \frac{1}{2}, \quad R_{\mathrm{BLEP}}(2) = 0.
    $$

-   **BLAMP (Band-Limited Ramp):** The second integral of the cubic B-spline kernel, used for slope discontinuities such as triangle wave corners:

    $$ (eq:blamp)
    R_{\mathrm{BLAMP}}(d) = \int_d^2\!\!\int_x^2 B_3(t)\,dt\,dx, \qquad R_{\mathrm{BLAMP}}(0) = \frac{7}{30}, \quad R_{\mathrm{BLAMP}}(1) = \frac{1}{120}.
    $$

> **Practical Anti-Aliasing Window Bounds.** Each residual spans $\pm 2$ samples (4 samples total). `Blep4` corrects each edge as a train that repeats once a cycle, so for $\Delta\phi \le 0.25$ an edge's reach, $2\Delta\phi$ of a cycle, is at most half a cycle, only the edges at the start of this cycle and of the next can be in range, and each edge gets its whole residual, none cut short by a neighbour (`Blep4.h`). That is the condition the residuals are designed for, not exact alias cancellation: the 4-point B-spline is not a brick-wall sinc, so it attenuates the aliases strongly but does not remove them. The square's two edges and the triangle's two corners, half a cycle apart, are two such trains, each with its own residual; their windows overlap once $\Delta\phi > 0.125$, but the residuals add (eq. \eqref{eq:residuals}), so the overlap costs nothing and the bound is $\Delta\phi \le 0.25$ for every waveform. For higher increments up to the 0.49 cap some aliasing returns, though output amplitude remains bounded. As a finite-support spline kernel, `Blep4` provides practical anti-aliasing rather than ideal brick-wall filtering.

## M3. Fourier series, folding and wavetables

Version 1.12.0 makes the harmonic description of a wave playable. CUSTOM sums a Fourier series from 32 tables, NAIVE removes the band-limiting of Chapter M2 so that folding can be heard, and DRAW analyses a drawn cycle into the series (`Wavetable.h`, `CycleAnalysis.h`).

### M3.1 The series and its presets

With levels $a_k \in [0,1]$ and phases $\varphi_k \in [0, 2\pi)$, the custom wave over one cycle $t \in [0,1)$ is

$$ (eq:series)
x(t) = g_h \sum_{k=1}^{n} a_k \sin(2\pi k t + \varphi_k), \qquad g_h = \frac{4}{\pi},
$$

so that $a_k = 1/k$ on odd $k$ gives the unit square wave; the gain $g_h = 4/\pi$ makes a level of 1 the fundamental of a full-height square wave, so the presets reproduce the oscillator's waves at the same level (`HarmonicSpectrum` in `Wavetable.h`). The presets are the classical series rewritten in this form:

$$ (eq:sq)
\text{square:}\quad  \frac{4}{\pi}\sum_{k\ \mathrm{odd}} \frac{\sin 2\pi k t}{k} \qquad \Rightarrow a_k = \frac{1}{k},\ \varphi_k = 0
$$

$$ (eq:saw)
\text{saw } (2t-1):\quad  -\frac{2}{\pi}\sum_{k\ge 1} \frac{\sin 2\pi k t}{k} \qquad \Rightarrow a_k = \frac{1}{2k},\ \varphi_k = \pi
$$

$$ (eq:tri)
\text{triangle:}\quad  -\frac{8}{\pi^2}\sum_{k\ \mathrm{odd}} \frac{\cos 2\pi k t}{k^2} \qquad \Rightarrow a_k = \frac{2}{\pi k^2},\ \varphi_k = \tfrac{3\pi}{2}
$$

using $-\sin\theta = \sin(\theta+\pi)$ and $-\cos\theta = \sin(\theta + \tfrac{3\pi}{2})$; the sine preset is $a_1 = \pi/4$ with $\varphi_1 = 0$, and the triangle rises from $-1$ at $t = 0$.

**Table M3.1 reads the same series for other waves.** Every common periodic wave has its coefficients in closed form. The table gives nine, over one cycle $t \in [0,1)$ (period 1, as everywhere in this chapter), with amplitude $A$; the sums run over $k = 1, 2, 3, \dots$ unless written otherwise. Rows 1, 4 and 6 are NeonSynth's SQUARE, TRIANGLE and SAWTOOTH in its own phase (eq. \eqref{eq:sq} to \eqref{eq:tri}, with $A = 1$). The others are the same shapes started at another phase, or waves NeonSynth does not have. Each series was checked against the FFT of one finely sampled period, for $A = 1$ and $A = 0.37$ and every harmonic up to 199 (`python docs/figures/fourier_table.py --verify`); each picture is the sum of the first 25 terms drawn over the ideal wave in grey.

| Wave | One cycle | Series | In NeonSynth |
|---|---|---|---|
| 1. Square, sine form: $+A$ for $0<t<\tfrac12$, $-A$ for $\tfrac12<t<1$ | ![square, sine form](images/fourier-table-1-square-sin.svg) | $\displaystyle \frac{4A}{\pi}\sum_{k\ \mathrm{odd}} \frac{\sin 2\pi k t}{k}$ | The SQUARE wave, and the SQUARE preset: $a_k = 1/k$, $\varphi_k = 0$ |
| 2. Square, cosine form: $+A$ for $-\tfrac14 < t < \tfrac14$ | ![square, cosine form](images/fourier-table-2-square-cos.svg) | $\displaystyle \frac{4A}{\pi}\sum_{k\ \mathrm{odd}} (-1)^{(k-1)/2}\,\frac{\cos 2\pi k t}{k}$ | Row 1 a quarter cycle earlier. Not a waveform; in CUSTOM, $a_k = 1/k$, $\varphi_k = k\pi/2$ |
| 3. Pulse train, duty $p = \tau/T_0$: $A$ for $-p/2 < t < p/2$, else 0 | ![pulse train](images/fourier-table-3-pulse.svg) | $\displaystyle Ap + \sum_{k\ge1} \frac{2A}{k\pi}\sin(k\pi p)\,\cos 2\pi k t$ | CHOP's mask (below). Drawn for $p = \tfrac14$. For a pulse that starts at $t=0$, write $\cos 2\pi k (t - p/2)$ |
| 4. Triangle: $-A$ at $t=0$, $+A$ at $t=\tfrac12$ | ![triangle](images/fourier-table-4-tri-ns.svg) | $\displaystyle -\frac{8A}{\pi^2}\sum_{k\ \mathrm{odd}} \frac{\cos 2\pi k t}{k^2}$ | The TRIANGLE wave, and its preset: $a_k = 2/(\pi k^2)$, $\varphi_k = 3\pi/2$. With $+A$ at $t=0$ the sign flips |
| 5. Triangle, sine form: rises through 0 at $t=0$, $+A$ at $t=\tfrac14$ | ![triangle, sine form](images/fourier-table-5-tri-zero.svg) | $\displaystyle \frac{8A}{\pi^2}\sum_{k\ \mathrm{odd}} (-1)^{(k-1)/2}\,\frac{\sin 2\pi k t}{k^2}$ | Row 4 a quarter cycle earlier. In CUSTOM, $a_k = 2/(\pi k^2)$, $\varphi_k = 0$ for $k = 1, 5, 9, \dots$ and $\pi$ for $k = 3, 7, 11, \dots$ |
| 6. Sawtooth, rising: $A(2t-1)$ for $0 \le t < 1$ | ![rising sawtooth](images/fourier-table-6-saw.svg) | $\displaystyle -\frac{2A}{\pi}\sum_{k\ge1} \frac{\sin 2\pi k t}{k}$ | The SAWTOOTH wave, and its preset: $a_k = 1/(2k)$, $\varphi_k = \pi$. Started at the zero instead ($2At$ for $-\tfrac12<t<\tfrac12$) the signs alternate: $\frac{2A}{\pi}\sum (-1)^{k+1}\sin(2\pi k t)/k$ |
| 7. Sawtooth, backward: $A(1-t)$ for $0 < t < 1$ | ![backward sawtooth](images/fourier-table-7-saw-back.svg) | $\displaystyle \frac{A}{2} + \frac{A}{\pi}\sum_{k\ge1} \frac{\sin 2\pi k t}{k}$ | Row 6 turned upside down, halved, and lifted by $A/2$: same levels, every phase moved by $\pi$ (CUSTOM: $a_k = 1/(2k)$, $\varphi_k = 0$; it has no DC term, and DC is inaudible) |
| 8. Full-wave rectified sine: $A\,\mathrm{abs}(\sin \pi t)$, the sine made positive | ![full-wave rectified sine](images/fourier-table-8-full.svg) | $\displaystyle \frac{2A}{\pi} - \frac{4A}{\pi}\sum_{k\ge1} \frac{\cos 2\pi k t}{4k^2 - 1}$ | None as a waveform. The cycle is one arch, so the sine that was rectified has frequency $\tfrac12$ in these units, and only even multiples of that frequency appear (DC and the even harmonics) |
| 9. Half-wave rectified sine: $A\sin 2\pi t$ for $0 \le t < \tfrac12$, else 0 | ![half-wave rectified sine](images/fourier-table-9-half.svg) | $\displaystyle \frac{A}{\pi} + \frac{A}{2}\sin 2\pi t - \frac{2A}{\pi}\sum_{k\ \mathrm{even}} \frac{\cos 2\pi k t}{k^2-1}$ | None. Has a fundamental, a DC term, and even harmonics but no odd ones above the first |

The sine, NeonSynth's fourth wave, is $x(t) = A\sin 2\pi t$: one term, $a_1 = \pi/4$ in the preset, because $g_h a_1 = 1$.

**What the table says about the sound.** Look at how fast the amplitudes fall, not at the formulas. A jump in the wave (rows 1 to 3, 6 and 7) gives harmonics that fall as $1/k$: the level halves each time the harmonic number doubles, $-6.02$ dB per octave. A corner, where the wave is continuous but its slope jumps (rows 4, 5, 8 and 9), gives $1/k^2$: $-12.04$ dB per octave. In general each further continuous derivative buys one more power of $1/k$. The first sounds bright and edged; the second soft and nearly sine-like, its energy in the first few harmonics. Measured on the built plug-in (A3, 220 Hz, NAIVE on, filter off, one second after the attack, a Hann window), the sawtooth's harmonics 2, 3, 4, 5, 7, 9, 15 and 31 stand at $-6.02$, $-9.54$, $-12.04$, $-13.98$, $-16.90$, $-19.08$, $-23.52$ and $-29.83$ dB below the fundamental, exactly $-20\log_{10}k$ to the 0.01 dB; the square has the odd ones of those and its even harmonics are at or below $-88$ dB; the triangle's harmonics 3, 5, 9 and 31 are at $-19.08$, $-27.96$, $-38.17$ and $-59.66$ dB, which is $-40\log_{10}k$. A factor of 3 in $k$ is 1.58 octaves, and $-19.08/1.58 = -12.04$ dB per octave. With the band-limited oscillator the 31st harmonic is 0.4 dB low (saw $-29.40$, triangle $-59.23$): the 4-point residuals of Chapter M2 take a little off the top of the band. This slope is also why the triangle's aliasing is so much milder. With NAIVE a partial above Nyquist folds back at the level it would have had (§M3.3), so the first folded partial of a wave is about $1/k$ of the fundamental for a saw or square and $1/k^2$ for a triangle. At C#7, 2217.46 Hz at 48 kHz, the 11th harmonic folds to 23 607.9 Hz; measured, it stands at $-19.7$ dB below the fundamental for the sawtooth and $-40.5$ dB for the triangle (ideal: $-20.8$ and $-41.7$ dB). The band-limited oscillator lowers these to $-29.6$ and $-50.5$ dB: the slope is worth twenty decibels, the residuals ten more.

**Which rows turn up in NeonSynth.**

- **CHOP's mask is built from a pulse train (row 3).** The mask repeats $C$ times per cycle, so it is a Fourier series $g(t) = \sum_m c_m e^{j2\pi m C t}$ of period $1/C$ of a cycle. In the binary case (eq. \eqref{eq:chopdepth} with $d_k = 15\,p_k$) the mask is $1 - o\,q(t)$, where $q$ is 1 on the steps that cut and 0 elsewhere: row 3 with $A = 1$, $p$ the share of the pattern that cuts. So $c_0 = 1 - o\,p$ and, for $m \ge 1$, $\lvert c_m\rvert = o\,\sin(m\pi p)/(m\pi)$, with the sign reversed by the minus. A harmonic $k f_0$ of the source gains a sideband at each $(k \pm mC)f_0$, weighted by $c_m$ (where the cutting steps sit in the pattern moves the phases of the $c_m$, not their size). One cutting step in 16 is $p = 1/16$; the sinc envelope has its first zero at $m = 1/p = 16$, so the sidebands stay strong over many orders, and a wider cut (larger $p$) pulls them in towards the harmonic. Every other step cutting is $p = \tfrac12$: only odd $m$, $\lvert c_m\rvert = o/(m\pi)$. Overtone $o$ scales the sidebands and the mean, not their pattern; the sidebands always land on harmonics (§M6.4). Drawn depths are pulses of different heights, a sum of rows like this one.
- **CUSTOM's presets are rows 1, 4 and 6.** The SQUARE, TRIANGLE and SAW buttons of HARMONICS set `HarmonicSpectrum::square`, `triangle` and `saw`, whose levels and phases are those of the table's rows. The sum $g_h\sum a_k\sin(2\pi k t+\varphi_k)$ with the levels and phases of `Wavetable.h` equals the table's series for 32 terms to $10^{-14}$, and a render of each preset (NAIVE on) matches the oscillator's own wave in the amplitude and phase of its harmonics. The same check holds for a different phase convention (rows 2, 5, 7): set $\varphi_k$ as the table's last column says.
- **FOLD is not a rectifier.** FOLD feeds the wave through a sine (§M3.7). Rectification, $\lvert x\rvert$ (rows 8 and 9), is a different function, with a corner at the zero crossing; the folder has none, and a symmetric input leaves it only odd harmonics, while rows 8 and 9 have a DC term, and row 9 a first harmonic with even ones above it. The table's rows 8 and 9 are here for the falloff rule, and for what to expect from a corner, not as models of any NeonSynth stage.
- **The SPECTRUM** draws level in dBFS against a logarithmic frequency axis (`SpectrumView`), so the peaks of a $1/k$ series lie on a line falling 6 dB per octave and those of a $1/k^2$ series on one falling 12 dB (the red alias marks use the same levels, §2.6). The numbers above are read from the plug-in's audio with an FFT, not from the display.

### M3.2 The Gibbs overshoot

The partial sums of eq. \eqref{eq:sq} converge pointwise but not uniformly. Near the jump at $t=0$ the maximum of the $N$-term partial sum tends to

$$ (eq:gibbs)
\frac{2}{\pi}\operatorname{Si}(\pi) = \frac{2}{\pi}\int_0^{\pi} \frac{\sin u}{u}\,du \approx 1.17898,
$$

an overshoot of $0.179$ on a plateau of 1, or $8.95\%$ of the jump of 2, in the limit and independent of $N$; only its width, about $1/(2N)$ of a cycle, shrinks. A finite sum overshoots a little more: NeonSynth's 32-harmonic square (16 odd terms) peaks at $1.1793$, an overshoot of $8.97\%$ of the jump (`FourierTests`).

### M3.3 Folding

A sampled partial at $f$ cannot be told from one at $f - mF_s$ for integer $m$ (§M1.3). The alias that appears in $[0, F_s/2]$ is

$$ (eq:fold)
f_{\mathrm{a}} = \bigl|\,k f_0 - m F_s\,\bigr|, \qquad m = \operatorname{round}\!\left(\frac{k f_0}{F_s}\right),
$$

so as $f_0$ rises with $k f_0$ just above $F_s/2$, $f_{\mathrm{a}} = F_s - k f_0$ falls. For $f_0 = 2217.46$ Hz (C#7) at $F_s = 48$ kHz a sawtooth has ten harmonics below Nyquist; $k = 11$ ($24.39$ kHz) folds to $23\,607.9$ Hz, $k = 12$ to $21\,390.5$ Hz and $k = 13$ to $19.17$ kHz: each step down by $f_0$, each between two of the note's own harmonics, because $48\,000 / 2217.46 = 21.65$ is not a whole number. Measured on that note (the manual's Figure 12, `render_plots.py`, `fig12-aliasing`), the strongest peak that is not a harmonic is $-38.9$ dBFS with NAIVE and $-48.8$ dBFS band-limited, where what remains comes from the few harmonics the 4-point residuals cannot fully remove near the top of the band.

### M3.4 Cumulative tables and band-limiting by selection

The 32 tables of $N_{\mathrm{tab}} = 2048$ points hold the partial sums,

$$ (eq:tables)
T_n[i] = s \sum_{k=1}^{n} a_k \sin\!\left(\frac{2\pi k i}{N_{\mathrm{tab}}} + \varphi_k\right), \qquad
s = \min\!\left(\frac{4}{\pi},\ \frac{2}{\max_i \lvert \sum_{k=1}^{32} a_k \sin(2\pi k i / N_{\mathrm{tab}} + \varphi_k) \rvert}\right),
$$

and a voice with phase step $\Delta t$ cycles per sample plays

$$ (eq:nplay)
n_{\mathrm{play}} = \min\!\left(H,\ \left\lceil \frac{1}{2\Delta t} \right\rceil - 1\right),
$$

where $H$ is HARMONICS (NAIVE: $n_{\mathrm{play}} = H$). Every harmonic $k \le n_{\mathrm{play}}$ then satisfies $k\,\Delta t < \tfrac12$, so the table is alias-free at that pitch; one set serves every pitch and sample rate, and a sample-rate change needs no rebuild. At C8 (4186 Hz) at 48 kHz the voice plays table 5, and nothing folded comes within 165 dB of the fundamental (`FourierDspTests`). One scale $s$ serves all 32 tables: $4/\pi$ unless the full wave would peak above 2 (twice a full-height wave), so adding harmonics never changes the level of those already there. Table changes are crossfaded linearly over 5 ms; a new set is entered with the decaying offset $d\,(1 - n/N_{5\,\mathrm{ms}})$, $d = y_{\mathrm{last}} - T'_n(t)$, so the old set is never read again.

### M3.5 Catmull–Rom reads

With $f$ the fraction between points $y_1$ and $y_2$,

$$ (eq:cr)
y(f) = y_1 + \tfrac12(y_2 - y_0)f + \bigl(y_0 - \tfrac52 y_1 + 2y_2 - \tfrac12 y_3\bigr)f^2 + \bigl(\tfrac12(y_3 - y_0) + \tfrac32(y_1 - y_2)\bigr)f^3 .
$$

For a sinusoid sampled at $P$ points per cycle its error falls as $P^{-4}$: harmonic 32 of a 2048-point table has $P = 64$ and a worst error of $1.5\times10^{-5}$ of its amplitude ($-96$ dB), the fundamental ($P = 2048$) below $-180$ dB (measured by evaluating the interpolator against the exact sine).

### M3.6 Analysing a drawn cycle

For a drawn cycle $x[i]$, $i = 0,\dots,N_{\mathrm{cyc}}-1$, $N_{\mathrm{cyc}} = 256$:

$$ (eq:dft)
c_k = \frac{2}{N_{\mathrm{cyc}}}\sum_{i} x[i]\cos\frac{2\pi k i}{N_{\mathrm{cyc}}}, \quad s_k = \frac{2}{N_{\mathrm{cyc}}}\sum_{i} x[i]\sin\frac{2\pi k i}{N_{\mathrm{cyc}}}, \quad
A_k = \sqrt{c_k^2 + s_k^2}, \quad \varphi_k = \operatorname{atan2}(c_k, s_k),
$$

so that $c_k\cos\theta + s_k\sin\theta = A_k\sin(\theta+\varphi_k)$, and $a_k = A_k / g_h$ for $k = 1,\dots,32$, all scaled by $1/\max_k a_k$ if that exceeds 1. The mean ($k = 0$) is dropped. A cycle made of harmonics $1,\dots,32$ alone is recovered within $10^{-5}$ (`CycleAnalysisTests`), and a drawn square returns the square levels (eq. \eqref{eq:sq}) on the odd harmonics.

> **Phase Deafness and its Limit.** Steady harmonics are heard by their levels $a_k$, not their phases: ZERO PHASE sets every $\varphi_k = 0$ and changes the drawn cycle but not the sound, because $s$ in eq. \eqref{eq:tables} depends on the phases only when a wave would peak above 2. A nonlinearity after the oscillator (FOLD, DRIVE, the soft clipper) responds to the waveform itself, so there the phases matter again.

> **Defaults Leave the Arithmetic Untouched.** With NAIVE and CUSTOM off the oscillator runs its v1.11 code path, and sessions without `<Harmonics>` or `<Drawing>` render exactly as before.

### M3.7 The sine folder

FOLD (`Sculpt.h`) bends large excursions back instead of flattening them. With drive $D_F$ and MIX $M_F$ the folded wave is

$$ (eq:folder)
F(x) = \sin\!\left(\frac{\pi}{2}\,D_F\,x\right), \qquad y = (1 - M_F)\,x + M_F\,F(x).
$$

Drive 1 is not transparent ($F(x) = \sin\frac{\pi}{2}x$ already bends $x$); MIX 0 is the neutral setting. The sine's power series contains cubic and higher powers, which generate harmonics; $F$ is odd, so for a symmetric input the generated harmonics are odd, by the symmetry argument of Chapter M6 (§M6.5), but the components newly generated can exceed Nyquist and fold by eq. \eqref{eq:fold}.

## M4. Sample resampling and interpolation

Pitch-shifting sampled audio is formulated as a variable-rate discrete resampling problem (`SampleData.h`, `SampleReader.h`).

### M4.1 Playback rate calculation

Given a MIDI `note`, mapped `root` key, prepared file sample rate $F_{\mathrm{file}}$, and host sample rate $F_s$, the sample read increment per host sample is:

$$ (eq:rate)
\mathrm{rate} = 2^{(\mathrm{note}-\mathrm{root})/12} \times \frac{F_{\mathrm{file}}}{F_s}, \qquad \mathrm{position}_{n+1} = \mathrm{position}_n + \mathrm{rate}
$$

Each semitone scales the traversal rate by $2^{1/12}$, and transposing one octave upward doubles both pitch and traversal rate. Since v1.9.0 the increment is multiplied per sample by the pitch ratio $r[n]$ (eq. \eqref{eq:oscstep}).

### M4.2 Catmull–Rom cubic interpolation

At fractional sample offset $t \in [0,1)$ across four neighboring stored samples $P_0, P_1, P_2, P_3$, NeonSynth performs Catmull–Rom cubic interpolation [Catmull–Rom 1974] passing through $P_1$ and $P_2$ with $C^1$ continuity (continuous first derivative), evaluated via Horner's nested multiplication:

$$ (eq:horner)
y(t) = c_0 + t\bigl(c_1 + t(c_2 + t \cdot c_3)\bigr)
$$

where $c_0 = P_1$, $c_1 = \tfrac12(P_2 - P_0)$, $c_2 = P_0 - \tfrac52 P_1 + 2P_2 - \tfrac12 P_3$ and $c_3 = \tfrac12(P_3 - P_0) + \tfrac32(P_1 - P_2)$ (with buffer padding ensuring boundary-safe reads).

### M4.3 Prefiltered decimation levels

To attenuate high-frequency content that would alias during upward transposition, `SampleData.h` precomputes three versions of each imported mono sample ($-1$ dBFS normalized, 24-bit quantized, max 60 s) at load time:

1.  Original rate ($F_{\mathrm{file}}$)

2.  Half rate ($F_{\mathrm{file}}/2$)

3.  Quarter rate ($F_{\mathrm{file}}/4$, decimated again from the half-rate table)

The half-rate and quarter-rate tables are band-limited prior to decimation using an $N = 95$-tap Blackman-windowed sinc low-pass FIR filter (cutoff $0.21$ of the input rate, unity gain at DC; $0 \le n \le N-1$), trading a slightly wider main lobe for strong sidelobe suppression:

$$ (eq:blackman)
w[n] = 0.42 - 0.5\cos\!\left(\frac{2\pi n}{N-1}\right) + 0.08\cos\!\left(\frac{4\pi n}{N-1}\right)
$$

> **Transposition Bounds of the Three-Tier Table.** At note-on, `SampleReader.h` selects the highest-rate table whose effective playback increment satisfies $\mathrm{rate} \le 2^{3/12} \approx 1.19$ (three semitones above unity). Because only three decimation tiers ($1\times$, $1/2\times$, $1/4\times$) are stored, extreme upward transposition—such as playing more than 27 semitones above `root` when $F_{\mathrm{file}} = F_s$ (yielding $\mathrm{rate}_{\mathrm{orig}} > 4 \cdot 2^{3/12} \approx 4.76$)—causes even the quarter-rate table to exceed that bound. Since v1.9.0 the bound applies to $\mathrm{rate}\cdot r[n]$, and bend, LFO and vibrato can add up to 37 semitones ($r \le 2^{37/12} \approx 8.5$; eq. \eqref{eq:levels}). This three-level architecture is therefore a practical, memory-bounded anti-aliasing compromise rather than an arbitrary-ratio resampler.

## M5. Granular synthesis

The granular engine (`GrainCloud.h`) overlaps short windowed excerpts of a prepared mono sample, decoupling the source scan trajectory from per-grain playback rate:

$$ (eq:grain)
\mathrm{grain}_j[n] = w\!\left(\frac{n - \mathrm{onset}_j}{\mathrm{duration}_j}\right) \times \mathrm{sample}\bigl(\mathrm{start}_j + \mathrm{rate}_j\,(n - \mathrm{onset}_j)\bigr), \qquad
\mathrm{output}[n] = G_{\mathrm{scale}} \sum_j \mathrm{grain}_j[n]
$$

where $\mathrm{sample}(\cdot)$ is the Catmull–Rom read of eq. \eqref{eq:horner} on the copy chosen for the grain's rate (Chapter M4).

### M5.1 Polynomial window function

Rather than evaluating a trigonometric raised-cosine Hann window per sample, NeonSynth uses a computationally efficient $C^1$-smooth polynomial bell on normalized grain progress $u \in [0,1]$:

$$ (eq:window)
w(u) = \bigl[4u(1-u)\bigr]^2, \qquad w(0) = w(1) = 0, \quad w'(0) = w'(1) = 0, \quad w(0.5) = 1
$$

Zero value and zero slope at both endpoints eliminate boundary clicks while requiring only multiplications and subtractions inside the inner loop.

### M5.2 Overlap gain scaling and pool management

To prevent excessive amplitude buildup as grain density or duration increases, output gain is normalized by the square root of the expected overlap (density $\times$ duration):

$$ (eq:gscale)
G_{\mathrm{scale}} = \frac{1}{\sqrt{\max(1,\ \mathrm{density} \times \mathrm{duration})}}
$$

This scaling assumes roughly uncorrelated grains. Onset intervals are jittered by $\pm 30\%$ around the nominal period to avoid periodic ringing, and pitch jitter of $\delta$ cents scales per-grain playback rate by $2^{\delta/1200}$. Active grains are capped at 32 simultaneous voices; when all 32 slots are occupied, new grain onsets are skipped rather than truncating active grains.

Since v1.12.0 the size $Z$ and density $\rho$ in eq. \eqref{eq:gscale} glide linearly over $T_{\mathrm{gl}} = 20$ ms when changed during a note, and the onsets, the grain lengths and the gain follow the glide sample by sample: from $G_0 = G(Z_0,\rho_0)$ at the block's start to $G_1 = G(Z_1,\rho_1)$ at its end,

$$ (eq:gglide)
G[n] = G_0 + \frac{n}{N}\,(G_1 - G_0), \qquad 0 \le n < N,
$$

while with neither moving the constant gain of eq. \eqref{eq:gscale} is used unchanged. Jumping density from 10 to 200 grains per second (an overlap gain from 1 to 0.25), the level just after the change is 1.000 of its old value and about 0.35 ten milliseconds later, halfway through the glide (`GranularTests`). The prefiltered copy (Chapter M4) is chosen from the grain's rate *including* its jitter, $r = r_{\mathrm{note}}\,r_{\mathrm{pitch}}\,2^{\delta/1200}$, so that $r/2^{\ell} \le 2^{3/12}$ on copy $\ell$ for every grain; a grain whose jitter does not change $\ell$ keeps the pre-v1.12 arithmetic. Up to v1.11.1 the copy was chosen for the note's rate alone and the jitter applied afterwards, so a grain jittered up could read the full-rate copy faster than the limit and alias (with the note 2.5 semitones up and 100 cents of jitter, at a step of up to $2^{3.5/12} \approx 1.224$); the highest step any grain now takes is $1.1889$ (`GranularTests`).

### M5.3 Fixed-point position stepping and SIMD consistency

Grain read positions advance using 32.32 fixed-point arithmetic (32 integer bits and 32 fractional bits in a 64-bit integer representation), enabling fast, drift-free fractional increments across long playback spans. Rendering loops target scalar, SSE2, and AVX2 execution paths with fused multiply-add (FMA) contraction disabled so numerical rounding remains consistent across CPU instruction sets. Under pitch modulation (v1.9.0) the voice renders the cloud in chunks of at most 32 samples, each at the pitch ratio of its first sample: new grains start at that pitch on the copy that suits it, and running grains rescale their integer step once per chunk (eq. \eqref{eq:grainstep}), before the inner loop, so the three paths stay bit-identical; at an unchanged ratio the step is untouched.

> **Decoupled Scan vs. Per-Grain Playback.** Source selection (`Position` + `Scan` + `Spray`) is sampled only at each grain's onset. Freezing `Scan` halts cursor movement across the source buffer while active grains continue playing to completion; negative `Scan` moves the selection cursor backward through the buffer without reversing audio inside individual grains.

### M5.4 Size spread, pan spread and the constant-power laws

Version 1.16.5 gives each grain two more random properties, drawn when the grain starts: its length and its place between the speakers. With both knobs at 0 the generator is not called and the cloud is v1.16.2's.

**Size.** With SIZE SPREAD $\xi_Z \in [0,1]$ and a uniform draw $\upsilon \in [0,1)$, a grain's length is

$$ (eq:sizespread)
\mathrm{duration} = \operatorname{clamp}\!\left(\mathrm{Size} \times \bigl(1 + \xi_Z\,(2\upsilon - 1)\bigr),\ 5\,\mathrm{ms},\ 500\,\mathrm{ms}\right),
$$

so the lengths lie within $\mathrm{Size} \times (1 \pm \xi_Z)$, as far as the cloud's limits allow.

**Pan laws.** A pan law maps a position $q \in [-1, 1]$ to two gains $g_L, g_R$. Two laws serve as the comparison, and the difference is what happens to the power, the squared sum of the channels, as a source moves:

$$ (eq:panlaws)
\begin{aligned}
\text{linear:} \quad & g_L = \frac{1 - q}{2},\quad g_R = \frac{1 + q}{2},\quad g_L + g_R = 1,\quad g_L^2 + g_R^2 = \frac{1 + q^2}{2} \\
\text{constant power:} \quad & g_L = \cos\theta,\quad g_R = \sin\theta,\quad g_L^2 + g_R^2 = 1,\quad \theta = \frac{\pi (q + 1)}{4}
\end{aligned}
$$

The linear law keeps the sum of the amplitudes constant and lets the power fall to half at the centre, 3 dB below the edges. The constant-power law keeps $g_L^2 + g_R^2$ the same everywhere, which is the right thing when the source's energy should not depend on where it is. NeonSynth's law (§16.1) is the second multiplied by $\sqrt2$, so that $g_L^2 + g_R^2 = 2$ at every position and a centred voice has gain 1 in each channel, as it had before panning existed.

Each grain $j$ takes a place $q_j = \operatorname{clamp}\bigl(q_v + \xi_P\,(2\upsilon_j - 1),\ -1,\ 1\bigr)$, where $q_v$ is the voice's own place (§16.1, from the note and WIDTH), $\xi_P$ is PAN SPREAD and $\upsilon_j$ a uniform draw on $[0,1)$. The clamp piles up the offsets that would leave the field at its edges: a voice near the right edge puts a share of its grains exactly at $q = 1$. Its two gains are `GrainMovement::panGains`. If the grains are uncorrelated their powers add, and the cloud's total power is

$$ (eq:cloudpower)
\mathrm{E}\bigl[y_L^2 + y_R^2\bigr] = \sum_j \bigl(g_L(q_j)^2 + g_R(q_j)^2\bigr)\,P_j = 2 \sum_j P_j
$$

whatever the places $q_j$ are, $P_j$ being grain $j$'s own power. The spread therefore moves power between the channels and not out of the sum. Grains that overlap in time and read the same part of the sample are correlated, not uncorrelated, so the identity is only approximate; `GranularTests` requires the cloud's level to stay within 0.5 dB at any PAN SPREAD from 10 to 100%, and `GrainMovementTests`, through the whole voice, within 1.5 dB of the level at 0.

### M5.5 Mid and side

The voice after the cloud is mono (an amplitude envelope, drive, ring, the filter and the feedback tap, all in one signal), and v1.16.5 keeps that path unchanged for the mid, $y_{\mathrm{mid}} = (y_L + y_R)/2$, and sends the side, $y_{\mathrm{side}} = (y_L - y_R)/2$, through a copy of the gain and the filter with a state of its own (`StereoCloud`); the voice then writes $y_L = y_{\mathrm{mid}} + y_{\mathrm{side}}$ and $y_R = y_{\mathrm{mid}} - y_{\mathrm{side}}$. The linear part of the filter treats the two alike, but its drive and its resonance's saturation are nonlinear and act on $y_{\mathrm{mid}}$ and $y_{\mathrm{side}}$ separately, a close approximation and not the result of filtering $y_L$ and $y_R$ one by one; the choice keeps the mid exactly the mono cloud's path. Whatever the voice adds that is not the cloud (the → DELAY comb's return, a Sample note fading out) goes to the mid only, so it sits in the centre while the stereo path runs. The path runs only from the first block in which PAN SPREAD is above 0 until the cloud has ended, and when it starts the filter's state is divided between $y_{\mathrm{mid}}$ and $y_{\mathrm{side}}$ in the proportions the grains then sounding have. The grains carry the voice's pan $q_v$, so while $q_v$ glides (WIDTH, 20 ms) the cloud is rendered in 32-sample chunks, each at the glide's value at its middle sample. When the cloud ends (its last grains after a note, or the retiring grains of a voice taken for another source) the routing returns to the voice's pan over the same 20 ms: with $\nu$ running from 1 to 0,

$$ (eq:panreturn)
y_L = y_{\mathrm{mid}}\bigl(\nu + (1 - \nu)\,g_L\bigr) + \nu\,y_{\mathrm{side}}, \qquad y_R = y_{\mathrm{mid}}\bigl(\nu + (1 - \nu)\,g_R\bigr) - \nu\,y_{\mathrm{side}},
$$

so the new note is placed by its pan again and the side's ring fades out without a step.

### M5.6 Scan sync

With SCAN SYNC on, SCAN's size picks one of nine divisions (the LFO's, eq. \eqref{eq:lfophase}, ordered by length, with 1/8T before 1/16 because a third of a beat is longer than a quarter of one) by cutting its range, $\mathrm{SCAN} \in [-2, 2]$, into nine bands, $j = \min\bigl(\lfloor 9\,\lvert\mathrm{SCAN}\rvert / 2 \rfloor,\ 8\bigr)$. If the division is $b_{\mathrm{div}}$ beats at a tempo of $\mathrm{bpm}$ beats a minute, the head crosses the sample in $T_{\mathrm{scan}} = 60\,b_{\mathrm{div}}/\mathrm{bpm}$ seconds, so its offset advances by

$$ (eq:scansync)
\Delta\mathrm{offset} = \pm \frac{1}{T_{\mathrm{scan}} F_s} \quad \text{sample lengths per output sample (+ for positive SCAN)}
$$

and with a host playing the offset returns to 0 at the start of each cycle of $\max(\text{bar}, b_{\mathrm{div}})$ beats, counted as the LFO counts its bar divisions: from beat 0, or, after a change of time signature, from the host's last bar line (eq. \eqref{eq:barpos}). The tempo is the LFO's too: the host's whenever it reports one, playing or stopped, else the sequencer's TEMPO. The crossing time is exact at any tempo, which is a consequence of working in musical time and not of any measurement.

## M6. Sidebands and memory: ring modulation, FM, CHOP and CHARACTER

Version 1.13.0 adds a sine carrier to every voice, used for ring modulation and for FM by phase (`RingFm.h`, `Oscillator.h`, `NeonSynthVoice.h`), draws CHOP's steps at sixteen depths (`Chop.h`), and puts a pruned Volterra series on the summed voices (`Volterra.h`).

### M6.1 The carrier: a renormalised rotating phasor

The carrier's frequency is $f_{\mathrm{car}}[n] = R\, f_{\mathrm{note}}\, r[n]\, 2^{o[n]}$ with TRACK on ($R$ = RATIO $\in[0.5, 8]$; $r$ and $o$ of eqs. \eqref{eq:ratio} and \eqref{eq:glideratio}) or HZ $\in[1, 5000]$ with TRACK off, its step $\theta = 2\pi\min(f_{\mathrm{car}}/F_s,\, 0.49)$. With $z = \mathrm{re} + j\,\mathrm{im}$, one sample is a rotation, and the output is the imaginary part:

$$ (eq:phasor)
z[n+1] = z[n]\, e^{j\theta}, \qquad c[n] = \operatorname{Im} z[n] = \sin\varphi[n]
$$

In floating point $|e^{j\theta}|$ is $1 + \epsilon$ with $|\epsilon| \lesssim u$, so $|z|$ drifts. Once per block the length is corrected by one Newton step for $1/\sqrt{a}$ at $a = |z|^2$:

$$ (eq:newton)
\lambda = \tfrac32 - \tfrac12 |z|^2, \quad z \leftarrow \lambda z: \qquad
|z|^2 = 1 + e \;\Longrightarrow\; |\lambda z| = \sqrt{1+e}\,\bigl(1 - \tfrac{e}{2}\bigr) = 1 - \tfrac38 e^2 + O(e^3),
$$

so an error of order $e$ becomes one of order $e^2$; between corrections a block adds a few hundred roundings of about $10^{-16}$ each. When $\theta$ changes by $d$ with $|d| < 0.01$ the rotation is itself rotated by $\cos d \approx 1 - \tfrac{d^2}{2} + \tfrac{d^4}{24}$ and $\sin d \approx d - \tfrac{d^3}{6} + \tfrac{d^5}{120}$, an error below $d^6/720 < 2\times10^{-15}$; a larger change recomputes $\cos\theta$, $\sin\theta$. Measured over a minute: $\bigl||z| - 1\bigr| \le 2.1\times10^{-14}$ (steady), $2.5\times10^{-12}$ (vibrato); with vibrato the carrier stays within $6\times10^{-8}$ of the exact sine over its first second (`RingFmTests`).

### M6.2 Amplitude and ring modulation: product to sum

Multiplying two sines gives their sum and difference frequencies. For a partial $a\sin\alpha$ and a modulating sine $\sin\beta$,

$$ (eq:p2s)
a\sin\alpha\,\sin\beta = \frac{a}{2}\cos(\alpha - \beta) - \frac{a}{2}\cos(\alpha + \beta).
$$

Amplitude modulation, ring modulation and CHOP (§M6.4) all follow from this identity.

**Amplitude modulation** multiplies the partial by $1 + m\sin\beta$, where $m$ is the depth:

$$ (eq:am)
(1 + m\sin\beta)\,a\sin\alpha = a\sin\alpha + \frac{ma}{2}\cos(\alpha - \beta) - \frac{ma}{2}\cos(\alpha + \beta).
$$

The partial stays, and gains two sidebands, each at $m/2$ of its amplitude. The LFO's tremolo (§M7.2) is this case with a slow modulator: its sidebands sit so close to each partial that they are heard as movement, not as new tones.

**Ring modulation** leaves out the 1, and with it the partial itself: only the two sidebands remain. It is named after the ring of four diodes that computed it in analog equipment; radio engineers call it double-sideband suppressed-carrier modulation. In their terms the "carrier" is the note's every partial, and the modulating sine is what NeonSynth calls its carrier, $c[n]$ at $f_{\mathrm{car}}$. With MIX $M_r \in [0,1]$ the voice's signal becomes

$$ (eq:ring)
y[n] = (1-M_r)\,x[n] + M_r\,x[n]\,c[n] = x[n]\bigl(1 + M_r\,(c[n] - 1)\bigr),
$$

the second form being the one computed. A harmonic $k f_0$ of amplitude $a$ is replaced by $k f_0 + f_{\mathrm{car}}$ and $\lvert k f_0 - f_{\mathrm{car}}\rvert$, each at amplitude $M_r\,a/2$ ($-6.02$ dB at full MIX), plus $(1-M_r)\,a$ at $k f_0$.

With $f_{\mathrm{car}} = R f_0$ the products are $(k \pm R) f_0$: harmonics of $f_0$ for every $k$ if and only if $R \in \mathbb{Z}$. For any other $R$ they fall between the harmonics, and the ear hears a clang, a bell or a metallic tone. For $R = 1.41$ the products fall at $0.41$, $0.59$, $2.41$, $3.41, \dots$ times $f_0$; for A3 (220 Hz) with its carrier at 310.2 Hz the lower sidebands are 90, 130, 350, 570 … Hz and the upper ones 530, 750, 970 … Hz: two interleaved series, neither on a multiple of 220. With MIX $M_r < 1$ the original partials remain, at $1 - M_r$ of their level, beside sidebands at $M_r/2$. A product of 0 Hz is a DC term ($R = 1$: $\sin^2\alpha = \tfrac12 - \tfrac12\cos 2\alpha$). The ring follows the band-limited oscillator, so with harmonics up to $F_s/2$ and $f_{\mathrm{car}} \le 0.49F_s$ an upper product can reach $0.99F_s$; any with $k f_0 + f_{\mathrm{car}} > F_s/2$ folds to $\lvert k f_0 + f_{\mathrm{car}} - mF_s\rvert$ (eq. \eqref{eq:fold}). Measured: RATIO 2, $M_r = 1$, a sine: $f_0$ and $3f_0$ at $-6.021$ dB, everything else at or below $-149.8$ dB.

**Beats** are the same identity read the other way. Two sines of nearly equal frequency that are added, not multiplied, equal one sine at their mean frequency times a slow cosine:

$$ (eq:beat)
\sin 2\pi f_1 t + \sin 2\pi f_2 t = 2\cos\bigl(\pi (f_2 - f_1)\,t\bigr)\,\sin\bigl(\pi (f_1 + f_2)\,t\bigr), \qquad
f_{\mathrm{beat}} = \lvert f_2 - f_1\rvert .
$$

The loudness follows the size of the cosine, which peaks twice in each of its cycles, so it swells and fades at the full difference frequency: 440 Hz and 442 Hz beat twice a second. No new frequency appears, because nothing was multiplied. Two voices on the same pitch beat this way when they are slightly apart in tuning, which is one reason voice stealing first takes a voice already playing that pitch (§1.5).

### M6.3 Frequency and phase modulation: the Jacobi–Anger expansion

Modulating the frequency of a sine with another sine at $f_m$ gives the original frequency plus sidebands at every multiple of $f_m$ on both sides of it, not one pair as amplitude modulation does. Their amplitudes are Bessel functions of the modulation index $\beta$, the peak frequency deviation $\Delta f$ over the modulating frequency; the larger $\beta$, the further out they carry significant energy. This section derives that result, and shows that modulating the phase, which is what NeonSynth does, gives the same signal.

The generating function of the Bessel functions of the first kind, $\exp\!\bigl(\tfrac{\beta}{2}(t - t^{-1})\bigr) = \sum_{n\in\mathbb{Z}} J_n(\beta)\,t^n$, evaluated at $t = e^{j\varphi}$ (where $t - t^{-1} = 2j\sin\varphi$) gives

$$ (eq:jacobi)
e^{j\beta\sin\varphi} = \sum_{n=-\infty}^{\infty} J_n(\beta)\, e^{jn\varphi},
\qquad
\sin(\theta + \beta\sin\varphi) = \operatorname{Im}\bigl(e^{j\theta} e^{j\beta\sin\varphi}\bigr) = \sum_{n=-\infty}^{\infty} J_n(\beta)\,\sin(\theta + n\varphi),
$$

with $J_{-n}(\beta) = (-1)^n J_n(\beta)$. A carrier at $f_0$ phase-modulated by a sine at $f_{\mathrm{car}}$ with peak deviation $I$ radians therefore has sidebands at $f_0 + n f_{\mathrm{car}}$ of amplitude $\lvert J_n(I)\rvert$. Its instantaneous frequency is $f_0 + I f_{\mathrm{car}}\cos\varphi$, a peak deviation $\Delta f = I f_{\mathrm{car}}$, so the FM index $\beta = \Delta f / f_{\mathrm{car}}$ equals $I$: phase and frequency modulation by a sine are the same signal, and NeonSynth's INDEX ($I \in [0, 10]$) is $\beta$. The oscillators read their wave at

$$ (eq:pmread)
t_{\mathrm{read}}[n] = \operatorname{frac}\!\left(t[n] + \frac{I\,c[n]}{2\pi}\right),
$$

while $t$ itself advances by the note's step $\Delta t$ (eq. \eqref{eq:oscstep}). Harmonic $k$, $\sin 2\pi k t_{\mathrm{read}}$, is then phase-modulated with index $kI$. Measured sidebands agree with $\lvert J_n(I)\rvert$ to 0.000 dB at $I = 1$, $2.4$ and $5$ (sine, and CUSTOM with one harmonic). Some values help the ear. At $I = 1$, $J_0 = 0.77$, $J_1 = 0.44$ and $J_2 = 0.11$: a little brightness. At $I = 2.4$, close to the first zero of $J_0$ ($2.405$), the component at $f_0$ almost vanishes ($J_0(2.4) = 0.0025$, $-52$ dB) while $J_1 = 0.52$ and $J_2 = 0.43$ dominate, provided no reflected sideband lands on $f_0$ (at $f_{\mathrm{car}} = f_0$ the one at $f_0 - 2f_{\mathrm{car}} = -f_0$ does). At $I = 5$ the energy spreads to about $I + 1 = 6$ sidebands each side, as Carson's rule predicts: the bandwidth that holds about 98% of the power of a signal of modulation index $\beta$ and modulating frequency $f_m$ is

$$ (eq:carson)
\mathrm{BW} \approx 2\,(\Delta f + f_m) = 2\,(\beta + 1) f_m, \qquad \beta = \frac{\Delta f}{f_m}.
$$

At a whole-number RATIO the lower sidebands $f_0 - n f_{\mathrm{car}}$ reflect through 0 Hz onto harmonics of $f_0$, where they add to or cancel what is there; that is why whole-number ratios sound harmonic and the others metallic. Frequency and phase modulation differ only when the modulator changes: in FM proper a fixed frequency deviation gives an index that falls as the modulator's frequency rises, whereas in phase modulation the index is the depth itself, whatever the modulator's frequency, so a patch keeps its brightness across the keyboard when the modulator tracks the note. Yamaha's FM synthesizers compute phase modulation for that reason, and so does NeonSynth.

**Band-limiting.** The residuals of eq. \eqref{eq:residuals}, CHOP's edges and Random's steps are given the read point's own step, and CUSTOM's table is chosen for the read point's fastest possible speed. Since $\bigl|\tfrac{d}{dn}\tfrac{I\sin\varphi}{2\pi}\bigr| \le I\,\theta/2\pi = I\,\mathrm{step}_{\mathrm{car}}$:

$$ (eq:pmstep)
\Delta t_{\mathrm{eff}}[n] = \operatorname{clamp}\!\bigl(\lvert\Delta t + \delta[n] - \delta[n-1]\rvert,\ 10^{-6},\ 0.49\bigr),\quad \delta = \tfrac{I c}{2\pi}, \qquad
n_{\mathrm{play}} = \min\!\left(H,\ \left\lceil \frac{1}{2(\Delta t + I\,\mathrm{step}_{\mathrm{car}})} \right\rceil - 1\right)
$$

(cf. eq. \eqref{eq:nplay}): every played harmonic $k \le n_{\mathrm{play}}$ has instantaneous frequency $k(\Delta t + \dot\delta) < \tfrac12$ cycles per sample. The cost is a darker wave at high INDEX and high carrier frequencies, since fewer harmonics fit; the sidebands beyond the instantaneous-frequency range are the Bessel tails, which fall away quickly, but not fast enough at the top of the keyboard, and those above $F_s/2$ fold back (eq. \eqref{eq:fold}). Measured on a sine at 48 kHz with the filter off (the energy outside the frequencies $f_0 + n f_{\mathrm{car}}$), the folded part stays 71 dB or more below the tone up to C6 at RATIO 1 and any INDEX; at C7 it is $-72$, $-54$ and $-17$ dB at INDEX 3, 6 and 10 at RATIO 1, and $-65$, $-24$ and $-4$ dB at RATIO 1.41.

### M6.4 CHOP's drawn depths

CHOP multiplies the wave by a mask that repeats $16C$ times per cycle (Comb $C$). With Overtone $o \in [0,2]$ and step depths $d_k \in \{0,\dots,15\}$ (four bits each in one 64-bit word), the mask on segment $s = \lfloor 16 C\,t\rfloor$ is

$$ (eq:chopdepth)
g_s = 1 - \phi_{\mathrm{seg}}\, o\,\frac{d_{s \bmod 16}}{15}, \qquad \phi_{\mathrm{seg}} = \operatorname{clamp}\!\left(\frac{N_{\mathrm{seg}}-2}{2},\,0,\,1\right),\quad N_{\mathrm{seg}} = \frac{1}{16\,C\,\Delta t}
$$

($N_{\mathrm{seg}}$ is the segment's length in samples; $\phi_{\mathrm{seg}} = 1$ with NAIVE, where there is no fade). The cut is at full depth for $N_{\mathrm{seg}} \ge 4$ samples, fades linearly between 4 and 2, and is zero for $N_{\mathrm{seg}} \le 2$, so that segments narrower than the 4-point correction kernel cannot alias; the fade scales every step's cut alike, drawn depths included. Up to v1.12.0 the steps were binary, $d_k = 15\,p_k$, and $g = 1 - \phi_{\mathrm{seg}}\, o\, p_k$: depths 0 and 15 are computed exactly as before. At a boundary between segments the output jumps by the waveform's value at the edge times the mask's change of gain, which is the jump height $J$ of eq. \eqref{eq:residuals}; the BLEP correction is scaled accordingly. The mask is periodic in $t$ with period $1/C$, so its Fourier series contains only multiples of $C f_0$, and by eq. \eqref{eq:p2s} each harmonic $k f_0$ gains components at $(k \pm mC) f_0$: CHOP redistributes energy among harmonics at any depths and never adds an inharmonic one. It is amplitude modulation whose modulator is locked to the oscillator, so the pitch stays $f_0$ whatever the pattern. A modulator at a frequency unrelated to the note, such as the ring's carrier at a RATIO that is not a whole number (§M6.2), is what puts sidebands between the harmonics.

*Background reading for §M6.2 to §M6.4: L. Gunther, The Physics of Music and Color (Springer, 2019), Chapter 8, Complex Waves.*

### M6.5 The pruned Volterra series

A Volterra series of memory $N$ generalises convolution to products of past inputs: a linear filter, plus filters acting on products of two, three or more past input samples,

$$ (eq:volterrafull)
y[n] = \sum_i h_1[i]\, x[n - i] + \sum_i \sum_j h_2[i, j]\, x[n - i]\, x[n - j] + \sum_i \sum_j \sum_k h_3[i, j, k]\, x[n - i]\, x[n - j]\, x[n - k] + \ldots
$$

Its diagonal (pruned) form keeps only the terms with one index per order, $i = j = k$, 64 coefficients per order. CHARACTER uses that form, with $x\lvert x\rvert$ in place of $x^2$ in the second term and $N = 64$ taps at the 3$\times$ rate,

$$ (eq:volterra)
y[n] = \sum_{i=0}^{N-1} h_1[i]\,x[n-i] + \sum_{i=0}^{N-1} h_2[i]\,x[n-i]\,\lvert x[n-i]\rvert + \sum_{i=0}^{N-1} h_3[i]\,x[n-i]^3,
$$

three memoryless maps (the identity, $x\lvert x\rvert$ and $x^3$) each followed by an FIR filter: three parallel branches whose outputs are added, so the harmonics that $x\lvert x\rvert$ creates are coloured by $h_2$, those of $x^3$ by $h_3$, while $h_1$ alone is a linear filter on the signal itself. The full kernels would need $N^2 = 4096$ and $N^3 = 262\,144$ coefficients. At the 3$\times$ rate 64 taps are 0.44 ms of memory at 48 kHz, so a set's frequency features move with the sample rate: Glass Harmonic's $h_1$ has a tap every eighth sample, a comb whose teeth are $3F_s/8$ apart, 18 kHz at 48 kHz (its first dip is near 9 kHz) and 36 kHz at 96 kHz.

**Odd symmetry.** Both $q(x) = x\lvert x\rvert$ and $x^3$ satisfy $f(-x) = -f(x)$. If $x$ has half-wave symmetry, $x(t + \tfrac{T}{2}) = -x(t)$ (a sine does), then so does $f(x)$, and so does any LTI filtering of it; and a $T$-periodic signal with half-wave symmetry has $\int_0^T y(t)e^{-j2\pi kt/T}dt = (1 + (-1)^{k+1})\int_0^{T/2}\cdots = 0$ for even $k$. Hence a sine yields odd harmonics only, whatever $h_1, h_2, h_3$ (measured even harmonics: $-143$ to $-153$ dB, the floor of single-precision arithmetic); in particular no sub-octave, since a frequency below the input's needs a divider, a state that flips every cycle, and no polynomial of present and past samples has one.

**Harmonic expansions.** For $x = A\sin\alpha$,

$$ (eq:cube)
x^3 = \frac{A^3}{4}\bigl(3\sin\alpha - \sin 3\alpha\bigr),
$$

and, since $\sin\alpha\lvert\sin\alpha\rvert$ is odd and half-wave symmetric, $b_n = \frac{2}{\pi}\int_0^{\pi}\sin^2\alpha\,\sin n\alpha\,d\alpha$ for odd $n$. With $\sin^2\alpha = \tfrac12(1 - \cos 2\alpha)$, $\int_0^\pi\sin n\alpha\,d\alpha = \tfrac2n$ and $\int_0^\pi\cos 2\alpha\sin n\alpha\,d\alpha = \tfrac{2n}{n^2-4}$:

$$ (eq:xabsx)
x\lvert x\rvert = A^2\sum_{n\ \mathrm{odd}} b_n\sin n\alpha, \qquad b_n = \frac{2}{\pi}\left(\frac1n - \frac{n}{n^2-4}\right) = -\frac{8}{\pi\,n\,(n^2-4)},
$$

so $b_1 = \tfrac{8}{3\pi}$, $b_3 = -\tfrac{8}{15\pi}$, $b_5 = -\tfrac{8}{105\pi}$, $b_7 = -\tfrac{8}{315\pi}$: $\lvert b_n/b_1\rvert = 3/(n(n^2-4))$ falls as $n^{-3}$ ($\lvert b_3/b_1\rvert = 1/5$, $-14$ dB; $\lvert b_5/b_1\rvert = 1/35$, $-31$ dB; $\lvert b_7/b_1\rvert = 1/105$, $-40$ dB), because $x\lvert x\rvert$ has a continuous slope but a jump in its curvature at every zero crossing. Each harmonic of the $h_2$ branch scales as $A^2$ ($+12.04$ dB per $+6.02$ dB of input) and the $h_3$ branch's 3rd as $A^3$ ($+18.06$ dB); measured exactly so. Through the filters the harmonic $n\omega$ of each branch is weighted by that branch's response, $H_2(n\omega)$ or $H_3(n\omega)$, and the fundamental gains $b_1 A^2 H_2(\omega) + \tfrac34 A^3 H_3(\omega)$ on top of $A H_1(\omega)$, a level-dependent gain: with positive kernels a set expands (Metallic Klang is 1.5 dB above unity at $-6$ dBFS and 0.3 dB at $-18$), with a negative cubic kernel it compresses. Against the fundamental, which grows as $A$, the harmonics of the $h_2$ branch grow 6 dB and the cube's 3rd 12 dB per 6 dB of input.

**Level matching.** Every set's three kernels are multiplied by $s = 1/\sum_i h_1[i]$ (VolterraFilter's values $\sum h_1$: 8.3 for Analog Warmth, 24 for Tape Slap, 3.1 for Glass Harmonic, 0.39 for Metallic Klang, 2.4 for Sub Octave and 2.5 for Bitecrusher; unmatched, MIX would act mostly as a volume control, up to $+27.6$ dB). Then $H_1(0) = 1$, and since $y$ is linear in the kernels the whole output scales by $s$: harmonic levels relative to the fundamental are unchanged for any input.

### M6.6 Oversampling a cubic, and the latency

If $x$ is band-limited to $B$, then $x^3$, whose spectrum is $X * X * X$ (the product of three components at $f_1, f_2, f_3$ lies at $f_1 \pm f_2 \pm f_3$), is band-limited to $3B$. At rate $PF_s$ nothing folds when

$$ (eq:os)
3B \le \frac{PF_s}{2}; \qquad B = 0.45\,F_s,\ P = 3:\quad 1.35\,F_s < 1.5\,F_s,
$$

whereas $P = 2$ satisfies only the weaker condition that folded components land above $F_s/2$ ($2F_s - 1.35F_s = 0.65F_s$), where the decimator removes them; the strict condition costs half as much again and leaves nothing to chance in the filter's transition band. $q(x)$ is not a polynomial and is not band-limited, but its harmonics fall as $n^{-3}$ (eq. \eqref{eq:xabsx}), so only high, weak harmonics fold into the audio band; the higher the tone, the lower, and so the stronger, the harmonic that folds back. For a full-scale 5 kHz sine the worst alias of any set is $-88.3$ dB, for Sub Octave, the strongest $x\lvert x\rvert$, and $-90.5$ to $-121.5$ dB for the others. For an 8011 Hz sine the 17th harmonic folds at the 3$\times$ rate to $144000 - 17 \cdot 8011 = 7813$ Hz, inside the audio band, where the decimator cannot remove it: Sub Octave's is $-82.4$ dB at $-6$ dBFS and $-77.1$ dB at full scale, and the others' are $-84.5$ dB or lower at full scale (`VolterraTests`). Both resampling filters are one linear-phase Kaiser-windowed sinc of $K = 181$ taps (cutoff $0.15$ of the 3$\times$ rate, $\beta_{\mathrm{K}} = 9.5$; $-89$ dB from $F_s/2$ up; flat to 19.2 kHz at 48 kHz within 0.001 dB, $-0.14$ dB at 20 kHz), applied polyphase. Each delays by $(K-1)/2 = 90$ high-rate samples, and the 64-tap kernels add nothing to the latency: they are not linear-phase, their delay is part of each set's sound, and an identity kernel ($h_1[0] = 1$) passes the input with no delay of its own (`VolterraTests`). So the stage's latency is

$$ (eq:latency)
N_{\mathrm{lat}} = \frac{2 \cdot \frac{K-1}{2}}{P} = \frac{180}{3} = 60 \text{ samples at the base rate, at any } F_s,
$$

and the dry path is delayed by $N_{\mathrm{lat}}$ so that $y = x[n-N_{\mathrm{lat}}] + \mathrm{MIX}\,(w[n] - x[n-N_{\mathrm{lat}}])$ does not comb-filter. The work per output sample and channel is $3 \cdot 3 \cdot 64 = 576$ multiply-adds for eq. \eqref{eq:volterra} plus $3 \cdot 64 + 192 = 384$ for the padded filter phases, about 960.

> **Defaults Leave the Arithmetic Untouched.** With MIX and INDEX at 0 (not gliding) the carrier is not run and every voice takes its v1.12 code path; with CHARACTER's MIX at 0 the stage is not called and no latency is reported; depths 0 and 15 are the old CHOP steps. Sessions from earlier versions render exactly as before.

## M7. Modulation: the LFO, pitch bend and vibrato

One LFO (`Lfo.h`) is rendered once per block into $m[n] \in [-1,1]$; `Modulation.h` adds the block's pitch bend and mod wheel (at their MIDI sample positions) and builds per-sample buffers shared by every voice.

### M7.1 LFO shapes, phase and click suppression

On phase $\vartheta \in [0,1)$ (the LFO's triangle starts at 0 and rises, like its sine, where the audio triangle of §2.1 starts at $-1$; triangle pieces on $[0,\frac14)$, $[\frac14,\frac34)$, $[\frac34,1)$; $u_k$ uniform on $[-1,1)$ per cycle, PRNG reseeded by `reset()`):

$$ (eq:shapes)
m_{\sin} = \sin 2\pi \vartheta, \quad
m_{\mathrm{tri}} = \{4\vartheta,\ 2-4\vartheta,\ 4\vartheta-4\}, \quad
m_{\mathrm{sq}} = 1 - 2\,[\vartheta \ge \tfrac12], \quad
m_{\mathrm{saw}} = 2\vartheta - 1, \quad m_{\mathrm{rnd}} = u_k
$$

$$ (eq:lfophase)
\vartheta[n+1] = \operatorname{frac}\!\left(\vartheta[n] + \rho/F_s\right), \quad
\rho = \operatorname{clamp}(\mathrm{rate},\, 0.02,\, 20) \ \text{or}\ \frac{\mathrm{bpm}}{60B}\ \text{(synced)}, \quad
\vartheta[n_0] = \operatorname{frac}(\mathrm{ppq}/B)
$$

with $B \in \{16, 8, 4, 2, 1, \frac12, \frac14, \frac13, \frac16\}$ beats (4 bars … 1/16T; the bar lengths in 4/4, see eq. \eqref{eq:bar}); $\vartheta[n_0]$ at block start applies only when synced to a playing host. A rate limiter follows each shape; a shape change crossfades linearly over $K = \operatorname{round}(0.01F_s)$ samples:

$$ (eq:slew)
y[n] = y[n-1] + \operatorname{clamp}\!\left(x[n] - y[n-1],\, \pm\Delta\right), \quad \Delta = \frac{2}{0.002\,F_s}; \qquad
m[n] = y_{\mathrm{old}}[n] + \tfrac{k}{K}\bigl(y_{\mathrm{new}}[n] - y_{\mathrm{old}}[n]\bigr)
$$

so $|\Delta y| \le 1000/F_s$ per sample: sine, triangle and saw ramps pass bit for bit (at 20 Hz the sine moves at most $2\pi \cdot 20 \approx 126$ s$^{-1}$, the triangle 80 and the saw 40, against a limit of 1000).

### M7.2 Pitch ratio, cutoff and tremolo

Bend $b\in[-1,1]$ (14-bit, any channel) scaled by range $R \in 0..24$ st (default 2); wheel $\mathrm{wh}\in[0,1]$ (CC 1, 14-bit with CC 33; CC 121 resets); vibrato $\chi \in 0..100$ cents (default 30) at 5.5 Hz; LFO depths $d_p \in \pm 12$ st, $d_c \in \pm 5$ oct, $A\in[0,1]$:

$$ (eq:ratio)
r[n] = 2^{\left(b[n]\,R \,+\, \mathrm{wh}[n]\,\frac{\chi}{100}\sin 2\pi\psi[n] \,+\, d_p[n]\,m[n]\right)/12}, \qquad \psi[n+1] = \operatorname{frac}\!\left(\psi[n] + 5.5/F_s\right)
$$

$$ (eq:modcutoff)
f_c[n] = \operatorname{clamp}\!\left(f_{\mathrm{knob}} \cdot 2^{\,\mathrm{env} + \mathrm{vel} + d_c[n]\,m[n]},\, 20\,\mathrm{Hz},\, 0.45F_s\right), \qquad
\mathrm{tr}[n] = 1 - A[n]\,\frac{1 - m[n]}{2} \;\in\; [1 - A,\, 1]
$$

where env $+$ vel is the exponent of eq. \eqref{eq:cutoff}. Bend glides by a linear ramp over 5 ms; $\mathrm{wh}$, $\chi$, $d_p$, $d_c$ and $A$ over 20 ms. A cutoff buffer forces the gliding path (eq. \eqref{eq:modcutoff} at every 16-sample update, 3000 updates per second at 48 kHz, 150 per cycle of the fastest LFO); $\mathrm{tr}$ scales the summed voices.

Pitch bend arrives as a 14-bit value $v \in 0..16383$, centred at 8192, and is normalised so that both ends reach exactly $\pm1$ and the centre is exactly 0:

$$ (eq:bend)
b = \frac{v - 8192}{8191}\ \ (v \ge 8192), \qquad b = \frac{v - 8192}{8192}\ \ (v < 8192).
$$

Twelve semitones up doubles the frequency and twelve down halves it, so equal deviations are symmetrical in pitch, not in hertz; a negative depth turns an LFO shape upside down. The vibrato's phase $\psi$ runs freely whether the wheel is up or not, and separately from the LFO, so both can be used together. Because an oscillator's phase accumulates its frequency, pitch modulation is frequency modulation: a vibrato of $\pm30$ cents at 5.5 Hz on A4 swings the frequency by $440\,(2^{0.3/12} - 1) \approx 7.7$ Hz, an index $\beta = \Delta f / f_m \approx 1.4$, with sidebands spaced 5.5 Hz apart, finer than the Spectrum display's bins (Chapter 18, 11.72 Hz). Carson's rule (eq. \eqref{eq:carson}) gives a bandwidth of about $2\,(7.7 + 5.5) \approx 26$ Hz, two of those bins, which is why a vibrating note shows as a widened peak rather than separate lines. The vibrato scales the pitch ratio of the whole sound, so harmonic $n$ moves by $n$ times the deviation of the fundamental, at the same rate, with index $n\beta$ ($1.4$, $2.8$ and $4.2$ for the first three): the common, proportional movement that perception research lists among the cues that help the ear fuse harmonics into one sound.

The tremolo gain $\mathrm{tr}[n]$ never exceeds 1, so turning AMP up cannot raise peaks into the soft clipper; for a sine LFO its mean is $1 - A/2$, so full depth averages about $-6$ dB. Writing $\mathrm{tr} = (1 - A/2) + (A/2)\,m$ shows the structure of amplitude modulation, a carrier plus sidebands: a sine LFO at $f_L$ adds components at $f \pm f_L$, each at $A/4$ of the input's amplitude. Square and Random shapes add more sidebands, softened by the slew of eq. \eqref{eq:slew}.

### M7.3 Per-source application

With the note's full-rate ratio $\varrho = 2^{(\mathrm{note}-\mathrm{root})/12} F_{\mathrm{file}}/F_s$, copy level $\lambda \in \{0,1,2\}$, and $n_0$ a grain chunk's first sample:

$$ (eq:oscstep)
\Delta\phi[n] = \min\!\left(r[n]\,\frac{f}{F_s},\; 0.49\right) \ \text{(oscillators, Random)}, \qquad
\mathrm{inc}[n] = \frac{\varrho\, r[n]}{2^{\lambda}} \ \text{(sample reader)}
$$

$$ (eq:levels)
\lambda \leftarrow \lambda + 1 \ \text{ while } \varrho\, r/2^{\lambda} > 2^{3/12}, \qquad
\lambda \leftarrow \lambda - 1 \ \text{ while } \varrho\, r/2^{\lambda-1} \le 2^{2/12}
$$

$$ (eq:grainstep)
s_j' = \bigl\lfloor s_j \cdot r[n_0]/r_j \bigr\rfloor \quad (32.32;\ r_j\text{: the ratio at the grain's start; chunks of } m \le 32 \text{ samples})
$$

Copy changes crossfade linearly over 2 ms; a grain bent up so far that it would read past its copy ends there (v1.11.1; in v1.11.0 its step shrank to fit each block, which made the result depend on the block size).

> **Bit-Identity Condition.** A buffer reaches the voices as a null pointer when it is neutral for the whole block: pitch $\Leftrightarrow r[n] = 1\ \forall n$; cutoff $\Leftrightarrow d_c[n]\,m[n] = 0\ \forall n$; the tremolo is skipped while $A = 0$ and not gliding. With null buffers each voice runs v1.8.0's code path operation for operation, so default sessions render bit-identically to v1.8.0.

## M8. The TPT (zero-delay feedback) filter

NeonSynth implements a 2-pole (12 dB/oct) multi-mode state-variable filter per voice (`CytomicSvf.h`) using trapezoidal integration to eliminate the artificial unit-sample delay ($z^{-1}$) introduced by naive bilinear feedback loops.

### M8.1 Continuous-to-discrete mapping and cutoff modulation

The analog state-variable prototype expresses low-pass, band-pass and high-pass responses simultaneously from two coupled integrator stages, with $\omega_c = 2\pi f_c$:

$$ (eq:svfcont)
H_{\mathrm{LP}}(s) = \frac{\omega_c^2}{s^2 + (\omega_c / Q)s + \omega_c^2},\quad H_{\mathrm{BP}}(s) = \frac{(\omega_c / Q)s}{s^2 + (\omega_c / Q)s + \omega_c^2},\quad H_{\mathrm{HP}}(s) = \frac{s^2}{s^2 + (\omega_c / Q)s + \omega_c^2}
$$

a second-order filter with 12 dB/octave asymptotic slopes. The continuous integrator $1/s$ is mapped to discrete time via the bilinear transform with frequency pre-warping at cutoff $f_c$ (evaluated in 64-bit `double` precision and cast to `float`):

$$ (eq:tpt)
g_f = \tan\!\left(\pi\,\frac{f_c}{F_s}\right), \qquad R_2 = k_{\mathrm{eff}}, \qquad h = \frac{1}{1 + R_2\,g_f + g_f^2}
$$

With $f_c$ clamped to $[20\ \mathrm{Hz},\ 0.45F_s]$ (eq. \eqref{eq:cutoff}), $g_f \le \tan(0.45\pi) \approx 6.314$. At neutral settings (0% resonance, $Q = 1/\sqrt{2}$ Butterworth, and 0% drive), $R_2 = k = 1/Q = \sqrt{2}$ and $h$ is evaluated in `double`, as JUCE does. At any resonance above 0% the voice runs the nonlinear step, in which $R_2$ is the amplitude-limited effective damping $k_{\mathrm{eff}}$ of Chapter M9, re-evaluated every sample (with $h$ in `float`).

Filter cutoff is modulated exponentially in octaves by a dedicated filter `VoiceEnvelope` (defaults: 10 ms Attack, 300 ms Decay, 0.5 Sustain, 300 ms Release) and note velocity, clamped safely below Nyquist:

$$ (eq:cutoff)
f_c = \operatorname{clamp}\!\left(f_{\mathrm{knob}} \cdot 2^{\,\mathrm{envAmount}\cdot\mathrm{envLevel} + \mathrm{velAmount}\cdot\mathrm{velocity}},\; 20\ \mathrm{Hz},\; 0.45F_s\right)
$$

with envAmount $\in[-5,5]$ octaves, velAmount $\in[0,4]$ octaves and velocity $\in[0,1]$; v1.9.0 adds the LFO's cutoff octaves to the exponent (eq. \eqref{eq:modcutoff}). When the summed exponent is exactly zero, $f_{\mathrm{knob}}$ is returned untouched without evaluating $2^0$. To reduce trigonometric overhead during sweeps, coefficients $(g_f, R_2, h)$ update every 16 samples while parameters, envelopes or the LFO are moving (persisting the 16-sample counter across buffer boundaries for block-size independence) and are skipped at rest.

### M8.2 Sample-step difference equations and filter modes

For an input sample $x$ and previous integrator states $s_1, s_2$, the zero-delay outputs and trapezoidal state updates execute in the following exact sequential order:

$$ (eq:svf)
\begin{aligned}
y_{\mathrm{HP}} &= h \cdot \bigl(x - s_1(g_f + R_2) - s_2\bigr)\\
y_{\mathrm{BP}} &= g_f \cdot y_{\mathrm{HP}} + s_1\\
s_1 &\leftarrow g_f \cdot y_{\mathrm{HP}} + y_{\mathrm{BP}}\\
y_{\mathrm{LP}} &= g_f \cdot y_{\mathrm{BP}} + s_2\\
s_2 &\leftarrow g_f \cdot y_{\mathrm{BP}} + y_{\mathrm{LP}}
\end{aligned}
$$

All four filter modes are obtained directly from these states: Low-Pass ($y_{\mathrm{LP}}$), High-Pass ($y_{\mathrm{HP}}$), Band-Pass ($y_{\mathrm{BP}}$), and Notch ($y_{\mathrm{LP}} + y_{\mathrm{HP}}$). Mode switches crossfade over 10 ms to prevent clicks.

> **IEEE-754 Associativity and Bit-Identical Compatibility.** The five-step arithmetic sequence above copies JUCE's `StateVariableTPTFilter` instruction for instruction rather than Andrew Simper's algebraically equivalent reordered Cytomic equations. Because IEEE-754 floating-point addition and multiplication are non-associative, altering the evaluation order shifts the least significant bits of rendered audio. Preserving JUCE's exact operation order guarantees bit-identical output against legacy v1.7.1 sessions at neutral settings (0% resonance, 0% drive).

## M9. The van der Pol self-oscillation limiter

The Resonance control sets the linear damping factor $k$ directly, by a cubic in the percentage (`resonanceToK`); $k = 1/Q$ only while $k > 0$. At 98% resonance ($k = 0$), the linear filter poles lie on the unit circle; when resonance exceeds 98% ($k < 0$, reaching $k = -0.0275$ at 100%), the poles move outside the unit circle and cause exponential growth unless bounded by a restoring nonlinearity. Rather than hard-clipping an internal state, `CytomicSvf.h` applies smooth amplitude-dependent van der Pol damping.

| **Resonance** | 0% | 25% | 50% | 75% | 90% | 95% | 98% | 100% |
|---|---|---|---|---|---|---|---|---|
| **Damping** $k$ | 1.4142 | 0.8398 | 0.5000 | 0.2568 | 0.1000 | 0.0393 | 0.0000 | −0.0275 |
| **Quality** $Q = 1/k$ | 0.71 | 1.19 | 2.00 | 3.89 | 10.0 | 25.5 | ∞ | −36.3 |

*Table: NeonSynth's mapping from the Resonance percentage to the damping factor $k$ and the quality factor $Q$. The negative $Q$ at 100% is $1/k$ taken formally ($1/(-0.02751) = -36.35$): $k < 0$ puts the linearised filter's poles in the right half-plane, outside the unit circle after the bilinear transform, and the self-oscillation is bounded only by the van der Pol damping below.*

### M9.1 Quadrature amplitude sensing

Near the cutoff frequency $f_c$, the two integrator states $s_1$ and $s_2$ have equal magnitude and sit approximately $90^\circ$ (a quarter cycle) out of phase. Their squared sum provides a phase-ripple-free measure of the instantaneous squared envelope $A^2$: for states $A\sin\theta$ and $A\cos\theta$ it is $A^2(\sin^2\theta + \cos^2\theta) = A^2$ at every phase, so there is no ripple at twice the oscillation frequency, which would otherwise cause second-harmonic distortion inside the damping loop. It also remains stable near $f_c = F_s/4$:

$$ (eq:amp)
A^2 = \frac{s_1^2 + s_2^2}{4}
$$

### M9.2 Nonlinear damping equation

Effective damping $k_{\mathrm{eff}}$ increases smoothly with the ratio of current oscillation amplitude $A$ to an envelope-tracked dynamic ceiling $L$:

$$ (eq:ceiling)
L = \max\!\left(\mathrm{velocityLevel} \times \mathrm{ampEnv},\; 10^{-6}\right), \qquad \mathrm{velocityLevel} = 0.25 \times \mathrm{velocity}
$$

$$ (eq:keff)
q = c_V\,\frac{A^2}{L^2}, \qquad k_{\mathrm{eff}} = k + \frac{B_V \cdot q}{B_V + q}, \qquad (c_V = 0.1,\ B_V = 2)
$$

As $A$ approaches $L$, $k_{\mathrm{eff}}$ rises through zero and becomes positive, stabilizing self-oscillation into a limit cycle. At $F_s = 48$ kHz, the oscillation settles at a peak of approximately $1.05L$ (staying within $\pm 1$ dB from 100 Hz to 5 kHz, then $-2.1$ dB at 10 kHz and $-5.1$ dB at 15 kHz against the level at 100 Hz: `FilterTests` prints peaks of $1.056$, $0.831$ and $0.585\,L$), while its pitch tracks the cutoff within 0.02% (the test requires 5%).

### M9.3 Degree-1 homogeneity

Above the $10^{-6}$ numerical floor, $k_{\mathrm{eff}}$ depends solely on the dimensionless ratio $A/L$, making the filter response homogeneous of degree 1:

$$ (eq:homog)
f(\alpha x, \alpha L) = \alpha\, f(x, L) \qquad (\alpha > 0,\ \alpha L \ge 10^{-6})
$$

Consequently, self-oscillation tracks the amplitude envelope—swelling during Attack and decaying smoothly to silence during Release—while preserving the physical voice signal chain (amplitude envelope → drive → filter).

> **What Was Tried: Design Dead Ends in Resonant Limiting**
>
> Before arriving at quadrature-state van der Pol damping with pre-filter ADAA drive, three alternative limiter topologies were prototyped and rejected based on quantitative measurements:
>
> 1. **Hard/soft clipping the band-pass state (s<sub>1</sub>):** Created severe odd-harmonic aliasing measured at −15 dB on a sawtooth wave, and caused the self-oscillation output level to climb by +13 dB as cutoff increased toward Nyquist.
> 2. **Amplitude sensing from the previous band-pass sample alone (y<sub>BP</sub>[n−1]<sup>2</sup>):** Became numerically unstable and blew up near f<sub>c</sub> = F<sub>s</sub> / 4, where a sinusoid sampled at four points per cycle passes near zero on every alternate sample, momentarily fooling the limiter into thinking oscillation amplitude had collapsed.
> 3. **Placing nonlinear drive inside the feedback loop:** Generated dense inharmonic intermodulation products at −25 dB to −40 dB that 2× oversampling failed to eliminate—because the inharmonic components were created by nonlinear feedback dynamics inside the resonant loop itself rather than simple frequency folding.

## M10. ADAA drive

To introduce warm saturation ahead of the filter loop without generating feedback intermodulation or severe aliasing, NeonSynth applies first-order ADAA over 0–20 dB of Drive ($D = 10^{\mathrm{drive\_dB}/20}$).

### M10.1 Normalized saturation function

The underlying memoryless saturation curve is:

$$ (eq:sat)
\operatorname{sat}(\zeta) = \frac{\zeta}{\sqrt{1 + \zeta^2}}
$$

Scaling the input $x[n]$ by both the dynamic ceiling $L$ and the drive factor $D$, then normalizing by $\operatorname{sat}(D/4)$, preserves degree-1 homogeneity with the filter limiter:

$$ (eq:drive)
\zeta_n = \frac{D \cdot x[n]}{4L}, \qquad y_{\mathrm{ideal}}[n] = L \cdot \frac{\operatorname{sat}(\zeta_n)}{\operatorname{sat}(D/4)}
$$

A peak input at $|x| = L$ maintains unity peak $L$, whereas small signals ($|x| \ll L$) receive a linear gain boost of $(D/4)/\operatorname{sat}(D/4) = \sqrt{1 + (D/4)^2}$, reaching $+8.6$ dB at full 20 dB drive ($D = 10$).

### M10.2 First-order antiderivative evaluation

The continuous-time first antiderivative of $\operatorname{sat}(\zeta)$ is:

$$ (eq:antideriv)
F_1(\zeta) = \int \frac{\zeta}{\sqrt{1 + \zeta^2}}\,d\zeta = \sqrt{1 + \zeta^2}
$$

First-order ADAA replaces instantaneous sampling of $\operatorname{sat}(\zeta)$ with its average slope across the interval $[\zeta_{n-1}, \zeta_n]$:

$$ (eq:adaa)
y_{\mathrm{ADAA}}[n] = \frac{F_1(\zeta_n) - F_1(\zeta_{n-1})}{\zeta_n - \zeta_{n-1}}, \qquad y_{\mathrm{drive}}[n] = L \cdot \frac{y_{\mathrm{ADAA}}[n]}{\operatorname{sat}(D/4)}
$$

### M10.3 Numerical stability and group-delay crossfade

When successive normalized inputs are nearly equal ($\Delta\zeta = |\zeta_n - \zeta_{n-1}| \le 10^{-5}$), subtracting two nearly identical square roots causes catastrophic cancellation and risks $0/0$ division. In that regime, the implementation falls back to the midpoint evaluation:

$$ (eq:midpoint)
y_{\mathrm{ADAA}}[n] = \operatorname{sat}\!\left(\frac{\zeta_n + \zeta_{n-1}}{2}\right) \qquad \text{if } |\zeta_n - \zeta_{n-1}| \le 10^{-5}
$$

All $F_1(\zeta)$ evaluations are executed in 64-bit `double` precision to preserve numerical accuracy near $\sqrt{1 + \zeta^2} \approx 1$.

> **Half-Sample Delay Compensation and Aliasing Reduction.** Because first-order ADAA computes the average over $[\zeta_{n-1}, \zeta_n]$, it introduces an inherent 0.5-sample group delay. To prevent comb filtering when engaging subtle amounts of drive, the first 5% of the Drive knob crossfades from the undelayed dry signal into the ADAA output: the stage outputs $x + \beta\,(y_{\mathrm{drive}} - x)$ with $\beta = \min(1,\, 20\cdot\mathrm{Drive})$, Drive $\in[0,1]$. For small signals the ADAA output is $G\,(x[n] + x[n-1])/2$, $G = \sqrt{1 + (D/4)^2}$, so in the blend zone the stage's response is $H(\omega) = (1-\beta) + \beta G\,(1 + e^{-j\omega})/2$: no notch below Nyquist, but a treble tilt that falls monotonically to $1 - \beta$ at Nyquist ($-6$ dB at $\beta = \tfrac12$). From 5% up, $\beta = 1$ and the small-signal response is $G\cos(\omega/2)$, the two-point average's: $-2.0$, $-5.1$ and $-11.7$ dB at 10, 15 and 20 kHz at 48 kHz, against its gain $G$ at DC. Measured on a PolyBLEP sawtooth at 100% drive, ADAA holds the aliasing floor at $-32.4$ dB against a $-32.7$ dB baseline, outperforming naive clipping by 11 to 17 dB.

## M11. Feedback: the one-sample loop, self-FM and the tuned comb

Version 1.14.0 (`Feedback.h`, `NeonSynthVoice.h`) feeds each voice's output back into the voice. The tap $w[n]$ is the filter's output before the pan, and three routes read $w[n-1]$. → PITCH moves the oscillator's phase, with amount $a_P \in [-1,1]$; → FOLD moves the fold's drive, with $a_F \in [-1,1]$; both act on Oscillator and Random only. → DELAY adds a delay line's output after the amp envelope, with $a_D \in [-0.98, 0.98]$, on every source. With all three at 0 the stage is not run.

### M11.1 The one-sample loop and the tanh bound

A loop through nonlinear stages, $y[n] = F(x[n], y[n])$, has no algebraic solution in general (the TPT filter's loop, being linear, does; Chapter M8), so the loop takes the previous sample: $y[n] = F(x[n], w[n-1])$. The delay $z^{-1}$ turns the phase of $\omega$ by $-\omega$, inverting the feedback at $\omega = \pi$. Every route begins with the soft clip and ends with a DC blocker and its amount, glided over 10 ms:

$$ (eq:fbshape)
S(w) = \tanh\frac{w}{0.25}, \qquad
\mathrm{DC}:\ \text{the DC blocker of §M1.7},\quad r_{\mathrm{dc}} = 1 - \frac{2\pi\cdot 10}{F_s}.
$$

$0.25$ is a voice's level at full velocity. $\lvert S\rvert < 1$ and $S(w)/w$ falls as $1/\lvert w\rvert$, so a loop of small-signal gain $G > 1$ grows only until its large-signal gain has fallen to 1: a bounded limit cycle. The blocker's impulse response, $1$ then $(r_{\mathrm{dc}}-1)\,r_{\mathrm{dc}}^{\,m-1}$, has $\sum\lvert h\rvert = 2$, so each route's output is bounded by $2\lvert a\rvert$. $S$ is computed as Lambert's continued fraction $t_c\,(135135 + 17325t_c^2 + 378t_c^4 + t_c^6)/(135135 + 62370t_c^2 + 3150t_c^4 + 28t_c^6)$ with $t_c = \operatorname{clamp}(w/0.25, \pm 4.97)$, then clamped to $\pm1$ (odd, monotonic and measured within $9.6\times10^{-5}$ of $\tanh$, much cheaper than `std::tanh`). For small signals $S(w) \approx 4w$ and the route is linear. The bounds are concrete: → FOLD's drive is clamped to the knob's own range, 1 to 10; → DELAY's return is scaled back to the voice's level, $0.25\,a_D$ times the blocker's output, so it never exceeds about twice a note's own level; and its amount stops at 98%, so its small-signal gain round the comb, with the filter flat, is below 1 at every frequency and the comb always decays (§M11.3). A nonlinear loop makes DC of its own (about $-11$ dB at C7 from → PITCH's offset that follows its own output late, up to $-40$ dBFS from the resonant filter, whose damping follows the level), which is why every route ends in the blocker.

### M11.2 Phase feedback (self-FM) as a recursion

Feedback FM, $y[n] = \sin\!\bigl(2\pi t[n] + \beta\,y[n-1]\bigr)$, is linearised about a running tone by $e[n] \approx \beta\cos\theta[n]\,e[n-1]$: where $\beta\cos\theta < -1$ an error alternates in sign and grows, the period-2 mode at $\omega = \pi$ (in NeonSynth's units, above about 40% without the remedy, which turns self-FM from a bright tone into a rasp of noise). The two-tap mean $\tfrac12(1 + z^{-1}) = \cos\tfrac{\omega}{2}\,e^{-j\omega/2}$ has a zero at $\omega = \pi$ and removes it. NeonSynth's offset, in cycles, is

$$ (eq:fbpitch)
\begin{gathered}
\mu[n] = \mu[n-1] + \lambda\left(\tfrac12\bigl(S(w[n-1]) + S(w[n-2])\bigr) - \mu[n-1]\right), \qquad \lambda = 1 - e^{-2\pi\cdot 3000/F_s}, \\
\delta_P[n] = \max\!\bigl(a_P \cdot \tfrac12\,\mathrm{DC}(\mu)[n],\ \ \delta_P[n-1] - 0.9\,\Delta t\bigr), \qquad
t_{\mathrm{read}}[n] = \operatorname{frac}\!\left(t[n] + \frac{I\,c[n]}{2\pi} + \delta_P[n]\right),
\end{gathered}
$$

added to FM's offset of eq. \eqref{eq:pmread}, so eq. \eqref{eq:pmstep} band-limits it. At $\lvert a_P\rvert = 1$ its ceiling is $\tfrac12$ cycle ($\pi$ radians), approached only as $S \to 1$; with the tap at full level, $S = \tanh 1 = 0.76$, it is 0.38 cycle (2.39 rad), and $\pi\tanh(v/127)$ at velocity $v$ (2.06 rad at $v = 100$, where $S = \tanh(100/127) = 0.66$). The one-pole low-pass has $\lvert H\rvert = (1 + (f/3000)^2)^{-1/2}$: $0.82$, $-1.7$ dB at C7 (2093 Hz), with a $35^\circ$ lag. The second argument of the $\max$ keeps the read point advancing by at least $0.1\,\Delta t$ per sample whatever the feedback does. Read straight, the offset of a sawtooth or a square would jump by up to a third of a cycle in one sample and the read point would run back across the edge it had just passed, fooling the edge's band-limiting (measured during development: $-12$ dB of aliasing on a C3 sawtooth at 50%, against $-43$ dB for FM at the same deviation). Measured (48 kHz, velocity 100, filter off; the energy away from the harmonics, which counts noise as well as aliases) against FM at the same peak deviation: on a sine at C7, $-92.6$, $-87.5$, $-50.7$ and $-35.4$ dB at 25, 50, 75 and 100%, against FM's $-22.8$, $-16.6$, $-13.8$ and $-14.6$ dB; on a sawtooth at C7, $-32.4$ to $-27.8$ dB against FM's $-25.8$ to $-18.0$ dB; at C3 the sine stays at $-89$ dB up to 75% and $-59.9$ dB at 100%, self-FM there remaining a clean, periodic tone.

**→ FOLD** scales the sine folder's drive $D_F$ (eq. \eqref{eq:folder}, oversampled twice): $D_F[n] = \operatorname{clamp}\bigl(D_{F,\mathrm{knob}}\,(1 + a_F\,\mathrm{DC}(S(w[n-1]))),\ 1,\ 10\bigr)$.

### M11.3 The comb: transfer function, poles, peaks and decay

With the return $\mathrm{ret}[n] = a_D \cdot 0.25\,\mathrm{DC}\bigl(S(w[n-\tau])\bigr)$ added to the enveloped source $v[n]$ and $w = F(\mathrm{drive}(v + \mathrm{ret}))$, the small-signal loop ($0.25\,S(w) \approx w$) is

$$ (eq:comb)
\frac{W(z)}{V(z)} = \frac{F(z)}{1 - a_D\,H_{\mathrm{DC}}(z)\,F(z)\,z^{-\tau}};
\qquad F = H_{\mathrm{DC}} = 1:\quad H(z) = \frac{1}{1 - g\,z^{-\tau}},\ \ g = a_D .
$$

The poles solve $z^\tau = g$:

$$ (eq:combpoles)
g > 0:\ z_k = g^{1/\tau}e^{\,j2\pi k/\tau},\quad f_k = \frac{k\,F_s}{\tau}; \qquad
g < 0:\ z_k = \lvert g\rvert^{1/\tau}e^{\,j(2k+1)\pi/\tau},\quad f_k = \frac{(2k+1)\,F_s}{2\tau},
$$

and on the unit circle $\lvert H\rvert^2 = 1/(1 - 2g\cos\omega\tau + g^2)$, so $\lvert H\rvert$ lies between $1/(1-\lvert g\rvert)$ at the peaks ($+26.0$ dB at 0.95, $+34.0$ dB at 0.98) and $1/(1+\lvert g\rvert)$ ($-5.8$ dB and $-5.9$ dB). With $\tau = F_s\,\mathrm{TUNE}/f_0$ the lowest peak is $f_0/\mathrm{TUNE}$ for $g > 0$ and $f_0/(2\,\mathrm{TUNE})$, odd multiples only, for $g < 0$. The free response decays by $\lvert g\rvert$ per trip, so

$$ (eq:t60)
T_{60} = \frac{\tau}{F_s}\cdot\frac{\ln 1000}{-\ln\lvert g\rvert}, \qquad
T_{60}(k) = \frac{\tau}{F_s}\cdot\frac{\ln 1000}{-\ln\bigl(\lvert g\rvert\,\lvert F(e^{j\omega_k})\rvert\bigr)}
$$

for harmonic $k$ with the low-pass in the loop (Karplus–Strong, §M11.4): 134.7 trips at $g = 0.95$, 341.9 at $0.98$ (0.51 s and 1.31 s at C4 with TUNE 1, 2.06 s and 5.23 s at C2). The cap at 98% keeps every comb finite: without the filter's help it loses at least $0.18$ dB a trip. Where a resonant $F$ exceeds $1/\lvert g\rvert$ the loop grows and $S$ bounds it.

**Tuning.** At a peak the loop's phase lag must be $2\pi m$ for $g > 0$ and $(2m+1)\pi$ for $g < 0$. The DC blocker leads and the low-pass lags, so the delay is set, at the lowest peak $\omega_1 = 2\pi f_0/(F_s\,\mathrm{TUNE})$ (halved for $g < 0$), to

$$ (eq:combtune)
\tau = \frac{F_s\,\mathrm{TUNE}}{f_0} + \frac{\varphi_{\mathrm{DC}}(\omega_1) - \varphi_{\mathrm{LP}}(\omega_1)}{\omega_1} - \frac{b}{2},\qquad
\begin{aligned}
\varphi_{\mathrm{DC}}(\omega) &= \frac{\pi - \omega}{2} - \operatorname{atan2}(r_{\mathrm{dc}}\sin\omega,\ 1 - r_{\mathrm{dc}}\cos\omega),\\
\varphi_{\mathrm{LP}}(\omega) &= \operatorname{atan2}(k\,\omega_r,\ 1 - \omega_r^2),
\end{aligned}
$$

$\omega_r = \tan(\omega/2)/\tan(\pi f_c/F_s)$ and $k$ the filter's damping (Chapter M9), with $\varphi_{\mathrm{LP}}$ and the drive's ADAA half sample (blend $b$) only while the low-pass is on. $f_0$ is the pitch as it sounds, the target is renewed every 16 samples and approached through a 5 ms one-pole glide, and $w$ is read at fractional $\tau \in [3, F_s\cdot 0.2]$ by the Catmull–Rom cubic of eq. \eqref{eq:horner}. Measured: the lowest peak within 3.87 cents over 65 cases (MIDI 36–96, TUNE $= 1, 2, \tfrac12$, $a_D = \pm0.95$).

**Fractional reads.** The delay line is read at a fractional $\tau$ with one four-point, third-order Hermite (Catmull–Rom) interpolator, chosen against two alternatives. Linear interpolation at fraction $t$ has the response $(1 - t) + t e^{-j\omega}$, whose level at Nyquist is $\lvert 1 - 2t\rvert$: its treble loss changes with the position, so a moving delay would flutter the ringing's brightness. An allpass interpolator is flat in level but rings when its delay is modulated. The Hermite read is flat enough at every position, continuous in slope as the read point moves, and costs four reads (the test delays a 750 Hz tone by 37.3 samples to within $2.7\times10^{-6}$, $0.03\%$ of its level). The shortest delay is 3 samples, so all four points are already written; the longest is the buffer's 200 ms, a 20 Hz period at TUNE 4.

### M11.4 The filter inside the loop: Karplus–Strong

The voice's filter is inside the comb's loop, so every trip multiplies each frequency by $F$ as well as by $a_D$. Karplus and Strong's plucked string [Karplus–Strong 1983] is this arrangement with a two-point average as the filter:

$$ (eq:ks)
y[n] = x[n] + \tfrac12\bigl(y[n - N] + y[n - N - 1]\bigr).
$$

A burst of noise is the pluck, the delay line is the string, one period long, and the average is a low-pass, so the high harmonics lose more on every trip and die first. The average also delays by half a sample, so the string sounds at $F_s/(N + \tfrac12)$, not $F_s/N$: the same detuning by a filter's phase that eq. \eqref{eq:combtune} corrects. With the low-pass on, harmonic $k$ decays with its own time, eq. \eqref{eq:t60}. For C3 (130.8 Hz) at 95% with CUTOFF at 2 kHz and RES 0, the fundamental, where $\lvert F\rvert \approx 1$, rings for about 1.03 s, while a harmonic at the cutoff, where the Butterworth response is $1/\sqrt2$ ($-3$ dB), keeps only 0.67 of itself per trip and lasts about 0.13 s: the ring darkens as it fades.


> **Defaults Leave the Arithmetic Untouched.** With $a_P = a_F = a_D = 0$ (not gliding) the voice runs v1.13's loop, compiled without the stage; TUNE moved at amounts 0 renders bit for bit as the defaults on every source.

## M12. Space: the echo, the chorus and the pitch envelope

Version 1.15.0 (`Chorus.h`, `Echo.h`, `PitchEnvelope.h`, `NeonSynthVoice.h`) adds two stages on the summed voices, after CHARACTER and the tremolo and before GAIN and the soft clipper, the chorus and then the echo, each skipped while its MIX is 0 (the processor then runs v1.14's output stage), and a pitch envelope in every voice. Both effects read their delay lines at a fractional point with the Catmull–Rom cubic of eq. \eqref{eq:horner}, whose gain is at most 1 at every frequency and fraction. Averaged over the fractions a moving read point visits, its loss in the treble is $0.02$ dB at 5 kHz and $0.3$ dB at 10 kHz at 48 kHz, growing towards Nyquist (`ChorusTests`); the reasons for choosing it over linear and allpass interpolation are in §M11.3.

### M12.1 The echo as a feedback comb

Let $g \in [0, 0.95]$ be FEEDBACK, $T$ the time (a division at the tempo or TIME), $N_e = TF_s$ samples, and $H_T(z) = (1-a)/(1 - a z^{-1})$ with $a = e^{-2\pi f_T/F_s}$ the TONE low-pass ($f_T$ from 500 Hz to 20 kHz). Each side's loop is

$$ (eq:echoloop)
\ell_e[n] = x[n] + g\,w[n], \qquad w[n] = \mathrm{clip}_e\bigl(H_T * \ell_e\,[\,n - N_e + \delta\,]\bigr), \qquad y[n] = x[n] + M_e\,w[n], \qquad \delta = \frac{a}{1-a},
$$

with $\mathrm{clip}_e$ the soft clip below and $M_e$ ECHO MIX. Below the clip's knee, and with $H_T = 1$, it is the feedback comb of eq. \eqref{eq:comb} with $\tau = N_e$:

$$ (eq:echocomb)
\frac{W(z)}{X(z)} = \frac{z^{-N_e}}{1 - g\,z^{-N_e}}, \qquad w[n] = \sum_{m\ge1} g^{\,m-1}\,x[n - mN_e], \qquad z_k = g^{1/N_e}e^{\,j2\pi k/N_e},
$$

poles as in eq. \eqref{eq:combpoles}, but with peaks $1/T$ apart (2.7 Hz at 375 ms): heard as repeats, not as a pitch. The low-pass's phase is $-\arctan\bigl(a\sin\omega/(1 - a\cos\omega)\bigr)$, whose slope at $\omega = 0$ gives its group delay $a/(1-a)$ samples; reading $\delta$ samples sooner makes the loop's low-frequency delay exactly $N_e$, so the repeats' first moments lie on $kN_e$ (measured: within $0.00000$ samples at 44.1–192 kHz). The delay is $a/(1-a)$ samples: $0.84$ at 6 kHz and 48 kHz, $14.8$ at 500 Hz and $60.6$ at 500 Hz and 192 kHz. Left uncorrected, each pass would add it and the repeats would drift later, by $0.3$ ms a pass at TONE 500 Hz and 48 kHz.

Repeat $m$ at frequency $\omega$ has the gain $g^{\,m-1}\lvert H_T(e^{j\omega})\rvert^m$, with $\lvert H_T\rvert^2 = (1-a)^2/(1 - 2a\cos\omega + a^2)$, so each repeat is darker than the one before and each frequency has its own decay, $60$ dB down after $\ln 1000/\bigl(-\ln(g\lvert H_T\rvert)\bigr)$ repeats, as in the Karplus–Strong loop of §M11.4. At the default TONE, 6 kHz at 48 kHz, one pass costs $0.11$ dB at 1 kHz, $0.91$ dB at 3 kHz and $2.14$ dB at 5 kHz; at Dub Chord's 1.8 kHz it costs $1.16$, $5.72$ and $9.25$ dB.

With PING-PONG the left line takes the mean of the inputs and the right line's repeats, the right line the left's: $\ell_{e,L} = \tfrac12(x_L + x_R) + g\,w_R$, $\ell_{e,R} = g\,w_L$, so the repeats alternate L, R, L… and each side's own loop runs through both lines, $2T$ long with a gain of $g^2$.

**The soft clip.** Linear to $\tfrac12$ ($-6$ dBFS), then with $\zeta = \min(2\lvert x\rvert - 1,\ 3)$

$$ (eq:echoclip)
\mathrm{clip}_e(x) = \operatorname{sign}(x)\left[\tfrac12 + \tfrac12\,\frac{\zeta\,(27 + \zeta^2)}{27 + 9\zeta^2}\right], \qquad \lvert \mathrm{clip}_e(x)\rvert \le \min(\lvert x\rvert, 1),\quad 0 \le \mathrm{clip}_e'(x) \le 1,
$$

the output clipper's curve with knee $\tfrac12$ and ceiling 1, reached with zero slope at $\lvert x\rvert = 2$. Below $-6$ dBFS it does nothing and a quiet echo is linear; a loud input is bent on its first pass and stays bounded on every later one. From a full-scale sine at $g = 0.95$ the highest repeat is $0.889$, and from bursts 12 dB over full scale it is exactly the ceiling.

### M12.2 Decay per repeat and the $-120$ dB tail

Every element of the loop is non-expansive: $\lvert H_T\rvert \le 1$, the cubic's gain $\le 1$, and $\mathrm{clip}_e$ by eq. \eqref{eq:echoclip}. FEEDBACK stops at 95% for that margin. Each pass is therefore at least $-20\log_{10} g$ dB quieter than the last, $0.45$ dB at $g = 0.95$ and $9.1$ dB at the default $0.35$, and the repeats are $60$ dB down after $\ln 1000/(-\ln g)$ of them ($134.7$ and $6.6$). After the input stops no repeat exceeds the ceiling 1, so the wet signal is under $10^{-6}$ after at most $\ln 10^{-6}/\ln g$ more. `Echo::tailSeconds` reports, with $T$ at 40 BPM while SYNC is on,

$$ (eq:echotail)
T_{\mathrm{tail}} = \left(3 + \left\lceil \frac{\ln 10^{-6}}{\ln g} \right\rceil\right)\,T, \qquad g = 0.95:\ (3 + 270)\,T = 819\,\mathrm{s\ at\ } T = 3\,\mathrm{s},
$$

the first repeat and two for the glide and rounding included; the host is told it while ECHO MIX $> 0$. At $g = 0.95$ that is 273 repeats: $102$ s for an echo of 375 ms (a 1/16 at 40 BPM) and $819$ s for the longest, 3 s. At FEEDBACK 0 it is 3 repeats ($1.05$ s at 350 ms); at the defaults, 35% and a dotted 1/8, 17 repeats of $1.125$ s at 40 BPM, $19.1$ s. A cap of 10 s on the reported tail would cover only echoes up to $36.6$ ms at 95%. A real tail is usually shorter, as the repeats start below the ceiling and TONE takes more each pass. Measured at $g = 0.95$, $T = 50$ ms: under $-120$ dBFS after 13.30 s against $T_{\mathrm{tail}} = 13.65$ s.

**The glide.** When $T$ changes the delay follows $d[n+1] = d[n] + \operatorname{clamp}\bigl((N_e - d[n])(1 - e^{-1/(0.05\,F_s)}),\ -1,\ 1\bigr)$, so the line is read at a speed $1 - \Delta d \in [0, 2]$: by eq. \eqref{eq:doppler} below, the repeats in flight bend by at most an octave up while the delay shortens, fall at most to standing still while it lengthens, and never run backwards. A small change settles in about 150 ms (three time constants); one of more than 50 ms of delay runs at the rate limit first, so going from 2 s to 100 ms takes about 1.9 s.

### M12.3 The chorus: a time-varying delay

A delay $d(t)$ that moves turns $x(t) = e^{\,j2\pi f t}$ into $y(t) = x(t - d(t)) = e^{\,j2\pi f (t - d(t))}$, whose instantaneous frequency is

$$ (eq:doppler)
f_{\mathrm{out}}(t) = \frac{1}{2\pi}\frac{d}{dt}\left[2\pi f\bigl(t - d(t)\bigr)\right] = f\,\bigl(1 - d'(t)\bigr),
$$

the same ratio for every partial. The chorus reads its two copies at

$$ (eq:chorusdelay)
d_L(t) = d_0 + W\sin\theta(t), \quad d_R(t) = d_0 + W\cos\theta(t), \quad \theta = 2\pi R\,t, \quad d_0 = 15\,\mathrm{ms},\ W = \mathrm{DEPTH}\times 10\,\mathrm{ms},
$$

so each copy's delay sweeps from 5 to 25 ms at DEPTH 100% and holds at 15 ms at DEPTH 0, $R$ runs from 0.05 to 5 Hz, and $\lvert d'\rvert \le 2\pi R W$: a ratio of $1 \pm 0.0188$ (about $\pm33$ cents) at the defaults ($R = 0.6$ Hz, DEPTH $50\%$) and $1 \pm 0.314$ at 5 Hz and $100\%$, where the copy swings from about 6.5 semitones down to 4.7 up; Chorused Strings ($0.5$ Hz, $60\%$) detunes by the same $\pm1.9\%$ as the defaults. The deviations, the derivatives, are in quadrature too: when one copy is at its sharpest or flattest the other is in tune, at a turning point of its delay. So the sides never carry the same copy, and a mono input comes out wider the deeper the sweep. Measured on noise low-passed at 50 Hz, at $R = 1$ Hz, the correlation of the two sides at MIX $100\%$ falls from 1 at DEPTH 0 to $0.75$, $0.51$, $0.29$ and $0.18$ at DEPTH 10, 25, 50 and $100\%$; at MIX $50\%$, where the dry signal is common to both sides, from 1 to $0.61$. A change of DEPTH moves the delay by at most 10 ms over its 200 ms glide, a $5\%$ shift on top of the sweep's. $(\cos\theta, \sin\theta)$ is a unit phasor rotated by $\varphi = 2\pi R/F_s$ each sample and renormalised once per block. Each side's output is the linear crossfade

$$ (eq:chorusmix)
y = (1 - M_c)\,x + M_c\,x_d, \qquad d \text{ frozen: } \lvert H\rvert^2 = (1-M_c)^2 + M_c^2 + 2M_c(1-M_c)\cos\omega d \in \bigl[(1 - 2M_c)^2,\ 1\bigr],
$$

never above the louder input. Its peaks, at the multiples of $1/d$, have gain exactly 1 and its notches, half-way between, $\lvert 1 - 2M_c\rvert$, so at $M_c = \tfrac12$ the notches are complete: at $d = 15$ ms they lie at 33, 100 and 167 Hz and on, and as $d$ sweeps they sweep, the moving comb that gives a chorus its shimmer. For a broadband input the comb averages to $(1-M_c)^2 + M_c^2$, $-3.01$ dB at $M_c = \tfrac12$, while an equal-power fade ($\cos$, $\sin$ of $\tfrac{\pi}{2}M_c$) would reach $\sqrt2$, $+3.01$ dB, at the comb's peaks.

### M12.4 The pitch envelope and its interpolation error

Each note's offset in semitones, applied as $2^{p/12}$ to the voice's pitch ratio (so the four sources, the ring and FM carrier with TRACK on, and the comb follow), is

$$ (eq:pitchenv)
p(t) = A\,e^{-t/\tau_p}, \qquad \tau_p = \frac{\mathrm{DECAY}}{\ln 1000}, \qquad A = \mathrm{AMOUNT} \in [-48, 48],\ \mathrm{DECAY} \in [1\,\mathrm{ms}, 5\,\mathrm{s}],
$$

$60$ dB down at DECAY: the offset is a thousandth of AMOUNT then, under 5 cents at $\pm48$. In hertz the drop is the exponential of an exponential, $f(t) = f_{\mathrm{note}}\,e^{(\ln 2/12)\,p(t)}$. It is exact at every $N = 8$ samples, $p_j = A k^j$ with $k = e^{-N/(\tau_pF_s)}$ (in double, so that the 120 000 multiplications of DECAY 5 s at 192 kHz, to the 60 dB point, do not drift), and linear in semitones between: the ratio is multiplied each sample by $2^{(p_{j+1} - p_j)/(12N)}$. For linear interpolation over $h = N/F_s$ seconds the error is at most $\tfrac{h^2}{8}\max\lvert p''\rvert$, and $\lvert p''\rvert = \lvert p\rvert/\tau_p^2$ is largest at $t = 0$:

$$ (eq:pitchenverr)
\bigl\lvert p(t) - \hat p(t)\bigr\rvert \le \frac{N^2\,\lvert A\rvert}{8\,F_s^2\,\tau_p^2} = \frac{8\,\lvert A\rvert\,(\ln 1000)^2}{F_s^2\,\mathrm{DECAY}^2}\ \text{semitones},
$$

$p$ being convex, the chord lies on one side of it. At $\lvert A\rvert = 48$ and 44.1 kHz: $0.094$ cent at 100 ms and $9.4$ cents at 10 ms (measured $0.093$ and $8.85$); $0.50$ cent at 10 ms and 192 kHz (measured $0.49$); the bound falls as $1/\mathrm{DECAY}^2$ and as $1/F_s^2$, and shrinks with the offset itself, so only the first stretches come near it. At DECAY 1 ms the drop is 60 dB down within 44 samples at 44.1 kHz, about five stretches: a click of pitch rather than a sweep, where the bound means nothing and only the points are exact. It ends on exactly 1 once $\lvert p\rvert < 10^{-4}$, at $t = \mathrm{DECAY}\,\ln(\lvert A\rvert/10^{-4})/\ln 1000$ ($1.89\,\mathrm{DECAY}$ at $\pm48$), and restarts with every note but a legato step or a slide. It multiplies the same shared ratio as the glide, eq. \eqref{eq:glideratio}:

$$ (eq:pitchratio)
f[n] = f_{\mathrm{base}}\; r[n]\; 2^{\,o[n]}\; 2^{\,p[n]/12},
$$

and `ratioAhead` gives the ratio a number of samples ahead, as `glideOctavesAhead` does for the glide, for the grain cloud.

> **Defaults Leave the Arithmetic Untouched.** With CHORUS MIX, ECHO MIX and (since v1.15.1) REVERB MIX at 0 none of the three stages is called and the output stage is v1.14's; with AMOUNT at 0 the envelope never starts and the voice runs v1.14's code. Moving the other controls at those settings renders bit for bit as the defaults.

### M12.5 The reverb as a feedback delay network

Version 1.15.1 (`Reverb.h`) adds a room: a feedback delay network of eight lines. Line $i$ has the length $\ell_i = s\,b_i$ seconds with the base lengths $b_i = 29.7,\ 37.1,\ 41.1,\ 43.7,\ 47.3,\ 53.9,\ 59.3,\ 67.1$ ms, chosen so that their echoes do not line up, and the scale $s$ set by SIZE. A one-pole low-pass sits in each loop, $a_r = e^{-2\pi f_r/F_s}$ with the cutoff moved logarithmically by DAMPING, and a decay gain $g_i$ makes every line fall 60 dB in $T_{60}$ whatever its length:

$$ (eq:fdnsize)
s = 0.6 + 0.8\,\mathrm{SIZE}, \qquad T_{60} = 0.4\ \mathrm{s}\times 15^{\mathrm{SIZE}}, \qquad g_i = 10^{-3\ell_i/T_{60}}, \qquad f_r = 18\ \mathrm{kHz}\times\left(\frac{1.5}{18}\right)^{\mathrm{DAMPING}},
$$

$T_{60}$ being $0.4$ s at SIZE 0 and $6$ s at 100%, and $f_r$ running from 18 kHz to 1.5 kHz. A pass through a line takes $\ell_i$ seconds and multiplies by $g_i$, that is by $-60\,\ell_i/T_{60}$ dB, so after $T_{60}$ seconds the level has fallen 60 dB. With $\eta_i[n]$ the Catmull–Rom read of line $i$ at $\ell_iF_s$ samples (eq. \eqref{eq:horner}), $q_i$ the value written into it, $\mathbf{e}$ the vector of the $e_i$, $x_i$ the input channel the line takes (the left for the even lines, the right for the odd) and $\mathbf{A} = \mathbf{H}_8/\sqrt8$ with $\mathbf{H}_8$ the Hadamard matrix of order 8,

$$ (eq:fdn)
q_i[n] = 0.35\,x_i[n] + \bigl(\mathbf{A}\,\mathbf{e}[n]\bigr)_i, \quad e_i[n] = g_i\,\bar\eta_i[n], \quad \bar\eta_i[n] = (1 - a_r)\,\eta_i[n] + a_r\,\bar\eta_i[n-1], \qquad y_L = 0.6\sum_{i\ \mathrm{even}} \eta_i, \quad y_R = 0.6\sum_{i\ \mathrm{odd}} \eta_i,
$$

the output of the stage being $\mathrm{dry} + M_v\,y$ with $M_v$ the reverb's MIX, glided linearly over 20 ms. This is a sum, not a crossfade: the dry signal keeps its full level at every MIX, and MIX scales only the room added to it, so MIX 0 is the dry sound alone (and the stage is skipped), MIX 50% the dry sound plus half the room, and MIX 100% the dry sound plus the whole room, whose output scale 0.6 puts it about 6 dB under the dry (measured below). $\mathbf{A}$ is orthogonal, $\mathbf{A}\mathbf{A}^{\mathsf T} = \mathbf{I}$, so mixing neither adds nor removes energy and favours no line: what the room loses on a pass is lost in the decay gains and the low-pass (and, a little, in the fractional read). The same three facts make it stable. At fixed settings one pass maps the vector of line outputs, at frequency $\omega$, through $\mathbf{A}$ times a diagonal matrix whose entries are $g_i$ times the low-pass's response times the read's times a delay; an orthogonal matrix has norm 1, the one-pole low-pass has $\lvert H\rvert \le 1$, the Catmull–Rom read has gain at most 1 and a delay has gain 1, so the pass has norm at most $\max_i g_i < 1$ at every frequency. The loop is contractive and its poles lie inside the unit circle. The argument needs all three: an orthogonal feedback matrix, every decay gain below 1 in magnitude, and damping with $\lvert H\rvert \le 1$. It holds for fixed settings; while SIZE glides the taps move, and the measurements below, not this argument, show the room stays bounded. The two sides are built from different lines, so the tail is stereo even from a mono input. After the input stops the room needs $2\,T_{60}$ to fall 120 dB, to which the stage adds $0.1$ s:

$$ (eq:fdntail)
T_{\mathrm{tail}} = 2\,T_{60} + 0.1\ \mathrm{s}, \qquad 0.9\ \mathrm{s}\ \text{at SIZE } 0, \quad 12.1\ \mathrm{s}\ \text{at } 100\%.
$$

Measured, with $T_{60}$ taken from a least-squares fit to the late tail, the energy of 50 ms blocks between $0.5$ and $2\,T_{60}$ in decibels, rather than from Schroeder's backward integral, which the noise floor of a finite run biases:

- **Decay.** $T_{60}$ of $0.39$, $1.50$ and $5.81$ s at SIZE 0, 50 and 100%, against the targets $0.40$, $1.55$ and $6.00$ s, each within 10%.
- **Damping.** With the input split at 3 kHz, the highs fall $28.7$ dB over the measured window at DAMPING 100% against $12.6$ dB for the lows, and $9.2$ and $6.9$ dB at DAMPING 0: the highs die sooner at 100% than at 0.
- **Tail.** After $T_{\mathrm{tail}}$ the wet sound is under $-120$ dBFS at every SIZE and DAMPING (worst $-159.99$ dBFS).
- **Stability.** At 44.1 and 192 kHz, SIZE 100%, DAMPING 0 and MIX 100%, full-scale noise gives finite output with peaks of $8.71$ and $6.12$ dBFS, and the level falls below $-60$ dB over the last half second of a 10 s run.
- **Stereo.** Independent noise on the two sides correlates at $-0.01$ after the room; at MIX 100% and SIZE 50% the wet sound is $-6.4$ dB under the dry.
- **Matrix.** Each basis vector has unit length after $\mathbf{A}$.
- **Clicks.** MIX and SIZE moved over noise step $0.8413$, against $0.8302$ for the steady sound, well within the 1.5 times allowed.


## M13. Glide, the internal clock and bar length

Four pieces of arithmetic new in v1.11.0: the path a glide takes, the position of the sequencer's internal clock, the length of a bar under a time signature, and the polymeter of a pattern against the bar (in turn `beginGlide` in `NeonSynthVoice.cpp` with `advanceGlide` in `NeonSynthVoice.h`; `internalBeatAt` in `MidiRouter.h`; `divisionBeats` in `Lfo.h`; the step index and swing in `StepSequencer.cpp`).

### M13.1 Glide: linear in octaves, exponential in frequency

Each voice keeps a base note of frequency $f_{\mathrm{base}}$ and an offset $o[n]$ in octaves. A glide of time $T_g$ (GLIDE, 0–2 s) from offset $o_0$ to target $o_\ast$ advances by a fixed step, clamped onto the target:

$$ (eq:glidestep)
\Delta o = \frac{|o_\ast - o_0|}{\max(1,\, T_gF_s)}, \qquad
o[n+1] = o[n] + \operatorname{sgn}(o_\ast - o[n])\,\min\!\bigl(\Delta o,\ |o_\ast - o[n]|\bigr)
$$

For a keyboard note $o_0 = (p - \mathrm{note})/12$, where $p$ is the voice's current pitch as a fractional MIDI note, and $o_\ast = 0$; for a legato step $o_\ast = (\mathrm{note} - \mathrm{base})/12$ from the current $o$. The offset scales the shared ratio of eq. \eqref{eq:ratio}, which every source reads (eq. \eqref{eq:oscstep}):

$$ (eq:glideratio)
f[n] = f_{\mathrm{base}}\; r[n]\; 2^{\,o[n]}
$$

**Constant time.** The offset reaches the target after $N = \lceil |o_\ast - o_0| / \Delta o \rceil = \lceil \max(1, T_gF_s) \rceil$ steps, independent of the interval $|o_\ast - o_0|$ (to within float rounding of $\Delta o$, absorbed by the clamp, which also makes the last step land on $o_\ast$ exactly). **Exponential path.** With $t = n/F_s \in [0, T_g]$ and no other modulation ($r = 1$), the offset is $o(t) = o_0 + (o_\ast - o_0)\,t/T_g$, so between the frequencies $f_0 = f_{\mathrm{base}}2^{o_0}$ and $f_1 = f_{\mathrm{base}}2^{o_\ast}$:

$$ (eq:glidepath)
f(t) = f_0 \left(\frac{f_1}{f_0}\right)^{t/T_g}, \qquad
\frac{d}{dt}\log_2 f(t) = \frac{\log_2 (f_1/f_0)}{T_g}, \qquad f(T_g/2) = \sqrt{f_0 f_1}
$$

Equal times give equal musical intervals, and the midpoint in time is the geometric mean in frequency (A2 to A4: 220 Hz at $T_g/2$, where a path linear in hertz would be at 275 Hz, already $\log_2(275/110) = 1.32$ of the 2 octaves up). For comparison, an RC lag on a volt-per-octave control voltage (the TB-303 slide) gives $o(t) = o_\ast + (o_0 - o_\ast)\,e^{-t/\tau}$: also roughly constant in time, since reaching within a fixed fraction of the interval takes a time proportional to $\tau$ alone, but never exactly arriving.

### M13.2 The internal clock: error of a sum versus a product

Let $u = 2^{-53}$ be the unit roundoff of IEEE-754 double, so a rounded operation returns $\hat x = x(1+\delta)$ with $|\delta| \le u$, and $\tfrac12\operatorname{ulp}(x) \le u|x|$. Up to v1.10.1 the clock summed block durations $\Delta_k = n_k\,\mathrm{bpm}/(60F_s)$:

$$ (eq:clocksum)
\hat b_N = \operatorname{fl}\!\bigl(\hat b_{N-1} + \Delta_N\bigr) \quad\Longrightarrow\quad
|\hat b_N - b_N| \;\le\; \sum_{k=1}^{N} u\,|\hat b_k| \;+\; \sum_{k=1}^{N}|\hat\Delta_k - \Delta_k| \;\lesssim\; N\,u\,b_N
$$

Since v1.11.0 it counts the integer samples $s$ since the last tempo change and evaluates one expression, three rounded operations whatever the number of blocks:

$$ (eq:clockprod)
\hat b = \operatorname{fl}\!\left(b_{\mathrm{origin}} + \frac{s \cdot \mathrm{bpm}}{60F_s}\right) \quad\Longrightarrow\quad
|\hat b - b| \;\le\; \gamma_3\, b \;\approx\; 3u\,b \qquad \left(\gamma_k = \frac{ku}{1-ku}\right)
$$

(with $b_{\mathrm{origin}}$ exact; each tempo change folds the position into $b_{\mathrm{origin}}$ and adds one such term). The sum's bound is no pessimism: nothing makes the roundings cancel, the same addend in the same binade tending to round the same way every time. In samples, multiplying by $S = 60F_s/\mathrm{bpm}$ with $b\,S = s$, the bounds are $N u s$ and $3us$. One-sample blocks ($N = s$) at 192 kHz and 120 bpm reach a step at $s = 216\,000$ with $u s^2 \approx 5.2\times10^{-6}$ samples, beyond the sequencer's $10^{-6}$-sample tolerance in $\lceil \cdot - 10^{-6}\rceil$ (so the step can fire one sample late); the product gives $3us \approx 7.2\times10^{-11}$, and stays below $10^{-6}$ until $s \approx 3\times10^{9}$ (about 4.3 hours at 192 kHz), the same floor as the sequencer's own subtraction $\mathrm{stepBeat} - \mathrm{blockStart}$ under any clock.

### M13.3 Bar length under a time signature

Positions are in quarter-note beats. A signature $n/d$ holds $n$ notes of value $1/d$, each $4/d$ beats long, so for the LFO's bar divisions ($n_{\mathrm{b}} \in \{4, 2, 1\}$ bars) and its period at tempo bpm:

$$ (eq:bar)
\beta = \frac{4n}{d}, \qquad B_{n_{\mathrm{b}}} = n_{\mathrm{b}}\,\beta, \qquad \rho = \frac{\mathrm{bpm}}{60\,B_{n_{\mathrm{b}}}}
$$

($\beta = 4$ in 4/4, giving $B = 16, 8, 4$ as before; 3 in 3/4 and 6/8; 3.5 in 7/8). Note lengths keep their beat values. A $\beta$ outside $[\tfrac1{16}, 64]$ is replaced by 4. When the host's last bar line $q_{\mathrm{bar}}$ is not a multiple of $\beta$ (the signature changed earlier), the position in cycles counts from it, with an estimated whole-bar count:

$$ (eq:barpos)
\Theta = \frac{\operatorname{round}(q_{\mathrm{bar}}/\beta) + (\mathrm{ppq} - q_{\mathrm{bar}})/\beta}{n_{\mathrm{b}}}, \qquad \vartheta = \operatorname{frac}(\Theta)
$$

which reduces to $\vartheta = \operatorname{frac}(\mathrm{ppq}/B_{n_{\mathrm{b}}})$ of eq. \eqref{eq:lfophase} when $q_{\mathrm{bar}}/\beta$ is an integer; for $n_{\mathrm{b}} = 1$ the phase is 0 at every bar line whatever the count. VST3 reports where the current bar began but not how many bars came before, so the whole-bar count is an estimate: it is steady within one stretch of a signature, which keeps 2- and 4-bar cycles in place there, but it cannot know the true bar number across several changes.

### M13.4 A pattern against the bar: the polymeter

A sequencer pattern of $L_p$ steps ($1 \le L_p \le 16$, LENGTH) played against bars of 16 steps repeats after $L_p$ steps while the bar repeats after 16. Step $k$ of the song plays pattern step $k \bmod L_p$, so the two cycles realign at the first $k$ that is a multiple of both:

$$ (eq:polymeter)
\operatorname{lcm}(L_p, 16)\ \text{steps} = \frac{16\,L_p}{\gcd(L_p, 16)}, \qquad L_p = 12 \to 48,\quad L_p = 7 \to 112,\quad L_p = 5 \to 80,
$$

that is 3, 7 and 5 bars of 1/16. A short odd length therefore turns over against the beat for a long time before it comes home. Swing delays the odd steps of the song, so the pattern and the swing pair realign after $\operatorname{lcm}(L_p, 2)$ steps; at an odd length $k$ and $k + L_p$ differ in parity, and a given pattern step is swung on one pass and straight on the next.

> **Defaults Leave the Arithmetic Untouched.** At GLIDE 0, with LEGATO off and no slides in the pattern, the offset is $o \equiv 0$ and the voice never evaluates eq. \eqref{eq:glideratio}; in 4/4, $\beta = 4$ and eq. \eqref{eq:bar} gives the v1.10.1 lengths exactly. Sessions that do not use the new controls therefore render as they did in v1.10.1.

## M14. Chance: the play count of a step

Version 1.16.5 (`StepSequencer.h`) gives each sequencer step a chance $c \in \{0, 1, \dots, 100\}$ per cent that it plays when it comes round. A step that is on and below 100 takes one draw $d$ from a xorshift64 generator, reduced to $\{0, \dots, 99\}$ from its top 32 bits, and plays when $d < c$; a step at 100, or off, takes none. With $p = c/100$ and the draws treated as independent and uniform, each cycle is a Bernoulli trial with success probability $p$. (The reduction of $2^{32}$ values to 100 leaves a bias below $10^{-7}$, which is negligible here.)

### M14.1 The mean and the spread of the count

Over $n$ cycles the number of plays $N$ has the binomial distribution

$$ (eq:binom)
P(N = k) = \binom{n}{k}\,p^{k}\,(1-p)^{n-k}, \qquad \mathrm{E}[N] = np, \qquad \operatorname{Var}[N] = np(1-p),
$$

because $N$ is the sum of $n$ independent indicators, each with mean $p$ and variance $p(1-p)$, and means and variances of independent terms add. The play rate $N/n$ therefore has mean $p$ and standard deviation

$$ (eq:chancerate)
\sigma_n(p) = \sqrt{\frac{p(1-p)}{n}} \;\le\; \frac{1}{2\sqrt{n}}, \qquad \text{with equality at } p = \tfrac12 .
$$

The rate is unbiased, and its spread falls only as $1/\sqrt{n}$: a hundred times the cycles for ten times the precision. At $p = 0$ and $p = 1$ the variance is zero, and the count is exactly $0$ or $n$, which the test checks with equality. For a step at 50% over one minute of 1/16 steps at 120 BPM, $n \approx 30$ cycles of 16 steps, the rate is $0.5 \pm 0.09$ (one standard deviation): 15 plays, give or take 2.7.

### M14.2 Why 10,000 cycles and a bound of 1.5 points

For large $n$ the count is nearly normal (De Moivre–Laplace), so the chance that a step's rate lies more than $\delta$ from $p$ is

$$ (eq:tail)
P\bigl(\lvert N/n - p\rvert > \delta\bigr) \approx \operatorname{erfc}\!\left(\frac{\delta}{\sigma_n(p)\sqrt{2}}\right)
$$

The test (`StepProbabilityTests.cpp`) plays $n = 10{,}000$ cycles of a pattern whose 16 steps carry the chances $0, 5, 10, 20, 25, 33, 40, 50, 60, 66, 75, 80, 90, 95, 99, 100$ per cent, and requires each rate to be within $\delta = 1.5$ points $= 0.015$ of its chance. At $n = 10{,}000$ the worst spread is $\sigma = 0.005$, at $p = \tfrac12$, so the bound is $3\sigma$ there: eq. \eqref{eq:tail} gives $0.27\%$ for that step; for the others it is further out ($3.06\sigma$ at 40 and 60%, $3.46\sigma$ at 25 and 75%, $5\sigma$ at 10 and 90%, $6.9\sigma$ at 5 and 95%). Added over the fourteen steps that are neither 0 nor 100, the chance that a correct generator would fail one of them is about $1.1\%$. The generator is seeded (§17.8), so the test is not a lottery run afresh each time: it gives the same result on every run, and the figure says how likely a correct generator is to have passed by luck rather than by merit. The largest difference measured is $0.70$ points.

The choice balances two things. A smaller $n$ widens the spread: at $n = 1000$ the worst $\sigma$ is $1.6$ points, so the bound would be under one standard deviation and the test would fail a correct generator about a third of the time. A larger $n$ lengthens the test for little: $n = 100{,}000$ gives $\sigma = 0.16$ points, and the 1.5-point bound would be $9\sigma$, much more than is needed. And the bound still has teeth: a generator that played a step at 50% three points too often would sit at $6\sigma$ from $p$, and fail with probability above $99.8\%$, while one that was a single point out would pass about $84\%$ of the time. The test finds a bias of a few points, not of a fraction of one.

### M14.3 The generator and its seed

Each draw updates one 64-bit word $x$ of a xorshift generator by three shifts, each followed by an exclusive-or with the word it came from:

$$ (eq:xorshift)
x \leftarrow x \oplus (x \ll 13);\quad x \leftarrow x \oplus (x \gg 7);\quad x \leftarrow x \oplus (x \ll 17).
$$

Each of the three is linear on the 64 bits taken as a vector over GF(2), so the update is a $64\times64$ matrix over GF(2). For the triple $(13, 7, 17)$ its order is $2^{64} - 1$: the state goes through every non-zero word before it returns, so one word and a handful of instructions are enough. The zero word is the one fixed point ($0 \mapsto 0$), so the seed must never be 0. Because the rule is linear the low bits are the weakest; the draw takes the top 32 bits and reduces them to $0, \dots, 99$ by a remainder. $2^{32}$ is not a multiple of 100, so 96 of the values appear once more than the others, out of $2^{32}$, which is the bias below $10^{-7}$ of the introduction to this chapter.

Whenever playback starts or the transport jumps, the generator is seeded from the transport's position in samples, $s$, by

$$ (eq:seed)
x_0 = \operatorname{splitmix64}(K \oplus s), \qquad K = \mathrm{0x4e656f6e53796e74}\ \text{(the bytes of ``NeonSynt'')},
$$

and by $K$ itself if that is 0. SplitMix64 adds a large odd constant and passes the sum through two multiply and shift-xor rounds, so that a change of one bit in the input changes about half the bits of the output. Starts one sample apart then give streams that have nothing to do with each other, which a linear generator seeded with $s$ itself would not (its outputs for $s$ and $s + 1$ are related by the same matrix).

The generator that randomise draws from is not this one but JUCE's `Random`, a 48-bit linear congruential generator:

$$ (eq:lcg)
x_{k+1} = (x_k \times 25214903917 + 11) \bmod 2^{48}, \qquad \mathrm{value} = \left\lfloor \frac{x_{k+1}}{2^{16}} \right\rfloor\ (32\ \text{bits}), \qquad \operatorname{nextInt}(m) = \left\lfloor \frac{\mathrm{value}\times m}{2^{32}} \right\rfloor.
$$

The low bits of an LCG cycle with short periods, so taking the top 32 bits and reducing the range by a multiply and a shift, rather than a remainder, uses only its good bits; each outcome's probability then differs from $1/m$ by less than $2^{-32}$.

> **Chance Needs No Memory of the Last Cycle.** The draws are independent, so a step at 90% has missed twice running $1\%$ of the times it comes round, and a step at 50% plays seven in a row about $0.8\%$ of the time. Streaks are part of chance, not a fault in the generator. Steps at 100, and off, take no draw, so changing one step's chance to 100 shifts the stream: every later step meets different numbers.

# Part II — Architecture and DSP

## 1. Architecture and complexity

### 1.1 From notes to samples

Digital signal processing, or DSP, uses numerical operations to generate, analyze, or transform sampled signals. A sample is an amplitude value; sample rate F<sub>s</sub> is the number of values representing one second.

A voice is an independently evolving sound instance with its own pitch, envelope, playback position, and filter state. Polyphony means several voices evolve simultaneously. NeonSynth has sixteen voices, each selecting Oscillator, Sample, Granular, or Random at note-on. The Voices parameter (1 to 16, default 16) lets new notes use only the first N of them.

![NeonSynth's DSP architecture and signal flow, top to bottom. Top row: keyboard MIDI on channel 1 (velocity, pressure) and the step sequencer on channel 16 (16 steps, TIE, SLIDE, CHANCE drawn from a xorshift64 generator) go into MIDI routing (HOLD for the keyboard, CHORD, silent when a note falls outside SCALE, ARP, whose steps play the held keys, the sequencer mode), then voice allocation (the first N of 16 voices set by VOICES; LEGATO and slides move a sounding voice). Beside them, the shared modulation, worked out once per block: pitch bend, the mod wheel's vibrato at 5.5 Hz and the LFO (sine, triangle, square, saw, random) give the pitch ratio r[n] = 2 to the power (bend + vibrato + LFO pitch) / 12, the LFO cutoff, the tremolo gain tr[n] and LFO to FEEDBACK. Middle, one voice of 16, each note playing one source: the voice pitch r[n] times aftertouch vibrato times 2 to the o[n] (GLIDE) times 2 to the p[n]/12 (pitch envelope) is read by every source. The Oscillator (sine, square, triangle, saw; BLEP, CUSTOM or NAIVE) and Random (16 evolving steps), whose phase FM and the PITCH feedback route offset, pass through CHOP (16 times COMB steps, inside the oscillator), equal-power noise and the sine fold (2x oversampled); Sample (Catmull-Rom reads of full-, half- and quarter-rate copies) and Granular (up to 32 grains, each with its own pan when PAN SPREAD is up) bypass them. All four then go through the ring modulator, (1 - M) x + M x c[n], whose sine carrier c[n] runs at RATIO times the pitch or at HZ and also drives FM; then velocity times the amp ADSR; a summing point where the DELAY route returns; drive (ADAA) and the state-variable filter (low-, high-, band-pass or notch, van der Pol limiter with a ceiling of velocity times envelope, cutoff moved by the filter envelope, velocity, LFO and aftertouch), which filter ON switches together. The tap w[n] after the filter feeds three red routes one sample later: PITCH to the oscillators' phase, FOLD to the fold's drive, and DELAY through a delay line of the period times TUNE (Hermite reads) back to the summing point. After the tap: an output DC blocker at 10 Hz, only while PITCH or FOLD runs; times AT to AMP; a diamond where the SHAPE strip's HEARD line and the scope's SLOW read; the pitch-based pan (C4 centre, WIDTH). A velocity box lists what velocity moves: level, cutoff, FM index, fold drive, pitch envelope, feedback. Bottom, all voices together once per block: the sum, CHARACTER (Volterra series with 64-tap kernels, 3x oversampled between 181-tap Kaiser FIRs, MIX), the tremolo times tr[n], then chorus (two delays swept in quadrature), echo (TONE, ping-pong, SYNC) and reverb (8-line Hadamard FDN), each skipped at MIX 0, then GAIN, the soft clipper (-6 dBFS knee, -1 dBFS maximum) and A/B compare's loudness match (0 dB or less) to the audio output; a diamond after the match marks where the scope and spectrum read, through a FIFO, and where the Standalone's REC records. A legend gives solid black for audio, dashed for modulation, red for feedback, violet for the effects.](images/dsp-architecture.svg)

**Figure 1.1.** NeonSynth's DSP architecture and signal flow. One voice is drawn of the sixteen; the stages above and below it run once per block for all voices. Black arrows carry audio, dashed ones the modulation worked out once per block, red ones the feedback routes, which read the tap after the filter one sample later (Chapter 13); the effects are in violet (Chapter 15). CHOP is drawn as a stage but runs inside the Oscillator and Random sources (Chapter 4); the output DC blocker runs only while → PITCH or → FOLD is on; most stages are skipped, bit for bit, at their neutral setting (a MIX or an amount at 0). With PAN SPREAD up, a granular voice's grains carry their own pans in place of the voice's. The A/B match is at 0 dB unless A/B compare turns the louder version down (§20.8). The diamonds mark where the displays read: HEARD and SLOW after AT → AMP and before the pan, the scope and spectrum (and the Standalone's REC) at the very end. *Explanatory schematic,* checked against the source: each box is a stage in the order [`NeonSynthVoice::renderSamples`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) and [`NeonSynthProcessor::processBlock`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp) run them; it is drawn by `docs/figures/dsp_architecture.py`, not measured from audio. The same path in text:

Figure 1.1 draws this path from the notes to the samples; the formulas of its modulation routes (velocity, aftertouch and LFO FEEDBACK) are in §11.11.

One source per voice is not monophonic operation. A granular voice can itself contain many grains. CHOP, Noise, and Fold apply only to Oscillator and Random; Sample and Granular bypass them. Since v1.13.0 the ring modulator follows them on all four sources, and FM reaches Oscillator and Random only (Chapter 9); CHARACTER acts once on the summed stereo voices (Chapter 14). Since v1.14.0 the filter's output can feed back into the voice, one sample later, by three routes: to the oscillator's phase (→ PITCH, through FM's input) and to the fold's drive (→ FOLD), both on Oscillator and Random only, and round a delay line tuned to the note into the point after the amp envelope (→ DELAY, every source) (Chapter 13). Since v1.15.0 a pitch envelope in each voice multiplies the same pitch ratio as the glide (§11.9), and the summed voices pass, after the tremolo and before GAIN, through a chorus and an echo, and since v1.15.1 a reverb, each skipped entirely while its MIX is 0 (Chapter 15). Since v1.16.1 a note's velocity can also move the FM index, the fold's drive, the pitch envelope's amount and the feedback routes, and since v1.16.2 key pressure (aftertouch) can move the cutoff, the level after the feedback tap and a vibrato; since v1.16.5 the LFO can scale the feedback routes (LFO FEEDBACK). All of these are skipped at 0 (§11.11). In NeonSynth, the voice signal path routes the amplitude-enveloped signal into the pre-filter ADAA drive stage and multi-mode resonant state-variable filter (modulated by cutoff, filter envelope, velocity, and the LFO) before pitch-dependent stereo panning. The instrument has no live audio-input processing path: recordings enter through loading.

A shared modulation stage (Chapter 11) runs once per block, before any voice renders. It reads pitch bend and the mod wheel from the block's incoming MIDI, renders the LFO, and hands every voice the same per-sample buffers: a pitch ratio that all four sources apply, an LFO cutoff that joins the filter's octave sum, and a tremolo gain that multiplies the sum of the voices. Figure 1.1 above draws it with the voice; the manual draws the same path as [Figure 10](https://github.com/kv244/NeonSynth/blob/v1.18.4/docs/NeonSynth-User-Manual.md#signal-path).

Voice allocation assigns each note-on to a voice. JUCE's `Synthesiser` takes a free voice, or steals a sounding one when all are busy. With Voices at 16, NeonSynth leaves that choice to JUCE, so sessions saved before v1.9.0 allocate and steal exactly as before. Below 16, NeonSynth's own `findFreeVoice` looks only at the first N voices, in the order set out in §1.5. Voices above the limit keep their notes until those end, so lowering the limit never cuts a note off. With one voice the instrument is monophonic with retrigger: the new note takes over the sounding voice, whose envelope attacks from its current level and whose phase continues (Chapter 10), so there is no click. Since v1.11.0 that note can also glide from the old pitch (GLIDE, §11.7), and with LEGATO an overlapping key moves the voice without restarting its envelopes (§11.8).

### 1.2 Order is part of the sound

A linear operation obeys superposition: processing a sum equals summing separately processed inputs, and scaling the input scales the output proportionally. Nonlinear processing violates those relationships and can create new frequencies.

For nonlinear folder F and envelope E:

$$
E[n] \times F(x[n]) \neq F(E[n] \times x[n])
$$

NeonSynth folds before its amplitude envelope. A fading envelope therefore scales the folded signal without itself reducing folder drive. The ring modulator (Chapter 9) sits between the two. For a fixed carrier it is linear in x, so moving it after the envelope would change nothing; what matters is that it comes after FOLD, which therefore folds the unmodulated wave, and before the drive and the filter, which therefore shape the sidebands. CHARACTER (Chapter 14) is nonlinear and comes after the voices are summed: a chord is bent as one signal, so it makes intermodulation products between the notes that no per-voice stage could make, and its result depends on how loud the sum is. The chorus and the echo of v1.15.0 and the reverb of v1.15.1 (Chapter 15) come after CHARACTER and the tremolo and before GAIN, in that order. The chorus is linear for fixed settings (a filter whose delay moves); the echo is linear until its repeats reach the knee of the soft clip inside its loop, at −6 dBFS. Because they follow the tremolo, the echo repeats a tremolo as it was played, and because they precede GAIN, the fader changes the level of their result and not what they do. Downstream of the amplitude envelope, the drive and resonant filter stages use homogeneity with respect to the envelope level L so that drive saturation and filter self-oscillation track the envelope contour cleanly while preserving exact signal ordering. Noise follows CHOP, so muted waveform segments can still contain noise; Fold processes their combination. The feedback routes of v1.14.0 (Chapter 13) make order circular: the filter's output, which every earlier stage has shaped, comes back to the oscillator, the fold and the point after the envelope. Because the tap follows the amp envelope, → PITCH and → FOLD act harder while the note is loud and fade with it; because it follows the filter, CUTOFF decides which harmonics go round the loop again.

### 1.3 Execution contexts

An audio callback produces a block of samples before a deadline. File access, waiting, allocation, and destruction can be unpredictable and should not become prerequisites for the next block.

| Context | Work |
|---|---|
| Audio callback | Events, modulation, voices, filtering, mixing |
| GUI/message thread | Controls, drawing, spectrum analysis |
| Background workers | Sample preparation and log writing |

A FIFO transfers items in first-in, first-out order. Atomic fields support indivisible accesses under the language's concurrency rules. NeonSynth uses these mechanisms for display transfer, including the MODULATION panel's LFO phase and value and the bend and wheel positions (relaxed atomics written once per block), while prepared samples are published separately and retired only when safe. Individual atomic accesses do not by themselves guarantee an entire multi-field snapshot is coherent; the displayed telemetry tolerates neighboring-block values.

### 1.4 Complexity

Big-O notation describes growth, not exact CPU time. With B samples, V active voices, G grains per voice, L<sub>s</sub> stored samples, K filter taps, and N FFT points:

| Subsystem | Approximate work | Main challenge |
|---|---|---|
| Oscillator, envelope, filter, pan | O(BV) | State, continuity, and coefficient decimation |
| CHOP and edge correction | O(BV) | Boundary correctness |
| Modulation buffers (LFO, bend, wheel) | O(B), shared by all voices | Sample accuracy and bit-identity at rest |
| Ring modulator and FM carrier (v1.13.0) | O(BV) | Carrier level over long notes; band-limiting a moving read point |
| Feedback stage (v1.14.0) | O(BV), plus a delay line of 200 ms per voice | Bounding the loop gain; DC; tuning the comb; aliasing of self-FM |
| CHARACTER (v1.13.0) | O(B · 3 · 3 · 64) for the sum, plus the 3× filters, per channel | Aliasing of the cubic; latency; level matching |
| Chorus and echo (v1.15.0) | O(B) for the sum, per channel, plus delay lines of 25 ms (chorus) and 3 s (echo) per channel | Reading a moving delay; the loop's decay and its tail; no click when a setting moves |
| Pitch envelope (v1.15.0) | O(BV) while it runs: one multiplication per sample, two `exp2` every 8 samples | The straight-line error between exact points |
| Reverb (v1.15.1) | O(B) for the sum: eight Hermite reads, eight one-pole low-passes and a 24-addition Hadamard transform per sample, plus eight delay lines | Stability of the loop; no click when SIZE moves the taps |
| Aftertouch and LFO FEEDBACK (v1.16.2, v1.16.5) | O(BV) while a route is on: a glide and a multiplication or an `exp2` per route; O(B) for the LFO's scale | Bit-identity at 0; no zipper from 7-bit pressure |
| Sample playback | O(BV) | Reconstruction and looping |
| Granular playback | O(BVG) | Scheduling and memory access |
| Sample preparation | O(L<sub>s</sub>K) | Filtering and safe publication |
| FFT analysis | O(N log N) | Analysis and normalization |

The short sine-folder and state-variable filter equations require substantial surrounding code for oversampling, anti-aliasing, and state continuity. Conversely, a large control panel can have little mathematical complexity. Benchmarking must accompany complexity analysis.

The v1.11.0 additions are cheap by this measure. A gliding voice pays one `exp2` per sample while it moves, O(B) per gliding voice and nothing at rest; the note stack and the stealing search are O(16) per note event, not per sample; the scale lock is O(12) per note set, on the message thread.

The v1.13.0 additions differ by an order of magnitude. The carrier is one complex rotation per voice and sample, four multiplications and two additions, plus one multiplication for the ring or a phase offset for FM. CHARACTER runs once for the whole instrument, but at three times the sample rate it evaluates three 64-tap kernels for every high-rate sample, 3 × 3 × 64 = 576 multiply-adds per output sample and channel, and the two 181-tap filters add about 384 more (three 64-tap phases up, one 192-tap dot product down): about 960 multiply-adds per sample and channel, against a few dozen for a voice's filter. Even so it costs less than one percent of a core (§14.5), because it is done once and not sixteen times.

The v1.14.0 feedback stage is the opposite case: little arithmetic per sample, but sixteen times over. Each voice with a route on runs per sample four 10 ms glides, a soft clip for → PITCH and → FOLD and another for → DELAY, a 10 Hz DC blocker per route and one on its output, a one-pole low-pass for → PITCH, and a four-point Hermite read of the delay line (§13.8). No stage dominates; together they are about 200 instructions per voice and sample for → DELAY alone, and with all three routes at 50% on 16 voices the stage costs about 5.6 points of a core on the build machine (§13.9). Its memory is the delay line, a power of two holding 200 ms: 16 384 floats (64 KB) per voice at 44.1 and 48 kHz, 1 MB for sixteen voices, and 4 MB at 192 kHz, allocated in `prepare` and never on the audio thread.

The v1.15.0 effects are cheap again, for CHARACTER's reason: they run once for the instrument, not once per voice. Per sample and channel the chorus does one Hermite read of its line (four loads and about ten multiply-adds), its crossfade, and its share of one LFO rotation (four multiplications for both sides); the echo one Hermite read, a one-pole low-pass, a soft clip and one write with the feedback and the ping-pong routing. In two runs of `RenderBenchmark` on the shared build machine, sculpt 16 with the chorus, the echo, or both at MIX 50% took 3.50 to 3.84% of a core against 3.79 to 3.84% for sculpt 16 alone (§15.8): their cost is below what those runs resolve. Their memory is the delay lines, allocated in `prepareToPlay`: the chorus's two lines a power of two of at least 25 ms plus four samples (2048 floats at 44.1 and 48 kHz, 8192 at 192 kHz), the echo's two lines 3 s plus four samples (1.15 MB for the pair at 48 kHz, 4.6 MB at 192 kHz). The pitch envelope is per voice but small: one multiplication per sample, and a multiplication and two `exp2` every eight samples (§11.9); while it runs the voice takes the pitch-modulated path of every source, as a glide does.

### 1.5 Voice stealing is a policy

When every allowed voice is busy, a new note must take one that sounds. No choice is free of cost: whichever voice is taken loses its note. The order in which candidates are tried is therefore a policy, a stated preference about which loss matters least, rather than an algorithm with a correct answer. Below the full 16, `LimitedSynthesiser::findFreeVoice` searches the first N voices in this order:

```text
1. a free voice (not active), the lowest-numbered first
2. the oldest voice already playing the same note number
3. the oldest released voice: key up and not held by the sustain or sostenuto pedal
4. the oldest voice of all
```

Each rule has a reason. The same note first, because playing a pitch again is the clearest sign that its old instance is finished, and two voices on one pitch would beat against each other. A released voice next, because it is already fading; a note held by the pedal still counts as held, since the player meant it to sound. Age decides within each class ("oldest" by JUCE's start counter, `wasStartedBefore`), because the oldest note has had the longest time to be heard. Up to v1.10.1 a pedal-held note counted as released, and of two voices on one pitch the lower-numbered was taken rather than the older; v1.11.0 corrected both, and `tests/VoiceStealingTests.cpp` checks the order against a reference implementation.

At 16 voices JUCE's own policy applies. It tries the same note, then the oldest released voice, then the oldest voice whose key is up, but it also protects the lowest and the highest held notes, the bass and the melody of a chord, from being stolen unless nothing else is left. NeonSynth's reduced pool does not protect them: with two or three voices, protecting two would leave almost no choice, and the player who lowers Voices is asking for a small, predictable pool.

The search is O(N) per note-on and runs under the synth's lock on the audio thread, with no allocation. Outside music, the same question is cache replacement: least-recently-used eviction is "oldest first", and preferring entries already marked invalid is "released first".

**Repository reading:** [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h), [`src/plugin/VoiceAllocator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/VoiceAllocator.h) (`LimitedSynthesiser::findFreeVoice`, moved from the processor in v1.11.1), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp), [`src/plugin/PlayingSynthesiser.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/PlayingSynthesiser.h), [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h), [`src/state/SampleSlot.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SampleSlot.h), [`src/dsp/CytomicSvf.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/CytomicSvf.h), [`tests/VoiceStealingTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/VoiceStealingTests.cpp).

## 2. Oscillators, harmonics, and edge correction

*The mathematics of this chapter, in full: [Chapter M2](#m2-band-limited-edges-blep-and-blamp) and [Chapter M3](#m3-fourier-series-folding-and-wavetables).*

### 2.1 Phase accumulation

Frequency is repetition rate; phase is position within a cycle. A phase accumulator stores that position and advances it each sample by frequency / sampleRate, wrapping at 1 (eq. \eqref{eq:phase}), the same basic principle used by numerically controlled oscillators.

Different functions turn phase into amplitude:

```text
sine:     sin(2π phase)
saw:      2 phase − 1
square:   +1 for phase < 0.5, otherwise −1
triangle: 4 phase − 1 below 0.5, otherwise 3 − 4 phase
```

NeonSynth retains phase across notes and caps the phase increment just below Nyquist (eq. \eqref{eq:phase}). Calling `setWaveform()` only stores a pending waveform shape; it is applied unconditionally when the phase wraps past 1.0 (at the start of the next cycle). Across this waveform switch, the treble-compensation filter retains its state history. Boundary latching prevents mid-cycle discontinuities, though it is an update policy rather than a guarantee that every waveform pair shares identical boundary amplitude.

Since v1.9.0 the increment can also be multiplied, sample by sample, by the shared pitch ratio r[n] of Chapter 11 (eq. \eqref{eq:oscstep}). The cap applies to the modulated increment, so a bend far up stays below Nyquist. The note's own increment is kept, so when the modulation ends the oscillator is back on it exactly. The Random source (Chapter 3) follows the same rule.

### 2.2 Harmonics and timbre

The fundamental is a periodic waveform's base repetition frequency. Harmonics are integer multiples of it. A spectrum describes frequency content; timbre also includes how that content and articulation evolve over time.

An ideal sine contains one frequency. Square and triangle contain odd harmonics, with the triangle's upper components declining more rapidly. A saw contains odd and even harmonics. The [Roland oscillator explanation](https://static.roland.com/manuals/s-1_manual_v102/eng/87294902.html) gives related waveform descriptions.

### 2.3 Nyquist and aliasing

**The limit.** A sampled signal is a list of numbers, F<sub>s</sub> of them per second, with nothing recorded between them. The Nyquist frequency is half the sample rate: 24 kHz at 48 kHz. Below it, every cycle of a sine gets more than two samples, and only one sine below the limit fits them. Above it, a cycle gets fewer than two, and the same samples also fit a slower sine. Exactly at the limit the samples can miss the wave altogether: a sine at F<sub>s</sub>/2 sampled at its zero crossings is a row of zeros.

**The ambiguity.** Frequencies separated by an integer multiple of the sample rate give identical samples, because between one sample and the next the faster one turns through whole extra cycles that nobody sees (§M1.3). For real signals the same holds for two frequencies that add up to a multiple of F<sub>s</sub>, so 30 kHz has a partner at 48 − 30 = 18 kHz: their cosines have the same samples, and their sines the same samples with the sign reversed. Aliasing is this ambiguity appearing in the result. The converter must play one of the candidates, and it always plays the one below Nyquist.

![Two panels. Left: cosines at 18 kHz and 30 kHz drawn over eight sample periods at 48 kHz; the curves differ, but they cross at every sample, so both pass through the same nine points. Right: the frequency heard against the frequency generated, a zigzag that rises to 24 kHz, falls back to 0 at 48 kHz and repeats; 18, 30 and 66 kHz are all heard at 18 kHz.](images/aliasing-samples.svg)

**Figure 2.1.** (a) Cosines at 18 and 30 kHz pass through the same samples at 48 kHz. (b) The frequency heard for each frequency generated: the axis is folded at every multiple of 24 kHz. *Drawn from the formulas, not from audio* (`docs/figures/aliasing_samples.py`).

**The fold.** Figure 2.1b shows why aliasing is also called folding. As a tone rises past Nyquist, the tone heard turns round and comes down by the same amount; at the sample rate itself it reaches 0 Hz, and then it climbs again (eq. \eqref{eq:fold}).

| Generated, at F<sub>s</sub> = 48 kHz | 18 kHz | 25 kHz | 30 kHz | 47 kHz | 48 kHz | 50 kHz | 66 kHz |
|---|---|---|---|---|---|---|---|
| Heard | 18 kHz | 23 kHz | 18 kHz | 1 kHz | 0 (DC) | 2 kHz | 18 kHz |

**Why it sounds wrong.** One folded sine is only a wrong note. A musical wave has many harmonics, and each folds separately. Before folding they are multiples of f<sub>0</sub>; afterwards they generally are not, so they no longer fuse with the note but sound beside it as unrelated, inharmonic tones. After one fold they also move the wrong way, falling while the note rises. The exception is a note whose frequency divides the sample rate exactly, 2400 Hz at 48 kHz for instance: there every alias lands on a harmonic and changes only the timbre.

**Jumps and corners.** How much folds depends on how fast the harmonics fall. A naive saw has an amplitude discontinuity, a jump, and its harmonics fall as 1/k. A triangle has no jump but a slope discontinuity, a corner, and its odd harmonics fall as 1/k². Neither series ever ends, so both waves ideally need unlimited bandwidth, and at any finite sample rate some of it folds. The amounts differ greatly:

| Harmonic k, relative to the fundamental | 3 | 11 | 101 |
|---|---|---|---|
| Saw, 1/k | −9.5 dB | −20.8 dB | −40.1 dB |
| Triangle, 1/k² | −19.1 dB | −41.7 dB | −80.2 dB |

Pitch matters as much. At 48 kHz a saw at 220 Hz has 109 harmonics below Nyquist, so the first to fold is already 40.8 dB down. At C#7 (2217 Hz) only ten fit, and the eleventh folds at −20.8 dB (§M3.3). Aliasing is therefore mostly a problem of high, bright notes.

**What can be done.** Once a partial has folded, its samples are those of an ordinary tone inside the band, and no later filter can tell it from a wanted one. Prevention must come before or during sampling. An audio interface puts an analogue low-pass filter in front of its converter. A software oscillator has no such stage: evaluating the saw's formula at each sample is itself the sampling, and the harmonics above Nyquist fold at that moment. Two terms describe the remedy. *Band-limiting* restricts a signal's frequency content, ideally to nothing above Nyquist. *Anti-aliasing* is any measure that reduces folding, whether or not it band-limits perfectly. NeonSynth uses four:

- **Correct the edges.** The saw, square and triangle get a small correction at each jump or corner, which lowers the harmonics that would fold (§2.4). It is cheap and reduces aliasing without removing it.
- **Leave the harmonics out.** CUSTOM sums only those below Nyquist at the pitch being played (§2.8).
- **Work at a higher rate.** FOLD and CHARACTER create new harmonics from whatever they are given, so they run at two and three times the sample rate, and what lies above Nyquist is filtered out before the return (§6.2, §14.3).
- **Average the nonlinearity.** The filter's DRIVE also creates harmonics. It uses ADAA, which takes the clipping curve's mean over each sample step instead of its value at one point (§12.4).

To hear the problem itself, switch NAIVE on and play a rising scale on a saw in the top octaves (§2.6).

### 2.4 BLEP and BLAMP

BLEP means band-limited step: a smoothed substitute for an instantaneous amplitude jump. A residual is the correction added to the naive waveform rather than a complete replacement waveform. BLAMP means band-limited ramp and corrects a change of slope. It is appropriate for triangle corners rather than saw resets. The ideas are those of the alias-suppressed oscillators of [Välimäki et al. 2010] (steps) and of [Esqueda et al. 2016] (corners).

The corrected sample is the naive one plus the jump height times the step residual plus the slope change times the corner residual (eq. \eqref{eq:residuals}).

PolyBLEP approximates corrections with short polynomials. NeonSynth's `PolyBlepOscillator` name is historical: the implementation (`Blep4`) uses four-point residuals derived from a cubic B-spline kernel spanning 4 samples (±2 samples around the discontinuity), the step residual of eq. \eqref{eq:blep} and the corner residual of eq. \eqref{eq:blamp}.

These residuals apply in full, each edge's uncut by the next, while the phase step per sample stays within the bound of §M2.2, on the saw, the square and the triangle alike. Above it, up to the 0.49 phase-increment cap, some aliasing returns, though the output remains strictly bounded. The bound is 12 kHz at 48 kHz; bending a high note upward can carry it across that point.

```text
value = naiveWaveform(phase)
for each nearby amplitude edge:
    value += edgeJump × stepResidual(edgeDistance)
for each nearby corner:
    value += slopeChange × cornerResidual(cornerDistance)
advancePhase()
```

The implementation challenge is overlapping corrections and keeping edge assumptions consistent while settings change. This is practical anti-aliasing, not ideal brick-wall filtering.

### 2.5 Treble compensation

An FIR, or finite impulse response, filter sums a finite number of weighted input samples. The positions are taps; their weights are coefficients.

NeonSynth partly restores treble softened by the 4-point B-spline correction, with the three-tap filter of eq. \eqref{eq:treble} (its gain, +6.4 dB at Nyquist, is worked out in eq. \eqref{eq:treblegain}). The filter leaves low frequencies alone and lifts the top octave, so restoring the wanted harmonics also amplifies any alias left near Nyquist. The sine, which has no edges to correct, and the Random source, whose steps run far above Nyquist at high notes, bypass it; so does NAIVE (§2.6).

### 2.6 NAIVE: the waveforms without band-limiting (v1.12.0)

The NAIVE switch removes everything §2.4 and §2.5 add. With it on, `PolyBlepOscillator` returns the textbook square, saw and triangle: no BLEP or BLAMP residual and no treble compensation. Random's steps (Chapter 3) and CHOP's cuts (Chapter 4, `Chop::setHardEdges`) become hard edges too. The sine has no discontinuity to correct, so it is unchanged. The switch takes effect at the next cycle boundary, like a waveform change, so switching never produces a step of its own; and because the naive and the corrected waves share their level, an A/B comparison isolates the aliasing.

What NAIVE lets you hear is the folding formula, eq. \eqref{eq:fold}: a partial above Nyquist is indistinguishable from the one inside 0 … F<sub>s</sub>/2 that it folds to. A sawtooth at C#7 at 48 kHz has ten harmonics below Nyquist, and the 11th, 12th and 13th land between the note's own harmonics (the worked figures, and the manual's Figure 12 with its measured peaks, are in §M3.3). The aliases move against the note: as f<sub>0</sub> rises, F<sub>s</sub> − kf<sub>0</sub> falls, which is why a rising run with NAIVE on carries a falling whistle. The SPECTRUM marks each folded partial of the lowest sounding note in red, at the folded frequency and at the level the harmonic would have had (1/k for the saw and square, 1/k² for the triangle; `SpectrumView::aliasMarks`, checked in `EditorTests`: 25 kHz folds to 23 kHz at 48 kHz). Why the triangle aliases so much less than the saw or square, with the levels measured on C#7, is in §M3.1: its harmonics fall as 1/k², theirs as 1/k.

### 2.7 The Fourier series and the Gibbs phenomenon (v1.12.0)

A periodic wave is a sum of sines at whole multiples of its fundamental. CUSTOM (§2.8) builds its wave from that sum directly, up to 32 terms, with a level a<sub>k</sub> (0 to 1) and a phase φ<sub>k</sub> for each (eq. \eqref{eq:series}). The four presets are the classical series written in that form, at the oscillator's own level: the levels and phases of SINE, SAW, SQUARE and TRIANGLE are eqs. \eqref{eq:sq}, \eqref{eq:saw} and \eqref{eq:tri} (`HarmonicSpectrum` in `Wavetable.h`).

A truncated series converges to a smooth wave, but not uniformly to one with a jump. Beside each jump the partial sum overshoots by about 9% of the jump, and adding terms only narrows the ripple, never lowers it: the Gibbs phenomenon. With the SQUARE set at 32 harmonics the peak stands just above that limit (the limit and the measured peak are in §M3.2; `FourierTests`). This is why a band-limited sawtooth or square is never perfectly straight next to its edge, and why BUILD (which steps the number of terms from 1 to 32) shows the ripple tightening without shrinking.

The ear does not hear the phases of steady harmonics, only their levels. ZERO PHASE sets every φ<sub>k</sub> to 0: the cycle drawn in the SHAPE strip changes completely, while the spectrum, and the sound, do not (the reason, and its limit, are in §M3.6).

### 2.8 Wavetables: CUSTOM at any pitch (v1.12.0)

Summing 32 sines per voice per sample would cost 512 sine evaluations per sample with 16 voices. CUSTOM instead plays from tables. `WavetableSet::build` sums the series into 32 tables of 2048 points each, table n holding harmonics 1 … n, cumulatively (eq. \eqref{eq:tables}, with the one scale that serves all 32 of them). Building a set is 65 536 sine evaluations, well under a millisecond, on the message thread; a set is about 256 KB.

The cumulative tables make band-limiting a lookup rather than a design problem. A voice whose phase step is Δt (cycles per sample, glide, bend, vibrato and the LFO included) can play harmonics up to k < 1/(2Δt), so it reads the table of eq. \eqref{eq:nplay}, and no harmonic it plays is at or above Nyquist. (Under FM, v1.13.0, Δt is widened by the most the read point's offset can move in a sample, so the rule holds for the modulated wave too: §9.3.) Octave-band tables, the usual design, are not needed: the 32 cumulative tables already are the band-limited versions, one per count, at every sample rate.

Reads use cubic (Catmull-Rom) interpolation between table points (eq. \eqref{eq:cr}, whose error for the 32nd harmonic and for the fundamental is given there), with three guard points copied after the end so the four-point stencil never wraps.

Two changes would otherwise click:

- **A different table.** When n<sub>play</sub> changes (HARMONICS automated, BUILD, or the pitch carrying a harmonic across Nyquist during a glide), the voice crossfades linearly from the old table to the new over 5 ms (240 samples at 48 kHz; §M3.4). A change back to the table it is leaving reverses the fade; any other change waits for it to finish, so a harmonic stays above Nyquist for at most about 10 ms in a fast glide.
- **A new spectrum.** When new levels or phases arrive (§19), the voice never reads the old set again, because the builder may already be rewriting it. Instead it takes the step at its current phase and adds an offset that decays linearly to 0 over 5 ms (§M3.4).

In `FourierDspTests` both stay under the click threshold the other tests use (1.1 times the largest step of a steady note): the largest step while moving HARMONICS is 0.29 against 0.32, where switching tables outright steps 0.63; a new spectrum mid-note steps 0.29 against 0.32, where switching outright steps 1.47. The custom oscillator costs about 1.3 times the band-limited saw on its own, and 1.06 to 1.11 times in a 16-voice render (`RenderBenchmark --custom`, best of 7). Switching CUSTOM itself on or off takes effect at a cycle boundary and may step there, as a WAVEFORM change does.

### 2.9 Drawing a cycle: the DFT (v1.12.0)

DRAW turns a drawn cycle of 256 points x[i] into the 32 levels and phases above (`CycleAnalysis::analyse`). The discrete Fourier transform at harmonic k gives the cosine and sine parts, and from them the level and phase of each harmonic (eq. \eqref{eq:dft}). The mean (k = 0) is dropped, since a DC offset would only shift the wave; if any level exceeds 1, all are scaled down together so the shape is kept. A naive DFT of 32 × 256 terms is cheap on the message thread. What plays is the 32-harmonic resynthesis, so a drawn corner returns rounded and a drawn fall returns with Gibbs ripple beside it (the manual's Figure 13). A drawing made only of harmonics 1 … 32 returns its levels and phases within the bound of §M3.6, and a drawn square returns the SQUARE levels on the odd harmonics (`CycleAnalysisTests`).

### 2.10 Relatives and other domains

[amsynth](https://amsynth.github.io/) and [Pigments](https://www.arturia.com/products/software-instruments/pigments/overview) provide related software waveform families; Roland S-1 and [Waldorf Iridium](https://waldorfmusic.com/iridium-en/) provide hardware counterparts. Matching waveform names do not establish matching anti-aliasing implementations.

Outside music, direct digital synthesis uses phase accumulation for communications and test equipment; see [Analog Devices' DDS tutorial](https://www.analog.com/media/en/training-seminars/tutorials/MT-085.pdf).

**Repository reading:** [`src/dsp/Oscillator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Oscillator.h) (`PolyBlepOscillator`, NAIVE and the custom wave), [`src/dsp/Blep4.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Blep4.h) (the residuals), [`src/dsp/Wavetable.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Wavetable.h) (the series and its tables) and [`src/dsp/CycleAnalysis.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/CycleAnalysis.h) (the DFT).

## 3. The evolving Random source

Sample-and-hold keeps a value until the next update. NeonSynth places sixteen held random levels around a mostly repeating cycle. Repetition supports pitch; gradual replacement changes timbre.

```text
step = floor(16 × phase)
value = levels[step] + adjacentEdgeCorrections()
if replacementIsDue:
    levels[(step + 8) modulo 16] = nextRandomValue()
advancePhase()
```

Updates occur away from the playhead so recently used edge assumptions do not change. Sixteen steps per cycle become very short at high notes, where the local corrections lose effectiveness. Pitch modulation multiplies its phase step as it does the oscillator's (§2.1).

A pseudorandom generator is deterministic despite producing an irregular-looking sequence. A seed chooses its starting state. Xorshift uses integer shifts and exclusive-OR operations; NeonSynth uses seeded generators for controlled repeatability.

Random's SHAPE follows the lowest sounding Random voice, or a fixed example when none sounds. The display is not proof that every voice has the same current shape.

Pigments' Turing/random modulators and MicroFreak's random LFO shapes are conceptual relatives, not exact audio-rate equivalents. The exact evolving-wave algorithm has no established non-musical deployment in the sources reviewed; reproducible random stimulus generation is the broader connection, not an identity claim.

**Repository reading:** `RandomStepOscillator` in [`src/dsp/Oscillator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Oscillator.h).

## 4. CHOP and periodic amplitude modulation

*The mathematics of this chapter, in full: [Chapter M6](#m6-sidebands-and-memory-ring-modulation-fm-chop-and-character).*

Amplitude modulation multiplies a signal by a changing gain. CHOP places a mask inside each oscillator cycle.

For Comb C, Overtone o from 0 to 2, and the depths d<sub>k</sub> of the 16 steps, each from 0 to 15 (v1.13.0):

```text
k = floor(16 C phase) modulo 16
mask = 1 − o d[k] / 15
output = input × mask
```

A step at depth 15 is unchanged at 0%, muted at 100%, and inverted at 200%; a step at depth 0 is left alone; between them a step is cut by its share d<sub>k</sub>/15 of Overtone, so at Overtone 100% a step at depth 5 plays at two thirds of its level (the mask is eq. \eqref{eq:chopdepth}). Up to v1.12.0 a step was either on or off; depths 0 and 15 are computed exactly as the old off and on steps were, bit for bit. Comb repeats the pattern; it is not a delay-line comb filter.

The 16 depths are four bits each, so the whole pattern fits one 64-bit word, which the editor writes and the audio thread reads as a single lock-free atomic (`ChopSettings::depthOf`, `ChopSettings::withDepth`); a voice takes the new word at its next cycle boundary, like Comb. A session stores the depths as a `depths` attribute of `<Chop>` only when some step is neither 0 nor 15; the `pattern` attribute is always written as well, with each step on at depth 8 or more (`ChopSettings::toPattern`), which is what an older version plays. In the SHAPE strip a click still turns a step on or off, and a drag draws the depths, shading each step up to its depth. `tests/ChopTests.cpp` checks that a ramp of depths 0 to 15 at Overtone 100% gives step levels 1 − k/15 (within 3% band-limited, exactly with NAIVE) and that depths 0 and 15 render bit for bit as the on/off pattern they stand for; `tests/SessionStateTests.cpp` that an on/off pattern is saved without `depths`, a ramp with them, that both load back exactly, and that a damaged depths list falls back to the on/off pattern.

Convolution adds shifted and scaled copies of another sequence. Multiplication in time corresponds to convolution in frequency, explaining why a repeating mask redistributes harmonics instead of only lowering level: it adds sidebands at multiples of the mask's repeat rate and never an inharmonic one (§M6.4). For a cut of one step in 16 the mask is a pulse train, and Table M3.1 in §M3.1 gives its coefficients and so the strength of every sideband.

Each edge of the mask makes a jump in the output, and NeonSynth corrects it with the same BLEP residual as an oscillator edge (§2.4). To prevent ultrasonic aliasing when segments become narrower than the 4-point correction kernel, CHOP fades its effective modulation depth out as the segments shorten: full depth down to a segment of 4 samples, none at 2 (the fade of eq. \eqref{eq:chopdepth}). With NAIVE (§2.6) there is no fade and no residual: the mask changes from one sample to the next. The depths, the pattern and Comb wait for a cycle boundary; Overtone glides over 10 ms. Under FM (Chapter 9) the steps are counted on the phase the wave is read at, and the residuals see that read point's speed, so the cuts move with the modulated wave.

[Roland S-1 OSC CHOP](https://static.roland.com/manuals/s-1_manual_v102/eng/87294783.html) is the direct hardware inspiration, although its high-frequency policy differs. NeonSynth itself is the software implementation established here; no second exact counterpart is asserted. Timed amplitude/polarity modulation has communications relatives, but those do not implement the musical control scheme merely because the algebra resembles it.

**Repository reading:** `Chop` and `ChopSettings` in [`src/dsp/Chop.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Chop.h) (moved from `Oscillator.h` in v1.11.1; `setHardEdges` is NAIVE's, v1.12.0; the depths and `depthScale` are v1.13.0's), the `<Chop>` attributes in [`src/state/SessionState.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SessionState.cpp), the drawing in [`src/gui/ShapeView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/ShapeView.cpp), and the oscillator edge-value helpers in [`src/dsp/Oscillator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Oscillator.h).

## 5. Noise and equal-power mixing

White noise has constant power spectral density; a digital generator approximates this within its bandwidth. Unlike a periodic oscillator, it does not concentrate energy into stable harmonic lines.

NeonSynth mixes waveform x and noise η using:

$$
y = \cos\!\left(\frac{\pi a}{2}\right) x + \sin\!\left(\frac{\pi a}{2}\right) \eta
$$

An equal-power crossfade uses gains whose squares sum to one. For uncorrelated zero-mean inputs of equal variance, expected output power stays constant. Correlation describes how strongly signals vary together; variance measures their spread around the mean.

These assumptions matter. Different waveforms have different RMS levels and perceived loudness, so equal-power does not guarantee equally loud results for every source.

Noise follows CHOP. Muting a source segment therefore does not mute noise added afterward. Fold processes the resulting combination.

Pigments, amsynth, S-1, and Quantum offer noise-related generation. Outside synthesis, noise is used as an interference model or test stimulus, including [radar pulse-compression experiments](https://www.mathworks.com/help/signal/ug/radar-pulse-compression.html).

**Repository reading:** [`src/dsp/Sculpt.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Sculpt.h).

## 6. Wavefolding and oversampling

*The mathematics of this chapter, in full: [Chapter M3](#m3-fourier-series-folding-and-wavetables).*

### 6.1 The nonlinear function

Waveshaping maps input amplitude through a function. Wavefolding bends large excursions back instead of flattening them; see the [Stanford wavefolder explanation](https://ccrma.stanford.edu/~jatin/ComplexNonlinearities/Wavefolder.html).

NeonSynth folds with a sine, blended with the dry signal by Mix (eq. \eqref{eq:folder}). Drive 1 is not transparent; Mix zero is the neutral setting. The sine's cubic and higher powers generate harmonics, ideally odd ones for a symmetric input, but newly generated components can exceed Nyquist (§M3.7).

### 6.2 Oversampling

Oversampling processes at a higher rate than the output, leaving more room for generated frequencies before conversion back. Interpolation creates the high-rate signal; low-pass filtering before decimation removes content that would alias on return.

```text
2× interpolation → folder → low-pass/decimation
                 → DC blocker → aligned dry/wet mix
```

A half-band FIR is useful for factor-two conversion and can contain many zero coefficients. NeonSynth uses this efficiency. Two-times oversampling reduces aliasing; it does not guarantee removal at arbitrary Drive.

### 6.3 Timing and DC

Latency is processing delay. Mixing delayed and undelayed paths can create frequency-dependent interference, so alignment matters.

A fractional delay approximates a non-integer sample shift. NeonSynth uses an integer delay plus a first-order all-pass. An all-pass preserves magnitude but changes phase; its group delay describes the frequency-dependent timing effect. This is approximate alignment, not a perfect broadband half-sample shift.

DC offset is a nonzero average. A DC blocker removes it with a low-cutoff high-pass, a zero at z = 1 and a pole just inside it (eq. \eqref{eq:dcblock}).

### 6.4 Complexity and comparisons

The sine equation is simple; the filters, history buffers, bypass transitions, alignment, and smoothing create most of the code complexity. Pigments and [MicroFreak](https://dl.arturia.net/products/microfreak/manual/microfreak_Manual_5_0_1_EN.pdf) offer related folding, not necessarily the same transfer curve.

Outside synthesis, [oversampling/interpolation](https://www.analog.com/media/en/training-seminars/tutorials/MT-017.pdf) has broad conversion-system uses. No common non-musical use of this exact musical folder chain is established here.

**Repository reading:** [`src/dsp/Sculpt.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Sculpt.h).

## 7. Sample playback and resampling

*The mathematics of this chapter, in full: [Chapter M4](#m4-sample-resampling-and-interpolation).*

### 7.1 Pitch as read rate

Resampling reconstructs a signal at new time positions. A sample player changes pitch by changing its progress through a recording, by the rate of eq. \eqref{eq:rate}: each sample the position advances by the note's interval from ROOT, as a frequency ratio, times the ratio of the file's rate to the host's. ROOT identifies the key for original-rate playback. It does not analyze pitch. Ordinary rate-based playback changes duration and pitch together.

Pitch modulation (Chapter 11) multiplies the read rate per sample, positionNext = position + rate × r[n], which bends duration together with pitch, as a tape speed change would.

### 7.2 Interpolation

Interpolation estimates between stored values. Catmull–Rom [Catmull–Rom 1974] uses four neighbors to construct a cubic that passes through the central samples; it is smooth and efficient, but can overshoot and is not ideal reconstruction. [Niemitalo 2001] compares this and other polynomial interpolators for audio.

The cubic's four coefficients are given in eq. \eqref{eq:horner}. Horner form evaluates it with nested multiplication:

```text
value = ((c3 × fraction + c2) × fraction + c1) × fraction + c0
```

Padding makes nearby reads safe at buffer boundaries. Interpolation alone is not sufficient anti-aliasing for arbitrary upward transposition.

> **Theory & Intuition — Why Exact Fractional Delay Is Impossible in Real Time**
>
> Discrete audio exists only at integer sample indices $n$, so a fractional sample such as $x[0.5]$ is not stored. Exact **sinc reconstruction** of a fractional offset needs a sum over the whole infinite signal ($n = -\infty$ to $\infty$), which cannot be done in real time. At the other extreme, **zeroth-order (nearest-neighbour)** lookup makes abrupt jumps and audible **zipper noise** whenever a delay moves. Four-point, third-order **Catmull–Rom (Hermite)** interpolation is the practical middle: it is cheap, it is smooth when the delay moves, and it has no feedback of its own, at the price of some treble loss toward Nyquist. NeonSynth uses it in its sample reader, grain reader, comb, chorus, echo and reverb.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 7.3 Prefiltered levels

Decimation reduces sample rate after filtering frequencies that would alias. NeonSynth stores original-, half-, and quarter-rate sample versions, selecting one at note-on so that the read increment stays at or below the bound of §M4.3. Since v1.9.0, pitch modulation can move a sounding note to another version, with a crossfade and one semitone of hysteresis (§11.6).

The sinc function underlies ideal band-limited reconstruction. A windowed-sinc FIR truncates and tapers that infinite ideal response. NeonSynth prepares its reduced versions with a Blackman-windowed filter (eq. \eqref{eq:blackman}). A Blackman window is a cosine-sum taper that trades a wider central response for lower sidelobes.

Only three levels exist, so this is a bounded compromise, not an unlimited resampler; the limit of the three-tier table is stated in §M4.3.

### 7.4 Preparation and persistence

Peak normalization scales a whole signal to a target maximum. Quantization rounds amplitudes to discrete levels; bit depth determines how many.

Import averages channels to mono, retains at most 60 seconds, normalizes to a −1 dBFS peak, and rounds to a 24-bit grid. It does not overwrite the file. Opposing stereo channels may cancel. Later stereo spread comes from voice pan, not preserved sample imaging.

### 7.5 Loops

| Mode | Behavior |
|---|---|
| One-shot | Forward playback without looping |
| Loop | Repeats while the voice sounds, including Release |
| Loop until release | Exits looping after release and continues forward |

All use ADSR. A short Release may hide the file's end. Crossfades smooth joins but correlated material may swell or cancel. The wrap skips the already-crossfaded head region, affecting the effective repeat interval.

ROOT, Start, loop markers, and crossfade are captured at note-on. Retrigger after editing them.

Pigments and [FluidSynth](https://github.com/FluidSynth/fluidsynth) provide software sampling; Iridium and Quantum provide hardware sampling. Resampling is also a general communications and multirate-processing technique.

**Repository reading:** [`src/state/SampleData.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SampleData.h), [`src/state/SampleLoader.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SampleLoader.h), [`src/dsp/SampleReader.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/SampleReader.h), [`src/state/SampleSlot.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SampleSlot.h).

## 8. Granular synthesis

*The mathematics of this chapter, in full: [Chapter M5](#m5-granular-synthesis).*

A grain is a short excerpt multiplied by an amplitude window ([Roads 2001] is the standard account of such "microsound"). Granular synthesis overlaps grains so source selection can evolve separately from playback inside each fragment. Each grain is a window of the sample read from its own start at its own rate, and the cloud is their sum (eq. \eqref{eq:grain}).

A window is a finite weighting shape that softens boundaries. Hann is a raised cosine. NeonSynth instead uses a Hann-like polynomial (eq. \eqref{eq:window}), which has zero value and slope at the endpoints and is cheap to evaluate, but is not exactly Hann.

| Control (ID) | Range, default | Meaning |
|---|---|---|
| POS (`grPos`) | 0–1 of the sample, 0.5 | Base source selection |
| SCAN (`grScan`) | −2 to +2 × the file's own speed, 0 | Movement of that selection, wrapping at the file's ends |
| SIZE (`grSize`) | 5–500 ms, 80 | Output duration per grain |
| DENS (`grDensity`) | 1–200 per second, 30 | Starts per second |
| SPRAY (`grSpray`) | 0–1, 0.1 | Random selection displacement, ± SPRAY × half the file |
| JITTER (`grJitter`) | 0–100 cents, 0 | Random rate variation |
| SIZE SPREAD (`grSizeSpread`, v1.16.5) | 0–100%, 0 | Each grain's length within SIZE × (1 ± spread) (§8.1) |
| PAN SPREAD (`grPanSpread`, v1.16.5) | 0–100%, 0 | Each grain's place around the voice's pan; above 0 the cloud renders in stereo (§8.1) |
| FREEZE (`grFreeze`, v1.16.5) | switch, off | Holds the scan offset; POS still moves the head |
| SCAN SYNC (`grScanSync`, v1.16.5) | switch, off | SCAN's size picks a division to cross the sample in, its sign the direction (§M5.6) |

The first six are in the SOURCE panel's knob row; the four of v1.16.5 are on the GRAIN page (the fourth tab, Ctrl+4, Chapter 18), which the page does not repeat. All ten act at grain generation, before the voice's ring, envelope and filter (PAN SPREAD's grains are placed there, in place of the voice's pan): POS, SCAN, FREEZE and SCAN SYNC move the head each grain starts from; SPRAY, JITTER, SIZE SPREAD and PAN SPREAD are drawn per grain as it starts; SIZE and DENS set lengths and onsets and the overlap gain.

A cent is one hundredth of a semitone. Frozen Scan (SCAN 0, or FREEZE) does not freeze individual grain audio, and negative Scan moves the selection backward, not playback within each grain (§M5.3).

Expected overlap is approximately density times duration, and the engine scales the level down as the overlap grows (eq. \eqref{eq:gscale}); the scaling assumes roughly uncorrelated grains, and correlated grains behave differently. A cap on simultaneous grains bounds resources, and a full pool skips starts rather than truncates existing grains; onset intervals are jittered around the nominal period (§M5.2).

Fixed-point arithmetic places integer and fractional portions in one integer representation; NeonSynth uses it for inexpensive, drift-free stepping of the read positions (§M5.3). SIMD performs one operation on several values at once; scalar, SSE2, and AVX2 loops cover different CPUs and block tails. Fused multiply-add rounds a·b+c once instead of twice, so it is switched off to keep the paths aligned.

Pitch modulation (Chapter 11) reaches the cloud in two ways. A grain that starts takes the note's rate times the current pitch ratio, read from the version that suits that rate. Grains already sounding follow too: their step is rescaled once per render chunk, so every SIMD lane still adds the same integer (eq. \eqref{eq:grainstep}, §11.6).

Two fixes in v1.12.0 make the cloud follow its own rules more closely:

- **The copy follows Jitter.** Each grain reads the band-limited copy of the sample that suits its rate (Chapter 7). Up to v1.11.1 the copy was chosen for the note's rate alone, and Jitter was applied afterwards, so a grain jittered up could read the full-rate copy too fast and alias. The copy is now chosen for the grain's rate including its jitter; a grain whose jitter does not move it to another copy is computed exactly as before, so most renders are unchanged. The bound and the measured highest step are in §M5.2 (`GranularTests`).
- **Size and Density glide.** The overlap gain was worked out from the knobs once per block, so turning Size or Density, or automating them, stepped the level at block edges. Both now glide linearly over 20 ms, with the onsets, the grain lengths and the gain following the glide sample by sample; with nothing moving, the old arithmetic runs unchanged. The glide and the measured level through a density jump are in §M5.2 (eq. \eqref{eq:gglide}).

> **Theory & Intuition — Windowing: Main Lobe Width vs. Sidelobe Height**
>
> Truncating a signal abruptly with a rectangular window creates spectral **sidelobes**, so energy from one frequency bleeds into neighbouring bins. Tapering the edges with a smooth window, such as Hann, Hamming, Blackman, or NeonSynth's grain window, the polynomial bell $[4u(1 - u)]^2$ (within 0.065 of Hann's $\sin^2(\pi u)$, with zero slope at both ends), suppresses the leakage, but always trades away frequency precision by widening the **main lobe**.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 8.1 Spreads, the constant-power laws and the stereo cloud (v1.16.5)

Version 1.16.5 gives each grain two more random properties, drawn when the grain starts: its length and its place between the speakers. With both knobs at 0 the generator is not called and the cloud is v1.16.2's.

**Size.** SIZE SPREAD draws each grain's length within Size × (1 ± spread), as far as the cloud's limits (5 ms to 500 ms) allow (eq. \eqref{eq:sizespread}).

**Pan.** A pan law maps a position to two gains, and the laws differ in what happens to the power as a source moves: the linear law lets it fall 3 dB at the centre, the constant-power laws keep it level, and NeonSynth's (§16.1) is constant-power scaled so that a centred voice has gain 1 in each channel (eq. \eqref{eq:panlaws}). Each grain takes a place around the voice's own, spread by PAN SPREAD and clamped to the field, so a voice near an edge puts a share of its grains exactly at the edge. If the grains are uncorrelated their powers add, and the spread moves power between the channels and not out of the sum (eq. \eqref{eq:cloudpower}); grains that overlap in time and read the same part of the sample are correlated, so the identity is approximate, and the tests hold the cloud's level within bounds (`GranularTests`, `GrainMovementTests`).

**Mid and side.** The voice after the cloud is mono, so v1.16.5 keeps that path unchanged for the mid and sends the side through a copy of the gain and the filter with a state of its own (`StereoCloud`); the voice then adds and subtracts them for the two channels. Because the filter's drive and saturation are nonlinear, this is a close approximation to filtering the two channels one by one, and the choice keeps the mid exactly the mono cloud's path. What the voice adds that is not the cloud goes to the mid only, so it stays in the centre. The path runs only while PAN SPREAD is above 0 and the cloud sounds; when the cloud ends, the routing returns to the voice's pan over 20 ms (eq. \eqref{eq:panreturn}), so the new note is placed by its pan again and the side's ring fades out without a step. The decomposition and the return are in §M5.5.

**Cost.** Measured with `RenderBenchmark --granular`, 16 voices at 32 grains each took 4.62% of a core with PAN SPREAD at 0 and 5.16% at 100%, an increase of 12%, against 100% for a second complete cloud. That fits the structure of the cost (§8, and the table in DEVELOPMENT.md): the grain loop is bound by its reads, and a grain is read once and added to two accumulators; what is added is a second accumulation and the side channel's gain and filter.

**FREEZE and SCAN SYNC.** FREEZE stops the head's scan offset. It does not touch the position POS adds to the offset, so the head still moves when POS does, and when FREEZE is released the offset carries on from where it stopped. With SCAN SYNC on, SCAN's size picks one of nine divisions (the LFO's, Chapter 11), so the head crosses the sample in a fixed number of beats at the host's or the sequencer's tempo (§M5.6, eq. \eqref{eq:scansync}).

Pigments, Iridium, and Quantum offer granular relatives. Outside synthesis, windowing also supports radar sidelobe suppression, but windowed measurement is not granular synthesis.

**Repository reading:** [`src/dsp/GrainCloud.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/GrainCloud.h), [`src/dsp/GrainMovement.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/GrainMovement.h) (`panGains`, `syncDivision`), [`src/dsp/StereoCloud.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/StereoCloud.h), [`src/gui/GrainPage.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/GrainPage.cpp) and [`src/gui/GrainView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/GrainView.cpp) (the page), [`tests/GranularTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/GranularTests.cpp) and [`tests/GrainMovementTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/GrainMovementTests.cpp).

## 9. Ring modulation and FM

*The mathematics of this chapter, in full: [Chapter M6](#m6-sidebands-and-memory-ring-modulation-fm-chop-and-character).*

Version 1.13.0 gives every voice a second oscillator that is never heard on its own: a sine, the carrier c[n], which either multiplies the voice's signal (ring modulation, MIX) or moves the phase at which the oscillator reads its wave (FM, INDEX). The two are the two classic ways of making sidebands. Both act inside the voice, after the sources and FOLD and before the amplitude envelope (§1.1), so each note gets its own carrier at its own pitch, and the envelope, the drive and the filter shape the result.

### 9.1 The carrier: a rotating phasor

With TRACK on (the default) the carrier follows the note: its frequency is RATIO times the note's pitch, and since that pitch includes the shared ratio of Chapter 11, the carrier glides, bends and vibrates with the note. With TRACK off it runs at a fixed HZ, the same for every note (§M6.1).

RATIO runs from 0.5 to 8, with 2 at the knob's centre (sub-octave to an octave up on the first half, where the bell and classic FM ratios are); HZ runs from 1 Hz to 5 kHz on a logarithmic knob. The step is capped at 0.49 cycles per sample, as the oscillators' is (§2.1).

The carrier is generated as a unit vector that is rotated by the step angle each sample, and its sine part is the output (eq. \eqref{eq:phasor}). That is four multiplications and two additions in double precision per sample, against one `sin` call; the price is that rounding slowly changes the vector's length, the carrier's level. Once per block the length is pulled back towards 1 by one Newton step (eq. \eqref{eq:newton}), which turns an error of order e into one of order e². The level stays within the bounds of §M6.1 (`tests/RingFmTests.cpp`).

When the pitch moves, the step angle changes every sample, and a small change turns the rotation itself by a short Taylor series while a larger one, such as a new block or a bend arriving, sets the cosine and sine afresh (§M6.1). The carrier's phase runs on from note to note (the carrier is not restarted by a note-on); `prepare` and the host's reset put it back to phase 0 so that an offline render repeats exactly.

### 9.2 Ring modulation

**Model.** Ring modulation multiplies the signal by the carrier. MIX blends the product with the dry signal (eq. \eqref{eq:ring}, with the ring's MIX written M<sub>r</sub>), and the product-to-sum identity of eq. \eqref{eq:p2s} turns the product into sidebands: each partial is replaced by two, at f + f<sub>car</sub> and |f − f<sub>car</sub>|, each with half its amplitude; at MIX 100% the original partial is gone. This is amplitude modulation without the carrier term: an AM modulator keeps the partial and adds the sidebands, a ring modulator keeps only the sidebands (§M6.2). A product at exactly 0 Hz is a DC offset, and nothing after the ring removes DC except the filter in high-pass mode.

**Harmonic or not.** With a tracking carrier at R f<sub>0</sub> the products are (k ± R) f<sub>0</sub> (§M6.2). With R a whole number every product is again a harmonic of f<sub>0</sub>: the tone changes but the pitch stays. With R off a whole number the products fall between the harmonics, and the sound clangs like a bell or a struck plate. With TRACK off the carrier stays put while the notes move, so the products' spacing changes from note to note: the classic ring-modulator sound that does not follow the keyboard.

**Aliasing.** The ring comes after the band-limiting of Chapter 2, so nothing removes what it creates above Nyquist: the upper products of the oscillator's top harmonics reach well beyond F<sub>s</sub>/2 and fold back (§M6.2, eq. \eqref{eq:fold}). For the Oscillator source the SPECTRUM marks these folded products in red, at the level their harmonic and MIX give them, and with the ring or FM on it draws the carrier's frequency as a dashed line (`SpectrumView::aliasMarks`, `paintCarrier`). A low RATIO, a filter after the ring, or a low note keep the folded products few.

**Where it sits.** The ring follows FOLD on Oscillator and Random, and comes after the Sample and Granular sources too, so it works on all four sources; MIX glides linearly over 10 ms, so turning it never clicks. `RingFmCarrier::ring` spends one multiplication on x by computing the second form of eq. \eqref{eq:ring}.

### 9.3 FM as phase modulation

**Model.** Frequency modulation of audio [Chowning 1973] and phase modulation by the same sine differ only in how the depth is counted. Modulating the phase directly gives sidebands at f<sub>0</sub> ± n f<sub>m</sub> with the Bessel functions J<sub>n</sub>(I) as amplitudes (the Jacobi–Anger expansion, eq. \eqref{eq:jacobi}), and the FM index β = Δf / f<sub>m</sub> of that section is I itself: for a sine modulator the two descriptions are the same sound. Phase modulation is what Yamaha's FM synthesizers implement, and its depth does not depend on the modulator's frequency.

NeonSynth's INDEX (0 to 10) is I, the peak phase deviation in radians. The oscillator keeps its phase t advancing at the note's pitch and reads its wave at an offset (eq. \eqref{eq:pmread}). A sine read this way is the formula above with f<sub>m</sub> = f<sub>car</sub>, and a wave with harmonics is read at the same offset in cycles, so harmonic k is phase-modulated with index k I (§M6.3). FM applies to Oscillator and Random, CUSTOM included; Sample and Granular ignore INDEX (its knob dims, with a hint saying why), but the ring still applies to them.

What the ear gets: at a low INDEX a little brightness; near INDEX 2.4 the component at f<sub>0</sub> almost vanishes while the first sidebands dominate (at a RATIO such as 1.41, where no reflected sideband lands on it); at INDEX 5 the energy spreads over about six sidebands each side (the Bessel values and Carson's rule are in §M6.3). That whole-number ratios sound harmonic and the others metallic is the reflection of the lower sidebands through 0 Hz, also in §M6.3.

**Band-limiting a moving read point.** A band-limited oscillator smooths an edge according to how far the wave moves between samples (§2.4). Under FM the read point no longer moves by Δt per sample but by Δt plus the change in the offset, which can be larger, smaller or negative (the read point runs backwards whenever the offset falls faster than the phase rises). The residuals, CHOP's edges and Random's steps are therefore given the effective step of eq. \eqref{eq:pmstep} (`PhaseModulation::effectiveStep`), so an edge passed quickly gets a wide correction and one passed slowly a narrow one; the floor keeps 1/Δt<sub>eff</sub> finite when the read point stands still. CUSTOM (§2.8) instead chooses its table for the fastest the read point can move (`phaseOffsetSlope`, the same equation), so the instantaneous frequency of every harmonic it plays stays below Nyquist, at any INDEX; the cost, a darker wave at high INDEX and high carrier frequencies, and the measured folding at the top of the keyboard are in §M6.3. The phase itself still advances at the note's pitch, so the cycle-boundary switches of WAVEFORM, NAIVE, CUSTOM and CHOP's pattern happen where they did.

**Smoothing and the default path.** INDEX glides linearly over 10 ms. It has no envelope of its own (v1.15.0 still), so an FM tone keeps its brightness for the whole note; the filter envelope is the way to make it fall, or → PITCH, whose self-FM follows the voice's level (§13.3). When FM starts again after resting, the oscillators forget the last offset (`resetPhaseModulation`), since INDEX glides up from 0. With MIX and INDEX both at 0 and not gliding, the carrier is not run at all and the voice takes v1.12.0's code path, operation for operation (`RingFmCarrier::isActive`), so every older session and preset renders as before.

```text
once per block:  active = MIX or INDEX on or gliding;  if active: renormalise, set the step
each sample, if active:
    c      = carrier.next (pitch ratio)                 // TRACK on: follows glide, bend, LFO
    if INDEX on and source is Oscillator or Random:
        offset = I · c / 2π;  maxSlope = I · step_car
        x = oscillator read at frac(t + offset), Δt_eff for the edges, table for Δt + maxSlope
    else
        x = source as in v1.12
    if MIX on:  x = x · (1 + M_r (c − 1))
then: amp envelope → drive → filter → pan, as before
```

> **Theory & Intuition — Critical Bandwidth: Beating, Roughness, and Sidebands**
>
> Why does slow modulation sound like a rhythmic pulse while fast modulation changes timbre? When two frequency components sit within the ear's **critical bandwidth** (about 100 Hz at low frequencies, and roughly 15–20% of the band's centre frequency above about 500 Hz), the auditory system cannot separate them into distinct pitches. While their difference is small (up to about 15 Hz) it hears a single tone whose loudness pulses at the difference frequency: **beating**. As the separation grows, the beating becomes too fast to follow and is heard as **roughness**, neither clean beating nor separate tones; roughness is strongest at about a quarter of the critical bandwidth. Once a carrier pushes the sidebands ($f + f_{\text{car}}$, $|f - f_{\text{car}}|$) beyond the critical bandwidth, the ear resolves them as independent spectral components, and rhythm turns into metallic or harmonic timbre.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 9.4 Verified behavior

- **`tests/RingFmTests.cpp`:** ring at RATIO 2 and MIX 100% on a sine gives f<sub>0</sub> and 3f<sub>0</sub> at the levels of §M6.2; at MIX 50% the output is within 6 × 10<sup>−8</sup> of 0.5x + 0.5xc, with 3f<sub>0</sub> at −12.04 dB. FM sidebands match |J<sub>n</sub>(INDEX)| at INDEX 1, 2.4 and 5 (5, 8 and 15 sidebands; §M6.3), on the sine and on CUSTOM with one harmonic; Random and the saw at INDEX 10 stay finite and within ±2. The carrier's level stays within the bounds of §M6.1 over a minute; with TRACK on and RATIO 1.41 at 440 Hz it makes 37 223 cycles in a minute against 37 224 expected; with TRACK off it runs at HZ. A3 bent up an octave at RATIO 1 with TRACK on rings at 880.00 Hz, so the carrier follows the bend. Through the processor, on each of the four sources, MIX 0 and INDEX 0 with RATIO, HZ and TRACK moved render bit for bit as the defaults; turning MIX or INDEX while a note sounds makes no step larger than the steady tone's own.
- **`tests/RealtimeSafetyTests.cpp`:** no allocation in `processBlock` with the ring and FM on. **`tests/compare_versions.py`:** sessions that never touch the new controls render bit for bit as in v1.12.0; since v1.13.0 it compares the factory bank as well, preset by preset.

`RenderBenchmark` (48 kHz, 512-sample blocks, 16 sawtooth notes held, one run on a shared build machine, share of one core): saw 16, 1.08%; ring 16 (MIX 100%, RATIO 1.41), 1.29%; fm 16 (INDEX 3, RATIO 1), 1.48%; against sculpt 16 (CHOP, Noise and Fold on), 3.42%. The carrier costs a few tenths of a percent for 16 voices, FM a little more than the ring because the oscillator's read point and effective step are worked out every sample.

Ring modulators began as the diode rings of analog telephony and became a standard module of analog and modular synthesizers; FM synthesis was described by John Chowning and made commercial by Yamaha, whose instruments compute it as phase modulation. Pigments, the S-1 and MicroFreak offer ring-modulation and FM relatives, not necessarily these carriers or this band-limiting. Outside music a ring modulator is a balanced mixer, the double-sideband suppressed-carrier modulation of radio, and phase modulation carries data in communications systems; the Bessel sidebands are the same in both worlds.

**Repository reading:** [`src/dsp/RingFm.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/RingFm.h) (`RingFmCarrier`, `RingFmSettings`), [`src/dsp/Oscillator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Oscillator.h) (`PhaseModulation`, the modulated reads of `PolyBlepOscillator` and `RandomStepOscillator`), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`nextRingFmSourceSample`), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`beginRingFmBlock`), [`src/gui/SpectrumView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SpectrumView.cpp) (`aliasMarks`, `paintCarrier`), [`tests/RingFmTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/RingFmTests.cpp).

## 10. Envelopes, velocity, and continuity

ADSR generates Attack, Decay, Sustain, and Release trajectories. Attack, Decay, and Release are times; Sustain is a level.

NeonSynth uses linear segments:

$$
\begin{gathered}
\mathrm{attackStep} = \frac{1}{\mathrm{attackSeconds} \times F_s},\quad \mathrm{decayStep} = \frac{1 - \mathrm{sustain}}{\mathrm{decaySeconds} \times F_s}, \\
\mathrm{releaseStep} = \frac{\mathrm{levelAtNoteOff}}{\mathrm{releaseSeconds} \times F_s}
\end{gathered}
$$

Release begins from the actual level at note-off. Retriggering attacks from the current level rather than resetting to zero; with a fixed attack slope this means the remaining rise can be shorter than a fresh attack.

Smoothing spreads a control change over time. Slew limiting bounds its rate, reducing clicks and zipper noise caused by discrete changes. Sustain slews; ordinary refreshes preserve an ongoing release slope. Editing Release recalculates a remaining fade from the current level.

Since v1.8.0, NeonSynth uses two independent `VoiceEnvelope` instances per voice:

1. **Amplitude envelope:** Multiplies source amplitude with velocity level (`nextSourceSample (…) * levelNow * lastEnvelope`, where `level` is velocity times the voice gain and `lastEnvelope` the amp envelope's value) and governs voice lifetime.
2. **Filter envelope:** Gated simultaneously with the amplitude envelope to modulate filter cutoff frequency, with defaults of 10 ms Attack, 300 ms Decay, 0.5 Sustain, and 300 ms Release. The filter envelope never ends the voice.

Since v1.15.0 each voice has a third envelope, the pitch envelope, on the ENVELOPE panel's PITCH tab. It has no attack or sustain: each note starts AMOUNT semitones from its pitch and falls back exponentially, 60 dB in DECAY. Because it moves pitch rather than level it joins the pitch ratio that the glide and the LFO already use, and it is described with them in §11.9. It never ends the voice either.

Voice stealing reassigns an already sounding voice, potentially changing phase, source, level, pan, and state. NeonSynth combines continuity strategies rather than relying on one universal fade. These reduce artifacts but should not be treated as a proof that every arbitrary transition is perfect.

Envelopes appear in amsynth, Pigments, S-1, and MicroFreak. Outside music, the relatives are state machines, ramps, and controlled trajectories. An envelope detector is different: it measures an existing signal instead of generating a control shape.

**Repository reading:** [`src/dsp/VoiceEnvelope.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/VoiceEnvelope.h), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (the per-sample loop), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`startNote`, `stopNote`).

## 11. Modulation: the LFO, pitch bend and the mod wheel

*The mathematics of this chapter, in full: [Chapter M7](#m7-modulation-the-lfo-pitch-bend-and-vibrato) and [Chapter M13](#m13-glide-the-internal-clock-and-bar-length).*

### 11.1 A control signal, not a sound

Modulation means varying one parameter with another signal over time. A low-frequency oscillator, or LFO, is a periodic signal too slow to be heard as a pitch; it is used as a control signal, scaled into the units of whatever it moves. NeonSynth has one LFO for the whole instrument. Every voice reads the same values, so the notes of a chord move together, and a note that starts later joins the wave wherever it is.

The LFO is a phase accumulator (§2.1) running at 0.02 to 20 Hz. Its phase, from 0 to 1, becomes a bipolar value from −1 to +1 in one of five shapes: sine, triangle, square, a rising saw, and random (eq. \eqref{eq:shapes}). Random is sample-and-hold: one value is taken per cycle and held. Its source is a pseudorandom generator with a fixed seed, reseeded by `reset()`, so an offline render from a reset repeats exactly.

With SYNC on, a note length of b beats replaces the rate: 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8, 1/16, 1/8T, and 1/16T are 16, 8, 4, 2, 1, 1/2, 1/4, 1/3, and 1/6 beats. While a host transport plays, the phase comes from the song position at the first sample of each block (eq. \eqref{eq:lfophase}), so the LFO lands on the beat after a jump or a loop. With the transport stopped, and in the Standalone, it free-runs at the host's tempo, or else at the sequencer's TEMPO.

**Bars under a time signature (v1.11.0).** Song position is counted in beats, which here are always quarter notes. A bar is 4n/d of them in a signature n/d (eq. \eqref{eq:bar}): in 4/4 the three bar divisions keep their old lengths of 16, 8, and 4 beats; in 3/4 a bar is 3 beats, in 6/8 also 3, and in 7/8 it is 3.5. The note-length divisions (1/2 to 1/16T) are durations, not fractions of a bar, so they stay in beats whatever the signature. Without a host, or with a signature outside 1/16 to 64 beats per bar (a host bug), the LFO counts 4/4. After a change of signature earlier in the song the bars are offset from the grid that the phase formula assumes, and the LFO then counts its bar divisions from the host's last bar line (eq. \eqref{eq:barpos}).

VST3 reports where the current bar began but not how many bars came before, so the whole-bar count is an estimate (§M13.3); a 1-bar cycle is always right, since it only needs the bar line.

### 11.2 Pitch is exponential

Equal musical intervals are equal frequency ratios. NeonSynth therefore adds every pitch modulation in semitones (bend, vibrato and the LFO's PITCH depth) and converts the sum once to the shared pitch ratio r[n] (eq. \eqref{eq:ratio}): twelve semitones up doubles the frequency, twelve down halves it. Equal deviations up and down are symmetrical in pitch, not in hertz. The LFO's PITCH depth runs from −12 to +12 semitones; a negative depth turns the shape upside down.

Pitch bend arrives as a 14-bit value from 0 to 16383, centred at 8192, normalised so that both ends reach exactly ±1 and the centre is exactly 0 (eq. \eqref{eq:bend}). The bend range runs from 0 to 24 semitones each way (default 2).

Vibrato is periodic pitch modulation. The mod wheel, from 0 to 1 (controller 1 alone as a 7-bit value, or with controller 33 as its fine part, 14 bits), scales a fixed 5.5 Hz sine whose depth at the wheel's top is the VIBRATO setting (0 to 100 cents, default 30). The vibrato's phase runs freely whether the wheel is up or not, and separately from the LFO, so both can be used together.

Because an oscillator's phase accumulates its frequency, pitch modulation is frequency modulation: a vibrato spreads energy into sidebands spaced 5.5 Hz apart, finer than the Spectrum display's bins (Chapter 18; the index and bandwidth are worked out in §M7.2).

### 11.3 Cutoff in octaves

Cutoff modulation is exponential too. The LFO's CUTOFF depth, from −5 to +5 octaves, joins the octave sum of §12.5 (eq. \eqref{eq:modcutoff}). A depth of +2 octaves swings an 800 Hz cutoff between 200 Hz and 3.2 kHz. The filter must be on to hear it.

### 11.4 Tremolo: amplitude modulation that only dips

Tremolo is periodic amplitude modulation. With AMP depth A from 0 to 1 the gain dips from 1 at the LFO's top to 1 − A at its bottom (the second formula of eq. \eqref{eq:modcutoff}). The gain never exceeds unity, so turning AMP up cannot raise peaks into the soft clipper (§16.3). The price is level: full depth averages about −6 dB for a sine LFO. A tremolo is amplitude modulation, a carrier plus sidebands, and multiplication in time is convolution in frequency (Chapter 4); the sideband levels are in §M7.2.

The tremolo multiplies the sum of all voices once, after the synth renders and before the output gain. Because the same gain applies to every voice, this equals applying it to each voice, for one multiplication per channel and sample instead of one per voice.

### 11.5 Algorithm: one modulation stage per block

`Modulation` runs on the audio thread once per block, before the synth renders. It first scans the block's incoming MIDI for pitch bend, controllers 1 and 33 (the mod wheel), and controller 121 (Reset All Controllers, which centres the bend and drops the wheel to zero), on any channel, keeping each with its sample position (up to 256 per block; further messages merge into the last entry, which keeps the latest values). Then it renders the block's buffers:

```text
once per block, before the voices:
    events   = bend / CC 1 / CC 33 / CC 121 from the incoming MIDI, with positions
    m[0..B)  = LFO.render(B, transport)
    for n in 0..B-1:
        bend and wheel targets  = the latest event at or before n
        r[n]       = 2^((bend·range + wheel·depth·sin(2π·5.5·t) + m[n]·pitchDepth) / 12)
        octaves[n] = m[n] · cutoffDepth
        tr[n]      = 1 − ampDepth · (1 − m[n]) / 2
        k[n]       = max(0, 1 + m[n] · lfoFeedback)            (v1.16.5, §11.11)
        vsin[n]    = sin(2π·5.5·t), only while AT → VIBRATO is on   (v1.16.2)
    a buffer at its neutral value for the whole block is handed on as null
every voice:      source(pitch × r[n]) → ... → filter(cutoff + octaves[n]) → pan
                  (feedback routes × k[n]; aftertouch per voice, §11.11)
after the voices: sum → CHARACTER → × tr[n] → chorus → echo → reverb → output gain → soft clipper
```

The buffers are computed once per block for all voices, but their values are per sample, and a bend or wheel message takes effect on its own sample. The transcendental work, one sine for the vibrato and one `exp2` for the ratio, is paid once per sample for the whole instrument, not once per voice; each voice multiplies by the shared value. Buffers are allocated in `prepare()` for max(block size, 8192) samples; a longer block holds the last value beyond that while the LFO, the vibrato, and the glides still advance.

Smoothing times differ by purpose (§M7.2). The bend glides linearly over 5 ms, so a controller that sends coarse steps does not sound stepped. The wheel, the vibrato depth, and the three LFO depths glide over 20 ms, so turning them does not zipper. After `prepare()` or `reset()` the depths snap to their settings, so a session that loads with an LFO depth set does not fade it in, and a render from a reset repeats.

The LFO itself is smoothed by a rate limiter rather than a filter (eq. \eqref{eq:slew}): a full jump from −1 to +1 takes exactly 2 ms, and every slower signal passes untouched, bit for bit (§M7.1). In practice the limiter acts only on the Square's edges, Random's steps, the Saw's wrap, and the jump when a synced host loops or relocates. A shape change crossfades linearly over 10 ms, the old shape running on through its own limiter; another change during a fade starts a new fade from wherever the output is.

Null buffers keep default sessions bit-identical to v1.8.0. A buffer whose sources rest at their neutral values for the whole block (no events, bend centred and not gliding, wheel or vibrato depth at 0, PITCH or CUTOFF depth at 0) is not computed at all, and one that is computed but neutral everywhere is also handed on as a null pointer (the condition is stated in §M7.3). With a null pitch buffer every source runs its v1.8.0 code path, operation for operation. With a null cutoff buffer nothing is added to the octave sum, and an octave sum of exactly 0 returns the knob value without the `log2`/`exp2` round trip. With AMP at 0 and not fading, the tremolo is not applied.

A non-null cutoff buffer makes the voice render in its gliding version (§12.5): the filter coefficients are recomputed every 16 samples from the LFO value of that sample (§M7.2).

### 11.6 Pitch in each source

The pitch ratio is applied where each source decides how fast to move through its material:

- **Oscillator and Random:** the phase step becomes the note's step times r[n], capped below Nyquist (§2.1, eq. \eqref{eq:oscstep}). Nothing is stored, so the next unmodulated sample is back at the note's own step. With TRACK on, the ring and FM carrier of Chapter 9 multiplies its own step by the same r[n] (and the glide), so it stays at RATIO times the sounding pitch.
- **Sample:** the read increment becomes increment × r[n] (§7.1, eq. \eqref{eq:oscstep}). The version (§7.3) can then be wrong for the new rate. When the rate rises past the current version's limit, the voice moves the note to the next smaller version; it moves back to a larger one only when the rate has fallen one semitone below that limit (eq. \eqref{eq:levels}). That hysteresis stops vibrato hovering near a boundary from switching back and forth. Without pitch modulation the note returns to the version it started on.
- **Granular:** new grains start at the note's rate times r, on the version that suits that rate. While the ratio moves, the cloud renders in chunks of at most 32 samples (0.67 ms at 48 kHz), each at the ratio of its first sample, and a grain that started at ratio r<sub>0</sub> rescales its 32.32 step once per chunk (eq. \eqref{eq:grainstep}, worked out in double).

A move between sample versions copies the note into the voice's second reader (the one used for retrigger crossfades), then rescales the moving reader's position, loop points, crossfade, and increment by a power of two: sample n of a version sits at sample 2n of the version above, so both readers play the same point in the sound. The old version then fades out and the new one fades in over 2 ms. The crossfade is linear on purpose: the two signals are the same sound, fully correlated, so linear gains keep the amplitude constant, whereas the equal-power law of Chapter 5, meant for uncorrelated signals, would swell by 3 dB at its midpoint. A note that has not sounded yet moves without a fade; a move waits while a retrigger crossfade is still running. Switching rather than reading on keeps a bend up from aliasing and a bend down from losing its top end.

For the grains, the scaled step is one integer computed before the grain loop, so the scalar, SSE2, and AVX2 loops all add the same value and stay bit-identical (§8). At r = r<sub>0</sub> the step is untouched, so at ratio 1 every grain steps exactly as in v1.8.0. If a bend up would carry a grain past the end of its version, the grain ends there (v1.11.1, §M7.3).

```text
renderCloud(block):
    if no pitch modulation:  cloud.setPitchRatio(1); cloud.render(whole block)
    else for each chunk of ≤ 32 samples:
        cloud.setPitchRatio(r[first sample of chunk])
        cloud.render(chunk)       // new grains: copy and rate for noteRate × r
                                  // sounding grains: step = step0 × r / r0, one integer
```

### 11.7 Glide: portamento in octaves

Glide, or portamento, carries the pitch continuously from one note to the next. Two choices define one: the path between the pitches, and what is held fixed when the interval changes, the time or the speed.

**The path.** Pitch is heard logarithmically (§11.2): equal steps in octaves sound like equal steps. A glide that moved in a straight line in hertz would spend most of its time near the upper note. NeonSynth instead moves an offset o[n], in octaves, in a straight line, and turns it into a ratio once per sample (eq. \eqref{eq:glidestep}, eq. \eqref{eq:glideratio}). A straight line in log-frequency is an exponential in frequency (eq. \eqref{eq:glidepath}), the same law as the cutoff knob's multiplicative smoothing in §12.5. Halfway through the A2-to-A4 glide the pitch is A3, where a path linear in hertz would be well above it (the figures are in §M13.1).

**Constant time.** Every interval, a semitone or two octaves, takes exactly the GLIDE time (0 to 2000 ms; 0 is a jump), because the step is the whole distance divided by the number of samples in the time (§M13.1). The alternative, a constant speed in octaves per second, makes wide leaps slow and small ones abrupt. Constant time keeps a glide inside the rhythm a player or a pattern sets, which is what a sequenced bass line needs. The clamp in the update makes the last step land exactly on the target, so a glide never overshoots and ends with o = o<sub>target</sub> bit for bit.

**Where it starts.** A keyboard note on a voice that has sounded before starts from where that voice's pitch is now, even in the middle of an earlier glide (the starting offset is in §M13.1). The voice's base note becomes the new note (the oscillators and the sample reader are set to its frequency), and the offset glides from the old pitch to 0. A voice's first note has nowhere to start from and begins on its pitch. With several voices each voice glides from the last note it played, so which note a polyphonic glide comes from depends on the voice allocation of §1.5; with Voices at 1 it is always the previous note. A legato step (§11.8) is the other way round: nothing restarts, the base note stays, and the offset glides to (new − base) / 12. The step size is worked out when a glide begins, so moving the GLIDE knob changes the next glide, not the one under way.

**One ratio for every source.** The glide does not touch any source directly. It multiplies the shared pitch ratio of Chapter 11, and every source already reads that ratio (eq. \eqref{eq:glideratio}; r[n] = 1 when nothing modulates).

So the oscillators, Random, the sample reader, and the grain cloud all glide together, through the same code that serves pitch bend: the oscillator's 0.49 cap, the sample's move between prepared versions with its hysteresis (§11.6), and the grain cloud's per-chunk step rescaling, for which the voice computes the offset a few samples ahead (`glideOctavesAhead`). Folding the glide into r[n] costs one multiplication and, while the offset moves, one `exp2` per sample per gliding voice. At rest (o = 0 and no target), the voice takes its unmodulated path operation for operation, so with GLIDE at 0 and LEGATO off (and no slides in the pattern) it renders exactly as v1.10.1 did. A legato step at GLIDE 0 is a jump: the offset moves to its target at once and stays there, so that voice then reads the ratio path until it starts its next note.

**Sequencer notes and the 303 slide.** Keyboard notes glide whenever GLIDE is above 0. The sequencer's notes do not: a step played normally keeps its attack on its own pitch, and a step glides only when the step before it is marked SLIDE. That is how the Roland TB-303 bass line works. On the 303 a slide step keeps its gate open into the next step, so the envelope is not triggered again, and the pitch control voltage passes through a lag circuit (a resistor and capacitor) that bends it towards the new note over a fixed short time; unslid steps jump. The lag is an exponential approach in volts per octave, so its duration is also roughly independent of the interval: constant time again, in a different curve (§M13.1).

NeonSynth realises the slide with a contract between the sequencer (§17.3) and the voices, carried entirely in MIDI on channel 16 at a single sample:

```text
CC 68 (Legato Footswitch) = 127      the mark: "the next note-on is a slide"
note-on   (the new step's note)      a voice still holding a channel-16 note takes it as a legato step
note-off  (the old step's note)      finds no voice on that note any more: nothing happens
CC 68 = 0                            the mark is lifted
```

The mark is needed because channel-16 notes can overlap without meaning a slide: a gate of 100% puts the old note-off on the new note-on's sample, after it, and swing with a long gate overlaps by up to half a step. Those overlaps must retrigger, as they always did, and without CC 68 they do. A slide to the pitch already sounding is a tie: the voice swallows the old note-off that follows instead of ending the note. A slide that finds no held note (released or stolen meanwhile) starts an ordinary note. With GLIDE at 0, a slide is a legato step that jumps in pitch without a new attack, which is still distinct from a retrigger. Since the mark travels with the notes as MIDI, it lands on exactly the right sample whatever the block size, and nothing else ever sends CC 68 on channel 16: keyboard input is moved to channel 1 before it reaches the synth.

Pigments, MicroFreak, and the S-1 offer glide and slide relatives with their own curves and timing laws. Outside music, a constant-time ramp in a logarithmic coordinate is the familiar way to sweep a test oscillator in equal steps per octave, as in a logarithmic chirp.

### 11.8 Legato, the note stack, and HOLD

A monophonic instrument must decide which of several held keys sounds; this rule is its note priority. NeonSynth's LEGATO (active only with Voices at 1) uses last-note priority with return, kept in a note stack: an array of up to 16 keyboard keys in the order they were pressed.

```text
key down:  remove the key if present, push it on top (full: forget the oldest)
           if other keys were down and a voice holds a keyboard note:
               legato step to the new key      (envelopes, source, velocity carry on)
key up:    remove the key
           if keys remain and the key that sounds went up (no pedal holding it):
               legato step back to the top of the stack
           the last key up releases the note as usual
```

A legato step reuses JUCE's own bookkeeping. `PlayingSynthesiser` marks the sounding voice (`prepareLegatoStep`) and calls `Synthesiser::startVoice` on it; the voice ignores the hard stop that `startVoice` sends first, and its `startNote` glides to the new pitch (§11.7) instead of restarting. Because the synth believes it started the note normally, later note-offs, the sustain pedal, and voice stealing all see the new note on that voice. With LEGATO off, or more than one voice, every event reaches `juce::Synthesiser` unchanged. A polyphonic legato is not offered: with several voices sounding, the synth would have to guess which voice a new key continues.

Each operation on the stack is O(16) and allocation-free, under the synth's lock. Other priorities exist: lowest-note priority favours the bass, highest-note the melody; last-note is the usual choice for lead playing, and the return to a still-held key makes trills between two fingers work.

HOLD is simpler: a sustain pedal for the keyboard, applied before the MIDI reaches the synth. While it is on, `buildPlayMidi` (in `MidiRouter.cpp` since v1.11.1) keeps back every keyboard note-off in a 128-entry set; switching it off sends them all at the first sample of the block. The sequencer's notes are made after this point and never pass through it. In Transpose mode the held key stays down for the sequencer too, so HOLD latches the pattern on its transposition. Off, which is the default, none of this code runs and the keyboard path is v1.10.1's.

### 11.9 The pitch envelope (v1.15.0)

**Model.** A pitch envelope moves a note's pitch during the note. NeonSynth's is decay-only: each note starts AMOUNT semitones (−48 to +48) away from its pitch and falls back exponentially (eq. \eqref{eq:pitchenv}), so when DECAY (1 ms to 5 s) has passed the offset is a thousandth of AMOUNT, 60 dB down. The drop is exponential in semitones, fast at first and then ever slower. A short DECAY with a large AMOUNT is the falling thump of an electronic kick or tom (Analog Kick drops 36 semitones with DECAY 60 ms, Pitch-Drop Tom 12 with 180 ms); a long one is a slow fall into the note.

**Where it acts.** The envelope does not touch any source. Like the glide (§11.7), it multiplies the voice's shared pitch ratio (eq. \eqref{eq:pitchratio}), so everything that already follows the pitch follows the drop: the four sources (the grain cloud through `ratioAhead`), with TRACK on the carrier of the ring and FM (Chapter 9), and the feedback comb's length (§13.5), which the voice retunes as the pitch moves.

**Algorithm: exact points, straight lines between.** Evaluating an exponential inside 2<sup>p/12</sup> every sample would cost two transcendental functions per voice and sample. The envelope instead works the offset out exactly every eight samples (`updateInterval`), by multiplying it by one constant, and runs in a straight line in semitones between those points (§M12.4). At each point it computes the ratio there and the factor 2<sup>(p<sub>j+1</sub> − p<sub>j</sub>)/96</sup>, two `exp2`; between points the ratio is multiplied by that factor once a sample, which is a straight line in semitones. The filter's coefficients are updated every 16 samples for the same reason (§12.5). The points stay exact over long drops because p<sub>j</sub> is kept in double (§M12.4).

**The error bound.** The straight line between two points of a smooth curve strays from it by a bounded amount, which falls as 1/DECAY<sup>2</sup> and as 1/F<sub>s</sub><sup>2</sup> and is derived, with its figures and what it means at DECAY 1 ms, in §M12.4 (eq. \eqref{eq:pitchenverr}); the curve is convex, so the line is always on the same side of it.

**The end, and the default path.** When |p| falls under 10<sup>−4</sup> semitone (a hundredth of a cent), the last stretch runs to a ratio of exactly 1 and the envelope stops (§M12.4); from then on the voice no longer reads it. With AMOUNT at 0 the envelope never starts and the voice runs v1.14's code, operation for operation.

**Which notes start it.** AMOUNT and DECAY are read when a note starts and hold for that note, so turning either knob never moves a sounding note's pitch in a step; the next note uses the new values. Every note that starts restarts the drop from AMOUNT, a retrigger or a steal included. A legato step (LEGATO with one voice, or a sequencer step after SLIDE, §11.8) does not: the envelope runs on, and the new pitch carries on with whatever is left of the drop, as the feedback comb's ring carries over (§13.5). A note at AMOUNT 0 ends a drop still running from the note before.

### 11.10 Verified behavior

- **`tests/LfoTests.cpp`:** each shape matches its formula bit for bit within a cycle; rates are accurate from 0.02 to 20 Hz; a song position of 3.5 beats with 1/4 gives phase 0.5; the phase follows the song position across blocks and after a loop jump; 1/8T at 120 BPM runs at 6 Hz; 1000 samples rendered as one block equal the same samples rendered as 1 + 31 + 512 + 456; two renders from `reset()` are bit-identical; Random is constant between wraps and new at every wrap; steps are slewed to at most 2 per 2 ms, while sine and triangle at 20 Hz are not touched; all at 44.1, 48, and 96 kHz.
- **`tests/ModulationTests.cpp`:** a full bend gives exactly ±2 and ±24 semitones at those ranges, range 0 leaves the buffer null, the upper half maps over 8191 steps and the lower over 8192, and a bend on channel 16 counts; an event at sample 100 leaves the earlier samples untouched; the bend is halfway at 2.5 ms and arrives after 5 ms; controller 1 alone is 7-bit and with controller 33 is 14-bit; controller 121 restores the null buffer; the wheel at its top swings ±30 cents at 5.5 Hz (11 cycles in 2 s); the tremolo never exceeds 1, reaches 0 at AMP 100% and 0.5 at AMP 50%, and fades in over 20 ms; blocks longer than the buffers are handled.
- **`tests/PitchTests.cpp`:** at ratios of 0, +12, and −7 semitones, Oscillator, Random, and Sample sound within 3 cents of the note times the ratio, and Granular peaks within 25 cents; an all-1 pitch buffer renders exactly as no buffer does; a 0 to +24 semitone sweep on a sample crosses the version boundaries at +3 and +15 semitones with no step larger than an ideal sweep's (within 1%), a level that holds above 97% of its peak, and an end pitch within 3 cents of two octaves up; the version switch has its hysteresis.
- **`tests/MidiModulationTests.cpp`:** through the whole processor, a full bend raises A4 by 2 semitones; in Layer mode a keyboard note and the sequencer's notes (channel 16) are bent together; the wheel at its top swings about 30 cents; LFO CUTOFF of 3 octaves at 2 Hz makes the brightness rise and fall.
- **`tests/LfoTests.cpp` (v1.11.0, time signatures):** the bar divisions are 16, 8, and 4 beats in 4/4 and 12, 6, and 3 in 3/4; note lengths stay in beats in every signature; at ppq 4.5 in 3/4 a 1-bar LFO is at phase 0.5, and at ppq 10.5 in 7/8 a 2-bar one is; with the host stopped in 3/4 the LFO runs one cycle per 3 beats; after a signature change a 4-bar LFO advances a quarter cycle per bar, steadily across 12 bars; a bar of 0, negative, 1000, or NaN beats counts as 4/4. **`tests/SweepTests.cpp`** checks the 1-bar LFO in 3/4 and 7/8 at 44.1 to 192 kHz under every block plan.
- **`tests/PlayingTests.cpp` (v1.11.0):** GLIDE reaches the new pitch in the set time, halfway in pitch halfway in time (a straight line in octaves), for intervals up and down, and every source sounds it; a voice's first note starts on its pitch whatever GLIDE is (bit for bit); LEGATO with one voice keeps the envelope through an overlapping key, plays the new key within 2 cents, and returns to the key still held, and with more voices does nothing; HOLD keeps keyboard notes after their keys go up, releases them all when switched off, lets the sequencer's notes through, and latches Transpose; the slide MIDI glides the holding voice, also to the same pitch, while an unmarked channel-16 overlap plays exactly as before; at their defaults GLIDE, LEGATO, and HOLD change nothing, bit for bit; switching them while notes sound, a legato step, and a slide never make a step in the output larger than the steady tone's own. **`tests/SweepTests.cpp`** renders a glide identically under every block plan and lands on G4 once its 200 ms have passed.
- **`tests/VoiceStealingTests.cpp` (v1.11.0):** free voices are used first; stealing follows the order of §1.5 (same note, oldest released with pedal-held notes counted as held, oldest), checked against a reference implementation.
- **`tests/PitchEnvelopeTests.cpp` (v1.15.0):** AMOUNT 0 never starts the envelope, and a note at AMOUNT 0 ends one still running. At ±48, ±12 and −0.5 semitones and DECAY 10 ms, 100 ms and 1 s, at 44.1 and 192 kHz, it starts on exactly 2<sup>AMOUNT/12</sup>, its points lie within 0.0004 cent of the model and the straight lines between them within the bounds above (at ±48: 8.85, 0.093 and 0.009 cents at 44.1 kHz, 0.49 cent at DECAY 10 ms and 192 kHz; 0.009 cent is the floor of single-precision rounding), and it ends on a ratio of exactly 1 within 8 samples of the model's end (at sample 840 for the model's 835, ±48 and 10 ms at 44.1 kHz); `ratioAhead` agrees with `advance` within 0.001 cent. Through the voice, on each of the four sources, the pitch at the start is within 2.11 cents of note + AMOUNT and, after DECAY, within 1.32 cents of the note (+12 and −12 semitones on 220 Hz, +48 on 110 Hz, −48 on 1760 Hz; the Oscillator and Sample within 0.03 cent at the start). LEGATO and a marked SLIDE carry the drop on (0.00 cent from the drop continued, 1112.6 from one restarted), while a steal without LEGATO and an unmarked step restart it. Through the processor, AMOUNT 0 with DECAY moved renders bit for bit as the defaults on every source; AMOUNT and DECAY turned during a note change nothing until the next note, bit for bit; retriggering mid-drop at ±24 steps the output by no more than 1.1 times a steady tone's step at the highest pitch the drop reaches; 64 renders at 44.1 to 192 kHz, every source, ±48, DECAY 1 ms and 5 s, are finite and peak at 0.793.
- **`tests/RealtimeSafetyTests.cpp`:** no allocation or free in `processBlock` with the LFO on all three depths in every shape, synced and free, the Voices limit changing, bend and wheel moving mid-block, and (v1.15.0) the pitch envelope's AMOUNT and DECAY moving through their range. **`tests/compare_versions.py`:** sessions that never touch the new controls render bit-identically to the v1.8.0 build.

`RenderBenchmark` (48 kHz, 512-sample blocks, 16 notes held at full velocity, share of one CPU core):

| Scenario | CPU |
|---|---|
| 16 voices, no modulation | 1.35% |
| lfo cutoff 16: LFO CUTOFF +2 octaves at 4 Hz, every voice gliding | 1.73% |
| vibrato 16: mod wheel at its top, pitch moving every sample | 1.28% |
| bend granular: a slow bend on the granular source, 200 grains/s of 250 ms | 6.05% |

The LFO on the cutoff costs about 0.4% of a core for 16 voices, the price of the 16-sample coefficient updates. The vibrato's cost is within the measurement's noise: a multiplication per voice and sample. The granular figure is dominated by the grains themselves (up to 32 per voice), and belongs beside the granular worst case rather than beside plain voices.

v1.15.0 adds `pitch drop 16`: the same 16 notes with AMOUNT +24 and DECAY 100 ms, all retriggered every 250 ms, so every voice's pitch is falling for most of the render. In two runs on the shared Linux build machine it took 1.84% and 2.50% of a core against 1.32% and 1.50% for 16 voices: about 0.5 to 1 point, which includes the 64 retriggers a second and each source's pitch-modulated path, not only the envelope's own multiplications.

Pigments, MicroFreak, and the S-1 offer LFO, vibrato, and tempo-synced relatives, not necessarily these shapes or smoothing rules. Outside music, vibrato is frequency modulation and tremolo is amplitude modulation, as in radio; sample-and-hold is the first stage of every analog-to-digital converter; and taking the LFO's phase from the song position is the timestamped scheduling of Chapter 17.

**Repository reading:** [`src/dsp/Lfo.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Lfo.h), [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`setModulation`, `sourceSample`, `modulatedCutoffHz`), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`settleSampleCopy`, `renderCloud`; in the header up to v1.12.0), [`src/dsp/SampleReader.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/SampleReader.h) (`levelFor`, `moveToLevel`), [`src/dsp/GrainCloud.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/GrainCloud.h) (`setPitchRatio`, `stepNow`), [`tests/LfoTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/LfoTests.cpp), [`tests/ModulationTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ModulationTests.cpp), [`tests/PitchTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/PitchTests.cpp), [`tests/MidiModulationTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/MidiModulationTests.cpp); for glide, legato, and HOLD, [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`startNote`, `beginGlide`, `glideToNote`), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`advanceGlide`, `pitchRatioAt`, `advancePitch`), [`src/plugin/PlayingSynthesiser.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/PlayingSynthesiser.h), [`src/plugin/MidiRouter.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.cpp) (`buildPlayMidi`, `releaseHeldNotes`), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp) (`lfoTransport`), [`tests/PlayingTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/PlayingTests.cpp), [`tests/SweepTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/SweepTests.cpp); for the pitch envelope, [`src/dsp/PitchEnvelope.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/PitchEnvelope.h) (`PitchEnvelope`, `PitchEnvelopeSettings`), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`startNote`, `setParameters`), [`tests/PitchEnvelopeTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/PitchEnvelopeTests.cpp).

### 11.11 Velocity, aftertouch and LFO FEEDBACK (v1.16.1–v1.16.5)

Three later releases add modulation that the earlier sections do not cover. None adds a stage to the signal path: each scales an amount that already exists, and each is skipped at 0, so a session that never touches them renders as before, bit for bit (`VelocityTests`, `AftertouchTests`, `FeedbackTests`).

**Velocity (v1.16.1).** A note's velocity $v$, from 0 to 1, is read when the note starts. VEL → AMP, a sensitivity $s$ from 0 to 100% (default 100%), sets the voice's level, and four bipolar routes add their amount at full velocity to their knob's value:

$$ (eq:velocity)
\begin{gathered}
\ell = \bigl((1 - s) + s\,v\bigr)\,g_v, \qquad k_v = \max(0,\ 1 + a_F v), \\
I = \operatorname{clamp}(I_0 + a_I v,\ 0,\ 10), \qquad D = \operatorname{clamp}(D_0 + a_D v,\ 1,\ 10), \qquad P_A = \operatorname{clamp}(P_0 + a_P v,\ \pm 48)
\end{gathered}
$$

with $g_v$ the voice gain (`voiceGain`), $I_0$, $D_0$ and $P_0$ the FM INDEX, the FOLD DRIVE and the pitch envelope's AMOUNT as set, and $a_I \in \pm 10$, $a_D \in \pm 9$, $a_P \in \pm 48$ semitones and $a_F \in \pm 1$ (FEEDBACK VEL, ±100%) the four VEL knobs. $k_v$ multiplies each of the three feedback amounts, which are then clamped to their ranges, so a route at 0 stays off. At $s = 1$ the level is $v\,g_v$, the response of every earlier version; at $s = 0$ every note is equally loud. FILTER VEL, the older route (v1.8.0, 0 to +4 octaves), adds $v$ times its amount to the cutoff's octave sum (§12.5). The routes are set at note-on (`NeonSynthVoice::applyVelocity`) and again with the current note's $v$ when a knob moves; the pitch envelope's amount is latched at the next note (§11.9), so PITCH VEL alone can start a drop from an AMOUNT of 0. Keyboard and sequencer notes are treated alike.

**Aftertouch (v1.16.2).** Each voice keeps a pressure $p$ from 0 to 1, the larger of the channel pressure and the polyphonic pressure on its own key (each a 7-bit value over 127), glided over 20 ms like the mod wheel so the 7-bit steps do not zipper. A note starts at the channel pressure already sent and at no key pressure. Three routes read it:

$$ (eq:aftertouch)
\Delta o_c = c\,p, \qquad g_p = 1 - d\,(1 - p), \qquad r_p[n] = 2^{\,V p \sin(2\pi\psi[n])/1200}
$$

AT → CUTOFF, $c$ from −5 to +5 octaves at full pressure, joins the cutoff's octave sum beside the filter envelope, velocity and the LFO (eq. \eqref{eq:modcutoff}). AT → AMP, $d$ from 0 to 100%, multiplies the voice's output by $g_p$ after the feedback tap and its DC blocker, and before the HEARD tap (Chapter 18) and the pan, so the feedback loops never hear it. AT → VIBRATO, $V$ from 0 to 100 cents, multiplies the voice's pitch ratio by $r_p$, using the mod wheel's 5.5 Hz sine $\psi$ of eq. \eqref{eq:ratio}: the two vibratos move in phase and their depths in cents add. The gains combine by multiplication. A note's level is $\ell \cdot \mathrm{env} \cdot g_p$ with $g_p \le 1$, so pressure swells a note up to the level its velocity gives it and never beyond; at $d = 1$ a note without pressure is silent. The LFO's tremolo then multiplies the sum of the voices (§11.4), another gain of at most 1. Channel pressure reaches the voices on its MIDI channel, which are keyboard notes, not the sequencer's channel 16; polyphonic pressure reaches the voices on its key, and with CHORD on the key played reaches every note of its chord (`AftertouchTests`). With all three routes on, `RenderBenchmark`'s `touch 16` took 2.9% of a core against 1.76% for 16 voices in the same run (`docs/DEVELOPMENT.md`).

**LFO FEEDBACK (v1.16.5).** One bipolar amount, $L_F$ from −100 to +100% (default 0, parameter `lfoFeedback`, index 101), on the FEEDBACK page beside the routes. Its source is the instrument's LFO, $m[n]$ of eq. \eqref{eq:ratio}, with its own shape, rate and sync, whatever the PITCH, CUTOFF and AMP depths are. The modulation stage turns it once per block into a per-sample scale, and each voice's feedback stage applies it to the three route amounts at the start of every sample (`FeedbackStage::beginSample`), after their 10 ms glides and the velocity factor $k_v$:

$$ (eq:lfofeedback)
k[n] = \max\bigl(0,\ 1 + m[n]\,L_F\bigr) \in [0, 2], \qquad a_X[n] = \operatorname{clamp}\bigl(a_X\,k_v\,k[n]\bigr), \quad X \in \{\to\mathrm{PITCH}, \to\mathrm{FOLD}, \to\mathrm{DELAY}\}
$$

clamped to ±1 (±0.98 for → DELAY). $L_F$ glides over 20 ms like the other depths. At +100% each route swings between 0 and twice its setting with the LFO, at −100% the same in antiphase; at 50% between half and one and a half times. A route at 0 stays at 0 and the stage's on/off test never sees the scale, so LFO FEEDBACK alone switches nothing on; at $L_F = 0$ the scale is not computed and the voice makes v1.16.2's call. The LFO view on the PLAY page stays dimmed when only LFO FEEDBACK uses the LFO: its light follows PITCH, CUTOFF and AMP.

**Repository reading:** [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`applyVelocity`, `startNote`), [`src/dsp/Aftertouch.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Aftertouch.h) (`Aftertouch`, `AftertouchSettings`), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`renderSamples`, `modulatedCutoffHz`), [`src/plugin/PlayingSynthesiser.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/PlayingSynthesiser.h) (`handleChannelPressure`, `handleAftertouch`), [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h) (`feedbackScale`), [`src/dsp/Feedback.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Feedback.h) (`beginSample`), [`tests/VelocityTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/VelocityTests.cpp), [`tests/AftertouchTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/AftertouchTests.cpp), [`tests/FeedbackTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/FeedbackTests.cpp).

## 12. Multi-mode resonant filtering and drive

*The mathematics of this chapter, in full: [Chapter M8](#m8-the-tpt-zero-delay-feedback-filter), [Chapter M9](#m9-the-van-der-pol-self-oscillation-limiter) and [Chapter M10](#m10-adaa-drive).*

### 12.1 Topology-preserving state-variable filter (TPT / ZDF)

A second-order filter provides 12 dB/octave asymptotic attenuation slopes and shapes the frequency spectrum around a characteristic cutoff frequency f<sub>c</sub>. The analog state-variable prototype (eq. \eqref{eq:svfcont}) gives low-pass, band-pass, and high-pass responses simultaneously from two coupled integrator stages.

To discretize this analog network without inserting artificial unit delays in the feedback path, NeonSynth (since v1.8.0) implements a two-pole trapezoidal-integrator state-variable filter (`CytomicSvf.h`), one per voice (the zero-delay-feedback design of [Zavalishin 2020]). With the pre-warped gain, damping and loop normalization of eq. \eqref{eq:tpt}, each sample updates the two integrator states s<sub>1</sub>, s<sub>2</sub> algebraically, in the order of eq. \eqref{eq:svf}:

```text
g = (float) tan(pi * fc / fs)   // computed in double
R2 = k                          // set by RESONANCE; 1 / Q while k > 0
h = 1 / (1 + R2 * g + g * g)

yHP = h * (x - s1 * (g + R2) - s2)
yBP = g * yHP + s1
s1  = g * yHP + yBP
yLP = g * yBP + s2
s2  = g * yBP + yLP
```

**Floating-point associativity and bit-identity:** At resonance 0% and drive 0%, `CytomicSvf` reproduces JUCE's `StateVariableTPTFilter` bit for bit, because it keeps JUCE's operation order rather than Andrew Simper's algebraically equivalent one; the reason is in §M8.2.

> **Theory & Intuition — Six Filter Views and IIR vs. FIR Tradeoffs**
>
> Any linear time-invariant digital filter can be viewed through six equivalent representations: (1) the difference equation, (2) the time- or $Z$-domain block diagram, (3) the impulse response $h[n]$, (4) the transfer function $H(z)$, (5) the poles, zeros, and gain, and (6) the magnitude and phase response. **IIR filters**, like NeonSynth's two-pole state-variable filter (`CytomicSvf`), reach steep slopes with little computation and no added latency, at the cost of **nonlinear phase**. **FIR filters**, like the two 181-tap linear-phase filters around CHARACTER's oversampled stage, can keep the waveform's shape, with a fixed delay of $(K-1)/2$ samples each (90 at the oversampled rate, so the pair delays 60 samples at the base rate, the latency CHARACTER reports), but need many taps for a steep cutoff. Even with the trapezoidal (bilinear) transform and a prewarped cutoff, a discrete-time IIR filter still departs from its continuous-time analog prototype near Nyquist.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 12.2 Filter modes and resonance mapping

Because the high-pass, band-pass, and low-pass outputs are computed simultaneously from the same two states s<sub>1</sub>, s<sub>2</sub>, NeonSynth exposes four selectable filter modes: Low-Pass (LP), High-Pass (HP), Band-Pass (BP), and Notch (Band-Reject, LP + HP) (eq. \eqref{eq:svf}); a mode switch crossfades over 10 ms (§M8.2).

The Resonance control sets the damping factor k directly (k = 1/Q only while k > 0); the mapping, with the values of k and Q at 0, 25, 50, 75, 90, 95, 98 and 100%, is the table of §M9. What each setting sounds like:

| Resonance Control | Behavior |
|---|---|
| 0% | Butterworth (maximally flat passband) |
| 25% | Gentle resonant emphasis |
| 50% | Classic resonant peak |
| 75% | Pronounced vocal/acid resonance |
| 90% | High-Q narrow peak |
| 95% | Near-threshold ringing |
| 98% | Self-oscillation threshold |
| 100% | Active negative damping (driven self-oscillation) |

### 12.3 Van der Pol self-oscillation limiter and envelope homogeneity

When k ≤ 0 (Resonance ≥ 98%), linear poles cross onto or outside the unit circle, causing unbounded exponential growth unless stabilized by a nonlinear restoring mechanism. Rather than hard-clipping an internal state, `CytomicSvf` implements smooth, amplitude-dependent van der Pol damping [van der Pol 1926] (the limit cycle it settles into is the subject of [Strogatz 2015]): the damping rises with the sensed amplitude A relative to a ceiling L (eq. \eqref{eq:amp}, eq. \eqref{eq:keff}).

- **Phase-ripple-free amplitude sensing:** near the resonant cutoff the two integrator states have equal amplitude and sit 90° apart in phase, so their squared sum measures the envelope without rippling at twice the oscillation frequency, which would cause second-harmonic distortion in the damping loop (§M9.1).
- **Measured self-oscillation stability:** At 48 kHz, self-oscillation settles cleanly at a peak amplitude of approximately 1.05 L, level within 1 dB from 100 Hz to 5 kHz and falling towards Nyquist, and the ringing pitch tracks the cutoff f<sub>c</sub> closely (the measured levels and pitch error are in §M9.2).
- **Envelope following through degree-1 homogeneity:** The limiter ceiling is tied dynamically to the voice's amplitude envelope (eq. \eqref{eq:ceiling}), so the damping depends only on the ratio A/L and the filter is homogeneous of degree 1 (eq. \eqref{eq:homog}). Consequently, the filter behaves acoustically as if the amplitude envelope were placed *after* the filter—self-oscillation swells during Attack, decays smoothly during Release, and terminates in true silence—while the physical signal path remains `envelope → drive → filter`, preserving bit-identity with v1.7.1 patches.

Three alternative limiter topologies were prototyped and rejected on measurements before this one was chosen; they, with their figures, are in the box "What Was Tried" at the end of §M9.

### 12.4 Pre-filter ADAA drive

Following dead-end measurement 3 (§M9), nonlinear drive was placed *ahead* of the resonant filter loop rather than inside it. A saturating curve scaled by the ceiling L shares the filter limiter's degree-1 homogeneity: a signal already at the ceiling keeps its exact peak, and quieter ones are boosted by up to +8.6 dB at full drive (20 dB) (eq. \eqref{eq:drive}).

To suppress aliasing without oversampling the entire filter loop, NeonSynth evaluates the curve with **first-order Antiderivative Anti-Aliasing (ADAA)** ([Parker et al. 2016], [Bilbao et al. 2017]): the average of the curve across each sample step, worked out from its antiderivative (eq. \eqref{eq:antideriv}, eq. \eqref{eq:adaa}). Two numerical details are critical, both stated in §M10.3: the antiderivative is evaluated in 64-bit `double`, with a midpoint fallback for nearly equal inputs (eq. \eqref{eq:midpoint}); and the first 5% of the Drive knob crossfades from the undelayed dry signal into the ADAA output, so that the half-sample group delay does not comb-filter a subtle drive.

**Measured anti-aliasing performance:** at 100% drive on a PolyBLEP sawtooth, ADAA adds virtually zero measurable aliasing beyond the oscillator's own baseline and outperforms naive memoryless clipping (the figures are in §M10.3).

### 12.5 Cutoff modulation, smoothing, and computational cost

Cutoff frequency is modulated exponentially in octaves by the filter envelope, note velocity, and (since v1.9.0) the LFO, clamped safely below Nyquist (eq. \eqref{eq:cutoff}, with the LFO's octaves from eq. \eqref{eq:modcutoff}). When the octave sum is exactly zero, f<sub>knob</sub> is returned untouched without the `log2`/`exp2` round trip, preserving bit-identity. The LFO term is read from the shared buffer at the sample being rendered (§11.3); when no LFO cutoff is set the buffer is null and nothing is added. The cutoff knob is smoothed multiplicatively over 20 ms (f[n] = f<sub>0</sub> (f<sub>1</sub> / f<sub>0</sub>)<sup>n/N</sup>), while ENV amount, VEL amount, Resonance, and Drive are smoothed linearly over 20 ms. The filter runs continuously while bypassed so its integrator states remain warm, and resets when the voice's amplitude envelope finishes.

To minimize trigonometric (`tan`) overhead during sweeps, the filter coefficients update once every **16 samples** while any parameter or envelope is moving, and are skipped completely when at rest (§M8.1). A non-null LFO cutoff buffer counts as moving, so the voice renders in its gliding version for that block and each update reads the LFO value of its own sample. The 16-sample counter persists across audio buffer boundaries so rendered audio is strictly independent of the host's buffer size.

- **Sweep benchmark (v1.8.0):** Rendering 16 voices sweeping cutoff over 60 seconds of audio takes 887 ms with 16-sample coefficient decimation, compared to 1498 ms when updating every sample.
- **Load benchmark (v1.8.0):** Running 16 active voices at Resonance 90% and Drive 50% consumes 2.6% of a single CPU core, compared to 1.1% at default settings.
- **LFO benchmark (v1.9.0):** 16 voices with LFO CUTOFF at +2 octaves and 4 Hz consume 1.73% of a core, against 1.35% for the same 16 voices unmodulated (§11.10).

### 12.6 Spectrum display normalization

The Spectrum visualizer draws the filter frequency response with the same coefficient formulas as the voices' filter (`setCoefficients`, `magnitudeAt`), computed from the knob settings: cutoff, mode, and resonance. It therefore moves the instant a knob does and shows the resonant peak, but it does not include the filter envelope, velocity, or LFO modulation, nor the smoothing the audio filter applies. When high resonance creates a gain peak exceeding the display's 0 dB top edge, the plotted curve is shifted downward by the peak's height (up to 30 dB) so the resonant crown remains visible inside the viewport. While LFO CUTOFF is not 0, a green band under the CUTOFF slider shows how far the LFO swings the cutoff.

amsynth, Pigments, S-1, and MicroFreak provide multi-mode resonant filter relatives, not necessarily identical TPT/van der Pol topologies. Outside synthesis, state-variable and zero-delay feedback filters appear in control systems and digital audio equalizers.

**Repository reading:** [`src/dsp/CytomicSvf.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/CytomicSvf.h) (header comment and core step), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`modulatedCutoffHz`, `filterStep`, `advanceFilterControls`, `filterEnvelopeMovesCutoff`), [`tests/FilterTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/FilterTests.cpp), [`tests/compare_versions.py`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/compare_versions.py).

## 13. Feedback: the voice into itself

*The mathematics of this chapter, in full: [Chapter M11](#m11-feedback-the-one-sample-loop-self-fm-and-the-tuned-comb).*

Version 1.14.0 lets each voice hear itself. One tap, w[n], takes the voice's output after the filter, before the pan, and three routes feed it back into the same voice: to the phase at which the oscillator reads its wave (→ PITCH), to the fold's drive (→ FOLD), and round a delay line one period of the note long into the point after the amp envelope (→ DELAY). Each amount is bipolar, −100 to +100% (→ DELAY −98 to +98%), and TUNE (0.25 to 4) sets the delay as a multiple of the note's period. → PITCH and → FOLD act on the Oscillator and Random sources only, as FM does (§9.3); → DELAY acts on all four. The controls are on the FEEDBACK page (Chapter 18), with two that scale all three amounts: VEL (FEEDBACK VEL, v1.16.1) by the note's velocity at note-on, and LFO (LFO FEEDBACK, v1.16.5) by the LFO, sample by sample (§11.11, eqs. \eqref{eq:velocity} and \eqref{eq:lfofeedback}).

![The feedback loop of one voice. Top row, left to right: the source, CHOP, Noise, Fold, the ring and the amp (level times the amp envelope), a summing node, then drive; down to the filter. Second row, right to left: the tap w[n] after the filter, the output DC blocker (10 Hz, only while → PITCH or → FOLD runs), × AT → AMP (which the routes never hear), the HEARD display tap, and the pan, to the sum of the voices. Red routes leave the tap and are read one sample later: → PITCH back to the source's phase, → FOLD to the fold's DRIVE (times 1 + a·S(w)), and → DELAY through a delay line of period times TUNE with a Hermite tap into the summing node after the amp. Each route: S(w) = tanh(w/0.25), a 10 Hz DC blocker, times its amount (10 ms glide), times max(0, 1 + FEEDBACK VEL·v) at note-on and max(0, 1 + LFO FEEDBACK·m[n]) each sample.](images/feedback-loop.svg)

**Figure 13.1.** The feedback loop of one voice. Black arrows carry audio, red ones the three routes, which read the tap after the filter one sample later; CHOP, Noise and Fold, and so → PITCH and → FOLD, act on the Oscillator and Random sources only, → DELAY on all four. *Explanatory schematic,* checked against `Feedback.h` and the voice's `renderSamples`.

With all three amounts at 0 the stage does not run at all: the voice renders the loop of v1.13.0, operation for operation (`renderSamples<steady, false>`), so every older session and preset sounds as before.

### 13.1 Model: a digital loop needs a delay

An analog circuit can feed its output back to its input instantaneously: the voltage at every point of the loop settles together. A program computes one value after another, so an output that depends on itself in the same sample, y[n] = F(x[n], y[n]), is an equation to solve, not a formula to evaluate. The filter of Chapter 12 solves its own loop exactly because the loop is linear: the TPT form rearranges it algebraically, which is what "zero-delay feedback" means (§12.1). NeonSynth's feedback loop instead runs through the whole voice: an oscillator read at a moving phase, a sine folder, the envelope, the drive's saturation and a filter whose damping depends on its level. No rearrangement solves that, and solving it numerically every sample (a few rounds of Newton's method, say) would cost many times the voice's own work, with no guarantee of a unique answer. The loop therefore takes the shortest delay a program can compute: the previous sample, y[n] = F(x[n], w[n − 1]) (§M11.1).

At 48 kHz one sample is 20.8 µs, far below anything heard as an echo, but it is not neutral. A delay of one sample turns the phase of a frequency ω (radians per sample) by −ω, so at Nyquist, ω = π, it inverts the signal: whatever the loop feeds back in phase at low frequencies, it feeds back inverted at the top of the band. A loop with enough gain at Nyquist therefore breaks into an oscillation whose sign flips every sample, the period-2 mode that §13.3 has to prevent. Every route of NeonSynth reads w[n − 1], the filter's output of the sample before, at the start of each sample, and the voice stores w[n] at its end (`FeedbackStage::push`).

### 13.2 Loop gain, and why tanh bounds it

Going once round a loop multiplies a signal by the loop gain. For a linear loop with gain g and delay τ, y[n] = x[n] + g y[n − τ], an input that stops leaves behind a signal multiplied by g on every trip: it decays when |g| < 1, holds when |g| = 1 and grows without bound when |g| > 1. A feedback amount near 100% sits right at that edge, and the gain of the rest of the voice (the filter's resonant peak, the drive, the velocity) can push it over. NeonSynth therefore puts a fixed soft clip at the head of every route, a tanh scaled to a voice's level at full velocity (`NeonSynthVoice::voiceGain`, eq. \eqref{eq:fbshape}), so a note at full level reads as tanh 1 = 0.76, whatever else the voice does. For large signals the clip's output never leaves ±1 and its gain falls as 1/|w|: a loop through it can only grow until the clip has brought the gain round the loop back to 1, and then it settles into a bounded oscillation, a limit cycle, instead of running away. That is the general rule for nonlinear feedback: the loop's small-signal gain decides whether it starts, and the saturation decides at what level it stops.

Each route then removes its DC with a one-pole high-pass at about 10 Hz (§13.7), whose output is bounded by twice its input, and multiplies by its amount, which glides over 10 ms so turning a knob never zippers. The tanh itself is `FeedbackStage::softClip`, an odd, monotonic rational approximation, much cheaper than `std::tanh`. The bounds on each route's output, and the reason → DELAY's amount stops at 98%, are in §M11.1.

### 13.3 → PITCH: self-FM, its noise and its aliasing

**Model.** Phase modulation of an oscillator by its own output is feedback FM, the arrangement of the DX7's feedback operator. At small feedback the sine gains a second harmonic, then the higher ones, odd and even alike, and as it rises the spectrum fills towards a sawtooth's 1/k series. Unlike FM by a separate carrier (Chapter 9) the modulator is always at the note's own frequency, so every product is a harmonic and the pitch stays put. NeonSynth's → PITCH is self-FM of the whole voice: the offset (eq. \eqref{eq:fbpitch}) is added to FM's phase offset in `PhaseModulation`, and the ceiling of the offset and the figures at full level and at velocity 100 are in §M11.2.

Because the tap follows the amp envelope and the filter, the depth of → PITCH follows the note: a fading note loses its brightness with its level, and a lower CUTOFF feeds back fewer harmonics. INDEX, by contrast, has no envelope (§9.3).

**Noise: the period-2 mode.** Linearise the one-sample recursion around a running tone: a small error in the output comes back as an error in the phase, scaled each sample by β cos θ, which swings between +β and −β over every cycle (§M11.2). Where it is below −1 the error flips sign and grows each sample: the period-2 oscillation of §13.1, which turns self-FM from a bright tone into a rasp of noise once β is large. The remedy is the DX7's: feed back the mean of the last two outputs. The two-tap mean has a zero at Nyquist, so an error that alternates every sample cancels itself before it comes round, and that mode has no gain at all. The cost is half a sample more delay in the loop; NeonSynth's → PITCH reads its own output 1.5 samples late.

**Aliasing.** FM's modulator is a sine; → PITCH's is the voice's own wave, which on a sawtooth or a square jumps at its edge. Read straight, the offset would jump within one sample and the edge's band-limiting would be fooled (the measured aliasing is in §M11.2). Two measures keep it band-limited:

- **A 3 kHz one-pole low-pass on the modulator**, after the two-tap mean. Below 3 kHz it changes little; above, it turns → PITCH down with the note's height (the response at C7 is in §M11.2).
- **The read point never moves backwards because of the feedback.** The offset may rise as fast as it likes, but it may fall by at most 0.9 of the oscillator's own step per sample, so the read point always advances (`FeedbackStage::maxBackwardSlew`, eq. \eqref{eq:fbpitch}). FM's own offset may still move it backwards, as in v1.13.0.

The rest is FM's machinery: since the offset is added to FM's, `PhaseModulation::effectiveStep` gives the edges the read point's own step |Δt + Δδ| (§9.3), and CUSTOM chooses its table for the fastest the read point can move, with → PITCH's recent largest step, held and let go over about 10 ms (`pitchOffsetSlope`), added to FM's bound. When → PITCH starts again after resting, the oscillators forget their last offset, as they do for FM.

### 13.4 → FOLD: a drive that moves within each wave

→ FOLD multiplies the fold's DRIVE (Chapter 6) by the tap, clamped to the knob's own range, 1 to 10 (§M11.2). With a<sub>F</sub> > 0 the fold drives harder while the voice's output is positive and softer while it is negative, so the folding changes within each cycle, and from cycle to cycle with the voice's own output. The fold's output stays within ±1, so a harder fold adds harmonics, not level; those extra folds give the growl of Feedback Growl and the scream of Fold Scream. A negative amount reverses the pairing. The modulation is at the note's own frequency, so, like → PITCH, it makes only harmonics of the note; but the fold is no longer odd-symmetric within a cycle (its two halves are folded with different drives), so even harmonics appear beside the fold's usual odd ones, and DC with them (§13.7). The fold's two half-band filters delay the folded signal by 14.5 samples (§6.2–6.3), which adds to this loop, so → FOLD reacts to the output of roughly 15 samples before. With FOLD's MIX at 0 the fold is not engaged and → FOLD has nothing to act on.

### 13.5 → DELAY: a comb filter and its poles

**Model.** Start from the difference equation of §M1.8 (eq. \eqref{eq:diffeq}) with one feedback term, a<sub>τ</sub> = −g: a feedback comb, whose transfer function is eq. \eqref{eq:comb}. Its τ poles are spaced evenly round a circle of radius |g|<sup>1/τ</sup> (eq. \eqref{eq:combpoles}); each is a resonance at its angle, so the magnitude response is a row of peaks, a comb, between troughs (the heights are in §M11.3). With the delay one period of a note at f<sub>0</sub>, a positive amount puts a peak on every harmonic, k f<sub>0</sub>; a negative amount puts the peaks half-way between, at f<sub>0</sub>/2, 3f<sub>0</sub>/2, 5f<sub>0</sub>/2, …: an octave lower and on the odd harmonics only, the spectrum of a closed pipe or a clarinet. TUNE scales the delay, τ = period × TUNE, so the comb's lowest peak is f<sub>0</sub>/TUNE (positive) or f<sub>0</sub>/(2 TUNE) (negative): TUNE 2 rings an octave below the note, TUNE 0.5 an octave above, TUNE 1.5 at multiples of 2f<sub>0</sub>/3, which only partly coincide with the harmonics and sound metallic.

What is heard depends on what drives the comb. A steady periodic note has energy only at its harmonics, so on a held note the comb only re-weights those: with a positive amount at TUNE 1 they all sit on peaks and are lifted, with a negative one they all sit in troughs and are lowered. The comb's own resonances, at every pole angle, are heard where something excites them: the attack, a short burst such as Tuned Comb Pluck's 40 ms click, Noise, the Random source, a moving pitch, and above all the ring that continues after the input stops, which is made of the poles alone. That free ring decays by |g| per trip round the loop (eq. \eqref{eq:t60}; the trip counts and the times at C4 and C2 are in §M11.3).

The echo of v1.15.0 is this loop again at another length (§15.3). Its delay is a beat division or TIME, typically a few hundred milliseconds rather than one period of a note, so its peaks crowd a few hertz apart, far too close to be heard as a pitch, and the same poles are heard instead as separate repeats in time, each g times the last.

**NeonSynth's comb.** The return is added to the voice after the amp envelope and before the drive, and the tap it reads is the filter's output; for small signals the loop is linear, with the transfer function of eq. \eqref{eq:comb}. The delay line is read at a fractional τ with one four-point, third-order Hermite (Catmull–Rom) interpolator (eq. \eqref{eq:horner}; the reasons for the choice, and its measured accuracy, are in §M11.3).

**Tuning the peaks.** The phases of H<sub>DC</sub> and F shift the comb's peaks: at a peak the whole loop's phase must be a multiple of 2π (or of π, plus π, for a negative amount), and the DC blocker's phase lead makes the loop effectively shorter, the low-pass's lag longer. Left alone, a C4 comb would be noticeably out of tune. The voice therefore lengthens or shortens the delay so that the comb's lowest peak lands on the note (`NeonSynthVoice::updateFeedbackDelay`, eq. \eqref{eq:combtune}); the drive's ADAA adds half a sample (§12.4), weighted by its crossfade, also counted with the low-pass on. The period is the pitch as it sounds now, glide, bend, vibrato and the LFO included; the correction, six transcendental functions, is worked out again only when something it depends on has moved, the target every 16 samples, and the delay follows the target through a 5 ms one-pole glide, so a moving pitch bends the comb instead of clicking. The correction is exact at the lowest peak; the test measures it (§13.9).

**After the key.** The comb rings on after the amp envelope has ended, and the voice stays alive for it. From that moment the ring falls 60 dB a second on top of the comb's own decay: the return is inside the loop, so each trip round a delay of T seconds is multiplied by 10<sup>−3T</sup>, which is −60 T dB, and the voice ends once the comb's output and the voice's have stayed under −90 dBFS for 10 ms (`FeedbackStage::tailHasEnded`). A new note on a voice whose loop still sounds fades the loop out over 2 ms, clears it, and fades the routes back in, so a new note does not inherit another's ringing. The exception is a LEGATO step or a sequencer slide: the same voice glides to the new pitch (`NeonSynthVoice::glideToNote`) and keeps its loop, so the ringing carries over into the next note.

### 13.6 The filter inside the loop: Karplus–Strong

The voice's filter is inside the comb's loop, so every trip multiplies each frequency by F as well as by a<sub>D</sub>. Karplus and Strong's plucked string [Karplus–Strong 1983] (extended by [Jaffe–Smith 1983]; the family is in [J. O. Smith 2010]) is this arrangement with a two-point average as the filter (eq. \eqref{eq:ks}). A burst of noise is the pluck; the delay line is the string, one period long; the average is a low-pass, so the high harmonics lose more on every trip and die first, the way a real string's do. The average also delays by half a sample, so the string sounds at F<sub>s</sub>/(N + ½), not F<sub>s</sub>/N: the same detuning by a filter's phase that NeonSynth corrects in §13.5.

With the low-pass on, harmonic k decays with its own time (eq. \eqref{eq:t60}, §M11.4): at 95% with CUTOFF at 2 kHz and RES 0 the fundamental of a C3 rings for about a second, while a harmonic at the cutoff keeps only part of itself per trip and lasts a fraction of that, so the ring darkens as it fades (the figures are in §M11.4). Lowering CUTOFF shortens and darkens the ring; Breathing Drone moves the cutoff with a slow LFO, so the comb is damped and released every ten seconds.

Resonance works the other way. With RES above 0 the filter's response peaks above 1 near the cutoff (by about Q, twice at RES 50%), so a comb peak there can have a gain above 1 round the loop even at an amount below 98%: the small-signal loop grows at that frequency, and the comb can stop decaying and sustain a tone near the cutoff while the key is held. The routes' soft clip and the filter's own limiter (§12.3), whose ceiling follows the amp envelope, bound it, and once the envelope has ended the limiter's ceiling falls to its floor and the tail fade takes the rest. This is the edge of instability that Lab 21 looks for.

### 13.7 DC in a nonlinear loop

A linear loop with DC removed at its input stays free of DC. A nonlinear loop makes its own: the soft clip of a lopsided wave, an oscillator read at an offset that follows its own output 1.5 samples late (no longer symmetric), a fold driven harder on one half-cycle than the other, and a resonant filter whose damping follows the level, which turns some of what the routes add into DC (the measured amounts are in §M11.1). DC in a loop is worse than DC at an output:

- In **→ DELAY** a positive comb has a peak at 0 Hz too, k = 0, of gain 1/(1 − a<sub>D</sub>), 50 at 98%: DC would be amplified 34 dB and fill the headroom.
- In **→ FOLD** a constant tap is a constant change of drive, which the knob did not ask for.
- In **→ PITCH** a slowly varying offset is a slowly varying phase, heard as a drift of pitch.

Each route therefore takes out its DC with a one-pole high-pass at about 10 Hz after its soft clip (`DcBlocker`, as CHARACTER's), which puts a zero at z = 1 inside the loop: the comb's peak at 0 Hz is gone. Its phase lead at the comb's lowest peak is what §13.5 corrects. The DC that → PITCH and → FOLD put into the voice itself is outside the routes' reach, so while either runs the voice also passes its output through one more 10 Hz blocker after the tap (`blockOutputDc`), from the first sample either route runs until the note ends, so that it never switches off mid-note with DC in its state. It is after the tap, so the loops and the comb's tuning do not see it.

### 13.8 Algorithm

```text
once per block:  on = a route on or gliding (→ PITCH, → FOLD: Oscillator and
                 Random only), or a comb still ringing
                 off: v1.13's loop, operation for operation
each sample, if on:
    advance the 10 ms glides (the three amounts, TUNE) and the 2 ms note-change fade
    LFO FEEDBACK on (v1.16.5): each amount × max(0, 1 + m[n] L_F), clamped (§11.11)
    if → PITCH or → FOLD runs:  s_prev = s;  s = S(w[n − 1])
    → PITCH:  μ += lp · ((s + s_prev)/2 − μ);   δ = a_P · 0.5 · DC_P(μ)
              δ = max(δ, δ_prev − 0.9 Δt)
              oscillator reads at frac(t + FM offset + δ)
    → FOLD:   fold drive = clamp(DRIVE × (1 + a_F · DC_F(s)), 1, 10)
    x = source → CHOP → Noise → Fold → ring;   x = x · velocity level · amp env
    → DELAY:  every 16 samples: target = period now × TUNE + correction
              τ += (1 − e^{−1/(0.005 F_s)}) (target − τ)
              x += tail gain · a_D · 0.25 · DC_D(S(Hermite read of w at τ))
    w[n] = filter(drive(x));   store w[n] in the delay line, as next sample's tap
    out = DC_out(w[n]) once → PITCH or → FOLD has run, else w[n];   pan
```

The voice's render loop is a template on `steady` and `feedback`; the stage is compiled out of the `false` version, so the default sound does none of its arithmetic; what remains is one test of a flag per sample where the source is read, and one check per block. Nothing allocates on the audio thread: the delay line (a power of two of at least 200 ms plus eight samples) is allocated in `FeedbackStage::prepare` for the session's rate.

### 13.9 Verified behavior

`tests/FeedbackTests.cpp` prints, on the Linux build machine (FeedbackTests at v1.14.0):

- **The stage alone:** all amounts at 0 leave it inactive; TUNE alone does not switch it on; → PITCH is active on Oscillator and Random only, → DELAY on every source; DELAY is capped at 98%. The soft clip is odd, monotonic to 7 ulp, within ±1 and within the bound of §M11.1 of tanh. The Hermite tap delays a 750 Hz tone by 37.3 samples to within the figure of §M11.3.
- **Amounts at 0:** on each of the four sources, amounts at 0 with TUNE moved render bit for bit as the defaults.
- **Finite and DC-free:** 10 s per route at ±full (DELAY ±98%) with RES 100% and FOLD at DRIVE 10 and MIX 100%, at 44.1, 48, 96 and 192 kHz on every source: every sample finite in 96 of 96 cases, and the DC of the last 5 s under −60 dBFS in all of them (worst −72.1 dBFS).
- **Level:** a held note at each route's full amount, on notes 36, 60 and 84 at the filter's defaults, peaks at −5.93 dBFS, and the soft clipper engages on at most 0.01% of samples. Released (C1 and C2, RELEASE 0.3 s), every source, route and sign, at RES 0 and 100%, the voice is silent at most 0.28 s after its release phase has ended.
- **Comb tuning:** after a 5 ms sawtooth burst, with the low-pass on at 12 kHz so that its correction is in the loop, the comb's lowest peak lies within the bound of §M11.3 of f<sub>0</sub>/TUNE (or half it, for a negative amount) in 65 cases, MIDI 36 to 96 every 6 semitones, TUNE 1, 2 and 0.5, DELAY ±95%.
- **No zipper:** turning each amount and TUNE while an A3 sawtooth sounds makes no step larger than 1.1 × the larger steady setting's own.
- **Aliasing of → PITCH** against v1.13's FM at the same peak deviation, on a sine and a sawtooth at C7 and C3, 25 to 100%: the figures are in §M11.2.

`tests/RealtimeSafetyTests.cpp` moves all three routes through their range from the first block, and `processBlock` makes no allocations and no frees (0 and 0 over 3750 blocks).

`RenderBenchmark` (48 kHz, 512-sample blocks; `docs/DEVELOPMENT.md`, one run on the shared Linux build machine): `feedback 16`, the sculpt 16 load (CHOP, Noise and Fold on) with all three routes at 50%, takes 9.4% of a core, against 3.8% for sculpt 16 in the same run: 5.6 points for the stage. The plan's budget was 2 points; Julian raised it to 6, with vectorising the voice loop across voices put on the roadmap (see the comment on `renderNextBlock` for why within one voice it does not pay). Each route alone, in an earlier run: → PITCH +3.8 points, → FOLD +2.4, → DELAY +2.2. The cost is paid only while a route is above 0.

Self-FM is the feedback operator of Yamaha's DX7 and its successors; Karplus–Strong began the family of waveguide models that Jaffe and Smith, and later Smith's digital waveguides, extended to strings, winds and reverberation. Comb filters with damping in their loops are also the building blocks of Schroeder's and Moorer's reverberators. MicroFreak has a Karplus–Strong oscillator and Pigments has comb filters: relatives, not necessarily these routes or this tuning. Outside music, feedback with a delay is the core of control theory's stability analysis (Nyquist's criterion is about exactly this loop gain), and comb filters remove mains hum and its harmonics from measurements.

**Repository reading:** [`src/dsp/Feedback.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Feedback.h) (`FeedbackStage`, `FeedbackSettings`), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`renderSamples`, `nextRingFmSourceSample`), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`updateFeedbackDelay`, `beginRingFmBlock`, `startNote`), [`src/dsp/Sculpt.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Sculpt.h) (the scaled fold), [`src/dsp/Oscillator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Oscillator.h) (`PhaseModulation`), [`src/plugin/Parameters.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Parameters.cpp) (`fbPitch`, `fbFold`, `fbDelay`, `fbTune`), [`tests/FeedbackTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/FeedbackTests.cpp), [`tests/RenderBenchmark.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/RenderBenchmark.cpp).

## 14. CHARACTER: a Volterra series with memory

*The mathematics of this chapter, in full: [Chapter M6](#m6-sidebands-and-memory-ring-modulation-fm-chop-and-character).*

CHARACTER (v1.13.0) is the one nonlinear stage that acts on the whole instrument. After the voices are summed into the stereo bus, and before the tremolo, the GAIN fader and the soft clipper (§1.1, §16.2), each channel passes through a polynomial with memory, chosen from six kernel sets and blended in by MIX. The sets come from the author's VolterraFilter plugin (MIT licence), used as designed except for one change of level (§14.4).

### 14.1 Model: a pruned Volterra series

A memoryless nonlinearity, such as FOLD (Chapter 6) or the soft clipper (§16.3), bends every frequency alike. A **Volterra series** [Schetzen 1980] adds memory: it is the polynomial counterpart of a convolution, a linear filter plus filters acting on products of two, three or more past input samples (eq. \eqref{eq:volterrafull}). The full kernels are far too many to design by hand or to run per sample, so CHARACTER uses the pruned, or diagonal, series with x|x| in place of x<sup>2</sup> in the second term (eq. \eqref{eq:volterra}): each term is a memoryless nonlinearity, the identity, x|x| or x<sup>3</sup>, followed by its own 64-tap FIR filter, three parallel branches whose outputs are added. This is what "the bending depends on frequency" means. The taps run at three times the sample rate (§14.3), so a set's frequency features move with the sample rate (§M6.5).

The kernels of such a series can be identified from measurements of a device; [Schmitz–Embrechts 2016] describe a toolbox for the diagonal kernels of nonlinear audio devices. Because the stage follows the sum, a chord is bent as one signal. That makes intermodulation products between its notes, which no per-voice stage makes, and it makes the result depend on how loud the sum is: more voices or higher velocities bend more, while the GAIN fader, which comes after it, changes the level of the result and not its character.

### 14.2 Odd functions make odd harmonics

Both nonlinear terms are odd functions, and a sine has half-wave symmetry, which an odd function and a linear filter both keep; a periodic signal with half-wave symmetry has only odd harmonics (§M6.5). So whatever the kernels, a sine through CHARACTER comes out with the 3rd, 5th and 7th harmonics and no 2nd, 4th or 6th: VolterraTests measures the even ones at the floor of single-precision arithmetic. In particular the set called "Sub Octave" (the name is VolterraFilter's, and a choice list is final once shipped) makes no sub-octave: a frequency below the input's needs a divider, and no polynomial of present and past samples has one.

The cube makes the 3rd harmonic alone, x|x| every odd harmonic, falling off steeply with the order (eq. \eqref{eq:cube}, eq. \eqref{eq:xabsx}). The levels grow at different rates with the input: the harmonics of x|x| faster than the fundamental, and the cube's 3rd faster still, so a louder input is brighter. Both terms also add to the fundamental, so a set's gain at the fundamental depends a little on level (§M6.5; the table of §14.5 gives each set's gain at two levels).

> **Theory & Intuition — Two-Tone Intermodulation and Pre/Post Filtering**
>
> Passing two simultaneous frequencies, $\sin(2\pi f_1 t) + \sin(2\pi f_2 t)$, through a nonlinearity generates **intermodulation distortion (IMD)**: components at combinations $m f_1 + n f_2$ of the two. An even term such as $x^2$ makes the second-order products at the sum and difference frequencies, $f_1 \pm f_2$; an odd term such as $x^3$ makes the third-order products at $2f_1 \pm f_2$ and $2f_2 \pm f_1$, and $2f_1 - f_2$ and $2f_2 - f_1$ land close to the notes themselves, where they are hardest to hide. `CHARACTER` sits after the 16-voice sum, so it creates cross-note intermodulation on chords, which the per-voice `FOLD` and `DRIVE` cannot. Both of its nonlinear terms, $x|x|$ and $x^3$, are odd functions (§14.2), so it makes only odd-order products ($m + n$ odd), such as $2f_1 - f_2$, and never $f_1 \pm f_2$. In a chain with a nonlinearity, filtering **before** it removes the high frequencies that would otherwise intermodulate into harsh products, while filtering **after** it tames the upper harmonics the nonlinearity has already made. NeonSynth's filter `DRIVE` is a saturating nonlinearity with first-order ADAA applied ahead of the resonance, so the harmonics it makes meet the resonant peak.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 14.3 Why three times oversampling

A cube multiplies frequencies, so a signal band-limited to B becomes one band-limited to 3B, and nothing folds at P times the sample rate when 3B ≤ P F<sub>s</sub>/2 (eq. \eqref{eq:os}). NeonSynth's up filter limits the input to 0.45 F<sub>s</sub>, so P = 3 suffices and the cubic term aliases nowhere, not even above the audio band. The x|x| term is not a polynomial and its harmonics never end, so no factor removes its aliasing completely; but they fall steeply, and at 3× only a high, and therefore weak, harmonic folds into the audio band (the worst measured alias is in §M6.6).

The two filters around the sum are one Kaiser-windowed sinc of 181 taps, whose cutoff, flatness and rejection are in §M6.6. The 2× oversampling of FOLD (§6.2) uses half-band filters, whose cutoff at a quarter of their rate makes every second coefficient zero; a 3× filter needs its cutoff at a sixth of its rate, so it has no such zeros. Instead both are polyphase: interpolation inserts two zeros after each input sample, so each of the three high-rate outputs needs only every third tap (three phases of 61, 60 and 60 taps, scaled by 3 to restore the level), and decimation keeps one high-rate sample in three, so the 181-tap dot product runs once per output sample. With the sum's 3 × 3 × 64 multiply-adds that is about 960 per sample and channel (§M6.6, §1.4).

```text
each base-rate sample x (per channel):
    x ← clamp(x, ±8);  NaN → 0
    for each of the 3 phases:
        u = up-filter phase · recent inputs            // 64 taps
        v = Σ h1·u + Σ h2·u|u| + Σ h3·u³  over 64 high-rate samples (newest first)
        keep v in the high-rate history
    wet = down filter · high-rate history (181 taps), then the 10 Hz DC blocker
    out = dry[n − 60] + MIX · (wet − dry[n − 60])
```

The sums run as eight interleaved partial sums in a fixed order, so the result is the same on every machine and compiler while the loop still vectorises; the filter taps are computed with NeonSynth's own sine and Bessel series rather than the platform's library, for the same reason.

### 14.4 Level matching, MIX and latency

**Level matching.** VolterraFilter's sets differ greatly in linear gain, so, unmatched, MIX would act mostly as a volume control. NeonSynth scales each set's three kernels by the same factor, 1 / Σ h<sub>1</sub>, so low frequencies pass at unity (`VolterraCharacters::levelScale`; the factors and why one factor for all three keeps the sets as designed are in §M6.5).

**MIX and the dry path.** The processed signal is 60 samples late (below). Mixing it with the undelayed dry signal would comb-filter, so the dry signal is taken 60 samples back from the same input history, and MIX blends two aligned signals. MIX glides over 10 ms; a CHARACTER change crossfades the kernels linearly over 10 ms, which, y being linear in the kernels, equals crossfading the two outputs for the cost of one sum. Switching the stage in or out (MIX leaving or reaching 0) crossfades over 10 ms between the undelayed input and the stage's output; on the way in the memory and the filters start from silence. A 10 Hz one-pole DC blocker on the processed path removes the offset that x|x| makes from an asymmetric wave, the input is limited to ±8 (+18 dBFS; sixteen loud voices reach about +12) so that the cube stays bounded, a NaN becomes 0, and a non-finite sum clears the memory rather than ringing on.

**Latency.** The two linear-phase filters together delay by 60 samples at the base rate, at any sample rate (eq. \eqref{eq:latency}; `VolterraStage::latencySamples`). A host compensates for a plugin's latency by playing its track earlier, but only if it is told. The processor reports 60 samples while CHARACTER's MIX is above 0 and 0 otherwise. A VST3 host may restart the plugin to take a new latency, which must not happen on the audio thread, while MIX can be automated from it; so the report is made on the message thread, in `prepareToPlay`, after a session loads and from a 10 Hz timer (`updateLatency`), within about 100 ms of MIX crossing 0. At MIX 0 the processor does not call the stage at all: no delay, no change and no cost, and every session from an earlier version renders bit for bit as before.

### 14.5 The six characters, and verified behavior

Measured by `VolterraTests` on a 220 Hz sine at 48 kHz, MIX 100%: the 3rd, 5th and 7th harmonics in dB below the fundamental at inputs of −6 and −18 dBFS, the gain at the fundamental at the same two levels, and the linear response at 100 Hz, 1, 5, 10, 15 and 20 kHz.

| CHARACTER | Kernels | H3 / H5 / H7 at −6 dBFS | at −18 dBFS | Gain −6 / −18 | Response (dB) |
|---|---|---|---|---|---|
| Analog Warmth | h<sub>1</sub> decays by 0.88 a tap (low-pass); a little x\|x\|; a negative, compressing cube | −61 / −74 / −83 | −70 / −86 / −95 | 0.0 / 0.0 | 0 / −0.5 / −5.9 / −10.9 / −14.2 / −16.8 |
| Tape Slap | slow h<sub>1</sub> (0.97 a tap: dark low-pass); soft cube with memory | −56 / −96 / −106 | −82 / −108 / −118 | −0.2 / −0.1 | −0.1 / −2.4 / −16.0 / −20.6 / −24.5 / −28.8 |
| Glass Harmonic | h<sub>1</sub> a comb, every 8th tap; a touch of both terms | −66 / −89 / −99 | −82 / −101 / −111 | −0.1 / −0.1 | −0.1 / −2.5 / −15.9 / −16.4 / −11.3 / −10.7 |
| Metallic Klang | alternating signs in all three kernels | −30 / −49 / −59 | −42 / −60 / −70 | +1.5 / +0.3 | flat (+0.6 at 20 kHz) |
| Sub Octave | strong x\|x\| with slow decay | −32 / −48 / −58 | −43 / −59 / −69 | +1.2 / +0.3 | 0 / −0.1 / −1.9 / −5.1 / −7.7 / −10.1 |
| Bitecrusher | large positive, expanding cube | −38 / −77 / −87 | −64 / −89 / −98 | +0.3 / 0.0 | 0 / 0 / −0.7 / −2.3 / −4.1 / −5.9 |

The 12 dB fall from −6 to −18 dBFS of Sub Octave's and Metallic Klang's harmonics is the x|x| law of §14.2 (6 dB per 6 dB against the fundamental, twice over); Tape Slap's and Bitecrusher's 3rd falls by about 26 dB, close to the cube's 24 dB.

- **`tests/VolterraTests.cpp`:** the six sets in VolterraFilter's order with its values; each level-matched (h<sub>1</sub> sums to 1, all three kernels scaled alike), and the vectorised sum within 2.1 × 10<sup>−6</sup> of a straight double-precision sum; the latency is 60 samples, an impulse comes out 60 samples late at MIX 100% and 50%, and with an identity kernel the output is the input 60 samples late within −94.9 dB at 1 and 15 kHz; the processor reports no latency at MIX 0, 60 samples above it (also at 96 kHz), and none again at 0; with MIX 0 a chord renders identically whatever CHARACTER is; with test kernels the cube's 3rd harmonic rises 18.06 dB and x|x|'s 3rd and 5th 12.04 dB for 6 dB more input, as predicted, with no 2nd, 4th or 5th where the formulas have none; the aliasing figures above, at 5 kHz and at 8011 Hz; a minute of loud noise, with a DC offset on one channel, through every set gives finite output with no DC; changing CHARACTER every 100 ms makes no click.
- **`tests/RealtimeSafetyTests.cpp`:** no allocation with MIX at 0, 50% and 100%. **`tests/compare_versions.py`:** sessions without CHARACTER render bit for bit as in v1.12.0.

`RenderBenchmark` (the same run as §9.4): 16 voices, 1.17% of a core; volterra 16, the same 16 notes with Analog Warmth at MIX 100%, 2.29%. The difference, about 1.1% here (0.9% in the developers' run), is the stage's own cost: it is paid once for the instrument, whatever the number of voices.

Volterra series are a standard tool for modelling weakly nonlinear systems with memory, such as loudspeakers, amplifiers and tape, and for identifying them from measurements; the diagonal (or "memory polynomial") form is the usual compromise. Outside music the memory polynomial is a standard model for linearising radio-frequency power amplifiers, where the same odd-order terms describe intermodulation between channels. Software instruments and effects offer saturation with memory, but no product's kernels are claimed to match these.

**Repository reading:** [`src/dsp/Volterra.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Volterra.h) (`VolterraCharacters`, `VolterraCore`, `VolterraStage`), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp) (`processBlock`, `updateLatency`), [`src/plugin/Parameters.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Parameters.cpp) (`characterType`, `characterMix`), [`tests/VolterraTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/VolterraTests.cpp).

## 15. Space: chorus, echo and reverb

*The mathematics of this chapter, in full: [Chapter M12](#m12-space-the-echo-the-chorus-and-the-pitch-envelope).*

Version 1.15.0 adds the first effects on the summed voices: a chorus, then an echo. Both are delay lines, one per side of the stereo pair, written with the signal and read back later; what differs is how far back they read, whether the read point moves, and whether the output goes round again. They sit after CHARACTER (Chapter 14) and the LFO's tremolo (§11.4) and before GAIN and the soft clipper (§16.2–16.3):

![The output stage. Top row: the sum of the voices, CHARACTER (Volterra, 3× oversampled, MIX), the tremolo × tr[n], the chorus (two copies at 15 ms ± DEPTH, in quadrature; out = dry + M_c(copy − dry)) and the echo (a loop of T, a division or TIME, with TONE and a clip; out = in + M_e·wet). Second row, right to left: the reverb (an eight-line FDN; out = dry + M_v·room), GAIN, the soft clipper (−6 dBFS knee, −1 dBFS max), the SCOPE tap and the audio out. Each effect is skipped while its MIX is 0; the chorus crossfades, the echo and the reverb add to the full dry sound. On a mono bus the effects run on a stereo copy and the bus gets the mean of the two sides.](images/output-stage.svg)

**Figure 15.1.** The output stage, in the order the processor runs it, with each effect's mix law (violet). *Explanatory schematic,* checked against `processBlock`, `renderOutputStage` and the effects' `process()`.

Each stage is skipped while its MIX is 0: once a fade to 0 has ended, its `isActive()` is false and the processor does not call it. With all three MIX controls at 0 the processor runs v1.14's end of the chain, GAIN and the clipper on the buffer as before, sample for sample. On a mono bus (the Standalone on a one-channel device) the effects run on a stereo copy, 512 samples at a time, followed by GAIN and the clipper, and the bus is given the mean of the two sides. The controls are on the FX page (Chapter 18).

### 15.1 Model: reading a delay line at a moving, fractional point

A delay line holds the last few thousand samples of a signal. Reading it d samples back gives x[n − d]; when d is not a whole number the value between two stored samples must be interpolated. NeonSynth's chorus and echo use the four-point, third-order Hermite (Catmull–Rom) interpolator of eq. \eqref{eq:horner} that the feedback comb chose in §13.5, for the reasons given in §M11.3, with a gain of at most 1 at every frequency and every fraction; its small loss in the treble is in the introduction to Chapter M12.

**A moving delay shifts the pitch.** Let the delay vary, y(t) = x(t − d(t)), with d in seconds. Every partial of a sound is shifted by the same ratio, 1 − d′(t) (eq. \eqref{eq:doppler}): the Doppler shift of a source moving away (d′ > 0, the pitch falls) or towards the listener (d′ < 0, it rises). The shift is a ratio, the same in cents for every partial, so the copy keeps its timbre and is only detuned. A delay that moves at a steady speed transposes; one that sweeps back and forth detunes periodically, a vibrato on the copy. The echo's glide (§15.5) and Chapter 13's comb when the pitch moves are the same effect.

### 15.2 The chorus: two swept copies and a linear crossfade

**The sweep.** Each side is copied into a delay line of its own and read back at a delay that sweeps round 15 ms by DEPTH × 10 ms, the left side's following a sine of the rate and the right side's a cosine (eq. \eqref{eq:chorusdelay}). At DEPTH 100% each copy sweeps the whole range of delays and at DEPTH 0 both hold still; RATE runs from 0.05 to 5 Hz. By §15.1 the copies are detuned, by a little under two per cent at the defaults and by nearly a third at the extremes, where the chorus is a deep vibrato (the figures are in §M12.3).

**Quadrature.** One LFO drives both sides, 90° apart, so the two sides' pitch deviations, the derivatives, are 90° apart as well: when one copy is at its sharpest or flattest the other is in tune. The two sides therefore never carry the same copy, and a mono input (the voices at WIDTH 0) comes out wider the deeper the sweep, while at DEPTH 0 the two sides stay identical. ChorusTests measures the correlation of the two sides (§M12.3).

The LFO is a unit phasor, turned every sample (eq. \eqref{eq:chorusdelay}): four multiplications in double instead of a sine and a cosine. The rotation's cosine and sine are computed again only while RATE glides, so the phase stays continuous whatever the rate does, and the phasor's length, which rounding moves slowly away from 1, is set back to 1 at the end of every block. After a reset the phase is 0, so the left copy starts at 15 ms and the right at its longest.

**The crossfade.** MIX crossfades each side from the dry signal to its copy, eq. \eqref{eq:chorusmix}. At MIX 100% the output is the two copies alone. At any MIX the output is a weighted mean of two signals with weights that sum to 1, so it is never louder, sample by sample, than the louder of the two. With the copy a delayed dry signal, the sum is a feedforward comb (§M1.9), whose peaks, notches and average power are in §M12.3: at MIX 50% the notches are complete and sweep as the delay does, the moving comb that gives a chorus its shimmer, and a broadband sound sits about 3 dB under its MIX 0 power.

An equal-power crossfade would hold that broadband power, but at the comb's peaks it would add dry and copy in phase 3 dB above the dry signal at MIX 50% (§M12.3), pushing the soft clipper harder whenever MIX moved. Julian chose the linear crossfade on 30 November 2026: the chorus is never louder than the louder input, and moving MIX never makes a step steeper than the two signals' own.

**Glides and priming.** Nothing steps: MIX glides over 20 ms, RATE over 50 ms and DEPTH over 200 ms, all as linear ramps (JUCE's `SmoothedValue`), so they end exactly on their targets. The slow DEPTH glide bounds the extra Doppler shift of a DEPTH change (§M12.3). While the stage is skipped nothing is written into its lines, which therefore hold old sound. When MIX leaves 0 again, and after `prepare` or `reset`, the lines are cleared and filled for 25 ms plus four samples with MIX held at 0, so the output is the dry signal exactly, and only then does MIX fade in: the copies never replay what was playing before the stage stopped, nor fade in from a cleared line.

### 15.3 The echo: a feedback comb many periods long

**The loop.** On each side:

![The echo's loop on one side: the input goes through a summing node into the delay line (T at the tempo, or TIME), a four-point Hermite tap, the TONE low-pass and a soft clip with its knee at −6 dBFS; that is the wet signal. The wet signal goes back, times FEEDBACK (0 to 95%), to the summing node, and on, times M_e, to the output, where it is added to the input at its own level: out = in + M_e·wet.](images/echo-loop.svg)

**Figure 15.2.** The echo, a feedback comb many periods long: the loop in red, the dry path at its own level whatever ECHO MIX is.

The dry signal passes at its own level whatever ECHO MIX is, so turning the echo on and off again renders the dry sound exactly, and MIX 100% plays the repeats at the level they have in the loop. Write g for FEEDBACK (0 to 95%) and N<sub>e</sub> = T F<sub>s</sub> for the time T in samples. With the low-pass flat and the clipper below its knee, the loop is the feedback comb of §13.5 and §M1.9, written out in eqs. \eqref{eq:echoloop} and \eqref{eq:echocomb}.

The first repeat comes at T at the input's own level (less what TONE takes), and each later one is g times the one before. The poles are those of §13.5, with peaks at the multiples of 1/T (§M12.1). What differs from Chapter 13 is the length. The comb's delay is one period of a note, so its peaks are the note's harmonics and it is heard as a pitch. An echo of a few hundred milliseconds has its peaks a few hertz apart, far too close to be heard as pitches; it is heard in time instead, as the impulse response's separate repeats. At TIME of a few milliseconds the echo is a comb again (Lab 22).

**Decay per repeat, and why it always ends.** Every element of the loop has a gain of at most 1: the Hermite tap (§15.1), the one-pole low-pass at every frequency, and the soft clip, whose output is never larger than its input and whose slope is never above 1. Every pass round the loop is therefore quieter than the one before, whatever the input and the settings, by at least the amount given in §M12.2, and any echo dies away. FEEDBACK stops at 95% for that margin.

**The tail.** After the input stops, the wet signal is under 10<sup>−6</sup> (−120 dBFS) after a bounded number of repeats, which `Echo::tailSeconds` counts (eq. \eqref{eq:echotail}, with the examples in §M12.2); T, while SYNC is on, is taken at the slowest tempo, 40 BPM, so the figure holds whatever the tempo does. The processor reports to the host, as its tail (`getTailLengthSeconds`), RELEASE plus a 5 ms fade, the feedback comb's ring while → DELAY is on, and, while ECHO MIX is above 0, `tailSeconds` for the current settings, so a host rendering offline keeps the repeats; since v1.15.1 it adds the reverb's tail too (§15.9). Since v1.16.1 the echo's figure is for what the loop holds now: the stage keeps an envelope of its content (its largest level, falling by FEEDBACK per delay), counts the repeats from that level instead of from the ceiling, $\lceil \ln(10^{-6}/\text{level}) / \ln g \rceil$, and reports nothing once the level is under −120 dBFS, so a finished echo no longer holds the host for up to 819 s; eq. \eqref{eq:echotail} remains the bound, reported before any audio has been processed. The plan capped the reported tail at 10 s; Julian replaced the cap with the formula on 30 November 2026, because at 95% a 10 s tail covers only the shortest echoes (§M12.2; EchoTests).

**PING-PONG.** With PING-PONG on the two sides are summed to mono, their mean, into the left line; the left line's repeats feed the right line, and the right line's feed the left (§M12.1). The first repeat is on the left, the second on the right, and so on, each g times the last. Turning PING-PONG on or off crossfades the routing over 20 ms.

> **Theory & Intuition — Delay Perception: Comb Pitch, Chorus, and Echo**
>
> The same delay structure produces three distinct perceptual regimes, depending on the delay's length:
>
> - **Short delays (a few milliseconds):** Uniformly spaced peaks and notches impose a discernible **resonant pitch**, like a variable-length tube (especially with feedback). This is why NeonSynth's `→ DELAY` comb rings at the note's pitch, and why `ECHO` turns into a metallic comb at `TIME` 2–5 ms (500 Hz at 2 ms, 200 Hz at 5 ms; Lab 22).
> - **Medium delays (roughly 5–30 ms):** The copy is no longer heard as a comb but is not yet a separate event, and the sound thickens into the ensemble feel of **chorus**. NeonSynth's chorus sweeps 5 to 25 ms.
> - **Long delays ($\ge 40\text{ ms}$ in rooms; $100\text{ ms}+$ in effects):** The delay crosses the echo threshold and is heard as discrete **repeats in time**.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 15.4 The low-pass and the clipper inside the loop

**TONE.** Each pass goes through a one-pole low-pass, y += (1 − a)(x − y) with a = e<sup>−2π TONE / F<sub>s</sub></sup> (TONE 500 Hz to 20 kHz), so repeat m has passed through it m times and is darker than the one before, as on a tape or bucket-brigade echo. Its gain at frequency f multiplies g on every pass, so each frequency has its own decay, as in the Karplus–Strong comb of §13.6; the response, and what a pass costs at the default TONE and at Dub Chord's, are in §M12.1. At Dub Chord's TONE of 1.8 kHz the repeats lose their top within a few passes while the fundamentals of the chord ring on.

**The low-pass's delay is taken out.** A one-pole low-pass delays the low frequencies by its group delay at DC, which grows as TONE falls and as the sample rate rises. Left alone, each pass would add that much, and the repeats would drift later and later. The tap therefore reads N<sub>e</sub> − a/(1 − a) samples back (§M12.1), so that the loop's delay at low frequencies is N<sub>e</sub> exactly and the repeats land on whole multiples of the time asked, at any TONE and any rate. EchoTests times the first four repeats of an impulse by their first moments, which for a linear filter move by exactly its group delay at DC: at 44.1, 48, 96 and 192 kHz, for every division at 60 to 180 BPM and for TIME from 1 to 2000 ms, the worst error prints as 0.00000 samples.

**The soft clip.** The loop's clipper is the output clipper's curve (§16.3) with its own knee, 0.5 (−6 dBFS), and ceiling, 1 (0 dBFS), eq. \eqref{eq:echoclip}. Its slope is never above 1, so it bounds the repeats without adding gain. Below −6 dBFS it does nothing, and a quiet echo is linear; a loud input, or a chord that sums high, is bent on its first pass and stays bounded on every later one. From a full-scale sine at 95% the highest repeat is below the ceiling, and from bursts 12 dB over full scale it is exactly the ceiling (§M12.1).

### 15.5 Synced divisions, and the glide of the time

**The time.** With SYNC on, the time is one of nine divisions of the beat at the tempo, the host's or, without one, the Sequencer Tempo parameter (as for the LFO's SYNC, §11.1):

$$
T = \mathrm{beats} \times \frac{60}{\mathrm{BPM}},\quad \mathrm{BPM} \text{ held to } 40 \ldots 999
$$

| Division | 1/2 | 1/4. | 1/4 | 1/4T | 1/8. | 1/8 | 1/8T | 1/16. | 1/16 |
|---|---|---|---|---|---|---|---|---|---|
| Beats | 2 | 1.5 | 1 | 2/3 | 0.75 | 0.5 | 1/3 | 0.375 | 0.25 |
| At 120 BPM (ms) | 1000 | 750 | 500 | 333.3 | 375 | 250 | 166.7 | 187.5 | 125 |

A dotted value is 1.5 times the plain one and a triplet 2/3 of it, so three triplet repeats fill the time of two plain ones; a dotted 1/8 against a beat of quarters falls between the beats, the galloping pattern familiar from dub and from rock guitar. A beat is a quarter note whatever the time signature. The tempo is held to 40 BPM and above, so no echo is longer than a 1/2 note at 40 BPM, 3 s, the length of the line. With SYNC off TIME sets T directly, from 1 to 2000 ms.

**The glide.** When the tempo or the knob moves, the delay does not jump: a jump would cut each repeat in flight in two, a click. It follows its new length through a one-pole glide with a 50 ms time constant, never faster than one sample per sample (§M12.2). By §15.1 the repeats in flight are then read at a speed other than 1: while the delay shortens they rise in pitch, while it lengthens they fall, never backwards, as on a tape echo whose heads are moved; the limits and the settling times are in §M12.2. FEEDBACK, TONE and MIX glide over 20 ms (TONE multiplicatively, in equal ratios), so turning them never zippers. EchoTests sweeps TIME from 300 to 420 ms and back over 1.5 s and changes the tempo from 120 to 90 to 140 BPM: the largest steps, 0.0130 and 0.0168, stay under their limits, 1.1 times the steady sound's step times 1 + the rate limit (0.0281 and 0.0276), where a hard switch would step 0.1036 and 0.0869.

**Off and on.** Turning ECHO MIX to 0 fades the wet signal out over 20 ms, and `isActive()` stays true until the fade has ended. The lines then hold the old repeats; when MIX rises again the stage takes whatever was written before as silence and starts every glide at its target, so the old repeats do not come back. The host's `reset()` clears both lines.

### 15.6 Algorithm

```text
once per block:
    chorus.setSettings(RATE, DEPTH, MIX);   echo.setSettings(settings, BPM)
    reverb.setSettings(SIZE, DAMPING, MIX)                           (v1.15.1)
    if none is active:  GAIN, soft clipper (v1.14's code)            -- and stop here
    mono bus: copy the channel to a stereo scratch pair (512 samples at a time)
chorus, if active, each sample:
    advance the MIX, RATE, DEPTH ramps;  turn the phasor (cos θ, sin θ)
    d_L = 15 ms + width · sin θ,   d_R = 15 ms + width · cos θ
    write dry_L, dry_R;  copy = Hermite read at d (each side)
    out = dry + M_c (copy − dry)    (M_c held at 0 for 25 ms after a start)
echo, if active, each sample:
    advance the FEEDBACK, TONE, MIX, PING-PONG glides
    d ← glide towards N_e (at most 1 sample per sample)
    wet = softClip(lowpass(Hermite read at d − a/(1 − a)))   (each side)
    line_L ← (1 − pp)(in_L + g wet_L) + pp (mean(in) + g wet_R)
    line_R ← (1 − pp)(in_R + g wet_R) + pp g wet_L          (pp: PING-PONG, 0..1)
    out = in + M_e wet
reverb, if active, each sample (v1.15.1, §15.9):
    advance the SIZE (50 ms), DAMPING and MIX (20 ms) glides; every 32 samples g_i, a_r
    η_i = Hermite read of line i;  lines ← 0.35 x + A · (g_i · lowpass(η_i))
    out = dry + M_v · 0.6 · (Σ even η_i, Σ odd η_i)
then:  GAIN, soft clipper;  mono bus: the mean of the two sides
```

Nothing allocates on the audio thread. `prepareToPlay` allocates the chorus's two lines (a power of two holding 25 ms plus four samples, so an index wraps with a mask), the echo's two lines (3 s plus four samples) and the reverb's eight (each a power of two holding its longest length at the session's rate), and `reset` clears them.

### 15.7 The presets

Five presets are new in v1.15.0, and three older ones gained an effect. Analog Kick (program 41) is a sine with AMOUNT +36 and DECAY 60 ms: three octaves of pitch drop, mostly in the first 20 ms. Laser Zap (42) is a square at AMOUNT +48 and DECAY 250 ms into a 1/16 ping-pong echo at 45%. Dub Chord (43) is a short filtered chord stab into a dotted-1/8 ping-pong echo at 62% with TONE 1.8 kHz, whose repeats darken as they go. Chorused Strings (44) is a slow sawtooth through the chorus at 0.5 Hz, DEPTH 60%, MIX 50%. Pitch-Drop Tom (45) is a sine and a little noise falling an octave (AMOUNT +12, DECAY 180 ms) with a short 1/8 echo at 20%. Tubular Bells (24) gained a dotted-1/8 ping-pong echo at MIX 18%, Orchestra Hit (26) a chorus at MIX 35%, and Swelling Brass Pad (27) an ensemble chorus at MIX 45%; `tests/compare_versions.py` names these three as the presets that change on purpose.

Three presets are new in v1.15.1 (46 to 48), and all three use the reverb. Hall Pad (program 46) is a slow pad at SIZE 80%, DAMPING 30% and MIX 40%, with the highs kept bright by a low DAMPING. Damped Room Keys (47) is a short keys sound at SIZE 25%, DAMPING 70% and MIX 30%: a small room whose highs die fast. Swell Echo Wash (48) is a long wash at SIZE 90%, DAMPING 50% and MIX 35%, and its swell passes through the large room's decay.

### 15.8 Verified behavior

`tests/ChorusTests.cpp` prints, on the Linux build machine:

- **The stage alone:** MIX 0 is inactive, and RATE and DEPTH alone do not switch it on; turned back to 0 it stays active while the fade runs and is skipped once it has ended, its last samples the dry signal exactly. At DEPTH 0 and MIX 100% an impulse comes back after exactly 15.000 ms on both sides at its full height and nothing else; starting at MIX 100% the first 25 ms are the dry signal exactly; a stage switched on again over silence never replays the sound from before the stop; after `reset()` it is dry while the lines fill again.
- **Level at MIX 100%:** sines from 110 Hz to 5 kHz, a sawtooth chord and pink noise within 0.156 dB of the dry level at RATE 0.6 Hz with DEPTH 50%, 5 Hz with 100% and 1 Hz with 100% (the 5 kHz sine −0.019 dB); not gated, a 10 kHz sine at −0.27 dB and white noise at −0.89 dB, the Hermite tap's treble loss.
- **Width:** the correlations of §M12.3, falling at every step of DEPTH.
- **Every rate:** finite at the extremes at 44.1, 48, 96 and 192 kHz, DEPTH 0's delay 15 ms within a sample (14.989 ms at 44.1 kHz).
- **Through the processor:** MIX 0 with RATE 4.5 Hz and DEPTH 100% is bit-identical to the untouched session on both sides; MIX, DEPTH and RATE turned while an A4 sine sounds make no step larger than the steady settings' own (0.0145, 0.0150 and 0.0167, against 0.0147, 0.0149 and 0.0167); 16 sawtooth notes at MIX and DEPTH 100% and RATE 5 Hz are finite at every rate.

`tests/EchoTests.cpp` prints:

- **Activity:** unprepared it leaves the audio alone; MIX 0 is skipped; turned to 0 it stays active while the wet signal fades, and the old repeats do not come back when MIX rises again; a division out of the list and a tempo under 40 BPM are held to the range.
- **Timing:** the first moments of the first four repeats lie on k × T within 0.00000 samples at all four rates, for every division at 60, 97, 120 and 180 BPM and for TIME 1, 37.3, 350 and 2000 ms.
- **PING-PONG:** a mono impulse's repeats go L, R, L, R, the other side −300 dB down; off, each side echoes only itself; a left-only impulse comes back first on the left at the two sides' mean.
- **Decay** at FEEDBACK 95% and TONE 20 kHz, from full-scale and +12 dB sines and noise, with and without PING-PONG: 40 repeats, each lower than the last, the highest as in §M12.1, never above the ceiling, the 40th 19.0 to 20.3 dB down.
- **Tail:** at 95% the repeats are under −120 dBFS 13.30 s after the input at 50 ms (`tailSeconds` 13.65 s), 5.32 s at 20 ms and 192 kHz (5.46 s), and 22.16 s for a 1/16 at 180 BPM (102.38 s, counted at 40 BPM); 4.90 s at the defaults with TIME 350 ms (5.95 s). `maxTailSeconds`, 819 s, is the longest echo's `tailSeconds` and no less than any other's.
- **Clicks:** the TIME sweep, the TIME jump and the tempo changes of §15.5 within their limits; MIX, FEEDBACK, TONE and PING-PONG turned while it sounds step 0.0197, under the steady 0.0319.
- **Range:** at 192 kHz, TIME 1 ms and 2000 ms, TONE 500 Hz and 20 kHz, FEEDBACK 95% with PING-PONG and noise 18 dB over full scale: finite, the wet peak within 5 × 10<sup>−7</sup> of the ceiling; after `reset()`, 2 s of exact zeros.
- **Through the processor:** a full-velocity note into TIME 60 ms at 95% and MIX 100% is under −120 dBFS 14.16 s after note-off, and `getTailLengthSeconds()` reports 16.44 s (0.06 s with the echo off); after the host's `reset()` the next second peaks at −240 dBFS.

`tests/RealtimeSafetyTests.cpp` moves the chorus's three controls and the echo's seven through their ranges from the first block, switching each MIX off and on: `processBlock` makes no allocations and no frees over 3750 blocks. `tests/PresetTests.cpp` renders each preset it plays from the keyboard for at least its reported tail.

`RenderBenchmark` (48 kHz, 512-sample blocks) has three new loads on sculpt 16: `chorus` and `echo`, each at MIX 50% with its other defaults, and `effects`, both together (the plan's budget: 1.5 points of a core). In two runs on the shared Linux build machine, with other work running, they took 3.64 and 3.64%, 3.52 and 3.50%, and 3.84 and 3.71% of a core, against 3.79 and 3.84% for sculpt 16 alone: the effects' cost is below what those runs resolve, consistent with the few dozen operations per sample of §1.4, done once for the instrument.

The chorus is the electronic answer to the ensemble of real players slightly out of time and tune; bucket-brigade chips made it practical in the 1970s, in string machines' ensemble circuits and in the chorus built into Roland's Juno synthesizers, and the same moving delay, shorter and with feedback, is a flanger. Tape echoes moved a loop of tape past a record head and several playback heads, and their repeats darkened and wobbled with each pass; the bucket-brigade echoes that followed darkened them with the filters their clocks needed. Pigments has choruses and delays among its effects: relatives, not necessarily these sweeps, crossfades or loops. Outside music, the Doppler shift is how radar measures speed, and a delay line whose output is fed back to its input was the recirculating memory of the first stored-program computers.

**Repository reading:** [`src/dsp/Chorus.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Chorus.h) (`Chorus`, `ChorusSettings`), [`src/dsp/Echo.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Echo.h) (`Echo`, `EchoSettings`, `Echo::tailSeconds`), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp) (`updateEffects`, `echoSettings`, `renderOutputStage`), [`src/plugin/NeonSynthProcessor.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.h) (`getTailLengthSeconds`, `effectsActive`), [`src/plugin/Parameters.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Parameters.cpp) (`chorusRate` to `echoMix`), [`src/state/FactoryPresets.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/FactoryPresets.h), [`tests/ChorusTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ChorusTests.cpp), [`tests/EchoTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/EchoTests.cpp), [`tests/RenderBenchmark.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/RenderBenchmark.cpp).

### 15.9 The reverb

The reverb is a feedback delay network (FDN), the standard way to build a room from delays; its mathematics is in §M12.5. Eight delay lines run side by side. Each line's output is fed into a mix made by the Hadamard matrix of order 8, scaled by 1/√8. That matrix is orthogonal: it keeps the energy and favours no line, so the loss in the room comes from the decay gains and the low-pass, which is also why the room cannot grow (§M12.5), and the mixed signal is fed back into the inputs of all eight lines.

The line lengths are eight base delays chosen so that their echoes do not line up, each scaled by SIZE (eq. \eqref{eq:fdnsize}). Inside each loop sits a one-pole low-pass, y = (1 − a)x + a·y₋₁, whose cutoff DAMPING moves logarithmically from 18 kHz to 1.5 kHz. After the low-pass, each pass through the loop is multiplied by a decay gain chosen from the line's length, so that a line falls 60 dB in T₆₀ whatever its length, and T₆₀ follows SIZE on a logarithmic scale, from 0.4 s at SIZE 0% to 6 s at 100%.

The input is split across the lines: the even lines take the left channel and the odd lines the right, each at 0.35. The output sums the even lines into the left and the odd lines into the right, each at 0.6 (eq. \eqref{eq:fdn}). The two sides are therefore built from different lines, and the tail is stereo even from a mono input. The taps are read with the 4-point Hermite interpolator of eq. \eqref{eq:horner}. SIZE glides over 50 ms, so the taps move with it and changing the room does not click; DAMPING and MIX glide over 20 ms. The decay gains and the cutoff are recomputed every 32 samples.

MIX adds the room to the dry sound, out = dry + MIX × room, and glides linearly over 20 ms, so it never makes a step. Unlike the chorus's crossfade (§15.2) it never lowers the dry signal: MIX 50% is the full dry sound plus half the room, MIX 100% the full dry sound plus the whole room, about 6 dB under the dry (the 0.6 output scale; §M12.5 measures −6.4 dB at SIZE 50%). At MIX 0 the stage is skipped and the output is v1.15.0's, sample for sample.

The tail is the time the room needs to fall 120 dB after its input stops (eq. \eqref{eq:fdntail}), and the processor adds it to the tail it reports while MIX is above 0.

Decay is measured in the test by a least-squares fit to the late tail (§M12.5), rather than by Schroeder's backward integral, which is biased by the noise floor of a finite run.

`tests/ReverbTests.cpp` prints, on the Linux build machine:

- **Decay:** T₆₀ at SIZE 0, 50 and 100% within 10% of its target.
- **Damping:** with the input split at 3 kHz, the highs die sooner at DAMPING 100% than at 0%.
- **Tail:** after `tailSeconds()` the wet sound is under −120 dBFS at every SIZE and DAMPING.
- **Stability:** at 44.1 and 192 kHz, SIZE 100%, DAMPING 0 and MIX 100%, full-scale noise gives finite output, and the level falls below −60 dB over the last half second of a 10 s run.
- **Stereo:** a left impulse reaches the right side, independent noise on the two sides stays uncorrelated, and the wet sound sits under the dry at MIX 100%.
- **Feedback matrix:** the Hadamard transform keeps energy.
- **Clicks:** MIX and SIZE moved over noise step no more than the 1.5 times the steady sound's step that is allowed.
- **Through the processor:** the three parameters exist, and `getTailLengthSeconds()` includes the room at MIX above 0.

The figures measured are in §M12.5.

> **Theory & Intuition — Room Acoustics: Echo Density and Moorer's Loop**
>
> Real reverberation is not a fixed-interval echo. Once the **echo density** rises to roughly a thousand reflections per second (Schroeder's classic rule of thumb), the ear stops hearing individual reflections and fuses them into a smooth decay tail. Delay lengths that share no common factors keep the reflections from lining up, which prevents periodic, metallic **flutter echoes**, and a **low-pass filter inside each feedback loop** (as in Moorer's reverberator) models the absorption of high frequencies by air and room surfaces. NeonSynth's eight-line Hadamard FDN has base lengths from 29.7 to 67.1 ms, scaled by 0.6 to 1.4 with SIZE, and a one-pole low-pass in each line (18 kHz down to 1.5 kHz with DAMPING), so the highs die away faster than the lows as the tail decays.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

## 16. Stereo and output protection

### 16.1 Pitch-dependent pan

A pan law maps position to channel gains. Constant-power laws keep their squared sum constant.

$$
\begin{gathered}
q = \mathrm{width} \times \operatorname{clamp}\!\left(\frac{\mathrm{note} - 60}{24},\, -1,\, 1\right),\quad \mathrm{angle} = \frac{\pi (q + 1)}{4} \\
\mathrm{leftGain} = \sqrt{2}\cos(\mathrm{angle}),\quad \mathrm{rightGain} = \sqrt{2}\sin(\mathrm{angle})
\end{gathered}
$$

The normalization gives unity per channel at center; hard-pan channel gain is greater than centered per-channel gain. MIDI 60 stays centered. Width distributes notes, not delayed copies. The pan follows the note number, so pitch bend and vibrato do not move a voice in the stereo field.

Pigments' keyboard/pan modulation supports related patches, not necessarily this exact preset mapping. The mathematical connection outside music is normalized vector weighting; no non-musical use of the keyboard-specific mapping is claimed.

> **Theory & Intuition — Spatial Hearing: ITD, ILD, and the Precedence Effect**
>
> Human horizontal localization relies on two primary cues: the **Interaural Time Difference (ITD)**, used below roughly 1.6 kHz on the waveform's fine structure and reaching about 0.65 ms, and the **Interaural Level Difference (ILD)**, caused by head shadowing at higher frequencies and reaching about 20 dB. Under the **precedence effect**, when a second copy of a sound arrives between about 1 ms after the first and the echo threshold (a few milliseconds for clicks, some tens of milliseconds for music), the two fuse into a single perceived event located at the earlier arrival. NeonSynth's pitch-based pan (STEREO WIDTH, which pans notes by pitch up to hard left or right two octaves from middle C) works by level difference between the channels. Its chorus sweeps two copies around 15 ms (5 to 25 ms in all), well below the echo threshold, and the two quadrature copies widen the sound without splitting into separate echoes.
>
> *Background reading: J. D. Reiss and A. P. McPherson, Audio Effects: Theory, Implementation and Application (CRC Press, 2015).*

### 16.2 Gain and decibels

Decibels express ratios logarithmically:

$$
\mathrm{dB} = 20 \log_{10}\!\left(\frac{\mathrm{amplitude}}{\mathrm{reference}}\right),\quad \mathrm{amplitudeGain} = 10^{\mathrm{dB} / 20}
$$

dBFS references digital full scale. Headroom is the margin below a selected maximum. Summed voices can exceed that maximum even when each is individually safe.

Since v1.9.0 the summed voices pass through the tremolo gain tr[n] (§11.4) before the output gain G (the GAIN fader, −48 to +6 dB, smoothed over 20 ms) and the soft clipper:

$$
y[n] = \operatorname{softClip}\!\left(G[n] \times E\!\left(\mathrm{tr} \times C\!\left(\sum_{\mathrm{voices}} v\right)\right)[n]\right)
$$

Because tr[n] ≤ 1, the tremolo can only lower the level reaching the clipper. C is CHARACTER (Chapter 14, v1.13.0), which acts on the sum before both; at its MIX 0 it is not run, C is the identity, and the equation is v1.9.0's. Its level matching keeps low frequencies at unity, but its harmonics and its level-dependent gain (up to +1.5 dB at −6 dBFS for Metallic Klang) can raise peaks a little before the clipper. E is the chorus followed by the echo (Chapter 15, v1.15.0) and the reverb (§15.9, v1.15.1), the identity while all three MIX controls are 0. The chorus never raises a sample above the louder of its dry signal and its copy (§15.2); the echo adds its repeats to the dry signal, so a chord into a loud echo can reach the clipper where the dry chord did not (its own clip bounds each side's repeats at 0 dBFS, §15.4), and the reverb likewise adds its room to the undiminished dry signal (§15.9).

### 16.3 Soft clipping

Soft clipping bends large amplitudes toward a ceiling. The knee is where the curve begins departing from lower-level behavior.

NeonSynth passes magnitudes below the knee a = 0.50118723 (−6 dBFS) unchanged and approaches the ceiling b = 0.89125094 (−1 dBFS). With normalized excursion ζ = min((|x| − a) / (b − a), 3):

$$
\Phi(\zeta) = \frac{\zeta\,(27 + \zeta^2)}{27 + 9\zeta^2},\quad y = \operatorname{sign}(x)\left[a + (b - a)\,\Phi(\zeta)\right]
$$

Because ζ is capped at 3 (corresponding to an input level of roughly +4.5 dBFS), where Φ(3) = 1 and Φ′(3) = 0, the transfer curve reaches zero slope smoothly and stays completely flat above +4.5 dBFS. On MSVC, evaluating this rational polynomial takes approximately 4 ns per clipped sample, compared to roughly 16 ns for `std::tanh`.

There is no lookahead or time-varying detector, so it avoids compressor-style pumping but introduces harmonic distortion. It is not oversampled here.

A sample peak is the largest stored value. True peak concerns reconstructed values between samples; the ceiling is not a true-peak guarantee or hearing-safety guarantee. Other synths offer nonlinear shaping, but no exact proprietary match to this protective curve is asserted. Bounded nonlinear maps have broad mathematical uses; this precise curve's non-musical deployment is not established.

**Repository reading:** voice panning in [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp) (`notePan`, set at each note) and [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h) (`updatePanGains`), `applyAmplitude` in [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h), `softClip` in [`src/plugin/NeonSynthProcessor.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.h), and the end of the chain since v1.15.0, `renderOutputStage` in [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp).

## 17. Sequencing

*The mathematics of this chapter, in full: [Chapter M13](#m13-glide-the-internal-clock-and-bar-length) and [Chapter M14](#m14-chance-the-play-count-of-a-step).*

### 17.1 Steps on samples

Sample-accurate timing places an event at a specified sample rather than a block boundary. It does not require the waveform to become immediately nonzero there.

$$
\begin{gathered}
\mathrm{samplesPerBeat} = \frac{60 F_s}{\mathrm{BPM}},\quad \mathrm{stepBeat}[k] = k \cdot \mathrm{stepLength} + \left(\text{odd } k \;?\; 0.5 \cdot \mathrm{swing} \cdot \mathrm{stepLength} \;:\; 0\right) \\
\mathrm{offset} = \left\lceil (\mathrm{stepBeat} - \mathrm{blockStartBeat}) \times \mathrm{samplesPerBeat} \right\rceil
\end{gathered}
$$

Swing delays alternating events. Gate sets note duration relative to nominal step length, not each alternating swung interval.

The sequencer emits MIDI, not audio. Voice rendering splits at event positions. Keyboard messages use channel 1; sequencer notes use channel 16, avoiding same-pitch note-off interference. Layer, Replace, and Transpose determine keyboard interaction.

Pitch bend and the mod wheel are not routed by channel. The modulation stage reads them from the block's incoming MIDI, on any channel, before the synth renders, and its pitch ratio reaches every sounding voice. A bend therefore reaches the sequencer's notes on channel 16 just as it reaches keyboard notes; holding a key in Transpose mode and bending bends the whole pattern. The voices ignore JUCE's per-channel `pitchWheelMoved()` and `controllerMoved()` calls.

Small transport discrepancies are tolerated while true jumps release pending notes. A tempo or beat position that is not a finite number, whether from a damaged session or a host, counts as stopped (since v1.10.1): the step loop advances by a step length worked out from the tempo, and would never finish on NaN. Accuracy is limited by transport information supplied for the block; it is not perfect knowledge of arbitrary within-block tempo changes. The LFO's SYNC follows the same transport (§11.1).

### 17.2 LENGTH: a polymeter against the bar

Since v1.11.0 the pattern repeats after L<sub>p</sub> steps, 1 to 16 (LENGTH; 16, the default, plays as before). Step k of the song plays pattern step

$$
\mathrm{index}[k] = k \bmod L_p
$$

while its time, and its swing, still come from k itself. Both facts matter. The index is derived from the song position, not counted, so a pattern stays in place after a loop or a locate and a LENGTH change takes effect at the next step without drift, like the timing of §17.1. Swing follows the beat grid, not the pattern: at an odd length a given pattern step is swung on one pass and straight on the next.

A pattern of L<sub>p</sub> steps over bars of 16 is a polymeter. The two cycles realign after the least common multiple of L<sub>p</sub> and 16 steps (eq. \eqref{eq:polymeter}), and the pattern and the swing pair after lcm(L<sub>p</sub>, 2) (§M13.4). That is why short odd lengths make a figure that seems to turn over against the beat for a long time before it comes home. The steps beyond the length keep their contents, so making a pattern longer again brings them back.

### 17.3 TIE and SLIDE: two timing rules

Each step carries two more flags, stored in the same 32-bit atomic word as its on, note, and velocity (bits 17 and 18), so the editor can change them while the audio thread reads them. Absent flags, as in every session saved before v1.11.0, mean off.

A **tie** holds the step's note into the next step, which sends no note-on of its own: its on, note, and velocity are ignored while the tie holds over it. The note-off moves to gate × step length after the start of the last step in the tie. For a run tied from step j to step j + m:

$$
\mathrm{noteOff} = \mathrm{start}[j + m] + \mathrm{gate} \times \mathrm{stepLength} \times \mathrm{samplesPerBeat}
$$

so a tie over one step at gate 50% sounds for one and a half steps, and over two steps for two and a half. A **slide** also holds the note into the next step, but there the next step's note starts and the held one ends on the same sample, marked with CC 68 so that the voice glides instead of retriggering (the contract of §11.7).

Both are rules about the gap after a step, and a few cases complete them:

- The held note lasts until the next step that fires, however long that is: swing, or a change of tempo or rate meanwhile, does not cut it short or leave it hanging.
- A slide onto the same pitch is a tie (no note-on). A slide onto a step that is off ends the held note at that step's start, a full-length note. A step with both flags is a tie, and the step the tie ends on may slide.
- A tie on the last step of the length ties round into the first.
- With triggers disabled (Transpose with no key held) a held note ends at the next step; stopping, a jump in time, or switching the sequencer off releases everything at once.

Without ties and slides the sequencer's carry state stays empty and every step is played exactly as in v1.10.1.

### 17.4 The scale lock: nearest-member snapping

A scale on a key is a set of pitch classes. NeonSynth stores each of its 13 scales (Off, the seven diatonic modes, harmonic minor, the two pentatonics, blues, and whole tone) as a 12-bit mask, bit i set when the note i semitones above the key belongs:

$$
\operatorname{degree}(n) = (n - \mathrm{key}) \bmod 12,\quad n \in S \;\Leftrightarrow\; \text{bit } \operatorname{degree}(n) \text{ of } \operatorname{mask}(\mathrm{scale}) \text{ is set}
$$

Snapping a note n is quantisation onto the set S of member notes within 0 to 127:

$$
\operatorname{snap}(n) = \text{the } m \in S \text{ that minimises } |m - n|; \text{ of two at the same distance, the lower}
$$

The search tries distances d = 1, 2, …, 11, the note below before the note above, so the tie-break is part of the order and costs nothing. It matters more than it looks: in a seven-note diatonic scale the largest gap between members is two semitones, so every note outside the scale lies exactly halfway between two members and the tie-break decides every time (C♯ snaps to C and F♯ to F in C major). In whole tone every non-member is a tie. Where a scale has a gap of three semitones (harmonic minor, the pentatonics, blues), the two notes inside that gap each have one nearer neighbour, so no tie arises there. In general the snap moves a note by at most ⌊g / 2⌋ semitones, with g the scale's largest gap. Rounding half down is a convention, like rounding half to even in arithmetic; what matters is that it is fixed, so the same input always lands on the same note.

Two variants serve the editor. A snap with a direction looks only at or above (or at or below) the note, and dragging a step or turning the wheel moves it by whole scale degrees with them, so a drag upwards never falls back below where it began. Near 0 or 127, when there is no member that way, the search turns round. The lock snaps a note when it is set (dragging, the wheel, ENTER, randomise). Up to v1.12.0 that was all it did: notes already stored were never changed, so choosing a scale and then Off again gave the pattern back untouched. Each snap is O(12), on the message thread.

**The scale fill (v1.13.0).** Choosing a SCALE or a KEY in the menus now also writes the scale into the pattern. Starting from the key's root in octave 3 (C3 = MIDI 48, so 48 + key), each of the 16 steps takes the next member of the scale, on up through the octaves as needed:

$$
\begin{gathered}
\mathrm{note}_0 = \text{the first member at or above } 48 + \mathrm{key}, \\
\mathrm{note}_{k+1} = \text{the first member above } \mathrm{note}_k,\quad k = 0 \ldots 15
\end{gathered}
$$

C major fills C3 D3 E3 F3 G3 A3 B3 C4 … B4 C5 D5; a five-note scale covers three octaves and ends on the root of the fourth (C6 in C). All 16 steps are filled, whatever LENGTH is, and only the notes change: each step keeps its on/off, velocity, tie and slide (`PatternTools::fillWithScale`). The fill is one level of UNDO, so the old notes come back with one click; choosing Off, or a pick that leaves every note where it was, records nothing. So the sentence "notes already stored are never changed" no longer holds for a pick in the menus. It still holds for a scale or key set any other way: by host automation, by loading a session or by a preset. The fill answers only a pick the user makes in the menu (the row's `fillPatternWithScale`), so a session made with v1.12.0 loads with its notes exactly as they were.

### 17.5 Pattern tools and randomise

The TOOLS menu holds pure functions on the first L<sub>p</sub> steps of a pattern, run on the message thread with a 32-level undo of whole-pattern snapshots (`PatternHistory`). Shifting is rotation in the cyclic group of L<sub>p</sub> steps. Octave up or down transposes every note by 12, or changes nothing if any note would leave 0 to 127, so that up then down always gives the pattern back. Reverse maps step i to step L<sub>p</sub> − 1 − i; because ties and slides belong to the gap after their step, the flag of the gap between steps i and i + 1 moves to the gap between the two mirrored steps, and the wrap-around gap stays where it is. Clear turns steps off but keeps their notes.

Randomise draws a new pattern in the current scale: each step is on with probability 3/4, takes a note uniformly from the scale's members between MIDI 48 + key and 60 + key inclusive (C3 to C4 in C, with middle C as C4), and a velocity uniform in 64 to 127; ties and slides are cleared. Because both ends of that range are the key note, the key's pitch class is twice as likely as any other degree, which gives random lines a tonal centre.

The generator is JUCE's `Random`, a 48-bit linear congruential generator (eq. \eqref{eq:lcg}). The low bits of an LCG cycle with short periods, so taking the top 32 bits and reducing the range by a multiply and a shift, rather than a remainder, uses only its good bits; the bound on each outcome's probability is in §M14.3. It is not the xorshift generator of the Random source (Chapter 3) and the grain cloud, which run on the audio thread per sample; here a few dozen draws happen per click. Each click seeds a new generator from the system's random source, so every click gives a new pattern, but the function itself is deterministic: the same seed always gives the same pattern, which is what `tests/StepSequencerTests.cpp` checks.

### 17.6 Step entry

ENTER writes played notes into the pattern from a clicked step onwards: each note sets the step on, snaps its note to the scale lock, and stores the played velocity as the step's accent; ties and slides stay. The audio thread only queues the notes (a lock-free FIFO, `pushEnteredNote`); the pattern is written on the message thread. Writing the last step of the length ends the entry.

### 17.7 The internal clock: a product, not a sum

Without a host transport (the Standalone, or SYNC off) the sequencer runs on its own clock at TEMPO. Up to v1.10.1 that clock summed each block's duration in beats, one rounded addition per block (eq. \eqref{eq:clocksum}). Since v1.11.0 it counts samples s since the last tempo change (an exact 64-bit integer) and works the beat out in one expression, the origin plus s × BPM / (60 F<sub>s</sub>) (eq. \eqref{eq:clockprod}).

The difference is in how rounding errors accumulate, and §M13.2 has the bounds: the running sum's error grows with the number of blocks as well as with the position, while the product makes a fixed handful of roundings whatever the number of blocks is. With one-sample blocks the sum's error at a step on sample 216,000 at 192 kHz and 120 BPM exceeds the tolerance in the step offset of §17.1, and `tests/SweepTests.cpp` found exactly that: the step fired one sample late, so the same song rendered differently under different block sizes. With the product the error at the same point is some five orders smaller.

The product still grows with position, but only to the floor that the sequencer's own subtraction stepBeat − blockStart already has for any clock, a host's included (§M13.2). Each tempo change folds the position so far into beat<sub>origin</sub> and adds one more rounding, so the error grows with the number of tempo changes, not with the number of blocks. The same reasoning is why §17.1 derives each step's position from the transport instead of accumulating step lengths, and why the grain engine of Chapter 8 steps in exact 32.32 integers.

Pigments, S-1, and MicroFreak offer sequencer relatives, including pattern lengths, ties, slides, and scale quantisation. Outside synthesis, the shared abstraction is timestamped scheduling against a reference clock, and the sum-versus-product lesson is a classic of numerical analysis: a simulation that advances time by repeatedly adding dt drifts, where one that computes t = n × dt does not.

### 17.8 Chance: pseudo-random numbers with a seed (v1.16.5)

Each step has a chance c, 0 to 100, that it plays. Each time a step that is on and below 100 comes round, the sequencer takes a number d from 0 to 99 and plays the step if d < c, so a step plays with probability c/100, and a step at 100 or off takes no number. A computer gives numbers by a rule, and the rule is why the result can be repeated.

**A xorshift generator.** The state is one 64-bit word x. A draw updates it by three shifts, each followed by an exclusive-or with the word it came from (eq. \eqref{eq:xorshift}): one word and a handful of instructions, which is why it can run on the audio thread. Its period, the zero seed it must avoid and the reduction of a draw to 0..99 are in §M14.3. It is the generator of the Random source and the grain cloud (Chapters 3 and 8), and not the 48-bit LCG that randomise draws from (§17.5), which is seeded from the system for each click.

**Seeding.** Whenever playback starts or the transport jumps (the position is not where the last block ended, within a small tolerance), `StepSequencer::ChanceGenerator::seed` takes the transport's position in samples and mixes it with a constant through SplitMix64 (eq. \eqref{eq:seed}), so that starts one sample apart give streams that have nothing to do with each other (§M14.3).

**Why from the transport's position.** Three choices were open, and two have a fault.

- **Seed from the clock or the system.** Every run differs, and a bounce cannot be made again. A random pattern that cannot be repeated cannot be mixed, because the take you chose is gone.
- **Seed from a constant.** Every start gives the same stream, which is repeatable and always the same: stop and start again, and the pattern plays as if the start button were a reset. Within a pass the cycles still differ, since the generator carries on from one pattern cycle to the next.
- **Seed from the start position.** A render from the same position repeats exactly, whatever the buffer size, because the generator advances once per step in step order and never once per block; a different start position gives a different stream. In a DAW that loops a region, the jump at the end of the loop reseeds from the loop's start, so every pass of the loop is the same, as a bounce of the loop would be. A bounce is the same each time.

**One consequence.** Steps at 100 take no number, so the stream is consumed only by steps below 100. Changing one step's chance from 50 to 100 removes its draw from the stream, and every later draw moves up one place: a different step may now play at the places after it. The pattern's other steps keep their chances; only which random numbers they meet changes.

How close a step's play rate comes to c/100 over n cycles, and why the project's test uses 10,000 cycles and a bound of 1.5 points, is binomial arithmetic: see [Chapter M14](#m14-chance-the-play-count-of-a-step).

**Repository reading:** [`src/sequencer/StepSequencer.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/sequencer/StepSequencer.h) (`StepSequencer`, `PatternTools`, `PatternHistory`, `NoteEntry`), [`src/sequencer/StepSequencer.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/sequencer/StepSequencer.cpp) (`StepSequencer::process`, `scaleMask`, `snapToScale`, `moveInScale`), [`src/plugin/MidiRouter.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.cpp) MIDI routing and internal clock (`buildPlayMidi`), [`src/plugin/MidiRouter.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.h) (`internalBeatAt`), [`src/gui/PatternRow.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/PatternRow.h) and [`src/gui/PatternRow.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/PatternRow.cpp) (the row's menus and their wiring, `fillPatternWithScale`), `Modulation::handleMidi` in [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h), [`tests/StepSequencerTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/StepSequencerTests.cpp), [`tests/SweepTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/SweepTests.cpp).

### 17.9 CHORD and CHORD STEPS (v1.16.2, v1.17.0)

CHORD changes which notes start, not how a voice sounds. With a type chosen (the menu in the SEQUENCER panel's pattern row: Off, Diatonic, Major triad, Minor triad, Dim triad, Aug triad, Sus2, Sus4, Dom 7, Major 7, Minor 7, Min7b5, Dim 7, Add 9; the labels were Major, Minor, Dim, Aug, 7, Maj7, Min7, Dim7 and Add9 until v1.18.2, which changed the text only, not the stored index of any choice), one keyboard key plays the chord built on it: fixed intervals above the root (Major triad 0, 4, 7; Major 7 0, 4, 7, 11; Add 9 0, 4, 7, 14), or, for Diatonic, the root and the scale notes two and four degrees above it in KEY and SCALE (the major scale on KEY with SCALE Off), so the triad follows the key. Notes above 127 are left out. The newest key wins: a key down releases the chord that sounds and plays its own, and letting go of it ends the chord. With fewer VOICES than the chord has notes, the top notes are dropped and the header says so; HOLD holds the chord, and GLIDE slides each note from its counterpart in the last chord. CHORD acts on the keyboard in Layer mode or with the sequencer off. CHORD STEPS (the STEPS button beside the menu, v1.17.0) makes every sequencer step and step key a root too; a pitch two neighbouring chords share is ended only when the last chord holding it ends, and a slide moves each voice to its counterpart in the next chord. The chord is built in `MidiRouter` before the synth sees the notes, so it costs only the extra voices (`chord maj7`: 0.5% of a core for one four-note chord, `docs/DEVELOPMENT.md`).

**Scale-only chords (v1.18.2).** Only Diatonic reads KEY and SCALE to choose its notes; with a fixed type and SCALE on, `MidiRouter` asks `Harmony::fits` whether every note of the chord is in the scale (`StepSequencer::scaleMask`, a 12-bit mask), and if one is not the key or step plays nothing: no note is sent to the synth, and the chord is published to the header with a `silent` flag so the line can say why. Diatonic always fits, and SCALE Off asks nothing, so only a fixed CHORD with SCALE on sounds different from before; a step's or step key's silence is remembered per root, so its note-off ends nothing that never began. The check is a mask test over at most four notes, allocates nothing, and runs on the audio thread.

**Naming (v1.18.2).** The header's words and the voice lights' note names come from the same pure functions in `Harmony.h`, run on the message thread. `Harmony::identify` takes the pitch-class set of the notes (the held keys, which `MidiRouter::getHeldKeys` publishes as two 64-bit masks once per block, when CHORD is Off) and compares it with the interval set of each CHORD type: the lowest note's pitch class is tried as the root first, then the others from the bottom up, and the first type in the menu's order that matches wins, so C E G A reads Am7/C (a slash chord, bass not the root) because there is no 6 type. Clusters, one or two notes and five or more different pitch classes have no name. `Harmony::spell` writes a pitch class with flats when the scale's parent major (KEY plus a fixed offset per mode: Dorian +10, Phrygian +8, Lydian +7, Mixolydian +5, Natural and Harmonic minor +3, Locrian +1) is F, B♭, E♭, A♭ or D♭, and with sharps otherwise (Whole tone has no parent major and uses sharps; SCALE Off reads KEY as a major key); the KEY menu keeps the parameter's own sharp names, so the header can say "Bb Major" while KEY says A#. `Harmony::roman` gives the root's degree in a seven-note scale, upper case for a major third and lower for a minor one, with ° ø + and the seventh's figure. `Harmony::scaleCanMake` says whether some root of the scale makes a type with every note inside it, which is what greys the CHORD menu's entries. FIND (`ScaleFinder::scalesWith`) is the same `fits` test run over all 144 pairs of KEY and the twelve scales for the pitch classes held: one note fits 78 of them, a major triad 25 or 26.

**Repository reading:** [`src/plugin/Chord.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Chord.h) (`Chord::intervals`, `Chord::build`), [`src/plugin/MidiRouter.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.h) and [`src/plugin/MidiRouter.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.cpp) (`chordKeyDown`, `chordKeyUp`, `StepChords`), [`src/plugin/Harmony.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Harmony.h) (`identify`, `spell`, `roman`, `fits`, `scaleCanMake`), [`src/gui/HarmonyText.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/HarmonyText.cpp) (the header line), [`src/gui/ScaleFinder.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/ScaleFinder.cpp) (FIND), [`tests/ChordTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ChordTests.cpp).

### 17.10 Arpeggios: a chord spread in time (v1.18.3)

A chord sounds its notes together; an arpeggio sounds them one after another, and the ear still groups them into the same harmony. What changes is what meets what. Notes that sound together add in the sum, where CHARACTER and the soft clipper make intermodulation products from them; notes in turn reach those stages one at a time, except where a release, an echo or the reverb overlaps them. ARP changes only which note starts when: nothing in the voice changes.

**Pool and order.** The pool is the held keys, at most 16 (with CHORD on, the newest key's chord), repeated over ARP OCT octaves. With n different pitches over m octaves and N = nm, counting the steps that fire as i = 0, 1, 2, ..., Up plays entry i mod N of the rising list and Down the same list from the top. Up-Down and Down-Up do not repeat the end notes, so their period is 2N - 2 for N above 1. These formulas describe a pool that does not change; when it does, the arpeggiator continues from the last note played and does not restart. As played keeps press order, and Random draws from a seeded xorshift generator (§17.8 describes the method), so a render from the same start repeats.

**Rhythm against pitch.** The pattern supplies time and the pool supplies pitch, and only a step that fires advances the pool; a rest, a skipped step and a step tied into do not. The two cycles therefore run against each other. If K steps fire on each pass and the pitch order has period P, the pairing of steps and notes comes round after P / gcd(K, P) passes. The default pattern has K = 12 (steps 2, 6, 10 and 14 are off): three notes going Up realign on every pass, five notes only after five passes.

**Exact sample placement, in order.** A step's sample offset is the one of §17.1, computed from the transport in every block and never accumulated. The keys now decide what a step plays, so key events and steps are applied in sample order inside the block: a key pressed one sample before a step is in that step's pool, whether the two fall in one block or in two. Applying all of a block's keys first, or all of its steps first, would give results that depend on the buffer size. With the random draws taken once per note played, never once per block, the output is the same at any block size.

**The clock.** With RUN off the arpeggiator's clock runs only while the pool is not empty. With SYNC on and the host stopped, or no host transport, beat 0 is the sample of the first key, at the host's tempo if it gives one and at TEMPO otherwise; when the transport starts, the next step moves to the host's grid and the sounding note finishes its gate. While ARP runs on its own clock (no playing host to follow, or SYNC off), a key press reseeds neither the chance draws nor Random: both go on from where they were, so each press can bring different steps (§17.8 describes the seeding of chance). The exception is SYNC off while the host is playing, when both are seeded from the host's position at that key, so a render from the same place repeats. NeonSynth has no MIDI output, so these notes exist only inside the plug-in.

**Repository reading:** [`src/sequencer/Arpeggiator.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/sequencer/Arpeggiator.h) (the pool, the orders and the draw), [`src/plugin/MidiRouter.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiRouter.cpp) (keys and steps in sample order), [`tests/ArpRuleTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ArpRuleTests.cpp) and [`tests/ArpTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ArpTests.cpp).

## 18. Displays and measurement

| Display | Represents |
|---|---|
| SHAPE | Ideal cycle after CHOP/Fold, omitting noise, the ring modulator and FM; CHOP's steps shaded to their drawn depths (v1.13.0); dimmed to 35% while HEARD shows |
| HEARD (SHAPE strip, v1.17.3) | One measured cycle of the lowest sounding Oscillator or Random voice, after RING, the amp envelope, DRIVE, the filter and AT → AMP, before the pan, at the built cycle's scale; about 30 times a second, with fading copies of the last cycles (below) |
| Scope | Recent rendered output, captioned "OUTPUT: all voices, after CHARACTER, FX and GAIN" |
| Spectrum | Finite analysis of rendered output; with NAIVE, folded harmonics marked in red (v1.12.0); with the ring or FM on, the carrier as a dashed line, and with the ring on the Oscillator, its products folded from above Nyquist in red (v1.13.0) |
| Filter overlay | Calculated response from the knob settings, without envelope, velocity, or LFO modulation (auto-scaled up to 30 dB for high resonance) |
| LFO view | One cycle of the LFO shape with a dot at the current phase; dimmed while all three depths are 0 |
| Bend and wheel bars | The controllers' smoothed positions, read once per block |
| Voice lights | Sounding voices, each lit light naming its voice's note (C4 = MIDI 60; v1.13.0); clicking a light sets the Voices limit |
| Loop picture (FEEDBACK page, v1.14.0) | The voice's chain, OSC → CHOP → NOISE → FOLD → AMP → + → DRIVE → FILTER → tap → PAN, with the three returns from the tap, each lit by its amount and dashed at 0, and the delay's box showing TUNE × the note's period; → PITCH and → FOLD drawn dashed and dim on Sample and Granular. It draws the settings, not the signal |
| Pitch-envelope picture (ENVELOPE panel's PITCH tab, v1.15.0) | The drop AMOUNT · e<sup>−t ln 1000 / DECAY</sup> from the note's start to DECAY, on a time axis that ends at DECAY, so the curve keeps its shape; its height follows \|AMOUNT\| (at least 12 semitones). Its two points can be dragged: the square one moves AMOUNT, the round one DECAY |
| Chorus picture (FX page, v1.15.0) | The two copies' delays over four seconds, the left solid and the right dashed, swinging between 5 and 25 ms around 15 ms, 90° apart |
| Echo picture (FX page, v1.15.0) | One bar per repeat on a 48 dB scale, each FEEDBACK times the last and a little darker for TONE; left repeats point up and right ones down, alternating with PING-PONG. It draws the settings, not the signal |
| Reverb picture (FX page, v1.15.1) | The decay in dB over 3 s: the lows a solid line falling 60 dB in T₆₀(SIZE), the highs a dashed one 1 + 4 × DAMPING times sooner (a sketch's rule, not the filter's). It draws the settings |
| Pressure bar and picture (MODULATION panel's TOUCH tab, v1.16.2) | PRES, the last pressure received, and its last two seconds as a trace (60 points at the editor's 30 Hz) |
| Grain view and stereo field (GRAIN page, v1.16.5) | The sample with SPRAY's band around POS, up to 8 sounding grains per voice as columns their own length wide, coloured by pan, and the scan head (tagged HELD under FREEZE, or with SCAN SYNC's division); below, the field L to R with PAN SPREAD's band around the voice's pan and each grain as a dot. Dragging moves POS |
| Code panel (over the display, v1.18.0) | The C++ lines that use the control being moved, the live value as a literal, and the file and lines at the release tag (§20.7) |
| Visualizer (a window of its own, Standalone, v1.18.4) | The last 48 cycles of the wave, one a tick, as lines in perspective; smoothed and rescaled, so not a measurement (§20.11) |

Since v1.14.0 the middle row of the window is a *page*, chosen by the PLAY and FEEDBACK tabs in the header (or Ctrl+1, Ctrl+2), since v1.15.0 the FX tab (Ctrl+3) and since v1.16.5 the GRAIN tab (Ctrl+4), which dims while the source is not Granular (its controls stay live); SOURCE, the scope and spectrum, OUTPUT and the SEQUENCER stay on every page. PLAY holds the ENVELOPE (AMP, FILTER and PITCH tabs), FILTER and MODULATION panels; MODULATION has LFO and TOUCH tabs (v1.16.2), TOUCH holding the pressure bar and picture and AT → CUTOFF, AMP and VIBRATO. Velocity's routes are VEL knobs beside their destinations (v1.16.1): VEL → AMP on the ENVELOPE panel's AMP tab, FM's on the RING tab, FOLD's in SOURCE, PITCH's on the PITCH tab, FEEDBACK's on the FEEDBACK page. FEEDBACK holds six knobs, → PITCH, → FOLD, → DELAY, TUNE, VEL and LFO (LFO FEEDBACK, v1.16.5), beside the loop picture above, which the page refreshes 30 times a second and which repaints only when a setting it shows has changed. Which page is shown is view state kept with the session, never a parameter, so it cannot change a sound. The picture is a schematic of Chapter 13's loop, not a measurement: to see what the loop does, use the scope and the spectrum, where a comb shows as a row of peaks and its ring as a trace that continues after the key is released.

The FX page (v1.15.0) holds the effects of Chapter 15 in signal order, joined by arrows: CHORUS with its picture and RATE, DEPTH and MIX; ECHO with its picture, SYNC and PING-PONG, and TIME (a division menu while SYNC is on), FEEDBACK, TONE and MIX. Each box has a light in its header, lit while its MIX is above 0 and its stage runs. The third box, REVERB, holds SIZE, DAMPING and MIX (v1.15.1; in v1.15.0 it was drawn dimmed, without parameters). The PLAY page's ENVELOPE panel gained a PITCH tab beside AMP and FILTER, holding the pitch envelope's picture above and its AMOUNT and DECAY knobs (§11.9). Like the loop picture, all three pictures draw the settings: the chorus's sweep, the echo's repeats and the pitch drop as the formulas give them. The scope shows the echo's repeats as they happen, and the spectrum the chorus's moving notches on a broadband sound.

**HEARD (v1.17.3).** SHAPE draws the cycle the controls build: the ideal wave after CHOP and FOLD, a formula rather than the samples. HEARD draws what one voice actually plays. A read-only tap in the voice takes each sample after RING (at its MIX), the amp envelope and velocity, DRIVE, the filter (at its mix) and AT → AMP, before the pan and before the voices are summed, divides it by the voice gain so that a full-velocity note at full envelope is on the built cycle's ±1, and hands it to `HeardCycle` with the oscillator phase $\phi \in [0,1)$ it was read at. The samples go into 256 bins by phase, bin $k = \lfloor 256\phi \rfloor$, the strip's own x axis; when the phase wraps, each bin's mean is published as one cycle (a bin no sample fell into, at a period under 256 samples, is NaN and the view interpolates over it) through a lock-free triple buffer like CUSTOM's (Chapter 19). The processor gives the tap, once per block, to the lowest sounding Oscillator or Random voice (one held silent by AT → AMP does not count, a ringing comb tail does); a Sample or Granular note shows no HEARD line. The editor reads it at 30 Hz and keeps fading copies of the last cycles, so a ring modulator's beating smears; the line is hidden 250 ms after the last cycle arrives, and while DRAW is on. Because it is taken after the envelope and the filter, the envelope, velocity, drive and resonance show as size and shape, and feedback, FM and RING as a changed wave; because it is taken before the sum, it leaves out everything after the voice: CHARACTER, the tremolo, the effects, GAIN and the clipper, which the scope shows. The tap is given only while the strip is on screen, and it only reads: `HeardCycleTests` finds the audio bit-identical with it on and off, on every source.

**SLOW (v1.18.2).** The scope's [SLOW] draws the HEARD cycle at a pace the eye can follow, and takes nothing new from the audio thread. It asks for the same tap: `HeardWish` is one bit for each user, `shape`, `slow` and, since v1.18.4, `visualizer`, ORed in one atomic integer, and the tap runs while any of them stands. The editor's timer reads the tap once per tick, because the triple buffer has one reader, and hands the frame to the SHAPE strip, to SLOW and to the visualizer (§20.11). `SlowScopeModel` is the part with no drawing, driven by its own clock so that the tests can step it: every $1/\text{RATE}$ seconds (RATE 1 to 20) a sweep latches the newest frame and the frame it replaces becomes the ghost "before"; the beam's position is the fraction of the sweep elapsed. PAUSE stops the latching, STEP latches the next frame that arrives, and PIN keeps one frame as the ghost. A frame is a cycle sampled at 256 phase bins, so the trace is a measurement of the voice, not a drawing of the controls. With no frame for 0.5 s the model reports no note. The audio is bit-identical with the tap on and off, as for SHAPE (`SlowScopeTests`).

**Controls that are not on a page.** The preset bar holds <, a heart that marks the current preset as a favourite (v1.17.2; favourites are a file in Documents/NeonSynth, not part of a session), the name (its menu lists the favourites first, with a "Favourites only" switch for < and >), and SAVE, then [A], [B] and a copy button (A/B compare, v1.18.2, §20.8); HOLD and SCANLINES moved in that release, HOLD right of them and SCANLINES to the display's tab row. The ? button opens the user manual (in the Standalone a small menu with the recorder of §20.9, the visualizer of §20.11, the manual and the update check). [CODE] at the right of the display's tab row switches the code panel (§20.7). Right-clicking any control offers LEARN and FORGET (MIDI learn, v1.16.2): the next controller moved drives it, absolute or relative, saved with the session. The computer keyboard's step keys play the sequencer's steps, Q to I steps 1 to 8 and A to K steps 9 to 16, each its step's note at its velocity for as long as the key is held, running or not (v1.16.1); keys with Ctrl, Alt or Cmd and keys typed into a text field are left alone, and in a DAW they reach the plug-in only after a click in its window. The SEQUENCER panel's pattern row holds KEY, SCALE, CHORD and STEPS (§17.9), and the header under the voice lights names the chord that sounds.

Since v1.10.0 the scope and spectrum keep a short afterglow, like a phosphor screen: each new frame is drawn bright while the previous few fade out over about 150 ms. A trace on screen is therefore a brief history, not one instant; a sound that changes quickly (a filter sweep, the LFO) shows as a fan of fading traces, and the brightest one is the newest. Read values from the brightest trace, or wait until it settles. The level meter is drawn in blocks, fully lit up to the RMS level and half lit up to the peak, with the held peak still an exact line; the blocks change colour at −12 and −2 dBFS.

A rising zero crossing moves from negative to positive. Scope triggering near such a crossing stabilizes a periodic trace. The scope uses note frequency and min/max reduction so narrow peaks are not simply discarded when samples outnumber pixels. Since v1.9.0 the frequency each voice reports includes its pitch ratio at the end of the last block (for display only), so the trigger and SHAPE's choice of the lowest Random voice follow a bend. The trigger assumes the sound repeats at the note's period; a ring modulator at a RATIO that is not a whole number, or at a fixed HZ, makes a sound with no such period (Chapter 9), and the trace drifts however well it is triggered.

The Fourier transform represents a signal as frequency components including phase. The DFT analyzes a finite sampled block; an FFT computes that DFT efficiently. Frequency bins are its discrete analysis positions:

$$
\mathrm{binSpacing} = \frac{F_s}{N}
$$

At 48 kHz and N = 4096, spacing is about 11.72 Hz. Resolution also depends on duration, window, and component levels. A 5.5 Hz vibrato's sidebands (§11.2) are closer together than that, so a vibrating note shows as a widened peak rather than separate lines.

Spectral leakage spreads energy because a finite record does not fit the implied periodic continuation. A window lowers sidelobes, the smaller surrounding responses, while broadening the main lobe. Hann is used by the Spectrum display; the manual's waveform figure instead uses Blackman–Harris, distinct from Blackman.

Window-gain normalization compensates for attenuation of suitable sinusoidal measurements. Noise density and tonal amplitude require different interpretations. A plotted target filter curve can briefly lead the actual smoothed audio filter.

RMS is the square root of mean squared amplitude; peak is the maximum magnitude:

$$
\mathrm{RMS} = \sqrt{\frac{1}{N} \sum_{n=0}^{N-1} x[n]^2},\quad \mathrm{peak} = \max(|x[n]|)
$$

Neither fully predicts loudness. NeonSynth's clip light indicates proximity to the soft-clip ceiling, not necessarily digital overs.

FFT/windowing has major non-musical applications, including radar. Label illustrations as measured audio, actual application capture, or explanatory schematic; those are different forms of evidence.

**Repository reading:** [`src/gui/NeonStyle.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/NeonStyle.h) (including `Afterglow`), [`src/gui/SignalHistory.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SignalHistory.h), [`src/gui/ScopeView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/ScopeView.h), [`src/gui/SpectrumView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SpectrumView.h) and [`src/gui/SpectrumView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SpectrumView.cpp), [`src/gui/LevelMeter.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/LevelMeter.h), [`src/gui/AdsrView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/AdsrView.h) and [`src/gui/AdsrView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/AdsrView.cpp), [`src/gui/VoiceLights.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/VoiceLights.h), [`src/gui/ShapeView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/ShapeView.h) and [`src/gui/ShapeView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/ShapeView.cpp), [`src/gui/SampleView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SampleView.h) and [`src/gui/SampleView.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/SampleView.cpp), [`src/gui/LfoView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/LfoView.h), and since v1.14.0 [`src/gui/Page.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/Page.h), [`src/gui/PageBar.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/PageBar.cpp), [`src/gui/FeedbackPage.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/FeedbackPage.cpp) and [`src/gui/LoopView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/LoopView.h), and since v1.15.0 [`src/gui/FxPage.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/FxPage.cpp), [`src/gui/FxViews.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/FxViews.h) and [`src/gui/PitchEnvView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/PitchEnvView.h); for the later controls [`src/gui/TouchControls.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/TouchControls.h), [`src/gui/GrainPage.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/GrainPage.h), [`src/gui/GrainView.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/GrainView.h), [`src/plugin/HeardCycle.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/HeardCycle.h) (with `updateHeardTap` in `NeonSynthProcessor.cpp`), [`src/gui/PresetBar.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/PresetBar.h), [`src/gui/StepKeys.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/StepKeys.h), [`src/plugin/MidiLearn.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiLearn.h) and [`src/gui/MidiLearnOverlay.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/gui/MidiLearnOverlay.cpp) (until v1.10.1 the first seven were one file, `Visualisers.h`; since v1.13.0 the views' drawing and mouse handling are in their `.cpp` files).

## 19. State, real-time engineering, and verification

| Setting | Application policy |
|---|---|
| Source | Next note-on |
| Sample Root, Start, loop, crossfade | Captured at note-on |
| CHOP pattern, drawn depths (v1.13.0) and Comb | Cycle boundary |
| Overtone | Smoothed |
| Cutoff | Multiplicatively smoothed (20 ms); coefficients updated every 16 samples while moving |
| Filter Mode | Crossfaded over 10 ms |
| Resonance, Drive, ENV/VEL amounts | Linearly smoothed (20 ms) |
| Fold engagement | Crossfaded |
| LFO shape | Crossfaded over 10 ms; jumps slewed over 2 ms |
| LFO PITCH, CUTOFF, AMP depths and VIBRATO | Linearly smoothed (20 ms) |
| Pitch bend / mod wheel | From the message's sample; glides of 5 ms / 20 ms |
| Voices | Next note-on; voices above the limit finish their notes |
| GLIDE | Read when a glide begins; a glide under way keeps its step |
| LEGATO | Next key event (with Voices at 1) |
| HOLD | Off sends every kept note-off at the block's first sample |
| LENGTH | Next step; the index is k mod L<sub>p</sub> from the song position |
| TIE / SLIDE | The gap after the step, at the next step that fires |
| Scale lock (Key, Scale) | Snaps a note when it is set; a pick in the menus fills the 16 steps with the scale, one UNDO level (v1.13.0); set by the host, a session or a preset it changes no stored note |
| NAIVE, CUSTOM (v1.12.0) | Cycle boundary |
| HARMONICS (v1.12.0) | Crossfaded between tables over 5 ms |
| CUSTOM's levels and phases, a drawn cycle (v1.12.0) | Next block; the step is removed by an offset decaying over 5 ms |
| Grain Size, Density (v1.12.0) | Linearly glided over 20 ms |
| Ring MIX, FM INDEX (v1.13.0) | Linearly glided over 10 ms; jump to the setting when a silent voice starts a note |
| Ring RATIO, HZ, TRACK (v1.13.0) | Next block (the carrier's step); with TRACK on the carrier follows the pitch sample by sample |
| CHARACTER (v1.13.0) | Kernels crossfaded over 10 ms |
| CHARACTER MIX (v1.13.0) | Glided over 10 ms; in and out of 0 crossfaded over 10 ms; the reported latency follows within about 100 ms |
| → PITCH, → FOLD, → DELAY, TUNE (v1.14.0) | Glided over 10 ms; jump to the setting when a silent voice starts a note |
| The comb's length (v1.14.0) | Follows the pitch as it sounds (glide, bend, vibrato, LFO): a new target every 16 samples, reached through a 5 ms glide |
| A new note on a sounding loop (v1.14.0) | The loop fades out over 2 ms, is cleared, and the routes fade back in over 2 ms |
| PITCH AMOUNT, DECAY (v1.15.0) | Read when a note starts (not by a legato step or a slide); a sounding note keeps its drop |
| CHORUS MIX, RATE, DEPTH (v1.15.0) | Linear ramps over 20, 50 and 200 ms; leaving MIX 0, the lines fill for 25 ms before MIX fades in |
| ECHO TIME, division, tempo (v1.15.0) | A one-pole glide of 50 ms, at most one sample per sample |
| ECHO FEEDBACK, TONE, MIX, PING-PONG (v1.15.0) | Glided over 20 ms; leaving MIX 0 clears the old repeats |
| REVERB SIZE, DAMPING, MIX (v1.15.1) | Glided over 50, 20 and 20 ms; decay gains and damping recomputed every 32 samples |
| VEL → AMP and the VEL routes (v1.16.1) | Read at note-on; a knob moved during a note applies with that note's velocity, through the destination's own glide (the pitch amount at the next note) |
| AT → CUTOFF, AMP, VIBRATO (v1.16.2) | Next block; the pressure itself glides over 20 ms |
| CHORD (v1.16.2), CHORD STEPS (v1.17.0) | Next key or step |
| SIZE SPREAD, PAN SPREAD (v1.16.5) | Drawn by each grain as it starts |
| FREEZE, SCAN SYNC (v1.16.5) | Next block; SCAN SYNC restarts the head on the bar line |
| LFO FEEDBACK (v1.16.5) | Linearly smoothed (20 ms) |

Saved state and automation are not identical. Patterns and sample information are saved, but individual CHOP and sequencer steps are not ordinary host parameters. The pattern has a 32-level undo since v1.11.0; CHOP edits still lack undo.

Prepared sample values can be embedded as 24-bit FLAC, preserving the prepared representation rather than the original import. Stable parameter IDs and choice meaning preserve host automation. Neutral new settings help protect old sounds.

Version 1.9.0 appends ten parameters after the existing ones: LFO Shape, Rate, Sync, Division, Pitch, Cutoff, and Amp, Pitch Bend Range, Vibrato Depth, and Voices. `ParameterLayoutTests` checks that parameters are only ever appended. Every new one starts at a neutral value (all depths 0, Voices 16), so a session saved before v1.9.0 loads with the new controls doing nothing. The saved-state format version stays at 4: the new controls are ordinary parameters. The positions of the bend and the wheel are performance state, not saved; `reset()` and controller 121 centre them.

Version 1.11.0 appends six more by the same rule: Hold, Glide, Legato, Sequencer Length, Sequencer Key, and Sequencer Scale (the host shows the last two as Key and Scale since v1.18.2; their IDs `seqKey` and `seqScale` did not change, so automation and sessions are unaffected, and pedalboard names them `key` and `scale`), at neutral defaults (off, 0 ms, off, 16, C, Off), so sessions saved before it play exactly as they did; `tests/compare_versions.py` renders them against the v1.10.1 release. A step's tie and slide are written to the session only when set, so a pattern without them is saved exactly as before, and the state format stays at version 4. The new session fixture `v1.11.0.xml` (ties, slides, glide, legato, length, scale) joins the older ones.

Version 1.12.0 appends three more: Naive, Custom (both off) and Harmonics (32), and stores CUSTOM's 32 levels and phases and the drawn cycle as `<Harmonics>` and `<Drawing>` children of the saved state, written only when they differ from a new session's. A session that never used them is saved exactly as v1.11 saved it, and with NAIVE and CUSTOM off the oscillator runs its v1.11 code path, which `FourierDspTests` checks bit for bit against a frozen copy of the v1.11.1 oscillators.

Version 1.13.0 appends seven more: Ring Ratio (1), Ring Hz (440 Hz), Ring Track (on), Ring Mix (0%), FM Index (0), Character (Analog Warmth) and Character Mix (0%). Only the two MIX controls and INDEX are neutral by value; RATIO, HZ, TRACK and CHARACTER do nothing while those are at 0, which `RingFmTests` checks by moving them and requiring the defaults' output bit for bit. CHARACTER's six names are a choice list, so they are final, in VolterraFilter's order. CHOP's drawn depths are stored as a `depths` attribute of `<Chop>` only when a step is neither 0 nor 15 (Chapter 4), so a session with an on/off pattern is saved exactly as v1.12 saved it, and an older version reading a newer session plays the nearest on/off pattern. The state format stays at version 4. One change is not a parameter at all: with CHARACTER's MIX above 0 the plugin reports 60 samples of latency (§14.4), which hosts store and compensate.

Version 1.14.0 appends four more: Feedback Pitch, Feedback Fold and Feedback Delay (all 0%) and Feedback Tune (1). The three amounts are neutral by value, and TUNE does nothing while they are at 0, which `FeedbackTests` checks on every source by moving it and requiring the defaults' output bit for bit; at 0 the voice does not run the stage at all (§13.8). The page shown (PLAY or FEEDBACK) is a session property, `page`, beside the other view settings, never a parameter. The state format stays at version 4.

Version 1.15.0 appends twelve more: Chorus Rate (0.6 Hz), Chorus Depth (50%) and Chorus Mix (0%); Echo Sync (on), Echo Division (1/8 dotted), Echo Time (350 ms), Echo Feedback (35%), Echo Tone (6 kHz), Echo Ping-Pong (on) and Echo Mix (0%); Pitch Env Amount (0) and Pitch Env Decay (100 ms). The two MIX controls and AMOUNT are neutral by value, and the others do nothing while those are at 0, which `ChorusTests` and `PitchEnvelopeTests` check by moving them and requiring the defaults' output bit for bit; at ECHO MIX 0 the echo is not run at all (`EchoTests`). The echo's nine divisions are a choice list, complete as shipped. The page shown can now also be FX. The state format stays at version 4. One change is not a parameter: with ECHO MIX above 0 the reported tail grows by the echo's (§15.3).

Versions 1.15.1 to 1.17.0 append eighteen more by the same rule, v1.17.1 to v1.18.2 none, v1.18.3 two (`arp` and `arpOct`) and v1.18.4 none, which brings the layout to 105 host parameters, indices 0 to 104 (`tests/parameter-layout.txt`, checked by `ParameterLayoutTests`). Every new parameter is automatable, and each is neutral at its default or does nothing while the one beside it is:

| Version | Index | ID | Name | Range (unit) | Default |
|---|---|---|---|---|---|
| 1.15.1 | 85 | `reverbSize` | Reverb Size | 0–100 (%) | 50 |
| 1.15.1 | 86 | `reverbDamping` | Reverb Damping | 0–100 (%) | 40 |
| 1.15.1 | 87 | `reverbMix` | Reverb Mix | 0–100 (%) | 0 |
| 1.16.1 | 88 | `ampVel` | Amp Velocity | 0–100 (%) | 100 |
| 1.16.1 | 89 | `fmVel` | FM Velocity | −10–10 (index) | 0 |
| 1.16.1 | 90 | `foldVel` | Fold Velocity | −9–9 (drive) | 0 |
| 1.16.1 | 91 | `pitchVel` | Pitch Velocity | −48–48 (semitones) | 0 |
| 1.16.1 | 92 | `feedbackVel` | Feedback Velocity | −100–100 (%) | 0 |
| 1.16.2 | 93 | `atCutoff` | AT Cutoff | −5–5 (octaves) | 0 |
| 1.16.2 | 94 | `atAmp` | AT Amp | 0–100 (%) | 0 |
| 1.16.2 | 95 | `atVibrato` | AT Vibrato | 0–100 (cents) | 0 |
| 1.16.2 | 96 | `chord` | Chord | 14 choices, Off to Add9 | Off |
| 1.16.5 | 97 | `grSizeSpread` | Grain Size Spread | 0–100 (%) | 0 |
| 1.16.5 | 98 | `grPanSpread` | Grain Pan Spread | 0–100 (%) | 0 |
| 1.16.5 | 99 | `grFreeze` | Grain Freeze | switch | off |
| 1.16.5 | 100 | `grScanSync` | Grain Scan Sync | switch | off |
| 1.16.5 | 101 | `lfoFeedback` | LFO Feedback | −100–100 (%) | 0 |
| 1.17.0 | 102 | `chordSteps` | Chord Steps | switch | off |
| 1.18.3 | 103 | `arp` | Arp | choice | Off |
| 1.18.3 | 104 | `arpOct` | Arp Octaves | 1 to 4 | 1 |

Only Amp Velocity is not 0 or off by default: at 100% it is the loudness every earlier version gave a note's velocity (§11.11). Reverb Size and Damping do nothing while Reverb Mix is 0, and Arp Octaves (1 by default) does nothing while Arp is Off; CHORD's fourteen choices are final in their order (hosts store a choice as a fraction of the list). Step chance (v1.16.5) is stored in the pattern, as velocity and ties are, not as a parameter; the code panel's switch (v1.18.0), the favourites (v1.17.2) and the MIDI-learn mappings (v1.16.2) are view settings, files or session properties, never parameters. The state format stays at version 4.

Safe sample replacement separates preparation, publication, reader acquisition, retirement, and later destruction. Avoiding allocation is not enough if an old object is freed in the callback. The rules behind these sections (no allocation, no locks and no waiting on the audio thread) are set out for programmers in [Bencina 2011] and [Doumler 2015].

**A lock-free triple buffer (v1.12.0).** CUSTOM's tables (§2.8) change whenever the bars move, a preset is chosen or a drawing is analysed, and the audio thread must neither wait for a rebuild nor read a set while it is rewritten. `WavetableBank` keeps three preallocated sets. The builder owns one (the back), the audio thread another (the front), and the third waits in the middle, its index in one atomic integer with a "fresh" bit:

```text
builder:  build into back;  back ← exchange(middle, back | fresh) & 3
audio:    once per block, if middle has the fresh bit:  front ← exchange(middle, front) & 3
```

Each side only ever touches the set it owns, and ownership passes by a single atomic exchange, so neither side waits and no set is written while the audio thread can read it. A voice that is handed a new set does not read the old one again (it may be rebuilt by the next publish); it removes the step with a decaying offset instead (§2.8). All three sets are built in the constructor, so nothing allocates afterwards. `FourierTests` publishes 300 spectra from one thread while another acquires and checks that every set it reads is complete, and the ThreadSanitizer CI job (v1.12.0) runs every unit test with race detection, which would report an unsynchronised access.

Verification should check timing, spectrum, transitions, state round-trips, live-data ownership, no rendering allocation/free, alternate-path agreement, version-to-version regression, and host gestures. The repository includes tests across these categories.

**A session is untrusted input (v1.10.1).** A saved session, a project file or a preset someone sends can be damaged or deliberately malformed, and the plugin reads it inside the host's process, where a crash takes the DAW down with it. `tests/StateFuzzTests.cpp` feeds `setStateInformation` about 1,600 seeded variations (truncated or garbled XML, corrupted embedded samples, values that are not numbers, absurd nesting, huge patterns, long paths) and requires finite audio afterwards. It found four real failures in v1.10.0, each a lesson:

- **Trusting a length prefix.** JUCE's encoding of the embedded sample starts with its decoded size, and decoding allocates that size before checking it, so "-1" threw `bad_alloc` out of the host callback and a large number allocated gigabytes. The prefix is now checked against the 10 MB cap and against what the text can actually hold.
- **NaN is a value too.** A parameter stored as "nan" passed straight through to the DSP: a NaN tempo made the sequencer's step loop endless, a NaN grain position crashed the grain reader, and NaN in a voice's state stayed there for good. Values that are not finite numbers now fall back to the parameter's default.
- **Recursion depth is a resource.** The XML parser recurses for each nested element; 300,000 levels overflowed the stack. Sessions nested deeper than 64 levels are refused (NeonSynth's own nest three deep).
- **Relative paths** are not tried when a sample is restored.

**Presets are sessions someone sent you (v1.11.0).** A `.neonpreset` file is the session's own XML with two more attributes on the root, a name and a category. The obvious way to load one, parsing it and setting the parameters directly, would open a second door with none of the checks above. `PresetManager` instead wraps the file's text the way JUCE wraps saved XML and passes it to `setStateInformation`, so a preset gets every check a session gets and the fuzz tests cover both. The new door adds its own checks, each for a reason:

- **Size first.** A file larger than 32 MB is refused before it is read. The largest legitimate preset, a session with the largest embedded sample, is about 14 MB, so the limit costs nothing and bounds the memory a hostile file can claim.
- **A file cut short is refused.** A preset interrupted by a full disk or a copy that stopped often still parses, because JUCE's XML parser accepts an element that never closes; it would then load with parameters missing, which keep whatever values they had, a half-old, half-new sound that looks like success. A complete preset ends with the root's closing tag, so the last 64 bytes are checked before anything is parsed.
- **Refusal leaves the sound alone.** If `setStateInformation` rejects the text, nothing has changed and the preset bar says why; previous and next skip a damaged user preset instead of stopping on it.
- **Attributes are data, not commands.** The name is cut to 128 characters, the category must be one of the seven known ones or none, and a program number must be a factory index; anything else is dropped. A file name for SAVE is made legal and shortened to 64 characters.
- **The window is not the sound.** The editor's view settings, which live in the same state tree, are put back after a preset loads, so a file cannot change what the user is looking at.

The same principle runs through all of these: the file is a description of a sound, and everything in it is checked as if it might not be.

Sessions saved by v1.2, v1.4, v1.5 and v1.10 are kept as fixtures (`tests/fixtures/state`) and must load, keep every newer parameter at its neutral default and play; the whole test suite also runs under AddressSanitizer and UndefinedBehaviorSanitizer in CI.

**Resolved v1.7.1 smoother defect (B6) and floating-point bit-identity:**

- **Smoother step fix:** In v1.7.1, the gliding render path advanced the level and filter-mix smoothers once before its sample loop as well as on every sample inside the loop, causing a glide to finish one sample early per render call. This defect is resolved in v1.8.0.
- **Multiplication order and ULP regression testing:** During v1.8.0 development, refactoring amplitude scaling from `(source * level) * envelope` to `source * (level * envelope)` shifted legacy patch outputs by 1–2 ULP (units in the last place) due to IEEE-754 floating-point rounding non-associativity. The regression harness (`tests/compare_versions.py`) caught the discrepancy immediately, leading to the strict operation-order preservation rules used across both the voice gain path and `CytomicSvf.h`. Cross-platform exactness should still be limited to what tests and environments establish, not inferred blindly across all compilers and instruction sets.
- **Null modulation buffers (v1.9.0):** The modulation stage hands the voices null buffers whenever nothing modulates (§11.5), and every source keeps its unmodulated code path for that case. `tests/compare_versions.py` renders the default sessions through the v1.8.0 and v1.9.0 builds and requires identical samples; `PitchTests` additionally checks that an all-1 pitch buffer renders exactly as no buffer.

**Repository reading:** [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp) (including `updateLatency`), [`src/plugin/Parameters.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/Parameters.cpp) (the layout), [`src/state/SessionState.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SessionState.cpp) (saving and loading), [`src/dsp/Modulation.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Modulation.h), [`tests/FilterTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/FilterTests.cpp), [`tests/RealtimeSafetyTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/RealtimeSafetyTests.cpp), [`tests/ParameterLayoutTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/ParameterLayoutTests.cpp), [`tests/StateFuzzTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/StateFuzzTests.cpp), [`tests/SessionStateTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/SessionStateTests.cpp), [`src/state/PresetManager.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/PresetManager.h) and [`src/state/PresetManager.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/PresetManager.cpp), [`src/state/FactoryPresets.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/FactoryPresets.h), [`tests/PresetTests.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/PresetTests.cpp), [`tests/compare_versions.py`](https://github.com/kv244/NeonSynth/blob/v1.18.4/tests/compare_versions.py).

# Part III — JUCE and development

## 20. Framework features and development flow

### 20.1 What JUCE supplies

JUCE provides host-facing infrastructure, audio utilities, and GUI facilities. It does not design the instrument's DSP.

| Facility | Role in NeonSynth (v1.15.0) |
|---|---|
| `AudioProcessor` | Lifecycle, processing, state; `setLatencySamples` reports CHARACTER's 60 samples (v1.13.0); `getTailLengthSeconds` the release, the comb's ring and the echo's tail (v1.15.0) |
| `AudioProcessorEditor` | Window |
| `Synthesiser` / voice classes | Events and polyphony; `PlayingSynthesiser` adds LEGATO and the slide, `findFreeVoice` is overridden for the Voices limit |
| `AudioBuffer` / `MidiBuffer` | Audio and timestamped events; bend and wheel read from the incoming `MidiBuffer` before the synth renders |
| `AudioProcessorValueTreeState` | Parameters/state integration |
| Attachments | Control bindings |
| `SmoothedValue` | Parameter ramps, bend and wheel glides, modulation depths, ring MIX, FM INDEX, CHARACTER's MIX, the feedback amounts and TUNE (v1.14.0), and the chorus's and the echo's controls (v1.15.0; TONE multiplicatively) |
| `AudioPlayHead` | Tempo, song position, time signature, and last bar line for the sequencer and the LFO's SYNC; the tempo for the echo's SYNC (v1.15.0) |
| `FFT` | Spectrum analysis (filtering now handled by custom `CytomicSvf.h`) |
| FIFO / atomics | Display transfer |
| Formats / thread pool | Loading/preparation |
| Components / Graphics / Timer | Custom UI, with the PLAY and FEEDBACK pages (v1.14.0) and the FX page (v1.15.0) refreshed from the editor's 30 Hz timer; a processor `Timer` (10 Hz) keeps the reported latency in step with CHARACTER's MIX |

NeonSynth provides its oscillator corrections, CHOP, folder, custom TPT/van der Pol resonant filter (`CytomicSvf.h`), ADAA drive, envelopes, readers, granular engine, sequencer, (since v1.9.0) its LFO and modulation stage, (since v1.11.0) glide, legato, and the sequencer's slide contract, (since v1.13.0) the ring modulator and FM carrier and the Volterra CHARACTER stage with its oversampling filters, (since v1.14.0) the per-voice feedback stage with its tuned delay line, (since v1.15.0) the pitch envelope, the chorus and the echo, (since v1.15.1) the reverb, and (since v1.16.1 to v1.16.5) the velocity and aftertouch routes, CHORD, the grain spreads and LFO FEEDBACK.

Two v1.9.0 choices show where NeonSynth steps around JUCE's defaults. The Voices limit is a `Synthesiser` subclass whose `findFreeVoice` override searches only the first N voices, and calls JUCE's own `findFreeVoice` when N is 16, so the old allocation is kept exactly. Pitch bend and the mod wheel are not taken from JUCE's per-voice `pitchWheelMoved()` and `controllerMoved()` callbacks, which JUCE delivers per channel, to the voices playing on that channel, between the sub-blocks it renders. Instead `processBlock` hands the incoming `MidiBuffer` to `Modulation`, which reads every message with its sample position and builds the buffers shared by all voices, before `synth.renderNextBlock()` runs. One message then moves every voice, whatever channel its note came from.

v1.11.0 steps around one more default. JUCE's `Synthesiser` has no notion of moving a sounding note: a note-on always starts a voice. `PlayingSynthesiser` overrides `noteOn`, `noteOff`, `allNotesOff`, and `handleController` to keep the note stack and the slide mark, and performs a legato step by calling JUCE's own `startVoice` on the sounding voice after telling the voice to ignore the stop that comes first. Working through `startVoice` rather than beside it means JUCE's bookkeeping (the voice's note, channel, key state, and age) stays true, so pedals, later note-offs, and the stealing order of §1.5 need no special cases.

### 20.2 Lifecycle

```text
construct:
    parameters, voices, defaults
prepareToPlay:
    prepare DSP, allocate storage (modulation buffers, each voice's 200 ms feedback delay line,
    the chorus's, the echo's and the reverb's delay lines),
    reserve events, initialize timing, report the latency (v1.13.0)
processBlock:
    acquire sample, snapshot parameters, set the Voices limit,
    read bend and wheel from the incoming MIDI and render the modulation,
    build MIDI (HOLD, keyboard routing, internal clock, sequencer),
    render voices (legato steps, glides; ring, FM and the feedback loops inside each voice),
    CHARACTER on the sum when its MIX is above 0, apply tremolo,
    the chorus, the echo and the reverb while each is active, then GAIN and the soft clipper,
    publish displays
releaseResources:
    mark audio inactive and permit safe cleanup
save/restore:
    parameters plus patterns and sample information
```

Preparation may allocate. Rendering should not depend on file access, GUI progress, or dynamic allocation/destruction.

### 20.3 Build and verify

The release documentation specifies C++20, CMake 3.22+, and JUCE 9.0.7 (fetched by CMake when no copy is named). CMake builds VST3 and Standalone.

```text
cmake -S . -B build \
  -DJUCE_DIR="/path/to/JUCE" \
  -DCMAKE_BUILD_TYPE=Release \
  -DNEONSYNTH_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For a feature: define behavior and neutral setting; isolate the DSP; test spectra/timing/bounds/transitions; append parameters without changing old meanings; choose update policies; bind controls; verify host gestures; check restoration and compatibility; then run real-time tests, benchmarks, offline renders, and host validation.

### 20.4 The learning loop

Predict a result, listen under controlled conditions, inspect the appropriate display, explain the relationship, locate the responsible state and algorithm, and verify with repeatable tests. The manual supplies experiments; the source and tests connect them to mathematics and engineering decisions. This loop, rather than any individual synthesis trick, is the most transferable lesson of the instrument.

### 20.5 Modern C++ and JUCE idioms in the source

NeonSynth builds as C++20, but the language features that carry its design are older: C++17 constants and initializers, C++11 atomics and lambdas, and a habit of making real-time guarantees visible to the compiler. The sources use no feature that only C++20 has; the tests use one, `std::bit_cast`, to compare floats bit for bit. This section lists the idioms a reader meets in the files this book cites, why each is there, and where to find it. It covers the files named under "Repository reading", not every file in the project.

#### Language features

| Feature | Where it appears | What it buys |
|---|---|---|
| `inline constexpr` variables and `static constexpr` members (C++17) | CHARACTER's names and count (`Volterra.h`); the ring and FM ranges (`RingFm.h`); the feedback routes' ranges and times (`Feedback.h`); the chorus's delays and glides and the echo's divisions, limits and glides (`Chorus.h`, `Echo.h`) | A constant is defined once, can be used in other constants, and costs nothing at run time. |
| `static_assert` on `std::atomic<T>::is_always_lock_free` (C++17) | CHOP's packed depths in the processor | The build fails if the atomic would take a lock; the audio thread reads it without waiting. |
| `if` with an initializer (C++17) | Reading the host's playhead (tempo, signature, position); finding the MIDI log's path | The name exists only inside the check that uses it. |
| `std::optional` and `std::nullopt` (C++17) | The drawn cycle (§2.9) | "No drawing" is a value, not a flag that must be kept in step with another field. |
| Immediately invoked lambda | The tables of the 3× filters around CHARACTER (§14.3) | A table is built once, thread-safely, by an expression, and can be `const`. |
| Perfect forwarding with a deduced return type | `NeonSynthProcessor::withCurrentSample`, which runs a callback on the current sample | One generic interface over the lock-free sample slot, with no virtual call. |
| `alignas` and fixed-size `std::array` | The Volterra kernels, histories and filter tables | SIMD-aligned storage with no heap allocation. |
| `noexcept` and `override` | Almost every audio-thread function | The promise is stated; the compiler may optimise on it, and a changed base signature is an error. |
| Default member initializers and brace-initialized settings structs | The settings the processor hands each voice once per block (`NeonSynthVoice::Params`, with its `RingFmSettings` and `FeedbackSettings`) | A block's settings are copied as plain values, with no setters to call out of order. |

#### Patterns the language makes possible

**Template parameters as switches.** The voice's per-sample loop, `renderSamples<steady, feedback>`, is compiled four times: with the pitch steady or gliding, and with the feedback stage (Chapter 13) on or off. Which version runs is decided once per block, so the common case, a steady note with no feedback, carries no arithmetic for the rare ones (what is left is one test of a flag per sample where the source is read). The sources' sample functions use the same device for pitch modulation, phase modulation and a scaled fold.

**State packed into one atomic word.** CHOP's sixteen four-bit depths fit one 64-bit integer. A step edit from the editor goes through the processor, which changes that one step with a compare-and-exchange loop; the audio thread reads the whole pattern in one load: no lock and no torn pattern.

**A history stored twice.** The Volterra stage keeps each history newest first and twice over, so the latest 64 values are always contiguous, with no wrap-around inside the multiply-add loop.

```text
the write position moves backwards (a power-of-two mask)
store the new value at pos and at pos + N
the newest N values are now one contiguous run starting at pos
```

**A fixed order of floating-point sums.** The dot products add eight interleaved partial sums, then combine them in a fixed order. The result is the same on every machine and compiler, and the compiler can still turn the loop into SIMD. Floating-point addition is not associative, so a free order would give different bits.

**Tables built early.** A function-local static is initialised once and thread-safely, but the first caller pays. The Volterra stage calls its table function in `prepare`, on the message thread, so the first audio block never builds one. Where the result must match across platforms, the code computes sin (πx) and the Bessel function I0 of the Kaiser window itself instead of calling the maths library (as `Sculpt.h` does for its sine).

**A buffer sized once.** The feedback stage's delay line (§13.5) is allocated in `prepare` for the longest delay it can need at that sample rate and rounded up to a power of two, so the audio thread only masks an index and never allocates, whatever the note or TUNE. The chorus's two lines (§15.2) are sized the same way in its `prepare`, for 25 ms and the tap's margin, and wrap with a mask; the echo's two lines (§15.3) are sized once for its longest echo, 3 s, plus the tap's reach, and wrap with a comparison.

**One sample around the loop, in a fixed order.** Each sample, the voice runs the chain in the order drawn at the head of Chapter 13 and reads each route where the chain needs it (`pitchOffset` and `foldScale` while the source renders, `delayReturn` after the amp envelope), and it hands the filter's output back last (`push`). Every route therefore hears the filter exactly one sample late, the delay a digital loop needs (§13.1), and the order never depends on which routes are on, so a render is the same every time it is repeated.

#### JUCE patterns

- **Parameters.** The processor owns an `AudioProcessorValueTreeState`. A `Parameters` class creates the layout and keeps typed pointers into it, so the audio thread reads a control as `parameters.cutoff->get()` with no lookup by name. Member order matters, because the pointers are taken after the tree exists, and the source says so where the members are declared.
- **State.** `getStateInformation` and `setStateInformation` only delegate to `SessionState`, which also saves what the host does not see as parameters: the sequencer pattern, CHOP's depths, the harmonics and the drawing, the sample, and the editor's view settings (the page shown, SCANLINES). New parameters are added last, so older sessions load unchanged.
- **Voices.** Each voice implements `startNote`, `stopNote` and `renderNextBlock`. A `juce::Synthesiser` subclass, `PlayingSynthesiser`, overrides the note handling for LEGATO and the sequencer's slides; voice stealing (§1.5) is `juce::Synthesiser`'s own policy. A minimum rendering subdivision of one sample makes every note start on its exact sample instead of up to 31 samples early.
- **Smoothing.** `SmoothedValue` glides a control over 2 to 20 ms (the level over 2 ms; a pitch bend over 5 ms; the filter's switch, CHOP's OVERTONE, the ring MIX and INDEX and the feedback amounts over 10 ms; GAIN and the other controls over 20 ms), so automating it never produces a zipper noise or a click; since v1.15.0 the chorus glides its RATE over 50 ms and its DEPTH over 200 ms, and the echo its TONE in equal ratios (`ValueSmoothingTypes::Multiplicative`). A stage counts as on while its amount is still gliding back to 0 (the feedback stage tests `isSmoothing()` as well as the target; the chorus's and the echo's `isActive()` test their MIX's current value as well as its target), so turning it off fades it out before it is skipped.
- **Crossing threads.** Display data (voice levels, notes, grain positions) is written with relaxed atomic stores once per block and read by the editor's timer; a block's fields may come from neighbouring blocks, which a display tolerates. The scope uses an `AbstractFifo`. The reported latency is checked by a 10 Hz timer on the message thread, because a host may automate MIX from its audio thread and a VST3 latency change must not be announced there.
- **Telling the host.** A change that is not a parameter, such as a step edit, is announced with `updateHostDisplay` and a non-parameter state flag, so the project is marked as modified.
- **Housekeeping.** `ScopedNoDenormals` in `processBlock`; `jlimit`, `jmin` and `jmax` for clamping; `MathConstants` for π; and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` on the processor.
- **Build.** CMake fetches JUCE 9.0.7 pinned to its release's commit, unless `JUCE_DIR` names a copy (§20.3); precompiled headers, and on Linux the mold or lld linker, shorten rebuilds.

**Repository reading:** [`src/dsp/Volterra.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Volterra.h), [`src/dsp/RingFm.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/RingFm.h), [`src/dsp/Feedback.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Feedback.h), [`src/dsp/Chorus.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Chorus.h), [`src/dsp/Echo.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/dsp/Echo.h), [`src/plugin/NeonSynthProcessor.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.h), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp), [`src/plugin/NeonSynthVoice.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.h), [`src/plugin/NeonSynthVoice.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthVoice.cpp), [`src/plugin/PlayingSynthesiser.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/PlayingSynthesiser.h), [`src/state/SessionState.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SessionState.cpp).

### 20.6 VST3 underneath the wrapper

NeonSynth is written once, as a JUCE `AudioProcessor`, and JUCE's VST3 wrapper turns it into what a VST3 host expects. This section describes that format from Steinberg's interface headers (`pluginterfaces/vst`, which ship with JUCE as part of the VST3 SDK) and the developer portal [Steinberg VST 3], and then how the wrapper and NeonSynth meet it. It covers the core interfaces; units beyond the program list, note expression, MIDI mapping and the view interface (`IPlugView`) are left out.

#### Two components and a module

On disk a VST3 is a shared library: a DLL on Windows. §20.10 follows the host from loading that file to holding its first object; this section starts there.

VST3 sits on the VST Module Architecture (VST-MA). A plug-in is split into a real-time **processor**, which implements `Vst::IComponent` and `Vst::IAudioProcessor`, and a non-real-time **edit controller**, which implements `Vst::IEditController`; they are joined only by interfaces the host mediates. Both derive from `IPluginBase`, whose `initialize` and `terminate` are each called once per object. The host creates the processor from the module's class factory and asks it for the controller's class ID (`getControllerClassId`); a plug-in that implements both in one object is queried for `IEditController` instead. The processor must be able to run without its controller, and one that can run in another context or on another machine says so with the `kDistributable` class flag.

#### The processing lifecycle

`IComponent` carries information and state: the buses and their activation, on and off through `setActive`, and the processing model's `getState` and `setState`. `IAudioProcessor` adds a sequence on top of it:

1. `setupProcessing` delivers a `ProcessSetup` (the sample rate, the maximum block size, realtime or offline) while the component is inactive. The maximum block size may change during the plug-in's life, but only while it is inactive: the host stops processing, deactivates, sets up again and reactivates.
2. `setActive (true)` says the configuration is complete.
3. `setProcessing (true)` comes before the first `process` call and `setProcessing (false)` after the last. It must stay light (no allocation, no large reconfiguration), and it is the natural place to clear buffers such as delay lines; it may be toggled with no `process` call in between.
4. `process (ProcessData&)` is called repeatedly. The number of samples can change from call to call, but never exceeds the maximum from `setupProcessing`.

`ProcessData` holds the sample count, the audio buffers of every bus (inactive ones included), the incoming and outgoing parameter changes (`IParameterChanges`), the incoming and outgoing events (`IEventList`, which carries the notes), and a `ProcessContext` with the host's transport. The host may also call `process` with no audio buffers only to flush parameter changes, for example while the plug-in is bypassed.

#### Parameters and automation

Every parameter value crossing the interface is a normalised double from 0 to 1. Its `ParameterInfo` gives a step count: 0 for a continuous control, 1 for a two-state switch, n for n + 1 choices; a discrete value v is sent as v / `stepCount`. The controller converts between normalised and plain values (`normalizedParamToPlain`) and to and from text. A gesture in the plug-in's own interface is reported through `IComponentHandler` as `beginEdit`, one or more `performEdit` calls and `endEdit`, on the UI thread and in that order, which is what lets the host record automation; `IComponentHandler2`'s `startGroupEdit` and `finishGroupEdit` give several parameters one automation timestamp. The host passes the changes on to the processor as `IParameterChanges` made of `IParamValueQueue`s, so a control moved on screen and automation arrive the same way, with sample offsets inside the block; the processor can send changes back in the output queues.

#### Threads, state and messages

Steinberg's headers mark each call with the thread it may come from: nearly everything is called on the UI thread; `process` on the processing thread; `setProcessing` on either. `restartComponent` and the edit callbacks must be called on the UI thread. In realtime use `getState` and `setState` also come from the UI thread; in offline rendering they may share the processing thread.

The processor's `getState` and `setState` save and restore the model; the controller's own pair holds settings only the editor needs. On a restore the host gives the processor's state to the processor first and then to the controller (`setComponentState`), which must update itself without calling back through `IComponentHandler`. Private data that neither side exposes as parameters travels as `IMessage`s over `IConnectionPoint`, never from inside `process`. When the plug-in's latency or its parameter list changes, the controller asks the host to reconfigure with `restartComponent` and a flag (`kLatencyChanged` for latency).

#### How NeonSynth fits

These points come from NeonSynth's source and JUCE's VST3 wrapper (`juce_audio_plugin_client_VST3.cpp` in JUCE 9.0.7).

- **One class, two VST3 objects.** The wrapper builds a `JuceVST3Component` (the processor) and a `JuceVST3EditController` around the one `NeonSynthProcessor`; they find each other through `IConnectionPoint`. The class is not marked `kDistributable`: both halves must live in one process.
- **Parameters.** Each JUCE parameter becomes a VST3 parameter with its normalised range and step count; the host's queues reach `processBlock` as parameter changes, and a gesture on NeonSynth's own controls (the knobs' attachments) becomes `beginEdit`, `performEdit` and `endEdit`.
- **Programs.** The 160 factory presets (programs 0 to 159) are the host's program list: the wrapper exposes them through `IUnitInfo` and a program-change parameter, and choosing one calls `setCurrentProgram`, which loads that preset.
- **State.** `getStateInformation` and `setStateInformation` (§20.5) are the processor's `getState` and `setState`; what is not a parameter (the sequencer pattern, CHOP's depths, the harmonics and the drawing, the sample, the editor's view settings) travels inside that state. A change to it is announced with `updateHostDisplay` and the non-parameter-state flag, which the wrapper passes on as its "mark the project as changed" restart flag.
- **Latency.** CHARACTER's 60-sample latency follows its MIX. The wrapper sends `restartComponent (kLatencyChanged)` on the message thread itself (it defers the call with an `AsyncUpdater` if it is asked from another thread), but NeonSynth keeps the change off the audio thread entirely: a 10 Hz timer on the message thread compares MIX with the latency it reported, because a host may automate MIX from its audio thread.
- **Tail.** NeonSynth reports its tail (`getTailLengthSeconds`, VST3's `getTailSamples`) as the RELEASE time plus a 5 ms fade, and, while → DELAY is on, `FeedbackStage::maxTailSeconds` more (about 1.8 s) for the comb's ring after the envelope ends (§13.5), and, while ECHO MIX is above 0, `Echo::tailSeconds` for the repeats the loop holds at the current FEEDBACK and time (§15.3: none once they are under −120 dBFS, at most 819 s), and, while REVERB MIX is above 0, `FdnReverb::tailSeconds`, 2 T₆₀ + 0.1 s for the current SIZE (eq. \eqref{eq:fdntail}: 0.9 s at SIZE 0 to 12.1 s at 100%), so a host knows how long the sound can go on after the last key is released. v1.14.0 left the comb's ring out.

**Repository reading:** [`src/plugin/NeonSynthProcessor.h`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.h), [`src/plugin/NeonSynthProcessor.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/NeonSynthProcessor.cpp), [`src/state/PresetManager.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/PresetManager.cpp), [`src/state/SessionState.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/state/SessionState.cpp). In JUCE: `modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp`; in the VST3 SDK: `pluginterfaces/vst/ivstaudioprocessor.h`, `ivstcomponent.h`, `ivsteditcontroller.h`.

### 20.7 The live code panel (v1.18.0)

While you move a control, a panel rises over the bottom of the display and shows the few lines of C++ behind it. This section is for the programmer: how the lines are chosen, how the value gets into them, and what makes the panel appear. I put it in Chapter 20, not in Chapter 21, because it is a feature of the source and the build, not a way of scripting the plug-in; it needs a window and a hand on a control, and the Python of Chapter 21 has neither.

**The markers.** The lines the panel shows are marked in the source where they live:

```text
// @code echoFeedback=feedback echoMix=mix
...the lines the panel shows (2 to 8 rows once wrapped)...
// @end
```

Each `id=ident` pairs a parameter id with the identifier, inside the block, that holds its value. The panel writes the value in place of every whole-word occurrence of that identifier. Choose an identifier that the block only reads: `newCutoffHz`, not `cutoffHz`, in `cutoffHz = newCutoffHz;`. One block may serve several parameters (ATTACK, DECAY, SUSTAIN and RELEASE share one), and a parameter has at most one block. All 105 host parameters have one.

**The generated table.** `tests/code_panel.py` reads the markers under `src/dsp`, `src/plugin`, `src/sequencer` and `src/state` and writes `src/gui/CodePanelEntries.h`: for each parameter, the dedented lines, the file, the first and last line, and the identifier. `CodePanel` and `CodePanelText` (`src/gui/CodePanel.cpp`, `src/gui/CodePanelText.cpp`) only read that table. Nothing in it is typed by hand.

**Why `--check` runs in CI.** The link at the foot of the panel carries line numbers, at the release's tag. An edit above a block moves them. So CI runs `python tests/code_panel.py --check --list` (the integrity workflow), which fails when the header differs from what the markers give, when a marker names an unknown parameter or an identifier that is not in its lines, when a parameter appears twice, when a block is not closed, or when a block needs more than eight rows. After you move code, run the script without `--check` and commit the new header. A unit test, `tests/CodePanelTests.cpp`, lays out every entry with its widest value and fails if it would not fit.

**The value, as the code holds it.** The panel shows the number the DSP receives, written as a C++ literal, not the number on the knob. The script has a `SCALE` table with the processor's own scaling: a percentage parameter is times 0.01 (35% reads `0.35f`), a time in milliseconds times 0.001 (24 ms reads `0.024f`). `id=ident:int`, `:bool` and `:index` (the position of a choice) change the kind of literal. When the knob's readout differs from the literal, it is shown beside it in brackets. If the scaling in `processBlock` changes, change `SCALE` with it; otherwise the panel would show a number the code never sees.

**A gesture is not automation.** The panel must show for a hand and never for a host, a preset or the LFO, and the processor cannot tell them apart by value. The difference is the change gesture. A control the user drags calls `beginChangeGesture` and `endChangeGesture`; a host writing automation, a preset load and the modulation do not. `CodePanel` is a parameter listener, and its `parameterGestureChanged` runs on whatever thread the caller uses, so it only stores atomics: the parameter's index and a gesture count. A 30 Hz timer on the message thread reads them, picks the entry, and does the drawing. No timer closes the panel (v1.18.3; it used to fade after 2.5 s): it stays until Esc, which the editor's `keyPressed` passes to `CodePanel::dismiss`, or a click on its x. Only the start of a gesture counts, so letting go of a knob after Esc does not bring the panel back. A learnt MIDI controller sends no gesture, because the move happens on the audio thread inside `MidiLearn::process`. There it writes the parameter and bumps a move counter, `moveCount`, with the last parameter moved, both atomics and no lock (Chapter 19). The timer reads that counter too. The audio thread never calls the editor.

**The switch.** `[CODE]` at the right end of the view's tab row is a view setting like SCANLINES: the property `codePanel` on `apvts.state`, saved with the session, default on. It is not a parameter, so a host cannot automate it and MIDI learn cannot map it. A page or view change hides the panel at once, and it never takes the keyboard: Esc reaches it through the editor.

**The rest of the file.** The wheel and the scroll bar move through the whole file the block came from (v1.18.3). The files are compiled into the plug-in: `CMakeLists.txt` reads the file names from `CodePanelEntries.h` and passes them to `juce_add_binary_data`, so what you scroll through is the text this binary was built from, and a marker in a new file brings that file along. `layOutFile` puts the file on rows with the block's own rule, and writes the value in place of the identifier inside the block only; elsewhere the same word may mean something else.

**Adding a marker for a new parameter.**

1. Add the parameter as usual (§20.3).
2. In the code that uses its value, put `// @code parameterId=identifier` above the two to eight lines that show it, and `// @end` below. Name the identifier in the lines that holds the value.
3. If the processor scales the value, add the parameter to `SCALE` in `tests/code_panel.py`.
4. Run `python tests/code_panel.py --list`. It rewrites the header and lists any parameter still without a block.
5. Run the tests, then `--check`.

**Repository reading:** `tests/code_panel.py` (the docstring is the specification), `src/gui/CodePanel.h`, `src/gui/CodePanel.cpp`, `src/gui/CodePanelText.h`, `src/gui/CodePanelText.cpp`, the generated `src/gui/CodePanelEntries.h`, `MidiLearn::getMoveCount` in `src/plugin/MidiLearn.h`, and `tests/CodePanelTests.cpp`.

### 20.8 A/B compare and its loudness match (v1.18.2)

A/B holds two versions of the whole sound. The version you hear is the live one. The other is a `PresetManager::Snapshot`, which is exactly what a preset holds (the session's state and a name), so choosing it stores the heard sound and loads the other through `restoreSnapshot`, the path of a preset load that keeps the window's view settings. The pair belongs to the processor, is never saved, and is no parameter. With B empty no code in it runs on the audio thread.

**Why the loudness is measured offline.** Matching needs one number for each slot, and the slot you are not hearing makes no sound to measure. The live level also depends on what is played: a chord on A, one note on B. So `AbSnapshots` renders a fixed reference for each slot, on the message thread, in a private `NeonSynthProcessor` that is given the slot's state: a C major chord (C3, G3, E4 at velocity 100) held for 1.5 s at 48 kHz. The slot's level is the RMS over both channels, in dB:

$$
L = 20\log_{10}\sqrt{\frac{1}{2N}\sum_{n=1}^{N}\left(x_L[n]^2 + x_R[n]^2\right)}.
$$

The louder slot is played quieter by $\Delta = L_\text{loud} - L_\text{quiet}$ dB, never louder, and by at most 24 dB. A reference below −90 dBFS (a sound that does not answer the chord) is not matched. A render costs about 10 ms in a Release build. The heard slot is measured again when the timer, which compares the live sound with the last one measured four times a second, finds it unchanged for a second.

**One float on the audio thread.** The result crosses to the audio thread as one `std::atomic<float>`, the linear gain $10^{-\Delta/20}$. The processor applies it at the very end of the chain, after GAIN and the soft clipper, with a smoothed value (`abTrim`) so that a change of slot does not click, and does not apply it at all while it is 1. Nothing else is shared, and the audio thread does not allocate or lock for A/B (`RealtimeSafetyTests` chooses A and B while audio runs).

**Repository reading:** `src/state/AbSnapshots.h` (its comment is the specification), `src/state/AbSnapshots.cpp`, `src/gui/AbCompare.cpp`, `getTrimGain` in `src/plugin/NeonSynthProcessor.cpp`, `tests/AbCompareTests.cpp`.

### 20.9 Recording the output without breaking real time (v1.18.2)

The Standalone can record its own output. `Recorder` (`src/plugin/Recorder.h`) is made only when the wrapper is Standalone, and it is given the final output of every block, after GAIN, the clipper and A/B's trim: exactly what goes to the device. It only copies, so the output is the same, sample for sample, with or without it.

**Allocate on the message thread, copy on the audio thread.** Arming allocates 60 s of stereo at the session rate on the message thread, before the state becomes *armed*. After that the audio thread does no allocation, locking or I/O. It waits for the first note-on that the synth plays (keys, MIDI in, the sequencer, CHORD) or for the sequencer to start, copies each block into the buffer, and publishes the length with a release store that the message thread reads with an acquire load, for the strip's clock. The states are an atomic enum (`idle`, `armed`, `recording`, `tail`, `take`) that is always lock-free (a `static_assert` says so). The message thread makes the transitions out of idle and into idle; the audio thread makes the others. Stop is a flag the audio thread reads at its next block, and the *tail* keeps copying until 100 ms of output stay under −80 dBFS, or the 60 s are used, or Stop comes again.

**The one place two threads could meet.** Cancelling while armed frees the buffer. The audio thread raises `busy` before it reads the state; the message thread first swaps the state to idle, then waits for `busy` to drop, which takes at most one block, and only then frees. A block that saw *armed* has therefore finished with the buffer before it is freed. Both sides use sequentially consistent operations, since the order matters here and the cost does not. A finished take is handed over by `collect()`, which copies only the samples taken and does not move the 60 s buffer, after a Windows crash showed why.

**Writing the file.** `TakeFiles` writes a 24-bit stereo WAV at the session rate on its own thread, so the message thread is not held up, and the preset beside it through `PresetManager::writeSnapshotFile`, the format of SAVE, without making it the current preset.

**Repository reading:** `src/plugin/Recorder.h`, `src/plugin/Recorder.cpp`, `src/state/TakeFiles.h`, `src/gui/RecordControls.cpp`, `tests/RecorderTests.cpp`, and the three takes in `tests/RealtimeSafetyTests.cpp`, which record with no allocation.

### 20.10 A VST3 is a DLL: the module and its architecture

On Windows, `NeonSynth.vst3` is a DLL. The ending is the only unusual thing about the file: it could be called `.dll` and hold the same bytes. This section takes the plug-in as a programmer of DLLs meets it: what the host loads, what the file exports, how the host gets from there to an object that makes sound, and where the likeness to an ordinary DLL ends. §20.6 describes what those objects do once the host has them.

#### The file

The installer copies a folder, `NeonSynth.vst3`, to `C:\Program Files\Common Files\VST3`, the standard place where hosts look. The folder is a *bundle*: the binary sits in a subfolder named for its system and processor, so one bundle can hold builds for several.

```text
NeonSynth.vst3/
  Contents/
    x86_64-win/NeonSynth.vst3        the DLL (on Linux: x86_64-linux/NeonSynth.so)
    Resources/moduleinfo.json        the classes inside, readable without loading the DLL
```

The binary is a PE32+ image with the DLL flag set, like any other. A tool that lists exports (`dumpbin /exports`, or `objdump -p`) shows the whole public surface of the v1.18.2 release, 11.7 MB of code and data behind three names: `ExitDll`, `GetPluginFactory` and `InitDll`.

| | Windows | Linux | macOS |
|---|---|---|---|
| The binary | DLL, named `.vst3` | shared object, `.so` | loadable bundle |
| Loaded with | `LoadLibraryW` | `dlopen` | `CFBundleLoadExecutable` |
| Symbol found with | `GetProcAddress` | `dlsym` | `CFBundleGetFunctionPointerForName` |
| Called after loading | `InitDll` (optional) | `ModuleEntry` | `bundleEntry` |
| Called before unloading | `ExitDll` (optional) | `ModuleExit` | `bundleExit` |
| The one real entry point | `GetPluginFactory` | `GetPluginFactory` | `GetPluginFactory` |

The table follows the module loaders in the VST3 SDK (`module_win32.cpp`, `module_linux.cpp`, `module_mac.mm`). NeonSynth's own copies of these functions are at the end of JUCE's wrapper, `juce_audio_plugin_client_VST3.cpp`. They do very little: `InitDll` returns true, and `DllMain` only stores the module's handle. That is deliberate good manners. Windows runs `DllMain` while it holds the loader lock, so code there must not load other libraries or wait for threads; the real work waits until the host asks for an object.

#### From three names to an object

`GetPluginFactory` returns a pointer to an `IPluginFactory`, and from there on the host looks up nothing by name. It asks the factory how many classes it has, reads each one's description, and asks for an instance by class ID.

```text
host                                      NeonSynth.vst3
LoadLibrary                         -->   mapped into the host's process; DllMain
GetProcAddress "InitDll"            -->   InitDll() returns true
GetProcAddress "GetPluginFactory"   -->   the factory
  countClasses, getClassInfo        -->   2: the processor, the edit controller
  createInstance (class ID, IID)    -->   new JuceVST3Component -> new NeonSynthProcessor
    queryInterface (IID)            -->   the same object, seen through another interface
    release                         -->   the last one deletes the object
ExitDll, FreeLibrary                -->   unmapped
```

An **interface** is a C++ class with only pure virtual functions and no data. What crosses the boundary is therefore a pointer to an object whose first field points to a table of function addresses, and the two sides need to agree on nothing but the order of that table, the calling convention (`PLUGIN_API`, which is `__stdcall` on Windows) and the layout of a few plain structs. This is why a host built with one compiler can use a plug-in built with another. No `std::string`, no exception and no `new` on one side with `delete` on the other may cross.

Every interface begins with the same three functions, those of `FUnknown`: `queryInterface` asks the object for another interface by its 16-byte ID, and `addRef` and `release` count the references to it. Windows programmers know this as COM, and it is close to it on purpose: `FUnknown` has the three functions of COM's `IUnknown` in the same order, and the same ID, `00000000-0000-0000-C000-000000000046`. VST3 takes COM's binary contract and leaves the rest: no registry, no `CoCreateInstance`, no apartments and no marshalling between processes. The host finds the file by its folder and calls the factory itself.

At the machine level a call to such an object comes down to two instructions, once its arguments are in place. This is `createInstance`, slot 6 of the factory's table, as GCC compiles the listing below for 64-bit Linux (each slot is 8 bytes, so slot 6 is at offset 0x30):

```text
mov   rax, QWORD PTR [r13+0x0]      ; the object's first field: its table
call  QWORD PTR [rax+0x30]          ; slot 6
```

#### What is the same as a DLL, and what is not

| | An ordinary DLL | A VST3 |
|---|---|---|
| Where it runs | In the process that loaded it | The same: in the host's process, unless the host keeps plug-ins in a process of their own |
| Its memory | Shared with the program: a wild pointer crashes both | The same |
| Loaded twice in one process | Mapped once, and counted; one set of globals | The same: ten NeonSynths in a project share one copy of the code and its statics |
| Processor and dependencies | Must match the process; its imported DLLs must be found | The same |
| How it is found | A name on the DLL search path | A `.vst3` in a known folder |
| What it exports | Every function a program may call | A factory, and a start and a stop function |
| How it is linked | Often through an import library, when the program is built | Never: the host was built without knowing the plug-in exists |
| How it grows | New exports; an old one must keep its signature | New interfaces with new IDs; a published one is never changed |
| When its objects die | As its documentation says | When the last reference is released |

Three of these rows matter in NeonSynth's code.

**One copy, many instances.** Everything that belongs to one synth is a member of its `NeonSynthProcessor`, because a mutable static would be shared by every instance in the project. The few that exist are meant to be shared: `loggingInstances` in `src/plugin/MidiLogger.cpp`, for example, numbers the instances in this process that write a MIDI log, so that each gets a file of its own. JUCE does the same with its message manager, which all the instances in one module share.

**The class ID is the plug-in's name for life.** A project stores the class ID, not the file name. JUCE builds it from the two four-letter codes in `CMakeLists.txt`: the processor's ID in `moduleinfo.json` is `ABCDEF019182FAEB4175447342615379`, and its last eight bytes, `41754473 42615379`, are the ASCII for `AuDs` and `BaSy`. They date from AudioDSP and BasicSynth, the earlier names of the publisher and the synth, and the comment beside them says why they stay: with other codes, every saved project would look for a plug-in that is no longer there.

**The boundary is also a border for trust.** The host's audio thread calls straight into the DLL, with nothing in between to catch a fault or a delay. A crash in NeonSynth takes the project with it, and a lock in `processBlock` stops every track. The rules of Chapter 19 are the price of being a DLL.

One difference between systems is worth knowing. A Windows DLL exports only what it is told to, hence the three names above. A Linux shared object exports every symbol that is not hidden. JUCE's and NeonSynth's C++ is compiled hidden, but the Linux build still shows about 250 exported functions, nearly all from the C image and audio codecs that JUCE compiles in (WebP and Opus), whose headers mark their functions as exported. A host does not mind, because it asks only for the names it knows, and `dlopen` keeps a library's symbols to itself unless it is told otherwise.

#### A host in C

The program below is a very small host, in plain C and with no SDK, to show that nothing is hidden. It loads the module, finds the exports, lists the classes, creates a NeonSynth, asks it for its second interface, and gives it all back. An `Object` is a pointer to a table, and each call names its slot.

<!-- listing: vst3_module.c -->
```c
/* Opens a VST3 as the shared library it is, and asks it for one object. No SDK, no C++.
 *
 * Linux:    cc vst3_module.c -o vst3_module -ldl
 *           ./vst3_module NeonSynth.vst3/Contents/x86_64-linux/NeonSynth.so
 * Windows:  cl vst3_module.c
 *           vst3_module NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #define CALL __stdcall
  #define OPEN(path)        ((void*) LoadLibraryA (path))
  #define FIND(lib, name)   ((void*) GetProcAddress ((HMODULE) (lib), name))
  #define ENTRY "InitDll"
  #define EXIT  "ExitDll"
  /* On Windows the first eight bytes of an ID are stored as in a COM GUID. */
  #define ID(a, b, c, d) { B0 (a), B1 (a), B2 (a), B3 (a), \
                           B2 (b), B3 (b), B0 (b), B1 (b), BE (c), BE (d) }
#else
  #include <dlfcn.h>
  #define CALL
  #define OPEN(path)        dlopen (path, RTLD_LAZY)
  #define FIND(lib, name)   dlsym (lib, name)
  #define ENTRY "ModuleEntry"
  #define EXIT  "ModuleExit"
  #define ID(a, b, c, d) { BE (a), BE (b), BE (c), BE (d) }
#endif
#define B0(x) (uint8_t) (x)
#define B1(x) (uint8_t) ((x) >> 8)
#define B2(x) (uint8_t) ((x) >> 16)
#define B3(x) (uint8_t) ((x) >> 24)
#define BE(x) B3 (x), B2 (x), B1 (x), B0 (x)

/* Any VST3 object, seen from C: its first field points to a table of functions. */
typedef struct Object { void** table; } Object;

/* The slots of IPluginFactory. The first three belong to FUnknown, so every table has them. */
enum { queryInterface, addRef, release,
       getFactoryInfo, countClasses, getClassInfo, createInstance };

typedef struct
{
    uint8_t cid[16];
    int32_t cardinality;
    char    category[32], name[64];
} ClassInfo;

typedef int32_t  (CALL *QueryFn)  (Object*, const uint8_t* iid, Object** result);
typedef uint32_t (CALL *CountFn)  (Object*);                      /* release, countClasses */
typedef int32_t  (CALL *InfoFn)   (Object*, int32_t index, ClassInfo* info);
typedef int32_t  (CALL *CreateFn) (Object*, const uint8_t* cid, const uint8_t* iid,
                                   Object** result);

/* The module's exports. InitDll takes no argument; in 64-bit code it ignores the one it gets. */
typedef Object* (CALL *FactoryFn) (void);
typedef bool    (*EnterFn) (void* lib);
typedef bool    (*LeaveFn) (void);

/* IComponent and IAudioProcessor, from the SDK's headers. */
static const uint8_t componentId[16] = ID (0xE831FF31u, 0xF2D54301u, 0x928EBBEEu, 0x25697802u);
static const uint8_t processorId[16] = ID (0x42043F99u, 0xB7DA453Cu, 0xA569E79Du, 0x9AAEC33Du);

int main (int argc, char** argv)
{
    void* lib = argc > 1 ? OPEN (argv[1]) : NULL;
    if (lib == NULL) { puts ("cannot load the module"); return 1; }

    /* 1. The library's own exports, found by name. */
    FactoryFn getFactory = (FactoryFn) FIND (lib, "GetPluginFactory");
    EnterFn   enter      = (EnterFn)   FIND (lib, ENTRY);
    LeaveFn   leave      = (LeaveFn)   FIND (lib, EXIT);
    if (! getFactory || ! enter || ! leave) { puts ("not the exports of a VST3"); return 1; }
    if (! enter (lib)) { puts ("the module refused to start"); return 1; }

    /* 2. The factory. From here on nothing is found by name: calls go through tables. */
    Object* factory = getFactory();
    ClassInfo info, audio = { { 0 }, 0, "", "" };
    int32_t count = (int32_t) ((CountFn) factory->table[countClasses]) (factory);
    for (int32_t i = 0; i < count; ++i)
    {
        ((InfoFn) factory->table[getClassInfo]) (factory, i, &info);
        printf ("class %d: %s (%s)\n", (int) i, info.name, info.category);
        if (strcmp (info.category, "Audio Module Class") == 0) audio = info;
    }

    /* 3. One instance, asked for as an IComponent, then asked for its other face. */
    Object *component = NULL, *processor = NULL;
    ((CreateFn) factory->table[createInstance]) (factory, audio.cid, componentId, &component);
    if (component == NULL) { puts ("no instance"); return 1; }
    ((QueryFn) component->table[queryInterface]) (component, processorId, &processor);
    printf ("IComponent: yes, IAudioProcessor: %s\n", processor != NULL ? "yes" : "no");
    if (processor == NULL) return 1;

    /* 4. Give everything back. The object deletes itself, inside the library that made it. */
    unsigned one  = ((CountFn) processor->table[release]) (processor);
    unsigned none = ((CountFn) component->table[release]) (component);
    printf ("references left: %u, then %u\n", one, none);
    ((CountFn) factory->table[release]) (factory);
    leave();
    return 0;
}
```

```text
class 0: NeonSynth (Audio Module Class)
class 1: NeonSynth (Component Controller Class)
IComponent: yes, IAudioProcessor: yes
references left: 1, then 0
```

One object answered to both interfaces, and its count shows it: two references, one for each pointer the host was given. A real host goes on where this one stops. It passes itself to `initialize`, connects the controller, and starts the sequence of §20.6 that ends in `process`. The program leaves the module loaded and lets the end of the process unmap it.

The listing is a file in [`docs/theory/listings`](listings/), compiled and run against each build by `tests/run_listings.py`, on Linux and on Windows. To do the same from Python, with a library that does the hosting, see §21.1.

**Repository reading:** [`CMakeLists.txt`](https://github.com/kv244/NeonSynth/blob/v1.18.4/CMakeLists.txt) (`juce_add_plugin`, with the two codes), [`installer.nsi`](https://github.com/kv244/NeonSynth/blob/v1.18.4/installer.nsi), [`src/plugin/MidiLogger.cpp`](https://github.com/kv244/NeonSynth/blob/v1.18.4/src/plugin/MidiLogger.cpp). In JUCE 9.0.7: `modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp`, from `initModule` to the end, and `VST3/juce_VST3ModuleInfo.h` beside it; in the VST3 SDK, whose comments are a good second text: `pluginterfaces/base/funknown.h` and `ipluginbase.h`, and `public.sdk/source/vst/hosting/module_win32.cpp`.

### 20.11 The visualizer: a second window drawn by OpenGL (v1.18.4)

The Standalone has a second window that draws the wave as a landscape, made for a second screen or a projector (the user manual says how to use it). This section is for the programmer: how the window is fed, how it is drawn, which thread owns what, and how it was kept from flashing. It adds no parameter, puts nothing in the session and does not change the audio. `tests/VisualizerTests.cpp` checks that.

**One reader.** The HEARD tap is a triple buffer with one reader, and the scope's FIFO has one reader too (Chapter 19). A second reader would take frames away from SHAPE and SCOPE. So the visualizer reads neither. The editor's timer reads both, 30 times a second, and hands on what it read:

```cpp
    // v1.18.2: the HEARD tap read once a tick, for the SHAPE strip, SLOW and the visualizer (one reader).
    const HeardCycle::Frame* heard = synthProcessor.readHeardCycle (heardFrame) ? &heardFrame : nullptr;
    // ...
    if (visualizer != nullptr)
        visualizer->tick (heard, sourceIsHeard, history, sampleRate, lowestHz);   // v1.18.4
```

`VisualizerFeed` turns that into one cycle of 256 points. For the Oscillator and Random sources it is the HEARD frame, with the empty phase bins filled. For Sample and Granular it is one period of the output at the lowest note, started at a rising zero crossing. While the window is open, `HeardWish::visualizer` keeps the tap on.

**A scene is an interface.** The window and its canvas know nothing about landscapes. They know `VisualizerScene`:

```cpp
    virtual void setDetail (int detail) = 0;

    /** Moves the scene on by one tick. */
    virtual void step (const VisualizerInput& input) = 0;

    /** The whole picture, w by h pixels, with JUCE's own drawing. */
    virtual void drawSoftware (juce::Graphics& g, int w, int h) = 0;

    /** With an OpenGL context active: makes what drawGl needs. Returns why it could not, or an empty string. */
    virtual juce::String createGl() = 0;
    /** The whole picture into the framebuffer that is bound, w by h pixels. */
    virtual void drawGl (int w, int h) = 0;
    /** Frees what createGl made; called while its context is still active. Safe if createGl failed. */
    virtual void destroyGl() = 0;
```

`LandscapeScene` is the only one so far. It keeps the last 48 cycles, with its glints and dust.

**Who owns the scene.** After it is built, a scene belongs to the thread that draws it: OpenGL's thread, or the software painter's, never both. So the scene needs no lock. The message thread only puts each tick into a short queue:

```cpp
    {
        const std::scoped_lock lock (waitingLock);
        if ((int) waiting.size() >= waitingLimit)
            waiting.erase (waiting.begin());
        waiting.push_back (input);
    }
```

The drawing thread takes all that has arrived, steps the scene once for each tick, and draws once:

```cpp
bool VisualizerCanvas::catchUp()
{
    {
        const std::scoped_lock lock (waitingLock);
        std::swap (waiting, taken);
        waiting.clear();
    }
    for (const auto& input : taken)
        scene->step (input);
    if (taken.empty())
        return false;
    scene->setDetail (pace.next ((int) taken.size()));
    return true;
}
```

A slow computer therefore draws fewer pictures, but the landscape still moves at the right speed. The queue holds 48 ticks, the depth of the landscape; anything older would not be seen. None of this is near the audio thread.

**Projection.** A point of a line is $(x, y, z)$: $x = 4.6\,(k/255 - \tfrac12)$ across the cycle, $y = 0.62\,v_k$ for the wave's value $v_k$, and $z = -1.25 + 4.6\,r/47$ going back, where row $r = 0$ is the newest. `Camera::project` turns it by the yaw $\psi$ about the upright axis, then tilts it by the pitch $\theta$, then moves it away by the distance $d$:

$$
\begin{aligned}
x' &= x\cos\psi + z\sin\psi, \qquad & z_1 &= -x\sin\psi + z\cos\psi, \\
y' &= (y - y_c)\cos\theta - z_1\sin\theta, \qquad & z' &= (y - y_c)\sin\theta + z_1\cos\theta + d .
\end{aligned}
$$

The perspective divide scales by the distance, $f = 1.25\,h/z'$, and the pixel is $(w/2 + x' f,\; h/2 - y' f)$. A point with $z' < 0.1$ is not drawn. The camera has $\theta = -0.46$ rad, $d = 3.7$ and $y_c = -0.28$, and it sways with $\psi = 0.26 \sin(0.6\,t + 0.4)$, where $t$ is the tick count divided by 30.

**Painter's algorithm.** There is no depth buffer. The rows are drawn from the back to the front. Under each line is an opaque dark body that reaches down to a floor, so each row hides the parts of the rows behind that are below it. The front row's floor is lower, and its body fades into the background. Glints and dust are drawn last, over the lines.

**One buffer, one draw call.** `LandscapeGl` projects the scene on the processor, just as the software renderer does, and builds one list of vertices and one list of indices. Each vertex has a position in pixels, two numbers for the shader, a colour, and a *kind*: flat, line, front body, halo, dot or star. Each picture uploads both buffers and draws them with a single `glDrawElements (GL_TRIANGLES, ...)`. The order of the triangles is the order of the painting. Nothing depends on the driver's own line or point drawing, which differs between drivers.

**Antialiasing by distance.** A line is a strip of triangles, a pixel wider on each side than the line. Each vertex carries its signed distance from the middle, in pixels, and the half width. The fragment shader fades the alpha over the last pixel:

```text
            if (fkind == 1)        // line: distance from its middle, half its width
                c.a *= clamp (fuv.y + 0.5 - abs (fuv.x), 0.0, 1.0);
```

The interpolator gives every pixel its own distance, so the edge is smooth at any angle and no multisampling is needed. Dots and stars do the same with a radius, and use `fwidth` to find the size of a pixel.

**The pace governor.** `VisualizerCanvas::Pace` looks at 30 pictures at a time. A picture that covered more than one tick was late. If 10 or more were late, the scene gets less detail: first less dust, then no dust, then no glints. The lines always stay. After 10 windows with no late picture it gets more again. A level that has been raised and failed is not tried a third time:

```cpp
    const bool slow = late >= tooMany;
    calm = late == 0 ? calm + 1 : 0;
    pictures = late = 0;
    if (slow && level > 0)
    {
        if (raised)
            ceiling = level - 1;   // it has tried this level twice: stay below it
        --level;
        raised = false;
        calm = 0;
    }
    else if (calm >= calmWindows && level < ceiling)
    {
        ++level;
        raised = true;
        calm = 0;
    }
```

**The software fallback.** A driver can refuse OpenGL 3.2 with a reason, or by never drawing. So the canvas gives up on OpenGL if `createGl` returns a reason, or if the window has been shown for 60 ticks (2 s) without a picture. It then detaches the context and starts a background thread that paints with JUCE's own drawing, at most 720 lines high. `paint` only stretches the finished picture over the window, so the synth's controls stay quick.

**Full screen without kiosk mode.** JUCE has a kiosk mode, but on Windows it ends as soon as another program is clicked, and a teacher clicks their slides while the class watches the wave. So F11 opens a second, borderless window the size of the screen, and moves the canvas into it:

```cpp
        canvas.leaveWindow();
        clearContentComponent();
        screenFiller = std::make_unique<ScreenFiller> (*this, display->logicalBounds.getSmallestIntegerContainer());
        setVisible (false);
        ticksStill = 0;
        juce::Desktop::setScreenSaverEnabled (false);   // a class may watch for minutes with no key pressed
```

`leaveWindow` detaches the OpenGL context before the canvas moves, and `enterWindow` attaches it in the new window. JUCE 9.0.7 does let go of OpenGL by itself, but only once the canvas is in its new window. On Linux the old window then keeps a pointer to the freed context and crashes when it is next shown. A key or a double-click does not move the canvas at once: it posts the change through an `AsyncUpdater`, so the canvas is not moved inside its own event.

**Motion safety.** A large bright picture that jumps with every note can flash, and flashing can harm people with photosensitive epilepsy. `VisualizerFeed::finish` limits how fast the wave may change. First it rounds off fine detail, with four passes of a 1-2-1 average round the cycle. It scales the wave by a range that follows the loudest recent cycle, $R \leftarrow \max(\text{peak},\; 0.998\,R,\; 0.05)$. Then, for the new cycle $u = \text{smoothed}/R$ and the cycle on screen $s$:

$$
\Delta = \frac{1}{256}\sum_k \lvert u_k - s_k\rvert, \qquad
A \leftarrow A + 0.05\,(\Delta - A), \qquad
\alpha = \min\left(0.6,\; \frac{0.014}{\max(A,\,10^{-6})}\right), \qquad
s_k \leftarrow s_k + \alpha\,(u_k - s_k).
$$

$A$ is the *agitation*, a running average of how much the wave has been jumping over about the last second. A calm wave is followed quickly, 60% of the way each tick. A wave that keeps jumping is followed more slowly, so that a tick changes it by roughly 0.014 of full scale on average. The brightness never jumps with a note; only the number of sparks does.

**Measuring the flashes.** WCAG 2.3.1 allows no more than three flashes a second, unless the flashing area is small. The test draws the software picture, averages it to 192 by 108 points of relative luminance, and counts at each point the opposing changes of 10% or more. A flash is a pair of them. Then it looks for the worst window, a third of the picture wide and high, and asks what share of it flashed more than three times within a second. The limit is 25%. `VisualizerTests` first shows the meter a blinking screen, to see that it catches it. Then it plays a few lively factory presets at 7.5 notes a second, and feeds the scene a new random wave every tick. With `--every-preset` it plays all 160 presets: the worst reached 20.6%. Run that again when presets are added. This measures the general flash limit on these sounds; it does not measure the red flash limit, and it is not a medical guarantee.

#### Why OpenGL and not JUCE's own drawing

The target was 30 pictures a second, which leaves 33 ms for each. These figures were measured on 24 December 2026 on one Windows laptop (Intel i7-1185G7 with Iris Xe graphics, a 1080p screen), with a prototype of the same scene:

| Way of drawing | Pictures a second | Time for one picture |
|---|---|---|
| JUCE, Direct2D | 7 | 121 ms |
| JUCE software renderer | 19 | 42 ms |
| JUCE software renderer on a background thread | 17 | - |
| OpenGL, 1080p | 30 | 4 ms |
| OpenGL, 4K, drawn off-screen | - | 9 ms |
| Software at 720 lines on a background thread | 29.8 | 16 ms |

A real 4K screen has not been tested. The likely reason for the gap, offered as an explanation and not measured, is that every picture rebuilds dozens of long antialiased paths. JUCE's renderers have to work out each path's coverage again every time, while the OpenGL code only sends triangles and lets the graphics processor fill them. The last row is why the fallback stops at 720 lines.

**Repository reading:** `src/gui/Visualizer.h`, `src/gui/VisualizerFeed.cpp`, `src/gui/VisualizerScene.h`, `src/gui/VisualizerCanvas.cpp`, `src/gui/VisualizerWindow.h`, `src/gui/LandscapeScene.h`, `src/gui/LandscapeGl.cpp` (their comments say more), and `tests/VisualizerTests.cpp`.

## 21. Programming NeonSynth from Python

> **Volume 2 and Volume 1.** This book is Volume 2 of NeonSynth's documentation, for programmers. Volume 1, [the user manual](../NeonSynth-User-Manual.md), is for sound designers and synthesists, and needs no programming: it says what each control does, and this chapter does not repeat it. Here the plug-in is a function from MIDI and parameter values to audio.

NeonSynth is a VST3, and a VST3 is a file that Python can load. With the pedalboard library a script can open the plug-in, set its parameters, play it with MIDI, render the result to a file, and save or restore its whole session. No host, no sound card and no window is needed. The project does this for its own tests (`test_midi.py`), for its eleven demo pieces (`docs/demo`) and for the clips of every factory preset (`demos/`). This chapter shows how, with one short script for each step.

The scripts are real files in [`docs/theory/listings`](listings/), and the listings below are copies of them. Two checks keep them honest. `build_book.py --check` fails if a listing in this chapter differs from its file, and `tests/run_listings.py` runs every file against the built VST3 in CI (§21.9). Each script takes the path of the VST3 as its first argument and, where it writes files, a folder as its second (a temporary one by default). They need numpy, mido and pedalboard (`pip install -r requirements-test.txt`), as the other Python tests do.

A few facts hold for all of them.

- **The path.** On Linux and macOS the argument is the `NeonSynth.vst3` bundle. On Windows pedalboard needs the DLL inside it, `NeonSynth.vst3/Contents/x86_64-win/NeonSynth.vst3`; the repository's scripts pick it with a small `plugin_path` function.
- **No display.** The plug-in's editor is built into the same binary. On a Linux machine with no display, run the script under `xvfb-run -a`, as CI does.
- **Time is in seconds.** MIDI messages carry their time in seconds from the start of the `process` call, and `process` returns an array of shape (channels, samples), at the sample rate you give it. NeonSynth's output is stereo.
- **Offline is not real time.** A render runs as fast as the processor allows. Nothing here tests the real-time rules of Chapter 19: those are tested in C++ (`RealtimeSafetyTests`).

### 21.1 Loading the VST3

`pedalboard.load_plugin` returns an object that is the plug-in: its parameters are attributes, and `process` renders. The script prints what it finds and asserts the two facts the later sections rely on, that NeonSynth is an instrument and that it has at least the 105 parameters of the reference list.

<!-- listing: 01_load.py -->
```python
"""Loads the NeonSynth VST3 with pedalboard and looks at it.

python 01_load.py path/to/NeonSynth.vst3
"""

import sys

import pedalboard

plugin = pedalboard.load_plugin(sys.argv[1])
print(plugin.name, "with", len(plugin.parameters), "parameters")
print("the first five:", list(plugin.parameters)[:5])
print("source is", plugin.source, "and cutoff is", plugin.cutoff, "Hz")
programs = plugin.parameters["program"].valid_values
print(len(programs), "factory presets; the first is", programs[0])
assert plugin.is_instrument and len(plugin.parameters) >= 105
```

The count is 107 and not 105 because the host-facing wrapper adds two parameters of its own, `bypass` and `program`. `program` is the factory bank as the host sees it (§20.6): its `valid_values` are the preset names in menu order, and choosing one loads that preset.

### 21.2 Setting parameters by name

Every parameter is an attribute of the plug-in object, named after the control's display name: lower case, every run of other characters replaced by one underscore, and the unit appended when there is one. "Cutoff" is `cutoff`, "Filter Enabled" is `filter_enabled`, and "Output Gain" with the label dB is `output_gain_db`. Values are in the units the control shows: `cutoff` in hertz, `attack` in seconds, a choice by its text (`"Sawtooth"`, `"Granular"`), a switch as `True` or `False`. Underneath, each parameter's `raw_value` is the VST3's normalised 0 to 1, which is what a host automates; `test_midi.py` uses it where it needs the exact position on a skewed range.

The parameter list is append-only. A parameter is never renamed, moved, re-ranged, given another default or another list of choices, or removed; a new one is added at the end (§19, and `ParameterLayoutTests`, which compares the plug-in with `tests/parameter-layout.txt` line by line). A script that sets parameters by name therefore keeps working across releases, and a session saved by an earlier release loads the same. The same file is the list of names to use: its lines are numbered, and the name of line n is the n-th key of `plugin.parameters`.

<!-- listing: 02_params.py -->
```python
"""Sets parameters by name, and checks the names against tests/parameter-layout.txt.

python 02_params.py path/to/NeonSynth.vst3
"""

import re
import sys
from pathlib import Path

import mido
import numpy as np
import pedalboard

SR = 48000


def set_params(plugin, **values):
    """Like setattr, but an unknown name is an error, not a silent no-op."""
    for name, value in values.items():
        plugin.parameters[name]  # KeyError if there is no such parameter
        setattr(plugin, name, value)


def note(plugin, key=57, seconds=1.0):
    on = mido.Message("note_on", note=key, velocity=100, time=0.0)
    off = mido.Message("note_off", note=key, time=seconds)
    return plugin.process([on, off], seconds + 0.5, SR, reset=True)


plugin = pedalboard.load_plugin(sys.argv[1])
set_params(
    plugin,
    waveform="Sawtooth",
    filter_enabled=True,
    cutoff=300.0,
    filter_resonance=20.0,
)
dark = note(plugin)
set_params(plugin, cutoff=6000.0)
bright = note(plugin)
print("peak", abs(dark).max(), "then", abs(bright).max())
assert abs(bright).max() > 0.01 and not np.array_equal(dark, bright)

try:
    set_params(plugin, cutof=300.0)
except KeyError as error:
    print("a misspelt name is caught:", error)
else:
    raise SystemExit("cutof was accepted")

# The reference list is append-only: every name in it must still be there, in place.
# pedalboard's name for a parameter: its display name and unit, lower case, with _.
layout = Path(__file__).resolve().parents[3] / "tests" / "parameter-layout.txt"
names = list(plugin.parameters)
for index, line in enumerate(layout.read_text(encoding="utf-8").splitlines()):
    shown = re.match(r'\d+ \w+ v\d+ "([^"]*)"', line).group(1)
    unit = re.search(r'label "([^"]*)"', line)
    expected = re.sub(
        r"[^a-z0-9]+", "_", f"{shown} {unit.group(1) if unit else ''}".lower()
    ).strip("_")
    assert names[index] == expected, f"line {index}: {names[index]} is not {expected}"
print("all", index + 1, "reference parameters are where the list puts them")
```

The script's `set_params` guards against one trap. Assigning to a name the plug-in does not have, as in `plugin.cutof = 300.0`, does not fail: Python simply makes a new attribute, and the sound stays as it was. Looking the parameter up first (`plugin.parameters[name]`) raises `KeyError` for a misspelt name. The demos assign directly, and a render that comes out unchanged is how a typing mistake shows itself; the guard is worth its one line. The last part of the script reads the reference list and checks that every name in it is still at its place, which is the append-only rule seen from Python.

### 21.3 Sending MIDI

pedalboard takes `mido` messages. `note_on`, `note_off`, `control_change` and `pitchwheel` all work, and their `time` attribute is the moment they happen, in seconds from the start of the call. A list for one call should be in time order (the demos sort theirs).

<!-- listing: 03_midi.py -->
```python
"""Plays notes, the mod wheel, a pitch bend and a sustain pedal with mido messages.

python 03_midi.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Sawtooth"
plugin.sustain = 0.8
plugin.release = 0.4

# time is in seconds from the start of the call to process()
events = [
    mido.Message("note_on", note=57, velocity=100, time=0.0),  # A3
    mido.Message("note_on", note=64, velocity=80, time=0.0),  # E4 with it
    mido.Message("control_change", control=1, value=0, time=0.5),  # mod wheel (CC 1)
    mido.Message("control_change", control=1, value=127, time=1.5),
    mido.Message("pitchwheel", pitch=-4096, time=2.0),  # a bend, -8192 to 8191
    mido.Message("pitchwheel", pitch=0, time=2.5),
    mido.Message(
        "control_change", control=64, value=127, time=2.6
    ),  # sustain pedal down
    mido.Message("note_off", note=57, time=2.8),
    mido.Message("note_off", note=64, time=2.8),
    mido.Message(
        "control_change", control=64, value=0, time=3.2
    ),  # the notes release here
]
audio = plugin.process(events, 4.5, SR, reset=True)  # (channels, samples), float32
assert audio.shape == (2, int(4.5 * SR))


def heard(a, b):
    return float(np.sqrt(np.mean(audio[:, int(a * SR) : int(b * SR)] ** 2)))


print(
    "held",
    heard(0.2, 2.8),
    "; on the pedal",
    heard(2.9, 3.1),
    "; after it",
    heard(4.0, 4.5),
)
assert min(heard(0.2, 2.8), heard(2.9, 3.1)) > 0.01 > heard(4.0, 4.5)

with AudioFile(str(out / "midi.wav"), "w", SR, 2, bit_depth=24) as f:
    f.write(audio)
print("wrote", out / "midi.wav")
```

The mod wheel is controller 1 (vibrato depth, §11.2), the pitch wheel is `pitchwheel` from −8192 to 8191 (its range in semitones is BEND RANGE, 2 by default), and the sustain pedal is controller 64, which JUCE's synthesiser honours: the keys are up at 2.8 s in the script, the notes keep sounding until the pedal comes up at 3.2 s, and then the 0.4 s release runs out. Appendix D lists the messages the plug-in reads.

One rule matters in longer scripts. A message timed at or after the end of the call is dropped, not carried over (a note-on at 0.5 s in a 0.5 s call is never heard), while a note that is already sounding does carry on into the next call when `reset` is false. So a note-off that lands past the end of a chunk is lost and the note hangs. §21.4 shows how the demos avoid it.

### 21.4 Rendering offline in chunks

One `process` call renders one stretch of audio with the parameters as they were at its start. To move a knob during a render, as an automation lane does, the script renders in short chunks and sets the parameters between them. The demos use 25 ms (`STEP = 0.025`). The plug-in smooths its own parameters (Chapter 19's table of application policies), so a step of 25 ms is heard as a smooth sweep.

<!-- listing: 04_chunks.py -->
```python
"""Renders offline in 25 ms chunks, moving the cutoff between chunks (an automation lane).

python 04_chunks.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
STEP = 0.025  # seconds per chunk: how often the "knob" moves
SECONDS = 4.0
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Sawtooth"
plugin.sustain = 1.0

# Whole samples, so that a message a rounding error before a chunk's end is not lost:
# each message goes to the chunk its sample falls in, with its time inside that chunk.
chunk = int(round(STEP * SR))
chunks = int(round(SECONDS / STEP))
queued = [[] for _ in range(chunks)]
for key, on, off in [(45, 0.0, 3.5), (52, 0.0, 3.5)]:
    for message, when in [
        (mido.Message("note_on", note=key, velocity=100), on),
        (mido.Message("note_off", note=key), off),
    ]:
        sample = int(round(when * SR))
        index = min(chunks - 1, sample // chunk)
        queued[index].append(message.copy(time=(sample - index * chunk) / SR))

pieces = []
for index in range(chunks):
    t = index * STEP
    plugin.cutoff = 200.0 * (40.0) ** (t / SECONDS)  # 200 Hz to 8 kHz, exponential
    messages = sorted(queued[index], key=lambda m: m.time)
    pieces.append(plugin.process(messages, STEP, SR, buffer_size=256, reset=index == 0))
audio = np.concatenate(pieces, axis=1)
assert audio.shape == (2, chunks * chunk)


def bright(a, b):
    """The share of the power above 2 kHz between a and b seconds."""
    mono = audio[:, int(a * SR) : int(b * SR)].sum(axis=0)
    power = np.abs(np.fft.rfft(mono * np.hanning(len(mono)))) ** 2
    freqs = np.fft.rfftfreq(len(mono), 1 / SR)
    return power[freqs > 2000].sum() / power.sum()


print("above 2 kHz: first second", bright(0.2, 1.0), "last second", bright(2.5, 3.5))
assert bright(2.5, 3.5) > 10 * bright(0.2, 1.0)

with AudioFile(str(out / "chunks.wav"), "w", SR, 2, bit_depth=24) as f:
    f.write(audio)
```

Three details in it are the lessons of the demo scripts.

- **Whole samples.** Each message is converted to a sample number first, given to the chunk that sample falls in, and given a time relative to that chunk. Converting seconds to chunks with floating point gives, now and then, a message that lands a rounding error on the wrong side of a chunk's end, and it is dropped (§21.3).
- **Reset once.** `reset=index == 0` clears the plug-in's state before the first chunk only. Resetting every chunk would cut every note.
- **Concatenate at the end.** Each chunk is (2, 1200) at 48 kHz. `np.concatenate(..., axis=1)` joins them, and the assertion checks that no sample was lost.

The script then proves it did what it says: it measures the share of the power above 2 kHz in the first and the last second, and requires the last to be ten times the first (as the exponential cutoff sweep from 200 Hz to 8 kHz makes it).

### 21.5 Saving and restoring a session

The whole session, parameters and everything else, is `plugin.raw_state`, a `bytes` object. It is what a host stores in a project file. Assigning it back restores the session, and the script checks that the restored plug-in plays the same samples as before.

<!-- listing: 05_state.py -->
```python
"""Saves a session, changes the sound, restores it, and writes a pattern into it.

python 05_state.py path/to/NeonSynth.vst3 [out_folder]
"""

import re
import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard

from neonstate import edit_state

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())


def hold(plugin, key=57, seconds=1.0):
    messages = [
        mido.Message("note_on", note=key, velocity=100, time=0.0),
        mido.Message("note_off", note=key, time=seconds),
    ]
    return plugin.process(messages, seconds + 0.5, SR, reset=True)


plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Square"
plugin.cutoff = 900.0
plugin.echo_mix = 20.0
before = hold(plugin)

saved = plugin.raw_state  # bytes: the whole session, as a host would save it
(out / "session.bin").write_bytes(saved)

plugin.waveform = "Sine"  # change the sound ...
plugin.cutoff = 5000.0
plugin.echo_mix = 0.0
assert not np.allclose(hold(plugin), before)

plugin.raw_state = (out / "session.bin").read_bytes()  # ... and bring it back
assert plugin.waveform == "Square" and abs(plugin.cutoff - 900.0) < 9.0
assert np.allclose(hold(plugin), before, atol=1e-6), (
    "the restored session sounds different"
)
print("restored:", plugin.waveform, round(plugin.cutoff), "Hz, echo", plugin.echo_mix)

# What is not a parameter lives in the state's XML: the pattern, CHOP's depths, the
# harmonics and the sample. A pattern is sixteen <Step on note velocity [tie] [slide]/>.
steps = [(48, 110, ""), (48, 70, ""), (60, 100, "slide"), (55, 90, "")] * 4
pattern = (
    "<Pattern>"
    + "".join(
        f'<Step on="1" note="{note}" velocity="{velocity}"'
        + (f' {mark}="1"' if mark else "")
        + "/>"
        for note, velocity, mark in steps
    )
    + "</Pattern>"
)


def put_pattern(xml):
    changed, count = re.subn(
        r"<Pattern>.*?</Pattern>|<Pattern/>", pattern, xml, flags=re.S
    )
    assert count == 1, "no pattern in the state"
    return changed


edit_state(plugin, put_pattern)
plugin.sequencer_sync = False  # no host transport in a render: use the internal clock
plugin.sequencer_tempo = 120.0
plugin.sequencer_on = True
audio = plugin.process([], 3.0, SR, reset=True)
assert abs(audio).max() > 0.01, "the pattern did not play"
print("the sequencer played its pattern: peak", float(abs(audio).max()))
```

The restored cutoff reads 902 Hz and not 900: a parameter travels as a 32-bit float on its skewed range, so a value comes back to within a fraction of a percent, and the script compares with a tolerance. The audio, which is rendered from the restored value, is the same to 10<sup>−6</sup>.

What is not a parameter is not in the host's parameter list, so a script that wants it has to edit the state. That takes some unwrapping, which the second listing does once. pedalboard wraps the VST3 state as `<VST3PluginState><IComponent>…</IComponent>`; the base64 in it is JUCE's own, with the size in front and a dot, and little-endian bit order (not RFC 4648); behind the decoding is JUCE's binary XML (`copyXmlToBinary`: the magic "VC2!", a size, the text), followed by data the VST3 wrapper adds, which must be put back untouched. The plug-in's XML is a `<Parameters stateVersion="4">` element with a `<PARAM id value/>` for each parameter, then the sequencer's `<Pattern>`, CHOP's `<Chop pattern/>` and the `<Sample/>`. The CUSTOM harmonics and the drawn cycle (§2.8, §2.9) appear as `<Harmonics>` and `<Drawing>` only when they differ from a new session's (`FourierState`).

<!-- listing: neonstate.py -->
```python
"""Helpers for the plug-in's saved state, used by the listings that edit it.

pedalboard hands over the VST3 state as <VST3PluginState><IComponent>base64</IComponent>,
and JUCE's VST3 wrapper adds its own data after the plug-in's. The plug-in's block is
JUCE's "binary XML" (magic, size, XML text) in JUCE's own base64, with the size in
front and a dot.
This is the code of docs/demo/make_demo.py and render_machine_remembers.py, in one place.
"""

import re
import struct
import tempfile
from pathlib import Path

import pedalboard.io

MAGIC = 0x21324356  # "VC2!", JUCE's copyXmlToBinary
ALPHABET = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"


def xml_unwrap(data):
    """JUCE binary XML -> (text, whatever follows it)."""
    magic, length = struct.unpack("<II", data[:8])
    assert magic == MAGIC, "not a JUCE binary XML block"
    return data[8 : 8 + length].rstrip(b"\0").decode("utf-8"), data[8 + length :]


def xml_wrap(text):
    data = text.encode("utf-8") + b"\0"
    return struct.pack("<II", MAGIC, len(data)) + data


def b64encode(data):
    """JUCE's base64, a little-endian bit stream, byte by byte (a sample is large)."""
    chars, accumulator, bits = [], 0, 0
    for byte in data:
        accumulator |= byte << bits
        bits += 8
        while bits >= 6:
            chars.append(ALPHABET[accumulator & 63])
            accumulator >>= 6
            bits -= 6
    if bits:
        chars.append(ALPHABET[accumulator & 63])
    return f"{len(data)}." + "".join(chars)


def b64decode(text):
    size, chars = text.split(".", 1)
    lookup = {c: i for i, c in enumerate(ALPHABET)}
    data, accumulator, bits = bytearray(), 0, 0
    for c in chars:
        accumulator |= lookup[c] << bits
        bits += 6
        while bits >= 8:
            data.append(accumulator & 255)
            accumulator >>= 8
            bits -= 8
    assert len(data) == int(size), "the size in front does not match the data"
    return bytes(data)


def edit_state(plugin, edit):
    """Runs edit(xml) -> xml on the plug-in's own XML and loads the result back."""
    outer, tail = xml_unwrap(plugin.raw_state)
    match = re.search(r"<IComponent>([^<]*)</IComponent>", outer)
    inner, private = xml_unwrap(b64decode(match.group(1)))
    component = b64encode(xml_wrap(edit(inner)) + private)
    plugin.raw_state = (
        xml_wrap(outer[: match.start(1)] + component + outer[match.end(1) :]) + tail
    )


def embedded_flac(path):
    """A WAV as 24-bit FLAC in JUCE's base64: how a session carries a sample."""
    with pedalboard.io.AudioFile(str(path)) as source:
        audio, rate, channels = (
            source.read(source.frames),
            source.samplerate,
            source.num_channels,
        )
    with tempfile.TemporaryDirectory() as folder:
        flac = Path(folder) / "sample.flac"
        with pedalboard.io.AudioFile(
            str(flac), "w", rate, channels, bit_depth=24
        ) as target:
            target.write(audio)
        return b64encode(flac.read_bytes())
```

`edit_state` is the whole interface: it decodes, hands the XML text to a function, and encodes and loads the result. The last part of the previous listing uses it to write a sixteen-step pattern with a slide, and then plays the pattern on the internal clock (`sequencer_sync=False`: a render has no host transport). One caution. The format is the plug-in's own and is read defensively (§19: a damaged element gives a new session's value), but a script that edits it depends on the element names, which are not part of the parameter list's append-only promise. An edit starts from the plug-in's current state, so the parameters set before it are kept.

### 21.6 Loading a sample

A sample is part of the session. The plug-in saves it inside the state as 24-bit FLAC in the same base64, in a `<Sample name flac hash/>` element; since v1.16.1 a path alone is not read, and the sample would show as missing. So a script loads a sample by writing that element, which is what `load_sample` in `render_machine_remembers.py` does. The listing makes its own sample, a decaying A3 with three overtones, so that it needs no file, and then checks what an ear would: the pitch.

<!-- listing: 06_sample.py -->
```python
"""Loads a sample into the session: the WAV goes into the state as 24-bit FLAC.

python 06_sample.py path/to/NeonSynth.vst3 [out_folder]
"""

import re
import sys
import tempfile
from pathlib import Path
from xml.sax.saxutils import quoteattr

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from neonstate import edit_state, embedded_flac

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

# A one-second sample made here: a decaying A3 (220 Hz) with a few overtones.
t = np.arange(SR) / SR
tone = (
    sum(np.sin(2 * np.pi * 220 * k * t) / k for k in (1, 2, 3, 5))
    * np.exp(-3 * t)
    * 0.3
)
wav = out / "pluck.wav"
with AudioFile(str(wav), "w", SR, 1, bit_depth=24) as f:
    f.write(tone.astype(np.float32)[None, :])

plugin = pedalboard.load_plugin(sys.argv[1])
element = f"<Sample name={quoteattr(wav.name)} flac={quoteattr(embedded_flac(wav))}/>"
edit_state(
    plugin, lambda xml: re.sub(r"<Sample\b[^>]*/>", lambda _: element, xml, count=1)
)

# The plug-in reads the sample when the state is set; the proof is in the sound, below.
plugin.source = "Sample"
plugin.sample_root = 57  # the sample is an A3: key 57 plays it unshifted
plugin.sample_loop = "One-shot"


def play(key):
    messages = [
        mido.Message("note_on", note=key, velocity=100, time=0.0),
        mido.Message("note_off", note=key, time=0.8),
    ]
    return plugin.process(messages, 1.2, SR, reset=True)


def pitch(audio):
    mono = audio.sum(axis=0)[: SR // 2]
    spectrum = np.abs(np.fft.rfft(mono * np.hanning(len(mono))))
    return float(np.argmax(spectrum)) * SR / len(mono)


a3, a4 = play(57), play(69)
print("A3 plays at", round(pitch(a3)), "Hz; A4 at", round(pitch(a4)), "Hz")
assert abs(pitch(a3) - 220) < 6 and abs(pitch(a4) - 440) < 12
```

The default state holds `<Sample default="1"/>`, the built-in pad; the script replaces that element with its own. ROOT (`sample_root`) says which key plays the sample unshifted (§7.1), so with ROOT 57 an A4 plays an octave up, at 440 Hz, and the script measures both. The Granular source reads the same sample, so the same script serves a grain cloud (`source="Granular"`).

### 21.7 CUSTOM harmonics

CUSTOM plays a wave built from up to 32 harmonics, each with a level from 0 to 1 and a phase in radians (§2.8). The levels and phases are not parameters: only the switch `custom` and the count `harmonics` are. The 32 numbers live in the state's `<Harmonics levels phases/>` element, which the script writes with the same `edit_state`.

<!-- listing: 07_custom.py -->
```python
"""Sets CUSTOM's 32 harmonics (levels and phases) through the state, and measures them.

python 07_custom.py path/to/NeonSynth.vst3
"""

import sys

import mido
import numpy as np
import pedalboard

from neonstate import edit_state

SR = 48000
A3 = 220.0

# Level 1/k on odd k and 0 on even k is a square wave's series; phases are radians.
levels = [1.0 / k if k % 2 else 0.0 for k in range(1, 33)]
phases = [0.0] * 32
element = '<Harmonics levels="{}" phases="{}"/>'.format(
    " ".join(f"{x:.8g}" for x in levels), " ".join(f"{x:.8g}" for x in phases)
)

plugin = pedalboard.load_plugin(sys.argv[1])
edit_state(plugin, lambda xml: xml.replace("</Parameters>", element + "</Parameters>"))
plugin.custom = True  # play the harmonics instead of the waveform
plugin.harmonics = 32  # how many of them (1 to 32)
plugin.filter_enabled = False

messages = [
    mido.Message("note_on", note=57, velocity=100, time=0.0),
    mido.Message("note_off", note=57, time=1.5),
]
audio = plugin.process(messages, 2.0, SR, reset=True)
mono = audio.sum(axis=0)[SR // 2 : SR + SR // 2]  # one second, a whole number of cycles
spectrum = np.abs(np.fft.rfft(mono * np.hanning(len(mono))))


def level(k):
    return float(spectrum[int(round(k * A3 * len(mono) / SR))])


print("harmonics 1..6:", [round(level(k) / level(1), 3) for k in range(1, 7)])
assert abs(level(3) / level(1) - 1 / 3) < 0.05 and level(2) / level(1) < 0.01
```

A level of 1 is the fundamental of a full-height square wave: the series is scaled by 4/π, so levels 1/k on the odd k are the square wave of the SQUARE preset. The script measures harmonics 1 to 6 of A3 with a window and an FFT bin per harmonic (one second holds 220 whole cycles, so each harmonic sits on a bin), and requires the third to be a third of the first and the second to be absent.

### 21.8 Mixing stems to a WAV

The demos render one instance of the plug-in for each part and sum the results. A single instance would do for a chord, but not for parts that need different voices, glide or sources; and a stem per part can be balanced, panned or left out later. The last listing renders a bass, a pad and a lead, gives each a gain, sums them and writes the stems and the mix as 24-bit WAVs.

<!-- listing: 08_mix.py -->
```python
"""Renders three stems, one plug-in instance each, and mixes them to a WAV.

python 08_mix.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
BPM = 100.0
BEAT = 60.0 / BPM
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())


def stem(params, notes, seconds):
    """notes: (key, start beat, beats, velocity). One instance per stem."""
    plugin = pedalboard.load_plugin(sys.argv[1])
    for name, value in params.items():
        plugin.parameters[name]  # a misspelt name is an error
        setattr(plugin, name, value)
    messages = []
    for key, start, length, velocity in notes:
        messages.append(
            mido.Message("note_on", note=key, velocity=velocity, time=start * BEAT)
        )
        messages.append(
            mido.Message("note_off", note=key, time=(start + length) * BEAT)
        )
    return plugin.process(
        sorted(messages, key=lambda m: m.time), seconds, SR, reset=True
    )


SECONDS = 8 * BEAT + 2.0
bass = stem(
    dict(source="Random", cutoff=400.0, attack=0.004, release=0.2),
    [(33, 0, 1, 110), (33, 2, 1, 100), (36, 4, 1, 110), (31, 6, 1, 100)],
    SECONDS,
)
pad = stem(
    dict(waveform="Sawtooth", cutoff=1500.0, attack=0.4, release=1.2, stereo_width=1.0),
    [(57, 0, 8, 70), (60, 0, 8, 70), (64, 0, 8, 70)],
    SECONDS,
)
lead = stem(
    dict(waveform="Square", cutoff=3000.0, glide=60.0, voices=1),
    [(76, 1, 1, 100), (74, 2, 0.5, 90), (72, 2.5, 1.5, 95), (69, 5, 2, 100)],
    SECONDS,
)

mix = 0.5 * bass + 0.3 * pad + 0.35 * lead  # a gain per stem, then the sum
mix *= 10 ** (-1 / 20) / np.abs(mix).max()  # peak at -1 dBFS
for name, audio in [("bass", bass), ("pad", pad), ("lead", lead), ("mix", mix)]:
    assert np.isfinite(audio).all() and abs(audio).max() > 0.01, (
        f"{name} is silent or broken"
    )
    with AudioFile(str(out / f"{name}.wav"), "w", SR, 2, bit_depth=24) as f:
        f.write(np.ascontiguousarray(audio, dtype=np.float32))
print("wrote", out / "mix.wav", "peak", float(abs(mix).max()))
```

The mix is scaled so that its peak is −1 dBFS, as `render_presets.py` does for its clips, and each stem is checked to be finite and audible before it is written. Two of the stems use the Random source, and the grain clouds of the demos are random in part, but none of it is left to chance, so a render can be repeated.

**When two renders are identical.** Every random number in the plug-in comes from a generator with a seed, never from a clock or the system. `NeonSynthProcessor::reset()` (what `reset=True` asks for) puts each of them back at its start: every voice's `resetSeeds()` reseeds the Random source's levels and the noise from the voice's index, zeroes the note counter that seeds each note's grains (a `GrainCloud` xorshift generator, seeded from the key, the voice and that counter), sets the ring's carrier to phase 0 and clears the feedback loop; `modulation.reset()` puts the LFO at phase 0 and reseeds its Random shape; and the effects' delay lines and CHARACTER's memory are cleared. CHANCE is seeded from a fixed constant and the transport's start position (`StepSequencer`), so the same start gives the same steps. All the listings of this chapter pass `reset=True`. Measured with the Linux build of this release, in `pedalboard`, on one machine:

- `listings/08_mix.py` run twice into two folders: the three stems and the mix are byte-for-byte identical (the same SHA-256 for each file).
- Ten factory presets that use these generators (Shimmer Cloud, Drifting Cloud, Frozen Cloud and Tempo Cloud for grains; Random Pluck for the Random source; Generative Bells and Broken Arp for CHANCE; Sample-and-Hold Burble, Random Drift Pad and Computer Bleeps for the LFO's Random shape), each rendered for four seconds with three notes: two renders in two new instances, and two in one instance with `reset=True` between them, are all bit-identical (a maximum difference of 0).

**When they differ.**

- *Unreset state.* A second `process` call on an instance with `reset=False` carries on from the first: voices, grain generators, the note counter, the LFO and the tails of the effects are where the first render left them. In the same test it differed from the first render in every preset, by up to 0.66 (full scale is 1). A later `reset=True` brings back the first render exactly.
- *Block size, in the last bit.* The buffer size is a performance setting, not a musical one, and rendering with 512 or 64 samples instead of 8192 gave the same bits for Random Pluck, Generative Bells and Sample-and-Hold Burble. Shimmer Cloud, a grain cloud, differed by at most 3.4 × 10⁻⁸ (a rounding step of a 32-bit float at that level), so a grain render is float-equivalent, not bit-identical, between buffer sizes.
- *Another build, compiler, CPU or sample rate* was not tested. The seeds do not depend on them, but rounding can, so compare two files rather than assume they match; the project's own check is `tests/compare_versions.py`, which requires the old and the new build to agree sample for sample on its fixed set.
- *Different settings or notes*, of course, and the first note of a pattern whose steps are chance-driven if the transport starts at a different position.

So "the Random source and the grains are random" is true of what you hear within a render, and not of the render: with the same build, settings, MIDI and a reset, the same file comes out.

### 21.9 How the demos are rendered

The scripts of `docs/demo` are these listings grown up. `make_demo.py` is §21.4 and §21.5 with nine instances; `render_machine_remembers.py` and its stereo edition add §21.6 (a sample per part) and a MIDI score that is also written as files; `render_phase_transitions.py` renders three stages and feeds the earlier ones back in as samples. Each runs on its own.

`docs/demo/render_all.py` runs them all, at full length, and fills `demos/`, the folder the GitHub page plays:

```text
python docs/demo/render_all.py path/to/NeonSynth.vst3 [--wav-dir DIR] [--only NAME ...] [--zip]
```

It takes about 15 minutes. For each of the eleven pieces in its `DEMOS` table it does five things.

1. It runs the piece's script as a separate process, with a folder of its own under the WAV folder (`build/demo-wav/<name>` unless `--wav-dir` says otherwise) as the working directory, so that a script's stems and reports land there.
2. It encodes the piece's master WAV as a 128 kbps MP3 in `demos/<name>.mp3`, and copies the cue list (the start time of each part) where the script writes one. The MP3 is encoded in memory and written with up to five retries, because on Windows a player, Explorer's preview pane or a sync client can hold the old file open; a file that stays locked is reported at the end and keeps its old cue list.
3. It stamps the run's folder with the build id (below).
4. After the pieces it runs `render_presets.py`, which plays every factory preset with a phrase that suits its category and normalises each clip to −1 dBFS, and encodes those as `demos/presets/NNN-name.mp3`.
5. It writes `demos/README.md`, the index, from what is in `demos/` at that moment, so that a partial run with `--only` keeps the other entries listed.

The 24-bit WAVs stay out of git. They are left in the WAV folder, and with `--zip` they are packed into `NeonSynth-demos-v<version>-wav.zip`, which a GitHub Actions job (`.github/workflows/demo-wavs.yml`) renders and attaches to each release.

The script is careful that a stale plug-in cannot produce a bad release, and these are the checks added by the pull request "render_all.py: catch a stale plug-in early, survive locked MP3s" (#131):

- **The bank check, at the start.** Before it renders anything, the script loads the plug-in and compares its list of program names with the list `render_presets.py` reads from `src/state/FactoryPresets.h` in the checkout. A plug-in built before the checkout's last preset change has a different bank; the case that prompted the check was a build from before v1.17.3, with 100 presets, against a source with 102. Without it the mistake was found only when the zip was refused, after 15 minutes of rendering. Now it stops at once, names the missing presets, and says to rebuild.
- **The build id.** `build_id` is the SHA-256 of every binary inside the bundle (`.so`, `.vst3`, `.dylib`). It is written to a `.build-id` file in each run's folder as that run finishes.
- **The zip check.** With `--zip`, the script refuses to pack unless every piece's folder has a `.build-id` equal to the current plug-in's, every master WAV is there, and every preset clip is there. A re-render of one piece with `--only` after rebuilding the plug-in would otherwise leave a zip of renders from two builds. The refusal names the pieces to re-render (`--only <names>`) and the missing preset clips.

`tests/run_demos.py` is the short form for CI: it runs each demo script in a short form (a `--preview` option, or a few presets), and checks that every WAV written is finite and not silent, which is how "Silent part: 24_identity" in v1.12 would have been caught before the release.

The listings of this chapter run in CI the same way. `tests/run_listings.py` runs each file in `docs/theory/listings` against the Linux VST3 that the build job has just made, under `xvfb-run`, after the demo step; a script passes if it exits with 0 (each asserts its own result) and the WAVs it wrote are finite and audible. The workflow's path filter lists `docs/theory/listings/**`, because the build and test jobs skip a pull request that changes only documentation, and a listing must not be skipped: it is code that runs against the plug-in. Finally `build_book.py --check` compares the text of this chapter with the files, so a listing cannot be changed in one place and not in the other.

**Repository reading:** [`docs/theory/listings`](listings/), [`test_midi.py`](../../test_midi.py), [`docs/demo/make_demo.py`](../demo/make_demo.py), [`docs/demo/render_machine_remembers.py`](../demo/render_machine_remembers.py), [`docs/demo/render_machine_remembers_stereo.py`](../demo/render_machine_remembers_stereo.py), [`docs/demo/render_phase_transitions.py`](../demo/render_phase_transitions.py), [`docs/demo/render_presets.py`](../demo/render_presets.py), [`docs/demo/render_all.py`](../demo/render_all.py), [`tests/run_demos.py`](../../tests/run_demos.py), [`tests/run_listings.py`](../../tests/run_listings.py) and [`tests/parameter-layout.txt`](../../tests/parameter-layout.txt).

# Part IV — Listening laboratories

## 22. Experimental method

Start with a fresh instance or restore all relevant controls. Source switching alone is not a full reset.

| Control | Reference |
|---|---|
| Source / waveform | Oscillator / Sine |
| Overtone / Noise / Fold | 0% |
| Comb | 1 |
| Filter | Off (or LP, Cutoff max, Res 0%, Drive 0%) |
| LFO PITCH / CUTOFF / AMP | 0 |
| Mod wheel / pitch bend | At rest (bottom / centred) |
| Voices | 16 |
| GLIDE / LEGATO / HOLD | 0 / off / off |
| Width | 0% |
| Gain | 0 dB |
| Attack / Decay | About 5 ms / 100 ms |
| Sustain / Release | 100% / about 150 ms |
| Sequencer | Off (LENGTH 16, no ties or slides, Scale Off) |
| RING MIX / FM INDEX | 0% / 0 (RATIO 1, TRACK on) |
| CHARACTER MIX | 0% |
| → PITCH / → FOLD / → DELAY | 0% (TUNE 1) |
| PITCH AMOUNT (ENVELOPE panel) | 0 |
| CHORUS MIX / ECHO MIX / REVERB MIX | 0% / 0% / 0% |
| VEL → AMP / other VEL routes | 100% / 0 |
| AT → CUTOFF / AMP / VIBRATO, LFO FEEDBACK | 0 |
| CHORD | Off (STEPS off) |
| SIZE SPREAD / PAN SPREAD, FREEZE / SCAN SYNC | 0% / 0%, off / off |

Use low hardware volume and repeatable notes/velocity. A MIDI clip removes performance variation. Listen first, describe second, inspect displays third. Change one variable at a time.

```text
Changed:
Kept fixed:
Prediction:
Heard:
Seen:
Explanation:
Uncertainty:
```

An honest inability to hear a difference is a valid observation.

## 23. Reading dependencies map

Use this map to pair each listening laboratory with its mathematical concepts, chapter sections, and source files before running experiments.

| Lab | Title | Prerequisite Chapters | Key Code / Test Files |
|---|---|---|---|
| **Lab 1** | Recognize the waveforms | Ch. 1, Ch. 2 (§2.1–2.5) | `src/dsp/Oscillator.h`, `tests/OscillatorTests.cpp` |
| **Lab 2** | Hear what the filter removes and emphasizes | Ch. 12 (§12.1–12.6), Ch. 18 | `src/dsp/CytomicSvf.h`, `src/plugin/NeonSynthVoice.h`, `tests/FilterTests.cpp` |
| **Lab 3** | Separate articulation from tone | Ch. 10, Ch. 12 (§12.3, §12.5) | `src/dsp/VoiceEnvelope.h`, `tests/VoiceEnvelopeTests.cpp` |
| **Lab 4** | CHOP: cut, invert, repeat | Ch. 2, Ch. 4 | `src/dsp/Chop.h` (`Chop`), `src/gui/ShapeView.cpp`, `tests/ChopTests.cpp` |
| **Lab 5** | Fold a sine | Ch. 1 (§1.2), Ch. 6 | `src/dsp/Sculpt.h`, `tests/SculptTests.cpp` |
| **Lab 6** | Random versus Noise | Ch. 3, Ch. 5 | `src/dsp/Oscillator.h` (`RandomStepOscillator`), `src/dsp/Sculpt.h` |
| **Lab 7** | ROOT, pitch, and duration | Ch. 7 (§7.1–7.4) | `src/dsp/SampleReader.h`, `src/state/SampleData.h` |
| **Lab 8** | Loop joins | Ch. 7 (§7.5) | `src/dsp/SampleReader.h`, `tests/SampleReaderTests.cpp` |
| **Lab 9** | Granular freeze and scan | Ch. 8 (§8.1) | `src/dsp/GrainCloud.h`, `tests/GranularTests.cpp`, `tests/GrainMovementTests.cpp` |
| **Lab 10** | From fragments to texture | Ch. 8, Ch. 18 | `src/dsp/GrainCloud.h`, `src/gui/SampleView.h`, `src/gui/SampleView.cpp` |
| **Lab 11** | Stereo between notes | Ch. 16 (§16.1) | `src/plugin/NeonSynthVoice.cpp`, `src/plugin/NeonSynthVoice.h` |
| **Lab 12** | Gate, swing, and release | Ch. 10, Ch. 17 | `src/sequencer/StepSequencer.h`, `src/sequencer/StepSequencer.cpp`, `src/plugin/MidiRouter.cpp` |
| **Lab 13** | Headroom and clipping | Ch. 16 (§16.2–16.3) | `src/plugin/NeonSynthProcessor.h` (`softClip`) |
| **Lab 14** | What listening cannot prove | Ch. 2, Ch. 6, Ch. 12 (§12.4), Ch. 18, Ch. M1 | `tests/OscillatorTests.cpp`, `tests/FilterTests.cpp` |
| **Lab 15** | Three kinds of movement | Ch. 11 (§11.1–11.5), Ch. 12 (§12.5), Ch. 17 | `src/dsp/Lfo.h`, `src/dsp/Modulation.h`, `tests/LfoTests.cpp` |
| **Lab 16** | Bend, wheel, and the sample's versions | Ch. 7 (§7.3), Ch. 8, Ch. 11 (§11.2, §11.6), Ch. 18 | `src/dsp/Modulation.h`, `src/dsp/SampleReader.h`, `src/dsp/GrainCloud.h`, `tests/PitchTests.cpp` |
| **Lab 17** | Glide, legato, and the slide | Ch. 1 (§1.5), Ch. 11 (§11.7–11.8), Ch. 17 (§17.2–17.4) | `src/plugin/NeonSynthVoice.cpp`, `src/plugin/NeonSynthVoice.h`, `src/plugin/PlayingSynthesiser.h`, `src/sequencer/StepSequencer.h`, `tests/PlayingTests.cpp` |
| **Lab 18** | Build, break and draw a wave | Ch. 2 (§2.3, §2.6–2.9), Ch. 18, Ch. 19 | `src/dsp/Wavetable.h`, `src/dsp/CycleAnalysis.h`, `src/dsp/Oscillator.h`, `tests/FourierTests.cpp`, `tests/FourierDspTests.cpp`, `tests/CycleAnalysisTests.cpp` |
| **Lab 19** | Sidebands: ring modulation and FM | Ch. 2 (§2.6, §2.8), Ch. 9, Ch. 18, App. B | `src/dsp/RingFm.h`, `src/dsp/Oscillator.h`, `src/plugin/NeonSynthVoice.h`, `src/gui/SpectrumView.cpp`, `tests/RingFmTests.cpp` |
| **Lab 20** | Memory and odd harmonics: CHARACTER | Ch. 6, Ch. 14, Ch. 16 (§16.2–16.3), Ch. 18 | `src/dsp/Volterra.h`, `src/plugin/NeonSynthProcessor.cpp`, `tests/VolterraTests.cpp` |
| **Lab 21** | Feedback: the edge, the comb's two signs, and the filter in the loop | Ch. 6, Ch. 12 (§12.3), Ch. 13, Ch. 18, Ch. M1 (§M1.9) | `src/dsp/Feedback.h`, `src/plugin/NeonSynthVoice.h`, `src/plugin/NeonSynthVoice.cpp`, `src/state/FactoryPresets.h`, `tests/FeedbackTests.cpp` |
| **Lab 22** | Space: the moving delay, the echo's comb, and the pitch drop | Ch. 11 (§11.9), Ch. 13 (§13.5), Ch. 15, Ch. 16 (§16.2), Ch. 18, Ch. M1 (§M1.9) | `src/dsp/Chorus.h`, `src/dsp/Echo.h`, `src/dsp/Reverb.h`, `src/dsp/PitchEnvelope.h`, `src/plugin/NeonSynthProcessor.cpp`, `src/state/FactoryPresets.h`, `tests/ChorusTests.cpp`, `tests/EchoTests.cpp`, `tests/ReverbTests.cpp`, `tests/PitchEnvelopeTests.cpp` |

## 24. Twenty-two guided laboratories

### Lab 1 — Recognize the waveforms

**Question:** Can you identify waveform character without depending on level?

**Procedure:** Hold A4 at consistent velocity. Compare Sine, Triangle, Square, and Sawtooth with neutral processing. Repeat on a lower note, then inspect Scope and Spectrum.

**Prediction:** Sine should concentrate energy at the fundamental; square and triangle should favor odd harmonics; saw should include both families.

**Interpretation:** Shape and harmonic distribution are two views of the same periodic signal. Different RMS levels mean equal peaks are not equal loudness.

**Code connection:** Waveform branches and 4-point B-spline residuals in `Oscillator.h`.

**Trap:** Do not equate louder with better. The manual's corresponding figure uses common scales without per-row normalization.

### Lab 2 — Hear what the filter removes and emphasizes

**Question:** Why does a cutoff sweep affect saw and sine differently, and how do mode, resonance, and drive alter the response?

**Procedure:** Hold a saw, enable the filter in LP mode, and sweep Cutoff. Compare HP, BP, and Notch modes, noting the smooth 10 ms mode crossfade. Next, raise Resonance to 75%–90% and sweep Cutoff across the saw's harmonics; then push Resonance to 98%–100% with Oscillator level down or Filter Envelope active to hear van der Pol self-oscillation track cutoff and follow the amplitude release. Finally, test Drive at 0%, 50%, and 100% on a quiet vs. loud note.

**Observation:** Saw brightness changes as upper harmonics fall, whereas a sine changes mainly in level unless Resonance pushes the filter into self-oscillation. Raising Drive lifts quieter passages by up to +8.6 dB while keeping full-scale peaks bounded at L.

**Interpretation:** A linear filter cannot remove upper harmonics that the source lacks, but a self-oscillating TPT filter adds its own sine tone at f<sub>c</sub> stabilized by quadrature van der Pol damping. Compare the rendered spectrum with the auto-scaled filter overlay without confusing them.

**Code connection:** `CytomicSvf.h` and filter/drive modulation in `NeonSynthVoice.h`.

**Trap:** Quieter and darker are not the same observation, and self-oscillation is not a source oscillator.

### Lab 3 — Separate articulation from tone

**Question:** How much character can amplitude shaping supply?

**Procedure:** Compare the same source using sustained (5 ms Attack, 100% Sustain, 150 ms Release), plucked (5 ms Attack, 300 ms Decay, 0% Sustain), and swelling (800 ms Attack and Release) settings. Use matching note and velocity. Release the swell before Attack finishes.

**Observation:** The early release should start from the current level. The manual illustrates this with measured audio, not only a drawing.

**Code connection:** `VoiceEnvelope.h` note-off and release-rate storage.

**Trap:** Sustain is a level. A one-shot ending is not proof of envelope failure.

### Lab 4 — CHOP: cut, invert, repeat

**Procedure:** Use a low saw, filter off, Noise/Fold zero, default alternating mask. Sweep Overtone through 0%, 100%, and 200%. At 100%, compare Comb 1, 2, 4, and 8; edit the pattern and repeat.

**Observation:** Listen separately for level, harmonic balance, and perceived pitch. The strongest component need not remain the fundamental. Raise pitch with high Comb and observe intentional effect reduction as segment length L shrinks from 4 samples toward 2 samples.

**Code connection:** `Chop::apply`, the edge values, the drawn depths (`depthScale`) and the high-frequency fade in `Chop.h`; the edge-value helpers in `Oscillator.h`.

**Trap:** Default-mask observations do not generalize to every mask; Comb is not a delay filter.

### Lab 5 — Fold a sine

**Procedure:** Use Sine, neutral CHOP/Noise, filter off, Fold 100%. Sweep Drive from 1 upward, then compare Mix at 0%, 50%, and 100%. Repeat with Triangle and Sawtooth.

**Observation:** Listen for harmonic redistribution rather than a monotonic increase in level. Inspect the odd-harmonic structure on the sine. With a long Release, hear how the envelope scales the already-folded signal.

**Code connection:** Separate the nonlinear function from 2× oversampling, alignment, and DC removal in `Sculpt.h`.

**Trap:** Roughness alone does not identify aliasing.

### Lab 6 — Random versus Noise

**Procedure:** Hold Random with neutral sculpting for several seconds. Try to hum its pitch while noting color changes. Inspect SHAPE, then raise Noise to 100% and return it to zero.

**Interpretation:** Repetition can preserve pitch even when the shape was randomly chosen. SHAPE omits noise, so use rendered displays to inspect its addition.

**Code connection:** Compare `RandomStepOscillator` (`Oscillator.h`) and `Sculpt` noise (`Sculpt.h`).

**Trap:** At full Noise, filter and envelope still create recognizable character without a stable oscillator pitch.

### Lab 7 — ROOT, pitch, and duration

**Procedure:** Load a short recording, choose One-shot, fast Attack/full Sustain, and hold long enough. Play ROOT and octaves above/below. Keep the key fixed, change ROOT, and retrigger after each edit.

**Prediction:** An octave above doubles traversal rate and halves nominal playback duration. ROOT changes mapping, not detected pitch.

**Code connection:** Rate calculation, prefiltered level selection, and cubic read in `SampleReader.h`.

**Trap:** Note-off/Release can end the sound before the file does.

### Lab 8 — Loop joins

**Procedure:** Choose a steady source region, enable Loop, and compare short/long XFADE. Move a boundary to less similar material. Retrigger after every edit. Compare Loop and Loop until release with a long Release.

**Observation:** Listen for clicks, swells, tonal changes, and repeated events. A crossfade can soften a join while making correlated material swell or cancel.

**Code connection:** Fade region and post-wrap destination in `SampleReader.h`.

**Trap:** Longer crossfades are not automatically better or pitch-neutral.

### Lab 9 — Granular freeze and scan

**Procedure:** Use Granular, Scan 0, Size about 80 ms, Density about 30/s, Spray/Jitter 0. Hold a note, move Position, then try positive and negative Scan. Freeze again and change pitch. Since v1.16.5 the GRAIN page (Ctrl+4) also has a FREEZE switch: with Scan at +0.5, switch FREEZE on, move Position, and switch it off again; then try SCAN SYNC with a running host or the sequencer.

**Observation:** Selection movement and grain playback are independent processes. A frozen cloud remains active; negative Scan does not reverse grains.

**Code connection:** Distinguish scan offset from grain read position in `GrainCloud.h`.

**Trap:** Frozen selection is not frozen output. FREEZE holds the scan offset, not the head: Position still moves it, and releasing FREEZE resumes the scan from where it stands (§8.1).

### Lab 10 — From fragments to texture

**Procedure:** With Scan frozen, reduce Density and compare grain sizes. Increase Density; then explore Spray and Pitch Jitter separately before combining them.

**Interpretation:** Explain Size as duration, Density as onset frequency, Spray as source displacement, and jitter as rate variation. Relate expected overlap to density times duration.

**Code connection:** Pool, scheduling, polynomial window, and normalization in `GrainCloud.h`.

**Trap:** Requested overlap can exceed the 32-grain limit, causing starts to be skipped. Displayed grain markers are not a complete internal dump.

### Lab 11 — Stereo between notes

**Procedure:** Play MIDI 60 at Width zero and maximum, then notes two octaves below and above, separately and together.

**Prediction:** The middle note stays centered, while low/high notes move to opposite sides. Inspect channel meters before judging a chord.

**Code connection:** The note pan (`notePan`, set at note-on in `NeonSynthVoice.cpp`) and the constant-power gains (`updatePanGains` in `NeonSynthVoice.h`).

**Trap:** A wide chord does not imply stereo sample import or chorus.

### Lab 12 — Gate, swing, and release

**Procedure:** Create a simple pattern with rests. With short Release, change Gate. Hold Gate fixed and lengthen Release. Restore short Release, increase Swing, and compare keyboard modes.

```text
step begins → note-on → Attack
Gate ends → note-off → Release
```

**Interpretation:** Gate schedules the event; the envelope determines the fade. Swing changes intervals, while gate duration uses nominal step length.

**Code connection:** `StepSequencer::process` in `StepSequencer.cpp` and the MIDI routing in `MidiRouter.cpp` (`buildPlayMidi`).

**Trap:** Release overlap is not necessarily a timing error.

### Lab 13 — Headroom and clipping

**Procedure:** At conservative hardware volume, compare one note and a chord at similar per-note velocity. Watch RMS/peak, raise Gain cautiously, and restore it.

**Observation:** Once clipping is active above −6 dBFS toward the −1 dBFS ceiling, more input produces greater harmonic deformation rather than proportionally higher peaks.

**Code connection:** `softClip` after output gain in `NeonSynthProcessor.h`; the chorus, the echo and the reverb, when their MIX is not 0, come before both, the tremolo, when AMP is not 0, before them, and CHARACTER, when its MIX is not 0, first (`processBlock` and `renderOutputStage` in `NeonSynthProcessor.cpp`).

**Trap:** Sample ceilings are neither true-peak guarantees nor listening-safety guarantees.

### Lab 14 — What listening cannot prove

**Procedure:** Play a saw progressively higher with neutral processing, then repeat with a folded sine and with pre-filter Drive at 100%. Inspect components without automatically labeling every unusual one an alias.

**Interpretation:** Candidate aliases may move outside the harmonic pattern, but leakage, filters, and hearing also affect observations. Stronger evidence comes from controlled offline references, delay alignment, suitable analysis intervals, and measured unwanted energy.

**Code connection:** Oscillator, sculpting, and ADAA filter spectral tests (`tests/OscillatorTests.cpp`, `tests/FilterTests.cpp`).

**Trap:** Inaudible in one patch does not mean alias-free. An error signal boosted for audition must be labeled with its added gain.

### Lab 15 — Three kinds of movement

**Question:** How does one slow control signal make three different kinds of movement, and why does the tremolo only dip?

**Procedure:** Choose Oscillator and Sawtooth, switch the filter on, and set Cutoff to about 800 Hz with Resonance at 40%. Set the LFO to Sine at 0.5 Hz with CUTOFF at +2 octaves, and hold a chord. Raise RATE to 6 Hz, then try Square and Random. Return CUTOFF to 0 and set AMP to 60% with Triangle at 5 Hz, watching the meter. Return AMP to 0 and set PITCH to 0.3 semitones at 6 Hz. Finally turn SYNC on, choose 1/8, and run the sequencer with CUTOFF at +2 octaves.

**Prediction:** The cutoff swings between about 200 Hz and 3.2 kHz, and every note of the chord opens and closes together, because there is one LFO. Square jumps between dark and bright without a click, even with resonance, because the jump takes 2 ms. At AMP 60% the level swings between full and 0.4 (about −8 dB), and the meter's peaks never rise above their unmodulated height. PITCH 0.3 semitones is ±30 cents.

**Interpretation:** One bipolar signal m[n] is scaled into three units: octaves of cutoff, a gain that only dips, and semitones of pitch. With SYNC and the sequencer running from the same transport, the sweeps land on the steps.

**Code connection:** `Lfo::render` in `Lfo.h`; `Modulation::render` and `applyAmplitude` in `Modulation.h`; `modulatedCutoffHz` in `NeonSynthVoice.h`.

**Trap:** With the filter off, CUTOFF depth does nothing. With SYNC on and the host stopped, the LFO free-runs at the tempo: it lands on the beat only while the transport plays.

### Lab 16 — Bend, wheel, and the sample's versions

**Question:** What does a bend change in each source, and when does a sample move to another of its prepared versions?

**Procedure:** Choose Sample with the built-in pad, Loop on, and hold the ROOT key. Set BEND to 24 and move the bend wheel slowly to its top and back. Repeat with Granular. Then choose Oscillator and Sine, hold A4, and raise the mod wheel with VIBRATO at 30 cents; compare it with the wheel down and the LFO's PITCH at 0.3 semitones and RATE 5.5 Hz. Finally run the sequencer in Transpose mode, hold a key, and bend.

**Prediction:** With the file at the host's sample rate, the Sample note moves to its half-rate version just above +3 semitones and to its quarter-rate version just above +15, and moves back about a semitone lower on the way down; none of these moves should click. Granular starts new grains at the bent pitch and carries the sounding ones with it. The wheel's vibrato and the LFO's at the same depth and rate should sound alike. The sequencer's notes bend with the held key's.

**Interpretation:** Pitch modulation multiplies each source's read rate, sample by sample. The version switch is an anti-aliasing decision, not a pitch change, and its crossfade is linear because both versions carry the same sound.

**Code connection:** `Modulation::handleMidi`; `SampleReader::levelFor` and `moveToLevel`; `settleSampleCopy` and `renderCloud` in `NeonSynthVoice.cpp`; `GrainCloud::stepNow`.

**Trap:** The Spectrum display's 11.72 Hz bins cannot resolve a 5.5 Hz vibrato's sidebands: a widened peak is the expected picture. If a wheel moves and the bar beside its knob does not, no MIDI is arriving.

### Lab 17 — Glide, legato, and the slide

**Question:** Why does a glide take the same time for every interval, and what does a slide change that a glide alone does not?

**Procedure:** Choose Oscillator and Sawtooth, filter on at about 600 Hz with Resonance 60%, and a sustained envelope. Set Voices to 1 and GLIDE to 300 ms, and play single notes a semitone apart, then two octaves apart. Turn LEGATO on; hold a key, press a second, release it, and release the first. Turn LEGATO off and repeat. Then program a four-step pattern of different notes at 1/16, set SLIDE on the second step, and listen with GLIDE at 120 ms and at 0. Finally set LENGTH to 7 under a host or the internal clock and count how many bars pass before the figure comes back to the bar line.

**Prediction:** The semitone and the two-octave glide both take 300 ms; the wide one simply moves 24 times as fast in octaves per second, and halfway through it is at the middle pitch, not the middle frequency. With LEGATO the envelope never restarts: the second key glides in, and releasing it glides back to the first. Without LEGATO each key attacks again. In the pattern only the step after the SLIDE glides, and it does not attack; at GLIDE 0 it jumps in pitch, still without a new attack. A 7-step pattern comes back to the bar line after 7 bars of 1/16.

**Interpretation:** A constant-time straight line in octaves is an exponential path in frequency (§11.7). Legato and slide both move a sounding voice instead of starting one; the slide is the sequencer's form of it, marked in MIDI with CC 68 so that ordinary overlaps keep retriggering. LENGTH runs a cycle of 7 against one of 16 (§17.2).

**Code connection:** `beginGlide` and `glideToNote` in `NeonSynthVoice.cpp`, `pitchRatioAt` in `NeonSynthVoice.h`; `PlayingSynthesiser::noteOn` and `noteOff`; `StepSequencer::continueCarry`.

**Trap:** With Voices above 1, a polyphonic glide comes from whatever the chosen voice played last, which may not be the previous note. A slide onto the same pitch is a tie, and a slide into a rest simply ends the note there.

### Lab 18 — Build, break and draw a wave

**Question:** Is a waveform really its harmonics, and what happens to the harmonics a sample rate cannot hold?

**Procedure:** Choose Oscillator, filter off, a sustained envelope, and play C4. Switch CUSTOM on, open HARMONICS, click SAW and then BUILD, and listen to each harmonic arrive while watching the SHAPE strip. At 32, click TRIANGLE, then ZERO PHASE. Then click SAW, open SPECTRUM, switch NAIVE on and play a slow rising run around C7. Finally switch DRAW on and draw first a smooth hill, then a shape with a vertical fall.

**Prediction:** One harmonic is a sine; each added harmonic brightens the tone and sharpens the ramp, but the ripple beside the jump keeps the same height (about 9% of the jump) while it narrows. ZERO PHASE bends the triangle's straight sides into rounded humps and changes the sound not at all. With NAIVE on the red folded partials fall as the notes rise; with NAIVE off they disappear. The smooth hill comes back almost exactly; the vertical fall comes back with ringing beside it.

**Interpretation:** The Fourier series converges to a smooth wave but overshoots at a jump however many terms it has (§2.7); the ear hears the levels of steady harmonics, not their phases. A harmonic above Nyquist does not vanish but lands at |kf<sub>0</sub> − mF<sub>s</sub>| (§2.6), so it moves against the note. CUSTOM's tables leave such harmonics out (§2.8), which is band-limiting done by construction; a drawing plays as its first 32 harmonics (§2.9).

**Code connection:** `HarmonicSpectrum` presets and `WavetableSet::build` / `harmonicsBelowNyquist` in `Wavetable.h`; the NAIVE branches in `PolyBlepOscillator`; `CycleAnalysis::analyse`; `SpectrumView::aliasMarks`.

**Trap:** Phase deafness holds for steady sounds. Change the phases while a note is starting, or push the wave into FOLD, the filter's DRIVE or the soft clipper, and phase matters: a nonlinearity responds to the wave's shape, not only to its spectrum.

### Lab 19 — Sidebands: ring modulation and FM

**Question:** When does a ring or FM sound keep its pitch, and what does INDEX spread?

**Procedure:** Choose Oscillator and Sine, filter off, a sustained envelope, and hold A3 (220 Hz) with SPECTRUM open. On the SOURCE panel's RING tab set MIX to 100% and RATIO to 2, then to 1, then move RATIO slowly from 1 to 2 and stop at 1.41. Turn TRACK off, set HZ to 300 and play a slow scale. Return TRACK on, MIX to 0, RATIO to 1, and raise INDEX through 1, 2.4 and 5; repeat at RATIO 1.41. Choose Sample and try INDEX, then MIX. Finally choose Sawtooth, MIX 100%, RATIO 3, and play up to C7.

**Prediction:** At RATIO 2 the sine becomes two equal partials, 220 and 660 Hz, each 6 dB below the sine. At RATIO 1 the note jumps an octave: 440 Hz and a DC offset. Between whole numbers the partials leave the harmonic series and the tone clangs; with TRACK off the clang changes from note to note, because the carrier stays at 300 Hz. INDEX 1 adds a little brightness, and at 5 the spectrum spreads about six sidebands each side; at RATIO 1 every sideband is a harmonic, at 1.41 none is. At RATIO 1.41 the line at 220 Hz almost vanishes at INDEX 2.4 while its neighbours dominate; at RATIO 1 it does not, because the second lower sideband, reflected through 0 Hz, lands on it. On Sample, INDEX is dimmed and does nothing, while MIX works. On the high saw the red marks show ring products folded from above Nyquist, falling as the notes rise.

**Interpretation:** A product of two sines is their sum and difference (§9.2), so the result is harmonic exactly when the carrier is a whole multiple of the note. Phase modulation by a sine gives Bessel sidebands, J<sub>n</sub>(INDEX), at the carrier's spacing (§9.3), and J<sub>0</sub> has its first zero at 2.405. The ring acts after the band-limiting, so its upper products above Nyquist are not removed (§2.6).

**Code connection:** `RingFmCarrier::ring` and `RingFmCarrier::phaseOffset` in `RingFm.h`; `PhaseModulation::effectiveStep` in `Oscillator.h`; `nextRingFmSourceSample` in `NeonSynthVoice.h`; `SpectrumView::aliasMarks`.

**Trap:** The DC offset of RATIO 1 is inaudible but takes headroom. FM's brightness does not fade during the note (INDEX has no envelope, also in v1.15.0): a decaying FM tone needs the filter envelope, or the self-FM of → PITCH (Lab 21). SHAPE draws the cycle the controls build, after CHOP and FOLD, so it does not show the ring or FM; HEARD, the bright line beside it, does, because it is taken after RING, the envelope, DRIVE and the filter (Chapter 18, HEARD). Choose by the question. SHAPE: what wave have I built, and what do CHOP and FOLD do to it (a formula, so steady). HEARD: what does one voice play after RING, FM, the envelope, DRIVE and the filter (one cycle, redrawn about 30 times a second, so the beat of a ring at RATIO 1.41 shows as ghosts). The oscilloscope: the whole output of all voices together, after CHARACTER, the tremolo, the effects, GAIN and the clipper, which HEARD leaves out. The spectrum: which partials are there and how loud, the lines of the sidebands that neither wave picture can count. Try it: with RATIO 1.41 and MIX 100%, SHAPE keeps the plain sine, HEARD draws the changing product, the scope draws it with every effect, and the spectrum shows the pairs of lines.

### Lab 20 — Memory and odd harmonics: CHARACTER

**Question:** What does a nonlinearity with memory add to a sound, and why can it not make a sub-octave?

**Procedure:** Choose Oscillator and Sine, filter off, a sustained envelope, GAIN at 0 dB, and hold A3 at full velocity (about −12 dBFS into the stage) with SPECTRUM open. In the OUTPUT panel choose CHARACTER Sub Octave and raise its MIX to 100%. Play the same note at half velocity (−18 dBFS), then move the GAIN fader. Choose Metallic Klang and play A3 with E4 together. Switch to Sawtooth and compare Analog Warmth, Tape Slap and Glass Harmonic on a held C4. Finally, in a DAW, record a click track and the synth with MIX at 0 and at 100%, and compare their timing.

**Prediction:** No line appears an octave below, nor at the 2nd harmonic: only the 3rd, 5th and 7th. At half velocity they stand about 43, 59 and 69 dB below the fundamental (§14.5), having fallen by about twice as many dB as the fundamental did; moving GAIN changes the level of everything and the balance of nothing. With two notes, new lines appear between and around them. On the saw, Tape Slap is much darker than Analog Warmth (−16 against −6 dB at 5 kHz), and Glass Harmonic dips near 9 kHz. With MIX above 0 the host shifts the track back by the reported 60 samples, so both renders line up with the click.

**Interpretation:** x|x| and x<sup>3</sup> are odd functions, so a sine keeps its half-wave symmetry and gains odd harmonics only (§14.2); a sub-octave would need a frequency divider. The harmonics of x|x| grow 6 dB faster than the fundamental for every 6 dB of input; the stage acts on the sum, before GAIN, so the instrument's level decides how much it bends, and a chord intermodulates (§14.1). The kernels' memory makes the linear part a filter, a low-pass for Tape Slap and a comb for Glass Harmonic (§14.5).

**Code connection:** `VolterraCore::process`; `VolterraCharacters::levelScale`; `VolterraStage` (oversampling, MIX, DC blocker); `NeonSynthProcessor::updateLatency`.

**Trap:** The soft clipper is odd too: keep the output peak below −6 dBFS, where it is transparent (§16.3), or its own odd harmonics join the stage's. In the Standalone nothing compensates the latency, so MIX above 0 makes the instrument 1.25 ms later at 48 kHz.

### Lab 21 — Feedback: the edge, the comb's two signs, and the filter in the loop

**Question:** Where does a loop stop decaying, why does a negative comb ring an octave lower, and what does CUTOFF do inside the loop?

**Procedure:** Load Tuned Comb Pluck (program 38) and open the FEEDBACK page (Ctrl+2) beside SPECTRUM. *The edge:* hold C3 and listen to the ring with → DELAY at 50%, 80%, 95% and 98%. Then build the reference patch of Chapter 22 with a Sawtooth, the filter on (LP, CUTOFF 2 kHz, RES 0) and → DELAY at 90%; hold C3 and raise RES slowly on the PLAY page (Ctrl+1) until a tone near the cutoff stops fading while the key is held; release the key. *The two signs:* back on Tuned Comb Pluck, play C4 with → DELAY at +95%, then at −95%; then at +95% try TUNE 2 and TUNE 0.5. *The filter in the loop:* with → DELAY at 95%, play C3 with CUTOFF at 5 kHz, 1 kHz and 300 Hz. Load Breathing Drone (40) and hold a chord through one LFO cycle (10 s). Finally load Self-Oscillating Bell (36), Feedback Growl (37) and Fold Scream (39), and play each softly and then hard; on Feedback Growl, turn → FOLD to 0 and back, and then FOLD's MIX to 0.

**Prediction:** The ring's 60 dB decay at C3 is about 0.08, 0.24, 1.03 and 2.6 s at 50, 80, 95 and 98% (§13.5: 6.908 trips / −ln a). Raising RES lifts the filter's peak above 1, so a comb peak near the cutoff gains more than it loses round the loop; past that point a tone there sustains, bounded, and dies when the key is released and the amplitude envelope ends. At +95% the C4 ring is at the note, with all harmonics; at −95% it drops to C3 (130.8 Hz) and is hollow, with lines at 131, 392, 654 Hz and on, the odd harmonics only. TUNE 2 rings an octave below the note with every harmonic, TUNE 0.5 an octave above. Lower CUTOFF shortens and darkens the ring, the upper harmonics dying first; the drone brightens and darkens with the LFO. The three other presets change character with velocity: → PITCH and → FOLD read the voice's level, so a hard note is brighter and more folded than a soft one, and a note grows duller as it fades. With FOLD's MIX at 0, → FOLD does nothing.

**Interpretation:** The comb's poles lie at z<sup>τ</sup> = a<sub>D</sub>, at every multiple of 1/delay for a positive amount and at the odd multiples of 1/(2 delay) for a negative one (§13.5); the free ring after the click is made of the poles alone. Its decay is set by the loop gain, which the low-pass lowers more for high harmonics (Karplus–Strong, §13.6) and the resonance raises near the cutoff, past 1 if it is strong enough; the soft clip and the filter's limiter then bound it (§13.2). → PITCH and → FOLD take the tap after the amplitude envelope, so their depth follows the note's level (§13.3–13.4).

**Code connection:** `FeedbackStage::delayReturn`, `FeedbackStage::softClip`, `FeedbackStage::tailHasEnded` in `Feedback.h`; `NeonSynthVoice::updateFeedbackDelay`; `renderSamples` in `NeonSynthVoice.h`; `LoopView` for the picture.

**Trap:** On a held note the comb only re-weights the note's own harmonics, so a negative comb makes a held tone quieter and the octave-lower ring is heard after the attack, not under a sustained tone. The voice's light follows its amplitude envelope, so it goes out when the envelope ends while the comb may still be ringing; the voice itself stays alive until the comb has fallen under −90 dBFS. → PITCH and → FOLD are dimmed on Sample and Granular, and the loop picture draws the settings, not the sound.

### Lab 22 — Space: the moving delay, the echo's comb, and the pitch drop

**Question:** What does a moving delay do to pitch, why does a chorus at MIX 50% sound thinner rather than louder, when is an echo a comb, and what does an exponential drop in semitones sound like?

**Procedure:** *The pitch drop:* load Analog Kick (program 41) and play C1 to C2. On the PLAY page (Ctrl+1) open the ENVELOPE panel's PITCH tab and set DECAY to 10 ms, then 500 ms, then back to 60 ms; set AMOUNT to −36 and play again. Hold a note and turn AMOUNT while it sounds, then play the next note. Load Pitch-Drop Tom (45) and Laser Zap (42) and compare. *The chorus:* build the reference patch of Chapter 22 with a Sawtooth, WIDTH 0, and hold C3 with the scope and the spectrum open. On the FX page (Ctrl+3) set CHORUS MIX to 100% with DEPTH 0, then DEPTH 50% at RATE 0.6 Hz, then DEPTH 100% at RATE 5 Hz; return to 0.6 Hz and 50% and set MIX to 50%. Raise NOISE to 100% and compare MIX 0 and MIX 50% on the level meter. Load Chorused Strings (44), Orchestra Hit (26) and Swelling Brass Pad (27), and play each with CHORUS MIX at its preset value and at 0. *The echo:* load Dub Chord (43), set the host or the sequencer's TEMPO to 120 BPM and play short chords on the off-beats. Raise TONE from 1.8 to 20 kHz, then FEEDBACK from 62% to 95%, listening each time to how the repeats fall; turn PING-PONG off and on. Turn SYNC off and set TIME to 5 ms, then 2 ms, and play short notes; then, with TIME at 400 ms and repeats sounding, move TIME slowly to 200 ms and back. Finally load Tubular Bells (24) and play a slow melody. *The room (added for v1.15.1):* load Hall Pad (46) and play a chord at REVERB MIX 0, 40% and 100%, then Damped Room Keys (47) at DAMPING 0 and 100%.

**Prediction:** Analog Kick's pitch falls three octaves, nine tenths of the way in its first 20 ms (τ<sub>p</sub> = 60 / 6.91 = 8.7 ms), a thump rather than a sweep; at DECAY 10 ms it is a click of pitch, at 500 ms a long fall. At AMOUNT −36 the note rises into its pitch instead. Turning AMOUNT during a note changes nothing until the next note. With CHORUS DEPTH 0 the copy is the note 15 ms late, which sounds the same; at DEPTH 50% and 0.6 Hz the two sides drift about ±33 cents in and out of tune, 90° apart, and the note spreads across the stereo field although WIDTH is 0; at 5 Hz and 100% the detuning is several semitones, a seasick vibrato. At MIX 50% notches sweep through the spectrum, and on noise the level drops by about 3 dB while the peaks stay where they were. The three chorused presets are wider and gently moving with their chorus, narrower and steadier without it. Dub Chord's repeats come 375 ms apart, alternately left and right, each about 4.2 dB quieter (62%) and darker; at TONE 20 kHz they stay bright; at 95% they last close to a minute. At TIME 5 ms the repeats fuse into a metallic ring at 200 Hz and its multiples after each note, at 2 ms at 500 Hz: the echo has become a comb. Tubular Bells' quiet ping-pong echo (MIX 18%) sets each strike's repeats left and right of the bell. Moving TIME bends the repeats in flight, upwards while the time shortens, by at most an octave, and down while it lengthens. Raising REVERB MIX never makes the dry chord quieter: at 100% the room is added at about −6 dB under it; DAMPING 100% leaves a dull tail whose highs die first.

**Interpretation:** A delay read at d(t) plays a frequency f at f (1 − d′(t)) (§15.1), so a swept delay detunes and a gliding echo bends. The chorus's two copies are swept in quadrature, so the sides differ (§15.2). Its linear crossfade is a mean of two signals: never louder than the louder of them, its notches complete at MIX 50%, and a broadband sound loses half its power there (§15.2). The echo is the feedback comb of §13.5 and §M1.9 at another length: its poles are spaced 1/T apart, so at hundreds of milliseconds they are heard as repeats in time and at a few milliseconds as a pitch (§15.3); each repeat is FEEDBACK times the last and has passed once more through TONE (§15.4). The pitch envelope is an exponential in semitones, AMOUNT · e<sup>−t/τ<sub>p</sub></sup>, read at the note's start (§11.9).

**Code connection:** `Chorus::process` and `Chorus::readDelay` in `Chorus.h`; `Echo::process`, `Echo::tailSeconds` and `Echo::softClip` in `Echo.h`; `PitchEnvelope::start` and `PitchEnvelope::advance` in `PitchEnvelope.h`; `NeonSynthProcessor::renderOutputStage` and `getTailLengthSeconds`; `ChorusView`, `EchoView` and `PitchEnvView` for the pictures.

**Trap:** The effects act on the summed voices after CHARACTER and before GAIN: ECHO MIX 100% still plays the dry sound at full level and adds the repeats to it, so a chord into a loud echo can reach the soft clipper (§16.2); lower GAIN rather than blaming the echo's own clip. The FX pictures draw the settings, not the signal. A tempo change bends the synced repeats as TIME does. The reverb, like the echo, adds to the dry sound, so a loud room too can reach the clipper. DECAY 1 ms is over within about 44 samples at 44.1 kHz: a click, not a drop.

## 25. Final sound-design exercise

Choose a hollow pluck, evolving digital tone, frozen atmosphere, looped instrument, or rhythmic noise patch.

Work in order: source, pitch mapping, envelope (the pitch envelope too), sculpting, filter (mode, resonance, drive, filter envelope), feedback (which reads the filter, so comes after it), modulation (LFO, bend, mod wheel), stereo, effects (chorus, echo, then reverb, on the whole sum), sequencing, output. Save a simple reference and the completed sound.

```text
The source is ... because ...
The envelope makes it ...
The main spectral change comes from ...
The variation comes from ...
The important limitation is ...
```

Programmers should also name the responsible classes and one test that would protect the behavior. The objective is prediction and explanation, not memorizing knob values.

# Appendices

## Appendix A. Troubleshooting by signal path

### A.1 Restore a diagnostic patch

Use Oscillator/Sawtooth, neutral sculpting, filter off (or LP, Cutoff max, Res 0%, Drive 0%), LFO depths at 0, mod wheel down and bend centred, GLIDE 0, LEGATO and HOLD off, RING MIX and FM INDEX at 0, CHARACTER MIX at 0, the three feedback amounts and LFO FEEDBACK at 0, PITCH AMOUNT at 0, CHORUS, ECHO and REVERB MIX at 0, VEL → AMP at 100% and the other VEL routes and the three AT routes at 0, CHORD Off, Voices 16, Width zero, Gain 0 dB, fast Attack, full Sustain, moderate Release. Retrigger after selecting Source. Keep hardware volume low.

### A.2 No sound

```text
Does the built-in sequencer make sound?
  YES → investigate external MIDI routing.
  NO  → use Layer, not Transpose without a held key.
        Check RUN and host transport/SYNC.
        Restore a sustained diagnostic patch.
        Inspect output displays.
          Signal shown → investigate host/device/output path.
          No signal    → investigate events or synthesis.
```

For standalone isolation, use internal clock (SYNC off), Layer, about 120 BPM, and RUN. In DAW sync, start host playback as well. Displays are clues, not infallible proof: their own update path can fail. LFO AMP at 100% with a Square shape silences every other half-cycle by design.

### A.3 Sequencer works, keyboard does not

Enable the MIDI input in standalone settings. In a DAW, route the controller to the instrument and enable required monitoring/record-arm. Test Layer mode. The editor has no built-in piano keyboard. The computer keyboard's step keys (Q to I, A to K; v1.16.1) play the sequencer's sixteen steps at their own notes and velocities, not a chromatic keyboard, and only while the window has the keyboard (in a DAW, after a click in it; keys with Ctrl, Alt or Cmd are left to the host). If a step key is silent, check that step's note and velocity, and that the window has focus.

### A.4 Displayed output but silence

Trace instrument → track → routing → master → selected device/channels → physical playback. Compare meters at successive stages. Standalone Audio/MIDI Settings controls its own output. Host-specific menus vary; this book is not a certification for every DAW.

### A.5 Silent Sample/Granular

Restore PAD, select the source, and retrigger. Inspect loading errors, then test a simple known file. Check Start, loop region, and envelope. Opposing stereo channels can cancel after mono downmix. ROOT is mapping, not pitch analysis.

### A.6 Apparently ineffective controls

| Symptom | Check |
|---|---|
| Held note ignores Source edit | Retrigger |
| Held sample ignores markers | Retrigger |
| Drive (Sculpt) does nothing | Fold may be zero |
| Drive (Filter) does nothing | Filter may be bypassed |
| CHOP does nothing | Overtone/source/high-frequency fade (L ≤ 2) |
| Noise/Fold on Sample does nothing | Unsupported source path |
| Width on middle note does nothing | MIDI 60 stays centered |
| SHAPE ignores noise | Deliberate omission |
| Waveform selector is dimmed | Non-Oscillator source |
| LFO does nothing (view dimmed) | PITCH, CUTOFF, and AMP are all 0 |
| LFO CUTOFF does nothing | Filter may be bypassed |
| SYNC LFO not on the beat | Host transport stopped: the LFO free-runs at the tempo |
| Bend or wheel does nothing | BEND or VIBRATO at 0; a still bar beside the knob means no MIDI arrives |
| Pitch stays bent or wobbling | A bend left off-centre, the wheel up, or LFO PITCH not 0; controller 121 resets bend and wheel |
| Chord loses notes | Voices below 16 |
| GLIDE does nothing on the sequencer | Only a step after a SLIDE glides; plain steps attack on their pitch |
| GLIDE does nothing on the first note | A voice's first note has no earlier pitch to glide from |
| LEGATO does nothing | Voices above 1; LEGATO is mono only |
| Scale lock leaves wrong notes | It snaps notes as they are set; a scale set by the host, a session or a preset changes no stored note: pick it again in the menu to fill the steps, or randomise |
| Pattern drifts against the bar | LENGTH below 16 (a polymeter, §17.2) |
| Choosing a scale changed my notes | Since v1.13.0 a pick in the SCALE or KEY menu fills the 16 steps with the scale; UNDO brings the old notes back (§17.4) |
| INDEX does nothing (dimmed) | Sample or Granular source: FM reaches Oscillator and Random only (§9.3) |
| RATIO does nothing | TRACK off: the carrier runs at HZ; or MIX and INDEX both at 0 |
| HZ does nothing | TRACK on: the carrier follows the note at RATIO |
| Ring sound out of tune or clanging | RATIO not a whole number, or TRACK off (§9.2) |
| CHARACTER does nothing | Its MIX is 0 |
| "Sub Octave" adds no low note | By design: an odd nonlinearity makes odd harmonics only (§14.2) |
| → PITCH or → FOLD does nothing (dimmed) | Sample or Granular source: they reach Oscillator and Random only (§13.3–13.4) |
| → FOLD does nothing on Oscillator | FOLD's MIX is 0: the fold is not engaged (§13.4) |
| TUNE does nothing | All three amounts at 0: the stage does not run |
| Comb out of tune or an octave low | A negative → DELAY rings at f<sub>0</sub>/(2 TUNE), odd harmonics only; TUNE not 1 moves the peaks (§13.5) |
| Feedback weaker on soft or fading notes | By design: the routes read the voice's output after the amp envelope (§13.3) |
| Chorus, echo or reverb does nothing | Its MIX is 0: the stage is skipped (Chapter 15) |
| Chorus starts late | Leaving MIX 0, its lines fill for 25 ms before MIX fades in (§15.2) |
| Echo not on the beat | SYNC is off, so TIME sets it; with SYNC on and no tempo from the host, it follows the Sequencer Tempo (§15.5) |
| Echo repeats bend in pitch | TIME or the tempo moved: the time glides, reading the line faster or slower (§15.5) |
| Pitch envelope ignores the knobs on a held note | AMOUNT and DECAY are read when a note starts (§11.9) |
| Pitch envelope does not restart | A LEGATO step or a SLIDE carries the drop on (§11.9) |
| Reverb does nothing | REVERB MIX is 0: the stage is skipped (§15.9); SIZE and DAMPING act only above 0 |
| Reverb makes the sound louder | By design: MIX adds the room to the full dry sound, it does not crossfade (§15.9) |
| Every note equally loud | VEL → AMP at 0% (§11.11) |
| A note is silent until the key is pressed harder | AT → AMP above 0: without pressure the level is 1 − depth, silent at 100% (§11.11) |
| AT routes do nothing | No pressure arrives (the PRES bar stays still), or the notes are the sequencer's: channel pressure reaches the keyboard's notes, not channel 16 |
| LFO FEEDBACK does nothing | Every feedback route at 0: it scales the routes and switches none on (§11.11); the LFO view stays dimmed with only LFO FEEDBACK on |
| CHORD plays single notes from the sequencer | CHORD acts on the keyboard; STEPS makes the steps and step keys chord roots (§17.9) |
| CHORD loses top notes | VOICES below the chord's size; the header says so |
| GRAIN page dimmed | The source is not Granular; its controls still store their values |
| HEARD line missing | The source is Sample or Granular, DRAW is on, or no voice sounds (Chapter 18) |
| Code panel does not appear | [CODE] is off, or the change came from automation, a preset, the LFO or the sequencer, which never show it (§20.7) |

### A.7 Unexpected duration

Short notes: inspect note-off, Gate, Sustain/Release, sample ending, and voice stealing, which happens sooner with Voices below 16. Long notes: inspect Release, overlapping events, sustain pedal, HOLD, ties, and looping. The whole instrument late by 60 samples: CHARACTER's MIX is above 0 and the host does not compensate latency, or the Standalone is in use (§14.4). One-shot still uses ADSR; Loop until release may fade before the remaining file is audible. A bend changes a sample's duration together with its pitch. Note that the filter envelope never ends a voice; only the amplitude envelope governs voice lifetime, except that since v1.14.0 a voice whose → DELAY comb still rings after the amp envelope stays until the comb has been under −90 dBFS for 10 ms, its return fading 60 dB a second (§13.5). Since v1.15.0 the echo goes on repeating after every voice has ended, as long as its FEEDBACK makes it; the tail the host is told grows with ECHO MIX above 0, up to 819 s at 95% and 3 s (§15.3), and with REVERB MIX above 0 by 2 T₆₀ + 0.1 s, up to 12.1 s at SIZE 100% (§15.9).

### A.8 Clicks and crackles

Loop-periodic artifacts suggest joins; repeatable control artifacts suggest smoothing/state; real-time-only failures warrant host/device/deadline investigation; replacement artifacts suggest publication/lifetime handling. A periodic pulse at the LFO rate is the tremolo or the cutoff sweep, not a fault. A whistle that falls as the notes rise, with the ring on at a high RATIO, is its upper products folding from above Nyquist (§9.2); when CHARACTER's MIX leaves 0 the output crossfades over 10 ms from the undelayed signal to the 60-sample-late one, and during the fade the two sound together. A whistle near the cutoff that does not fade while a key is held, with → DELAY high and RES raised, is the comb's loop gain above 1 at the filter's peak (§13.6), bounded but sustained. A short pitch bend of the repeats when TIME or the tempo moves is the echo's glide, not a fault; a click when CHORUS MIX leaves 0 would be one, as the stage fills its lines with MIX held at 0 first (§15.2, §15.5).

Reproduce with a simple patch and identical MIDI. A stable offline reproduction focuses attention on DSP/state, but does not prove every environmental cause absent. Run the relevant repository tests instead of diagnosing by sound alone.

### A.9 Expected display differences

SHAPE's built cycle can have sharp corners while rendered samples are corrected, and it shows neither the ring modulator nor FM; the HEARD line over it does, for one voice, before CHARACTER, the effects and GAIN (Chapter 18). The filter overlay can lead smoothed cutoff, does not include envelope, velocity, or LFO modulation (the green band under CUTOFF shows the LFO's swing), and scales down by up to 30 dB when resonant peaks exceed 0 dB. The LFO view's dot and the bend and wheel bars are read once per block. Noisy signals need not show harmonic lines. Short analyses may not resolve nearby tones. Peak and RMS measure different properties.

### A.10 Report enough to reproduce

```text
Version and resolved revision:
Standalone/plugin format:
OS, host, device if relevant:
Sample rate and block size:
Full patch/state and sample identity:
MIDI notes, velocities, controllers, and exact timing:
Steps from a fresh instance:
Expected and observed behavior:
Offline, real-time, or both:
```

Include the smallest render/test that reproduces the problem. Preserve an unprocessed audio example rather than adding effects that hide the artifact.

## Appendix B. Versioned feature-to-source index

### B.1 Scope

This index targets the release the book is for ([kv244/NeonSynth at v1.18.4](https://github.com/kv244/NeonSynth/tree/v1.18.4)). Paths are relative to the repository root; class names are more durable than line numbers. Since v1.11.0 the source is in five folders: `src/dsp` (sources, filter, envelopes, LFO and modulation), `src/sequencer`, `src/state` (samples, presets), `src/gui`, and `src/plugin` (the processor, the voice, and the synthesiser classes). The former `Visualisers.h` is split into `NeonStyle.h`, `SignalHistory.h`, `ScopeView.h`, `SpectrumView.h`, `LevelMeter.h`, `AdsrView.h`, and `VoiceLights.h`. Since v1.13.0 the per-sample DSP stays in headers (`src/dsp/*.h`, and the voice's sample loop in `NeonSynthVoice.h`), while message-thread code is in `.cpp` files beside them; where a feature spans both, the rows name both.

### B.2 DSP and sources

| Feature | Source / entry point | Verification |
|---|---|---|
| Shared voice | `src/plugin/NeonSynthVoice.h` (the sample loop), `src/plugin/NeonSynthVoice.cpp` (notes, blocks, the cloud), `NeonSynthVoice` | Processor & voice tests |
| Periodic waves | `src/dsp/Oscillator.h`, `PolyBlepOscillator` | `tests/OscillatorTests.cpp` |
| BLEP/BLAMP | `src/dsp/Blep4.h`, `Blep4` | Oscillator spectral tests |
| Compensation | `Blep4::TrebleCompensation` | Harmonic tests |
| Random | `RandomStepOscillator` in `src/dsp/Oscillator.h` | Repeatability/pitch tests |
| Grain spreads, stereo cloud, FREEZE, SCAN SYNC (v1.16.5) | `src/dsp/GrainCloud.h`, `GrainMovement::panGains` and `GrainMovement::syncDivision` in `src/dsp/GrainMovement.h`, `StereoCloud` in `src/dsp/StereoCloud.h`; the GRAIN page in `src/gui/GrainPage.cpp` and `src/gui/GrainView.cpp` | `tests/GrainMovementTests.cpp`, `tests/GranularTests.cpp`, `tests/GrainPageTests.cpp` |
| Step chance (v1.16.5) | `StepSequencer::ChanceGenerator` in `src/sequencer/StepSequencer.h`, drawn in `StepSequencer::process`; the gesture in `src/gui/StepChance.cpp` | `tests/StepProbabilityTests.cpp`, `tests/EditorMovementTests.cpp` |
| CHOP | `Chop`, `ChopSettings` in `src/dsp/Chop.h` | `tests/ChopTests.cpp` |
| CHOP's drawn depths (v1.13.0) | `ChopSettings::depthOf`, `ChopSettings::withDepth`, `Chop::depthScale` in `src/dsp/Chop.h`; drawing in `src/gui/ShapeView.cpp`; saving in `src/state/SessionState.cpp` | `tests/ChopTests.cpp`, `tests/SessionStateTests.cpp` |
| NAIVE (v1.12.0) | `src/dsp/Oscillator.h` (`PolyBlepOscillator`, `RandomStepOscillator`), `Chop::setHardEdges` | `tests/FourierDspTests.cpp` |
| CUSTOM: series and tables (v1.12.0) | `src/dsp/Wavetable.h` (`HarmonicSpectrum`, `WavetableSet`, `WavetableBank`); the voice's read and crossfades in `src/dsp/Oscillator.h` | `tests/FourierTests.cpp`, `tests/FourierDspTests.cpp` |
| DRAW: the DFT (v1.12.0) | `src/dsp/CycleAnalysis.h` | `tests/CycleAnalysisTests.cpp` |
| Harmonics and drawing in the session (v1.12.0) | `src/state/FourierState.h` | `tests/FourierTests.cpp`, `StateFuzzTests` |
| Ring modulator and FM carrier (v1.13.0) | `src/dsp/RingFm.h` (`RingFmCarrier`, `RingFmSettings`); the voice's use in `src/plugin/NeonSynthVoice.h` (`nextRingFmSourceSample`) and `src/plugin/NeonSynthVoice.cpp` (`beginRingFmBlock`) | `tests/RingFmTests.cpp` |
| FM by phase in the oscillators (v1.13.0) | `src/dsp/Oscillator.h` (`PhaseModulation`, `PolyBlepOscillator`, `RandomStepOscillator`) | `tests/RingFmTests.cpp` |
| Feedback stage (v1.14.0) | `src/dsp/Feedback.h` (`FeedbackStage`, `FeedbackSettings`); the voice's loop in `src/plugin/NeonSynthVoice.h` (`renderSamples`, `nextRingFmSourceSample`) and `src/plugin/NeonSynthVoice.cpp` (`updateFeedbackDelay`, `beginRingFmBlock`); the scaled fold in `src/dsp/Sculpt.h` | `tests/FeedbackTests.cpp`, `RealtimeSafetyTests`, `RenderBenchmark` (`feedback 16`) |
| CHARACTER (v1.13.0) | `src/dsp/Volterra.h` (`VolterraCharacters`, `VolterraCore`, `VolterraStage`); in `processBlock` and `updateLatency`, `src/plugin/NeonSynthProcessor.cpp` | `tests/VolterraTests.cpp`, `RealtimeSafetyTests` |
| Chorus (v1.15.0) | `src/dsp/Chorus.h` (`Chorus`, `ChorusSettings`); in `updateEffects` and `renderOutputStage`, `src/plugin/NeonSynthProcessor.cpp` | `tests/ChorusTests.cpp`, `RealtimeSafetyTests`, `RenderBenchmark` (`chorus`, `effects`) |
| Echo and its tail (v1.15.0) | `src/dsp/Echo.h` (`Echo`, `EchoSettings`, `Echo::tailSeconds`); `echoSettings`, `renderOutputStage` in `src/plugin/NeonSynthProcessor.cpp`, `getTailLengthSeconds` in `src/plugin/NeonSynthProcessor.h` | `tests/EchoTests.cpp`, `PresetTests`, `RealtimeSafetyTests`, `RenderBenchmark` (`echo`, `effects`) |
| Pitch envelope (v1.15.0) | `src/dsp/PitchEnvelope.h` (`PitchEnvelope`, `PitchEnvelopeSettings`); the voice's use in `src/plugin/NeonSynthVoice.h` (`pitchRatioAt`, `advancePitch`) and `src/plugin/NeonSynthVoice.cpp` (`startNote`, `setParameters`) | `tests/PitchEnvelopeTests.cpp`, `RealtimeSafetyTests`, `RenderBenchmark` (`pitch drop 16`) |
| Reverb and its tail (v1.15.1) | `src/dsp/Reverb.h` (`FdnReverb`, `ReverbSettings`, `FdnReverb::tailSeconds`); `reverbSettings`, `renderOutputStage` and `getTailLengthSeconds` in `src/plugin/NeonSynthProcessor.cpp` | `tests/ReverbTests.cpp` |
| Velocity routes (v1.16.1) | `NeonSynthVoice::applyVelocity` and `startNote` in `src/plugin/NeonSynthVoice.cpp`; the knobs in `src/plugin/VoiceParams.h` | `tests/VelocityTests.cpp` |
| Aftertouch (v1.16.2) | `src/dsp/Aftertouch.h` (`Aftertouch`, `AftertouchSettings`); `renderSamples` and `modulatedCutoffHz` in `src/plugin/NeonSynthVoice.h`; `handleChannelPressure`, `handleAftertouch` in `src/plugin/PlayingSynthesiser.h` | `tests/AftertouchTests.cpp`, `RenderBenchmark` (`touch 16`) |
| LFO FEEDBACK (v1.16.5) | `feedbackScale` in `src/dsp/Modulation.h`; `FeedbackStage::beginSample (float)` in `src/dsp/Feedback.h` | `tests/FeedbackTests.cpp`, `tests/EditorMovementTests.cpp` |
| Noise/Fold | `src/dsp/Sculpt.h`, `Sculpt` | `tests/SculptTests.cpp` |
| ADSR (Amp & Filter) | `src/dsp/VoiceEnvelope.h` | `tests/VoiceEnvelopeTests.cpp` |
| LFO | `src/dsp/Lfo.h`, `Lfo` | `tests/LfoTests.cpp` |
| Pitch bend, mod wheel, modulation buffers, tremolo | `src/dsp/Modulation.h`, `Modulation`, `ModulationBlock` | `tests/ModulationTests.cpp`, `tests/MidiModulationTests.cpp` |
| Pitch in the sources | `src/plugin/NeonSynthVoice.h` (`sourceSample`), `src/plugin/NeonSynthVoice.cpp` (`settleSampleCopy`, `renderCloud`), `src/dsp/Oscillator.h` (`nextSample (pitchRatio)`), `src/dsp/SampleReader.h` (`levelFor`, `moveToLevel`), `src/dsp/GrainCloud.h` (`setPitchRatio`, `stepNow`) | `tests/PitchTests.cpp` |
| Multi-mode Filter & ADAA Drive | `src/dsp/CytomicSvf.h`, `src/plugin/NeonSynthVoice.h` (`modulatedCutoffHz`, `filterStep`, `advanceFilterControls`) | `tests/FilterTests.cpp`, `tests/compare_versions.py` |
| Pitch-based Pan | `src/plugin/NeonSynthVoice.cpp` (`notePan`), `src/plugin/NeonSynthVoice.h` (`updatePanGains`) | Processor/render checks |
| Gain | `src/plugin/NeonSynthProcessor.cpp` | Processor checks |
| Clipper | `src/plugin/NeonSynthProcessor.h`, `softClip`; since v1.15.0 after the effects, in `renderOutputStage` (a mono bus: on a stereo copy, then the mean) | Headroom checks |
| Voices limit and stealing order | `src/plugin/VoiceAllocator.h`, `LimitedSynthesiser::findFreeVoice` (v1.11.1) | `EditorTests` (lights), `RealtimeSafetyTests` (no allocation), `tests/VoiceStealingTests.cpp` (order) |
| Glide | `src/plugin/NeonSynthVoice.cpp` (`beginGlide`, `glideToNote`), `src/plugin/NeonSynthVoice.h` (`advanceGlide`, `pitchRatioAt`) | `tests/PlayingTests.cpp`, `tests/SweepTests.cpp` |
| Legato, slide contract | `src/plugin/PlayingSynthesiser.h`, `PlayingSynthesiser`; `NeonSynthVoice::prepareLegatoStep` | `tests/PlayingTests.cpp` |
| HOLD | `src/plugin/MidiRouter.cpp` (`buildPlayMidi`, `releaseHeldNotes`; v1.11.1 moved them from the processor) | `tests/PlayingTests.cpp` |
| Preparation | `src/state/SampleData.h`, `create` | `tests/SampleDataTests.cpp` |
| Loading/PAD | `src/state/SampleLoader.h` | Loader/preparation tests |
| Publication | `src/state/SampleSlot.h` | Replacement/real-time tests |
| Playback/loops | `src/dsp/SampleReader.h` | `tests/SampleReaderTests.cpp` |
| Granular/SIMD | `src/dsp/GrainCloud.h` | `tests/GranularTests.cpp` |

Test filenames above are under `tests/`. A processor-level check does not imply a dedicated test file for every row.

### B.3 Events and interface

| Feature | Source |
|---|---|
| CHORD and CHORD STEPS (v1.16.2, v1.17.0) | `src/plugin/Chord.h`, `src/plugin/MidiRouter.h` and `src/plugin/MidiRouter.cpp` (`chordKeyDown`, `StepChords`); the menu and STEPS in `src/gui/ChordBox.h`, the header line in `src/gui/ChordReadout.cpp`. Checks: `tests/ChordTests.cpp` |
| Arpeggiator (v1.18.3) | `src/sequencer/Arpeggiator.h`, `src/plugin/MidiRouter.cpp` (§17.10). Checks: `tests/ArpRuleTests.cpp`, `tests/ArpTests.cpp`, `tests/ArpGuiTests.cpp` |
| MIDI learn (v1.16.2) | `src/plugin/MidiLearn.h` and `src/plugin/MidiLearn.cpp`, `src/gui/MidiLearnOverlay.cpp`. Checks: `tests/MidiLearnTests.cpp` |
| Step keys (v1.16.1) | `src/gui/StepKeys.h` and `src/gui/StepKeys.cpp`; the queue in `src/plugin/MidiRouter.cpp`. Checks: `tests/StepKeysTests.cpp` |
| TOUCH tab (v1.16.2) | `src/gui/TouchControls.h` and `src/gui/TouchControls.cpp` (`AtView`) |
| Favourites (v1.17.2) | `src/state/Favourites.h` and `src/state/Favourites.cpp`, the heart in `src/gui/PresetBar.cpp`. Checks: `tests/FavouritesTests.cpp`, `tests/PresetBarTests.cpp` |
| SLOW (v1.18.2) | `src/gui/SlowScopeModel.h` (the model), `src/gui/SlowScope.cpp`; `HeardWish` in `src/plugin/NeonSynthProcessor.h`. Checks: `tests/SlowScopeTests.cpp` |
| A/B compare (v1.18.2) | `src/state/AbSnapshots.h`, `src/gui/AbCompare.cpp` (§20.8). Checks: `tests/AbCompareTests.cpp` |
| Recorder (v1.18.2) | `src/plugin/Recorder.h`, `src/state/TakeFiles.h`, `src/gui/RecordControls.cpp` (§20.9). Checks: `tests/RecorderTests.cpp` |
| Visualizer (v1.18.4) | `src/gui/Visualizer.cpp`, `src/gui/VisualizerFeed.cpp`, `src/gui/VisualizerCanvas.cpp`, `src/gui/VisualizerWindow.cpp`, `src/gui/LandscapeScene.cpp`, `src/gui/LandscapeGl.cpp` (§20.11). Checks: `tests/VisualizerTests.cpp` |
| HEARD (v1.17.3) | `src/plugin/HeardCycle.h`; `updateHeardTap` in `src/plugin/NeonSynthProcessor.cpp`; the tap in `renderSamples`, `src/plugin/NeonSynthVoice.h`; the trace in `src/gui/ShapeView.cpp`. Checks: `tests/HeardCycleTests.cpp` |
| Sequencer, LENGTH, TIE, SLIDE, scale lock | `src/sequencer/StepSequencer.h` (`StepSequencer`), `src/sequencer/StepSequencer.cpp` (`StepSequencer::process`, `scaleMask`, `snapToScale`, `moveInScale`) |
| Scale fill (v1.13.0) | `src/sequencer/StepSequencer.h` (`PatternTools::fillWithScale`), `src/gui/PatternRow.cpp` (`fillPatternWithScale`) |
| Pattern tools, undo, step entry | `src/sequencer/StepSequencer.h` (`PatternTools`, `PatternHistory`, `NoteEntry`), `src/gui/PatternRow.h` and `src/gui/PatternRow.cpp` (the row's wiring) |
| Internal clock, LFO time signature | `src/plugin/MidiRouter.cpp` (`buildPlayMidi`), `src/plugin/MidiRouter.h` (`internalBeatAt`), `src/plugin/NeonSynthProcessor.cpp` (`lfoTransport`), `src/dsp/Lfo.h` (`divisionBeats`, `songPositionInCycles`) |
| Presets | `src/state/PresetManager.h` and `src/state/PresetManager.cpp`, `src/state/FactoryPresets.h`, `src/gui/PresetBar.h` and `src/gui/PresetBar.cpp` |
| Event routing, parameters, state | `src/plugin/MidiRouter.cpp` (routing), `src/plugin/Parameters.cpp` (the layout), `src/state/SessionState.cpp` (saving and loading); `src/plugin/NeonSynthProcessor.cpp` calls them |
| Bend and wheel input | `src/dsp/Modulation.h` (`handleMidi`) |
| MIDI logging | `src/plugin/MidiLogger.h` |
| Editor: header, SOURCE and its RING tab, OUTPUT with the GAIN fader and CHARACTER (v1.13.0) | `src/gui/NeonSynthEditor.h`, `src/gui/NeonSynthEditor.cpp`, `src/gui/NeonSynthEditorLayout.cpp`, `src/gui/NeonSynthEditorEvents.cpp` |
| Pages and their tabs (v1.14.0) | `src/gui/Page.h`, `src/gui/PageBar.h` and `src/gui/PageBar.cpp` |
| PLAY page: ENVELOPE, FILTER, MODULATION, GLIDE and LEGATO (moved from the editor in v1.14.0) | `src/gui/PlayPage.h`, `src/gui/PlayPage.cpp` |
| FEEDBACK page and the loop picture (v1.14.0) | `src/gui/FeedbackPage.h` and `src/gui/FeedbackPage.cpp`, `src/gui/LoopView.h` and `src/gui/LoopView.cpp` |
| FX page and its pictures (v1.15.0; REVERB v1.15.1) | `src/gui/FxPage.h` and `src/gui/FxPage.cpp`, `src/gui/FxViews.h` and `src/gui/FxViews.cpp` (`ChorusView`, `EchoView`, `ReverbView`) |
| PITCH tab of the ENVELOPE panel (v1.15.0) | `src/gui/PlayPage.cpp`, `src/gui/PitchEnvView.h` and `src/gui/PitchEnvView.cpp` |
| LFO view | `src/gui/LfoView.h` |
| Shared drawing, afterglow | `src/gui/NeonStyle.h`, `src/gui/SignalHistory.h` |
| Scope | `src/gui/ScopeView.h` |
| FFT and filter view, alias and ring marks, the carrier | `src/gui/SpectrumView.h`, `src/gui/SpectrumView.cpp` |
| Meters | `src/gui/LevelMeter.h` |
| Live code panel (v1.18.0) | `src/gui/CodePanel.h`, `src/gui/CodePanel.cpp`, `src/gui/CodePanelText.h`, `src/gui/CodePanelText.cpp`; the table `src/gui/CodePanelEntries.h`, generated by `tests/code_panel.py` from the `// @code` markers in `src/`; `MidiLearn::getMoveCount` in `src/plugin/MidiLearn.h`. Checks: `tests/CodePanelTests.cpp`, `python tests/code_panel.py --check` |
| Envelope view | `src/gui/AdsrView.h`, `src/gui/AdsrView.cpp` |
| Voice lights | `src/gui/VoiceLights.h` |
| Ideal-cycle/CHOP view, drawn depths | `src/gui/ShapeView.h`, `src/gui/ShapeView.cpp` |
| Sample/grain view | `src/gui/SampleView.h`, `src/gui/SampleView.cpp` |
| Step grid | `src/gui/SequencerView.h`, `src/gui/SequencerView.cpp` |
| Build/settings | `CMakeLists.txt` |

Integration checks include `ParameterLayoutTests`, `EditorTests`, `RealtimeSafetyTests`, `MidiModulationTests`, `PlayingTests`, `PresetTests`, `VoiceStealingTests`, `SweepTests`, `RingFmTests`, `VolterraTests`, `FeedbackTests`, `ChorusTests`, `EchoTests`, `PitchEnvelopeTests`, `ReverbTests`, `VelocityTests`, `AftertouchTests`, `ChordTests`, `MidiLearnTests`, `StepKeysTests`, `GrainMovementTests`, `StepProbabilityTests`, `HeardCycleTests`, `CodePanelTests`, `PageTests`, `RenderBenchmark`, `test_midi.py`, and `tests/compare_versions.py`.

### B.4 Maintaining the index

Record book edition, plugin version, resolved commit/tag, manual revision, review date, tests executed, tests only documented, and known discrepancies. At release, verify paths and symbols, recheck ranges and update policies, run tests, and review prose whenever behavior changes.

An automated checker can verify files/symbols and flag changed dependencies; it cannot decide whether a claim such as "latched at note-on" remains semantically correct.

## Appendix C. Model → Algorithm → Verified Behavior

This summary table contrasts the ideal continuous-time mathematical model, the discrete-time implementation in NeonSynth, and the verified behavior established by source inspection and automated tests.

| Subsystem | Ideal Model | Implemented Algorithm | Verified Behavior & Bounds |
|---|---|---|---|
| **Oscillators (§2.1, §2.4)** | Continuous phase accumulator φ(t) with infinite-bandwidth discontinuities | 4-point cubic B-spline `Blep4` residuals (±2 samples); integral from d to 2 for BLEP (0.5 at edge, 0 at d=2), second integral for BLAMP (7/30 at corner, 1/120 at d=1); `setWaveform()` latched at phase wrap past 1.0 | Every edge's residual applied in full for phase increment ≤ 0.25 cycles/sample (strong alias attenuation, not cancellation); bounded residual aliasing up to 0.49 cap; treble compensation filter retains state across waveform switches |
| **NAIVE and aliasing (§2.3, §2.6)** | Sampling folds a partial at f to \|f − mF<sub>s</sub>\| | Textbook square/saw/triangle with no residuals or compensation; hard Random and CHOP edges; switched at the cycle boundary | Naive waves equal the formulas sample for sample; folded partials land where the formula predicts (`FourierDspTests`); the strongest alias at C#7 rises from −48.8 to −38.9 dBFS (Figure 12) |
| **CUSTOM (§2.7–2.8)** | x(t) = (4/π) Σ<sub>k≤n</sub> a<sub>k</sub> sin(2πkt + φ<sub>k</sub>), band-limited below F<sub>s</sub>/2 | 32 cumulative 2048-point tables, Catmull-Rom reads; table min(HARMONICS, ⌈1/(2Δt)⌉ − 1); 5 ms table crossfade; 5 ms offset on a new spectrum; lock-free triple buffer | Presets match the textbook waves; Gibbs overshoot 8.97% of the jump at 32 harmonics; at C8 nothing folded within 165 dB; table and spectrum changes under the click threshold (`FourierTests`, `FourierDspTests`) |
| **DRAW (§2.9)** | A periodic signal's Fourier coefficients | 256-point DFT, harmonics 1–32, DC dropped, levels scaled together to at most 1 | Harmonics 1–32 round-trip within 10<sup>−5</sup>; a drawn square gives the SQUARE levels (`CycleAnalysisTests`) |
| **CHOP Modulation (§4)** | Instantaneous periodic masking x(t)(1 − o · d[k]/15), depths d[k] of 0 to 15 (binary p[k] = d[k]/15 up to v1.12.0) | 16 four-bit depths in one 64-bit atomic, latched with Comb at the cycle boundary; 10 ms smoothed Overtone; BLEP-scaled jumps with high-frequency fade = clamp((N<sub>seg</sub> − 2)/2, 0, 1) where N<sub>seg</sub> = 1/(Δt · 16 C), the segment's length in samples, scaling every step's cut | Full depth for N<sub>seg</sub> ≥ 4 samples, linear fade between 4 and 2, zero for N<sub>seg</sub> ≤ 2 samples; depths 0..15 give levels 1 − k/15 (within 3%; exact with NAIVE); depths 0 and 15 bit-identical to the old off and on steps |
| **Wavefolding (§6)** | Memoryless odd-symmetric sine folder F(x) = sin((π/2) drive · x) | 2× oversampled half-band FIR interpolation/decimation, DC blocker, and integer + first-order all-pass dry alignment | Substantially suppresses foldover aliasing; dry/wet alignment is a first-order group-delay approximation |
| **Ring modulation (§9.1–9.2)** | Product with a sine: each partial f splits into f + f<sub>car</sub> and \|f − f<sub>car</sub>\| at half amplitude | One quadrature phasor per voice in double, renormalised once per block by a Newton step; carrier RATIO × pitch (glide, bend, vibrato, LFO) or HZ; y = (1 − M<sub>r</sub>)x + M<sub>r</sub>xc after FOLD, before the amp envelope, all four sources; MIX glided over 10 ms | RATIO 2 on a sine: f<sub>0</sub> and 3f<sub>0</sub> at −6.02 dB, the rest at −149.8 dB; level within 2 × 10<sup>−14</sup> of 1 over a minute (2.5 × 10<sup>−12</sup> with vibrato); follows a bend (A3 up an octave rings at 880.00 Hz); MIX 0 bit-identical to v1.12.0 |
| **FM by phase (§9.3)** | sin(θ + I sin φ) = Σ J<sub>n</sub>(I) sin(θ + nφ), β = I | The wave read at frac(t + I c / 2π), Oscillator and Random (CUSTOM included); residuals and CHOP given \|Δt + Δoffset\|; CUSTOM's table chosen for Δt + I · step<sub>car</sub>; phase and cycle-boundary switches at the note's pitch; INDEX glided over 10 ms | Sidebands within 0.000 dB of \|J<sub>n</sub>(I)\| at I = 1, 2.4, 5 (sine and CUSTOM); INDEX 10 finite on Random and the saw; INDEX 0 bit-identical to v1.12.0 |
| **Sample & Granular (§7–8)** | Continuous sinc reconstruction and unbounded overlapping grain summation | 3 prefiltered levels (95-tap Blackman FIR) + Catmull–Rom cubic read; 32.32 fixed-point granular engine with [4u(1 − u)]<sup>2</sup> window and SIMD (scalar/SSE2/AVX2) | Capped at 32 simultaneous grains; 1/√(max(1, overlap)) gain scaling; FMA contraction disabled for cross-ISA consistency |
| **Envelopes & Smoothers (§10, §19)** | Piecewise-linear ADSR trajectories and exact exponential parameter glides | Linear per-sample step increments; amplitude envelope (`(source * level) * env`) + independent filter envelope (10/300/0.5/300 ms defaults) | v1.7.1 gliding smoother double-step bug (B6) fixed in v1.8.0; exact multiplication order preserved within 0 ULP of v1.7.1 |
| **LFO (§11.1, §11.5)** | Periodic control signal m(t) from −1 to +1 at 0.02–20 Hz, or phase-locked to musical time | One shared phase accumulator rendered per block into a per-sample buffer; seeded sample-and-hold; rate limiter of 2 per 2 ms; 10 ms shape crossfade; synced phase = frac(ppq / beats), bars of 4n/d beats under an n/d signature | Shapes bit-exact to their formulas within a cycle; rates accurate 0.02–20 Hz; independent of block size; 1/8T at 120 BPM = 6 Hz; renders from `reset()` bit-identical (44.1/48/96 kHz) |
| **Pitch modulation (§11.2, §11.6)** | Instantaneous frequency f · 2<sup>s(t)/12</sup> for bend, vibrato and LFO in semitones | One `exp2` per sample, shared; oscillator step × r capped at 0.49; sample increment × r with version switch (2 ms linear crossfade, one semitone hysteresis); grain 32.32 step scaled once per chunk of ≤ 32 samples | Each source within 3 cents of note × ratio (granular 25); all-1 buffer bit-identical; 0 → +24 st sweep click-free; ±30 cents at 5.5 Hz; bend glides 5 ms from its sample; bend reaches channel-16 notes; vibrato 16 at 1.28%, bend granular at 6.05% of a core |
| **Cutoff & amplitude modulation (§11.3–11.4, §12.5, §16.2)** | f<sub>c</sub> · 2<sup>d·m(t)</sup>; bounded AM g = 1 − A(1 − m)/2 | LFO octaves in the cutoff sum, forcing 16-sample coefficient updates; tremolo on the voice sum before output gain; null buffers when idle | g never above 1, reaching 1 − A; LFO cutoff 3 octaves at 2 Hz moves brightness; lfo cutoff 16 at 1.73% vs 1.35%; default sessions bit-identical to v1.8.0 |
| **Voice allocation (§1.1, §1.5)** | N-voice polyphony with a stated stealing policy | `findFreeVoice` over the first N voices (free, oldest on the same note, oldest released with pedal-held notes counted as held, oldest); JUCE's own choice at 16 | Lights set the parameter in one gesture; no allocation while the limit changes; stealing order matches a reference implementation (`VoiceStealingTests`) |
| **Glide (§11.7)** | Constant-time portamento, exponential in frequency: f(t) = f<sub>from</sub>(f<sub>to</sub>/f<sub>from</sub>)<sup>t/T<sub>g</sub></sup> | Per-voice offset in octaves moving linearly by Δo = distance / (T<sub>g</sub> F<sub>s</sub>), clamped onto the target; 2<sup>o</sup> multiplies the shared ratio r[n] read by every source; keyboard notes glide when GLIDE > 0, sequencer steps only after SLIDE | Every interval in GLIDE time, halfway in pitch at halfway in time; all sources glide; identical under every block plan; GLIDE 0 and first notes bit-identical to v1.10.1 |
| **Legato, slide, HOLD (§11.7–11.8)** | Monophonic last-note priority with return; 303-style slide; sustain latch | 16-key note stack; legato step via `startVoice` on the sounding voice with the hard stop ignored; slide marked by CC 68 around the note-on on channel 16; HOLD keeps keyboard note-offs in a 128-entry set | Envelope continues through overlaps; returns to the held key within 2 cents; unmarked overlaps retrigger as before (bit for bit); no click larger than the steady tone's own step |
| **Pitch envelope (§11.9)** | p(t) = AMOUNT · e<sup>−t/τ<sub>p</sub></sup>, τ<sub>p</sub> = DECAY / ln 1000, multiplying the pitch ratio by 2<sup>p/12</sup> | Exact points every 8 samples (p kept in double, × e<sup>−8/(τ<sub>p</sub>F<sub>s</sub>)</sup>), straight lines in semitones between (one multiplication a sample); ends on exactly 1 under 10<sup>−4</sup> semitone; AMOUNT and DECAY read at note start, not on a legato step or slide; AMOUNT 0 never starts it | Points within 0.0004 cent; lines within 8 \|AMOUNT\| (ln 1000)<sup>2</sup> / (F<sub>s</sub> DECAY)<sup>2</sup> (8.85 cents at ±48, 10 ms, 44.1 kHz; 0.093 at 100 ms); every source within 2.11 cents of note + AMOUNT at the start; legato and SLIDE carry it on; AMOUNT 0 bit-identical to the defaults |
| **Sequencer timing (§17.2–17.3, §17.7)** | Steps at exact beat positions; polymeter; tie and slide as gap rules | index = k mod L<sub>p</sub> with swing from k; held notes carried to the next step that fires; internal clock beat = origin + s · BPM / (60 F<sub>s</sub>) | Every length repeats after that many steps, each step on its sample; ties end with the gate of the last tied step; steps on the same sample for block sizes 1 to 4096 at 44.1–192 kHz, internal clock included |
| **Scale lock (§17.4–17.5)** | Nearest member of a pitch-class set | 12-bit masks for 13 scales; search outward, below before above (ties to the lower note); a menu pick fills the 16 steps with the scale from 48 + key, one UNDO level (v1.13.0); randomise from a seeded 48-bit LCG | Snapped notes in scale and nearest, ties to the lower; the fill changes notes only; same seed, same pattern |
| **Grain spreads and the stereo cloud (§8.1)** | Each grain's length Size × (1 + ξ<sub>Z</sub>(2υ − 1)) and place clamp(q<sub>v</sub> + ξ<sub>P</sub>(2υ<sub>j</sub> − 1)); constant-power gains keep g<sub>L</sub>² + g<sub>R</sub>² = 2 | The draws are made only while a spread is above 0; gains √2 cos and √2 sin of π(q + 1)/4; mid through the voice's own path, side through a copy of its gain and filter, only while PAN SPREAD is above 0 and the cloud sounds | The cloud's level within 0.5 dB at any PAN SPREAD (`GranularTests`), the voice's within 1.5 dB; the channels differ; no click when it is turned up under a held note; WIDTH moved under a held note renders alike in 4096- and 32-sample blocks; a voice taken for an Oscillator note gets its pan back without a click (`GrainMovementTests`); 4.62% of a core for 16 full clouds, 5.16% with the stereo cloud |
| **Step chance (§17.8)** | A step plays with probability c/100, drawn independently each time it comes round | xorshift64 (13, 7, 17), top 32 bits mod 100, one draw per step that is on and below 100; seeded with splitmix64 of a constant mixed with the transport's start position in samples, at each start or jump | Each step's play rate within 1.5 points of its chance over 10,000 cycles; the same start repeats whatever the block sizes, a different start differs (`StepProbabilityTests`) |
| **Multi-Mode Filter (§12)** | Continuous 2-pole state-variable prototype (12 dB/oct) with LP/HP/BP/Notch outputs | Trapezoidal TPT (`CytomicSvf.h`) matching JUCE operation order; 10 ms mode crossfade; 20 ms exponential cutoff smoothing; coefficients updated every 16 samples while moving | Bit-identical to JUCE `StateVariableTPTFilter` at Res 0%, Drive 0%; 16-sample counter persists across blocks (887 ms vs 1498 ms per 60 s sweep on 16 voices) |
| **Filter Self-Oscillation & Drive (§12.3–12.4)** | Bounded limit-cycle oscillation and alias-free pre-filter saturation | Van der Pol damping k<sub>eff</sub> = k + B<sub>V</sub>q/(B<sub>V</sub>+q), q = c<sub>V</sub>A<sup>2</sup>/L<sup>2</sup> (c<sub>V</sub> = 0.1, B<sub>V</sub> = 2), from quadrature states A<sup>2</sup> = (s<sub>1</sub><sup>2</sup> + s<sub>2</sub><sup>2</sup>)/4 and the ceiling L = max(0.25 · velocity · ampEnv, 10<sup>−6</sup>); double-precision 1st-order ADAA sat(ζ) = ζ/√(1+ζ<sup>2</sup>) with 5% dry crossfade | Self-oscillates at Res ≥ 98% (k ≤ 0), peak ≈ 1.05 L (±1 dB from 100 Hz to 5 kHz, −2.1 dB at 10 kHz, −5.1 dB at 15 kHz at 48 kHz), pitch within 0.02% of f<sub>c</sub>; Drive adds +8.6 dB boost to quiet signals with −32.4 dB vs −32.7 dB alias floor (11–17 dB cleaner than naive clipping) |
| **Feedback (§13)** | Loops from the voice's output to its phase, its fold drive and a comb y = x + g y[n − τ] with poles at z<sup>τ</sup> = g, bounded by a saturating nonlinearity | Tap w[n − 1] after the filter; S = tanh(w/0.25), 10 Hz DC blocker and 10 ms amount per route; → PITCH: two-tap mean, 3 kHz low-pass, no backward read, added to FM's offset; → FOLD: DRIVE × (1 + a<sub>F</sub> ·), clamped 1–10; → DELAY: Hermite read at period × TUNE corrected for the loop's phase at the lowest peak, after the amp envelope, ≤ 98%; output DC blocker; tail fade 60 dB/s, end under −90 dBFS for 10 ms | 96/96 renders finite, DC ≤ −72.1 dBFS; held peak −5.93 dBFS, clipper on ≤ 0.01%; released silent within 0.28 s; comb within 3.87 cents (65 cases); C7 sine at 75%: −50.7 dB against FM's −13.8; no allocation; at amounts 0 the v1.13.0 loop runs, TUNE moved bit-identical; 5.6 points of a core for 16 voices |
| **CHARACTER (§14)** | Pruned Volterra series: Σ h<sub>1</sub>x + Σ h<sub>2</sub>x\|x\| + Σ h<sub>3</sub>x<sup>3</sup> over 64 taps; odd, so odd harmonics only | On the summed voices before tremolo and GAIN; 3× polyphase oversampling between 181-tap Kaiser filters (flat to 19.2 kHz, −89 dB from F<sub>s</sub>/2); kernels × 1/Σh<sub>1</sub>; dry path delayed 60 samples; 10 ms MIX, kernel and in/out crossfades; 10 Hz DC blocker; latency 60 samples reported while MIX > 0 | Even harmonics −143 to −153 dB; x<sup>3</sup>'s 3rd +18.06 dB and x\|x\|'s +12.04 dB per 6 dB; worst alias −88.3 dB (5 kHz full scale), −82.4 dB at −6 dBFS and −77.1 dB at 0 dBFS (8011 Hz); impulse 60 samples late; MIX 0 bit-identical to v1.12.0; about 1% of a core |
| **Chorus (§15.1–15.2)** | Two copies x(t − d(t)), d = 15 ms ± DEPTH × 10 ms swept in quadrature; Doppler ratio 1 − d′(t); out = (1 − M<sub>c</sub>) dry + M<sub>c</sub> copy | Per side a power-of-two line, one Catmull–Rom read; one unit phasor rotated per sample (renormalised per block); MIX, RATE, DEPTH linear over 20, 50, 200 ms; 25 ms priming with MIX at 0; skipped at MIX 0 | Impulse back after exactly 15.000 ms at DEPTH 0; MIX 100% within 0.156 dB of the dry level (to 5 kHz, chords, pink noise); side correlation 1 → 0.18 as DEPTH rises (MIX 100%); MIX 0 bit-identical; no step above the steady sound's |
| **Echo (§15.3–15.5)** | Feedback comb y = x + g y[n − N<sub>e</sub>] with poles at z<sup>N<sub>e</sub></sup> = g, heard as repeats; −20 log<sub>10</sub> g dB per repeat | Hermite tap at N<sub>e</sub> − a/(1 − a), one-pole TONE, soft clip (knee 0.5, ceiling 1), FEEDBACK ≤ 0.95; out = in + M<sub>e</sub> wet; ping-pong cross-feed; nine synced divisions at 40–999 BPM or TIME; one-pole 50 ms glide limited to 1 sample/sample; tail (3 + ⌈ln 10<sup>−6</sup> / ln g⌉) T reported to the host | Repeats on k T within 0.00000 samples at 44.1–192 kHz; L, R, L… in ping-pong; each repeat lower than the last, none above the ceiling; under −120 dBFS within `tailSeconds` (13.30 s against 13.65 s); 819 s the longest; no allocation |
| **Reverb (§15.9, §M12.5)** | Feedback delay network: eight lines through an orthogonal matrix, each loop damped and decaying 60 dB in T<sub>60</sub>; out = dry + M<sub>v</sub> room | Hadamard H<sub>8</sub>/√8; lines 29.7–67.1 ms × (0.6 + 0.8 SIZE), Hermite reads; one-pole damping 18 → 1.5 kHz; g<sub>i</sub> = 10<sup>−3ℓ<sub>i</sub>/T<sub>60</sub></sup>, T<sub>60</sub> = 0.4 × 15<sup>SIZE</sup> s; output 0.6 × the even/odd lines, added to the dry; SIZE glided 50 ms, DAMPING and MIX 20 ms; skipped at MIX 0; tail 2T<sub>60</sub> + 0.1 s reported | T<sub>60</sub> within 10% at SIZE 0, 50, 100%; highs die sooner at DAMPING 100%; under −120 dBFS after the tail; finite at 44.1–192 kHz; wet −6.4 dB under dry at MIX 100% |
| **Velocity, aftertouch, LFO FEEDBACK (§11.11)** | Gains and offsets proportional to velocity v, pressure p and the LFO m | Level ((1 − s) + s v) g<sub>v</sub>; INDEX, DRIVE, AMOUNT + a v; feedback × max(0, 1 + a<sub>F</sub> v); pressure max(channel, poly), 20 ms glide; cutoff + c p octaves, gain 1 − d(1 − p) after the feedback tap, vibrato 2<sup>V p sin/1200</sup>; feedback × max(0, 1 + m L<sub>F</sub>) per sample; each skipped at 0 | Each route at 0 bit-identical; VEL → AMP 0 makes velocities equal; AT → AMP 100% silent without pressure, never above the note's level; polyphonic pressure reaches its own key only; LFO FEEDBACK alone switches no route on (`VelocityTests`, `AftertouchTests`, `FeedbackTests`) |
| **Output Soft Clipper (§16.3)** | Smooth static saturation curve bounding summed voice peaks | Rational polynomial Φ(ζ) = ζ(27+ζ<sup>2</sup>)/(27+9ζ<sup>2</sup>) between knee a = 0.50118723 (−6 dBFS) and ceiling b = 0.89125094 (−1 dBFS), capped at ζ = 3 (+4.5 dBFS) | Zero slope above +4.5 dBFS; ≈ 4 ns/sample vs ≈ 16 ns/sample for `std::tanh` (MSVC) |

## Appendix D. MIDI messages

MIDI sends instructions, not sound. Messages travel serially at 31,250 bits per second as 8-bit bytes, each framed by a start and a stop bit, so a byte takes 10 bits (0.32 ms) and a three-byte note-on about 1 ms. A chord of six notes on a hardware cable therefore spreads over 6 ms; inside a host, MIDI arrives as timestamped events and NeonSynth renders each one at its own sample (§11.5). A **status byte** (top bit 1) says what to do and, for performance messages, on which of 16 channels. A **data byte** (top bit 0) carries a 7-bit value from 0 to 127.

### D.1 Note-on

A note-on is three bytes:

```text
1001 0100   0100 0000   0101 1001
status      data 1      data 2
note-on     key 64      velocity 89
channel 5
```

The low four bits of the status byte hold the channel, counted from zero, so 0100 is channel 5. The MIDI specification defines a note-on with velocity 0 as a note-off.

### D.2 Pitch bend

Pitch bend carries two data bytes, LSB first, which together form a 14-bit value of 16,384 steps centred on 8,192:

$$
v = 128 \times \mathrm{MSB} + \mathrm{LSB} \qquad (0 \ldots 16383,\ \text{centre } 8192)
$$

NeonSynth maps the two halves separately (§11.2), so that both ends reach the full range exactly:

$$
\begin{gathered}
\mathrm{bend} = \frac{v - 8192}{8191} \text{ for } v \ge 8192,\quad \frac{v - 8192}{8192} \text{ below} \\
r = 2^{\mathrm{bend} \times \mathrm{range} / 12}
\end{gathered}
$$

The ratio r is the pitch ratio of §11.2. With the largest range, 24 semitones, full bend up gives exactly r = 4 (two octaves up) and full bend down exactly 0.25.

### D.3 Controllers

A control-change message carries a controller number and a value from 0 to 127. Numbers 0 to 31 are coarse values and 32 to 63 their fine partners; a pair gives 14-bit resolution.

| Number | Meaning | NeonSynth |
|---|---|---|
| 1 | Modulation wheel (fine partner: 33) | Vibrato depth, 7-bit alone or 14-bit with 33 (§11.2) |
| 64 | Sustain pedal: 63 or less off, 64 or more on | Holds released keyboard notes (JUCE's synthesiser) |
| 68 | Legato footswitch: 63 or less normal, 64 or more legato | Sent by NeonSynth's own sequencer on channel 16 to mark a SLIDE step (§17.3) |
| 121 | Reset all controllers | Bend to the centre, wheel to 0, channel pressure to 0 |
| 123 | All notes off (value 0) | Releases the notes on that channel |
| Others below 120 | Undefined or general purpose | Any of them can be learnt by a control (MIDI learn, v1.16.2), except 0, 1, 32, 33 and 64 to 69, which already have a meaning |

An Arturia MiniLab 3 needs no setup to play: its keys send note-ons with velocity, its pitch strip pitch bend and its mod strip controller 1, all read as above. Its faders and knobs send other controller numbers, which a ready map (**Load MiniLab 3 map**, v1.16.2) ties to twelve controls. The map assumes Arturia's factory numbers; on a unit set up differently, use LEARN.

Two more messages carry pressure (v1.16.2, §11.11). **Channel pressure** (status 1101 nnnn) has one data byte, the pressure for the whole channel; **polyphonic key pressure** (status 1010 nnnn) has two, the key and its pressure. Each voice hears the larger of the two for its key, over 127, glided over 20 ms.

### D.4 Timing

MIDI's own synchronization uses single-byte real-time messages: timing clock, start, stop and continue, with the clock sent 24 times per quarter note. NeonSynth does not use them: as a plugin it reads the host's transport for each block (tempo, position and time signature; §11.1, §17.1), which is sample-accurate, and in the Standalone it runs on its own clock at TEMPO (§17.7).

*Background reading: Audio Engineering Explained (Elsevier, 2010), Chapter 17, MIDI.*

## Appendix E. References

The text cites these as [Author year], where it relies on them. Each entry was checked against the source itself. Online sources are given as they were found; the reader may need a search engine if one has moved.

- **Bencina 2011** R. Bencina, "Real-time audio programming 101: time waits for nothing", *rossbencina.com*, 2011 (lightly updated 13 August 2011). <http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing>
- **Bilbao et al. 2017** S. Bilbao, F. Esqueda, J. D. Parker and V. Välimäki, "Antiderivative antialiasing for memoryless nonlinearities", *IEEE Signal Processing Letters*, 2017. doi:10.1109/LSP.2017.2675541
- **Catmull–Rom 1974** E. Catmull and R. Rom, "A class of local interpolating splines", in R. E. Barnhill and R. F. Riesenfeld (eds), *Computer Aided Geometric Design*, Academic Press, 1974, pp. 317–326. doi:10.1016/B978-0-12-079050-0.50020-5
- **Chowning 1973** J. Chowning, "The synthesis of complex audio spectra by means of frequency modulation", *Journal of the Audio Engineering Society* 21(7), 1973, pp. 526–534.
- **Doumler 2015** T. Doumler, "C++ in the audio industry", talk at CppCon 2015.
- **Esqueda et al. 2016** F. Esqueda, V. Välimäki and S. Bilbao, "Rounding corners with BLAMP", *Proceedings of the 19th International Conference on Digital Audio Effects (DAFx-16)*, Brno, 2016.
- **Jaffe–Smith 1983** D. A. Jaffe and J. O. Smith, "Extensions of the Karplus–Strong plucked-string algorithm", *Computer Music Journal* 7(2), 1983, pp. 56–69.
- **J. O. Smith 2010** J. O. Smith III, *Physical Audio Signal Processing*, W3K Publishing, 2010, ISBN 978-0-9745607-2-4; online at <https://ccrma.stanford.edu/~jos/pasp/> (the Karplus–Strong algorithms are in its section of that name).
- **Karplus–Strong 1983** K. Karplus and A. Strong, "Digital synthesis of plucked-string and drum timbres", *Computer Music Journal* 7(2), 1983, pp. 43–55.
- **Niemitalo 2001** O. Niemitalo, "Polynomial interpolators for high-quality resampling of oversampled audio", October 2001 (revised). <https://yehar.com/blog/wp-content/uploads/2009/08/deip.pdf>
- **Oppenheim–Schafer 2010** A. V. Oppenheim and R. W. Schafer, *Discrete-Time Signal Processing*, 3rd edition, Pearson, 2010, ISBN 978-0-13-198842-2.
- **Parker et al. 2016** J. D. Parker, V. Zavalishin and E. Le Bivic, "Reducing the aliasing of nonlinear waveshaping using continuous-time convolution", *Proceedings of the 19th International Conference on Digital Audio Effects (DAFx-16)*, Brno, 2016.
- **Roads 2001** C. Roads, *Microsound*, MIT Press, 2001, ISBN 978-0-262-18215-7.
- **Schetzen 1980** M. Schetzen, *The Volterra and Wiener Theories of Nonlinear Systems*, Wiley, New York, 1980.
- **Schmitz–Embrechts 2016** T. Schmitz and J.-J. Embrechts, "A new toolbox for the identification of diagonal Volterra kernels allowing the emulation of nonlinear audio devices", *Proceedings of the 22nd International Congress on Acoustics (ICA 2016)*, 5–9 September 2016.
- **Steinberg VST 3** Steinberg Media Technologies, *VST 3 Developer Portal*. <https://steinbergmedia.github.io/vst3_dev_portal/>
- **Strogatz 2015** S. H. Strogatz, *Nonlinear Dynamics and Chaos: With Applications to Physics, Biology, Chemistry, and Engineering*, 2nd edition, Westview Press, 2015, ISBN 978-0-8133-4910-7.
- **Välimäki et al. 2010** V. Välimäki, J. Nam, J. O. Smith and J. S. Abel, "Alias-suppressed oscillators based on differentiated polynomial waveforms", *IEEE Transactions on Audio, Speech, and Language Processing* 18(4), 2010, pp. 786–798. doi:10.1109/TASL.2009.2026507
- **van der Pol 1926** B. van der Pol, "On 'relaxation-oscillations'", *The London, Edinburgh, and Dublin Philosophical Magazine and Journal of Science*, 7th series, 2(11), 1926, pp. 978–992. doi:10.1080/14786442608564127
- **Zavalishin 2020** V. Zavalishin, *The Art of VA Filter Design*, revision 2.1.2, Native Instruments, 2020. <https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf> (revision 2.1.0)
