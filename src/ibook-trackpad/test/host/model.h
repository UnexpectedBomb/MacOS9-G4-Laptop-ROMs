/* model.h -- what the trackpad driver has around it on the Mac, for the host tests (record_test.c, reading_test.c): the
 * Cursor Device Manager's list, the Notification Manager, the File Manager, Apple's USB library and the trackpad itself.
 *
 * The model's rules, each a "BROKEN" line when it is not kept:
 *   a record that is not in the list is never used (moved, clicked, disposed of)
 *   a request that is in the queue is never installed again, and never left there once the driver is gone
 *   memory and files only at system task time; files never in a sleep or within 5 s of a wake
 *   a block the USB library has is never given to it again; one transfer at a time; nothing is given to it in a sleep
 *   a pipe is only reset when no read is out
 *   the port is only reset with the trackpad's own reference, and no wait is left out with a reference that a reset has ended
 *   the Name Registry is only asked at system task time, and its entry is given back
 */
#include <stdio.h>
#include <string.h>
#include "mac.h"

unsigned char gLow[0x1000];
static int broken, failed, checks;
static const char *gStep = "";
static int atTask, asleep;                      /* where the model is; asleep: from the announcement on */
static UInt32 now = 1000, wakeAt;
#define BROKEN(...) do { if (broken++ < 200) { printf("BROKEN  [%s] ", gStep); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define CHECK(c, ...) do { checks++; if (!(c)) { failed++; printf("FAILED  [%s] ", gStep); printf(__VA_ARGS__); printf("\n"); } } while (0)

__attribute__((constructor)) static void byLines(void) { (void)setvbuf(stdout, NULL, _IOLBF, 0); }     /* what was said before a crash is kept */

/* ---- the Cursor Device Manager: a list, newest first ---- */
static CursorDevice recs[2000];
static int nRecs, newFails, newCalls, nextErr;
static CursorDevicePtr head;
OSErr CursorDeviceNewDevice(CursorDevicePtr *d)
{
    newCalls++;
    if (!atTask) BROKEN("a record made below task level");
    if (newFails) { newFails--; return memFullErr; }        /* and *d is left alone */
    memset(&recs[nRecs], 0, sizeof recs[0]);
    recs[nRecs].no = nRecs + 1;
    recs[nRecs].inList = 1;
    recs[nRecs].nextCursorDevice = head;
    head = *d = &recs[nRecs++];
    return noErr;
}
OSErr CursorDeviceNextDevice(CursorDevicePtr *d)
{
    if (nextErr) return paramErr;
    *d = *d ? (*d)->nextCursorDevice : head;
    return noErr;
}
static int used(CursorDevicePtr d, const char *what)
{
    if (d && d->inList) return 1;
    BROKEN("%s sent to a record that is not in the list", what);
    return 0;
}
OSErr CursorDeviceDisposeDevice(CursorDevicePtr d)
{
    CursorDevicePtr *p;
    if (!used(d, "a disposal")) return noErr;
    for (p = &head; *p != d; p = &(*p)->nextCursorDevice) {}
    *p = d->nextCursorDevice;
    d->inList = 0;
    return noErr;
}
static int rawMoves = 1;                        /* 0: the moves are taken and the pointer stays */
static long farthest;                           /* the longest single move */
OSErr CursorDeviceMove(CursorDevicePtr d, long x, long y)
{
    if (x > farthest) farthest = x;
    if (-x > farthest) farthest = -x;
    if (y > farthest) farthest = y;
    if (-y > farthest) farthest = -y;
    if (used(d, "a move")) { d->moves++; if (rawMoves) ((Point *)(gLow + 0x82C))->h += (short)x; }
    return noErr;
}
OSErr CursorDeviceButtonDown(CursorDevicePtr d) { if (used(d, "a button down")) { d->downs++; d->buttons = 1; } return noErr; }
OSErr CursorDeviceButtonUp(CursorDevicePtr d) { if (used(d, "a button up")) { d->ups++; d->buttons = 0; } return noErr; }
OSErr CursorDeviceSetAcceleration(CursorDevicePtr d, Fixed a) { if (!atTask) BROKEN("acceleration below task level"); if (used(d, "acceleration")) d->acc = a; return noErr; }
OSErr CursorDeviceSetButtons(CursorDevicePtr d, short n) { (void)n; (void)used(d, "buttons"); return noErr; }
OSErr CursorDeviceUnitsPerInch(CursorDevicePtr d, Fixed f) { if (!atTask) BROKEN("units below task level"); if (used(d, "units")) d->dpi = f >> 16; return noErr; }
static void ADBReInit(void)                     /* what a USB keyboard's arrival and a wake do */
{
    CursorDevicePtr d;
    for (d = head; d; d = d->nextCursorDevice) d->inList = 0;
    head = nil;
}
static CursorDevicePtr newest(void) { return nRecs ? &recs[nRecs - 1] : nil; }

/* ---- the Notification Manager ---- */
static NMRecPtr queue[8];
static int nQueue, installs, driverGone;
OSErr NMInstall(NMRecPtr n)
{
    int i;
    installs++;
    if (asleep) BROKEN("a request to the Notification Manager in a sleep");
    for (i = 0; i < nQueue; i++) if (queue[i] == n) { BROKEN("a request installed while it is in the queue"); return noErr; }
    queue[nQueue++] = n;
    return noErr;
}
OSErr NMRemove(NMRecPtr n)
{
    int i;
    for (i = 0; i < nQueue; i++) if (queue[i] == n) { memmove(&queue[i], &queue[i + 1], (size_t)(--nQueue - i) * sizeof queue[0]); return noErr; }
    return qErr;
}
static void systemTask(void)                    /* every request that is waiting now, once */
{
    int n = nQueue, i;
    NMRecPtr q[8];
    memcpy(q, queue, sizeof q);
    if (n && driverGone) BROKEN("a request still in the queue once the driver is gone");
    atTask = 1;
    for (i = 0; i < n; i++) q[i]->nmResp->proc(q[i]);
    atTask = 0;
}

/* ---- files: the log only ---- */
static char logText[400000];
static long logLen, logPos, longest;            /* longest: the longest single write */
static int logThere, writes;
static void file(const char *what)
{
    if (!atTask) BROKEN("%s below task level", what);
    if (asleep || (wakeAt && now - wakeAt <= 300)) BROKEN("%s in a sleep or within 5 s of a wake", what);
}
OSErr FindFolder(short v, OSType t, Boolean c, short *vr, long *dir) { (void)v; (void)c; if (!atTask) BROKEN("FindFolder below task level"); *vr = 1; *dir = (long)t; return noErr; }
OSErr FSMakeFSSpec(short v, long dir, ConstStr255Param n, FSSpec *s) { s->vRefNum = v; s->parID = dir; memcpy(s->name, n, (size_t)n[0] + 1); return dir == kSystemFolderType && logThere ? noErr : fnfErr; }
OSErr FSpCreate(const FSSpec *s, OSType c, OSType t, short k) { (void)c; (void)t; (void)k; file("FSpCreate"); if (s->parID == kSystemFolderType) logThere = 1; return noErr; }
OSErr FSpOpenDF(const FSSpec *s, SInt8 p, short *r) { (void)s; (void)p; file("FSpOpenDF"); *r = 5; return noErr; }
OSErr FSRead(short r, long *n, void *b) { (void)r; (void)b; *n = 0; return eofErr; }
OSErr FSWrite(short r, long *n, const void *b)
{
    (void)r;
    file("FSWrite");
    if (logPos + *n >= (long)sizeof logText) { BROKEN("the log is over %ld bytes", (long)sizeof logText); return noErr; }
    if (*n > longest) longest = *n;
    memcpy(logText + logPos, b, (size_t)*n);
    logPos += *n;
    if (logPos > logLen) logLen = logPos;
    writes++;
    return noErr;
}
OSErr FSClose(short r) { (void)r; return noErr; }
OSErr GetEOF(short r, long *e) { (void)r; *e = logLen; return noErr; }
OSErr SetEOF(short r, long e) { (void)r; logLen = e; return noErr; }
OSErr SetFPos(short r, short m, long o) { (void)r; (void)m; (void)o; logPos = logLen; return noErr; }
OSErr FlushVol(ConstStr255Param n, short v) { (void)n; (void)v; file("FlushVol"); return noErr; }
void GetDateTime(unsigned long *s) { *s = now / 60; }
void SecondsToDate(unsigned long s, DateTimeRec *d) { memset(d, 0, sizeof *d); d->year = 2026; d->month = 12; d->day = 27; d->hour = 15; d->second = (short)(s % 60); }
static int linesOf(const char *s) { int n = 0; const char *p = logText; logText[logLen] = 0; while ((p = strstr(p, s)) != NULL) { n++; p++; } return n; }
static int inLog(const char *s) { return linesOf(s) > 0; }

/* ---- Apple's USB library, by its code in this iBook's ROM (USBServicesLib 3f2e62b3 and the OHCI driver 7ce9a7e0) ----
 *   Any error a transfer ends with marks the pipe that its block names as stalled (64A0), and a stalled pipe refuses every
 *   read (1150). The block of a request to the endpoint names the pipe too: when that request fails, the pipe is stalled,
 *   though nothing was read (the emulator showed it, 2026-12-28; the handlers 67xx and 68A4 pass on the block's reference).
 *   A reset clears that and our end's toggle (4CC8). An abort gives the read back from inside the call and clears the
 *   toggle, nothing else (49E0). USBClearPipeStallByReference, which 1.1 and 1.2 call, does something only on a stalled pipe.
 *   A delay is measured by the bus's frame number (8D90, 9784; the OHCI driver's 2068). Its lower 16 bits are the
 *   controller's own and may begin again at 0 after a sleep: a delay from before then ends up to 65 s late.
 *   What is refused brings no completion.
 *   A reset of the port (USBResetDevice, 8874) ends the interface's reference and its pipes as the first thing in the call, also
 *   when it is refused then; the trackpad's own reference stays good. With the interface's it goes to the composite driver,
 *   which takes the trackpad driver out. The hub driver (2614, 1CD8) needs a tenth of a second for it; if the trackpad does not
 *   answer it tries three times more and switches the port off. After a reset the trackpad has no configuration.
 *   The port (USBPortStatus, 8A48; the hub driver's 5414) says -6972 as long as nobody has seen to a change there, -6969 if it
 *   is off, -6974 if it is suspended. While the hub driver is busy with it, it is refused with -6977.
 *   When a device goes, the library takes back the delays given with its reference, or with its interface's if that is still
 *   good (842C, 1EFC). It cannot tell whose a delay is whose interface a reset has ended. */
typedef struct { USBPB *pb; char kind; UInt32 due, got; int lost; } Out;       /* configure, request, find, input, delay; */
static Out outs[8];                             /* port, Reset, next interface, set the configuration, new reference */
static UInt32 frameBase, frameFrom;             /* the frame number, and the tick it had that value */
static UInt32 frameNow(void) { return frameBase + (now - frameFrom) * 50 / 3; }
static int nOut, given, stalled, ourToggle, abortFails, refused;
static USBDeviceRef device;                     /* the trackpad's own reference; 0: it is gone */
static USBInterfaceRef iface;                   /* its interface's; 0: a reset has ended it, or the trackpad is gone */
static int opened;                              /* that one has been configured: before, the library knows no pipe of it */
static USBPipeRef pipeRef;                      /* its pipe's; 0: there is none yet */
static UInt32 lastRef = 100;                    /* no reference is used twice */
enum { kOn, kOff, kSuspended };
static int port, portChange, portBusy, resets;  /* the port; nobody sees to a change there; so many calls more are refused */
static OSStatus portRefuses;                    /* every question to the port is refused with this */
static int noDevice, entries;                   /* the registry does not know the trackpad's reference; entries not given back */
static OSStatus refuseNext, failNext;           /* the next transfer: refused at once, or ended with this error */
static int inside, deepest, deep;               /* completions from inside the calls; 2: the reads' as well */
static int frameKeeps, forgets;                 /* the frame number goes on after a sleep; what is out at a removal never comes back */
static int losesReads;                          /* a read that is out over a sleep: the controller knows nothing of it any more */
static void answer(void);
static void one(void);                          /* what the trackpad does in 1/120 s */

static struct {                                 /* the trackpad */
    int raw, quiets, sends, extra;              /* its mode; a mode request makes it quiet; it sends all the time; reports it still sends */
    int toggle, deaf, refusesMode;              /* its end's toggle; it answers nothing; as QEMU's mouse it knows no modes */
    int second;                                 /* what it sends next is the second packet of a report */
    int x, button, rest;                        /* the finger, in quarters of a sensor, -1: none; the button; the sensors at rest */
    int modeWrites, clears;
    int refusesClear, refusals;                 /* as QEMU's mouse it knows no request to an endpoint; how often it said so */
    UInt32 mouseLen;                            /* the length of its reports in the mouse mode, which nobody has measured */
    int tail, rise;                             /* the reports that still come after a mode request; what that adds to rest */
    int slope, tilt;                            /* the upper half of the sensors rests higher by this; what a request adds to it */
    int lost;                                   /* it has forgotten its address: it answers nothing until its port is reset */
    int stuck;                                  /* until then it ends every read with this error, and answers the rest */
    int config, signal;                         /* it has been given its configuration; it may signal to wake the Mac */
    int refusesSignal, forbidden;               /* it knows no such request; how often the signal was forbidden */
} pad = { 0, 1, 0, 0, 0, 0, 0, 0, -1, 0, 20, 0, 0, 0, 0, 4, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static int silent(void) { return pad.deaf || pad.lost || port != kOn; }

static int transfers(void) { int i, n = 0; for (i = 0; i < nOut; i++) n += outs[i].kind != 'd'; return n; }
static int find(char kind) { int i; for (i = 0; i < nOut; i++) if (outs[i].kind == kind) return i; return -1; }
static int delays(void) { return nOut - transfers(); }

static OSStatus give(USBPB *pb, char kind, UInt32 due)
{
    int i;
    given++;
    if (asleep) BROKEN("a block (%c) given to the USB library in a sleep", kind);
    if (driverGone) BROKEN("a block (%c) given to the USB library by a driver that is gone", kind);
    for (i = 0; i < nOut; i++) if (outs[i].pb == pb) { BROKEN("a block (%c) given while the library has it (%c)", kind, outs[i].kind); return kUSBPending; }
    if (kind != 'd' && transfers()) BROKEN("two transfers at once");
    if (kind != 'd' && refuseNext) { OSStatus e = refuseNext; refuseNext = 0; return e; }
    outs[nOut].pb = pb;
    outs[nOut].kind = kind;
    outs[nOut].got = 0;
    outs[nOut].lost = 0;
    outs[nOut++].due = due;
    if (inside && kind != 'd' && (kind != 'i' || inside == 2)) { deep++; if (deep > deepest) deepest = deep; if (deep < 60) { if (kind == 'i') one(); else answer(); } deep--; }
    return given & 1 ? noErr : kUSBPending;
}
static void back(int i, OSStatus st, UInt32 n)  /* the library gives a block back */
{
    USBPB *pb = outs[i].pb;
    int t = atTask;
    if (pipeRef && pb->usbReference == pipeRef && st >= -6915 && st <= -6901) stalled = 1;
    memmove(&outs[i], &outs[i + 1], (size_t)(--nOut - i) * sizeof outs[0]);
    pb->usbStatus = st;
    pb->usbActCount = n;
    atTask = 0;
    pb->usbCompletion(pb);
    atTask = t;
}
static int known(UInt32 ref) { return ref && (ref == device || ref == iface || ref == pipeRef); }
static OSStatus uConfigure(USBPB *pb) { return pb->usbReference == iface && iface ? give(pb, 'c', 0) : -6998; }
static OSStatus uFind(USBPB *pb) { return pb->usbReference == iface && iface ? give(pb, 'f', 0) : -6998; }
static OSStatus uRequest(USBPB *pb) { return known(pb->usbReference) ? give(pb, 'r', 0) : -6998; }
static OSStatus uDelay(USBPB *pb) { return known(pb->usbReference) ? give(pb, 'd', frameNow() + pb->usbReqCount + 1) : -6998; }
static OSStatus uRead(USBPB *pb)
{
    if (!pipeRef || pb->usbReference != pipeRef) return -6997;
    if (stalled) { refused++; return kUSBPipeStalledError; }
    return give(pb, 'i', 0);
}
static OSStatus uPort(USBPB *pb)
{
    if (!known(pb->usbReference)) return -6998;
    if (portRefuses) return portRefuses;
    if (portBusy) { portBusy--; return -6977; }
    return give(pb, 'p', 0);
}
static OSStatus uResetPort(USBPB *pb)
{
    if (iface && pb->usbReference == iface) BROKEN("a reset with the interface's reference: the composite driver takes this driver out");
    if (!device || pb->usbReference != device) return -6998;
    resets++;
    if (find('i') >= 0) BROKEN("the port is reset while a read is out");
    iface = pipeRef = 0;
    opened = stalled = ourToggle = 0;
    if (portBusy) { portBusy--; return -6977; }
    return give(pb, 'R', frameNow() + 100);
}
static OSStatus own(USBPB *pb, char kind)       /* the calls that take the trackpad's own reference, and nothing in these fields */
{
    if (!device || pb->usbReference != device) return -6998;
    if (pb->usbBuffer || pb->usbReqCount || pb->usbActCount || pb->usbFlags) return paramErr;
    return give(pb, kind, 0);
}
static OSStatus uNextInterface(USBPB *pb) { return own(pb, 'n'); }
static OSStatus uSetConfiguration(USBPB *pb) { return own(pb, 's'); }
static OSStatus uNewReference(USBPB *pb) { return own(pb, 'w'); }
static OSStatus uAbort(USBPipeRef r)
{
    int i;
    if (!pipeRef || r != pipeRef) return -6997;
    if (abortFails) { abortFails--; return -6990; }
    ourToggle = 0;
    while ((i = find('i')) >= 0) back(i, kUSBAbortedError, 0);
    return noErr;
}
static OSStatus uReset(USBPipeRef r)
{
    if (!pipeRef || r != pipeRef) return -6997;
    if (find('i') >= 0) BROKEN("the pipe is reset while a read is out");
    stalled = ourToggle = 0;
    return noErr;
}
static OSStatus uClear(USBPipeRef r) { if (r == pipeRef && stalled) stalled = ourToggle = 0; return noErr; }

/* The Name Registry: the interface's entry, with the trackpad's own reference in it (the USB Expert's code AC78, B5C8). */
static OSStatus rEntryOf(RegEntryID *e, USBDeviceRef ref)
{
    if (!atTask) BROKEN("USBReferenceToRegEntry below task level");
    if (noDevice == 1 || !ref || ref != iface) return -2538;
    e->contents[0] = 77;
    return noErr;
}
static OSStatus rInit(RegEntryID *e) { if (!atTask) BROKEN("the registry asked below task level"); e->contents[0] = 0; entries++; return noErr; }
static OSStatus rDispose(RegEntryID *e) { (void)e; entries--; return noErr; }
static OSStatus rGet(const RegEntryID *e, const RegPropertyName *name, void *value, RegPropertyValueSize *size)
{
    if (e->contents[0] != 77 || strcmp(name, "parent-deviceRef") || noDevice == 2) return -2539;
    if (*size < 4) return -2541;
    *(UInt32 *)value = noDevice == 3 ? 0 : device;
    *size = noDevice == 4 ? 2 : 4;
    return noErr;
}

static int same(ConstStr255Param p, const char *c) { return p[0] == strlen(c) && !memcmp(p + 1, c, p[0]); }
OSErr GetSharedLibrary(ConstStr255Param n, OSType a, UInt32 f, CFragConnectionID *c, Ptr *m, Str255 w)
{
    (void)a; (void)f; (void)w;
    *m = nil;
    *c = same(n, "USBServicesLib") ? 1 : same(n, "USBManagerLib") ? 2 : same(n, "NameRegistryLib") ? 3 : 0;
    if (!*c) BROKEN("there is no library %.*s", n[0], n + 1);
    return *c ? noErr : -2804;
}
OSErr FindSymbol(CFragConnectionID c, ConstStr255Param n, Ptr *p, CFragSymbolClass *k)
{
    static const struct { CFragConnectionID lib; const char *name; void *code; } calls[] = {
        { 1, "USBConfigureInterface", uConfigure }, { 1, "USBDeviceRequest", uRequest }, { 1, "USBFindNextPipe", uFind },
        { 1, "USBIntRead", uRead }, { 1, "USBDelay", uDelay }, { 1, "USBAbortPipeByReference", uAbort },
        { 1, "USBResetPipeByReference", uReset }, { 1, "USBClearPipeStallByReference", uClear },
        { 1, "USBPortStatus", uPort }, { 1, "USBResetDevice", uResetPort }, { 1, "USBFindNextInterface", uNextInterface },
        { 1, "USBSetConfiguration", uSetConfiguration }, { 1, "USBNewInterfaceRef", uNewReference },
        { 2, "USBReferenceToRegEntry", rEntryOf },
        { 3, "RegistryEntryIDInit", rInit }, { 3, "RegistryEntryIDDispose", rDispose }, { 3, "RegistryPropertyGet", rGet } };
    unsigned i;
    (void)k;
    for (i = 0; i < sizeof calls / sizeof calls[0]; i++)
        if (c == calls[i].lib && same(n, calls[i].name)) {
            if (noDevice == 5 && same(n, "USBPortStatus")) return -2802;        /* a USB library from before 1.4 */
            *p = (Ptr)calls[i].code;
            return noErr;
        }
    BROKEN("library %d has no %.*s", (int)c, n[0], n + 1);
    return -2802;
}

/* The answer to the transfer that is out, if that is not a read: the trackpad's, the port's or the library's own. */
static void answer(void)
{
    int i;
    USBPB *pb;
    for (i = 0; i < nOut && (outs[i].kind == 'd' || outs[i].kind == 'i'); i++) {}
    if (i == nOut || asleep || !device) return;
    pb = outs[i].pb;
    if (outs[i].kind == 'R' && (int)(frameNow() - outs[i].due) < 0) return;
    if (failNext) { OSStatus e = failNext; failNext = 0; back(i, e, 0); return; }
    switch (outs[i].kind) {
    case 'f':                                                       /* only a look into the library's tables */
        if (!opened) { back(i, -6987, 0); return; }
        if (!pipeRef) pipeRef = ++lastRef;
        pb->usbReference = pipeRef;
        back(i, noErr, 0);
        return;
    case 'p':
        back(i, portChange ? -6972 : port == kOff ? -6969 : port == kSuspended ? -6974 : noErr, 0);
        return;
    case 'R':
        if (pad.deaf) {
            if (++outs[i].got < 4) { outs[i].due = frameNow() + 300; return; }
            port = kOff;
            back(i, -6911, 0);
            return;
        }
        port = kOn;
        pad.lost = pad.stuck = pad.raw = pad.sends = pad.extra = pad.second = pad.toggle = pad.config = pad.signal = 0;
        back(i, noErr, 0);
        return;
    case 'n':
        if (pb->usbOther != 0xFF || pb->usbClassType || pb->usbSubclass || pb->usbProtocol || pb->usb.cntl.WValue || pb->usb.cntl.WIndex)
            BROKEN("the search for the interface is not the composite driver's");
        pb->usb.cntl.WValue = 1;
        back(i, noErr, 0);
        return;
    case 'w':
        if (!pad.config || pb->usb.cntl.WIndex) BROKEN("a reference for interface %d, the trackpad's configuration is %d", pb->usb.cntl.WIndex, pad.config);
        pb->usbReference = iface = ++lastRef;
        back(i, noErr, 0);
        return;
    }
    if (silent()) { back(i, -6911, 0); return; }
    if (outs[i].kind == 's') {
        if (pb->usb.cntl.WValue != 1) BROKEN("the configuration %d, and the trackpad has only 1", pb->usb.cntl.WValue);
        pad.config = 1;
    } else if (!pad.config) BROKEN("a transfer (%c) to a trackpad that has no configuration", outs[i].kind);
    if (outs[i].kind == 'c') opened = 1;
    if (outs[i].kind == 'r') {
        if (pb->usb.cntl.BMRequestType == 2) {                      /* to an endpoint */
            if (pb->usb.cntl.BRequest != 1 || pb->usb.cntl.WValue || pb->usbReqCount || pb->usbReference != pipeRef || !(pb->usbFlags & kUSBAddressRequest))
                BROKEN("a request to the endpoint that is not CLEAR_FEATURE(ENDPOINT_HALT)");
            if (pad.refusesClear) { pad.refusals++; back(i, -6912, 0); return; }
            pad.toggle = 0;
            pad.clears++;
        } else if (!(pb->usb.cntl.BMRequestType & 0x7F)) {          /* to the trackpad itself */
            if (pad.refusesSignal) { back(i, -6912, 0); return; }
            if (pb->usb.cntl.BMRequestType == 0x80 && !pb->usb.cntl.BRequest && !pb->usb.cntl.WValue && pb->usbReqCount == 2) {
                ((UInt8 *)pb->usbBuffer)[0] = pad.signal ? 2 : 0;
                ((UInt8 *)pb->usbBuffer)[1] = 0;
            } else if (!pb->usb.cntl.BMRequestType && pb->usb.cntl.BRequest == 1 && pb->usb.cntl.WValue == 1 && !pb->usbReqCount) {
                pad.signal = 0;
                pad.forbidden++;
            } else BROKEN("a request to the trackpad that it does not know");
        } else if (pad.refusesMode) { back(i, -6912, 0); return; }
        else if (pb->usbReference != iface || pb->usb.cntl.WValue != 0x0300 || pb->usbReqCount != 8) BROKEN("a wrong mode request");
        else if (pb->usb.cntl.BMRequestType == 0xA1) { memset(pb->usbBuffer, 0, 8); *(UInt8 *)pb->usbBuffer = pad.raw ? 4 : 0; }
        else {
            pad.raw = *(UInt8 *)pb->usbBuffer == 4;
            pad.modeWrites++;
            if (pad.quiets) { pad.sends = 0; pad.extra = pad.tail; }        /* measured at the iBook's start: 2 reports, then none */
            pad.rest += pad.rise;
            pad.slope += pad.tilt;
            pad.rise = pad.tilt = 0;
        }
    }
    back(i, noErr, pb->usbReqCount);
}

/* What the trackpad has to send goes into the read that is out, packet by packet; 1 when it has been taken. */
static int send(const UInt8 *data, UInt32 len, UInt32 from)
{
    while (from < len) {
        int i = find('i');
        UInt32 n = len - from > 64 ? 64 : len - from;
        if (i < 0 || asleep || outs[i].lost) return 0;
        if (failNext) { OSStatus e = failNext; failNext = 0; back(i, e, outs[i].got); return 0; }
        if (pad.stuck) { back(i, pad.stuck, 0); return 0; }
        if (ourToggle != pad.toggle) { pad.toggle ^= 1; back(i, -6913, outs[i].got); return 0; }    /* thrown away, but acknowledged */
        if (n > outs[i].pb->usbReqCount - outs[i].got) { back(i, -6908, outs[i].got); return 0; }
        memcpy((UInt8 *)outs[i].pb->usbBuffer + outs[i].got, data + from, n);
        outs[i].got += n;
        from += n;
        ourToggle ^= 1;
        pad.toggle ^= 1;
        if (n < 64 || outs[i].got == outs[i].pb->usbReqCount) back(i, noErr, outs[i].got);
    }
    return 1;
}
static void dueDelays(void)
{
    int i;
    for (i = 0; i < nOut; i++) if (outs[i].kind == 'd' && frameNow() >= outs[i].due) { back(i, noErr, 0); i = -1; }
}

/* ---- the rest ---- */
UInt32 TickCount(void) { return now; }
OSErr Gestalt(OSType s, long *v) { (void)s; (void)v; return paramErr; }
OSErr NewGestaltValue(OSType s, long v) { (void)s; (void)v; return noErr; }
OSErr ReplaceGestaltValue(OSType s, long v) { (void)s; (void)v; return noErr; }
Ptr NewPtrSys(long n) { (void)n; return nil; }
void BlockMove(const void *a, void *b, long n) { memmove(b, a, (size_t)n); }
long CallUniversalProc(UniversalProcPtr p, UInt32 i, ...) { (void)p; (void)i; return 0; }

/* ---- what the system does with the driver ---- */
extern USBClassDriverPluginDispatchTable TheClassDriverPluginDispatchTable;
static USBInterfaceDescriptor mouse = { 3, 1, 2 }, keys = { 3, 1, 1 };
static void load(USBInterfaceRef ref)
{
    iface = ref;
    device = 0x700 + ref;
    pipeRef = 0;
    port = kOn;
    portChange = portBusy = opened = 0;
    stalled = ourToggle = pad.toggle = pad.lost = pad.stuck = 0;
    pad.config = pad.signal = 1;                /* the composite driver has given it both */
    driverGone = 0;
    atTask = 1;
    CHECK(TheClassDriverPluginDispatchTable.initInterface(1, &mouse, nil, ref) == noErr, "InitInterface refused the trackpad");
    atTask = 0;
}
static void unload(void)                        /* the trackpad is taken away: Finalize, then the library's own tidying up */
{
    int k;
    for (k = 0; k < nOut; k++) if (outs[k].kind == 'd' && !known(outs[k].pb->usbReference))
        BROKEN("a wait is out with a reference that a reset has ended: it would come back to a driver that is gone");
    atTask = 1;
    (void)TheClassDriverPluginDispatchTable.finalize(1, nil);
    atTask = 0;
    driverGone = 1;
    if (find('i') >= 0) BROKEN("a read is still out after Finalize");
    while (!forgets && transfers()) { int i; for (i = 0; outs[i].kind == 'd'; i++) {} back(i, kUSBAbortedError, 0); }
    nOut = 0;                                   /* the delays are cancelled and never come back (USB DDK) */
    iface = device = pipeRef = 0;
}
static void notify(UInt32 what) { atTask = 1; (void)TheClassDriverPluginDispatchTable.notify(what, nil, 0); atTask = 0; }
static void announce(void) { notify(kNotifySystemSleepRequest); asleep = 1; notify(kNotifySystemSleepDemand); }
static void wake(void)
{
    asleep = 0;
    wakeAt = now;
    if (losesReads && find('i') >= 0) outs[find('i')].lost = 1;
    if (!frameKeeps) { frameBase = frameNow() & 0xFFFF0000; frameFrom = now; }      /* the controller's part has begun again */
    notify(kNotifySystemSleepWakeUp);
}
static void front(const char *app) { gLow[0x910] = (UInt8)strlen(app); memcpy(gLow + 0x911, app, strlen(app)); }
static int verdict(void)
{
    long i, from = 0;
    for (i = 0; i < logLen; i++) if (logText[i] == '\r') {      /* no line of the log is cut off */
        const char *p = logText + from;
        if (strncmp(p, "2026-", 5) ? strncmp(p, "----\r", 5) && strncmp(p, "(no more", 8) : p[i - from - 1] != '.')
            BROKEN("a line of the log is cut off: %.*s", (int)(i - from > 60 ? 60 : i - from), p);
        from = i + 1;
    }
    if (from != logLen) BROKEN("the log's last line has no end");
    if (entries) BROKEN("%d entries of the Name Registry are not given back", entries);
    printf("%s: %d checks, %d failed, %d broken rules; %d records, %d requests, %d writes, the log %ld bytes\n",
           failed || broken ? "FAIL" : "PASS", checks, failed, broken, nRecs, installs, writes, logLen);
#ifdef SHOW_LOG
    for (i = 0; i < logLen; i++) putchar(logText[i] == '\r' ? '\n' : logText[i]);
#endif
    (void)i;
    return failed || broken ? 1 : 0;
}
