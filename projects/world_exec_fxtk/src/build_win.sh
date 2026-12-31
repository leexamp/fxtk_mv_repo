#!/usr/bin/env bash
set -euo pipefail
FXTK_DIR="${FXTK_DIR:-/media/user/Data/fxtk-pc-main}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$HERE/build"
mkdir -p "$OUT_DIR" "$HERE/dist_win"
python3 "$HERE/src/gen_storyboard.py"
CORE_W="$FXTK_DIR/components/fxtk/fxtk.c $FXTK_DIR/components/fxtk/fxtk_draw.c $FXTK_DIR/components/fxtk/fxtk_widgets.c \
$FXTK_DIR/components/fxtk/fxtk_effects.c $FXTK_DIR/components/fxtk/fxtk_extra.c $FXTK_DIR/components/fxtk/fxtk_backends.c \
$FXTK_DIR/components/fxtk/fxtk_par.c $FXTK_DIR/components/fxtk/fxtk_gesture.c $FXTK_DIR/components/fxtk/fxtk_flex.c \
$FXTK_DIR/components/fxtk/fxtk_svg.c"
LIBS_W="-static -static-libgcc -lopengl32 -lgdi32 -luser32 -lole32 -loleaut32 -luuid -lshell32 -lwinmm -lcomdlg32 -ldwmapi -lpthread -lm"
x86_64-w64-mingw32-gcc -O2 -DNDEBUG -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-misleading-indentation -DFXTK_MW -DFXTK_MW_MAX=24 \
  -I"$FXTK_DIR/components/fxtk" -I"$FXTK_DIR/drivers" -isystem "$FXTK_DIR/third_party/sokol" -I"$OUT_DIR" -I"$HERE/src" \
  $CORE_W "$FXTK_DIR/drivers/fxtk_sokol_mw.c" "$FXTK_DIR/drivers/fxtk_sokol_driver.c" "$FXTK_DIR/drivers/fxtk_font_stb.c" "$FXTK_DIR/drivers/fxtk_win.c" \
  "$HERE/src/world_win.c" -o "$HERE/dist_win/world_exec_mw.exe" $LIBS_W
cat > "$HERE/dist_win/双击开演_带音乐.bat" <<'BAT'
@echo off
chcp 65001 >nul
cd /d "%~dp0"
set WORLD_AUDIO=1
start "" "%~dp0world_exec_mw.exe" --sound
BAT
cat > "$HERE/dist_win/双击开演_静音预览.bat" <<'BAT'
@echo off
chcp 65001 >nul
cd /d "%~dp0"
start "" "%~dp0world_exec_mw.exe"
BAT
echo "built: $HERE/dist_win/world_exec_mw.exe"
