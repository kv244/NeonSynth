#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""The documents against the code (v1.18.2): what a reviewer's audit of v1.18.0 found by hand.

The user manual, the companion book, README.md and docs/DEVELOPMENT.md describe the code; this
script reads the facts from the code and looks for current-state text that disagrees. It runs in
the Integrity workflow on every pull request and in release.yml before anything is built, so a
release cannot ship with the kind of stale text the audit found.

What it checks (each fact is read from the source, never typed in here):
  1. Counts. "N presets" / "N parameters" (and "programs 0 to N-1", "indices 0 to N-1") must match
     PresetManager::numFactoryPresets and tests/parameter-layout.txt.
  2. Effect order. A line that chains the output stages with arrows (→, ->, -->) must name them in
     the order NeonSynthProcessor runs them: CHARACTER, chorus, echo, reverb, GAIN, clipper.
  3. Mix laws. An effect whose code adds its wet signal to the full dry one (dry + MIX x wet)
     must not be called a crossfade, and an effect that crossfades must not be called additive.
  4. Pages and effects. README's Highlights must name every page tab of the editor and every
     effect the processor runs; so must the manual.
  5. Versions. README's newest "Recent releases" row matches CMakeLists.txt, and running text
     says "NeonSynth", never "NeonSynth v1.17 implements ..." (Julian, 17 Dec 2026: version-
     neutral text needs no edit at a release; history says "in v1.7.1"). The version lines
     (manual "Version:"/"Applies to:", the book's "Target instrument:"), headings, table rows
     and book edition notes are left alone.

What counts as history, and is skipped: a section whose heading starts with an older version (the
manual's "What's new" entries), a book edition note, and a sentence that names an older version
and not the current minor ("until v1.15.0 ..."). A line can opt out with <!-- history -->.

What it cannot check: whether prose describes behaviour correctly beyond these patterns (ranges
and defaults are checked by build_manual.py / build_parameter_reference.py --check, code names by
integrity.py); equations; pictures; and a count written in words ("sixteen") or a phrase it does
not know. It is a net for the recurring kinds of staleness, not a proof-reader.

Usage: python tests/doc_consistency.py [--list]   (exit 1 on any problem)
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANUAL = ROOT / "docs" / "NeonSynth-User-Manual.md"
BOOK = ROOT / "docs" / "theory" / "DSP-Behind-NeonSynth.md"
README = ROOT / "README.md"
DEVELOPMENT = ROOT / "docs" / "DEVELOPMENT.md"
DOCUMENTS = [README, MANUAL, BOOK, DEVELOPMENT]

problems = []
listing = "--list" in sys.argv


def problem(check, path, line_no, text):
    problems.append(f"[{check}] {path.relative_to(ROOT)}:{line_no}: {text}")


def note(text):
    if listing:
        print("  " + text)


def read(path):
    return path.read_text(encoding="utf-8")


def version_tuple(text):
    return tuple(int(x) for x in text.split("."))


# ------------------------------------------------------------------------------- facts from code
def code_facts():
    cmake = read(ROOT / "CMakeLists.txt")
    version = re.search(r"project\(NeonSynth VERSION\s+(\d+\.\d+\.\d+)", cmake).group(1)

    presets = int(re.search(r"numFactoryPresets\s*=\s*(\d+)", read(ROOT / "src/state/PresetManager.h")).group(1))
    layout = [ln for ln in read(ROOT / "tests/parameter-layout.txt").splitlines() if re.match(r"^\d+ ", ln)]
    parameters = len(layout)

    processor = read(ROOT / "src/plugin/NeonSynthProcessor.cpp")
    lam = re.search(r"const auto runEffects = .*?\n    \};", processor, flags=re.S).group(0)
    effects = re.findall(r"(\w+)\.process \(left, right, n\)", lam)      # chorus, echo, reverb
    # The order of the stages after the voices, as processBlock and renderOutputStage run them.
    block = processor[processor.index("synth.renderNextBlock"):]
    order_marks = [("character", "character.process"), ("tremolo", "modulation.applyAmplitude"),
                   ("effects", "updateEffects (")]
    positions = [(block.index(mark), name) for name, mark in order_marks]
    stages = [name for _, name in sorted(positions)]
    stages = [s for st in stages for s in (effects if st == "effects" else [st])] + ["gain", "clip"]

    # The mix law of each effect: "in + mix * wet" adds; "dry + mix * (wet - dry)" or
    # "(1 - mix) * dry" crossfades.
    laws = {}
    for name, header in (("chorus", "Chorus.h"), ("echo", "Echo.h"), ("reverb", "Reverb.h")):
        src = read(ROOT / "src/dsp" / header)
        body = src[src.index("void process"):]
        if re.search(r"\(\s*1(\.0f?)?\s*-\s*mix\w*\s*\)\s*\*|\+\s*mix\w*\s*\*\s*\(\s*\w+\s*-\s*\w+\s*\)", body):
            laws[name] = "crossfade"
        elif re.search(r"=\s*in\w*\s*\+\s*mix\w*\s*\*", body):
            laws[name] = "additive"

    editor = read(ROOT / "src/gui/NeonSynthEditor.h")
    pagebar = re.search(r"PageBar pageBar \{(.*?)\};", editor, flags=re.S).group(1)
    pages = re.findall(r'\{\s*"([A-Z]+)"', pagebar)

    return {"version": version, "presets": presets, "parameters": parameters, "effects": effects,
            "stages": stages, "laws": laws, "pages": pages}


# ------------------------------------------------------------------------------- history filter
VERSION_RE = re.compile(r"\bv(\d+\.\d+(?:\.\d+)?)\b")


def current_sentences(path, version):
    """Yields (line number, sentence) for the sentences that describe the current release."""
    minor = version_tuple(version)[:2]
    heading_old = False
    for no, line in enumerate(read(path).splitlines(), 1):
        if re.match(r"^#{1,6} ", line):
            # A release's own entry ("### v1.15.1 ...", the manual's What's new) is history; a
            # heading that only says when a feature came ("### 2.6 NAIVE (v1.12.0)") is not.
            m = re.match(r"^#{1,6} v(\d+\.\d+(?:\.\d+)?)\b", line)
            heading_old = bool(m) and version_tuple(m.group(1))[:2] < minor
            continue
        if heading_old or "<!-- history -->" in line or EDITION_NOTE.match(line):
            continue
        for sentence in re.split(r"(?<=[.!?])\s+(?=[A-Z(*])", line):
            versions = [version_tuple(v) for v in VERSION_RE.findall(sentence)]
            if versions and not any(v[:2] >= minor for v in versions):
                continue
            yield no, sentence


EDITION_NOTE = re.compile(r"^The (\w+|v\d+\.\d+\.\d+) edition (follows|merges|adds)\b")   # "The v1.18.2 edition" from v1.18.2


# ------------------------------------------------------------------------------- 1. counts
def check_counts(facts):
    expect = {"presets": facts["presets"], "parameters": facts["parameters"]}
    count_re = re.compile(r"\b(\d{2,3})\b((?:\s+[A-Za-z-]+){0,2}?)\s+(presets|parameters)\b")
    range_re = re.compile(r"\b(programs|indices)\s+0\s*(?:to|-|–|\.\.)\s*(\d{2,3})\b")
    for path in DOCUMENTS:
        for no, line in current_sentences(path, facts["version"]):
            for m in count_re.finditer(line):
                words = m.group(2).lower()
                if any(w in words for w in ("new", "more", "other", "of the", "earlier", "first", "teaching")):
                    continue        # "five new presets", "two of the presets": not the total
                kind = m.group(3)
                n = int(m.group(1))
                if n != expect[kind] and n > 20:
                    problem("count", path, no, f"says {n} {kind}; the code has {expect[kind]}")
            for m in range_re.finditer(line):
                kind = "presets" if m.group(1) == "programs" else "parameters"
                if int(m.group(2)) != expect[kind] - 1:
                    problem("count", path, no, f"says {m.group(1)} 0 to {m.group(2)}; the code has 0 to {expect[kind] - 1}")
    note(f"counts: {facts['presets']} presets, {facts['parameters']} parameters")


# ------------------------------------------------------------------------------- 2. effect order
STAGE_WORDS = {"character": r"\bCHARACTER\b", "chorus": r"\b[Cc]horus\b|\bCHORUS\b",
               "echo": r"\b[Ee]cho\b|\bECHO\b", "reverb": r"\b[Rr]everb\b|\bREVERB\b",
               "gain": r"\bGAIN\b|\boutput gain\b", "clip": r"\b(soft )?clipper\b"}


def check_order(facts):
    rank = {s: i for i, s in enumerate(facts["stages"])}
    for path in DOCUMENTS:
        for no, line in current_sentences(path, facts["version"]):
            for chain in re.split(r"[;:]\s", line):
                if not re.search(r"→|-->|->", chain):
                    continue
                found = []
                for stage, pattern in STAGE_WORDS.items():
                    m = re.search(pattern, chain)
                    if m:
                        found.append((m.start(), stage))
                found.sort()
                names = [s for _, s in found]
                if len(names) >= 2 and [rank[s] for s in names] != sorted(rank[s] for s in names):
                    problem("order", path, no, f"chains {' -> '.join(names)}; the code runs {' -> '.join(facts['stages'])}")
    note(f"output stages: {' -> '.join(facts['stages'])}")


# ------------------------------------------------------------------------------- 3. mix laws
def check_mix_laws(facts):
    names = {"chorus": r"chorus|CHORUS", "echo": r"echo|ECHO", "reverb": r"reverb|REVERB|room"}
    for path in DOCUMENTS:
        for no, line in current_sentences(path, facts["version"]):
            for sentence in (line,):
                if "MIX" not in sentence and "mix" not in sentence:
                    continue
                named = [e for e, p in names.items() if re.search(rf"\b({p})\b", sentence)]
                says_cross = re.search(r"\bcross-?fades?\b", sentence, flags=re.I)
                negated = re.search(r"\b(not|never|no|unlike|rather than|instead of)\b[^.]{0,40}cross-?fade", sentence, flags=re.I)
                for effect in named:
                    law = facts["laws"].get(effect)
                    others_cross = [e for e in named if e != effect and facts["laws"].get(e) == "crossfade"]
                    owned = others_cross and re.search(rf"\b({'|'.join(others_cross)})('s)? cross-?fade", sentence, flags=re.I) \
                        and not re.search(r"as the \w+'s is|like the \w+'s", sentence)
                    if law == "additive" and says_cross and not negated and not owned:
                        problem("mix", path, no, f"calls the {effect}'s MIX a crossfade; the code adds the wet signal to the full dry one")
                    if law == "additive" and len(named) == 1 and re.search(r"\b(room|wet( signal)?|echo(es)?) alone\b", sentence):
                        problem("mix", path, no, f"says MIX reaches the {effect} alone; the code keeps the full dry sound under it")
                    if law == "crossfade" and len(named) == 1 and re.search(r"dry \+ MIX ?[×x*] ?(wet|room|copy)\b", sentence):
                        problem("mix", path, no, f"writes the {effect}'s MIX as dry + MIX x wet; the code crossfades")
    note("mix laws: " + ", ".join(f"{k} {v}" for k, v in facts["laws"].items()))


# ------------------------------------------------------------------------------- 4. pages, effects
def check_features(facts):
    text = read(README)
    highlights = text[text.index("## Highlights"):text.index("\n## ", text.index("## Highlights") + 3)]
    manual = read(MANUAL)
    for page in facts["pages"]:
        if not re.search(rf"\b{page}\b", highlights):
            problem("features", README, 0, f"Highlights do not name the {page} page")
        if f"**[{page}]**" not in manual and f"[{page}]" not in manual:
            problem("features", MANUAL, 0, f"the manual does not name the [{page}] tab")
    for effect in facts["effects"]:
        if not re.search(rf"\b{effect}\b", highlights, flags=re.I):
            problem("features", README, 0, f"Highlights do not name the {effect}")
        if not re.search(rf"^#+ .*\b{effect}\b", manual, flags=re.M | re.I):
            problem("features", MANUAL, 0, f"no manual heading names the {effect}")
    note(f"pages: {', '.join(facts['pages'])}; effects: {', '.join(facts['effects'])}")


# ------------------------------------------------------------------------------- 5. versions
# Julian (17 Dec 2026): the text says "NeonSynth", not "NeonSynth v1.17 implements ...", so a
# release does not have to touch it. Only these lines carry the version on purpose.
VERSION_LINES = re.compile(r"\*\*Version:\*\*|\*\*Applies to:\*\*|Target instrument:|^\|")


def check_versions(facts):
    version = facts["version"]
    text = read(README)
    m = re.search(r"^## Recent releases.*?^\|\s*\[v(\d+\.\d+\.\d+)\]", text, flags=re.M | re.S)
    if not m or m.group(1) != version:
        problem("version", README, 0, f"newest Recent releases row is {m.group(1) if m else 'missing'}; CMakeLists.txt says {version}")
    for path in DOCUMENTS:
        for no, line in enumerate(read(path).splitlines(), 1):
            if VERSION_LINES.search(line) or EDITION_NOTE.match(line) or line.startswith("#"):
                continue
            for v in re.findall(r"NeonSynth v(\d+\.\d+(?:\.\d+)?)\b", line):
                if v:
                    problem("version", path, no, f"says \"NeonSynth v{v}\" in running text; write \"NeonSynth\", or for history just \"v{v}\"")
    note(f"version {version}")


def main():
    facts = code_facts()
    check_counts(facts)
    check_order(facts)
    check_mix_laws(facts)
    check_features(facts)
    check_versions(facts)
    for p in problems:
        print(p)
    print(f"doc consistency: {'all passed' if not problems else f'{len(problems)} problem(s)'}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
