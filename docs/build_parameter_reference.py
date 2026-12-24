#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Writes the user manual's parameter reference table (Technical reference > Parameter reference).

    python docs/build_parameter_reference.py           rewrite the table in the manual
    python docs/build_parameter_reference.py --check   fail if the table is out of date

The IDs, host names, ranges and defaults come from tests/parameter-layout.txt, which
ParameterLayoutTests writes from src/plugin/Parameters.cpp (createParameterLayout()) and checks on
every build, so the table follows the code without parsing C++ here. What the layout does not
hold, how the window labels a control, the unit it shows and the sources it acts on, is in
DETAILS below; a parameter missing from DETAILS stops the script, so a new parameter cannot be
appended without a row. tests/integrity.py also fails when an ID in the layout has no row.

The pedalboard name is the host name as pedalboard (Python) spells it: lower case, every run of
other characters an underscore, and the parameter's label appended ("Output Gain" + "dB" =
output_gain_db), as test_midi.py and docs/figures/render_plots.py use them.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LAYOUT = ROOT / "tests" / "parameter-layout.txt"
MANUAL = ROOT / "docs" / "NeonSynth-User-Manual.md"
START = "<!-- parameter-reference:start (written by docs/build_parameter_reference.py; do not edit by hand) -->"
END = "<!-- parameter-reference:end -->"

ALL = "All"
OSC = "Oscillator"
OSC_RND = "Oscillator, Random"
SMP = "Sample"
GRN = "Granular"
SMP_GRN = "Sample, Granular"
FRACTION = "0–1, shown as %"

# id: (where and how the window labels it, unit, sources it acts on)
DETAILS = {
    "waveform":       ("SOURCE: waveform menu", "choice", OSC),
    "cutoff":         ("FILTER: CUTOFF", "Hz", ALL),
    "filterEnabled":  ("FILTER: ON", "on/off", ALL),
    "attack":         ("ENVELOPE (AMP): ATTACK", "s", ALL),
    "decay":          ("ENVELOPE (AMP): DECAY", "s", ALL),
    "sustain":        ("ENVELOPE (AMP): SUSTAIN", FRACTION, ALL),
    "release":        ("ENVELOPE (AMP): RELEASE", "s", ALL),
    "gain":           ("OUTPUT: GAIN", "dB", ALL),
    "width":          ("OUTPUT: WIDTH", FRACTION, ALL),
    "seqOn":          ("SEQUENCER: RUN", "on/off", ALL),
    "seqSync":        ("SEQUENCER: SYNC", "on/off", ALL),
    "seqTempo":       ("SEQUENCER: TEMPO", "BPM", ALL),
    "seqRate":        ("SEQUENCER: Rate", "choice", ALL),
    "seqSwing":       ("SEQUENCER: SWING", FRACTION, ALL),
    "seqGate":        ("SEQUENCER: GATE", "fraction of a step, shown as %", ALL),
    "seqMode":        ("SEQUENCER: keyboard mode (Layer, Replace, Transpose)", "choice", ALL),
    "source":         ("SOURCE: Source menu", "choice", ALL),
    "smpRoot":        ("SOURCE: ROOT", "MIDI note", SMP_GRN),
    "smpStart":       ("SOURCE (Sample): START", FRACTION, SMP),
    "smpLoop":        ("SOURCE (Sample): loop menu", "choice", SMP),
    "smpLoopStart":   ("SOURCE (Sample): L.START", FRACTION, SMP),
    "smpLoopEnd":     ("SOURCE (Sample): L.END", FRACTION, SMP),
    "smpXfade":       ("SOURCE (Sample): XFADE", "ms", SMP),
    "grPos":          ("SOURCE (Granular): POS", FRACTION, GRN),
    "grScan":         ("SOURCE (Granular): SCAN", "× the sample's speed", GRN),
    "grSize":         ("SOURCE (Granular): SIZE", "ms", GRN),
    "grDensity":      ("SOURCE (Granular): DENS", "grains per second", GRN),
    "grSpray":        ("SOURCE (Granular): SPRAY", FRACTION, GRN),
    "grJitter":       ("SOURCE (Granular): JITTER", "cents", GRN),
    "chopOvertone":   ("SOURCE (SHAPE): OVERTONE", "%", OSC_RND),
    "chopComb":       ("SOURCE (SHAPE): COMB", "×", OSC_RND),
    "noiseLevel":     ("SOURCE (SHAPE): NOISE", "%", OSC_RND),
    "foldDrive":      ("SOURCE (SHAPE): DRIVE", "drive", OSC_RND),
    "foldMix":        ("SOURCE (SHAPE): FOLD", "%", OSC_RND),
    "filterMode":     ("FILTER: mode menu", "choice", ALL),
    "filterRes":      ("FILTER: RES", "%", ALL),
    "filterDrive":    ("FILTER: DRIVE", "%", ALL),
    "filterEnvAmt":   ("FILTER: ENV", "octaves", ALL),
    "filterAttack":   ("ENVELOPE (FILTER): ATTACK", "s", ALL),
    "filterDecay":    ("ENVELOPE (FILTER): DECAY", "s", ALL),
    "filterSustain":  ("ENVELOPE (FILTER): SUSTAIN", FRACTION, ALL),
    "filterRelease":  ("ENVELOPE (FILTER): RELEASE", "s", ALL),
    "filterVel":      ("FILTER: VEL", "octaves", ALL),
    "lfoShape":       ("MODULATION (LFO): shape menu", "choice", ALL),
    "lfoRate":        ("MODULATION (LFO): RATE", "Hz", ALL),
    "lfoSync":        ("MODULATION (LFO): SYNC", "on/off", ALL),
    "lfoDivision":    ("MODULATION (LFO): RATE, as a note length with SYNC on", "choice", ALL),
    "lfoPitch":       ("MODULATION (LFO): PITCH", "semitones", ALL),
    "lfoCutoff":      ("MODULATION (LFO): CUTOFF", "octaves", ALL),
    "lfoAmp":         ("MODULATION (LFO): AMP", "%", ALL),
    "bendRange":      ("MODULATION: BEND", "semitones", ALL),
    "vibrato":        ("MODULATION: VIBRATO (mod wheel)", "cents", ALL),
    "voiceCount":     ("Header: voice lights (click to set)", "voices", ALL),
    "hold":           ("Header: HOLD", "on/off", ALL),
    "glide":          ("MODULATION: GLIDE", "ms", ALL),
    "legato":         ("MODULATION: LEGATO", "on/off", ALL),
    "seqLength":      ("SEQUENCER: LENGTH", "steps", ALL),
    "seqKey":         ("SEQUENCER: KEY", "choice", ALL),
    "seqScale":       ("SEQUENCER: SCALE", "choice", ALL),
    "naive":          ("SOURCE: NAIVE", "on/off", OSC_RND),
    "custom":         ("SOURCE: CUSTOM", "on/off", OSC),
    "harmonics":      ("SOURCE: HARMONICS (with CUSTOM)", "harmonics", OSC),
    "ringRatio":      ("SOURCE (RING): RATIO", "× the note's pitch", ALL),
    "ringHz":         ("SOURCE (RING): HZ", "Hz", ALL),
    "ringTrack":      ("SOURCE (RING): TRACK", "on/off", ALL),
    "ringMix":        ("SOURCE (RING): MIX", "%", ALL),
    "fmIndex":        ("SOURCE (RING): INDEX", "radians", OSC_RND),
    "characterType":  ("OUTPUT: CHARACTER menu", "choice", ALL),
    "characterMix":   ("OUTPUT: CHARACTER MIX", "%", ALL),
    "fbPitch":        ("FEEDBACK page: → PITCH", "%", OSC_RND),
    "fbFold":         ("FEEDBACK page: → FOLD", "%", OSC_RND),
    "fbDelay":        ("FEEDBACK page: → DELAY", "%", ALL),
    "fbTune":         ("FEEDBACK page: TUNE", "× the note's period", ALL),
    "chorusRate":     ("FX page: CHORUS RATE", "Hz", ALL),
    "chorusDepth":    ("FX page: CHORUS DEPTH", "%", ALL),
    "chorusMix":      ("FX page: CHORUS MIX", "%", ALL),
    "echoSync":       ("FX page: ECHO SYNC", "on/off", ALL),
    "echoDivision":   ("FX page: ECHO TIME, as a note length with SYNC on", "choice", ALL),
    "echoTime":       ("FX page: ECHO TIME", "ms", ALL),
    "echoFeedback":   ("FX page: ECHO FEEDBACK", "%", ALL),
    "echoTone":       ("FX page: ECHO TONE", "Hz", ALL),
    "echoPingPong":   ("FX page: ECHO PING-PONG", "on/off", ALL),
    "echoMix":        ("FX page: ECHO MIX", "%", ALL),
    "pitchEnvAmount": ("ENVELOPE (PITCH): AMOUNT", "semitones", ALL),
    "pitchEnvDecay":  ("ENVELOPE (PITCH): DECAY", "ms", ALL),
    "reverbSize":     ("FX page: REVERB SIZE", "%", ALL),
    "reverbDamping":  ("FX page: REVERB DAMPING", "%", ALL),
    "reverbMix":      ("FX page: REVERB MIX", "%", ALL),
    "ampVel":         ("ENVELOPE (AMP): VEL", "%", ALL),
    "fmVel":          ("SOURCE (RING): VEL, beside INDEX", "radians", OSC_RND),
    "foldVel":        ("SOURCE (SHAPE): VEL, beside DRIVE", "drive", OSC_RND),
    "pitchVel":       ("ENVELOPE (PITCH): VEL, beside AMOUNT", "semitones", ALL),
    "feedbackVel":    ("FEEDBACK page: VEL", "%", ALL),
    "atCutoff":       ("MODULATION (TOUCH): AT → CUTOFF", "octaves", ALL),
    "atAmp":          ("MODULATION (TOUCH): AT → AMP", "%", ALL),
    "atVibrato":      ("MODULATION (TOUCH): AT → VIBRATO", "cents", ALL),
    "chord":          ("SEQUENCER: CHORD menu", "choice", ALL),
    "grSizeSpread":   ("GRAIN page: SIZE SPREAD", "%", GRN),
    "grPanSpread":    ("GRAIN page: PAN SPREAD", "%", GRN),
    "grFreeze":       ("GRAIN page: FREEZE", "on/off", GRN),
    "grScanSync":     ("GRAIN page: SCAN SYNC", "on/off", GRN),
    "lfoFeedback":    ("FEEDBACK page: LFO FEEDBACK", "%", ALL),
    "chordSteps":     ("SEQUENCER: STEPS, beside CHORD", "on/off", ALL),
    "arp":            ("SEQUENCER: ARP menu", "choice", ALL),
    "arpOct":         ("SEQUENCER: ARP OCT menu", "octaves", ALL),
}

LINE = re.compile(r'^(\d+) (\w+) v\d+ "([^"]+)" (\w+) (.*?)(?: label "([^"]*)")?$')


def layout():
    rows = []
    for text in LAYOUT.read_text(encoding="utf-8").splitlines():
        if not text.strip():
            continue
        m = LINE.match(text)
        if not m:
            sys.exit(f"build_parameter_reference: cannot read layout line: {text}")
        index, pid, name, kind, rest, label = m.groups()
        rows.append(dict(index=int(index), id=pid, name=name, kind=kind, rest=rest, label=label or ""))
    return rows


def pedalboard_name(name, label):
    text = f"{name} {label}".strip().lower()
    return re.sub(r"[^a-z0-9]+", "_", text).strip("_")


def number(text):
    value = float(text)
    return str(int(value)) if value == int(value) else f"{value:g}"


def range_and_default(row):
    kind, rest = row["kind"], row["rest"]
    if kind == "bool":
        return "off / on", re.search(r"default (\w+)", rest).group(1)
    if kind == "choice":
        choices = re.match(r"\[(.*)\] default (.*)$", rest)
        items = [c.strip() for c in choices.group(1).split(",")]
        return ", ".join(items), choices.group(2).strip()
    m = re.match(r"(-?[\d.]+) to (-?[\d.]+) step [\d.]+ skew [\d.]+ default (-?[\d.]+)", rest)
    if not m:
        sys.exit(f"build_parameter_reference: cannot read the range of {row['id']}: {rest}")
    low, high, default = (number(v) for v in m.groups())
    return f"{low} to {high}".replace("-", "−"), default.replace("-", "−")


def table():
    rows = layout()
    missing = [r["id"] for r in rows if r["id"] not in DETAILS]
    if missing:
        sys.exit("build_parameter_reference: no DETAILS entry for " + ", ".join(missing)
                 + " (add how the window labels it, its unit and its sources)")
    stale = sorted(set(DETAILS) - {r["id"] for r in rows})
    if stale:
        sys.exit("build_parameter_reference: DETAILS names parameters the layout does not have: " + ", ".join(stale))
    out = [START, "",
           "| # | In the window | Host name | ID | pedalboard | Range | Default | Unit | Sources |",
           "|---|---|---|---|---|---|---|---|---|"]
    for r in rows:
        where, unit, sources = DETAILS[r["id"]]
        span, default = range_and_default(r)
        out.append(f"| {r['index']} | {where} | {r['name']} | `{r['id']}` | `{pedalboard_name(r['name'], r['label'])}` "
                   f"| {span} | {default} | {unit} | {sources} |")
    out += ["", END]
    return "\n".join(out)


def main():
    manual = MANUAL.read_text(encoding="utf-8")
    if START not in manual or END not in manual:
        sys.exit("build_parameter_reference: the manual has no parameter-reference markers")
    before, rest = manual.split(START, 1)
    _, after = rest.split(END, 1)
    updated = before + table() + after
    if "--check" in sys.argv[1:]:
        if updated != manual:
            sys.exit("build_parameter_reference: the manual's parameter reference is out of date; "
                     "run python docs/build_parameter_reference.py")
        print(f"parameter reference matches {LAYOUT.relative_to(ROOT)}")
        return
    MANUAL.write_text(updated, encoding="utf-8")
    print("parameter reference written")


if __name__ == "__main__":
    main()
