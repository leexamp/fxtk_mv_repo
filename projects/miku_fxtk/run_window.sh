#!/bin/bash
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-pulseaudio}"
export PULSE_LATENCY_MSEC="${PULSE_LATENCY_MSEC:-60}"
# Launch LIVE fxtk multi-window MV on desktop. Silent by default; pass --sound to enable audio.
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc}"
if [ "${1:-}" = "--sound" ]; then
  export MIKU_AUDIO=1
else
  unset MIKU_AUDIO
fi
exec ./build/miku_fxtk_mw
