#!/bin/bash
# run-test.sh -- the host tests: Bruno's motion test, the level audit (levels.py: what is reached at interrupt level), and two
# programs around a model of the Mac (model.h):
#   record_test.c    the pointer's record when Mac OS 9 throws it away
#   reading_test.c   the reading over sleeps and errors
# each built around
#   our fork                      must pass both
#   the version before the repair must fail: Bruno's unchanged 1.1 the first, by a move sent to a record that is not in the
#                                 list; our 1.2 the second, by a trackpad that is dead after a sleep; our 1.2.1 the second
#                                 too, by one that is dead after a sleep in which it lost its address
#                                 These three are taken from the development history (git); a copy without it leaves them
#                                 out, and says so
#   our fork with one mistake     must fail one of the two, each of them (mistakes.py)
# A few seconds. The last line is the verdict. ONLY=fork leaves the mistakes out.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
TP="$(cd "$HERE/../.." && pwd)"
BRUNO="${BRUNO:-4aa487a5}"; OUR12="${OUR12:-a6ed6e8d}"; OUR121="${OUR121:-862f8aba}"
B="$TP/build/host"
rm -rf "$B"; mkdir -p "$B/mac" "$B/bruno" "$B/our12" "$B/our121"
BAD=0
for h in MacTypes MacErrors Events Gestalt Files Folders Memory MixedMode CodeFragments NameRegistry USB CursorDevices DateTimeUtils Script Notification; do
    echo '#include "mac.h"' > "$B/mac/$h.h"
done
echo "0x4e" > "$B/mac/hook_blob.inc"
CC="cc -fpascal-strings -w -I$B/mac -I$HERE"

cc -I"$TP/fork/driver" "$TP/fork/tests/motion_test.c" -o "$B/motion" 2> "$B/motion.log" && "$B/motion" > "$B/motion.txt" 2>&1
M=$?; echo "Bruno's motion test: rc $M"; [ $M = 0 ] || { BAD=1; tail -3 "$B/motion.txt" "$B/motion.log"; }

python3 -I "$HERE/levels.py" "$TP/fork/driver" > "$B/levels.txt"; L=$?
mkdir "$B/levels"; cp "$TP/fork/driver/motion.h" "$TP/fork/driver/tplog.h" "$B/levels/"         # its control: a log written from Fail
sed 's/^    gBlk.lastErr = err;$/    gBlk.lastErr = err; SayLog();/' "$TP/fork/driver/driver.c" > "$B/levels/driver.part"; mv "$B/levels/driver.part" "$B/levels/driver.c"
if [ $L = 0 ] && ! python3 -I "$HERE/levels.py" "$B/levels" > "$B/levels-control.txt" && command grep -q "SayLog > LgWrite > FSWrite" "$B/levels-control.txt"
then echo "the level audit: nothing at interrupt level that needs task time; its control finds the planted FSWrite"
else BAD=1; echo "FAIL: the level audit"; command grep "NOT on the list" "$B/levels.txt"; fi

AT="$(git -C "$TP" rev-parse --show-prefix 2>/dev/null)fork/driver"                             # this folder's place in the repository
if git -C "$TP" cat-file -e "$BRUNO:$AT/driver.c" 2>/dev/null; then
    EARLIER=1
    for f in driver.c tp_shared.h tp_prefs.h motion.h; do git -C "$TP" show "$BRUNO:$AT/$f" > "$B/bruno/$f.txt"; done
    git -C "$TP" show "$OUR12:$AT/driver.c" > "$B/our12/driver.c.txt"
    git -C "$TP" show "$OUR121:$AT/driver.c" > "$B/our121/driver.c.txt"
    set -- "$B/bruno/driver.c.txt" "$B/our12/driver.c.txt" "$B/our121/driver.c.txt"
else
    EARLIER=0; set -- - - -
fi
python3 -I "$HERE/mistakes.py" "$TP/fork/driver/driver.c" "$@" "$B" > "$B/list.txt" \
    || { cat "$B/list.txt"; echo "FAIL: mistakes.py"; exit 1; }

build() {   # build TEST SOURCE PROGRAM FLAGS...
    local test="$1" src="$2" out="$3"; shift 3
    $CC -I"$TP/fork/driver" -DDRIVER_FILE="\"$src\"" "$@" "$HERE/$test.c" -o "$out" 2> "$out.log"
}
# A mistake may make a program go round for ever: after 5 s of computing it is ended, with rc 152 (a run takes 0.1 s). Not by
# the clock: macOS looks at every new program before it starts it, one after the other, and 150 of them wait longer than that.
run() { { ( ulimit -t 5; exec "$1" > "$1.txt" 2>&1 ); } 2>/dev/null; }

for t in record reading; do
    build ${t}_test "$B/fork.inc" "$B/fork-$t" -DSHOW_LOG || { command grep error "$B/fork-$t.log" | head; echo "FAIL: ${t}_test does not build"; exit 1; }
    run "$B/fork-$t"; R=$?
    printf "%-8s " $t; command grep -aE "^(PASS|FAIL):" "$B/fork-$t.txt" || echo "no verdict, rc $R"
    [ $R = 0 ] || { BAD=1; command grep -aE "^(FAILED|BROKEN)" "$B/fork-$t.txt" | head -20; }
done

control() {   # control NAME PROGRAM TEXT: it must fail, and by this
    if [ "$(cat "$2.rc")" != 0 ] && command grep -aq "$3" "$2.txt"; then echo "the control, $1: fails as it must ($(command grep -ac "$3" "$2.txt") times: $3)"
    else echo "FAIL: the control, $1, does not show the fault: $3"; BAD=1; fi
}
if [ $EARLIER = 1 ]; then
build record_test "$B/bruno.inc" "$B/bruno1.1" -DTPD_BRUNO && { run "$B/bruno1.1"; echo $? > "$B/bruno1.1.rc"; } || { head "$B/bruno1.1.log"; echo 0 > "$B/bruno1.1.rc"; }
build reading_test "$B/our12.inc" "$B/our1.2" -DTPD_12 && { run "$B/our1.2"; echo $? > "$B/our1.2.rc"; } || { command grep error "$B/our1.2.log" | head; echo 0 > "$B/our1.2.rc"; }
build reading_test "$B/our121.inc" "$B/our1.2.1" -DTPD_121 && { run "$B/our1.2.1"; echo $? > "$B/our1.2.1.rc"; } || { command grep error "$B/our1.2.1.log" | head; echo 0 > "$B/our1.2.1.rc"; }
control "Bruno's 1.1" "$B/bruno1.1" "a move sent to a record that is not in the list"
control "our 1.2" "$B/our1.2" "the trackpad is DEAD after the"
control "our 1.2.1" "$B/our1.2.1" "a sleep that loses the trackpad\] the trackpad is DEAD after the"
if command grep -aq "^FAILED" "$B/our1.2.1.txt" && command grep -a "^FAILED\|^BROKEN" "$B/our1.2.1.txt" | command grep -avq "a sleep that loses the trackpad"
then echo "FAIL: our 1.2.1 fails before the sleep that loses the trackpad as well: the model or the test is wrong"; BAD=1; fi
else echo "not tried: the three earlier versions, which must fail (they are in the development history, not here)"
fi

if [ "${ONLY:-}" != fork ] && [ $BAD != 0 ]; then
    echo "the planted mistakes are not tried: while the driver itself or a control fails, every one of them would seem to be caught"
elif [ "${ONLY:-}" != fork ]; then
    N=0; LIVED=0; ENDLESS=0
    while read -r id what; do
        ( for t in record reading; do
              build ${t}_test "$B/m$id.inc" "$B/m$id-$t" && { run "$B/m$id-$t"; echo $? > "$B/m$id-$t.rc"; } || echo built > "$B/m$id-$t.rc"
          done ) &
        N=$((N + 1))
    done < "$B/list.txt"
    wait
    while read -r id what; do
        case "$(cat "$B/m$id-record.rc" 2>/dev/null)/$(cat "$B/m$id-reading.rc" 2>/dev/null)" in
            0/0) echo "SURVIVED: mistake $id: $what"; LIVED=$((LIVED + 1));;
            *built*|/*|*/) echo "mistake $id does not build: $what"; LIVED=$((LIVED + 1));;
            1/*|*/1) ;;                         # a check or a rule of the model said so
            *) if cat "$B/m$id-record.txt" "$B/m$id-reading.txt" | command grep -aqE "^(FAILED|BROKEN)"; then :         # and then it crashed
               else echo "no check failed, but it crashes or never ends ($(cat "$B/m$id-record.rc")/$(cat "$B/m$id-reading.rc")): mistake $id: $what"; ENDLESS=$((ENDLESS + 1)); fi;;
        esac
    done < "$B/list.txt"
    echo "$N planted mistakes, $LIVED not caught, $ENDLESS caught only by a crash or the time limit"
    [ $LIVED = 0 ] || BAD=1
fi
[ $BAD = 0 ] && echo "PASS: the host tests" || echo "FAIL: the host tests"
exit $BAD
