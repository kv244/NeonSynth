# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""The live code panel's table (v1.18.0), written from markers in the source.

    python tests/code_panel.py            # rewrite src/gui/CodePanelEntries.h
    python tests/code_panel.py --check    # fail if it is out of date or a marker is wrong
    python tests/code_panel.py --list     # also print every entry and the parameters left out

While a control moves, the panel shows the few lines of C++ behind it, with the control's value
in place of one identifier, and links to those lines at the release's tag on GitHub. The lines
are marked in the source itself, so they move with the code:

    // @code echoFeedback=feedback echoMix=mix
    ...the lines the panel shows (2 to 8 rows once wrapped)...
    // @end

Each `id=ident` names a parameter (tests/parameter-layout.txt) and the identifier in the lines
that holds its value; the panel puts the value in place of every whole-word occurrence. The
value is the parameter's own (the processor's units) times SCALE (below), written as a C++
literal of the identifier's kind: `id=ident:int`, `:bool`, `:index` (a choice's position), and a
float otherwise. One marked block may serve several parameters (ATTACK, DECAY, SUSTAIN and
RELEASE share one); a parameter has at most one block.

--check fails when the generated header differs from what the markers give (so a line number
in a link can never go stale: an edit above a block moves its numbers, and CI asks for a
rerun), when a marker names an unknown parameter, an identifier missing from its lines, a
parameter twice, an unclosed block, or a block that needs more than MAX_ROWS rows. Parameters
with no block are listed by --list; NO_PANEL names the ones that have none on purpose.

Python 3.9+, standard library only.
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LAYOUT = ROOT / "tests" / "parameter-layout.txt"
OUTPUT = ROOT / "src" / "gui" / "CodePanelEntries.h"
SOURCES = ("src/dsp", "src/plugin", "src/sequencer", "src/state")

MAX_ROWS = 8          # the panel's tallest (layout spec, section 2)
COLUMNS = 81          # IBM Plex Mono 12 across the code area (446 design units)
WIDEST_VALUE = 10     # "-20000.0f": the widest literal a value can take

# The processor's scaling between a parameter and the value the DSP code receives
# (NeonSynthProcessor::processBlock): % to 0..1 and ms to seconds.
SCALE = {
    **{p: 0.01 for p in (
        "filterRes", "filterDrive", "grSizeSpread", "grPanSpread", "chopOvertone", "noiseLevel", "foldMix",
        "ringMix", "fbPitch", "fbFold", "fbDelay", "ampVel", "feedbackVel", "atAmp", "lfoAmp", "lfoFeedback",
        "characterMix", "chorusDepth", "chorusMix", "echoFeedback", "echoMix", "reverbSize", "reverbDamping",
        "reverbMix")},
    **{p: 0.001 for p in ("smpXfade", "grSize", "glide", "pitchEnvDecay")},
}

# Parameters whose code is not a few lines of DSP: shown with no panel.
NO_PANEL = {}

MARK_OPEN = re.compile(r"^\s*//\s*@code\s+(.+?)\s*$")
MARK_CLOSE = re.compile(r"^\s*//\s*@end\s*$")
BINDING = re.compile(r"^([A-Za-z][A-Za-z0-9]*)=([A-Za-z_][A-Za-z0-9_.]*(?:->[A-Za-z_][A-Za-z0-9_.]*)*(?:\(\))?)(?::(int|bool|index|float))?$")


def layout_ids():
    ids = []
    for line in LAYOUT.read_text(encoding="utf-8").split("\n"):
        parts = line.split()
        if len(parts) > 2 and parts[0].isdigit():
            ids.append(parts[1])
    return ids


def ident_pattern(ident):
    return re.compile(r"(?<![\w.])" + re.escape(ident) + r"(?!\w)")


def display_lines(lines):
    """Tabs to 4 spaces, trailing space dropped, common indent removed (as the panel shows them)."""
    lines = [ln.expandtabs(4).rstrip() for ln in lines]
    indents = [len(ln) - len(ln.lstrip()) for ln in lines if ln.strip()]
    cut = min(indents) if indents else 0
    return [ln[cut:] for ln in lines]


def wrapped_rows(line, width=COLUMNS):
    """Rows one source line takes: wrapped at the last space before the limit, each continuation
    indented by the line's own indent + 4 (the panel's rule; CodePanel.cpp does the same)."""
    rows, indent = 0, len(line) - len(line.lstrip())
    rest, first = line, True
    while True:
        rows += 1
        limit = width if first else width - (indent + 4)
        if len(rest) <= limit:
            return rows
        cut = rest.rfind(" ", 0, limit + 1)
        if cut <= 0:
            cut = limit
        rest, first = rest[cut:].lstrip(), False


def scan(errors):
    known = set(layout_ids())
    blocks, seen = [], {}
    for folder in SOURCES:
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix not in (".h", ".cpp"):
                continue
            rel = path.relative_to(ROOT).as_posix()
            # split('\n'), not splitlines(): a form feed or a stray \r must not shift GitHub's numbers
            text = path.read_text(encoding="utf-8").split("\n")
            open_at, bindings = None, None
            for number, line in enumerate(text, start=1):
                m = MARK_OPEN.match(line)
                if m:
                    if open_at is not None:
                        errors.append(f"{rel}:{number}: @code inside the block opened at line {open_at}")
                    open_at, bindings = number, []
                    for word in m.group(1).split():
                        b = BINDING.match(word)
                        if not b:
                            errors.append(f"{rel}:{number}: '{word}' is not id=identifier[:kind]")
                            continue
                        bindings.append((b.group(1), b.group(2), b.group(3) or "float"))
                    continue
                if MARK_CLOSE.match(line):
                    if open_at is None:
                        errors.append(f"{rel}:{number}: @end with no @code")
                        continue
                    first, last = open_at + 1, number - 1
                    lines = display_lines(text[first - 1:last])
                    code = "\n".join(lines)
                    if last < first:
                        errors.append(f"{rel}:{open_at}: an empty block")
                    for pid, ident, kind in bindings:
                        if pid not in known:
                            errors.append(f"{rel}:{open_at}: '{pid}' is not a parameter")
                        if pid in seen:
                            errors.append(f"{rel}:{open_at}: '{pid}' already has a block at {seen[pid]}")
                        seen[pid] = f"{rel}:{open_at}"
                        if not ident_pattern(ident).search(code):
                            errors.append(f"{rel}:{open_at}: '{ident}' ({pid}) is not in the block's lines")
                    # The panel puts one parameter's value in at a time (the others keep their names):
                    # the tallest of those, each with the widest value.
                    rows = 0
                    for _, ident, _ in bindings:
                        shown = ident_pattern(ident).sub("W" * WIDEST_VALUE, code)
                        rows = max(rows, sum(wrapped_rows(ln) for ln in shown.split("\n")))
                    if rows > MAX_ROWS:
                        errors.append(f"{rel}:{open_at}: needs {rows} rows, more than {MAX_ROWS}")
                    blocks.append({"file": rel, "first": first, "last": last, "lines": lines, "bindings": bindings})
                    open_at = None
            if open_at is not None:
                errors.append(f"{rel}:{open_at}: @code never closed by @end")
    for pid in NO_PANEL:
        if pid in seen:
            errors.append(f"'{pid}' is in NO_PANEL but has a block at {seen[pid]}")
    return blocks, [p for p in layout_ids() if p not in seen and p not in NO_PANEL]


def cpp_string(s):
    """A C++ string literal of s's UTF-8 bytes; non-ASCII as three-digit octal escapes, which need
    no compiler source-charset setting (read back with juce::String::fromUTF8)."""
    body = "".join(
        ("\\\\" if c == "\\" else '\\"' if c == '"' else c) if c.isascii() else
        "".join(f"\\{byte:03o}" for byte in c.encode("utf-8"))
        for c in s)
    return '"' + body + '"'


def render(blocks):
    out = [
        "// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu",
        "// SPDX-License-Identifier: AGPL-3.0-only",
        "// Licensed under the GNU Affero General Public License v3; see LICENSE.",
        "",
        "// GENERATED by tests/code_panel.py from the // @code ... // @end markers in src/. Do not edit:",
        "// change the markers and run `python tests/code_panel.py` (CI checks it is up to date).",
        "",
        "#pragma once",
        "",
        "namespace neon::codepanel",
        "{",
        "    enum class Kind { real, integer, boolean, index };",
        "",
        "    /** Lines of source: `file`, lines first..last at the release's tag, as the panel shows them. */",
        "    struct Block { const char* file; int first; int last; const char* code; };",
        "",
        "    /** One parameter: its block, the identifier that holds its value, and how to write the value. */",
        "    struct Binding { const char* parameterID; int block; const char* identifier; float scale; Kind kind; };",
        "",
        "    inline constexpr Block blocks[] =",
        "    {",
    ]
    for b in blocks:
        out.append(f"        {{ {cpp_string(b['file'])}, {b['first']}, {b['last']},")
        for i, line in enumerate(b["lines"]):
            end = "\\n" if i < len(b["lines"]) - 1 else ""
            out.append(f"          {cpp_string(line)[:-1]}{end}\"")
        out[-1] += " },"
    out += ["    };", "", "    inline constexpr Binding bindings[] =", "    {"]
    kinds = {"float": "real", "int": "integer", "bool": "boolean", "index": "index"}
    for i, b in enumerate(blocks):
        for pid, ident, kind in b["bindings"]:
            scale = SCALE.get(pid, 1.0) if kind == "float" else 1.0
            out.append(f"        {{ {cpp_string(pid)}, {i}, {cpp_string(ident)}, {scale!r}f, Kind::{kinds[kind]} }},")
    out += ["    };", "}", ""]
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--check", action="store_true", help="fail if the header is out of date or a marker is wrong")
    parser.add_argument("--list", action="store_true", help="print every block and the parameters with none")
    args = parser.parse_args()

    errors = []
    blocks, missing = scan(errors)
    text = render(blocks)
    if args.list:
        for b in blocks:
            ids = ", ".join(f"{p}={i}" for p, i, _ in b["bindings"])
            print(f"{b['file']} L{b['first']}-L{b['last']}: {ids}")
        print(f"{len(blocks)} blocks; parameters with no block ({len(missing)}): {', '.join(missing) or 'none'}")
    if args.check:
        current = OUTPUT.read_text(encoding="utf-8") if OUTPUT.exists() else ""
        if current != text:
            errors.append(f"{OUTPUT.relative_to(ROOT).as_posix()} is out of date: run python tests/code_panel.py")
    elif not errors:
        OUTPUT.write_text(text, encoding="utf-8", newline="\n")
    for e in errors:
        print("code panel:", e, file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
