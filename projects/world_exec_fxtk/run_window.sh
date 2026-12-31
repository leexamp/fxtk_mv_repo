#!/bin/bash
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-pulseaudio}"
export PULSE_LATENCY_MSEC="${PULSE_LATENCY_MSEC:-60}"
# 《world.execute(me); — 桌面即肉身》实时原生多窗口演出（不输出视频文件，直接运行）
# 默认静音；加 --sound 开启配乐；可附起始秒数（如 --sound 147.9 直接跳到 EXECUTION 死循环高潮）
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc}"
if [ ! -x ./build/world_exec_mw ]; then bash src/build.sh; fi
if [ "${1:-}" = "--sound" ]; then
  export WORLD_AUDIO=1
  export WORLD_T0="${2:-0}"
else
  unset WORLD_AUDIO
  if [ -n "${1:-}" ]; then export WORLD_T0="$1"; else export WORLD_T0=0; fi
fi
cat <<'BANNER'
==========================================================
 《world.execute(me);》 6 原生窗口实时演出（同初音 fxtk 架构）
 6 扇固定尺寸独立窗口：舞台 / 代码 / 参数 / 特写版画 / 警报 / 歌词。
 整组退出（任选其一，全部 6 窗一起关闭）：
   - 在任意演出窗口上点【鼠标右键】
   - 左键点任意窗口聚焦后按【Esc】或【Q】
   - 在启动它的终端按【Ctrl+C】（或直接关掉该终端窗口）
 聚焦后控制：空格 暂停 | 左右 前后5s | 1-6 跳章节
 位置按编舞阵位自动摆放（X11/Xorg 与 XWayland 无边框窗均生效）。
==========================================================
BANNER
exec ./build/world_exec_mw
