#!/bin/bash
# Deterministic multi-window batch render -> MP4 via in-memory X11 root pipe (no intermediate image files, no audio playback).
set -eu
HERE="$(cd "$(dirname "$0")/.." && pwd)"
cd "$HERE"
export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}" FXTK_NOVSYNC=1 FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc}"
export MIKU_DIR="$HERE"
export MIKU_BATCH=1
export MIKU_T0="${MIKU_T0:-0.0}" MIKU_FPS="${MIKU_FPS:-30}" MIKU_FRAMES="${MIKU_FRAMES:-8700}"
export MIKU_OUT_MP4="${MIKU_OUT_MP4:-$HERE/output/miku_shoushitsu_fxtk_mw_1080p30.mp4}"
exec xvfb-run -a -s "-screen 0 1920x1080x24" ./build/miku_fxtk_mw
