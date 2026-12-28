#!/bin/bash
# make-hook-blob.sh SCROLL_DIR OUT_DIR -- Bruno's 68K scrolling code (SCROLL_DIR/hook.c) as bytes: OUT_DIR/hook_blob.inc,
# which driver.c includes. Built with Bruno's own CMakeLists.txt and the 68K Retro68, as Bruno's GitHub workflow does it.
set -euo pipefail
SRC="$1"; OUT="$2"
TC68="$HOME/Retro68-build/toolchain-m68k/m68k-apple-macos/cmake/retro68.toolchain.cmake"
B="$OUT/hook68"
mkdir -p "$B"
cmake -S "$SRC" -B "$B" -DCMAKE_TOOLCHAIN_FILE="$TC68" -DCMAKE_BUILD_TYPE=Release > "$B/cmake.log" 2>&1 || { tail -20 "$B/cmake.log"; echo "FATAL: cmake (68K)"; exit 1; }
cmake --build "$B" --clean-first > "$B/build.log" 2>&1 || { tail -20 "$B/build.log"; echo "FATAL: the 68K build"; exit 1; }
if command grep -E 'warning' "$B/build.log"; then echo "FATAL: the 68K build warned"; exit 1; fi
FLT="$B/ScrollHook.flt"
[ -s "$FLT" ] || { echo "FATAL: no $FLT"; ls "$B"; exit 1; }
python3 -I - "$FLT" "$OUT/hook_blob.inc.part" <<'PY'
import sys
d = open(sys.argv[1], "rb").read()
with open(sys.argv[2], "w") as f:
    for i in range(0, len(d), 16):
        f.write(",".join("0x%02x" % b for b in d[i:i + 16]) + ",\n")
PY
mv "$OUT/hook_blob.inc.part" "$OUT/hook_blob.inc"
echo "the 68K code: $(wc -c < "$FLT" | tr -d ' ') bytes, md5 $(md5 -q "$FLT")"
