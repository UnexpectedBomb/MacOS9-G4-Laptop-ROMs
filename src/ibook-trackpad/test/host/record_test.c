/* record_test.c -- the pointer's record when Mac OS 9 throws it away: driver.c against the model in model.h. run-test.sh
 * builds it around our fork, which must pass everything; around Bruno's unchanged 1.1, which must fail (the control: the
 * model sees the fault); and around copies of the fork with one mistake each, which must all fail here or in
 * reading_test.c. The trackpad is QEMU's mouse here, as in the emulator test: reports of 4 bytes, no modes. */
#include "model.h"
#include "../emulator/qemu_driver.c"            /* the driver itself, with 4-byte reports */
#ifdef TPD_BRUNO
static void AskForTask(Boolean now) { (void)now; }      /* Bruno's 1.1 has none */
#endif

static void one(void) {}
static void settle(void)                        /* until a read is out: every request is answered, every short wait over */
{
    int i;
    for (i = 0; i < 40 && find('i') < 0; i++) { answer(); if (!transfers()) { now += 7; dueDelays(); } }
}
static void report(int button, int dx) { UInt8 r[4] = { (UInt8)button, (UInt8)dx, 0, 0 }; settle(); (void)send(r, 4, 0); now++; dueDelays(); }
static void reports(int n, int button, int dx) { while (n--) report(button, dx); }

int main(void)
{
    int before, i, n;
    front("Finder");
    pad.refusesMode = 1;

    gStep = "load";
    atTask = 1;
    CHECK(TheClassDriverPluginDispatchTable.initInterface(0, &keys, nil, 3) != noErr, "it took the keyboard's interface");
    load(4);
    systemTask();                               /* not reading yet: the first line waits */
    CHECK(!inLog("loaded, load 1"), "the first line did not wait for the reads");
    reports(3, 0, 2);
    systemTask();
    CHECK(nRecs == 1 && newest()->moves == 3, "%d records, %d moves", nRecs, nRecs ? newest()->moves : -1);
    CHECK(newest()->dpi == 200 && newest()->acc == 0x10000, "its speed %d, acceleration %x", newest()->dpi, newest()->acc);
    CHECK(inLog("loaded, load 1. It is reading the trackpad"), "no first line");
    CHECK(inLog("The pointer's record is in the system's list"), "the first line does not say the record is there");
    CHECK(writes == 1, "%d writes for the first line", writes);

    gStep = "moves";
    now += 100;
    reports(100, 0, 1);
    now += 100;
    report(0, 1);
    systemTask();
    CHECK(inLog("record 1: the pointer MOVES"), "no line about the moves");

    gStep = "a keyboard is plugged in";
    now += 500;
    front("Quake3");
    before = installs;
    ADBReInit();
    reports(30, 0, 2);
    CHECK(installs == before + 1, "%d requests for one loss", installs - before);
    systemTask();
    CHECK(nRecs == 2, "%d records after the loss", nRecs);
    reports(5, 0, 2);
    CHECK(newest()->moves == 5, "%d of 5 moves reached the new record", newest()->moves);
    CHECK(inLog("(loss 1)") && inLog("\"Quake3\" running") && inLog("Made again 30 ticks after that"), "no line about the loss, or a wrong one");

    gStep = "the button is held";
    now += 500;
    reports(3, 1, 0);
    CHECK(newest()->buttons == 1, "the button is not down");
    ADBReInit();
    reports(3, 1, 1);
    systemTask();
    reports(3, 1, 1);
    CHECK(nRecs == 3 && newest()->downs == 1 && newest()->ups == 0, "the new record: %d down, %d up", newest()->downs, newest()->ups);
    reports(2, 0, 1);
    CHECK(newest()->ups == 1 && newest()->buttons == 0, "the button did not come up");

    gStep = "lost just after another request";
    now += 500;
    ADBReInit();
    reports(1, 0, 1); systemTask();             /* a request, and a record */
    now += 100;
    AskForTask(true); systemTask();             /* another request, as for a line of the log */
    now += 10;
    before = installs;
    ADBReInit();
    reports(1, 0, 1);
    CHECK(installs == before + 1, "the loss waited for its turn");
    systemTask();

    gStep = "a short report with the button held";
    now += 500;
    reports(3, 1, 0);
    CHECK(newest()->buttons == 1, "the button is not down");
    ADBReInit();
    { UInt8 r[2] = { 0, 0 }; (void)send(r, 2, 0); }     /* the trackpad is back in its mouse mode: Restart lets the button go */
    now += 100;
    reports(3, 0, 1); systemTask(); reports(3, 0, 1);
    CHECK(newest()->inList && newest()->moves == 3 && newest()->downs == 0, "after it: %d moves, %d down", newest()->moves, newest()->downs);

    gStep = "no memory for a new record";
    now += 500;
    newFails = 3;
    ADBReInit();
    before = newCalls;
    for (i = 0; i < 20; i++) { reports(30, 0, 1); systemTask(); }       /* 10 s */
    CHECK(newCalls - before == 4, "%d tries, 4 wanted: once a second until it works", newCalls - before);
    CHECK(newest()->inList && newest()->moves > 100, "the pointer did not come back");
    CHECK(inLog("NOT made again, error -108"), "the log does not say that it failed");

    gStep = "lost again at once";
    now += 500;
    before = newCalls;
    for (i = 0; i < 100; i++) { ADBReInit(); reports(3, 0, 1); systemTask(); }  /* 100 losses in 5 s */
    CHECK(newCalls - before <= 7, "%d records made in 5 s", newCalls - before);
    now += 100;
    reports(2, 0, 1); systemTask(); reports(2, 0, 1);
    CHECK(newest()->inList && newest()->moves > 0, "the pointer did not come back");

    gStep = "a sleep";
    now += 500;
    reports(2, 0, 1); systemTask();
    before = writes;
    announce();
    now += 5000;
    ADBReInit();
    wake();
    n = nRecs;
    reports(2, 0, 1);
    systemTask();                               /* this can be inside the wake */
    CHECK(nRecs == n + 1, "the wake did not bring a new record");
    for (i = 0; i < 9; i++) { reports(30, 0, 1); systemTask(); }
    CHECK(writes == before, "the log was written within 5 s of the wake");
    for (i = 0; i < 6; i++) { reports(30, 0, 1); systemTask(); }
    CHECK(writes > before && inLog("1 sleeps and 1 wakes so far"), "the log was not written after the wake");

    gStep = "the list does not show it";
    now += 500;
    nextErr = 1;
    reports(2, 0, 1); systemTask();
    before = newCalls;
    for (i = 0; i < 40; i++) { reports(30, 0, 1); systemTask(); }       /* 20 s */
    CHECK(newCalls - before == 0 && newest()->moves > 1000, "%d more records, %d moves", newCalls - before, newest()->moves);
    nextErr = 0;
    reports(2, 0, 1);                           /* the list can be read again: from here on it is looked at again */
    ADBReInit();
    reports(2, 0, 1); systemTask(); reports(2, 0, 1);
    CHECK(newCalls - before == 1 && newest()->inList && newest()->moves == 2, "%d records after the list came back, %d moves",
          newCalls - before, newest()->moves);

    gStep = "gone, not trusted, taken away";
    nextErr = 1;
    ADBReInit();
    now += 100;
    reports(2, 0, 1); systemTask();             /* made and trusted, then thrown away unseen */
    nextErr = 0;
    ADBReInit();
    unload();
    load(4);
    now += 100;
    reports(2, 0, 1); systemTask(); reports(2, 0, 1);
    CHECK(newest()->inList, "no record after that");

    gStep = "taken away while a request waits";
    now += 100;
    ADBReInit();
    reports(2, 0, 1);
    CHECK(nQueue == 1, "no request waits");
    unload();
    n = nRecs;
    systemTask();
    CHECK(nQueue == 0 && nRecs == n, "something ran after the driver had gone");

    gStep = "handed back";
    now += 500;
    load(5);
    reports(5, 0, 1); systemTask();
    reports(5, 0, 1);
    CHECK(newest()->inList && newest()->moves >= 5, "the pointer did not come back");
    CHECK(inLog("loaded, load 3"), "no line for the third load");
    unload();
    CHECK(!newest()->inList, "the record is still in the list after the driver has gone");
    CHECK(nQueue == 0, "a request is still in the queue");

    gStep = "the pointer stays";
    now += 500;
    load(6);
    rawMoves = 0;
    reports(100, 0, 1);
    now += 100;
    report(0, 1);
    systemTask();
    CHECK(inLog("the pointer does NOT move, though the record is in the list"), "no line about a dead pointer");
    rawMoves = 1;

    gStep = "lost before any program runs";
    now += 500;
    { static const UInt8 junk[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0x3F }; memcpy(gLow + 0x910, junk, sizeof junk); }     /* as on the iBook, 12-28 */
    ADBReInit();
    reports(2, 0, 1); systemTask();
    CHECK(inLog("before any program ran"), "the log names a program that is none");
    gLow[0x910] = 0;
    now += 500;
    ADBReInit();
    reports(2, 0, 1); systemTask();
    CHECK(linesOf("before any program ran") == 2, "an empty name is written as one");
    front("Finder");

    gStep = "many losses";
    for (i = 0; i < 400; i++) { now += 100; ADBReInit(); reports(2, 0, 1); systemTask(); reports(2, 0, 1); }
    CHECK(newest()->inList && newest()->moves > 0, "the pointer did not come back");
    CHECK(linesOf("s after start-up: ") <= 201 && inLog("(no more lines from this load)"), "%d lines in the log", linesOf("s after start-up: "));
    CHECK(logLen < 150 * 1024, "the log is %ld bytes", logLen);
    unload();
    return verdict();
}
