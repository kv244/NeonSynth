# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Consistency checks the compilers cannot make (the integrity job, since v1.11.0).

    python tests/integrity.py            # every check; exits 1 if any finds a problem
    python tests/integrity.py --list     # also print what each check looked at
    python tests/integrity.py --cppcheck # cppcheck instead (see run_cppcheck)

1. Version: the same x.y.z in CMakeLists.txt (project and plugin), installer.nsi, the manual's
   "Applies to" line, the newest entry of its "What's new in this version" section (v1.11.1),
   the cover (docs/images/cover.json, written by docs/figures/cover.py), the newest
   CHANGELOG row and the release the README's sound diagram was last checked against
   ("Checked against the vX.Y.Z source" in docs/figures/dsp_architecture.py, v1.18.3).
2. Parameters: every parameter in tests/parameter-layout.txt is named in the user manual, by
   the label it has in the window (v1.17.1: the help page is gone). PARAMETER_TERMS
   below says which words count for each; a new parameter needs a line there. The manual's
   parameter reference (Technical reference, written by docs/build_parameter_reference.py)
   has exactly one row for each, in layout order (manual for v1.16.5).
3. Links: every local path the manual, README, DEVELOPMENT.md and the companion books
   (docs/theory/*.md) link to exists, and so does every repository path they quote in
   backticks (`src/dsp/Oscillator.h`). Links into this repository on GitHub are checked too
   when they point at master, main or the version being released (they will be these files).
4. Constants: each tuning constant that more than one place depends on is defined once.
   CONSTANTS lists them; add one whenever a review finds a duplicate.
5. Presets (v1.13.0): the manual's factory bank table (the table under "The factory bank") lists exactly the presets of
   src/state/FactoryPresets.h, in order, with the same program numbers, names and categories,
   and PresetManager::numFactoryPresets is their count.
6. Symbols (v1.13.0): every code name the manual, README, DEVELOPMENT.md and the companion books
   quote in backticks (`Chop::apply`, `prepareLegatoStep`, `filterEnvOctaves`) still exists in
   the code: each part of a qualified name, and every camelCase, PascalCase-with-capitals or
   snake_case word, must appear in src/, tests/, the Python tools or CMakeLists.txt. juce:: and
   std:: names are left to their libraries. The generated parameter reference is left out: its
   pedalboard names are spelt by pedalboard, not by the code, and check 2 covers its IDs. A rename that leaves the documents behind fails here.
7. File sizes (v1.14.0, Julian: files had grown past 100 KB again; the roadmap's limit of 50 KB
   since v1.17.1, set 6 Dec 2026): no C++ or Python file under src/ or tests/ (and CMakeLists.txt)
   may exceed SIZE_LIMIT; past SIZE_WARNING it is reported as a warning (printed, does not fail),
   flagged for review at the next release. Exempt (SIZE_EXEMPT): the per-sample DSP headers in
   src/dsp/, which stay header-only, and data tables such as FactoryPresets.h. The manual, the
   books and other documents under docs/ are not checked: they stay single files (Julian,
   29 Nov 2026). tests/screenshots and other binary files are not code and are not checked.

With --cppcheck it runs cppcheck --enable=unusedFunction,style over src/ and tests/ instead
(cppcheck 2.13 or newer on the PATH) and fails on what is left after the filters in
run_cppcheck(): JUCE is not given to cppcheck, so it cannot see that JUCE calls the virtual
functions NeonSynth overrides.

Python 3.9+, standard library only.
"""

import argparse
import json
import fnmatch
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANUAL = ROOT / "docs" / "NeonSynth-User-Manual.md"
LAYOUT = ROOT / "tests" / "parameter-layout.txt"
# The manual's parameter reference, between these markers (docs/build_parameter_reference.py).
REFERENCE_BLOCK = re.compile(r"<!-- parameter-reference:start.*?-->(.*?)<!-- parameter-reference:end -->", re.S)
REPO_URL = "https://github.com/kv244/NeonSynth/"

# ---------------------------------------------------------------------------------------------
# 2. How each parameter is named in the window, and so in the manual.
# Each entry is a list of regular expressions; any one found counts. An all-capitals word is a
# control's label and must match exactly; (?i) makes a phrase case-insensitive.
PARAMETER_TERMS = {
    "waveform":      [r"\bWaveform\b", r"\bWAVEFORM\b"],
    "cutoff":        [r"\bCUTOFF\b"],
    "filterEnabled": [r"\bON\b"],
    "attack":        [r"(?i)\battack\b"],
    "decay":         [r"(?i)\bdecay\b"],
    "sustain":       [r"(?i)\bsustain\b"],
    "release":       [r"(?i)\brelease\b"],
    "gain":          [r"\bGAIN\b"],
    "width":         [r"\bWIDTH\b"],
    "seqOn":         [r"\bRUN\b"],
    "seqSync":       [r"\bSYNC\b"],
    "seqTempo":      [r"\bTEMPO\b"],
    "seqRate":       [r"\bRate\b", r"\bRATE\b"],
    "seqSwing":      [r"\bSWING\b"],
    "seqGate":       [r"\bGATE\b"],
    "seqMode":       [r"\bTranspose\b"],
    "source":        [r"\bSOURCE\b"],
    "smpRoot":       [r"\bROOT\b"],
    "smpStart":      [r"(?i)\bstart\b"],
    "smpLoop":       [r"\bOne-shot\b"],
    "smpLoopStart":  [r"(?i)\bloop\b"],
    "smpLoopEnd":    [r"(?i)\bloop\b"],
    "smpXfade":      [r"\bXFADE\b"],
    "grPos":         [r"\bPOS\b"],
    "grScan":        [r"\bSCAN\b"],
    "grSize":        [r"\bSIZE\b"],
    "grDensity":     [r"\bDENS\b"],
    "grSpray":       [r"\bSPRAY\b"],
    "grJitter":      [r"\bJITTER\b"],
    "chopOvertone":  [r"\bOVERTONE\b"],
    "chopComb":      [r"\bCOMB\b"],
    "noiseLevel":    [r"\bNOISE\b"],
    "foldDrive":     [r"\bDRIVE\b"],
    "foldMix":       [r"\bFOLD\b"],
    "filterMode":    [r"(?i)\bhigh-pass\b"],
    "filterRes":     [r"\bRES\b"],
    "filterDrive":   [r"\bDRIVE\b"],
    "filterEnvAmt":  [r"\bENV\b"],
    "filterAttack":  [r"(?i)\bfilter envelope\b", r"\bFILTER the cutoff"],
    "filterDecay":   [r"(?i)\bfilter envelope\b", r"\bFILTER the cutoff"],
    "filterSustain": [r"(?i)\bfilter envelope\b", r"\bFILTER the cutoff"],
    "filterRelease": [r"(?i)\bfilter envelope\b", r"\bFILTER the cutoff"],
    "filterVel":     [r"\bVEL\b"],
    "lfoShape":      [r"\bLFO\b"],
    "lfoRate":       [r"\bRATE\b"],
    "lfoSync":       [r"\bSYNC\b"],
    "lfoDivision":   [r"(?i)\bnote length\b"],
    "lfoPitch":      [r"\bPITCH\b"],
    "lfoCutoff":     [r"\bCUTOFF\b"],
    "lfoAmp":        [r"\bAMP\b"],
    "bendRange":     [r"\bBEND\b"],
    "vibrato":       [r"\bVIBRATO\b"],
    "voiceCount":    [r"\bVOICES\b"],
    # v1.11.0
    "hold":          [r"\bHOLD\b"],
    "glide":         [r"\bGLIDE\b"],
    "legato":        [r"\bLEGATO\b"],
    "naive":         [r"\bNAIVE\b"],        # v1.12.0 "Fourier"
    "custom":        [r"\bCUSTOM\b"],
    "harmonics":     [r"\bHARMONICS\b"],
    "seqLength":     [r"\bLENGTH\b"],
    "seqKey":        [r"\bKEY\b"],
    "seqScale":      [r"\bSCALE\b"],
    "ringRatio":     [r"\bRATIO\b"],          # v1.13.0, the SOURCE panel's RING tab
    "ringHz":        [r"\bHZ\b"],
    "ringTrack":     [r"\bTRACK\b"],
    "ringMix":       [r"\bMIX\b"],
    "fmIndex":       [r"\bINDEX\b"],
    "characterType": [r"\bCHARACTER\b"],   # v1.13.0
    "characterMix":  [r"\bCHARACTER\b.*\bMIX\b"],
    "fbPitch":       [r"\bPITCH\b"],         # v1.14.0, the FEEDBACK page
    "fbFold":        [r"\bFOLD\b"],
    "fbDelay":       [r"\bDELAY\b"],
    "fbTune":        [r"\bTUNE\b"],
    "chorusRate":    [r"\bCHORUS\b.*\bRATE\b"],   # v1.15.0, the FX page
    "chorusDepth":   [r"\bCHORUS\b.*\bDEPTH\b"],
    "chorusMix":     [r"\bCHORUS\b.*\bMIX\b"],
    "echoSync":      [r"\bECHO\b.*\bSYNC\b"],
    "echoDivision":  [r"\bECHO\b.*\b(?:DIVISION|TIME)\b"],
    "echoTime":      [r"\bECHO\b.*\bTIME\b"],
    "echoFeedback":  [r"\bECHO\b.*\bFEEDBACK\b"],
    "echoTone":      [r"\bECHO\b.*\bTONE\b"],
    "echoPingPong":  [r"\bPING-PONG\b"],
    "echoMix":       [r"\bECHO\b.*\bMIX\b"],
    "pitchEnvAmount":[r"\bPITCH\b.*\bAMOUNT\b"],   # v1.15.0, the ENVELOPE panel's PITCH tab
    "pitchEnvDecay": [r"\bPITCH\b.*\bDECAY\b"],
    # v1.15.1, the FX page's REVERB box
    "reverbSize":    [r"\bREVERB\b.*\bSIZE\b"],
    "reverbDamping": [r"\bREVERB\b.*\bDAMPING\b"],
    "reverbMix":     [r"\bREVERB\b.*\bMIX\b"],
    # v1.16.1 "Velocity": each VEL knob beside its destination
    "ampVel":        [r"\bVEL\b.*\bAMP\b"],
    "fmVel":         [r"\bVEL\b.*\bINDEX\b"],
    "foldVel":       [r"\bVEL\b.*\bDRIVE\b"],
    "pitchVel":      [r"\bVEL\b.*\bAMOUNT\b"],
    "feedbackVel":   [r"\bVEL\b.*\bFEEDBACK\b"],
    # v1.16.2: the MODULATION panel's TOUCH tab and the SEQUENCER panel's CHORD box
    "atCutoff":      [r"\bAT\b.*\bCUTOFF\b"],
    "atAmp":         [r"\bAT\b.*\bAMP\b"],
    "atVibrato":     [r"\bAT\b.*\bVIBRATO\b"],
    "chord":         [r"\bCHORD\b"],
    # v1.16.5 "Movement": the GRAIN page and the FEEDBACK page's LFO knob
    "grSizeSpread":  [r"\bSIZE SPREAD\b"],
    "grPanSpread":   [r"\bPAN SPREAD\b"],
    "grFreeze":      [r"\bFREEZE\b"],
    "grScanSync":    [r"\bSCAN SYNC\b"],
    "chordSteps":    [r"\bSTEPS\b"],
    "lfoFeedback":   [r"\bLFO FEEDBACK\b"],
    # v1.18.3: the arpeggiator
    "arp":           [r"\bARP\b"],
    "arpOct":        [r"\bARP OCT\b"],
}

# Parameters appended before the manual describes them (while a release is in
# progress): reported, but they do not fail the check. Empty at every release.
PENDING_DOCS: set[str] = set()

# ---------------------------------------------------------------------------------------------
# 4. Tuning constants that must be defined once. "name": a C++ name that may be defined (const
# or constexpr, at any scope) only once in src/. "literal": a number written out that may appear
# only once in code (comments are ignored) across the given files, because it is one setting
# used in several places.
CONSTANTS = [
    {"name": "softClipKnee"},
    {"name": "softClipCeiling"},
    {"name": "voiceGain"},
    {"name": "numVoices"},
    {"name": "jumpToleranceSeconds"},
    {"name": "keyboardChannel"},
    {"name": "transposeReferenceNote"},
    {"name": "stepsPerPattern"},
    {"name": "maxEmbeddedBytes"},
    {"name": "scopeFifoSize"},
    {"name": "baseWidth"},
    {"name": "baseHeight"},
    {"name": "slideController"},
    {"name": "numMidiNotes"},             # v1.11.1: StepSequencer's; the router and the views use it
    {"name": "maxMidiValue"},
    {"name": "defaultGate"},
    {"name": "defaultTempo"},
    {"name": "maxComb"},                  # ChopSettings's; the SHAPE view clamps with it too
    {"name": "defaultPattern"},
    {"name": "maxDisplayRateFactor"},     # SignalHistory.h's; the scope sizes its buffers with it
    {"what": "the voice's 5 ms hard-stop fade (the envelope's release and the tail the host is told)",
     "literal": r"\b0\.005f?\b",
     "files": ["src/plugin/NeonSynthVoice.h", "src/plugin/NeonSynthVoice.cpp", "src/plugin/NeonSynthProcessor.h", "src/plugin/NeonSynthProcessor.cpp"]},
    {"what": "the voice's 2 ms crossfade between two read positions of the sample (a retrigger, a move to another copy)",
     "literal": r"\b0\.002 \* sampleRate\b",
     "files": ["src/plugin/NeonSynthVoice.h", "src/plugin/NeonSynthVoice.cpp"]},
]

problems = []
verbose = False


def problem(check, text):
    problems.append(f"[{check}] {text}")


def note(text):
    if verbose:
        print(f"    {text}")


def read(path):
    return path.read_text(encoding="utf-8")


def strip_comments(code):
    """C++ without its comments, line numbers kept (string literals are not parsed; good enough here)."""
    code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), code, flags=re.S)
    return re.sub(r"//[^\n]*", "", code)


# ---------------------------------------------------------------------------------------------
def check_version():
    cmake = read(ROOT / "CMakeLists.txt")
    found = {}
    m = re.search(r"project\(NeonSynth VERSION\s+(\d+\.\d+\.\d+)", cmake)
    found["CMakeLists.txt project()"] = m.group(1) if m else None
    m = re.search(r"juce_add_plugin\(NeonSynth.*?\bVERSION\s+(\d+\.\d+\.\d+)", cmake, flags=re.S)
    found["CMakeLists.txt juce_add_plugin()"] = m.group(1) if m else None

    nsi = read(ROOT / "installer.nsi")
    m = re.search(r'!define PRODUCT_VERSION "(\d+\.\d+\.\d+)"', nsi)
    found["installer.nsi PRODUCT_VERSION"] = m.group(1) if m else None
    m = re.search(r"/DPRODUCT_VERSION=(\d+\.\d+\.\d+)", nsi)
    found["installer.nsi build comment"] = m.group(1) if m else None

    m = re.search(r"\*\*Applies to:\*\*\s*NeonSynth v(\d+\.\d+\.\d+)", read(MANUAL))
    found["manual, Applies to"] = m.group(1) if m else None

    cover = ROOT / "docs" / "images" / "cover.json"
    found["cover (docs/images/cover.json)"] = json.loads(read(cover)).get("version") if cover.exists() else None

    m = re.search(r"^\|\s*\[v(\d+\.\d+\.\d+)\]", read(ROOT / "CHANGELOG.md"), flags=re.M)
    found["CHANGELOG newest row"] = m.group(1) if m else None

    # The manual's "What's new in this version" section opens with the current release (Julian,
    # 23 Nov 2026: every release adds its entry there).
    m = re.search(r"^## What's new in this version\s*$.*?^### v(\d+\.\d+\.\d+)", read(MANUAL), flags=re.M | re.S)
    found["manual, newest What's new entry"] = m.group(1) if m else None

    # The README's sound diagram is checked against the code at every release (Julian, 23 Dec
    # 2026). The line is changed by hand, after that check, so a release cannot skip it unnoticed.
    m = re.search(r"Checked against the v(\d+\.\d+\.\d+) source", read(ROOT / "docs" / "figures" / "dsp_architecture.py"))
    found["README sound diagram, last checked (docs/figures/dsp_architecture.py)"] = m.group(1) if m else None

    expected = found["CMakeLists.txt project()"]
    for where, version in found.items():
        note(f"{where}: {version}")
        if version is None:
            problem("version", f"no version found in {where}")
        elif version != expected:
            problem("version", f"{where} says {version}, CMakeLists.txt says {expected}")
    return expected


# ---------------------------------------------------------------------------------------------
def check_parameters():
    ids = [line.split()[1] for line in read(LAYOUT).splitlines() if line.strip()]
    texts = {"the manual": read(MANUAL)}
    for pid in ids:
        terms = PARAMETER_TERMS.get(pid)
        if terms is None:
            problem("parameters", f"{pid}: no entry in PARAMETER_TERMS (tests/integrity.py): say how the window labels it")
            continue
        for where, text in texts.items():
            if any(re.search(t, text) for t in terms):
                note(f"{pid}: in {where}")
            elif pid in PENDING_DOCS:
                note(f"{pid}: not yet in {where} (pending, v1.14.0)")
            else:
                problem("parameters", f"{pid} is not described in {where} (looked for {' or '.join(terms)})")
    for pid in sorted(set(PARAMETER_TERMS) - set(ids)):
        problem("parameters", f"PARAMETER_TERMS has {pid}, which is not in tests/parameter-layout.txt")
    block = REFERENCE_BLOCK.search(read(MANUAL))
    if block is None:
        problem("parameters", "the manual has no parameter reference (run python docs/build_parameter_reference.py)")
        return
    rows = re.findall(r"^\| \d+ \|[^|\n]*\|[^|\n]*\| `(\w+)` \|", block.group(1), flags=re.M)
    for pid in ids:
        if pid not in rows:
            problem("parameters", f"{pid} has no row in the manual's parameter reference "
                                  f"(run python docs/build_parameter_reference.py)")
    for pid in sorted(set(rows) - set(ids)):
        problem("parameters", f"the manual's parameter reference lists {pid}, which is not in tests/parameter-layout.txt")
    if [r for r in rows if r in ids] != [i for i in ids if i in rows]:
        problem("parameters", "the manual's parameter reference is not in layout order "
                              "(run python docs/build_parameter_reference.py)")
    note(f"{len(rows)} rows in the manual's parameter reference")


# ---------------------------------------------------------------------------------------------
LINK = re.compile(r"!?\[[^\]]*\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)")
REFERENCE = re.compile(r"^\s*\[[^\]]+\]:\s*(\S+)", re.M)
HTML_SRC = re.compile(r"""<(?:img|a)\b[^>]*?\b(?:src|href)\s*=\s*["']([^"']+)["']""", re.I)
QUOTED_PATH = re.compile(r"`((?:src|tests|docs|fonts|\.github)/[A-Za-z0-9_./-]+)`")


def check_links(version):
    documents = [MANUAL, ROOT / "README.md", ROOT / "docs" / "DEVELOPMENT.md"]
    documents += sorted((ROOT / "docs" / "theory").glob("*.md"))
    local_refs = {"master", "main", f"v{version}"}

    for doc in documents:
        if not doc.exists():
            problem("links", f"{doc.relative_to(ROOT)} is missing")
            continue
        text = read(doc)
        # Fenced code blocks show commands and output, not links.
        text = re.sub(r"```.*?```", "", text, flags=re.S)
        name = doc.relative_to(ROOT).as_posix()
        targets = [m.group(1) for m in LINK.finditer(text)]
        targets += [m.group(1) for m in REFERENCE.finditer(text)]
        targets += [m.group(1) for m in HTML_SRC.finditer(text)]
        checked = 0

        for target in targets:
            path = None
            if target.startswith(REPO_URL):
                m = re.match(re.escape(REPO_URL) + r"(?:blob|tree|raw)/([^/]+)/([^#?]+)", target)
                if m and m.group(1) in local_refs:
                    path = ROOT / m.group(2)
            elif re.match(r"^[a-z][a-z0-9+.-]*:", target, flags=re.I) or target.startswith("#"):
                continue   # another site, mail, or a heading in the same document
            else:
                local = target.split("#", 1)[0].split("?", 1)[0]
                if local:
                    path = (doc.parent / local)
            if path is None:
                continue
            checked += 1
            if not path.exists():
                problem("links", f"{name} links to {target}, which does not exist")

        for m in QUOTED_PATH.finditer(text):
            quoted = m.group(1).rstrip(".,;:")
            if any(c in quoted for c in "*<>{}"):
                continue
            checked += 1
            if not (ROOT / quoted).exists():
                problem("links", f"{name} quotes `{quoted}`, which does not exist")
        note(f"{name}: {checked} paths")


# ---------------------------------------------------------------------------------------------
def check_constants():
    sources = sorted(p for p in (ROOT / "src").rglob("*") if p.suffix in (".h", ".cpp"))
    code = {p: strip_comments(read(p)) for p in sources}

    for entry in CONSTANTS:
        if "name" in entry:
            definition = re.compile(r"\b(?:constexpr|const)\b[^;(){}]*?\b" + re.escape(entry["name"]) + r"\s*(?:=|\{)")
            places = [f"{p.relative_to(ROOT).as_posix()}" for p, c in code.items() for _ in definition.finditer(c)]
            note(f"{entry['name']}: defined in {', '.join(places) or 'nowhere'}")
            if len(places) == 0:
                problem("constants", f"{entry['name']} is not defined in src/ any more: update CONSTANTS in tests/integrity.py")
            elif len(places) > 1:
                problem("constants", f"{entry['name']} is defined {len(places)} times: {', '.join(places)}")
        else:
            pattern = re.compile(entry["literal"])
            places = []
            for f in entry["files"]:
                path = ROOT / f
                if not path.exists():
                    problem("constants", f"{f} (for {entry['what']}) does not exist: update CONSTANTS")
                    continue
                for line_no, line in enumerate(strip_comments(read(path)).splitlines(), 1):
                    places += [f"{f}:{line_no}" for _ in pattern.finditer(line)]
            note(f"{entry['what']}: {len(places)} in code")
            if len(places) > 1:
                problem("constants", f"{entry['what']} is written out {len(places)} times: {'; '.join(places)}. "
                                     "Define it once and use the name")


# ---------------------------------------------------------------------------------------------
# cppcheck. Findings it reports by design that are not defects here, each with the reason.
CPPCHECK_IGNORED_IDS = {
    "useStlAlgorithm": "advice on style: a plain loop is as clear in DSP and test code",
    "missingIncludeSystem": "JUCE and the standard library are not given to cppcheck",
}
CPPCHECK_SUPPRESSIONS = [
    ("containerOutOfBounds", "src/gui/SpectrumView.cpp", "curve has numPoints + 1 entries; cppcheck takes it for numPoints"),
    ("badBitmaskCheck", "src/plugin/MidiRouter.cpp", "keyboardChannel - 1 is 0 on purpose: the channel bits are replaced"),
    ("knownConditionTrueFalse", "tests/EditorTests.cpp", "the page cache's count changes inside paint calls cppcheck does not follow"),
    # v1.14.0: EditorTests.cpp was split; the same kind of check moved with its sections.
    ("knownConditionTrueFalse", "tests/EditorLookTests.cpp", "the page cache's count changes inside paint calls cppcheck does not follow"),
    ("knownConditionTrueFalse", "tests/EditorViewTests.cpp", "the step changes inside mouse events delivered through JUCE, which cppcheck does not follow"),
    ("knownConditionTrueFalse", "tests/HarmonicsViewTests.cpp", "the processor's Fourier version and CHOP pattern change inside clicks delivered through JUCE"),
    ("knownConditionTrueFalse", "tests/SampleDataTests.cpp", "where no hash was recorded for the platform, the pad is compared with itself"),
    ("knownConditionTrueFalse", "tests/PresetTests.cpp", "the host's counters change inside pumpMessages(), on the message thread, which cppcheck does not follow"),
    ("knownConditionTrueFalse", "tests/VisualizerTests.cpp", "pictures are counted by the drawing thread, which cppcheck does not follow"),
    ("knownArgument", "tests/PresetTests.cpp", "the same: the counter is read again after pumpMessages()"),
    ("unusedFunction", "src/state/PresetManager.cpp", "compareElements is the comparator juce::Array::sort calls by name"),
    ("suspiciousFloatingPointCast", "tests/FilterTests.cpp", "the float round trip is the point: the filter holds its coefficient as a float"),
]
JUCE_ENTRY_POINTS = {"createPluginFilter", "createEditor"}   # called by JUCE's plugin wrappers


def run_cppcheck():
    exe = shutil.which("cppcheck")
    if exe is None:
        print("cppcheck is not installed (apt install cppcheck)")
        return 2
    command = [exe, "--enable=unusedFunction,style", "--std=c++20", "--language=c++", "-I", "src",
               "--inline-suppr", "--quiet", "--template={file}|{line}|{severity}|{id}|{message}"]
    command += [f"--suppress={check}:{file}" for check, file, _ in CPPCHECK_SUPPRESSIONS]
    command += ["src", "tests"]
    print(" ".join(command))
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)

    sources = {p.relative_to(ROOT).as_posix(): read(p).splitlines()
               for folder in ("src", "tests") for p in (ROOT / folder).rglob("*") if p.suffix in (".h", ".cpp")}
    all_code = "\n".join("\n".join(lines) for lines in sources.values())

    def overrides(name):
        return re.search(r"\b" + re.escape(name) + r"\s*\([^;{]*\)[^;{]*\boverride\b", all_code) is not None

    findings = []
    for line in (result.stdout + result.stderr).splitlines():
        parts = line.split("|", 4)
        if len(parts) != 5:
            if line.strip():
                findings.append(line)
            continue
        file, line_no, severity, check, message = parts
        if check in CPPCHECK_IGNORED_IDS:
            continue
        if check == "unusedFunction":
            m = re.search(r"'([^']+)'", message)
            if m and (m.group(1) in JUCE_ENTRY_POINTS or overrides(m.group(1))):
                continue   # JUCE calls it
        findings.append(f"{file}:{line_no}: {severity} ({check}): {message}")

    for f in findings:
        print(f"  FAIL  {f}")
    print(f"cppcheck: {len(findings)} finding(s)" if findings else "cppcheck: all passed")
    return 1 if findings or result.returncode not in (0, 1) else 0


# ---------------------------------------------------------------------------------------------
FACTORY = ROOT / "src" / "state" / "FactoryPresets.h"
PRESET_MANAGER = ROOT / "src" / "state" / "PresetManager.h"


def check_presets():
    code = strip_comments(read(FACTORY))
    presets = re.findall(r'^\s*\{\s*"([^"]+)",\s*"([A-Za-z]+)",', code, flags=re.M)
    bank = re.search(r"^### The factory bank\s*$(.*?)^##? ", read(MANUAL), flags=re.M | re.S)
    table = re.findall(r"^\| (\d+) \| ([^|]+?) \| ([A-Za-z]+) \|", bank.group(1) if bank else "", flags=re.M)
    note(f"{len(presets)} presets in {FACTORY.name}, {len(table)} rows in the manual's bank table")
    count = re.search(r"numFactoryPresets\s*=\s*(\d+)", read(PRESET_MANAGER))
    if not count or int(count.group(1)) != len(presets):
        problem("presets", f"PresetManager::numFactoryPresets is {count.group(1) if count else '?'}, "
                           f"but {FACTORY.name} has {len(presets)} presets")
    for index, (name, category) in enumerate(presets):
        row = next((r for r in table if int(r[0]) == index), None)
        if row is None:
            problem("presets", f"program {index} ({name}) has no row in the manual's factory bank table")
        elif (row[1].strip(), row[2]) != (name, category):
            problem("presets", f"program {index} is {name} ({category}) in the code, "
                               f"{row[1].strip()} ({row[2]}) in the manual")
    for row in table:
        if int(row[0]) >= len(presets):
            problem("presets", f"the manual lists program {row[0]} ({row[1].strip()}), which the code does not have")


SYMBOL_DOCS = ["README.md", "DEVELOPMENT.md", "docs/NeonSynth-User-Manual.md", "docs/theory/*.md"]
SYMBOL_SOURCES = ["src/**/*.h", "src/**/*.cpp", "tests/**/*.h", "tests/**/*.cpp", "tests/**/*.py",
                  "*.py", "docs/**/*.py", "CMakeLists.txt"]
CODE_LIKE = re.compile(r"[a-z][A-Z]|_[a-z]|^[A-Z][a-z]+[A-Z]")

# Names from outside NeonSynth that the books quote: namespaces whose names belong to their
# libraries, and the VST3 SDK's interfaces and JUCE's VST3 wrapper classes that the DSP book's
# section 23.6 describes (each checked against pluginterfaces/vst and
# juce_audio_plugin_client_VST3.cpp in JUCE 9.0.0, 30 Nov 2026). Keep this list short: a name of
# NeonSynth's own never belongs here.
EXTERNAL_NAMESPACES = ("std", "juce", "Vst", "Steinberg")
EXTERNAL_NAMES = {
    "IPluginBase", "IComponent", "IAudioProcessor", "IEditController", "IComponentHandler",
    "IComponentHandler2", "IConnectionPoint", "IMessage", "IEventList", "IParameterChanges",
    "IParamValueQueue", "IUnitInfo", "IPlugView", "ParameterInfo", "ProcessContext", "ProcessData",
    "ProcessSetup", "getControllerClassId", "setActive", "setupProcessing", "setProcessing",
    "getState", "setState", "setComponentState", "getTailSamples", "normalizedParamToPlain",
    "stepCount", "beginEdit", "performEdit", "endEdit", "startGroupEdit", "finishGroupEdit",
    "restartComponent", "kDistributable", "kLatencyChanged",
    "JuceVST3Component", "JuceVST3EditController", "juce_audio_plugin_client_VST3",
    # Section 20.10, the module as a DLL (checked against JUCE 9.0.7 and the SDK in it, 29 Dec 2026).
    "FUnknown", "IPluginFactory", "IUnknown", "queryInterface", "addRef", "createInstance", "getClassInfo",
    "countClasses", "GetPluginFactory", "InitDll", "ExitDll", "DllMain", "ModuleEntry", "ModuleExit",
    "bundleEntry", "bundleExit", "initModule", "PLUGIN_API", "__stdcall", "LoadLibraryW", "GetProcAddress",
    "CFBundleLoadExecutable", "CFBundleGetFunctionPointerForName", "CoCreateInstance",
    "module_win32", "module_linux", "module_mac", "juce_VST3ModuleInfo",
}


def check_symbols():
    words = set()
    for pattern in SYMBOL_SOURCES:
        for path in ROOT.glob(pattern):
            words.update(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", path.read_text(encoding="utf-8", errors="ignore")))
    looked = 0
    for pattern in SYMBOL_DOCS:
        for doc in sorted(ROOT.glob(pattern)):
            missing = set()
            for quoted in re.findall(r"`([^`\n]+)`", REFERENCE_BLOCK.sub("", read(doc))):
                for symbol in re.findall(r"(?<![\w/.~-])[A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*", quoted):
                    parts = [part.lstrip("~") for part in symbol.split("::")]
                    if parts[0] in EXTERNAL_NAMESPACES or (len(parts) == 1 and symbol in EXTERNAL_NAMES):
                        continue
                    if len(parts) == 1 and not CODE_LIKE.search(symbol):
                        continue
                    looked += 1
                    if not all(part in words for part in parts):
                        missing.add(symbol)
            for symbol in sorted(missing):
                problem("symbols", f"{doc.relative_to(ROOT).as_posix()} quotes `{symbol}`, which the code no longer has")
    note(f"{looked} quoted code names checked against {len(words)} words of code")


# ---------------------------------------------------------------------------------------------
# 7. File sizes. Code only: docs/ (the manual, the books) stays as single files.
SIZE_WARNING = 40 * 1024
SIZE_LIMIT = 50 * 1024
SIZE_EXEMPT = ["src/dsp/*.h", "src/state/FactoryPresets.h"]   # per-sample DSP headers, data tables
SIZE_PATTERNS = ["src/**/*.h", "src/**/*.cpp", "tests/**/*.h", "tests/**/*.cpp", "tests/**/*.py", "*.py",
                 "CMakeLists.txt"]


def check_sizes():
    looked = 0
    for pattern in SIZE_PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if "build" in path.relative_to(ROOT).parts[0]:
                continue
            name = path.relative_to(ROOT).as_posix()
            if any(fnmatch.fnmatch(name, p) for p in SIZE_EXEMPT):
                note(f"{name}: exempt")
                continue
            looked += 1
            size = path.stat().st_size
            if size > SIZE_LIMIT:
                problem("sizes", f"{name} is {size // 1024} KB, over the {SIZE_LIMIT // 1024} KB limit: split it")
            elif size > SIZE_WARNING:
                print(f"  WARN  {name} is {size // 1024} KB (the limit is {SIZE_LIMIT // 1024} KB): split it soon")
            else:
                note(f"{name}: {size // 1024} KB")
    note(f"{looked} code files checked")


def main():
    global verbose
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--list", action="store_true", help="print what each check looked at")
    parser.add_argument("--cppcheck", action="store_true", help="run cppcheck (filtered) instead of the checks")
    args = parser.parse_args()
    verbose = args.list
    if args.cppcheck:
        return run_cppcheck()

    checks = [("version", check_version), ("parameters", check_parameters), ("links", None), ("constants", check_constants),
              ("presets", check_presets), ("symbols", check_symbols), ("sizes", check_sizes)]
    version = None
    for name, fn in checks:
        print(f"{name}")
        before = len(problems)
        if name == "version":
            version = fn()
        elif name == "links":
            check_links(version)
        else:
            fn()
        for p in problems[before:]:
            print(f"  FAIL  {p}")
        if len(problems) == before:
            print("  PASS")

    print(f"integrity: {len(problems)} problem(s)" if problems else "integrity: all passed")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
