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

About 30 seconds. Needs the Python test requirements (numpy, mido, pedalboard).
"""
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from run_demos import check_wav, plugin_path  # noqa: E402

LISTINGS = Path(__file__).resolve().parent.parent / "docs" / "theory" / "listings"


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    vst = plugin_path(sys.argv[1])
    scripts = sorted(LISTINGS.glob("[0-9][0-9]_*.py"))
    if not scripts:
        print(f"no listings in {LISTINGS}")
        return 1
    failed = []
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
