# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Makes the site's teaser, docs/demo/neonsynth.mp4 (v1.18.3): from one held waveform to a piece.

Everything seen is the synth's own window and everything heard is the synth. UiFilm
(tests/UiFilm.cpp) plays the timeline below through one instance and films its window, a frame
for every 1/30 s of sound rendered. The drums, bass and pad are more instances of the same
synth, rendered without a window; here they are only levelled and added up. This script moves
the camera, writes the captions and draws the end card.

    cmake --build build --target UiFilm
    xvfb-run -a -s "-screen 0 1600x1200x24" python docs/demo/teaser.py \
        build/UiFilm_artefacts/Release/UiFilm [out.mp4] [--work DIR] [--still SECONDS ...]

--still writes PNGs of those moments to the work folder and no video, to look at the framing.
Needs numpy, Pillow, ffmpeg and, on Linux, an X display. About three minutes.
"""
import argparse
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
FPS, SR = 30, 48000
W, H = 1920, 1080
WINDOW = (1280, 860)          # the editor at 100%
BEAT = 0.5                    # 120 BPM
LENGTH = 42.0
CARD_AT = 38.0                # the end card fades in here, over the last chord's tail
BAND = 190                    # height of the caption band
BACKGROUND = (3, 9, 7)
PHOSPHOR, CYAN, DIM = (200, 255, 230), (25, 230, 255), (128, 178, 160)

# Programs, 0-based (the manual's factory bank table)
BEATER_KICK, TUNED_SNARE, CLOSED_HAT, DRIVE_SUB, HALL_PAD = 156, 157, 12, 104, 46

CHORDS = [[57, 60, 64, 67], [53, 57, 60, 64], [55, 60, 64, 67], [55, 59, 62, 67]]   # Am7, Fmaj7, C, G
ROOTS = [33, 29, 36, 31]
DROP, STOP = 16.0, 38.0       # where the arpeggio and the band come in and stop

# (start, title, line under it); an empty title takes the band away
CAPTIONS = [
    (0.0, "START WITH ONE WAVEFORM", "sine, triangle, square, sawtooth: one held note"),
    (4.0, "CUT IT. FOLD IT.", "CHOP and FOLD reshape every cycle, and you see it happen"),
    (8.0, "RING IT. BEND IT WITH FM.", "new partials appear in the spectrum as you turn the knob"),
    (12.0, "SCULPT IT", "a resonant filter, drawn where it works"),
    (16.0, "HOLD A CHORD. THE PATTERN PLAYS IT.", "new in v1.18.3: the arpeggiator"),
    (24.0, "SEE THE C++ BEHIND THE KNOB", "live values, in the lines that make the sound"),
    (28.0, "GIVE IT SPACE", "chorus, echo and reverb"),
    (32.0, "", ""),
]
# (time, x, y, width in window units): where the camera has arrived. The
# view's height follows from the width; None = the whole window, filling the frame.
SHOTS = [
    (0.0, 0, 222, 600), (4.0, 0, 212, 640), (5.2, 0, 205, 900), (8.0, 0, 205, 900),
    (9.0, 0, 85, 1160), (12.0, 0, 85, 1160), (13.0, 420, 85, 860), (16.0, 420, 85, 860),
    (16.6, 640, 560, 636), (18.0, 640, 560, 636), (19.0, 0, 262, 1280), (24.0, 0, 262, 1280),
    (24.8, 424, 88, 536), (28.0, 424, 88, 536), (28.8, 416, 300, 860), (32.0, 416, 300, 860),
    (33.2, None, None, None), (LENGTH, None, None, None),
]


def ease(x: float) -> float:
    x = min(1.0, max(0.0, x))
    return x * x * (3.0 - 2.0 * x)


class Timeline:
    """Events for UiFilm, collected in any order."""

    def __init__(self):
        self.events = []

    def add(self, at: float, *words):
        self.events.append((round(at, 6), len(self.events), " ".join(str(w) for w in words)))

    def set(self, at: float, **values):
        for name, value in values.items():
            self.add(at, "set", name, value)

    def ramp(self, start: float, end: float, name: str, a: float, b: float, how: str = "set", log: bool = False):
        n = max(1, round((end - start) * FPS))
        for i in range(n + 1):
            x = ease(i / n)
            value = a * (b / a) ** x if log else a + (b - a) * x
            self.add(start + i / FPS, how, name, f"{value:.5f}")

    def note(self, at: float, length: float, note: int, velocity: int):
        self.add(at, "on", note, velocity)
        self.add(at + length, "off", note)

    def write(self, path: Path):
        # Within one moment: settings first, then note-offs, then note-ons.
        order = {"off": 1, "on": 2}
        events = sorted(self.events, key=lambda e: (e[0], order.get(e[2].split()[0], 0), e[1]))
        path.write_text(f"length {LENGTH}\n" + "".join(f"{t:.6f} {words}\n" for t, _, words in events), encoding="utf-8")


def lead() -> Timeline:
    """The instance on screen: one note from 0 to 16 s, then the arpeggio."""
    t = Timeline()
    t.set(0, waveform=0, seqOn=0, seqSync=0, seqTempo=120, seqRate=1, cutoff=20000, filterRes=0, attack=0.25,
          decay=0.4, sustain=0.9, release=0.25, gain=-9, width=0.6, foldDrive=5)
    t.note(0.0, 15.9, 45, 100)
    for i in (1, 2, 3):
        t.set(i * 1.0, waveform=i)
    t.ramp(4.1, 5.9, "chopOvertone", 0, 130)
    t.ramp(6.0, 7.8, "foldMix", 0, 85)
    t.add(8.0, "click", "spectrumButton")
    t.add(8.0, "click", "ringTabButton")
    t.ramp(8.0, 8.6, "chopOvertone", 130, 0)
    t.ramp(8.0, 8.6, "foldMix", 85, 0)
    t.set(8.0, ringRatio=2.76)
    t.ramp(8.6, 9.9, "ringMix", 0, 70)
    t.ramp(10.0, 11.6, "fmIndex", 0, 4.5)
    t.set(12.0, filterRes=72, filterDrive=25)
    t.ramp(12.0, 14.0, "cutoff", 12000, 140, log=True)
    t.ramp(14.0, 15.8, "cutoff", 140, 9000, log=True)

    # The arpeggio: a plucked sawtooth, its filter closing on every note
    t.add(DROP, "click", "sourceTabButton")
    t.set(DROP, ringMix=0, fmIndex=0, foldMix=22, foldDrive=2.5, attack=0.002, decay=0.35, sustain=0.25, release=0.35,
          cutoff=1100, filterRes=38, filterDrive=20, filterEnvAmt=2.6, filterDecay=0.16, filterSustain=0.1,
          arp=3, arpOct=2, seqGate=0.6, gain=-4, echoSync=1, echoDivision=4, echoFeedback=45, reverbSize=65)
    held: list[int] = []
    for bar in range(12):              # only the keys that change move, just before the bar, so the arpeggio runs on
        chord = CHORDS[bar % 4] if bar < 11 else []
        at = DROP + bar * 4 * BEAT - (0.002 if bar and chord else 0)
        for note in chord:
            if note not in held:
                t.add(at, "on", note, 100)
        for note in held:
            if note not in chord:
                t.add(at + 0.001, "off", note)
        held = chord
    t.ramp(24.3, 26.2, "cutoff", 1100, 4200, "turn", log=True)
    t.ramp(26.2, 27.8, "cutoff", 4200, 1700, "turn", log=True)
    t.add(28.0, "closepanel")
    t.add(28.0, "key", 3)
    t.ramp(28.6, 29.8, "chorusMix", 0, 45)
    t.ramp(29.2, 30.6, "echoMix", 0, 40)
    t.ramp(30.2, 31.8, "reverbMix", 0, 35)
    t.add(32.0, "key", 1)
    t.ramp(32.0, 36.0, "cutoff", 1700, 5200, log=True)
    t.ramp(33.0, 36.0, "foldMix", 22, 55)
    return t


def backing() -> dict[str, tuple[Timeline, float]]:
    """The other instances: name -> (timeline, level in dB)."""
    parts = {}

    def part(name, program, level, **settings):
        t = Timeline()
        t.add(0, "preset", program)
        t.set(0, seqOn=0, **settings)
        parts[name] = (t, level)
        return t

    kick = part("kick", BEATER_KICK, 1.5)
    beats = [4 + i * 2 * BEAT for i in range(8)] + [12 + i * BEAT for i in range(4)] \
        + [DROP + i * BEAT for i in range(round((STOP - DROP) / BEAT))]
    for at in beats:
        kick.note(at, 0.2, 36, 110)
    kick.note(STOP, 0.2, 36, 120)

    snare = part("snare", TUNED_SNARE, 1.0)
    for i in range(round((STOP - DROP) / (2 * BEAT))):
        snare.note(DROP + BEAT + i * 2 * BEAT, 0.15, 50, 105)
    for i in range(12):                                           # the roll into the drop
        snare.note(14.5 + i * BEAT / 4, 0.08, 50, 30 + 7 * i)

    hat = part("hat", CLOSED_HAT, -7.0)
    for i in range(round((STOP - 8) / (BEAT / 2))):
        if not 14 <= 8 + i * BEAT / 2 < DROP:
            hat.note(8 + i * BEAT / 2, 0.05, 60, 95 if i % 2 else 55)

    bass = part("bass", DRIVE_SUB, -12.0)
    pad = part("pad", HALL_PAD, -9.0)
    for bar in range(11):
        at = DROP + bar * 4 * BEAT
        for step in (0, 3, 6, 8, 11, 14):
            bass.note(at + step * BEAT / 4, 0.2, ROOTS[bar % 4], 105)
        for note in CHORDS[bar % 4]:
            pad.note(at, 4 * BEAT - 0.05, note, 80)
    return parts


# ------------------------------------------------------------------------------------- picture
def view(at: float) -> tuple[float, float, float, float]:
    """The part of the window in the picture at a time: x, y, width and the caption band's height."""
    def resolve(shot):
        _, x, y, w = shot
        if w is None:
            whole = WINDOW[1] * W / H
            return ((WINDOW[0] - whole) / 2, 0.0, whole, 0.0)
        return (x, y, w, BAND)
    for a, b in zip(SHOTS, SHOTS[1:]):
        if a[0] <= at < b[0]:
            x = ease((at - a[0]) / (b[0] - a[0]))
            return tuple(p + (q - p) * x for p, q in zip(resolve(a), resolve(b)))
    return resolve(SHOTS[-1])


def camera(at: float):
    """view() as UiFilm's camera: the whole units it covers, inside the window, and the scale."""
    x, y, w, band = view(at)
    h = w * (H - band) / W
    left, top = max(0, int(x)), max(0, int(y))
    right, bottom = min(WINDOW[0], int(x + w) + 2), min(WINDOW[1], int(y + h) + 2)
    return left, top, right - left, bottom - top, round(W / w, 4)


def font(name: str, size: int):
    return ImageFont.truetype(str(ROOT / "fonts" / name), size)


def caption(title: str, line: str) -> Image.Image:
    image = Image.new("RGB", (W, BAND), BACKGROUND)
    draw = ImageDraw.Draw(image)
    draw.line((0, 0, W, 0), fill=(18, 92, 84), width=3)
    draw.text((64, 18), title, font=font("VT323-Regular.ttf", 100), fill=PHOSPHOR)
    draw.text((66, 122), line, font=font("IBMPlexMono-Regular.ttf", 36), fill=DIM)
    return image


def end_card() -> Image.Image:
    card = Image.new("RGB", (W, H), BACKGROUND)
    icon = Image.open(ROOT / "icon.png").convert("RGB").resize((330, 330), Image.LANCZOS)
    mask = Image.new("L", (1320, 1320), 0)
    ImageDraw.Draw(mask).ellipse((52, 52, 1268, 1268), fill=255)
    mask = mask.resize((330, 330), Image.LANCZOS)
    name = font("VT323-Regular.ttf", 270)
    width = ImageDraw.Draw(card).textlength("NEONSYNTH", font=name)
    left = (W - (330 + 50 + width)) / 2
    glow = Image.new("RGB", (W // 4, H // 4), (0, 0, 0))
    ImageDraw.Draw(glow).text(((left + 380) / 4, 215 / 4), "NEONSYNTH", font=font("VT323-Regular.ttf", 67), fill=(20, 110, 78))
    glow = glow.filter(ImageFilter.GaussianBlur(7)).resize((W, H), Image.BICUBIC)
    card = Image.fromarray(np.minimum(np.asarray(card, dtype=np.uint16) + np.asarray(glow), 255).astype(np.uint8))
    draw = ImageDraw.Draw(card)
    card.paste(icon, (round(left), 230), mask)
    draw.text((left + 380, 215), "NEONSYNTH", font=name, fill=PHOSPHOR)
    centred = [(610, "Hear a waveform. See it. Shape it.", "IBMPlexMono-SemiBold.ttf", 56, PHOSPHOR),
               (710, "Free and open source. VST3 and Standalone for Windows.", "IBMPlexMono-Regular.ttf", 42, DIM),
               (830, "kv244.github.io/NeonSynth", "IBMPlexMono-SemiBold.ttf", 60, CYAN),
               (980, "Every sound in this video is NeonSynth", "IBMPlexMono-Regular.ttf", 32, DIM)]
    for y, text, face, size, colour in centred:
        f = font(face, size)
        draw.text(((W - draw.textlength(text, font=f)) / 2, y), text, font=f, fill=colour)
    return card


class Painter:
    def __init__(self):
        self.captions = [(at, caption(title, line) if title else None) for at, title, line in CAPTIONS]
        self.card = end_card()

    def paint(self, at: float, area, window: Image.Image) -> Image.Image:
        x, y, w, band = view(at)
        scale = window.width / area[2]
        unit = w / W                                   # window units per picture pixel
        height = H - round(band)
        shown = window.transform((W, height), Image.AFFINE,
                                 (unit * scale, 0, (x - area[0]) * scale, 0, unit * scale, (y - area[1]) * scale),
                                 resample=Image.BICUBIC, fillcolor=BACKGROUND)
        picture = Image.new("RGB", (W, H), BACKGROUND)
        picture.paste(shown, (0, 0))
        if band > 0:
            i = max(k for k, (start, _) in enumerate(self.captions) if start <= at)
            now, before = self.captions[i][1], self.captions[i - 1][1] if i else None
            text = now if now is not None else before
            fresh = (at - self.captions[i][0]) / 0.25
            if now is not None and before is not None and fresh < 1:
                text = Image.blend(before, now, ease(fresh))
            picture.paste(text, (0, height))
        if at >= CARD_AT:
            picture = Image.blend(picture, self.card, ease((at - CARD_AT) / 0.8))
        if at > LENGTH - 0.5:
            picture = Image.blend(picture, Image.new("RGB", (W, H)), ease((at - (LENGTH - 0.5)) / 0.45))
        return picture


# --------------------------------------------------------------------------------------- sound
def read_wav(path: Path) -> np.ndarray:
    with wave.open(str(path)) as f:
        raw = np.frombuffer(f.readframes(f.getnframes()), dtype=np.uint8).reshape(-1, 2, 3)
    top = raw[:, :, 2].astype(np.int8).astype(np.int32)
    return ((top << 16) | (raw[:, :, 1].astype(np.int32) << 8) | raw[:, :, 0]).astype(np.float32) / 2 ** 23


def write_wav(path: Path, audio: np.ndarray):
    with wave.open(str(path), "wb") as f:
        f.setnchannels(2)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes((np.clip(audio, -1, 1) * 32767).astype("<i2").tobytes())


def main() -> int:
    ap = argparse.ArgumentParser(description="The site's teaser video")
    ap.add_argument("uifilm", type=Path)
    ap.add_argument("out", type=Path, nargs="?", default=ROOT / "docs" / "demo" / "neonsynth.mp4")
    ap.add_argument("--work", type=Path, default=ROOT / "build" / "teaser")
    ap.add_argument("--still", type=float, nargs="+", default=[])
    args = ap.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    tool = str(args.uifilm.resolve())

    # The band first: quick, and a mistake in it stops here.
    mix = np.zeros((round(LENGTH * SR), 2), dtype=np.float32)
    for name, (timeline, level) in backing().items():
        timeline.write(work / f"{name}.txt")
        subprocess.run([tool, work / f"{name}.txt", work / f"{name}.wav"], check=True)
        mix += read_wav(work / f"{name}.wav") * 10 ** (level / 20)

    screen = lead()
    frames = round(LENGTH * FPS)
    stills = {round(s * FPS) for s in args.still}
    areas = [camera(k / FPS) for k in range(frames)]
    for k, area in enumerate(areas):
        screen.add(k / FPS, "cam", *area)
    screen.write(work / "lead.txt")

    encoder = None
    if not stills:
        encoder = subprocess.Popen(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                                    "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-preset", "medium", "-crf", "20",
                                    "-pix_fmt", "yuv420p", str(work / "picture.mp4")], stdin=subprocess.PIPE)
    painter = Painter()
    film = subprocess.Popen([tool, work / "lead.txt", work / "lead.wav", "--frames"], stdout=subprocess.PIPE)
    for k in range(frames):
        header = film.stdout.readline().split()
        if len(header) != 6:
            print(f"UiFilm stopped at frame {k}", file=sys.stderr)
            return 1
        x, y, w, h, pw, ph = map(int, header)
        pixels = film.stdout.read(pw * ph * 3)
        if stills and k not in stills:
            continue
        picture = painter.paint(k / FPS, (x, y, w, h), Image.frombytes("RGB", (pw, ph), pixels))
        if encoder is not None:
            encoder.stdin.write(picture.tobytes())
        else:
            picture.save(work / f"still-{k / FPS:05.1f}.png")
    if film.wait() != 0:
        return 1

    mix += read_wav(work / "lead.wav")
    fade = np.clip((LENGTH - np.arange(len(mix)) / SR) / 1.5, 0, 1)[:, None]
    mix *= fade * (10 ** (-1.5 / 20) / np.abs(mix).max())
    write_wav(work / "mix.wav", mix)
    if encoder is None:
        return 0
    encoder.stdin.close()
    if encoder.wait() != 0:
        return 1
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", work / "picture.mp4", "-i", work / "mix.wav", "-c:v", "copy",
                    "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", "-shortest", args.out], check=True)
    print(f"wrote {args.out} ({args.out.stat().st_size / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
