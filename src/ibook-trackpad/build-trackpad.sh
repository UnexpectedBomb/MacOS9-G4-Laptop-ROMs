#!/bin/bash
# build-trackpad.sh -- Trackpad Driver (fork): Bruno Castelló's Trackpad Driver 1.1 (fork/, from MacOS9-Trackpad
# d8f999d1, MIT), which finds its pointer again when Mac OS 9 has dropped it, and reads the trackpad again after a sleep
# or an error.
#
#   ./build-trackpad.sh   ->  build/normal/Trackpad Driver(.bin)    (type ndrv, creator usbd, as Bruno's; Extensions folder)
#
#   0. the host tests    Bruno's motion test, and test/host (the record's loss and return, and the reading over sleeps and
#                        errors, against a model of Mac OS 9 and of Apple's USB library)
#   1. the 68K blob      fork/scroll/hook.c (unchanged) -> hook_blob.inc
#   2. PowerPC code      TrackpadDriver.pef (cmake, MakePEF); its two exports checked
#   3. Rez               "Trackpad Driver" (both forks + FinderInfo) and "Trackpad Driver.bin" (MacBinary)
#   4. the custom icon   hasCustomIcon set (Bruno's icon.r carries the family at -16455)
#   5. the checks        the version (the number alone, TPD_VERSION in fork_ver.h) and the description
# Any compiler warning stops the build.
# Recovery on the iBook: hold Shift at start-up (extensions off), then take the file out. The trackpad works as a plain
# mouse without it.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/../.."
RB="$HOME/Retro68-build"
REZ="$RB/toolchain/bin/Rez"
RINC="$RB/toolchain/powerpc-apple-macos/RIncludes"
TC="$RB/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake"
TC68="$RB/toolchain-m68k/m68k-apple-macos/cmake/retro68.toolchain.cmake"
EXPCHK="$ROOT/scripts/check-pef-exports.py"
NAME="Trackpad Driver"
BD="$HERE/build/normal"
mkdir -p "$BD"
rm -f "$BD/TrackpadDriver.pef" "$BD/$NAME" "$BD/$NAME.bin" "$BD/$NAME.rez.bin" "$BD/hook_blob.inc"

echo "=== 0. the host tests ==="
bash "$HERE/test/host/run-test.sh" > "$BD/host-test.log" 2>&1 || { tail -30 "$BD/host-test.log"; echo "FATAL: a host test failed"; exit 1; }
tail -2 "$BD/host-test.log"

echo "=== 1. the 68K scrolling code ==="
bash "$HERE/make-hook-blob.sh" "$HERE/fork/scroll" "$BD"

echo "=== 2. TrackpadDriver.pef ==="
cmake -S "$HERE" -B "$BD" -DCMAKE_TOOLCHAIN_FILE="$TC" -DHOOK_DIR="$BD" > "$BD/cmake.log" 2>&1 || { tail -20 "$BD/cmake.log"; echo "FATAL: cmake"; exit 1; }
if ! cmake --build "$BD" --clean-first > "$BD/pef-build.log" 2>&1; then
    command grep -E 'warning|error' "$BD/pef-build.log" || tail -20 "$BD/pef-build.log"
    echo "FATAL: the PowerPC build failed (all of it: $BD/pef-build.log)"; exit 1
fi
if command grep -E 'warning' "$BD/pef-build.log"; then echo "FATAL: the PowerPC build warned"; exit 1; fi
[ -s "$BD/TrackpadDriver.pef" ] || { echo "FATAL: TrackpadDriver.pef not built"; exit 1; }
python3 -I "$EXPCHK" "$BD/TrackpadDriver.pef"
ls -l "$BD/TrackpadDriver.pef"

echo "=== 3. Rez -> $NAME ==="
( cd "$BD" && "$REZ" -I"$RINC" -I"$HERE/fork/driver" "$HERE/fork/driver/driver.r" "$HERE/fork/driver/icon.r" \
    -o "$NAME.bin" --cc "$NAME" -t ndrv -c usbd --data TrackpadDriver.pef )
ls -l "$BD/$NAME.bin" "$BD/$NAME"

echo "=== 4. the custom icon ==="
mv "$BD/$NAME.bin" "$BD/$NAME.rez.bin"
python3 -I "$ROOT/scripts/set-custom-icon.py" "$BD/$NAME.rez.bin" "$BD/$NAME.bin" --name "$NAME"
rm -f "$BD/$NAME.rez.bin"
FI="$(xattr -px com.apple.FinderInfo "$BD/$NAME" | tr -d ' \n')"
FI="$(python3 -I -c 'import sys; h=bytearray.fromhex(sys.argv[1]); h[8]|=0x04; print(h.hex())' "$FI")"
xattr -wx com.apple.FinderInfo "$FI" "$BD/$NAME"

echo "=== 5. the version, the description, the file itself ==="
NUM="$(sed -n 's/^#define TPD_VERSION *"\([^"]*\)".*/\1/p' "$HERE/fork/driver/fork_ver.h")"
[ -n "$NUM" ] || { echo "FATAL: no TPD_VERSION in fork_ver.h"; exit 1; }
python3 -I "$ROOT/scripts/check-vers.py" "$BD/$NAME.bin" "$NUM" || { echo "FATAL: the 'vers' is not $NUM alone"; exit 1; }
python3 -I "$ROOT/scripts/check-desc.py" "$BD/$NAME.bin" || { echo "FATAL: the description"; exit 1; }
[ "$(xattr -p com.apple.FinderInfo "$BD/$NAME" 2>/dev/null | head -c 8)" = "ndrvusbd" ] || \
    { echo "FATAL: the fork-ful copy is not ndrv/usbd"; exit 1; }
cmp "$BD/TrackpadDriver.pef" "$BD/$NAME" || { echo "FATAL: the file's data fork is not the driver"; exit 1; }
echo "=== done: $NUM, md5 .bin $(md5 -q "$BD/$NAME.bin"), pef $(md5 -q "$BD/TrackpadDriver.pef") ==="
