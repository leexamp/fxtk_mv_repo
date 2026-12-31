#!/bin/bash
# Electric Hornet 小蜜蜂跳舞 6 原生窗口实时演出。默认静音，--sound [起始秒] 开音乐。
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export FXTK_FONT="${FXTK_FONT:-/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc}"
if [ ! -x ./build/electric_hornet_mw ]; then bash src/build.sh; fi
if [ "${1:-}" = "--sound" ]; then
  export EH_AUDIO=1
  export EH_T0="${2:-0}"
else
  export EH_AUDIO=0
  export EH_T0="${1:-0}"
fi
echo "=========================================================="
echo " 《electric hornet》小蜜蜂跳舞 6 原生窗口实时演出（192 BPM）"
echo " 整组退出（任选其一，全部窗口和音乐一起关闭）："
echo "   - 任意演出窗口上点【鼠标右键】"
echo "   - 聚焦任意窗口后按【Esc】或【Q】"
echo "   - 本终端按【Ctrl+C】或关闭本终端"
echo " 控制：空格 暂停/继续 | 左右 ±5s | 1-6 跳段落（5 直接到主 Drop 倒计时）"
echo " 窗口不置顶、互不遮挡文字，可随时切回终端。"
echo "=========================================================="
exec ./build/electric_hornet_mw
