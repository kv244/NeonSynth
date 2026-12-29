# Romanian terms for the NeonSynth manuals

Draft for Julian's review. Both Romanian editions use this list; a term changed here is changed in both.

**Style.** The reader is "tu". Control names, menu entries, preset names and code stay exactly as on screen, in English. Romanian letters are ă â î ș ț (with a comma below, not a cedilla), quotation marks are „ ”, and decimals take a comma in running text (23,6 kHz), except in code and on-screen readings. An English word gets its Romanian ending directly when it ends in a letter pronounced as written (pluginul, aliasingul, presetul) and with a hyphen otherwise (LFO-ul, sample-ul).

## To decide

| English | Proposed | Alternative | Why |
|---|---|---|---|
| scale (music) | gamă | scară | The Romanian web page uses both; "gamă" is the usual word in music teaching |
| sample (a recording) | sample | eșantion | Keeps it apart from the next one |
| sample (one number) | eșantion | sample | Matches "frecvență de eșantionare" |
| envelope | anvelopă | înfășurătoare | The web page says "anvelopă"; "înfășurătoare" is the signal-theory word |
| SHAPE strip | banda SHAPE | fâșia SHAPE | "Bandă" is also a frequency band, so it always comes with SHAPE nearby |
| slider | glisor | cursor | "Cursor" is the mouse pointer |

## Decided

| English | Romanian | Use |
|---|---|---|
| pitch | înălțimea sunetului | What the ear perceives. Shortened to „înălțime” once the meaning is clear. English stays in names: PITCH tab, pitch bend (Julian, 29 Dec 2026) |
| frequency | frecvență | The physical quantity, measured in Hz |
| key, tonality | tonalitate | Never for pitch |
| tone | ton | A single tone; never for pitch |

## Sound and waves

| English | Romanian |
|---|---|
| waveform | formă de undă |
| cycle | ciclu |
| sawtooth, square, triangle, sine | dinte de fierăstrău, undă dreptunghiulară, triunghi, sinusoidă |
| harmonic, partial | armonică, parțială |
| fundamental | fundamentală |
| phase | fază |
| level | nivel |
| loudness | tărie |
| noise | zgomot |
| spectrum, analyser | spectru, analizor |
| overshoot, ripple | supracreștere, ondulații |
| sideband, carrier, modulator | bandă laterală, purtătoare, modulator |
| beat (two close tones) | bătaie |

## Digital signal processing

| English | Romanian |
|---|---|
| sample rate | frecvență de eșantionare |
| Nyquist frequency | frecvența Nyquist |
| aliasing, folding back | aliasing, repliere |
| band-limited | cu bandă limitată |
| oversampling | supraeșantionare |
| fractional delay | întârziere fracționară |
| delay line | linie de întârziere |
| loop gain | câștig în buclă |
| filter: low-pass, high-pass, band-pass, notch | filtru: trece-jos, trece-sus, trece-bandă, notch |
| cutoff frequency, resonance | frecvență de tăiere, rezonanță |
| comb filter | filtru pieptene |
| self-oscillation, damping | autooscilație, amortizare |
| zero-delay feedback | feedback cu întârziere zero |
| difference equation | ecuație cu diferențe |
| wavetable | wavetable |
| grain, granular synthesis | granulă, sinteză granulară |
| window (of a grain) | fereastră |

## Playing and sequencing

| English | Romanian |
|---|---|
| note, chord | notă, acord |
| key (tonality), key (keyboard) | tonalitate, clapă |
| voice | voce |
| step sequencer, step | secvențiator cu pași, pas |
| bar, beat, sixteenth | măsură, timp, șaisprezecime |
| tie, slide, swing | legătură, slide, swing |
| pitch bend, mod wheel, aftertouch | pitch bend, mod wheel, aftertouch |
| tremolo, vibrato | tremolo, vibrato |
| echo, reverb, chorus | ecou, reverb, chorus |

## Program and code

| English | Romanian |
|---|---|
| plug-in, host | plugin, host |
| preset, session | preset, sesiune |
| default | valoare implicită |
| parameter, control | parametru, control |
| audio thread | firul audio |
| buffer, block | buffer, bloc |
| bit-identical | identic bit cu bit |
| crossfade | crossfade |

## Kept in English

wavefolder, ring modulator, feedback, drive, velocity, gate, glide, legato, preset, plugin, crossfade, clipping, dither, layout and the names of algorithms (BLEP, BLAMP, ADAA, TPT, FM, PM, DFT).

## Section tags

*(regular)* = *(obișnuit)*, *(unusual)* = *(neobișnuit)*, *(advanced)* = *(avansat)*.
