# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Renders every demo in docs/demo at full length and fills demos/ (v1.17.2).

demos/ holds what the GitHub page plays: a 128 kbps MP3 of each demo piece, its cue list where
the script writes one, a clip of every factory preset in demos/presets/, and README.md, the
index (written here, with each clip's length and the script that makes it). The full-quality
24-bit WAVs stay out of git: they are left in the WAV folder (with --zip, packed into one zip)
to be attached to the release.

    python docs/demo/render_all.py path/to/NeonSynth.vst3 [--wav-dir DIR] [--only NAME ...] [--zip]

--wav-dir   where the scripts write their WAVs, stems and reports (default build/demo-wav)
--only      renders only the named demos (the names in DEMOS below, or "presets")
--zip       also packs the master WAVs and the preset WAVs into NeonSynth-demos-v<version>-wav.zip

About 15 minutes. Needs the Python test requirements (numpy, mido, pedalboard) and, for the
kosmische suite, soundfile.
"""
import hashlib
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

from pedalboard.io import AudioFile

DEMO = Path(__file__).resolve().parent
ROOT = DEMO.parents[1]
OUT = ROOT / "demos"

# (name, title, script, arguments, master WAV and cue list relative to the run's folder, what it is).
# {vst} and {run} are filled in; each script runs with its run folder as the working directory.
DEMOS = [
    ("neonsynth-demo", "Hear it in action", "make_demo.py",
     ["{vst}", "{run}/neonsynth-demo.wav"], "neonsynth-demo.wav", None,
     "The README's demo piece: six parts, one VST3 instance each, from a Random-source bass to a granular cloud"),
    ("chord-demo", "One finger, many harmonies", "chord_demo.py",
     ["{vst}", "{run}/chord-demo.wav"], "chord-demo.wav", "chord-demo.txt",
     "The same four keys through five CHORD settings, from single notes to Diatonic in C major and C Dorian"),
    ("movement-demo", "Movement, pressure and chords", "movement_demo.py",
     ["{vst}", "{run}/movement-demo.wav"], "movement-demo.wav", "movement-demo.txt",
     "Six A/B passes: grain spread, grain freeze, aftertouch, CHORD STEPS, LFO FEEDBACK, reverb and echo"),
    ("a-machine-remembers", "A Machine Remembers", "render_machine_remembers.py",
     ["--vst", "{vst}", "--out", "{run}"], "A_Machine_Remembers.wav", None,
     "A composition by Julian, one instance per part, with its MIDI score"),
    ("a-machine-remembers-stereo", "A Machine Remembers (stereo edition)", "render_machine_remembers_stereo.py",
     ["--vst", "{vst}", "--out", "{run}"], "A_Machine_Remembers.wav", None,
     "The same piece with LFO tremolo, vibrato, a moving stereo balance and stereo cross-delays"),
    ("phase-transitions", "Phase Transitions", "render_phase_transitions.py",
     ["--vst", "{vst}", "--out", "{run}"], "Phase_Transitions.wav", None,
     "Six minutes in three stages, from Random dust and a chopped square to samples and grain clouds made from the earlier stages"),
    ("everything-at-once", "Everything at Once", "everything_at_once.py",
     ["{vst}", "--out", "{run}"], "Everything_at_Once.wav", None,
     "Two passes, 15 parts, every family of features playing at the same time"),
    ("kosmische-suite", "Kosmische Suite", "kosmische_suite.py",
     ["--render", "{vst}"], "NeonSynth-Kosmische-Suite.wav", None,
     "A five-track suite in the Berlin-school style: sequencer, pad, bass, lead and percussion"),
    ("velocity-demo", "Touch and velocity", "velocity_demo.py",
     ["{vst}", "{run}/velocity-demo.wav"], "velocity-demo.wav", "velocity-demo.txt",
     "Velocity as a tone control: Touch FM Keys soft to hard, then Accent Fold Bass, whose accents come from the fold (v1.16.1)"),
    ("factory-library-tour", "Factory library tour", "factory_library_tour.py",
     ["{vst}", "{run}/factory-library-tour.wav"], "factory-library-tour.wav", "factory-library-tour.txt",
     "The 41 presets added in v1.17.0 (programs 59-99), each on the same held chord, with start times and peaks in the cue list"),
    ("favourites-reel", "Favourites reel", "favourites_reel.py",
     ["{vst}", "{run}/favourites-reel.wav", "--file", str(Path(__file__).resolve().parent / "demo-favourites.txt")],
     "favourites-reel.wav", "favourites-reel.txt",
     "Four hearted presets (docs/demo/demo-favourites.txt) on the same held chord: the v1.17.2 favourites"),
]


def version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    return re.search(r"project\(NeonSynth VERSION ([0-9.]+)", text).group(1)


def build_id(vst: str) -> str:
    """The plug-in binary's SHA-256, so the zip never mixes renders from two builds."""
    binaries = sorted(p for p in Path(vst).rglob("*") if p.is_file() and p.suffix in (".so", ".vst3", ".dylib"))
    digest = hashlib.sha256()
    for binary in binaries:
        digest.update(binary.read_bytes())
    return digest.hexdigest()


STAMP = ".build-id"


def seconds(path: Path) -> float:
    with AudioFile(str(path)) as f:
        return f.frames / f.samplerate


def to_mp3(wav: Path, mp3: Path) -> None:
    """128 kbps MP3, the rate the page's other clips use (about 1 MB a minute)."""
    with AudioFile(str(wav)) as f:
        audio, rate = f.read(f.frames), f.samplerate
    mp3.parent.mkdir(parents=True, exist_ok=True)
    with AudioFile(str(mp3), "w", rate, audio.shape[0], quality="128K") as f:
        f.write(audio)


def length(s: float) -> str:
    return f"{int(s // 60)}:{int(round(s % 60)):02d}"


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    wav_dir = Path("build/demo-wav")
    if "--wav-dir" in sys.argv:
        given = sys.argv[sys.argv.index("--wav-dir") + 1]
        args.remove(given)
        wav_dir = Path(given)
    only = []
    if "--only" in sys.argv:
        only = [a for a in sys.argv[sys.argv.index("--only") + 1:] if not a.startswith("--")]
        args = [a for a in args if a not in only]
    vst = str(Path(args[0]).resolve())
    wav_dir = wav_dir.resolve()
    build = build_id(vst)

    for name, title, script, arguments, master, cues, _ in DEMOS:
        run = wav_dir / name
        if only and name not in only:
            continue
        run.mkdir(parents=True, exist_ok=True)
        command = [sys.executable, str(DEMO / script)] + [a.format(vst=vst, run=run) for a in arguments]
        print(f"=== {name}: {script}", flush=True)
        result = subprocess.run(command, cwd=run)
        if result.returncode != 0:
            print(f"{script} failed ({result.returncode})", file=sys.stderr)
            return 1
        to_mp3(run / master, OUT / f"{name}.mp3")
        if cues:
            shutil.copyfile(run / cues, OUT / f"{name}.txt")
        (run / STAMP).write_text(build, encoding="utf-8")

    if not only or "presets" in only:
        print("=== presets: render_presets.py", flush=True)
        presets = wav_dir / "presets"
        result = subprocess.run([sys.executable, str(DEMO / "render_presets.py"), vst, str(presets)])
        if result.returncode != 0:
            return 1
        for wav in sorted(presets.glob("*.wav")):
            to_mp3(wav, OUT / "presets" / f"{wav.stem}.mp3")
        (presets / STAMP).write_text(build, encoding="utf-8")

    write_index()
    if "--zip" in sys.argv:
        archive = wav_dir / f"NeonSynth-demos-v{version()}-wav.zip"
        # Every master in the WAV folder, so a partial re-render (--only) still packs the full set,
        # but only if every one is there and came from this same plug-in build.
        folders = [(wav_dir / name, master) for name, _, _, _, master, _, _ in DEMOS] + [(wav_dir / "presets", None)]
        stale = [f.name for f, master in folders
                 if not (f / STAMP).is_file() or (f / STAMP).read_text(encoding="utf-8") != build
                 or (master and not (f / master).is_file())]
        from render_presets import categories, slug
        clips = [wav_dir / "presets" / f"{i:03d}-{slug(n)}.wav" for i, n in enumerate(categories(), 1)]
        if any(not clip.is_file() for clip in clips) and "presets" not in stale:
            stale.append("presets")
        if stale:
            print(f"no zip: {', '.join(stale)} missing or rendered by another build; re-render them "
                  f"(--only {' '.join(stale)}) with this plug-in first", file=sys.stderr)
            return 1
        packed = [(wav_dir / name / master, f"{name}.wav") for name, _, _, _, master, _, _ in DEMOS]
        packed += [(clip, f"presets/{clip.name}") for clip in clips]
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            for path, inside in packed:
                z.write(path, inside)
        print(f"wrote {archive}")
    return 0


def write_index() -> None:
    """demos/README.md from what is in demos/ now, so a partial re-render keeps the rest listed."""
    lines = [
        "# NeonSynth demos",
        "",
        f"Rendered from NeonSynth v{version()} by `python docs/demo/render_all.py path/to/NeonSynth.vst3`;",
        "do not edit by hand. Each piece is a 128 kbps MP3 made by the script named beside it, from the",
        "VST3 alone (no other instruments or effects). The full-quality 24-bit WAVs are attached to the",
        "release on GitHub. A cue list (.txt) gives the start time of each part where the piece has parts.",
        "",
        "## Pieces",
        "",
        "| Listen | Length | Script | What it is |",
        "|---|---|---|---|",
    ]
    for name, title, script, _, _, cues, about in DEMOS:
        mp3 = OUT / f"{name}.mp3"
        if not mp3.exists():
            continue
        cue = f" ([cues]({name}.txt))" if cues and (OUT / f"{name}.txt").exists() else ""
        lines.append(f"| [{title}]({name}.mp3){cue} | {length(seconds(mp3))} | "
                     f"[{script}](../docs/demo/{script}) | {about} |")
    lines += [
        "",
        "## Factory presets",
        "",
        "One clip per preset, numbered as in the preset menu, played with a phrase that suits its",
        "category ([render_presets.py](../docs/demo/render_presets.py) says which). Each clip is",
        "normalised to -1 dBFS, so the clips are equally loud side by side.",
        "",
        "| # | Preset | Category | Length |",
        "|---|---|---|---|",
    ]
    sys.path.insert(0, str(DEMO))
    from render_presets import categories, slug
    names = {slug(n): (n, kind) for n, kind in categories().items()}
    for mp3 in sorted((OUT / "presets").glob("*.mp3")):
        number, _, rest = mp3.stem.partition("-")
        name, kind = names.get(rest, (rest, ""))
        lines.append(f"| {int(number)} | [{name}](presets/{mp3.name}) | {kind} | "
                     f"{length(seconds(mp3))} |")
    (OUT / "README.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
