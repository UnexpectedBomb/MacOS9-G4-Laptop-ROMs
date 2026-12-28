#!/usr/bin/env python3
"""Static interrupt-path audit for the iBook Sound fork (fork/).

BFSes the call graph from the routines that run below task level and reports every task-level-only primitive they
can reach. Comments and string literals are stripped FIRST (a name inside a comment is a phantom edge). output.c
includes hardware.h, sleepwake.h and soundlog.h as text, so the four files are audited as one. Function-like macros
(#define NAME(args) body, one line) are audited as functions: SwTickTail's SW_POST_LOG() is followed into NMInstall.

Below task level: Bruno's timer task (Tick, a Time Manager task: interrupt level) and the sleep-queue procedure
(SwSleepProc: the Power Manager calls it at whatever level it sleeps from, so treated as interrupt level). Bruno's
FillBlock calls the mixer's SoundComponentGetSourceData from Tick: that is how an 'sdev' component works (Apple's own
call their mixers at interrupt time), and it is Bruno's design, so it is not in FORBIDDEN.

Run it again after any change that moves work between execution levels, and after any change to a function that runs at
interrupt level. build-sound.sh runs it before every build.

    python3 -I irq-audit.py        exit 0 = clean
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FORK = os.path.join(HERE, "fork")
SOURCES = [os.path.join(FORK, "extension", "output.c"),
           os.path.join(FORK, "common", "hardware.h"),
           os.path.join(FORK, "extension", "sleepwake.h"),
           os.path.join(FORK, "extension", "soundlog.h")]

ENTRIES = ["Tick", "SwSleepProc"]

FORBIDDEN = {
    # The File Manager: synchronous; from an interrupt it hangs the machine with no NMI (r18, n4, r95).
    "FSWrite": "File Manager", "FSRead": "File Manager", "FlushVol": "File Manager", "FSpCreate": "File Manager",
    "FSpOpenDF": "File Manager", "FSMakeFSSpec": "File Manager", "SetFPos": "File Manager", "GetEOF": "File Manager",
    "FSClose": "File Manager", "FSpDelete": "File Manager", "FSpRename": "File Manager",
    "FindFolder": "Folder Manager (File Manager)",
    # The fork's log (soundlog.h): the File Manager and its text. Every one of them is task level by design.
    "SlLocate": "the log (FindFolder)", "SlEmit": "the log (File Manager)", "SlF": "the log (vsnprintf)",
    "SlRotate": "the log (File Manager)", "SlFcr": "the log's text", "SlCell": "the log's text", "SlDma": "the log's text",
    "SlGpio": "the log's text", "SlI2c": "the log's text", "SlSnap": "the log's text", "SlDiff": "the log's text",
    "SlStamp": "the log's text (SecondsToDate)", "SlRec": "the log's text", "SlFlush": "the log (File Manager)",
    "SlStart": "the log (File Manager)", "SlNMResp": "the log's NM response (task level)",
    "SwTake": "the ring's consumer (task level by design: one consumer)",
    # Text formatting: newlib's shared reentrancy state may be in use by the task-level code underneath.
    "snprintf": "newlib formatting (shared state)", "vsnprintf": "newlib formatting (shared state)",
    "strcat": "newlib (the log's text)", "GetDateTime": "the clock (the log's)",
    "SecondsToDate": "the clock (the log's, task level)",
    # Bruno's sound preferences: the File Manager and the Memory Manager.
    "LoadSettings": "the sound preferences (File Manager)", "SaveSettings": "the sound preferences (File Manager)",
    "GetSoundPreference": "the sound preferences (File Manager)", "SetSoundPreference": "the sound preferences (File Manager)",
    # Allocators and the Memory Manager.
    "NewHandle": "allocator", "DisposeHandle": "allocator", "NewPtr": "allocator", "NewPtrSys": "allocator",
    "NewPtrClear": "allocator", "NewPtrSysClear": "allocator", "DisposePtr": "allocator",
    "NewRoutineDescriptor": "Mixed Mode allocator", "NewTimerUPP": "Mixed Mode allocator",
    "MemAllocatePhysicallyContiguous": "allocator", "MemDeallocatePhysicallyContiguous": "allocator",
    "PrepareMemoryForIO": "I/O preparation (task level)", "CheckpointIO": "I/O preparation (task level)",
    "SetZone": "Memory Manager", "GetZone": "Memory Manager", "SystemZone": "Memory Manager", "List": "allocator",
    # The Name Registry and the machine check.
    "RegistryEntryIDInit": "Name Registry", "RegistryEntryIterateCreate": "Name Registry",
    "RegistryEntrySearch": "Name Registry", "RegistryPropertyGet": "Name Registry",
    "RegistryEntryIterateDispose": "Name Registry", "IsOurMachine": "Name Registry", "FindMacIO": "Name Registry",
    # Installation and removal: the sleep queue, the shutdown queue, the Time Manager, the NM, the mixer.
    "SleepQInstall": "sleep queue install", "SleepQRemove": "sleep queue remove",
    "ShutDwnInstall": "shutdown queue", "ShutDwnRemove": "shutdown queue",
    "InsXTime": "Time Manager install", "RmvTime": "Time Manager remove",
    "PrimeTime": "Time Manager (allowed only where the timer task re-arms itself)",
    "NMInstall": "Notification Manager (allowed only in SW_POST_LOG, the tick's queueing of the log's response)",
    "NMRemove": "Notification Manager (the response's, and the stop's)",
    "OpenMixerSoundComponent": "the mixer (task level)", "CloseMixerSoundComponent": "the mixer (task level)",
    "StartHardware": "the start (task level)", "StopHardware": "the stop (task level)",
    "InitOutputDevice": "the start (task level)", "OnShutDown": "the shutdown procedure (task level)",
    "SetUpCodec": "the start's codec writes (task level; the wake's are SetUpCodecEx's, by design)",
}

# Calls that ARE reachable below task level on purpose, each with its reason. Never add one to silence a surprise.
ALLOWED = {
    # NMInstall only enqueues; the Notification Manager is documented as callable at interrupt time, and it is how
    # Sleep Assistant, the USB 2.0 driver, Keyboard Light and CPU Speed reach task level.
    ("SW_POST_LOG", "NMInstall"),
    # A Time Manager task re-arming itself is the Time Manager's documented pattern (Bruno's Tick, unchanged).
    ("Tick", "PrimeTime"),
}

# Every function the audit must have parsed, or a body would go unaudited.
MUST = ["Tick", "SwSleepProc", "SwTickHead", "SwTickTail", "SwRestore", "SwCodecStep", "SwCodecTry", "SwCellBack",
        "SwDmaRestart", "SwDmaStop", "SwSnapNow", "SwMute", "SwPutN", "SetUpCodecEx", "CodecWrite", "WaitIsr", "Stop",
        "I2cWhere", "Route", "FillBlock", "CopyFrames", "SwSpinUs", "SwElapsedUs", "SW_POST_LOG", "SW_NOW",
        "SW_CAS", "SW_SPIN_US", "SW_FLUSH", "SW_ELAPSED_US", "SlNMResp", "SlFlush", "SlStart", "SwTake"]


def strip(t):
    out, i, n = [], 0, len(t)
    while i < n:
        c = t[i]
        if c == "/" and i + 1 < n and t[i + 1] == "*":
            j = t.find("*/", i + 2)
            i = (j + 2) if j != -1 else n
            out.append(" ")
        elif c == "/" and i + 1 < n and t[i + 1] == "/":
            j = t.find("\n", i)
            i = j if j != -1 else n
            out.append(" ")
        elif c in "\"'":
            q, i = c, i + 1
            while i < n and t[i] != q:
                i += 2 if t[i] == "\\" else 1
            i += 1
            out.append(" ")
        else:
            out.append(c)
            i += 1
    return "".join(out)


def main():
    clean = "\n".join(strip(open(p, encoding="utf-8", errors="replace").read()) for p in SOURCES)
    fn_re = re.compile(r"^[A-Za-z_][A-Za-z0-9_ \t\*]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{]*?\)\s*\{", re.M | re.S)
    funcs = {}
    for m in fn_re.finditer(clean):
        name, start = m.group(1), m.end() - 1
        depth, i, n = 0, start, len(clean)
        while i < n:
            if clean[i] == "{":
                depth += 1
            elif clean[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        funcs[name] = funcs.get(name, "") + clean[start:i] + "\n"
    # function-like macros: one line each here (the hooks of output.c)
    for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_][A-Za-z0-9_]*)\(([^)]*)\)[ \t]*(.*)$", clean, re.M):
        funcs[m.group(1)] = funcs.get(m.group(1), "") + m.group(3) + "\n"
    call_re = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
    callees = {f: set(call_re.findall(b)) - {f} for f, b in funcs.items()}

    missing = [f for f in MUST if f not in funcs]
    if missing:
        print("!! not parsed as functions: %s -- the audit would miss their bodies" % " ".join(missing))
        sys.exit(2)
    findings, allowed_hits = [], []
    seen, q = {}, collections.deque()
    for e in ENTRIES:
        seen[e] = [e]
        q.append(e)
    while q:
        fn = q.popleft()
        for c in sorted(callees.get(fn, ())):
            if c in FORBIDDEN:
                (allowed_hits if (fn, c) in ALLOWED else findings).append((seen[fn] + [c], FORBIDDEN[c]))
            if c in funcs and c not in seen and c not in FORBIDDEN:
                seen[c] = seen[fn] + [c]
                q.append(c)

    print("audited %s: %d functions and macros, %d reachable below task level: %s"
          % (", ".join(os.path.relpath(p, HERE) for p in SOURCES), len(funcs), len(seen), " ".join(sorted(seen))))
    for path, why in allowed_hits:
        print("  (allowed by design) %s\n    %s" % (why, " -> ".join(path)))
    unused = sorted(a for a in ALLOWED if not any(p[-2:] == list(a) for p, _w in allowed_hits))
    for a in unused:
        print("  (an ALLOWED entry no path uses: %s -> %s; remove it if the design changed)" % a)
    if not findings:
        print("CLEAN -- no task-level-only primitive is reachable below task level.")
        sys.exit(0)
    print("!! %d VIOLATION(S):" % len(findings))
    for path, why in findings:
        print("  %s\n    %s" % (why, " -> ".join(path)))
    sys.exit(1)


main()
