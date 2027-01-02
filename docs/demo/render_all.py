# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Renders every demo in docs/demo at full length and fills demos/ (v1.17.2).

demos/ holds what the GitHub page plays: a 128 kbps MP3 of each demo piece, its cue list where
the script writes one, a clip of every factory preset in demos/presets/, the limits presets'
one-shots in demos/samples/ (mono FLAC, to LOAD as a Sample or Granular source; v1.18.2), the
recordings made for Granular in demos/samples/grains/ (v1.18.4), a musical
clip of each limits preset in demos/limits/ (the page's "At the limits" section; v1.18.2), and
README.md, the index (written here, with each clip's length and the script that makes it). The full-quality
24-bit WAVs stay out of git: they are left in the WAV folder, and --zip packs them into one zip.
.github/workflows/demo-wavs.yml runs this with --zip for each release and attaches the zip to it.

    python docs/demo/render_all.py path/to/NeonSynth.vst3 [--wav-dir DIR] [--only NAME ...] [--zip]

--wav-dir   where the scripts write their WAVs, stems and reports (default build/demo-wav)
--only      renders only the named demos (the names in DEMOS below, "presets", "samples",
            "grains" for samples/grains/ alone, or "limits")
--zip       also packs the master WAVs, the preset WAVs and the limits clips into NeonSynth-demos-v<version>-wav.zip

About 15 minutes. Needs the Python test requirements (numpy, mido, pedalboard).
"""
import hashlib
import io
import os
import re
import stat
import shutil
import subprocess
import sys
import time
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
     "The first demo piece: six parts, one VST3 instance each, from a Random-source bass to a granular cloud"),
    ("chord-demo", "One finger, many harmonies", "chord_demo.py",
     ["{vst}", "{run}/chord-demo.wav"], "chord-demo.wav", "chord-demo.txt",
     "The same four keys through five CHORD settings, from single notes to Diatonic in C major and C Dorian"),
    ("arp-demo", "The keys give the pitches", "arp_demo.py",
     ["{vst}", "{run}/arp-demo.wav"], "arp-demo.wav", "arp-demo.txt",
     "The arpeggiator: its six orders, two and four octaves, CHORD from one key, slides, chance and HOLD adding up (v1.18.3)"),
    ("movement-demo", "Movement, pressure and chords", "movement_demo.py",
     ["{vst}", "{run}/movement-demo.wav"], "movement-demo.wav", "movement-demo.txt",
     "Six A/B passes: grain spread, grain freeze, aftertouch, CHORD STEPS, LFO FEEDBACK, reverb and echo"),
    ("granular-demo", "What only grains can do", "granular_demo.py",
     ["{vst}", "{run}/granular-demo.wav"], "granular-demo.wav", "granular-demo.txt",
     "Five recordings, each with Source Sample and then Granular: speech slowed without going lower, a drum chord in one tempo, a tune turned into its own chord, a bell held at the strike, POS as a tone control (v1.18.4)"),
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
    ("ringtone", "Ringtone", "ringtone.py",
     ["{vst}", "{run}/ringtone.wav"], "ringtone.wav", None,
     "Four seconds for a phone: nine parts, the last a grain cloud made from the ringtone's own hook"),
    ("alarm", "Phone alarm", "alarm.py",
     ["{vst}", "{run}/alarm.wav"], "alarm.wav", None,
     "Twenty-four seconds for a phone: a pure sine beep that gains overtones, folds and company until you get up"),
]


def version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    return re.search(r"project\(NeonSynth VERSION ([0-9.]+)", text).group(1)


# The recordings grain_sources.py writes: ROOT, and the quickest way to hear what each is for.
GRAINS = {
    "talking-machine-C3": ("C3 (48)", "POS 0%, SCAN +0.20x: five times slower, no lower. SCAN 0, POS 30%: a choir on the \"o\""),
    "drum-bar-120-C4": ("C4 (60)", "POS 0%, SCAN +1.00x, SIZE 35 ms, DENS 120, SPRAY 0%: hold a triad, three pitches in one tempo"),
    "rising-notes-C4": ("C4 (60)", "SCAN 0, POS 44%, SIZE 220 ms: hold one key and raise SPRAY to 100%, and the tune becomes a chord"),
    "struck-bell-C4": ("C4 (60)", "SCAN 0, POS 1%: the strike, held. POS 90%, SCAN -1.00x: from the ring back to the strike"),
    "harmonic-ladder-C3": ("C3 (48)", "SCAN 0, SPRAY 1%: POS is a tone control, from 1 harmonic to 32"),
}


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


def to_mp3(wav: Path, mp3: Path) -> bool:
    """128 kbps MP3, the rate the page's other clips use (about 1 MB a minute).

    Encoded in memory first, so a file that cannot be written (open in a player, Explorer's
    preview pane, a sync client or a virus scan on Windows) is retried for a few seconds and
    then reported, not a traceback that throws away the rest of the run. False if not written.
    """
    with AudioFile(str(wav)) as f:
        audio, rate = f.read(f.frames), f.samplerate
    buffer = io.BytesIO()
    with AudioFile(buffer, "w", rate, audio.shape[0], format="mp3", quality="128K") as f:
        f.write(audio)
    data = buffer.getvalue()
    mp3.parent.mkdir(parents=True, exist_ok=True)
    for attempt in range(5):
        try:
            if mp3.exists() and not os.access(mp3, os.W_OK):
                mp3.chmod(mp3.stat().st_mode | stat.S_IWRITE)   # read-only attribute
            mp3.write_bytes(data)
            return True
        except OSError as error:
            last = error
            time.sleep(1.0 + attempt)
    print(f"could not write {mp3}: {last}\n  close whatever has it open (a player, Explorer's "
          f"preview pane, a sync client) and re-run", file=sys.stderr)
    return False


def preset_names(vst: str) -> list:
    """The plug-in's program list, as render_presets.py sees it."""
    import pedalboard
    from render_presets import plugin_path
    return list(pedalboard.load_plugin(plugin_path(vst)).parameters["program"].valid_values)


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

    # A plug-in built before the checkout's last preset change renders the wrong bank (and the
    # zip check would refuse it after 15 minutes of rendering): stop now and say so.
    sys.path.insert(0, str(DEMO))
    from render_presets import categories
    plugin_has, source_has = preset_names(vst), list(categories())
    if plugin_has != source_has:
        extra = [n for n in source_has if n not in plugin_has]
        print(f"{vst} has {len(plugin_has)} factory presets, src/state/FactoryPresets.h has "
              f"{len(source_has)}" + (f" (missing: {', '.join(extra)})" if extra else "") +
              ".\nThis plug-in was built from another version: rebuild it from this checkout "
              "(cmake --build build --config Release) and pass the new build's VST3.", file=sys.stderr)
        return 1
    failed = []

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
        if not to_mp3(run / master, OUT / f"{name}.mp3"):
            failed.append(f"{name}.mp3")
            cues = None   # keep the old cue list with the old MP3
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
            if not to_mp3(wav, OUT / "presets" / f"{wav.stem}.mp3"):
                failed.append(f"presets/{wav.stem}.mp3")
        (presets / STAMP).write_text(build, encoding="utf-8")

    if not only or "samples" in only:
        # Lossless and small (mono, about 0.7 MB each), so the files themselves go in git: a sample
        # to load should not be an MP3.
        print("=== samples: render_one_shots.py", flush=True)
        result = subprocess.run([sys.executable, str(DEMO / "render_one_shots.py"), vst, str(OUT / "samples")])
        if result.returncode != 0:
            return 1
    if not only or "samples" in only or "grains" in only:
        print("=== grains: grain_sources.py", flush=True)
        result = subprocess.run([sys.executable, str(DEMO / "grain_sources.py"), vst, str(OUT / "samples" / "grains")])
        if result.returncode != 0:
            return 1
        print("=== grain presets: grain_presets.py", flush=True)
        result = subprocess.run([sys.executable, str(DEMO / "grain_presets.py"), vst,
                                 str(OUT / "samples" / "grains" / "presets")])
        if result.returncode != 0:
            return 1

    if not only or "limits" in only:
        print("=== limits: render_limits.py", flush=True)
        limits = wav_dir / "limits"
        result = subprocess.run([sys.executable, str(DEMO / "render_limits.py"), vst, str(limits)])
        if result.returncode != 0:
            return 1
        for wav in sorted(limits.glob("*.wav")):
            if not to_mp3(wav, OUT / "limits" / f"{wav.stem}.mp3"):
                failed.append(f"limits/{wav.stem}.mp3")
        (limits / STAMP).write_text(build, encoding="utf-8")

    write_index(set(failed))
    if "--zip" in sys.argv:
        archive = wav_dir / f"NeonSynth-demos-v{version()}-wav.zip"
        # Every master in the WAV folder, so a partial re-render (--only) still packs the full set,
        # but only if every one is there and came from this same plug-in build.
        folders = [(wav_dir / name, master) for name, _, _, _, master, _, _ in DEMOS] + [(wav_dir / "presets", None),
                                                                                         (wav_dir / "limits", None)]
        stale = [f.name for f, master in folders
                 if not (f / STAMP).is_file() or (f / STAMP).read_text(encoding="utf-8") != build
                 or (master and not (f / master).is_file())]
        from render_presets import categories, slug
        clips = [wav_dir / "presets" / f"{i:03d}-{slug(n)}.wav" for i, n in enumerate(categories(), 1)]
        absent = [clip.name for clip in clips if not clip.is_file()]
        if absent and "presets" not in stale:
            stale.append("presets")
        from render_limits import FIRST, PHRASES
        limit_clips = [wav_dir / "limits" / f"{i}-{slug(n)}.wav" for i, n in enumerate(PHRASES, FIRST + 1)]
        absent_limits = [clip.name for clip in limit_clips if not clip.is_file()]
        if absent_limits and "limits" not in stale:
            stale.append("limits")
        absent += absent_limits
        if stale:
            print(f"no zip: {', '.join(stale)} missing or rendered by another build; re-render them "
                  f"(--only {' '.join(stale)}) with this plug-in first", file=sys.stderr)
            if absent:
                print(f"  clips missing: {', '.join(absent)}", file=sys.stderr)
            return 1
        packed = [(wav_dir / name / master, f"{name}.wav") for name, _, _, _, master, _, _ in DEMOS]
        packed += [(clip, f"presets/{clip.name}") for clip in clips]
        packed += [(clip, f"limits/{clip.name}") for clip in limit_clips]
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            for path, inside in packed:
                z.write(path, inside)
        print(f"wrote {archive}")
    if failed:
        print(f"{len(failed)} MP3s in demos/ not written: {', '.join(failed)}", file=sys.stderr)
        return 1
    return 0


def write_index(failed: set = frozenset()) -> None:
    """demos/README.md from what is in demos/ now, so a partial re-render keeps the rest listed.

    MP3s that could not be written (failed, paths relative to demos/) are not opened again,
    since a lock that refused the write may refuse the read too; their length shows as "?".
    """
    def clip_length(mp3: Path) -> str:
        return "?" if mp3.relative_to(OUT).as_posix() in failed else length(seconds(mp3))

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
        lines.append(f"| [{title}]({name}.mp3){cue} | {clip_length(mp3)} | "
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
                     f"{clip_length(mp3)} |")
    lines += [
        "",
        "## At the limits",
        "",
        "The limits presets (125 to 136 in the preset menu), each played the way it is meant to be heard: a phrase",
        "written for it, or its own sequence, then its tail ([render_limits.py](../docs/demo/render_limits.py)).",
        "These are the clips on the GitHub page. Normalised to -1 dBFS like the preset clips.",
        "",
        "| # | Preset | Length |",
        "|---|---|---|",
    ]
    for mp3 in sorted((OUT / "limits").glob("*.mp3")):
        number, _, rest = mp3.stem.partition("-")
        lines.append(f"| {int(number)} | [{names.get(rest, (rest, ''))[0]}](limits/{mp3.name}) | {clip_length(mp3)} |")
    lines += [
        "",
        "## Samples to load",
        "",
        "The limits presets (programs 124 to 135) as one-shots to use as a source: each plays one held",
        "C4 (MIDI 60), dry (no echo, reverb or sequencer), as mono 24-bit FLAC normalised to -1 dBFS",
        "([render_one_shots.py](../docs/demo/render_one_shots.py)). Click LOAD (or drag the file onto",
        "the window), choose Source Sample or Granular, and set ROOT to C4 (60) so it plays in tune.",
        "Seven of them hold the preset's chord on C, so set CHORD Off when you play them back.",
        "",
        "| # | Sample | Best as | Length |",
        "|---|---|---|---|",
    ]
    best = {"event-horizon": "Granular", "tuned-cloud-cathedral": "Granular", "clangor-choir": "Granular",
            "comb-nebula": "Granular or Sample", "total-signal-path": "Granular", "inharmonic-bell-garden": "Sample (a bell)"}
    for flac in sorted((OUT / "samples").glob("*.flac")):
        number, _, rest = flac.stem.partition("-")
        key = rest.removesuffix("-C4")
        name = names.get(key, (key, ""))[0]
        lines.append(f"| {int(number)} | [{name}](samples/{flac.name}) | {best.get(key, 'Sample or Granular')} | "
                     f"{length(seconds(flac))} |")
    lines += [
        "",
        "## Recordings made for grains",
        "",
        "Five files for Source Granular, each built so that one thing grains can do, and sample playback",
        "cannot, is easy to hear ([grain_sources.py](../docs/demo/grain_sources.py)); the piece",
        "[What only grains can do](granular-demo.mp3) plays them. Mono 24-bit FLAC, -1 dBFS. Set ROOT as",
        "shown. The full settings are in the user manual, under \"Five things only grains can do\".",
        "",
        "| Recording | ROOT | Length | Try |",
        "|---|---|---|---|",
    ]
    for stem, (root, hint) in GRAINS.items():
        flac = OUT / "samples" / "grains" / f"{stem}.flac"
        if flac.exists():
            lines.append(f"| [{stem}](samples/grains/{flac.name}) | {root} | {seconds(flac):.1f} s | {hint} |")
    presets = sorted((OUT / "samples" / "grains" / "presets").glob("*.neonpreset"))
    if presets:
        lines += [
            "",
            "As presets, with the recording and the settings inside ([grain_presets.py](../docs/demo/grain_presets.py)):",
            "download one and choose **Load a preset file...** in the preset menu, or copy it to",
            "Documents/NeonSynth/Presets.",
            "",
            *(f"- [{p.stem}](samples/grains/presets/{p.name.replace(' ', '%20')})" for p in presets),
        ]
    (OUT / "README.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
