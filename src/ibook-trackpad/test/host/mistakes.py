#!/usr/bin/env python3
"""mistakes.py FORK_DRIVER BRUNO_DRIVER OUR_1.2 OUR_1.2.1 OUT -- the sources the host tests compile: OUT/fork.inc,
OUT/bruno.inc, OUT/our12.inc and OUT/our121.inc, with low memory's addresses turned into places in the model's gLow, and
OUT/mN.inc, the fork with one planted mistake each. Prints "N what" for each mistake. Never changes the originals. Every text
to be replaced must be there exactly once. A "-" for BRUNO_DRIVER, OUR_1.2 and OUR_1.2.1 leaves those three out."""
import re
import sys

fork_path, bruno_path, our12_path, our121_path, out = sys.argv[1:6]
MISTAKES = [
    # the pointer's record and the log
    ("the record is trusted, as in 1.1", "if (Listed(gCursor)) { gTrust = 0; return true; }", "return true;"),
    ("once trusted, always trusted", "if (Listed(gCursor)) { gTrust = 0; return true; }", "if (gTrust || Listed(gCursor)) return true;"),
    ("a record that is gone is disposed of", "if (gCursor && Listed(gCursor)) (void)CursorDeviceDisposeDevice(gCursor);",
     "(void)CursorDeviceDisposeDevice(gCursor);"),
    ("a loss is not reported to the task", "    AskForTask(gLostTick - gMadeTick > 60);", "    ;"),
    ("no second try after a failure", "if (!gCursor) { AskForTask(false); return false; }", "if (!gCursor) return false;"),
    ("a try at every report", "|| (!now && TickCount() - gNoteTick < 60)", ""),
    ("the request can be queued twice", "if (gNoteOn || gRemoving ||", "if (gRemoving ||"),
    ("the queue's flag is never cleared", "    gNoteOn = 0;\n    if (gRemoving) return;", "    if (gRemoving) return;"),
    ("the request stays when the driver goes", "if (gNoteOn) { (void)NMRemove(&gNote); gNoteOn = 0; }", ""),
    ("the record is not marked as ours", "dev->refCon = (long)&gBlk;", ""),
    ("the button is remembered over a loss", "    gButton = 0;\n    ControlKey(0);\n    gLost++;", "    gLost++;"),
    ("the old record is given to the panel", "    gCursor = dev;                                      /*", "    gCursor = gCursor; /*"),
    ("the log is written in a wake", "return !gPark && (!gWakeTick || TickCount() - gWakeTick > 300);", "return true;"),
    ("only the sleep is minded, not the wake", "return !gPark && (!gWakeTick || TickCount() - gWakeTick > 300);", "return !gPark;"),
    ("a line owed from a wake is forgotten", "    if (Owed() && LogOK()) AskForTask(false);", ""),
    ("the first line does not wait", "if (gSayLoad && gStage != kTpStRead && gStage != kTpStStopped && TickCount() - gInitTick < 180)", "if (0)"),
    ("the log has no end", "    if (gLgLines >= kLgLines) { gSayLoad =", "    if (0) { gSayLoad ="),
    ("a list that does not show it is believed", "gTrust = !Listed(dev);", "gTrust = 0;"),
    ("the button goes to a record that is gone", "if (down == gButton || !CursorThere()) return;", "if (down == gButton || !gCursor) return;"),
    ("a pointer that stays is said to move", "    gMoves = 0;\n    gMoved = 0;", "    gMoves = 0;\n    gMoved = 1;"),
    ("the program's name is the new one", "for (i = 0; i < sizeof gLostApp; i++) gLostApp[i] = kCurApName[i];", ""),
    ("a name that is none is written", "    if (!IsName(gLostApp)) gLostApp[0] = 0;", ""),
    # the reading: errors
    ("an error ends the reading, as in 1.1", "            Forget();\n            Trouble(st);", "            Forget();\n            gStage = kTpStStopped;"),
    ("our end of the pipe is not cleared", "gResetErr = fpResetPipe(gPipe);", ""),
    ("our end is cleared first, then the trackpad's", "gResetErr = fpResetPipe(gPipe);", "", "        gIo.pb.usbFlags = kUSBAddressRequest;", "        gResetErr = fpResetPipe(gPipe);\n        gIo.pb.usbFlags = kUSBAddressRequest;"),
    ("our end is cleared only if the trackpad agrees", "gResetErr = fpResetPipe(gPipe);", "if (st == noErr) gResetErr = fpResetPipe(gPipe);"),
    ("the trackpad's end is not cleared", "gIo.pb.usb.cntl.BRequest = kUSBRqClearFeature;  /* WValue 0", "gIo.pb.usb.cntl.BRequest = 0;  /* WValue 0"),
    ("the request to clear goes to the interface", "gIo.pb.usbFlags = kUSBAddressRequest;", ""),
    ("after an error it reads without clearing", "    default:              gNext = kTpStClear; break;", "    default:              gNext = kTpStRead; break;"),
    ("a refusal at once ends the reading", "        else Trouble(err);\n        Step();", "        else gStage = kTpStStopped;\n        Step();"),
    ("a refused block is believed to be out", "        gFlight = 0;\n        if (gStage == kTpStReset)", "        if (gStage == kTpStReset)"),
    ("no wait after an error", "gWait = gTries < 10 ? kFirstWait << gTries : kLastWait;", "gWait = 0;"),
    ("the waits do not grow", "gWait = gTries < 10 ? kFirstWait << gTries : kLastWait;", "gWait = kFirstWait;"),
    ("the waits grow without end", "gWait = gTries < 10 ? kFirstWait << gTries : kLastWait;", "gWait = kFirstWait << (gTries > 24 ? 24 : gTries);"),
    ("the errors in a row are never forgotten", "        gTries = 0;\n        gSayBack = 1;", "        gSayBack = 1;"),
    ("an error in Configure ends it", "if (st != noErr) { Trouble(st); break; }        /* fork: Trouble, Bruno's 1.1 stopped here */\n        gStage = kTpStSignal;",
     "if (st != noErr) { gStage = kTpStStopped; break; }\n        gStage = kTpStSignal;"),
    ("an error in the search for the pipe ends it", "if (st != noErr) { Trouble(st); break; }        /* fork: Trouble, Bruno's 1.1 stopped here */\n        gPipe = pb->usbReference;",
     "if (st != noErr) { gStage = kTpStStopped; break; }\n        gPipe = pb->usbReference;"),
    ("the button stays down over an error", "            Forget();\n            Trouble(st);", "            Trouble(st);"),
    ("a trackpad that is gone is asked for ever", "        Fail(err);                                      /* system hands us a new one when there is one again */\n        gStage = kTpStStopped;",
     "        gStage = gNext;\n        Step();"),
    ("too many calls inside each other", "if (gDepth >= kMaxDepth && gStage != kTpStWait) {", "if (0) {"),
    ("at the depth limit nothing more is sent, as in 1.1", "if (gDepth >= kMaxDepth && gStage != kTpStWait) { gNext = gStage; gWait = kFirstWait; gStage = kTpStWait; }",
     "if (gDepth >= kMaxDepth) return;"),
    # the reading: sleeps
    ("the read stays out in the sleep", "    if (gParkRead) gParkErr = fpAbortPipe(gPipe);", ""),
    ("the read that comes back goes out again", "    if (gPark) { gParkSt = st; gStage = kTpStParked; gBlk.stage = kTpStStopped; return; }", ""),
    ("the wake does not begin again", "    Begin();\n    Step();\n}", "}"),
    ("the wake believes the sleep goes on", "    gPark = 0;\n    gTries = gReinits = 0;", "    gTries = gReinits = 0;"),
    ("a sleep that is called off is not", "if (what == kNotifySystemSleepRevoke && gPark) Unpark();", ""),
    ("the wake gives the block a second time", "        return;\n    }\n    Begin();\n    Step();", "        gFlight = 0;\n    }\n    Begin();\n    Step();"),
    ("a read that stayed out is left alone", "        if (gStage == kTpStRead) (void)fpAbortPipe(gPipe);      /* that", "        /* that"),
    ("the wake aborts beside a request that is out", "        if (gStage == kTpStRead) (void)fpAbortPipe(gPipe);      /* that", "        (void)fpAbortPipe(gPipe);      /* that"),
    ("the wake reads without clearing the pipe", "!gSetUp ? kTpStConfigure : !gPipe ? kTpStReadMode : kTpStClear;", "!gSetUp ? kTpStConfigure : !gPipe ? kTpStReadMode : kTpStRead;"),
    ("an interface that is not set up is read", "!gSetUp ? kTpStConfigure : !gPipe ? kTpStReadMode : kTpStClear;", "kTpStClear;"),
    ("the raw mode is not asked for at the wake", "    gModeToo = 1;\n}", "}"),
    ("the raw mode is asked for after every error", "        gModeToo = 0;\n        break;", "        break;"),
    ("a wait from before the sleep is given twice", "        if (gPauseOn) return;                           /* one", "        /* one"),
    ("a wait from before the sleep moves the new chain", "    if (gRemoving || gStage != kTpStWait) return;", "    if (gRemoving) return;"),
    ("the old finger is remembered over the sleep", "    Forget();\n    gStage = !gIface", "    gStage = !gIface"),
    # the reading: a trackpad that has been lost, and its reset
    ("no answer is an error like any other", "return err == kUSBNotRespondingErr && gDevice;", "return false;"),
    ("a port that cannot be reset is asked", "return err == kUSBNotRespondingErr && gDevice;", "return err == kUSBNotRespondingErr;"),
    ("the port is in order, so nothing is done", "st == kUSBDeviceDisconnected || gTries > 1)", "st == kUSBDeviceDisconnected)"),
    ("it is reset at the first error", "st == kUSBDeviceDisconnected || gTries > 1)", "1)"),
    ("a port that is off gets another try first", "if (st == kUSBPortDisabled || st == kUSBDeviceSuspended ||", "if (st == kUSBDeviceSuspended ||"),
    ("a port that is suspended gets another try first", "if (st == kUSBPortDisabled || st == kUSBDeviceSuspended ||", "if (st == kUSBPortDisabled ||"),
    ("nothing connected is waited for without end", "(st == kUSBDeviceDisconnected && gTries < kGoneTries)", "st == kUSBDeviceDisconnected"),
    ("nothing connected is not waited for", "(st == kUSBDeviceDisconnected && gTries < kGoneTries)", "0"),
    ("a busy port is taken for one that is in order", "if (st == kUSBDeviceBusy || (st", "if ((st"),
    ("an error that stays never brings a reset", "(at >= kTpStPort || gTries >= kAnyError)", "at >= kTpStPort"),
    ("a reset that failed is not tried again at once", "(at >= kTpStPort || gTries >= kAnyError)", "gTries >= kAnyError"),
    ("an error in the reset ends it", "        gPortErr = st;\n        if (st != noErr) { Trouble(st); break; }", "        gPortErr = st;\n        if (st != noErr) { gStage = kTpStStopped; break; }"),
    ("an error in the search for the interface ends it", "        if (st != noErr) { Trouble(st); break; }\n        gConfig =", "        if (st != noErr) { gStage = kTpStStopped; break; }\n        gConfig ="),
    ("an error in the configuration ends it", "        if (st != noErr) { Trouble(st); break; }\n        gStage = kTpStNewIface;", "        if (st != noErr) { gStage = kTpStStopped; break; }\n        gStage = kTpStNewIface;"),
    ("an error in the new reference ends it", "        if (st != noErr) { Trouble(st); break; }\n        gIface =", "        if (st != noErr) { gStage = kTpStStopped; break; }\n        gIface ="),
    ("a refused question to the port is an error like any other", "        if (gStage == kTpStPort) PortSays(err);", "        if (0) PortSays(err);"),
    ("the reset is asked for with the interface's reference", "    return gDevice ? gDevice : gIface;", "    return gIface;"),
    ("a wait is given with the interface's reference", "Blank(&gPause, Own(), PauseDone);", "Blank(&gPause, gIface, PauseDone);"),
    ("the clock is given with the interface's reference", "Blank(&gClock, Own(), ClockDone);", "Blank(&gClock, gIface, ClockDone);"),
    ("the trackpad gets no configuration", "        gStage = kTpStSetConfig;", "        gStage = kTpStNewIface;"),
    ("the old interface is used after the reset", "        gIface = 0;                                     /* first", "        /* first"),
    ("after a reset the interface is thought to be set up", "        gSetUp = 0;\n        gResets++;", "        gResets++;"),
    ("a wake in the middle of a reset does nothing", "    if (!gGiven || gRemoving) return;", "    if (!gIface || gRemoving) return;"),
    ("a wake in the middle of a reset has no interface", "    gStage = !gIface ? kTpStReset : !gSetUp", "    gStage = !gSetUp"),
    ("the same interface once more, and it begins again", "    if (gGiven == ref && !gRemoving) return noErr;", "    if (gIface == ref && !gRemoving) return noErr;"),
    ("a mode request that nobody answers is passed over", "    if (Silent(err)) Trouble(err);\n    else { Fail(err); gStage = next; }", "    { Fail(err); gStage = next; }"),
    ("the trackpad may go on signalling", "        gStage = gSignal & 2 ? kTpStNoSignal : kTpStReadMode;", "        gStage = kTpStReadMode;"),
    ("the signal is forbidden though it is off", "        gStage = gSignal & 2 ? kTpStNoSignal : kTpStReadMode;", "        gStage = kTpStNoSignal;"),
    ("the trackpad's own reference is not checked", "(size != sizeof device || !device || device == ref)", "0"),
    ("the registry's entry is not given back", "    (void)entryDispose(&entry); ", "    "),
    ("without the reset's calls the driver does not run", "    gDeviceErr = err;                                   /* the reset's", "    if (err == noErr) err = Find(conn, \"\\pUSBPortStatus\", &fpPortStatus);\n    gDeviceErr = err; /* the reset's"),
    ("the log says nothing of the resets", "        if (gResets != gWakeResets) {", "        if (0) {"),
    ("the log's port is the one of an earlier wake", "        gPortAsked = 0;\n", ""),
    ("the log's first read is the one of an earlier wake", "        gAgain = 0;\n", ""),
    # the reading: the level at rest
    ("the first report is always taken for rest, as in 1.1", "if (gLastTick - gFreshTick < kFreshTicks || Risen()) gMotion.started = 0;", "gMotion.started = 0;"),
    ("the level at rest is never taken anew", "if (gLastTick - gFreshTick < kFreshTicks || Risen()) gMotion.started = 0;", ";"),
    ("only a level that has risen is taken anew", "if (gLastTick - gFreshTick < kFreshTicks || Risen()) gMotion.started = 0;", "if (Risen()) gMotion.started = 0;"),
    ("a level that has risen is not seen", "if (gLastTick - gFreshTick < kFreshTicks || Risen()) gMotion.started = 0;", "if (gLastTick - gFreshTick < kFreshTicks) gMotion.started = 0;"),
    ("the slightest rise counts", "#define kRisen      5 ", "#define kRisen      1 "),
    ("a small rise is overlooked", "#define kRisen      5 ", "#define kRisen      9 "),
    ("the wait for the level is ten seconds long", "#define kFreshTicks 30UL ", "#define kFreshTicks 600UL "),
    ("a mode request is not minded", "        Fresh();                                        /* fork: every", "        /* fork: every"),
    ("a wake without a mode request is not minded", "    Fresh();                                            /* for the way", "    /* for the way"),
    ("every report is taken for the first", "        gFresh = 0;\n        if (gLastTick", "        if (gLastTick"),
    # the reading: halves, the quiet, the clock, the end
    ("a read of one report, as in 1.1", "#define kReadLen         128 ", "#define kReadLen         81 "),
    ("the raw mode is asked for 20 times and never again, as in 1.1", "(gReinits < kMaxReinits || gLastTick - gReinitTick > kReinitTicks)", "gReinits < kMaxReinits"),
    ("the raw mode is asked for without end", "(gReinits < kMaxReinits || gLastTick - gReinitTick > kReinitTicks)", "1"),
    ("half a report is taken for the mouse mode", "if (n > kPacket || n == kTpReportLen - kPacket) gCut++;", "if (n > kPacket) gCut++;"),
    ("two packets are taken for the mouse mode", "if (n > kPacket || n == kTpReportLen - kPacket) gCut++;", "if (n == kTpReportLen - kPacket) gCut++;"),
    ("a report of the mouse mode is taken for a half", "if (n > kPacket || n == kTpReportLen - kPacket) gCut++;", "if (n > 8) gCut++;"),
    ("the trackpad is never asked to be quiet", "else if (gUsed && gLastTick - gUsedTick > kQuietTicks) {", "else if (0) {"),
    ("it is asked for ever", "        gUsed = 0;                                      /* once", "        /* once"),
    ("it is asked under a resting finger", "if (gMotion.touching || gButton || gLastTick - before > kGapTicks) gUsedTick = gLastTick;", "if (gLastTick - before > kGapTicks) gUsedTick = gLastTick;"),
    ("it is asked at the first touch after a pause", "if (gMotion.touching || gButton || gLastTick - before > kGapTicks) gUsedTick = gLastTick;", "if (gMotion.touching || gButton) gUsedTick = gLastTick;"),
    ("no line without a report", "    if (gSayWake || gSayQuiet) AskForTask(true);", ""),
    ("the clock is started once only", "    gClockOn = 0;\n    if (gRemoving || gPark) return;", "    if (gRemoving || gPark) return;"),
    ("the clock is given twice", "    if (gClockOn || gRemoving || !gGiven) return;", "    if (gRemoving || !gGiven) return;"),
    ("a clock from before the sleep is the last", "    if (gOweWake || gOweQuiet) StartClock();            /*", "    /*"),
    ("the errors' lines have no end", "        if (gBacks < kBackLines) {", "        if (1) {"),
    ("a read is left out when the driver goes", "    if (gFlight && gStage == kTpStRead) (void)fpAbortPipe(gPipe);       /* fork: nor must Done; refused if the pipe is gone */", ""),
    ("a block of the old interface is waited for", "    gFlight = gPark = gSetUp = gModeToo = gUsed = 0;", "    gPark = gSetUp = gModeToo = gUsed = 0;"),
    ("handed back in a sleep, it stays parked", "    gFlight = gPark = gSetUp = gModeToo = gUsed = 0;", "    gFlight = gSetUp = gModeToo = gUsed = 0;"),
    ("the old delays are waited for", "    gPauseOn = gClockOn = gOweWake = gOweQuiet = 0;", "    gOweWake = gOweQuiet = 0;"),
]


def once(s, old, new, why):
    if s.count(old) != 1:
        sys.exit("%s: found %d times, not once: %s" % (why, s.count(old), old))
    return s.replace(old, new)


def host(s, name):
    n = 0
    for at in ("0x29A", "0x2AA", "0x910", "0x82C", "0x174"):
        s, k = re.subn(r"\(((?:const |volatile |const volatile )*\w+ \*)\)%s\b" % at, r"(\1)(gLow + %s)" % at, s)
        n += k
    if n != (4 if name == "bruno" else 5):
        sys.exit("%s: %d of low memory's addresses found" % (name, n))
    return s


fork = host(open(fork_path, encoding="utf-8").read(), "fork")
sources = [("fork", fork)]
if bruno_path != "-":
    bruno = host(open(bruno_path, encoding="utf-8").read(), "bruno")
    our12 = host(open(our12_path, encoding="utf-8").read(), "our 1.2")
    our121 = host(open(our121_path, encoding="utf-8").read(), "our 1.2.1")
    bruno = once(bruno, '{ "\\pTrackpad Driver", 3, 0,', "{ { 15 }, 3, 0,", "bruno")
    bruno = once(bruno, "USBDriverDescription TheUSBDriverDescription",
                 "struct { UInt32 a, b; UInt16 c[4]; UInt8 d[5]; struct { UInt8 n[32], e, f, g[4]; } t; UInt32 o; } TheUSBDriverDescription", "bruno")
    sources += [("bruno", bruno), ("our12", our12), ("our121", our121)]
for name, text in sources:
    open(out + "/%s.inc" % name, "w", encoding="utf-8").write(text)
for k, (what, *swaps) in enumerate(MISTAKES):       # one pair of texts, or two
    text = fork
    for old, new in zip(swaps[::2], swaps[1::2]):
        text = once(text, old, new, what)
    open(out + "/m%d.inc" % k, "w", encoding="utf-8").write(text)
    print(k, what)
