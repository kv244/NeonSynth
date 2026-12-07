#!/bin/bash
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Captures the Standalone's plugin area (1920 x 1290, the window at 150%) under Xvfb.
#   docs/figures/capture.sh STANDALONE SETTINGS OUTDIR [FRAMES]
# SETTINGS comes from capture_state.py. Needs Xvfb, xdotool, ImageMagick, and PulseAudio with a
# null sink plus libasound2-plugins (see README.md, edition 7.2): set PULSE_SERVER to its socket.
set -e
SA=$1; SETTINGS=$2; OUT=$3; FRAMES=${4:-1}
H=$(mktemp -d); mkdir -p "$H/.config"; cp "$SETTINGS" "$H/.config/NeonSynth.settings"
export DISPLAY=${DISPLAY:-:99}
pgrep -f "Xvfb $DISPLAY" >/dev/null || { Xvfb "$DISPLAY" -screen 0 2400x1600x24 >/dev/null 2>&1 & sleep 2; }
HOME=$H "$SA" >/dev/null 2>&1 & PID=$!
sleep 4
W=$(xdotool search --name NeonSynth | head -1)
xdotool windowsize "$W" 1924 1324; xdotool windowmove "$W" 0 0; sleep 2
xdotool mousemove 400 10; sleep 0.5; xdotool mousemove 2300 1500; sleep 3   # no tooltip left showing
mkdir -p "$OUT"
for i in $(seq -w 1 "$FRAMES"); do import -window root -crop 1920x1290+4+30 +repage "$OUT/frame$i.png"; done
kill $PID; wait $PID 2>/dev/null || true
