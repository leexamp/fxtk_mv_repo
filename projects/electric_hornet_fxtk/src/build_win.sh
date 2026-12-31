#!/usr/bin/env bash
set -euo pipefail
FXTK_DIR="${FXTK_DIR:-/media/user/Data/fxtk-pc-main}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$HERE/dist_win"
mkdir -p "$OUT"
~/.venvs/mv/bin/python "$HERE/src/gen_data.py"
CORE_W="$FXTK_DIR/components/fxtk/fxtk.c $FXTK_DIR/components/fxtk/fxtk_draw.c $FXTK_DIR/components/fxtk/fxtk_widgets.c \
$FXTK_DIR/components/fxtk/fxtk_effects.c $FXTK_DIR/components/fxtk/fxtk_extra.c $FXTK_DIR/components/fxtk/fxtk_backends.c \
$FXTK_DIR/components/fxtk/fxtk_par.c $FXTK_DIR/components/fxtk/fxtk_gesture.c $FXTK_DIR/components/fxtk/fxtk_flex.c \
$FXTK_DIR/components/fxtk/fxtk_svg.c"
LIBS_W="-static -static-libgcc -lopengl32 -lgdi32 -luser32 -lole32 -loleaut32 -luuid -lshell32 -lwinmm -lcomdlg32 -ldwmapi -lpthread -lm"
x86_64-w64-mingw32-gcc -O2 -DNDEBUG -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-misleading-indentation -DFXTK_MW \
  -I"$FXTK_DIR/components/fxtk" -I"$FXTK_DIR/drivers" -isystem "$FXTK_DIR/third_party/sokol" -I"$HERE/build" \
  $CORE_W "$FXTK_DIR/drivers/fxtk_sokol_mw.c" "$FXTK_DIR/drivers/fxtk_sokol_driver.c" "$FXTK_DIR/drivers/fxtk_font_stb.c" "$FXTK_DIR/drivers/fxtk_win.c" \
  "$HERE/src/eh_mw.c" -o "$OUT/electric_hornet_mw.exe" $LIBS_W
cp -f "$HERE/assets/audio/audio.wav" "$OUT/audio.wav"
cp -f "$HERE/assets/poses/pose_"*.jpg "$OUT/" 2>/dev/null || true
# Copy resolved JPEG clip frames into flat c<i>/ folders next to exe for Windows portability
for d in "$HERE"/assets/clips/c*; do
  [ -d "$d" ] || continue
  b=$(basename "$d")
  mkdir -p "$OUT/$b"
  cp -f "$d"/f_*.jpg "$OUT/$b/" 2>/dev/null || true
done
cat > "$OUT/双击开演_带音乐.bat" <<'BAT'
@echo off
chcp 65001 >nul
cd /d "%~dp0"
start "" "%~dp0electric_hornet_mw.exe" --sound
BAT
cat > "$OUT/双击开演_静音预览.bat" <<'BAT'
@echo off
chcp 65001 >nul
cd /d "%~dp0"
start "" "%~dp0electric_hornet_mw.exe"
BAT
echo "built: $OUT/electric_hornet_mw.exe"
