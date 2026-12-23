#!/usr/bin/env python3
"""NeonSynth kosmische suite: writes a 5-track MIDI file and can render it through NeonSynth.vst3.

    python docs/demo/kosmische_suite.py                         # writes NeonSynth-Kosmische-Suite.mid (no dependencies)
    python docs/demo/kosmische_suite.py --list-params [VST3]      # prints the plugin's parameter names (needs pedalboard)
    python docs/demo/kosmische_suite.py --render [VST3]           # renders one WAV per track plus a mix (needs pedalboard, numpy)

VST3 is the path to NeonSynth.vst3 (the bundle folder or, on Windows, the binary inside it); if left out,
the default install path below is used. Example: "C:/Program Files/Common Files/VST3/NeonSynth.vst3".
Rendering is untested here: set each track's sound in TRACK_PARAMS using the names --list-params prints.

Structure: a 96-bar piece at 118 BPM in A minor. build() turns a fixed random seed and a chord
cycle into note lists (start tick, length in ticks, MIDI note, velocity) for five tracks; the same
notes go to a Format 1 MIDI file and, with --render, to one NeonSynth instance per track. Output
files are written to the current folder.
"""
import argparse, os, random, struct, sys

# Default plug-in path (Windows inner binary), used when --render or --list-params is given with no path.
VST3 = r"C:\Program Files\Common Files\VST3\NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3"

# Tempo, ticks per quarter note, length in bars, random seed (fixed, so every run writes the same file).
BPM, PPQ, BARS, SEED = 118, 480, 96, 7
# Ticks in one 4/4 bar, and in one sixteenth note.
BAR, S16 = PPQ * 4, PPQ // 4

# Chord cycle in A minor, four bars each: Am9, Fmaj7, Cmaj7, Em7/G.
# root = bass note, pad = held chord tones, arp = the four notes the sequencer arpeggiates.
CHORDS = [
    dict(root=45, pad=[57, 60, 64, 67, 71], arp=[57, 60, 64, 67]),
    dict(root=41, pad=[53, 57, 60, 64, 67], arp=[53, 57, 60, 64]),
    dict(root=48, pad=[55, 59, 60, 64, 67], arp=[55, 59, 64, 67]),
    dict(root=43, pad=[55, 59, 62, 64, 67], arp=[55, 59, 62, 67]),
]
# Lead melody notes (A natural minor pentatonic-ish, from A4); the phrases below index into this list.
LEAD_SCALE = [69, 71, 72, 74, 76, 79, 81]
# Order in which the sequencer steps through the 4 arp notes, over 8 sixteenths.
ARP_PATTERN = [0, 1, 2, 3, 2, 1, 2, 3]
# Lead phrases as (start in sixteenths, length in sixteenths, index into LEAD_SCALE).
PHRASE_A = [(0, 6, 0), (6, 4, 2), (10, 6, 4), (16, 10, 3), (26, 6, 1), (32, 16, 4)]
PHRASE_B = [(0, 8, 4), (8, 4, 5), (12, 8, 3), (20, 12, 2), (32, 16, 0)]
# General MIDI drum numbers used for the percussion track: kick, four descending toms, and a tom as snare.
KICK, FILL_TOMS, SNARE_TOM = 36, [50, 48, 45, 43], 38

# Track name, MIDI channel. Fill in plugin parameter names and values from --list-params.
TRACKS = ["SEQUENCER - Sawtooth arp", "PAD - Chorused Strings", "BASS DRONE", "LEAD - Bells",
          "PERC - pitch-drop kick and toms"]
TRACK_PARAMS = {name: {} for name in TRACKS}
# Per-track level used only in the final mix (the stem WAVs are saved without it).
TRACK_GAIN = [1.0, 0.8, 0.9, 0.8, 0.9]


def build():
    """Compose the piece. Returns 5 note lists: sequencer, pad, bass, lead, percussion.

    Each note is (start tick, length in ticks, MIDI note, velocity). The sections are fixed by bar
    number: pad every 4 bars, bass every 2, sequencer bars 8-83, lead 32-79, percussion 48-79.
    """
    rnd = random.Random(SEED)
    seq, pad, bass, lead, perc = [], [], [], [], []
    for bar in range(BARS):
        t0, c = bar * BAR, CHORDS[(bar // 4) % 4]
        if bar % 4 == 0:
            # Pad chord: notes strummed 6 ticks apart, getting louder over the first 32 bars.
            vel = 52 + min(bar // 4, 8) * 3
            for i, n in enumerate(c["pad"]):
                pad.append((t0 + i * 6, 4 * BAR - 20, n, vel - i * 2))
        if bar % 2 == 0:
            bass.append((t0, 2 * BAR - 30, c["root"] - 12, 78 if bar >= 8 else 62))
        if 8 <= bar < 84:
            # Sequencer: 16 sixteenths per bar, accents on every 4th and 8th step, up an octave in
            # every other 8-bar block, softer at the start (bars < 16) and fading out (bars >= 76).
            up = 12 if (bar // 8) % 2 else 0
            for s in range(16):
                n = c["arp"][ARP_PATTERN[s % 8]] + (12 if s % 8 == 7 else 0) + up
                v = 70 + (14 if s % 4 == 0 else 0) + (6 if s % 8 == 0 else 0) + rnd.randint(-4, 4)
                if bar < 16: v -= 14
                if bar >= 76: v -= int((bar - 75) * 3)
                seq.append((t0 + s * S16, S16 - 30, n, max(v, 25)))
        if 32 <= bar < 80 and bar % 4 == 0:
            # Lead: alternate phrases A and B every 4 bars; an octave higher after bar 56.
            phrase = PHRASE_A if (bar // 4) % 2 == 0 else PHRASE_B
            for st, du, k in phrase:
                n = LEAD_SCALE[k] + (12 if bar >= 56 and k >= 3 else 0)
                lead.append((t0 + st * S16, du * S16 - 10, n, 84 - rnd.randint(0, 6)))
        if 48 <= bar < 80:
            # Percussion: kick on every beat, a tom fill every 8th bar, a soft tom on the last 8th of every 4th bar.
            for b in range(4):
                perc.append((t0 + b * PPQ, PPQ // 2, KICK, 100 if b == 0 else 88))
            if bar % 8 == 7:
                for i, n in enumerate(FILL_TOMS):
                    perc.append((t0 + 3 * PPQ + i * (PPQ // 4), PPQ // 4, n, 92))
            if bar % 4 == 3:
                perc.append((t0 + 3 * PPQ + PPQ // 2, PPQ // 4, SNARE_TOM, 70))
    return [seq, pad, bass, lead, perc]


def plugin_path(vst):
    """Path pedalboard can load. On Windows the bundle folder is replaced by the binary inside it
    (as make_demo.py does); an explicit binary path, or any non-Windows path, is returned unchanged."""
    inner = os.path.join(vst, "Contents", "x86_64-win", os.path.basename(os.path.normpath(vst)))
    return inner if sys.platform == "win32" and os.path.isfile(inner) else vst


def vlq(n):
    """Encode n as a MIDI variable-length quantity (7 bits per byte, high bit set on all but the last)."""
    b = [n & 0x7F]; n >>= 7
    while n:
        b.append((n & 0x7F) | 0x80); n >>= 7
    return bytes(reversed(b))


def chunk(name, events, ch=0, tempo=False):
    """Build one MIDI track chunk (MTrk) from (tick, length, note, velocity) notes on channel ch."""
    # Each event is (tick, order, bytes). At equal ticks the order field sorts meta events (0) first,
    # then note-offs (1), note-ons (2) and end-of-track (3).
    ev = [(0, 0, b"\xff\x03" + vlq(len(name)) + name.encode())]
    if tempo:
        ev += [(0, 0, b"\xff\x51\x03" + struct.pack(">I", int(60e6 / BPM))[1:]),
               (0, 0, b"\xff\x58\x04\x04\x02\x18\x08")]
    for t, d, n, v in events:
        # The note-off is 2 ticks early, so a repeated note is never off after the next on.
        ev += [(t, 2, bytes([0x90 | ch, n, v])), (t + d - 2, 1, bytes([0x80 | ch, n, 0]))]
    ev.append((max(e[0] for e in ev) + PPQ, 3, b"\xff\x2f\x00"))
    ev.sort(key=lambda e: (e[0], e[1]))
    # Convert absolute ticks to the delta times that MIDI files store.
    out, last = b"", 0
    for t, _, d in ev:
        out += vlq(t - last) + d; last = t
    return b"MTrk" + struct.pack(">I", len(out)) + out


def write_midi(tracks, path):
    """Write a Format 1 MIDI file: a tempo track plus one track (and channel) per note list."""
    chunks = [chunk("Tempo", [], tempo=True)]
    # General MIDI reserves channel 10 (zero-based 9) for drums, so the percussion track goes there.
    channels = (0, 1, 2, 3, 9)
    chunks += [chunk(TRACKS[i], tracks[i], ch=channels[i]) for i in range(len(tracks))]
    with open(path, "wb") as f:
        f.write(b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), PPQ) + b"".join(chunks))


def render(tracks, vst_path, sr=48000, tail=6.0):
    """Render each track through its own NeonSynth instance, save stems and a normalised mix.

    Writes stem_N_name.wav (32-bit float) and NeonSynth-Kosmische-Suite.wav (24-bit, peak -3 dBFS)
    to the current folder. tail is extra seconds so release and reverb tails are not cut off.
    """
    import numpy as np
    from pedalboard import load_plugin
    from pedalboard.io import AudioFile

    def write(path, audio, bits):   # 32 bits is float
        with AudioFile(path, "w", sr, 2, bit_depth=bits) as f:
            f.write(audio.astype(np.float32))

    sec = 60.0 / BPM / PPQ    # seconds per tick
    length = BARS * BAR * sec + tail
    stems = []
    for i, evs in enumerate(tracks):
        synth = load_plugin(plugin_path(vst_path))
        # Apply this track's parameter settings by attribute name (see --list-params).
        for k, v in TRACK_PARAMS[TRACKS[i]].items():
            setattr(synth, k, v)
        msgs = []
        for t, d, n, v in evs:
            msgs.append((bytes([0x90, n, v]), t * sec))
            msgs.append((bytes([0x80, n, 0]), (t + d) * sec))
        # pedalboard wants (raw MIDI bytes, time in seconds), in time order.
        msgs.sort(key=lambda m: m[1])
        audio = synth(msgs, duration=length, sample_rate=sr, num_channels=2, reset=True)
        write(f"stem_{i + 1}_{TRACKS[i].split(' ')[0].lower()}.wav", audio, 32)
        stems.append(audio * TRACK_GAIN[i])
    mix = sum(stems)
    # 0.708 = -3 dBFS: scale the mix so its loudest sample sits at that level.
    peak = float(np.max(np.abs(mix))) or 1.0
    write("NeonSynth-Kosmische-Suite.wav", mix * (0.708 / peak), 24)
    print(f"mix peak before normalising: {peak:.3f}")


def main():
    """Command line entry: write the MIDI file, then optionally list parameters or render."""
    ap = argparse.ArgumentParser()
    ap.add_argument("--midi", default="NeonSynth-Kosmische-Suite.mid")
    ap.add_argument("--render", metavar="VST3", nargs="?", const=VST3)
    ap.add_argument("--list-params", metavar="VST3", nargs="?", const=VST3)
    a = ap.parse_args()
    if a.list_params:
        from pedalboard import load_plugin
        for k, p in load_plugin(plugin_path(a.list_params)).parameters.items():
            print(k, "=", p)
        return
    tracks = build()
    write_midi(tracks, a.midi)
    print(f"wrote {a.midi} ({BARS} bars, {BARS * 4 * 60 / BPM:.0f} s)")
    if a.render:
        render(tracks, a.render)


if __name__ == "__main__":
    main()
