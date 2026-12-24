#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""Factory preset coverage: which controls and choices no factory preset demonstrates.

The purpose of the factory bank is that every feature has a sound to hear. This script reads
tests/parameter-layout.txt (every parameter, its default and its choices) and
src/state/FactoryPresets.h (the bank, written as data) and reports:

  - each parameter that no preset moves from its default while the control is audible;
  - each value of each choice list that no preset plays while the control is audible
    (a default value counts when a preset leaves it there and the control is audible; for the
    choices in ANY_VALUE, such as KEY, one value other than the default is enough);
  - each pattern feature (rest, tie, slide, step chance) and preset field (CHOP depths,
    CUSTOM harmonics with phases) that no preset uses.

"Audible" follows the rules in ACTIVE below: an LFO shape counts only in a preset where an LFO
depth is non-zero, an echo division only where the echo is mixed in and synced, and so on, so
a preset that sets a control without hearing it does not count as a demonstration.

Performance controls that need a player's input to be heard (pitch bend range, the mod wheel's
vibrato) are listed in PERFORMANCE and not reported.

Usage: python tests/preset_coverage.py [--strict]
  --strict  exit 1 when anything is uncovered (for the release checklist or CI).
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LAYOUT = ROOT / "tests" / "parameter-layout.txt"
PRESETS = ROOT / "src" / "state" / "FactoryPresets.h"

# Heard only with a player's input, which a preset cannot store.
PERFORMANCE = {"bendRange", "vibrato"}

# Choices whose values all teach the same thing (KEY only moves the scale): one value other
# than the default is enough.
ANY_VALUE = {"seqKey"}

def _running(p):
    """The pattern runs: RUN, or ARP (v1.18.3), which plays it from the held keys."""
    return bool(p["seqOn"]) or p["arp"] != 0


LFO_DEPTHS = ("lfoPitch", "lfoCutoff", "lfoAmp", "lfoFeedback")
FEEDBACK_ROUTES = ("fbPitch", "fbFold", "fbDelay")


def _nz(p, k):
    return p[k] != 0


# When each control is heard; a parameter not listed is always heard.
ACTIVE = {
    "waveform": lambda p: p["source"] == 0 and not p["custom"],
    "naive": lambda p: p["source"] in (0, 3),
    "custom": lambda p: p["source"] == 0,
    "harmonics": lambda p: p["source"] == 0 and p["custom"],
    **{k: (lambda p: p["source"] == 1) for k in
       ("smpRoot", "smpStart", "smpLoop", "smpLoopStart", "smpLoopEnd", "smpXfade")},
    **{k: (lambda p: p["source"] == 2) for k in
       ("grPos", "grScan", "grSize", "grDensity", "grSpray", "grJitter",
        "grSizeSpread", "grPanSpread", "grFreeze", "grScanSync")},
    "chopOvertone": lambda p: p["source"] in (0, 3),
    "chopComb": lambda p: p["source"] in (0, 3) and _nz(p, "chopOvertone"),
    "foldDrive": lambda p: _nz(p, "foldMix"),
    "foldVel": lambda p: _nz(p, "foldMix"),
    **{k: (lambda p: bool(p["filterEnabled"])) for k in
       ("filterMode", "filterRes", "filterDrive", "filterEnvAmt", "filterVel")},
    **{k: (lambda p: bool(p["filterEnabled"]) and _nz(p, "filterEnvAmt")) for k in
       ("filterAttack", "filterDecay", "filterSustain", "filterRelease")},
    "lfoShape": lambda p: any(_nz(p, d) for d in LFO_DEPTHS),
    "lfoRate": lambda p: any(_nz(p, d) for d in LFO_DEPTHS) and not p["lfoSync"],
    "lfoSync": lambda p: any(_nz(p, d) for d in LFO_DEPTHS),
    "lfoDivision": lambda p: any(_nz(p, d) for d in LFO_DEPTHS) and p["lfoSync"],
    "lfoFeedback": lambda p: any(_nz(p, r) for r in FEEDBACK_ROUTES),
    **{k: (lambda p: _running(p)) for k in ("seqSync", "seqRate", "seqSwing", "seqGate", "seqLength")},
    "seqMode": lambda p: bool(p["seqOn"]) and p["arp"] == 0,   # no effect with ARP on
    "arpOct": lambda p: p["arp"] != 0,
    "seqScale": lambda p: _running(p) or p["chord"] == 1,   # CHORD Diatonic follows KEY and SCALE
    "seqTempo": lambda p: _running(p) and not p["seqSync"],
    "seqKey": lambda p: (_running(p) or p["chord"] == 1) and p["seqScale"] != 0,
    "ringRatio": lambda p: p["ringTrack"] and (_nz(p, "ringMix") or _nz(p, "fmIndex")),
    "ringHz": lambda p: not p["ringTrack"] and (_nz(p, "ringMix") or _nz(p, "fmIndex")),
    "ringTrack": lambda p: _nz(p, "ringMix") or _nz(p, "fmIndex"),
    "fmIndex": lambda p: p["source"] in (0, 3),
    "fmVel": lambda p: p["source"] in (0, 3),
    "characterType": lambda p: _nz(p, "characterMix"),
    "fbTune": lambda p: _nz(p, "fbDelay"),
    "feedbackVel": lambda p: any(_nz(p, r) for r in FEEDBACK_ROUTES),
    "chorusRate": lambda p: _nz(p, "chorusMix"),
    "chorusDepth": lambda p: _nz(p, "chorusMix"),
    **{k: (lambda p: _nz(p, "echoMix")) for k in
       ("echoSync", "echoFeedback", "echoTone", "echoPingPong")},
    "echoDivision": lambda p: _nz(p, "echoMix") and p["echoSync"],
    "echoTime": lambda p: _nz(p, "echoMix") and not p["echoSync"],
    "pitchEnvDecay": lambda p: _nz(p, "pitchEnvAmount") or _nz(p, "pitchVel"),
    "reverbSize": lambda p: _nz(p, "reverbMix"),
    "reverbDamping": lambda p: _nz(p, "reverbMix"),
}


def read_layout():
    """{id: (kind, default, choices)}; bools and choices as numbers, as the presets write them."""
    params = {}
    for line in LAYOUT.read_text(encoding="utf-8").splitlines():
        m = re.match(r'\d+ (\w+) v\d+ "[^"]*" (\w+)(.*)$', line)
        if not m:
            continue
        pid, kind, rest = m.groups()
        choices = []
        if kind == "choice":
            choices = [c.strip() for c in re.search(r"\[(.*?)\]", rest).group(1).split(",")]
            default = float(choices.index(re.search(r"default (.+)$", rest).group(1).strip()))
        elif kind == "bool":
            default = 1.0 if re.search(r"default (\w+)", rest).group(1) == "on" else 0.0
        else:
            default = float(re.search(r"default (\S+)", rest).group(1))
        params[pid] = (kind, default, choices)
    return params


def _string_field(body, start):
    """The C string literal(s) starting at body[start] (adjacent literals joined), or None for nullptr."""
    body = body[start:].lstrip()
    if body.startswith("nullptr"):
        return None
    parts = re.match(r'((?:"(?:[^"\\]|\\.)*"\s*)+)', body)
    return "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', parts.group(1))) if parts else None


def read_presets():
    """[(name, {id: value}, [extra string fields])] in bank order."""
    text = PRESETS.read_text(encoding="utf-8")
    text = re.sub(r"//[^\n]*", "", text)
    starts = list(re.finditer(r'\{\s*"([^"]+)",\s*"([^"]+)",\s*"', text))
    presets = []
    for i, m in enumerate(starts):
        end = starts[i + 1].start() if i + 1 < len(starts) else text.find("return presets")
        body = text[m.start():end]
        values = {k: float(v.rstrip("f")) for k, v in
                  re.findall(r'\{\s*"(\w+)",\s*(-?[\d.]+f?)\s*\}', body)}
        close = body.rfind("} }")   # end of the values list
        extras = []
        rest = body[close + 3:] if close >= 0 else ""
        for lit in re.finditer(r'"((?:[^"\\]|\\.)*)"(?:\s*"((?:[^"\\]|\\.)*)")*', rest):
            extras.append(_string_field(rest, lit.start()))
        presets.append((m.group(1), values, [e for e in extras if e]))
    return presets


def pattern_features(extras):
    feats = set()
    for s in extras:
        steps = s.split()
        if len(steps) == 16 and all(re.match(r"-?[A-G]#?-?\d", st) for st in steps):
            for st in steps:
                if st.startswith("-"):
                    feats.add("pattern: a step that is off (-)")
                if st.endswith("~"):
                    feats.add("pattern: tie (~)")
                if st.endswith("/"):
                    feats.add("pattern: slide (/)")
                if "?" in st:
                    feats.add("pattern: step chance (?)")
        elif re.match(r"^\d+:", s) and "@" in s:
            feats.add("CUSTOM harmonics with phases (@)")
        elif re.match(r"^(\d+\s+){15}\d+$", s) and any(int(x) not in (0, 15) for x in s.split()):
            feats.add("CHOP depths between 0 and 15")
    return feats


ALL_FEATURES = ["pattern: a step that is off (-)", "pattern: tie (~)", "pattern: slide (/)",
                "pattern: step chance (?)", "CUSTOM harmonics with phases (@)",
                "CHOP depths between 0 and 15"]


def main(argv):
    params = read_layout()
    presets = read_presets()
    defaults = {k: v[1] for k, v in params.items()}
    moved = {k: [] for k in params}
    choice_hits = {k: {i: [] for i in range(len(v[2]))} for k, v in params.items() if v[0] == "choice"}
    features = {f: [] for f in ALL_FEATURES}

    for name, values, extras in presets:
        unknown = set(values) - set(params)
        if unknown:
            print(f"{name}: unknown parameter(s) {sorted(unknown)}")
            return 2
        p = {**defaults, **values}
        for pid, (kind, default, choices) in params.items():
            heard = ACTIVE.get(pid, lambda _: True)(p)
            if not heard:
                continue
            if kind == "choice":
                choice_hits[pid][int(round(p[pid]))].append(name)
            if pid in values and values[pid] != default:
                moved[pid].append(name)
        for f in pattern_features(extras):
            features[f].append(name)

    gaps = []
    for pid, (kind, default, choices) in params.items():
        if pid in PERFORMANCE:
            continue
        if kind == "choice" and pid in ANY_VALUE:
            if not any(who for i, who in choice_hits[pid].items() if i != int(default)):
                gaps.append(f"{pid} (no value other than {choices[int(default)]})")
        elif kind == "choice":
            for i, who in choice_hits[pid].items():
                if not who:
                    gaps.append(f"{pid} = {choices[i]}")
        elif not moved[pid]:
            gaps.append(f"{pid} (never moved from {default:g} where it is heard)")
    gaps += [f for f, who in features.items() if not who]

    print(f"{len(presets)} factory presets, {len(params)} parameters "
          f"({len(PERFORMANCE)} performance controls not checked)")
    if gaps:
        print(f"{len(gaps)} uncovered:")
        for g in gaps:
            print("  - " + g)
    else:
        print("Every control and every choice is demonstrated by at least one preset.")
    return 1 if gaps and "--strict" in argv else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
