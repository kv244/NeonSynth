#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""Runs the programming chapter's listings (docs/theory/listings, Chapter 21 of the companion
book) against a NeonSynth VST3, so that a release that breaks one is caught in CI and not by a
reader. Each listing takes the VST3 as its first argument and a folder to write to as its
second; it asserts its own result, so exit code 0 is a pass. This also checks that every WAV a
listing wrote is finite and not silent. (That the chapter prints each listing as it is in the
folder is checked by docs/theory/build_book.py --check.)

    python tests/run_listings.py path/to/NeonSynth.vst3
    python tests/run_listings.py --module path/to/NeonSynth.vst3    # only the C listing, below

The C listing of section 20.10, vst3_module.c, opens the plug-in as the shared library it is. It is
compiled here with cc or gcc and run on the binary inside the bundle, and must print what the book
says it prints. The Windows job (test.yml) runs it alone, with --module.

About 30 seconds. Needs the Python test requirements (numpy, mido, pedalboard).
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from run_demos import check_wav, plugin_path  # noqa: E402

LISTINGS = Path(__file__).resolve().parent.parent / "docs" / "theory" / "listings"


MODULE_OUTPUT = """class 0: NeonSynth (Audio Module Class)
class 1: NeonSynth (Component Controller Class)
IComponent: yes, IAudioProcessor: yes
references left: 1, then 0
"""


def module_problem(vst: str) -> str:
    """Compiles vst3_module.c and runs it on the plug-in; returns what is wrong, or ''."""
    compiler = shutil.which("cc") or shutil.which("gcc")
    if compiler is None:
        return "no C compiler (cc or gcc) on the PATH"
    path = Path(vst)
    if path.is_dir():
        path = path / "Contents" / "x86_64-linux" / (path.stem + ".so")
    with tempfile.TemporaryDirectory() as out:
        program = Path(out) / "vst3_module.exe"
        libraries = [] if sys.platform == "win32" else ["-ldl"]
        build = subprocess.run([compiler, "-std=c11", "-Wall", "-Wextra", str(LISTINGS / "vst3_module.c"),
                                "-o", str(program), *libraries], capture_output=True, text=True)
        if build.returncode != 0 or build.stderr:
            return f"does not compile cleanly\n{build.stderr[-2000:]}"
        result = subprocess.run([str(program), str(path.resolve())], cwd=out, capture_output=True,
                                text=True, timeout=120)
    if result.returncode != 0 or result.stdout != MODULE_OUTPUT:
        return f"exit code {result.returncode}, printed\n{result.stdout[-2000:]}{result.stderr[-2000:]}"
    return ""


def main() -> int:
    module_only = sys.argv[1:2] == ["--module"]
    arguments = sys.argv[2:] if module_only else sys.argv[1:]
    if len(arguments) != 1:
        print(__doc__)
        return 2
    vst = plugin_path(arguments[0])
    problem = module_problem(vst)
    print(f"  FAIL  vst3_module.c: {problem}" if problem else "  PASS  vst3_module.c: output as in the book")
    if module_only:
        return 1 if problem else 0
    scripts = sorted(LISTINGS.glob("[0-9][0-9]_*.py"))
    if not scripts:
        print(f"no listings in {LISTINGS}")
        return 1
    failed = ["vst3_module.c"] if problem else []
    for script in scripts:
        with tempfile.TemporaryDirectory() as out:
            result = subprocess.run([sys.executable, str(script), vst, out], cwd=out,
                                    capture_output=True, text=True)
            if result.returncode != 0:
                failed.append(script.name)
                print(f"  FAIL  {script.name}: exit code {result.returncode}\n"
                      f"{result.stdout[-2000:]}{result.stderr[-2000:]}")
                continue
            wavs = sorted(Path(out).rglob("*.wav"))
            problems = [f"{w.name}: {p}" for w in wavs if w.name != "pluck.wav" and (p := check_wav(w))]
            if problems:
                failed.append(script.name)
                print(f"  FAIL  {script.name}: " + "; ".join(problems))
            else:
                print(f"  PASS  {script.name}: {len(wavs)} WAV file(s) written")
    print(f"\n{'ALL LISTINGS RUN' if not failed else 'FAILED: ' + ', '.join(failed)}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
