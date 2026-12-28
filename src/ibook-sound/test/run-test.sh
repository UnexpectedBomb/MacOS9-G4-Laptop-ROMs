#!/bin/bash
# run-test.sh -- the iBook Sound fork's host test (build-sound.sh step 0). Builds sw_test.c with the Mac's own
# clang against sleepwake.h UNCHANGED, plus the real Route and Tick (output.c), the codec's I2C writes (hardware.h:
# WaitIsr, Stop, I2cWhere, CodecWrite, SetUpCodecEx) and the log's consumer (soundlog.h: SwTake, SlNMResp), each cut
# out of its file here, so the test runs the code that ships and not a copy of it.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/../fork"
OUT="$HERE/../build/test"
mkdir -p "$OUT"
# cut_out FILE FIRST LAST OUT: the lines from the first matching FIRST to the next matching LAST, both kept. The
# patterns use [(] and [{] rather than backslashes: awk -v would eat a backslash.
cut_out() {
    awk -v a="$2" -v b="$3" 'f == 0 && $0 ~ a { f = 1; print; next } f == 1 { print; if ($0 ~ b) exit }' "$1" > "$4"
    [ -s "$4" ] || { echo "FATAL: nothing cut from $1 for /$2/"; exit 1; }
    tail -1 "$4" | command grep -q -E "$3" || { echo "FATAL: the cut from $1 for /$2/ did not reach /$3/"; exit 1; }
}
sed -n '/^#define k/p' "$SRC/common/hardware.h" > "$OUT/hw_defs.h"
cut_out "$SRC/common/hardware.h" '^enum [{] kMode' '^static const UInt8 kCodecRegs' "$OUT/ext_codec.h"
cut_out "$SRC/extension/output.c" '^static void Route[(]void[)]' '^}' "$OUT/ext_route.h"
cut_out "$SRC/extension/output.c" '^static pascal void Tick[(]TMTaskPtr task[)]' '^}' "$OUT/ext_tick.h"
cut_out "$SRC/extension/soundlog.h" '^static int SwTake' '^}' "$OUT/ext_take.h"
cut_out "$SRC/extension/soundlog.h" '^static pascal void SlNMResp' '^}' "$OUT/ext_nmresp.h"
for f in hw_defs.h ext_codec.h ext_route.h ext_tick.h ext_take.h ext_nmresp.h; do
    echo "  cut $f: $(wc -l < "$OUT/$f" | tr -d ' ') lines"
done
cc -std=c99 -Wall -Wextra -Werror -Wno-unused-function -I"$OUT" -I"$SRC/extension" -o "$OUT/sw_test" "$HERE/sw_test.c"
"$OUT/sw_test"
