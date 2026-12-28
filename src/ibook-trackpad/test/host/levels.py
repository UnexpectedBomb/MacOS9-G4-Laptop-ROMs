#!/usr/bin/env python3
"""levels.py DRIVER_FOLDER -- what the trackpad driver can reach at interrupt level, read from its sources.

Done, PauseDone and ClockDone are the completion routines Apple's USB library calls: at secondary interrupt level, or from
inside a call of ours. From them the call graph is followed through driver.c, tplog.h and motion.h, comments and strings
taken out first (a function's name in a comment is no call). Everything outside those files that is reached must be on the
list of calls that are safe there; anything else ends with an error. A function that is only pointed to (NoteDone, by the
Notification Manager's record) is no call: it runs at system task time, later."""
import re
import sys

ROOTS = ("Done", "PauseDone", "ClockDone")
SAFE = {
    "TickCount", "NMInstall",                                               # both documented for interrupt level
    "CursorDeviceNextDevice", "CursorDeviceMove", "CursorDeviceButtonDown", "CursorDeviceButtonUp",
    # Apple's USB library, by the pointers LoadUSB fills in. "Unless otherwise specified, all of the USL functions are safe to
    # be called from either secondary interrupt level or from system task level" (Apple's USB document of 12/23/99, page 103),
    # and nothing else is specified for these
    "fpConfigureInterface", "fpDeviceRequest", "fpFindNextPipe", "fpIntRead", "fpDelay", "fpResetPipe",
    "fpPortStatus", "fpResetDevice", "fpFindNextInterface", "fpSetConfiguration", "fpNewInterfaceRef",
}
WORDS = {"if", "while", "for", "switch", "return", "sizeof", "defined", "offsetof", "_Static_assert"}


def clean(s):
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', " ", s, flags=re.S)


text = "\n".join(clean(open(sys.argv[1] + "/" + f, encoding="utf-8").read()) for f in ("driver.c", "tplog.h", "motion.h"))
macros = set(re.findall(r"^\s*#define\s+(\w+)\(", text, re.M))
text = re.sub(r"^\s*#.*$", " ", text, flags=re.M)
body = {}
for m in re.finditer(r"^(?:static\s+|pascal\s+|inline\s+)*[\w\s\*]*?\b(\w+)\s*\(([^;{}()]*)\)\s*\{", text, re.M):
    if m[1] in WORDS:
        continue
    depth, i = 1, m.end()
    while depth:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
    body[m[1]] = text[m.end():i]

for r in ROOTS:
    if r not in body:
        sys.exit("levels: no function " + r)
came, todo, outside = {r: None for r in ROOTS}, list(ROOTS), {}
while todo:
    f = todo.pop()
    for g in re.findall(r"\b([A-Za-z_]\w*)\s*\(", body[f]):
        if g in body:
            if g not in came:
                came[g] = f
                todo.append(g)
        elif g not in WORDS and g not in macros:
            outside.setdefault(g, f)


def way(f):
    return f if came.get(f) is None else way(came[f]) + " > " + f


bad = {g: f for g, f in outside.items() if g not in SAFE}
print("levels: %d functions of ours at interrupt level: %s" % (len(came), ", ".join(sorted(came))))
print("levels: they call %s" % ", ".join(sorted(outside)))
for g, f in sorted(bad.items()):
    print("levels: %s is NOT on the list of calls that are safe there: %s > %s" % (g, way(f), g))
never = sorted(set(body) - set(came))
print("levels: only at task level: %s" % ", ".join(never))
sys.exit(1 if bad else 0)
