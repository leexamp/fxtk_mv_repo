#!/bin/bash
set -eu
FXTK_DIR="${FXTK_DIR:-/media/user/Data/fxtk-pc-main}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$HERE/build"
mkdir -p "$OUT_DIR"
python3 "$HERE/src/gen_storyboard.py"
CORE="$(ls "$FXTK_DIR"/components/fxtk/fxtk*.c | grep -v '/fxtk_font\.c$')"
INC=(-I"$FXTK_DIR/components/fxtk" -I"$FXTK_DIR/drivers" -I"$FXTK_DIR/third_party/sokol" -I"$HERE/src" -I"$OUT_DIR")
LIBS=(-lX11 -lXi -lXcursor -lGL -ldl -lpthread -lm)
cc -O2 -DNDEBUG -Wall -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -DFXTK_MW -DFXTK_MW_MAX=6 "${INC[@]}" \
  "$HERE/src/gz_mw.c" "$FXTK_DIR/drivers/fxtk_sokol_mw.c" "$FXTK_DIR/drivers/fxtk_sokol_driver.c" \
  "$FXTK_DIR/drivers/fxtk_font_stb.c" "$FXTK_DIR/drivers/fxtk_win.c" $CORE \
  -o "$OUT_DIR/gouzhi_mw.new" "${LIBS[@]}"
mv -f "$OUT_DIR/gouzhi_mw.new" "$OUT_DIR/gouzhi_mw"
echo "built: $OUT_DIR/gouzhi_mw"
