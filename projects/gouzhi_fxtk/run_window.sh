#!/bin/bash
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-pulseaudio}"
export PULSE_LATENCY_MSEC="${PULSE_LATENCY_MSEC:-60}"
# 《勾指起誓》实时 6 原生窗口演出（fxtk，不输出 MP4）。默认静音，--sound [起始秒] 开配乐。
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc}"
if [ ! -x ./build/gouzhi_mw ]; then bash src/build.sh; fi
if [ "${1:-}" = "--sound" ]; then
  export WORLD_AUDIO=1
  export WORLD_T0="${2:-0}"
else
  unset WORLD_AUDIO
  if [ -n "${1:-}" ]; then export WORLD_T0="$1"; else export WORLD_T0=0; fi
fi
cat <<'BANNER'
==========================================================
 《勾指起誓》 6 原生窗口实时演出（信笺/戒指/金色契约）
 整组退出（六窗一起关闭，零残留）：
   - 任意演出窗口上点【鼠标右键】
   - 点窗口聚焦后按【Esc】或【Q】
   - 本终端按【Ctrl+C】或直接关闭本终端窗口
 聚焦后：空格 暂停 | 左右 前后5s | 1-6 跳章节
==========================================================
BANNER
exec ./build/gouzhi_mw
