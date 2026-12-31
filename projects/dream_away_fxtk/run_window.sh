#!/bin/bash
# Dream Away 实时 6 原生无边框窗口演出（Linux）。默认静音，--sound [起始秒] 开启音频。
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc}"
if [ ! -x ./build/dream_away_mw ]; then bash src/build.sh; fi
if [ "${1:-}" = "--sound" ]; then
  export DA_AUDIO=1
  export DA_T0="${2:-0}"
  shift || true
  [ $# -gt 0 ] && shift || true
else
  unset DA_AUDIO
  export DA_T0="${1:-0}"
fi
echo "=========================================================="
echo " 《Dream Away》 6 原生窗口实时演出（棱镜色散 / 虹彩干涉）"
echo " 整组退出（任选其一，6 窗一起关闭、音乐立刻停止）："
echo "   1) 任意演出窗口上点击【鼠标右键】"
echo "   2) 左键聚焦任意窗口后按【Esc】或【Q】"
echo "   3) 本终端按【Ctrl+C】或直接关闭本终端窗口"
echo " 聚焦后控制：空格 暂停/继续 | 左右键 ±5s | 1-6 跳章节"
echo " 所有窗口均非全局置顶，你可以随时切回自己的终端。"
echo "=========================================================="
exec ./build/dream_away_mw
