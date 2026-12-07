#!/usr/bin/env python3
"""Everything at Once: a two-pass, 15-part NeonSynth v1.16.2 render that uses every family of
features in the current changelog at the same time.

    python everything_at_once.py --dry-run                       # score only, no plugin needed
    python everything_at_once.py path/to/NeonSynth.vst3 --list-params
    python everything_at_once.py path/to/NeonSynth.vst3 --out everything_at_once

Needs numpy, mido, pedalboard and the NeonSynth v1.16.2 VST3. Put this file in docs/demo/ of the
repository: it borrows set_pattern() from make_demo.py and load_sample() from
render_machine_remembers.py, the way render_phase_transitions.py does.

The piece: 64 bars at 108 BPM in A minor (2 min 22 s plus a 10 s tail), one NeonSynth instance
per part (a patch is one instance), every sound NeonSynth. Only a gain per part, the final fade and
peak normalisation touch the audio afterwards.

  Pass 1 (13 parts)
   chords   CHORD (Min7, Maj7, Add9, Sus4 on one key each), GLIDE between chords, channel
            AFTERTOUCH swelling AT->CUTOFF, AT->AMP and AT->VIBRATO, chorus, echo, reverb
   organ    CHORD Diatonic from KEY and SCALE (A Dorian), LFO vibrato and tremolo, velocity->amp
   bass     Random source, CHOP, fold, per-voice FEEDBACK (->FOLD, ->DELAY), filter envelope,
            VEL->FOLD, mono LEGATO with GLIDE
   acid     the step sequencer as a 303 (ties, slides, accents), HOLD, FM, VEL->FM, VEL->FOLD,
            feedback->pitch
   bells    RING modulator and FM with velocity-controlled index, PITCH envelope chirp,
            CHARACTER (Volterra), ping-pong echo, reverb
   kick, snare, toms, hats, crash   all NeonSynth: pitch-envelope drums, noise, fold, high-pass
   arp      CHOP comb sweeping, fold, band-pass, 1/16 echo
   lead     Sample source looped, mono LEGATO, GLIDE, mod wheel, POLYPHONIC aftertouch to
            vibrato and cutoff, pitch bend, chorus, echo, CHARACTER, reverb
   risers   noise through a resonant band-pass sweeping ten octaves, twice
  Pass 2 (2 parts)
   Twelve seconds of the mix from bar 30 are cut out of pass 1, normalised and loaded into NeonSynth as a sample.
   cloud    Granular: that excerpt as a scanning grain cloud under the breakdown and the outro
   voice    Sample: the excerpt played as a pitched one-shot melody. The machine hears itself.

Pedalboard may report a host tempo of its own (120 BPM), which NeonSynth prefers to Sequencer Tempo, so
the echoes are not synced: each is given its time in milliseconds worked out from 108 BPM.
Parameters are set by the Python names pedalboard derives from their display names (tests/parameter-layout.txt
lists the display names); if one is missing the run stops before rendering and says which. --list-params
prints them. A full render takes a long time (15 parts of 152 s each, in 25 ms steps) and is not in
tests/run_demos.py. --dry-run is the check CI can make.
"""
import argparse
import difflib
import math
import random
import runpy
import sys
from pathlib import Path

import mido

SR = 48000
BPM = 108.0
BEAT = 60.0 / BPM
BAR = 4 * BEAT
BARS = 64
TAIL = 10.0
LENGTH = BARS * BAR + TAIL
STEP = 0.025                      # seconds between parameter updates
EXCERPT_BAR, EXCERPT_SECONDS = 30, 12.0
rng = random.Random(1162)

CH_ROOTS = [57, 53, 48, 55]                       # Am7, Fmaj7, Cadd9, Gsus4 on one key each
CH_TYPES = ["Min7", "Maj7", "Add9", "Sus4"]
ARP_TONES = [[57, 60, 64, 67], [53, 57, 60, 64], [55, 60, 62, 64], [55, 60, 62, 67]]
DORIAN = [57, 59, 60, 62, 64, 66, 67]             # A Dorian from A3
ACID = [(45, 127, ""), (45, 68, ""), (57, 100, "slide"), (55, 84, ""),
        (45, 118, ""), None, (48, 92, "slide"), (52, 78, ""),
        (45, 124, ""), (57, 74, "tie"), (57, 74, ""), (55, 104, "slide"),
        (48, 86, ""), (45, 120, ""), (43, 84, "slide"), (45, 98, "")]
MELODY = [(76, 0.0, 3.0), (79, 3.0, 1.0), (77, 4.0, 2.5), (72, 6.5, 1.5),
          (76, 8.0, 2.0), (79, 10.0, 1.0), (84, 11.0, 1.0), (83, 12.0, 4.0),
          (81, 16.0, 3.0), (84, 19.0, 1.0), (83, 20.0, 2.0), (79, 22.0, 2.0),
          (77, 24.0, 2.0), (76, 26.0, 2.0), (74, 28.0, 1.0), (76, 29.0, 3.0)]
GAIN = dict(chords=.55, organ=.40, bass=.80, acid=.55, bells=.45, kick=1.2, snare=.9, toms=.8,
            hats=.38, crash=.30, arp=.42, lead=.60, riser=.35, cloud=.60, voice=.50)


def at(bar, beat=0.0):
    return (bar * 4 + beat) * BEAT


def bar_of(t):
    return int(t // BAR)


def clamp7(x):
    return max(0, min(127, int(round(x))))


def sweep(t, start, end, low, high):
    x = min(1.0, max(0.0, (t - start) / (end - start)))
    return low * (high / low) ** x


def note(n, on, off, velocity):
    return [(on, mido.Message("note_on", note=n, velocity=velocity)),
            (off, mido.Message("note_off", note=n))]


def hit(n, on, velocity, length=.25):
    """One note: the pitch envelope (v1.15) makes the drop, not the glide trick of make_demo.py."""
    return note(n, on, on + length, velocity)


def echo_ms(division):
    """Milliseconds of an echo division ('1/4', '1/8.') at BPM."""
    value = division.rstrip(".")
    ms = BEAT * 1000 * 4 / int(value.split("/")[1])
    return ms * 1.5 if division.endswith(".") else ms


def free_echo(params):
    """The host's tempo wins over Sequencer Tempo when it reports one (NeonSynthProcessor::lfoTransport),
    and pedalboard may report its 120 BPM default, so a synced echo would not follow 108 BPM. Every echo
    is given its time in milliseconds instead."""
    if params.get("echo_sync") and "echo_division" in params:
        rest = {k: v for k, v in params.items() if k != "echo_division"}
        return dict(rest, echo_sync=False, echo_time=echo_ms(params["echo_division"]))
    return params


def trim_repeats(msgs):
    """A note-off names a pitch, not a hit, so one left over from an earlier hit would release a newer hit
    of the same pitch. Each note-off is moved to just before the next note-on of its pitch."""
    msgs = sorted(msgs, key=lambda m: m[0])
    ons, offs = {}, {}
    for i, (when, message) in enumerate(msgs):
        if message.type == "note_on":
            ons.setdefault(message.note, []).append(i)
        elif message.type == "note_off":
            offs.setdefault(message.note, []).append(i)
    out = list(msgs)
    for n, on_list in ons.items():
        for k in range(len(on_list) - 1):
            on, nxt, off = on_list[k], msgs[on_list[k + 1]][0], offs[n][k]
            if nxt < msgs[off][0]:
                out[off] = (max(msgs[on][0] + .002, nxt - .005), msgs[off][1])
    return sorted(out, key=lambda m: m[0])


def part(name, params, msgs, auto=None, pattern=None, needs_sample=False):
    return dict(name=name, params=dict(sequencer_tempo=BPM, **free_echo(params)), msgs=trim_repeats(msgs),
                auto=auto, pattern=pattern, sample=needs_sample, gain=GAIN[name])


# ---------------------------------------------------------------- the parts
def chords_part():
    msgs = []
    for bar in range(0, 56):
        on, off = at(bar), at(bar + 1) - .06
        msgs += note(CH_ROOTS[bar % 4], on, off, 86)
        count = int(BAR / .05)
        for k in range(count):                    # channel pressure: a swell through every bar
            level = 15 + 105 * math.sin(math.pi * k / count) ** 1.5
            msgs.append((on + k * .05, mido.Message("aftertouch", value=clamp7(level))))
    params = dict(waveform="Sawtooth", voices=16, glide=90., attack=.08, decay=.6, sustain=.7, release=1.4,
                  cutoff=700., filter_resonance=18., filter_env_amount=1.2, filter_decay=.8, filter_sustain=.4,
                  stereo_width=1., chord="Min7", at_cutoff=2., at_amp=40., at_vibrato=30.,
                  chorus_rate=.35, chorus_depth=60., chorus_mix=45.,
                  echo_sync=True, echo_division="1/4.", echo_feedback=40., echo_tone=3500., echo_ping_pong=True,
                  echo_mix=14., reverb_size=70., reverb_damping=45., reverb_mix=28.)
    # t + STEP: the chord type changes in the chunk before the downbeat, so the note-on meets it.
    auto = lambda t: dict(chord=CH_TYPES[bar_of(t + STEP) % 4], cutoff=sweep(t, 0, 24 * BAR, 700., 3200.))
    return part("chords", params, msgs, auto)


def organ_part():
    msgs, plan = [], [(0, 2), (3, 4), (2, 6), (0, 4)]
    for bar in list(range(24, 44)) + list(range(52, 60)):
        a, b = plan[bar % 4]
        msgs += note(DORIAN[a], at(bar), at(bar, 2) - .05, 92) + note(DORIAN[b], at(bar, 2), at(bar + 1) - .05, 80)
    params = dict(waveform="Square", voices=16, attack=.004, decay=.35, sustain=.6, release=.25, cutoff=2400.,
                  chord="Diatonic", sequencer_key="A", sequencer_scale="Dorian", stereo_width=.8,
                  lfo_shape="Sine", lfo_rate=5.5, lfo_pitch=.10, lfo_amp=12., amp_velocity=60.,
                  chorus_rate=.8, chorus_depth=35., chorus_mix=30., reverb_size=40., reverb_mix=16.)
    return part("organ", params, msgs)


def bass_part():
    msgs = []
    for bar in list(range(8, 44)) + list(range(52, 62)):
        root = CH_ROOTS[bar % 4] - 24
        for start, length, velocity in [(0, .9, 112), (2, .9, 104), (3.5, .4, 76)]:
            msgs += note(root + (12 if start == 3.5 else 0), at(bar, start), at(bar, start + length) - .02, velocity)
    params = dict(source="Random", chop_overtone=60., chop_comb=2, fold_drive=4., fold_mix=40.,
                  feedback_fold=25., feedback_delay=-40., feedback_tune=.5, fold_velocity=3., amp_velocity=70.,
                  voices=1, legato=True, glide=40., attack=.004, decay=.25, sustain=.55, release=.12,
                  stereo_width=0., cutoff=280., filter_resonance=30., filter_env_amount=2.5, filter_decay=.2,
                  filter_sustain=0., filter_velocity=1.2)
    auto = lambda t: dict(cutoff=280. * 2.0 ** (1.2 * (.5 + .5 * math.sin(2 * math.pi * t / (2 * BEAT)))),
                          fold_mix=sweep(t, 16 * BAR, 40 * BAR, 40., 80.))
    return part("bass", params, msgs, auto)


def acid_part():
    msgs = note(60, at(16), at(16) + .2, 96) + note(60, at(52), at(52) + .2, 96)   # one key latched by HOLD
    held = lambda t: at(16) <= t < at(44) or at(52) <= t < at(62)
    params = dict(waveform="Sawtooth", voices=1, glide=70., hold=True, sequencer_sync=False,
                  sequencer_mode="Transpose", sequencer_rate="1/16", sequencer_gate=.55, sequencer_on=True,
                  filter_mode="Low-pass", cutoff=220., filter_resonance=72., filter_drive=45.,
                  filter_env_amount=3.2, filter_attack=.001, filter_decay=.16, filter_sustain=0.,
                  filter_release=.08, filter_velocity=1.6, fm_index=1., fm_velocity=2.5,
                  fold_drive=3., fold_mix=10., fold_velocity=3., feedback_pitch=12.,
                  attack=.002, decay=.25, sustain=.65, release=.05, stereo_width=0.,
                  echo_sync=True, echo_division="1/8", echo_feedback=30., echo_ping_pong=True, echo_mix=10.)
    auto = lambda t: dict(hold=held(t), cutoff=sweep(t, at(16), at(40), 220., 900.),
                          filter_resonance=72. + 14. * min(1., max(0., (t - at(28)) / (4 * BAR))))
    return part("acid", params, msgs, auto, pattern=ACID)


def bells_part():
    msgs, scale = [], [69, 72, 74, 76, 79, 81, 84]
    for bar in list(range(0, 24)) + list(range(40, 62)):
        for beat in rng.sample([0, .5, 1, 1.5, 2, 2.5, 3, 3.5], k=3 if bar >= 8 else 2):
            n = rng.choice(scale) - (0 if rng.random() < .7 else 12)
            msgs += note(n, at(bar, beat), at(bar, beat) + 1.2, rng.randint(40, 118))
    params = dict(waveform="Sine", ring_ratio=3.5, ring_track=True, ring_mix=55., fm_index=1., fm_velocity=2.,
                  pitch_env_amount=5., pitch_env_decay=35., attack=.001, decay=2.2, sustain=0., release=2.5,
                  cutoff=9000., character="Analog Warmth", character_mix=25., amp_velocity=85., stereo_width=.9,
                  echo_sync=True, echo_division="1/4", echo_feedback=55., echo_ping_pong=True, echo_mix=28.,
                  reverb_size=65., reverb_mix=35.)
    return part("bells", params, msgs)


def drum_parts():
    kick, snare, toms, hats, crash = [], [], [], [], []
    for bar in list(range(16, 44)) + list(range(52, 62)):
        for beat in range(4):
            kick += hit(33, at(bar, beat), 124 if beat == 0 else 108)
        if bar % 4 == 3:
            kick += hit(33, at(bar, 3.5), 88)
    for bar in list(range(24, 44)) + list(range(52, 62)):
        for beat in (1, 3):
            snare += hit(50, at(bar, beat), 116)
    for drop in (24, 52):                           # a roll over the last two beats before each drop
        for i in range(16):
            snare += hit(50, at(drop - 1, 2) + i * BEAT / 8, 50 + 4 * i, .06)
    for bar in (43, 59):                            # tom fills
        for i, n in enumerate([53, 50, 48, 45, 53, 50, 48, 45]):
            toms += hit(n, at(bar, 2) + i * BEAT / 4, 90 + i, .3)
    for bar in list(range(12, 44)) + list(range(52, 62)):
        for eighth in range(8):
            on = at(bar, eighth / 2)
            if eighth % 2:
                hats += note(96, on, on + .03, 92)
            if bar >= 24 and eighth % 2:
                hats += note(100, on + BEAT / 4, on + BEAT / 4 + .02, 48)
    for bar in (24, 52):
        crash += note(88, at(bar), at(bar) + .5, 112)
    return [
        part("kick", dict(waveform="Sine", voices=1, pitch_env_amount=40., pitch_env_decay=55., fold_drive=2.,
                          fold_mix=15., attack=.001, decay=.32, sustain=0., release=.12, stereo_width=0.,
                          filter_enabled=False, amp_velocity=80.), kick),
        part("snare", dict(waveform="Triangle", noise=55., voices=1, pitch_env_amount=18., pitch_env_decay=70.,
                           fold_drive=3., fold_mix=25., filter_mode="Low-pass", cutoff=7500., filter_resonance=10.,
                           attack=.001, decay=.14, sustain=0., release=.1, stereo_width=.3,
                           reverb_size=30., reverb_mix=15.), snare),
        part("toms", dict(waveform="Sine", pitch_env_amount=14., pitch_env_decay=160., attack=.001, decay=.35,
                          sustain=0., release=.2, cutoff=3000., stereo_width=.6, echo_sync=True, echo_division="1/8",
                          echo_feedback=35., echo_mix=15., reverb_mix=12.), toms),
        part("hats", dict(waveform="Square", noise=100., fold_drive=7., fold_mix=55., filter_mode="High-pass",
                          cutoff=5000., filter_resonance=30., attack=.001, decay=.05, sustain=0., release=.06,
                          stereo_width=.7, amp_velocity=100., echo_sync=True, echo_division="1/16", echo_feedback=25.,
                          echo_ping_pong=True, echo_mix=12.), hats,
             lambda t: dict(cutoff=sweep(t, at(12), at(40), 5000., 8000.))),
        part("crash", dict(waveform="Square", noise=100., fold_drive=6., fold_mix=40., filter_mode="High-pass",
                           cutoff=4500., filter_resonance=15., attack=.001, decay=1.8, sustain=0., release=1.8,
                           stereo_width=1., reverb_size=60., reverb_mix=25.), crash),
    ]


def arp_part():
    msgs = []
    order = [0, 2, 4, 1, 5, 3, 6, 2, 7, 4, 6, 3, 5, 1, 4, 2]
    for bar in list(range(32, 44)) + list(range(52, 60)):
        tones = ARP_TONES[bar % 4] + [n + 12 for n in ARP_TONES[bar % 4]]
        for i in range(16):
            on = at(bar, i / 4)
            msgs += note(tones[order[i] % 8] + 12, on, on + BEAT / 4 * .7, 118 if i % 4 == 0 else 62 + 9 * (i % 3))
    params = dict(waveform="Sawtooth", chop_comb=2, fold_drive=5., fold_mix=45., filter_mode="Band-pass",
                  filter_resonance=55., filter_velocity=.8, attack=.002, decay=.14, sustain=.15, release=.2,
                  stereo_width=.9, cutoff=1500., echo_sync=True, echo_division="1/16", echo_feedback=35.,
                  echo_ping_pong=True, echo_mix=18., reverb_mix=10.)
    auto = lambda t: dict(chop_overtone=100. + 95. * math.sin(2 * math.pi * (t - at(32)) / (4 * BAR)),
                          chop_comb=2 if t < at(40) else 5, cutoff=sweep(t, at(32), at(58), 1200., 6000.))
    return part("arp", params, msgs, auto)


def lead_part():
    msgs, phrases = [], [(24, 0), (32, 5), (52, 12)]      # start bar, transposition
    for start, shift in phrases:
        t0 = at(start)
        for n, beat, length in MELODY:
            on, off = t0 + beat * BEAT, t0 + (beat + length) * BEAT + .04
            msgs += note(n + shift, on, off, 100)
            for k in range(int((off - on) / .05)):        # polyphonic aftertouch grows through the note
                level = 20 + 80 * min(1., k * .05 / max(.5, length * BEAT))
                msgs.append((on + k * .05, mido.Message("polytouch", note=n + shift, value=clamp7(level))))
        end = t0 + 32 * BEAT
        t = t0
        while t < end:                                    # the mod wheel rises through each note
            beat = (t - t0) / BEAT
            begin = max(b for _, b, _ in MELODY if b <= beat + 1e-9)
            msgs.append((t, mido.Message("control_change", control=1, value=clamp7((beat - begin - .5) * 60))))
            t += .05
        for i in range(41):                               # the last note bends down a whole tone
            x = i / 40
            msgs.append((end - 2 * BEAT + x * 1.5 * BEAT, mido.Message("pitchwheel", pitch=int(-8191 * x * x))))
        later = [at(bar) for bar, _ in phrases if bar > start]     # reset before the next phrase's first note
        msgs.append((min(end + .5, min(later, default=end + .5) - .01), mido.Message("pitchwheel", pitch=0)))
    params = dict(source="Sample", sample_loop="Loop", sample_root=72, sample_start=.05, sample_loop_start=.2,
                  sample_loop_end=.7, sample_crossfade=40., voices=1, legato=True, glide=120., vibrato_depth=35.,
                  pitch_bend_range=2, attack=.15, decay=.6, sustain=.75, release=1.8, stereo_width=.5, cutoff=3000.,
                  at_vibrato=60., at_cutoff=1.5, chorus_rate=.5, chorus_depth=45., chorus_mix=30.,
                  echo_sync=True, echo_division="1/8.", echo_feedback=40., echo_ping_pong=True, echo_mix=25.,
                  character="Analog Warmth", character_mix=30., reverb_size=60., reverb_damping=50., reverb_mix=28.)
    return part("lead", params, msgs, lambda t: dict(cutoff=sweep(t, at(24), at(60), 2200., 6500.)))


def riser_part():
    msgs = []
    for start in (20, 48):
        msgs += note(60, at(start), at(start + 4), 100)
    params = dict(waveform="Square", noise=100., filter_mode="Band-pass", cutoff=300., filter_resonance=55.,
                  attack=3.5, decay=.1, sustain=1., release=.6, stereo_width=1., lfo_shape="Triangle",
                  lfo_rate=6., lfo_cutoff=.5, reverb_size=60., reverb_mix=35.)
    def auto(t):
        start = 20 if t < at(40) else 48
        return dict(cutoff=sweep(t, at(start), at(start + 4), 300., 9000.))
    return part("riser", params, msgs, auto)


def memory_parts():
    cloud, voice = [], []
    for bar in range(44, 64, 4):
        chord = [57, 60, 64] if bar % 8 == 4 else [53, 57, 60]
        cloud += sum((note(n, at(bar) + .05 * i, at(bar + 4) - .1, 70) for i, n in enumerate(chord)), [])
    for bar, n in [(44, 60), (46, 55), (48, 64), (50, 60), (60, 57)]:
        voice += note(n, at(bar), at(bar, 3.5) if bar != 60 else at(63), 90)
    return [
        part("cloud", dict(source="Granular", sample_root=60, grain_size=200., grain_density=50., grain_spray=.5,
                           grain_pitch_jitter=14., grain_scan=.05, attack=1.5, decay=1., sustain=.8, release=4.,
                           cutoff=2600., stereo_width=1., lfo_shape="Sine", lfo_rate=.08, lfo_amp=24.,
                           lfo_cutoff=.8, echo_sync=True, echo_division="1/4.", echo_feedback=45., echo_tone=2500.,
                           echo_ping_pong=True, echo_mix=22., reverb_size=80., reverb_damping=55., reverb_mix=38.),
             cloud, lambda t: dict(grain_position=.5 + .4 * math.sin(2 * math.pi * t / 53)), needs_sample=True),
        part("voice", dict(source="Sample", sample_root=60, sample_loop="One-shot", attack=.03, decay=.5,
                           sustain=.8, release=.8, cutoff=4000., stereo_width=.6, vibrato_depth=15.,
                           chorus_mix=30., echo_sync=True, echo_division="1/8.", echo_feedback=35.,
                           echo_ping_pong=True, echo_mix=20., reverb_mix=25.), voice, needs_sample=True),
    ]


def build():
    first = [chords_part(), organ_part(), bass_part(), acid_part(), bells_part(), *drum_parts(),
             arp_part(), lead_part(), riser_part()]
    return first, memory_parts()


# ---------------------------------------------------------------- rendering
def plugin_path(vst):
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


def apply(plugin, params, where=""):
    for key, value in params.items():
        if key not in plugin.parameters:
            close = difflib.get_close_matches(key, list(plugin.parameters), n=3)
            raise KeyError(f"{where}: no parameter '{key}' (closest: {close}); run with --list-params")
        setattr(plugin, key, value)


def preflight(vst, specs):
    import pedalboard
    for spec in specs:
        plugin = pedalboard.load_plugin(vst)
        apply(plugin, spec["params"], spec["name"])
        for t in (0.0, at(10), at(30), at(50), at(63)):
            if spec["auto"]:
                apply(plugin, spec["auto"](t), spec["name"] + " (automation)")
        print(f"  checked {spec['name']}")


def render_part(vst, helpers, spec, sample=None):
    import numpy as np
    import pedalboard
    plugin = pedalboard.load_plugin(vst)
    if sample:
        helpers["load_sample"](plugin, Path(sample))
    if spec["pattern"]:
        helpers["set_pattern"](plugin, spec["pattern"])
    apply(plugin, spec["params"], spec["name"])
    size = int(round(STEP * SR))
    chunks = int(round(LENGTH / STEP))
    queued = [[] for _ in range(chunks)]
    for when, message in spec["msgs"]:
        sample_index = int(round(when * SR))
        i = min(chunks - 1, sample_index // size)
        queued[i].append(message.copy(time=(sample_index - i * size) / SR))
    out = []
    for i in range(chunks):
        if spec["auto"]:
            apply(plugin, spec["auto"](i * STEP), spec["name"])
        out.append(plugin.process(sorted(queued[i], key=lambda m: m.time), STEP, SR, buffer_size=256, reset=i == 0))
    audio = np.concatenate(out, axis=1)
    if not np.isfinite(audio).all() or not np.any(audio):
        raise ValueError(f"{spec['name']}: silent or not finite")
    return audio


def load_helpers():
    here = Path(__file__).resolve().parent
    helpers = {}
    helpers.update(runpy.run_path(str(here / "make_demo.py"), run_name="demo_base"))
    helpers.update(runpy.run_path(str(here / "render_machine_remembers.py"), run_name="memory_base"))
    return helpers


def write_wav(path, audio, bits=24):
    from pedalboard.io import AudioFile
    with AudioFile(str(path), "w", SR, 2, bit_depth=bits) as f:
        f.write(audio.astype("float32"))


def summary(specs):
    for spec in specs:
        ons = sum(1 for _, m in spec["msgs"] if m.type == "note_on")
        print(f"  {spec['name']:7s} {ons:5d} notes, {len(spec['msgs']):6d} MIDI events, {len(spec['params'])} parameters")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("vst", nargs="?")
    ap.add_argument("--out", type=Path, default=Path("everything_at_once"))
    ap.add_argument("--dry-run", action="store_true", help="build the score and print it; no plugin")
    ap.add_argument("--list-params", action="store_true")
    args = ap.parse_args()
    first, memory = build()
    if args.dry_run or not args.vst:
        print(f"{BARS} bars at {BPM:g} BPM = {BARS * BAR:.1f} s + {TAIL:g} s tail")
        summary(first + memory)
        return 0
    import numpy as np
    import pedalboard
    vst = plugin_path(args.vst)
    if args.list_params:
        for key, value in pedalboard.load_plugin(vst).parameters.items():
            print(key, "=", value)
        return 0
    print("Checking every parameter name before rendering:")
    preflight(vst, first + memory)
    helpers = load_helpers()
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "stems").mkdir(exist_ok=True)
    mix = None
    for spec in first:
        print(f"Pass 1: {spec['name']}")
        audio = render_part(vst, helpers, spec)
        write_wav(args.out / "stems" / f"{spec['name']}.wav", audio * spec["gain"])
        mix = audio * spec["gain"] if mix is None else mix + audio * spec["gain"]
    start = int(at(EXCERPT_BAR) * SR)
    excerpt = mix[:, start:start + int(EXCERPT_SECONDS * SR)].copy()
    edge = int(.03 * SR)
    excerpt[:, :edge] *= np.linspace(0, 1, edge)
    excerpt[:, -edge:] *= np.linspace(1, 0, edge)
    excerpt *= .75 / float(np.max(np.abs(excerpt)))
    sample = args.out / "excerpt_from_pass1.wav"
    write_wav(sample, excerpt)
    for spec in memory:
        print(f"Pass 2: {spec['name']} (from the excerpt)")
        audio = render_part(vst, helpers, spec, sample)
        write_wav(args.out / "stems" / f"{spec['name']}.wav", audio * spec["gain"])
        mix = mix[:, :audio.shape[1]] + audio * spec["gain"]
    fade = int(4 * SR)
    mix[:, -fade:] *= np.linspace(1, 0, fade) ** 2
    mix *= 10 ** (-1 / 20) / float(np.max(np.abs(mix)))
    write_wav(args.out / "Everything_at_Once.wav", mix)
    print(f"wrote {args.out / 'Everything_at_Once.wav'} ({mix.shape[1] / SR:.1f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
