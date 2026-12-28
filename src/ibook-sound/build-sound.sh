#!/bin/bash
# build-sound.sh -- iBook Sound (fork): Bruno Castelló's iBook Sound 1.0 with sleep and wake (fork/, from
# MacOS9-Audio 584e992, MIT).
#
#   ./build-sound.sh   ->  build/normal/iBook Sound(.bin)    (type thng, creator iBkS, as Bruno's)
#
#   0. the host test     test/run-test.sh: sleepwake.h's sleep, wake, cell, DMA and codec steps against a model
#                        of the hardware; and irq-audit.py: nothing task-level-only reachable below task level
#   1. PowerPC code      iBookSound.pef (cmake: the library, MakePEF); its main entry checked (MainRD, the
#                        Component Manager's routine descriptor: the TN 1004 note in output.c)
#   2. Rez               "iBook Sound" (both forks + FinderInfo) and "iBook Sound.bin" (MacBinary); the code is the
#                        'PPCc' 128 that output.r reads from iBookSound.pef
#   3. the custom icon   hasCustomIcon set (Bruno's icons.r carries the family at -16455)
#   4. the resources     the code is the one just built; and, where Bruno's 1.0 is at hand, every resource but the code
#                        and 'vers' 1 equals that release's, byte for byte (its iBookSound.bin, from the release v1.0
#                        of github.com/brunocastello/MacOS9-Audio, as upstream/iBookSound-1.0.bin)
#   5. the version       scripts/check-vers.py: the number alone, IBS_VERSION in fork/extension/fork_ver.h
# The only warnings allowed are Bruno's two sound-preference calls (a \p name passed to a Str255 parameter: the Sound
# Manager reads the length byte), unchanged from the 1.0. Any other warning stops the build.
# Recovery from a bad build on the iBook: hold Shift at start-up (extensions off), then take the file out.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/../.."
RB="$HOME/Retro68-build"
REZ="$RB/toolchain/bin/Rez"
RINC="$RB/toolchain/powerpc-apple-macos/RIncludes"
TC="$RB/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake"
EXPCHK="$ROOT/scripts/check-pef-exports.py"
UPSTREAM="$HERE/upstream/iBookSound-1.0.bin"
NAME="iBook Sound"
BD="$HERE/build/normal"
mkdir -p "$BD"
rm -f "$BD/iBookSound.pef" "$BD/$NAME" "$BD/$NAME.bin" "$BD/$NAME.rez.bin" "$BD/pack.r"

echo "=== 0. the host test and the interrupt-path audit ==="
"$HERE/test/run-test.sh" > "$BD/host-test.log" 2>&1 || { tail -30 "$BD/host-test.log"; echo "FATAL: the host test failed"; exit 1; }
tail -1 "$BD/host-test.log"
python3 -I "$HERE/irq-audit.py" > "$BD/irq-audit.log" 2>&1 || { cat "$BD/irq-audit.log"; echo "FATAL: the interrupt-path audit failed"; exit 1; }
tail -1 "$BD/irq-audit.log"

echo "=== 1. iBookSound.pef ==="
cmake -S "$HERE/fork" -B "$BD" -DCMAKE_TOOLCHAIN_FILE="$TC" >/dev/null
if ! cmake --build "$BD" --clean-first > "$BD/pef-build.log" 2>&1; then
    command grep -E 'warning|error' "$BD/pef-build.log" || tail -20 "$BD/pef-build.log"
    echo "FATAL: the PowerPC build failed (all of it: $BD/pef-build.log)"; exit 1
fi
OTHER="$(command grep -E 'warning' "$BD/pef-build.log" | command grep -v -E "'(Get|Set)SoundPreference' accessing 256 bytes in a region of size 13" || true)"
if [ -n "$OTHER" ]; then echo "$OTHER"; echo "FATAL: the PowerPC build warned"; exit 1; fi
[ -s "$BD/iBookSound.pef" ] || { echo "FATAL: iBookSound.pef not built"; exit 1; }
python3 -I "$EXPCHK" "$BD/iBookSound.pef"
python3 -I "$HERE/scripts/check-sound-bin.py" --pef "$BD/iBookSound.pef"
ls -l "$BD/iBookSound.pef"

echo "=== 2. Rez -> $NAME ==="
cp "$HERE/fork/extension/output.r" "$BD/pack.r"
( cd "$BD" && "$REZ" -I"$RINC" -I"$HERE/fork/extension" pack.r "$HERE/fork/extension/icons.r" \
    -o "$NAME.bin" --cc "$NAME" -t thng -c iBkS )
ls -l "$BD/$NAME.bin" "$BD/$NAME"

echo "=== 3. the custom icon ==="
mv "$BD/$NAME.bin" "$BD/$NAME.rez.bin"
python3 -I "$ROOT/scripts/set-custom-icon.py" "$BD/$NAME.rez.bin" "$BD/$NAME.bin" --name "$NAME"
rm -f "$BD/$NAME.rez.bin"
FI="$(xattr -px com.apple.FinderInfo "$BD/$NAME" | tr -d ' \n')"
FI="$(python3 -I -c 'import sys; h=bytearray.fromhex(sys.argv[1]); h[8]|=0x04; print(h.hex())' "$FI")"
xattr -wx com.apple.FinderInfo "$FI" "$BD/$NAME"

echo "=== 4. the resources, the custom icon flag, the code ==="
if [ -f "$UPSTREAM" ]; then
    python3 -I "$HERE/scripts/check-sound-bin.py" --bin "$BD/$NAME.bin" --upstream "$UPSTREAM" --pef "$BD/iBookSound.pef" \
        --name "$NAME"
else
    python3 -I "$HERE/scripts/check-sound-bin.py" --bin "$BD/$NAME.bin" --pef "$BD/iBookSound.pef" --name "$NAME"
    echo "  not compared with Bruno's 1.0: there is no upstream/iBookSound-1.0.bin"
fi

echo "=== 5. the version: the number alone in Get Info, Extensions Manager and ASP ==="
NUM="$(sed -n 's/^#define IBS_VERSION *"\([^"]*\)".*/\1/p' "$HERE/fork/extension/fork_ver.h")"
[ -n "$NUM" ] || { echo "FATAL: no IBS_VERSION in fork_ver.h"; exit 1; }
python3 -I "$ROOT/scripts/check-vers.py" "$BD/$NAME.bin" "$NUM" || { echo "FATAL: the 'vers' is not $NUM alone"; exit 1; }
[ "$(xattr -p com.apple.FinderInfo "$BD/$NAME" 2>/dev/null | head -c 8)" = "thngiBkS" ] || \
    { echo "FATAL: the fork-ful copy is not thng/iBkS"; exit 1; }
echo "=== done: $NUM, md5 .bin $(md5 -q "$BD/$NAME.bin"), pef $(md5 -q "$BD/iBookSound.pef") ==="
