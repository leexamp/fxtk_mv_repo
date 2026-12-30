#!/bin/bash
# Build fxtk Miku MV binaries (single-window and multi-window) against read-only fxtk source tree.
set -eu
FXTK_DIR="${FXTK_DIR:-/media/user/Data/fxtk-pc-main}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$HERE/build"
mkdir -p "$OUT_DIR"

CORE="$(ls "$FXTK_DIR"/components/fxtk/fxtk*.c | grep -v '/fxtk_font\.c$')"
INC=(-I"$FXTK_DIR/components/fxtk" -I"$FXTK_DIR/drivers" -I"$FXTK_DIR/third_party/sokol" -I"$HERE/build")
LIBS=(-lX11 -lXi -lXcursor -lGL -ldl -lpthread -lm)

# 1. Single-window canvas app (harness main_sokol.c)
cc -O2 -DNDEBUG -Wall "${INC[@]}" \
  "$HERE/src/mv_app.c" "$FXTK_DIR/drivers/main_sokol.c" "$FXTK_DIR/drivers/fxtk_sokol_driver.c" "$FXTK_DIR/drivers/fxtk_font_stb.c" $CORE \
  -o "$OUT_DIR/miku_fxtk" "${LIBS[@]}"
echo "built single: $OUT_DIR/miku_fxtk"

# 2. Multi-window native windows app (own main, fxtk_win.h + fxtk_sokol_mw.c)
cc -O2 -DNDEBUG -Wall -DFXTK_MW "${INC[@]}" \
  "$HERE/src/mw_app.c" "$FXTK_DIR/drivers/fxtk_sokol_mw.c" "$FXTK_DIR/drivers/fxtk_sokol_driver.c" \
  "$FXTK_DIR/drivers/fxtk_font_stb.c" "$FXTK_DIR/drivers/fxtk_win.c" $CORE \
  -o "$OUT_DIR/miku_fxtk_mw" "${LIBS[@]}"
echo "built multi: $OUT_DIR/miku_fxtk_mw"
