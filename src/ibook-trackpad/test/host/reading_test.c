/* reading_test.c -- the reading of the trackpad over sleeps and errors: driver.c, exactly as it runs on the iBook (reports
 * of 81 bytes in two packets, Bruno's motion code), against the model in model.h. run-test.sh builds it around our fork,
 * which must pass everything; around our own 1.2 (TPD_12) and 1.2.1 (TPD_121), which must fail (the controls: the model shows
 * the faults the iBook had with them, a trackpad whose pipe a sleep had blocked, and one that a sleep had lost);
 * and around the fork with one mistake each. */
#include "model.h"
#include DRIVER_FILE

/* ---- the trackpad's reports ---- */
static void frame(UInt8 *d)                     /* as TpAxes reads them: 16 sensors for each direction */
{
    int i, k;
    memset(d, 0, 81);
    for (i = 0; i < 16; i++) {
        int x = pad.rest + (i > 7 ? pad.slope : 0), y = x;
        if (pad.x >= 0) {
            k = i * 4 - pad.x; if (k < 0) k = -k; if (k < 10) x += 40 - 4 * k;
            k = i * 4 - 20; if (k < 0) k = -k; if (k < 10) y += 40 - 4 * k;
        }
        d[(i < 8 ? 5 * i + 2 : 5 * (i - 8) + 4)] = (UInt8)x;
        d[(i < 8 ? 5 * i + 1 : 5 * (i - 8) + 3)] = (UInt8)y;
    }
    d[80] = (UInt8)pad.button;
}
static int reportsSent;
static void one(void)
{
    UInt8 d[81];
    if (asleep || !device || silent()) return;
    if (pad.x >= 0 || pad.button) pad.sends = 1;
    if (!pad.raw) {                             /* the mouse mode: a few bytes, and only while it is touched */
        UInt8 m[64] = { (UInt8)pad.button, 1 };
        if (pad.x >= 0 || pad.button) (void)send(m, pad.mouseLen, 0);
        return;
    }
    if (!pad.sends && !pad.extra) return;
    frame(d);
    if (!send(d, 81, pad.second ? 64 : 0)) return;
    pad.second = 0;
    reportsSent++;
    if (!pad.sends) pad.extra--;
}
static int tasks = 1;                           /* 0: a program that lets nobody else run (a game) */
static void tick(void)
{
    now++;
    if (asleep) return;
    dueDelays();
    answer();
    if (silent() && find('i') >= 0) back(find('i'), -6911, 0);  /* the controller asks three times, and nobody answers */
    one(); one();
    if (tasks) systemTask();
}
static void ticks(int n) { while (n--) tick(); }

static long moves(void) { return nRecs ? newest()->moves : 0; }
static int works(void)                          /* a stroke with one finger: does the pointer follow? */
{
    long before = moves();
    int i, n;
    for (i = 0; i < 40; i++) { pad.x = 12 + i / 2; tick(); }
    pad.x = -1;
    ticks(10);
    n = (int)(moves() - before);
    return n > 10;
}
static int startUp(void) { int i; for (i = 0; i < 60 && find('i') < 0; i++) tick(); return find('i') >= 0; }
static void sleepFor(int t) { announce(); now += (UInt32)t; wake(); }
static void cutReport(void)                     /* the bus stops between the two packets of a report */
{
    UInt8 d[81];
    int i = find('i');
    pad.x = -1;
    frame(d);
    CHECK(i >= 0, "no read is out that could be cut");
    if (i < 0) return;
    memcpy(outs[i].pb->usbBuffer, d, 64);
    outs[i].got = 64;
    ourToggle ^= 1;
    pad.toggle ^= 1;
}

int main(void)
{
    int i, k, n, t;
    long before;
    front("Finder");

    gStep = "start";
    load(4);
    CHECK(startUp(), "it is not reading");
    CHECK(pad.raw && pad.modeWrites == 1, "the raw mode: %d, asked for %d times", pad.raw, pad.modeWrites);
    ticks(300);
    CHECK(reportsSent == 2, "%d reports before the first touch", reportsSent);
    CHECK(works(), "the pointer does not follow the finger");
    CHECK(pad.sends && inLog("It is reading the trackpad"), "no first line in the log");
#if !defined(TPD_12) && !defined(TPD_121)
    CHECK(!pad.signal && pad.forbidden == 1, "it may still signal, forbidden %d times", pad.forbidden);
    CHECK(inLog("signal to wake the Mac was on, and was forbidden with 0. Its USB port can be reset. "), "no word about its signal and its port");
    CHECK(gDevice == device && !entries, "its own reference is %x, not %x", gDevice, device);
#endif

    gStep = "a sleep while it sends, cut between two packets";      /* as the iBook did with 1.2 */
    ticks(600);
    cutReport();
    sleepFor(100);
    ticks(120);
    CHECK(works(), "the trackpad is DEAD after the sleep");
#ifdef TPD_12
    gStep = "the wake after that";
    sleepFor(100);
    ticks(120);
    CHECK(works(), "the trackpad is DEAD after the next sleep as well");
    printf("reads refused because the pipe is stalled: %d\n", refused);
    return verdict();
#else
    ticks(600);
    CHECK(inLog("wake 1,") && inLog("the read was taken back: 0, -6982 (taken back)") && inLog("Now it is reading"), "no line about the wake");
    CHECK(gBlk.readErrors == 0 && gCut == 0, "%d errors, %d halves: the read was not taken back", (int)gBlk.readErrors, (int)gCut);

    gStep = "a sleep that loses the trackpad";                      /* as the iBook did with 1.2.1 */
    announce(); now += 100; pad.lost = 1; wake();
    ticks(60);
    CHECK(works(), "the trackpad is DEAD after the sleep that lost it");
#ifdef TPD_121
    ticks(60 * 70);
    sleepFor(100);
    ticks(120);
    CHECK(works(), "the trackpad is DEAD after the next sleep as well");
    return verdict();
#else
    CHECK(resets == 1 && !pad.signal && pad.forbidden == 1 && gBlk.readErrors == 0, "%d resets, %d errors, its signal %d, forbidden %d times", resets,
          (int)gBlk.readErrors, pad.signal, pad.forbidden);
    ticks(600);
    CHECK(inLog("the trackpad's -6911 (no answer from the trackpad). Its USB port was asked and said 0. The port was reset 1 times, the last time with 0. "
                "The first read went out ") && linesOf("Now it is reading") == 2, "no line about the wake");
    CHECK(inLog("; its USB port was reset 1 times.\r"), "no line about its coming back");
    sleepFor(50); ticks(700);
    CHECK(works() && resets == 1, "the pointer does not follow the finger, or %d resets", resets);
    CHECK(linesOf("Now it is reading") == 3 && linesOf("Its USB port was asked and said") == 1 && linesOf("The port was reset") == 1
          && linesOf("The first read went out 5 ticks after the wake") == 2, "the line about the wake after it speaks of the one before");

    gStep = "the port cannot be asked";
    portRefuses = -6990;
    n = resets; pad.sends = 1; ticks(20); pad.lost = 1; ticks(60);
    CHECK(works() && resets == n + 1, "the pointer does not follow the finger, or %d resets", resets - n);
    portRefuses = 0;

    gStep = "every way of losing it";
    for (i = 0; i < 32; i++) {
        int sleeps = i & 1, what = i / 2 % 8;
        pad.x = i & 16 ? 20 : -1;
        pad.sends = 1; ticks(100);
        n = resets; k = given;
        if (sleeps) announce();
        if (sleeps) now += 50;
        if (what != 1 && what != 2) pad.lost = 1;                   /* it has forgotten its address */
        if (what == 1) port = kOff;                                 /* or its port is off, or suspended */
        if (what == 2) port = kSuspended;
        if (what == 3) portChange = 1;                              /* there was a change that nobody has seen to */
        if (what >= 4) portBusy = what - 3;                         /* the hub driver is busy, one time to four */
        pad.x = -1;
        if (sleeps) wake();
        if (what == 0) { ticks(5); CHECK(resets == n, "case %d: a reset before a second try", i); }
        if (what == 3) { ticks(15); CHECK(resets == n, "case %d: a reset before the system could see to the change", i); }
        ticks(what == 1 || what == 2 ? 20 : what == 0 ? 25 : what == 3 ? 85 : 240);      /* off or suspended: at once; busy: up to 3 s */
        CHECK(find('i') >= 0 && port == kOn && !pad.lost, "case %d: it does not read", i);
        CHECK(resets - n == 1, "case %d: %d resets", i, resets - n);
        CHECK(given - k < 40, "case %d: %d blocks", i, given - k);
        CHECK(works() && pad.raw && !pad.signal, "case %d: the pointer does not follow the finger", i);
        CHECK(newest()->buttons == 0 && !gMotion.touching, "case %d: the finger is still there", i);
        portChange = portBusy = 0;
    }

    gStep = "errors on the way through the reset";
    for (i = 0; i < 40; i++) {                  /* each step once: ended with an error, no answer, the next refused, or a sleep there */
        int step = i / 4;
        pad.sends = 1; ticks(100);
        n = resets;
        port = kOff;                            /* the read's end, the port, the reset, the next interface, its configuration ... */
        ticks(1);
        for (k = 0; k < step; k++) {
            for (t = 0; t < 20 && find('R') >= 0 && k; t++) { now++; dueDelays(); if ((int)(frameNow() - outs[find('R')].due) >= 0) break; }
            answer();
        }
        CHECK(transfers() == 1 && find('i') < 0, "case %d: nothing is out", i);
        switch (i & 3) {
        case 0: failNext = -6990; break;
        case 1: failNext = -6911; break;
        case 2: refuseNext = -6990; break;
        case 3:                                 /* it ends in the sleep, or only after the wake; the setting up is broken off by it */
            announce(); now += 50;
            if (i & 4) { asleep = 0; if (step == 5) failNext = kUSBAbortedError; answer(); asleep = 1; }
            wake();
            break;
        }
        ticks(140);
        CHECK(!failNext && !refuseNext, "case %d: no error came", i);
        if (i == 26 || i == 28 || i == 30 || i == 32) {     /* the raw mode itself was refused: the first touch brings it back */
            CHECK(!pad.raw, "case %d: the raw mode was not refused", i);
            (void)works();
        }
        CHECK(works() && pad.raw && !pad.signal, "case %d, %d resets: the pointer does not follow the finger", i, resets - n);
        CHECK(resets - n <= 3, "case %d: %d resets", i, resets - n);
        failNext = refuseNext = 0;
    }

    gStep = "every read ends with an error until the port is reset";
    for (i = 0; i < 3; i++) {
        pad.sends = 1; ticks(100);
        n = resets; k = (int)gBlk.readErrors;
        pad.stuck = i == 0 ? -6912 : i == 1 ? -6915 : -6908;
        ticks(60 * 5);
        CHECK(resets == n + 1 && (int)gBlk.readErrors - k == 5, "case %d: %d resets after %d errors", i, resets - n, (int)gBlk.readErrors - k);
        CHECK(works() && pad.raw, "case %d: the pointer does not follow the finger", i);
    }

    gStep = "it does not know its own signal";
    unload();
    pad.refusesSignal = 1;
    load(4);
    CHECK(startUp() && works(), "the pointer does not follow the finger");
    CHECK(inLog("signal to wake the Mac was not read, -6912 (the trackpad refused), and was forbidden with -6912 (the trackpad refused). "), "no word about it");
    unload();
    pad.refusesSignal = 0;

    gStep = "the driver cannot find the trackpad's own reference";  /* then it is the driver that 1.2.1 was */
    for (i = 1; i <= 5; i++) {
        noDevice = i;
        load(4);
        CHECK(startUp() && works() && !gDevice, "case %d: the pointer does not follow the finger", i);
        CHECK(!pad.signal, "case %d: it may still signal", i);
        n = resets;
        sleepFor(50);
        ticks(30);
        CHECK(works(), "case %d: the pointer does not follow the finger after a sleep", i);
        pad.sends = 1; ticks(30);
        failNext = -6911;
        ticks(30);
        CHECK(works(), "case %d: the pointer does not follow the finger after an error", i);
        k = given;
        pad.deaf = 1;
        ticks(60 * 60);
        CHECK(given - k < 100, "case %d: %d blocks in a minute", i, given - k);
        pad.deaf = 0;
        ticks(60 * 61);
        CHECK(works() && resets == n, "case %d: the pointer does not follow the finger, or %d resets", i, resets - n);
        CHECK(inLog("Its USB port can NOT be reset, error -"), "case %d: no word about the port", i);
        unload();
    }
    noDevice = 0;

    gStep = "taken away in the middle of a reset";
    for (i = 0; i < 14; i++) {                  /* and with a clock that began before it (a wake's ten seconds) */
        load(4);
        CHECK(startUp() && works(), "case %d: the pointer does not follow the finger", i);
        sleepFor(50); ticks(100);
        pad.sends = 1; port = kOff; ticks(1);
        for (k = 0; k < i; k++) { now += 7; answer(); }
        CHECK(transfers() == 1, "case %d: nothing is out", i);
        unload();
        ticks(700);
    }
    load(4);
    CHECK(startUp() && works(), "the pointer does not follow the finger");

    gStep = "the same reference once more after a reset";
    pad.sends = 1; port = kOff; ticks(60);
    CHECK(find('i') >= 0 && gIface != 4 && gGiven == 4, "no reset");
    k = given; n = (int)gBlk.inits;
    atTask = 1;
    CHECK(TheClassDriverPluginDispatchTable.initInterface(1, &mouse, nil, 4) == noErr && given == k && (int)gBlk.inits == n, "it begins again for what it has already");
    atTask = 0;
    CHECK(works(), "the pointer does not follow the finger");

    ticks(400);
    gBacks = 0; gLgLines = 1;                   /* the log's limits begin again, as at a start */

    gStep = "sleeps of every kind";
    before = (long)gBlk.readErrors;
    for (i = 0; i < 40; i++) {
        pad.x = i & 1 ? 20 : -1;                /* a finger on it or not */
        pad.button = i % 5 == 1;
        if (i & 2) pad.sends = 1;
        ticks(5 + 7 * i);
        if (i & 4 && find('i') >= 0) { cutReport(); if (i & 1) pad.x = 20; }
        n = pad.modeWrites;
        announce();
        CHECK(!transfers(), "%d transfers are out in sleep %d", transfers(), i);
        now += 50;
        pad.second = i % 3 == 0;                /* it goes on in the middle of a report */
        if (i % 7 == 6) pad.raw = 0;            /* it has forgotten its mode */
        pad.rest = i % 9 < 5 ? 20 : 45;         /* its sensors rest at another level */
        pad.x = -1; pad.button = 0;
        k = given;
        wake();
        ticks(20);
        CHECK(find('i') >= 0 && given - k < 12, "sleep %d: %s, %d blocks", i, find('i') >= 0 ? "reading" : "NOT reading", given - k);
        CHECK(pad.modeWrites == n + 1 && pad.raw, "sleep %d: the mode was asked for %d times", i, pad.modeWrites - n);
        CHECK(newest()->buttons == 0, "sleep %d: the button is still down", i);
        CHECK(works(), "sleep %d: the pointer does not follow the finger", i);
    }
    CHECK((long)gBlk.readErrors == before, "%ld errors", (long)gBlk.readErrors - before);
    CHECK(farthest < 60, "the pointer jumped %ld at once", farthest);

    gStep = "a sleep called off";
    ticks(100);
    announce();
    asleep = 0;
    notify(kNotifySystemSleepRevoke);
    ticks(20);
    CHECK(works(), "the pointer does not follow the finger");
    notify(kNotifySystemSleepRequest);
    notify(kNotifySystemSleepRevoke);           /* called off before it was announced: nothing happens */
    ticks(5);
    CHECK(works() && (long)gBlk.readErrors == before, "the pointer does not follow the finger");

    gStep = "a wake that nobody announced";
    pad.sends = 1; ticks(20);
    wake();
    ticks(20);
    CHECK(works(), "the pointer does not follow the finger");

    gStep = "the read does not come back";
    for (i = 0; i < 6; i++) {                   /* refused at the sleep; refused at the wake as well; and an error or half a report then */
        pad.sends = 1; ticks(30);
        if (i & 2) cutReport();
        abortFails = i & 1 ? 2 : 1;
        if (i >= 4) { abortFails = 1; losesReads = 1; }     /* or the controller has forgotten it in the sleep */
        announce();
        CHECK(find('i') >= 0, "case %d: no read is out in the sleep", i);
        pad.rest = 45;                          /* its sensors rest higher after the sleep, and here nobody asks for the mode */
        now += 50; wake();
        abortFails = losesReads = 0;
        ticks(200);
        CHECK(!gMotion.touching, "case %d: the level has risen, and the driver sees a finger", i);
        CHECK(works(), "case %d: the pointer does not follow the finger", i);
        pad.rest = 20;
    }

    gStep = "an announcement in the middle of the beginning";
    for (i = 0; i < 8; i++) {
        unload();
        load(4);
        for (k = 0; k < i; k++) answer();       /* configure, its signal twice, read, write, read the mode, find the pipe */
        CHECK(transfers() == 1, "nothing is out at step %d", i);
        k = transfers() && find('i') < 0;
        announce();
        CHECK(transfers() == k, "%d transfers out in the sleep", transfers());
        now += 50;
        if (i & 1) { asleep = 0; answer(); asleep = 1; }        /* it ends in the sleep, or only after the wake */
        wake();
        ticks(20);
        CHECK(works() && pad.raw, "announced at step %d: the pointer does not follow the finger", i);
    }

    gStep = "two sleeps close together";
    pad.sends = 1; ticks(300);
    n = linesOf("reading.\r");
    announce(); now += 50; wake();
    ticks(1);                                   /* its first request is still out */
    announce(); now += 50; wake();
    ticks(30);
    announce(); now += 50; wake();
    CHECK(startUp() && works(), "the pointer does not follow the finger");
    ticks(5200);
    CHECK(linesOf("reading.\r") >= n + 1, "no line for the last of them");

    gStep = "an old clock ends just after the wake";
    frameKeeps = 1;
    ticks(700);
    sleepFor(50); ticks(570);
    n = linesOf("reading.\r");
    pad.sends = pad.extra = 0;
    announce(); now += 50; pad.quiets = 0; wake();
    ticks(700);
    CHECK(linesOf("reading.\r") == n + 1, "%d lines for the second wake", linesOf("reading.\r") - n);
    frameKeeps = 0;
    pad.quiets = 1;

    gStep = "a wake that brings no report";
    pad.sends = 0; pad.quiets = 0;              /* and the mode request brings none either */
    ticks(100);
    pad.x = 20; pad.button = 1; ticks(10);
    CHECK(newest()->buttons == 1, "the button is not down");
    n = linesOf(" s ago (sleeps announced: ");
    announce(); now += 50;
    pad.x = -1; pad.button = pad.sends = pad.extra = 0;
    before = reportsSent;
    wake();
    ticks(20);
    CHECK(newest()->buttons == 0, "the button is still down");
    ticks(5000);                                /* the clock may be an old one: 65 s late */
    CHECK(reportsSent == before, "%ld reports", reportsSent - before);
    CHECK(linesOf(" s ago (sleeps announced: ") == n + 1 && inLog(". Since then 0 reports, "), "no line about the wake");
    pad.quiets = 1;

    gStep = "every error, once";
    for (i = -6915; i <= -6901; i++) {
        pad.sends = 1; ticks(30);
        n = (int)gBlk.readErrors; k = pad.modeWrites;
        failNext = i;
        ticks(20);
        CHECK(pad.modeWrites == k + (i == -6911), "error %d: the mode was asked for %d times", i, pad.modeWrites - k);  /* no answer: it may have lost it */
        CHECK((int)gBlk.readErrors == n + 1 && find('i') >= 0, "error %d: %d errors, %s", i, (int)gBlk.readErrors - n, find('i') >= 0 ? "reading" : "NOT reading");
        CHECK(works(), "error %d: the pointer does not follow the finger", i);
    }
    ticks(400);
    CHECK(inLog("the trackpad is back, ") && inLog("-6908 (more data than there was room for) at step 6"), "no line about an error");

    gStep = "the trackpad refuses to be cleared";               /* the emulator's mouse does, 2026-12-28 */
    pad.refusesClear = 1;
    for (i = 0; i < 12; i++) {
        pad.sends = 1; ticks(30);
        if (i & 4) cutReport();                 /* its end expects the other toggle then */
        if (i & 8) pad.refusesMode = 1;
        n = pad.refusals;
        if (i & 1) sleepFor(50); else failNext = i & 2 ? -6912 : -6911;
        ticks(60);
        CHECK(pad.refusals > n && pad.refusals < n + 4, "case %d: refused %d times", i, pad.refusals - n);
        CHECK(works(), "case %d: the pointer does not follow the finger", i);
    }
    pad.refusesClear = pad.refusesMode = 0;

    gStep = "not ready just after the wake";    /* its first answers are missing: to one request, to two ... */
    for (i = 0; i < 16; i++) {
        pad.sends = 1; ticks(30);
        announce(); now += 50;
        if (i & 1) pad.raw = 0;
        pad.deaf = 1;
        wake();
        ticks(i / 2);
        pad.deaf = 0;
        ticks(30);
        (void)works();                          /* if it has lost its mode, the first touch brings that back */
        CHECK(works() && pad.raw, "case %d: the pointer does not follow the finger", i);
    }

    gStep = "an error with the button held";
    for (i = 0; i < 2; i++) {
        pad.x = 20; pad.button = 1; ticks(20);
        CHECK(newest()->buttons == 1, "the button is not down");
        failNext = i ? -6911 : -6908;
        tick(); pad.button = 0; pad.x = -1; ticks(2);
        CHECK(newest()->buttons == 0, "case %d: the button stays down", i);
        ticks(20);
    }

    gStep = "refused at once";
    for (i = 0; i < 3; i++) {
        pad.sends = 1; ticks(20);
        if (i == 0) { stalled = 1; ticks(20); }                     /* by somebody else's error */
        else { n = i == 1 ? 1 : 3; while (n--) { refuseNext = -6990; ticks(30); } }
        ticks(100);
        CHECK(works(), "case %d: the pointer does not follow the finger", i);
    }

    gStep = "errors on the way to the reading";
    for (i = 0; i < 16; i++) {                  /* each step once, ended with an error or refused */
        unload();
        load(4);
        for (k = 0; k < i / 2; k++) answer();
        if (i & 1) failNext = -6911;
        else { refuseNext = -6990; }
        ticks(60);
        failNext = refuseNext = 0;
        CHECK(!(i & 1) || pad.raw, "step %d brought no answer, and the raw mode was not asked for again", i / 2);
        CHECK(works(), "step %d, %s: the pointer does not follow the finger", i / 2, i & 1 ? "an error" : "refused");
    }

    gStep = "a trackpad that answers nothing";
    pad.sends = 1; ticks(20);
    n = resets; k = given;
    pad.deaf = 1;
    ticks(60 * 60);                             /* a minute; then ten */
    CHECK(resets - n >= 8 && resets - n <= 11, "%d resets in the first minute", resets - n);
    CHECK(inLog(" errors in a row, the first -6911 (no answer from the trackpad) at step 6, the last -6911 (no answer from the trackpad) at step 14; its USB port was reset "),
          "no line about many errors");
    n = resets;
    ticks(60 * 600);
    CHECK(resets - n >= 9 && resets - n <= 11, "%d resets in ten minutes more", resets - n);
    CHECK(given - k < 100, "%d blocks in eleven minutes", given - k);
    pad.deaf = 0;
    ticks(60 * 62);
    CHECK(works(), "it answers again, and the pointer does not follow the finger");

    gStep = "a sleep while it waits";
    pad.sends = 1; ticks(20);
    pad.deaf = 1;
    ticks(60 * 28);
    CHECK(gStage == kTpStWait && delays(), "it does not wait, stage %d", (int)gStage);
    pad.deaf = 0;
    sleepFor(50);
    ticks(30);
    CHECK(find('i') >= 0 && works(), "the wake has to wait for the end of a wait from before the sleep");
    n = (int)gBlk.reads; before = reportsSent;
    pad.quiets = 0;
    ticks(60 * 120);                            /* that wait ends: nothing may come of it */
    pad.quiets = 1;
    CHECK(!delays() && (int)gBlk.reads - n == reportsSent - before, "%ld reports sent, %d read", reportsSent - before, (int)gBlk.reads - n);
    pad.deaf = 1;
    ticks(60 * 28);
    pad.deaf = 0;
    sleepFor(50);
    ticks(30);
    CHECK(delays(), "the wait from before the sleep is over");
    pad.sends = 1; failNext = -6911;            /* and an error while that one is still out */
    ticks(2);
    CHECK(gStage == kTpStWait && find('i') < 0, "no error came");
    ticks(60 * 120);                            /* that ends it: up to 51 s, and 65 s late */
    CHECK(works(), "the pointer does not follow the finger");

    gStep = "half a report";
    n = pad.modeWrites; k = (int)gBlk.readErrors;
    for (i = 0; i < 6; i++) {
        pad.sends = 1; ticks(7);
        if (i & 1) pad.second = 1;              /* joined in its middle: 17 bytes */
        else cutReport();                       /* broken off, and a new one begun: 128 bytes, then 17 */
        ticks(20);
        CHECK(works(), "case %d: the pointer does not follow the finger", i);
    }
    CHECK(gCut >= 6 && pad.modeWrites == n && (int)gBlk.readErrors == k, "%d halves, %d mode requests, %d errors", (int)gCut, pad.modeWrites - n, (int)gBlk.readErrors - k);
    CHECK(farthest < 60, "the pointer jumped %ld at once", farthest);

    gStep = "back in the mouse mode";
    for (pad.mouseLen = 1; pad.mouseLen < 64; pad.mouseLen++) {     /* 17 is the length of a half, and cannot be told from one */
        if (pad.mouseLen == 17) continue;
        pad.raw = 0;
        (void)works();                          /* this touch brings the raw mode back, and is lost for the pointer */
        CHECK(pad.raw && works(), "reports of %d bytes: the raw mode did not come back", (int)pad.mouseLen);
    }
    pad.mouseLen = 4;
    pad.raw = 0; pad.refusesMode = 1; pad.x = 20;
    ticks(300);
    CHECK(gReinits == 20, "%d requests in the first five seconds", (int)gReinits);
    ticks(60 * 60);
    CHECK(gReinits >= 25 && gReinits <= 27, "%d requests after a minute more", (int)gReinits);
    pad.refusesMode = 0;
    ticks(610);
    CHECK(pad.raw, "it takes the mode again, and nobody asks");
    pad.x = -1; ticks(10);
    CHECK(works(), "the pointer does not follow the finger");
    pad.raw = 0; pad.refusesMode = 1; pad.x = 20;
    ticks(300);
    pad.refusesMode = 0; pad.x = -1;
    sleepFor(50);
    ticks(20);
    CHECK(works() && pad.raw, "the wake did not bring the raw mode back");

    gStep = "no finger for a minute";
    n = pad.modeWrites;
    ticks(60 * 50);
    CHECK(pad.sends && pad.modeWrites == n, "a mode request after 50 s");
    ticks(60 * 12);
    CHECK(!pad.sends && pad.modeWrites == n + 1, "after 62 s it still sends, %d mode requests", pad.modeWrites - n);
    k = nOut; before = reportsSent;
    ticks(60 * 600);
    CHECK(reportsSent - before == 0 && pad.modeWrites == n + 1, "%ld reports and %d requests in the ten minutes after that", reportsSent - before, pad.modeWrites - n - 1);
    CHECK(inLog("no finger for a minute, so the trackpad was asked to be quiet (time ") && inLog(" s since: 2 reports."), "no line about it");
    CHECK(works(), "the pointer does not follow the finger");

    /* How many reports follow the request when the trackpad is in the raw mode already, nobody has measured: with none, the
     * next one is the first with a finger on it. And whether its sensors rest at another level then, nobody knows either. */
    gStep = "the first stroke after the quiet, or after a wake";
    for (i = 0; i < 46; i++) {
        int silent, wakes = i & 1, c = i / 2, quick = wakes && (c & 1);
        pad.tail = c < 9 ? c % 3 : c < 21 ? 0 : c - 20;
        pad.rise = c < 3 ? 0 : c < 6 ? -15 : c < 9 ? 25 : c < 21 ? c - 8 : 0;   /* and by 1 to 12, near the borders of what is a finger */
        pad.tilt = c < 21 ? 0 : 25;             /* and on one half only, which looks like a finger that stays */
        silent = pad.tail == 0;
        t = pad.rise;
        CHECK(works(), "case %d: the pointer does not follow the finger", i);
        n = pad.modeWrites;
        if (wakes) { announce(); now += 50; pad.sends = 0; wake(); ticks(quick ? 20 : c % 4 ? 1200 : 60); }
        else ticks(60 * 62);
        CHECK(!pad.sends && !pad.extra && pad.modeWrites == n + 1, "case %d: the mode was asked for %d times", i, pad.modeWrites - n);
        /* No report without a finger, and then a level higher than before, or a finger in the half second in which the driver
         * waits for the level: this one stroke may be lost, nothing tells the two apart. The next one must not be. */
        if (silent && (t > 4 || quick)) (void)works();
        else CHECK(works(), "case %d, %d reports, the level %+d: the first stroke moves nothing", i, pad.tail, t);
        ticks(200);
        CHECK(!gMotion.touching, "case %d, the level %+d: the finger is gone, and the driver goes on seeing one", i, t);
        CHECK(works(), "case %d, the level %+d: the second stroke moves nothing", i, t);
    }
    pad.tail = 2;
    pad.slope = 0;
    for (i = 0; i < 2; i++) {                   /* a finger that lies there all the time */
        pad.x = 20; ticks(20);
        sleepFor(50);
        ticks(i ? 60 : 5);
        pad.x = -1; ticks(10);
        CHECK(works(), "case %d: the finger was there at the wake, and the next stroke moves nothing", i);
    }
    CHECK(farthest < 60, "the pointer jumped %ld at once", farthest);

    gStep = "a sleep in the middle of that";
    k = (int)gBlk.readErrors;
    for (i = 0; i < 4; i++) {
        CHECK(works(), "the pointer does not follow the finger");
        n = pad.modeWrites;
        tasks = 0;
        for (t = 0; t < 60 * 70 && !(transfers() && find('i') < 0); t++) { now++; dueDelays(); if (find('i') >= 0) one(); }
        CHECK(transfers() && find('i') < 0, "the mode request is not out");
        tasks = 1;
        if (i & 1) pad.toggle = ourToggle = 1;
        announce(); now += 50; wake();
        ticks(30);
        CHECK(works() && (int)gBlk.readErrors == k, "the pointer does not follow the finger, or %d errors", (int)gBlk.readErrors - k);
    }

    gStep = "it does not become quiet";
    pad.quiets = 0;
    n = pad.modeWrites;
    ticks(60 * 600);
    CHECK(pad.sends && pad.modeWrites == n + 1, "%d mode requests in ten minutes", pad.modeWrites - n);
    CHECK(works(), "the pointer does not follow the finger");
    pad.quiets = 1;
    ticks(60 * 70);

    gStep = "the first touch long after a wake";
    pad.sends = 0;
    sleepFor(50);
    ticks(60 * 300);
    n = pad.modeWrites;
    CHECK(works() && pad.modeWrites == n, "%d mode requests during the touch", pad.modeWrites - n);

    gStep = "a finger that stays";
    n = pad.modeWrites;
    pad.x = 20;
    ticks(60 * 300);
    CHECK(pad.modeWrites == n, "%d mode requests under a resting finger", pad.modeWrites - n);
    pad.x = -1;

    gStep = "a game that lets nobody else run";
    tasks = 0;
    front("Quake3");
    ticks(60);
    failNext = -6908;
    ticks(60);
    CHECK(works(), "the pointer does not come back");
    tasks = 1;
    front("Finder");

    gStep = "completions from inside the calls";
    unload();
    inside = 1; deepest = 0;
    load(4);
    ticks(60);
    CHECK(works(), "the pointer does not follow the finger");
    sleepFor(50);
    ticks(60);
    CHECK(works() && deepest <= 8, "calls %d deep", deepest);
    pad.refusesMode = 1; pad.raw = 0; pad.x = 20;               /* each report in the mouse mode asks for the mode at once */
    ticks(60);
    CHECK(deepest <= 8, "calls %d deep in the mouse mode", deepest);
    pad.refusesMode = 0; pad.raw = 1;
    inside = 2; deepest = 0;                    /* a read is full as soon as it is out: without a limit the first never ends */
    ticks(5);
    CHECK(deepest >= 8 && deepest <= 9, "reads %d deep", deepest);
    before = (long)gBlk.reads;
    ticks(60);
    CHECK((long)gBlk.reads > before + 20, "%ld reports in a second", (long)gBlk.reads - before);
    inside = 0;
    pad.x = -1;
    ticks(60);
    CHECK(works(), "the pointer does not follow the finger");

    gStep = "the trackpad is gone";
    iface = device = 0;
    if (find('i') >= 0) back(find('i'), -6911, 0);
    k = given;
    nOut = 0;
    ticks(600);
    CHECK(given == k && gStage == kTpStStopped, "%d blocks given for a trackpad that is not there", given - k);
    unload();
    systemTask();
    load(5);
    ticks(20);
    CHECK(works(), "handed back: the pointer does not follow the finger");

    gStep = "taken away at every step";
    for (i = 0; i < 10; i++) {
        unload();
        ticks(5);
        load(6);
        for (k = 0; k < i; k++) answer();
    }
    pad.sends = 1; ticks(20); failNext = -6911; ticks(2);
    unload();                                   /* in a wait */
    load(6);
    pad.sends = 1; ticks(20);
    announce();
    unload();                                   /* in a sleep, and handed back before the wake's own message */
    asleep = 0; wakeAt = now;
    load(7);
    ticks(1);
    notify(kNotifySystemSleepWakeUp);
    ticks(20);
    CHECK(works(), "the pointer does not follow the finger");
    announce();
    unload();                                   /* and the message has gone by when it is loaded again */
    asleep = 0; wakeAt = now;
    load(8);
    ticks(20);
    CHECK(works(), "handed back with no wake message: the pointer does not follow the finger");
    unload();
    load(9);
    answer();
    CHECK(transfers() == 1, "nothing is out");
    forgets = 1; unload(); forgets = 0;         /* what was out never comes back */
    load(10);
    ticks(20);
    CHECK(works(), "after a forgotten block: the pointer does not follow the finger");

    gStep = "every line at once, each as long as it can be";
    ticks(700);
    CHECK(gBacks <= kBackLines, "%d lines about errors", (int)gBacks);
    tasks = 0;
    memcpy(gLostApp, "\037An application with a long name", 32);
    gBlk.lastErr = gRowErr = gBackErr = gParkSt = gClearErr = gResetErr = gPortSt = gPortErr = gSignalErr = gNoSignalErr = -6979;
    gParkErr = gDeviceErr = gBlk.cursorErr = -30000;
    gResets = gBackResets = gAgain = 2000000000;
    gRowResets = gWakeResets = gDevice = 0;
    gPortAsked = 1;
    gBlk.inits = gBlk.reads = gBlk.readErrors = gBlk.sleeps = gBlk.wakes = gBlk.shortReports = gLost = gMade = gTries = gBackTries = gBackTicks = 2000000000;
    gParkTicks = gQuiets = gCut = 2000000000;
    gParkRead = 1;
    gLostTick = gMadeTick = gWakeTick = gQuietTick = gQuietReads = gWakeReads = gWakeErrs = gWakeCut = gWakeShort = 0;
    gBacks = 0;
    gTrust = 1;
    k = (int)gStage;
    gStage = gBlk.stage = kTpStStopped;
    gSayLoad = gSayLost = gSayMoves = gSayRow = gSayBack = gSayWake = gSayQuiet = 1;
    longest = 0; writes = 0;
    atTask = 1; SayLog(); atTask = 0;
    gStage = gBlk.stage = (UInt32)k;
    CHECK(writes == 1 && !Owed() && longest > 1500, "%d writes, %ld bytes", writes, longest);
    CHECK(longest < (long)sizeof gLgBuf - 100, "%ld bytes, and the buffer has %ld", longest, (long)sizeof gLgBuf);
    printf("the longest write: %ld bytes of %ld\n", longest, (long)sizeof gLgBuf);
    tasks = 1;

    gStep = "the end";
    unload();
    CHECK(nQueue == 0 && !newest()->inList, "something is left behind");
    return verdict();
#endif
#endif
}
