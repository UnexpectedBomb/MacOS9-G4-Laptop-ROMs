/* Trackpad Driver, stage 2: takes the iBook G4 mid-2005 trackpad (05AC:030B), switches it to raw
 * sensor mode, turns finger position and the button into pointer movement and the gestures.
 *
 * Protocol facts (mode request, report size) from Linux drivers/input/mouse/appletouch.c. The shape of
 * the Mac OS USB class driver follows Apple's DDK conventions as shown by the MIT-licensed projects
 * piperamirez/lofree-flow2-os9-driver and downwithbgp/USBMIDI9.
 * Written with the help of Claude (Anthropic).
 *
 * This is a fork of Bruno Castelló's Trackpad Driver 1.1 (github.com/brunocastello/MacOS9-Trackpad, d8f999d1, MIT:
 * LICENSE beside this folder). Everything about the trackpad itself is Bruno's. Ours, marked "fork" below: the pointer's
 * record is looked for before each use and made anew when Mac OS 9 has thrown it away (CursorThere); the reading comes
 * back after a sleep and after any error, with a reset of the trackpad's USB port when it no longer answers (above
 * Trouble); and a log (tplog.h). */
#include <MacTypes.h>
#include <MacErrors.h>
#include <Events.h>
#include <Gestalt.h>
#include <Files.h>
#include <Folders.h>
#include <Memory.h>
#include <MixedMode.h>
#include <CodeFragments.h>
#include <NameRegistry.h>               /* fork: FindDevice */
#include <USB.h>
#include <CursorDevices.h>
#include <stddef.h>                     /* fork: offsetof */
#include <DateTimeUtils.h>              /* fork: tplog.h */
#include <Script.h>                     /* fork: tplog.h */
#include <Notification.h>               /* fork: the way to system task time */
#include "tp_shared.h"
#include "motion.h"
#include "tp_prefs.h"
#include "../scroll/sc_shared.h"
#define development 0x20                /* fork: fork_ver.h says the stage in Rez's words */
#define final       0x80
#include "fork_ver.h"                   /* fork */
#include "tplog.h"                      /* fork */

/* The 68K scrolling code (scroll/hook.c), made into bytes by the build. */
static const unsigned char kHook[] = {
#include "hook_blob.inc"
};
#define kGNEFilter   ((volatile UInt32 *)0x29A)
#define kApplZone    ((volatile UInt32 *)0x2AA)
#define kCurApName   ((const UInt8 *)0x910)
#define kHookDelay   3600              /* ticks: without a Finder, the filter may go in after a minute */

#ifndef kVendorApple                    /* fork: the QEMU test gives its mouse's numbers instead */
#define kVendorApple     0x05AC
#define kProductTrackpad 0x030B
#endif
#define kMaxDepth        8
#define kMaxReinits      20
#define kReinitTicks     600UL          /* fork: then one more every ten seconds. Bruno's 1.1 never asked again */
#define kPacket          64UL           /* fork: the trackpad's, from its descriptor: a raw report comes as 64 + 17 */
#ifndef kReadLen                        /* fork: what one read asks for. The QEMU test's mouse sends 4 bytes at a time */
#define kReadLen         128            /* two whole packets */
#endif

typedef OSStatus (*TpUSBCall)(USBPB *pb);
typedef OSStatus (*TpPipeCall)(USBPipeRef ref);

static TpUSBCall    fpConfigureInterface, fpDeviceRequest, fpFindNextPipe, fpIntRead, fpDelay;
static TpUSBCall    fpPortStatus, fpResetDevice, fpFindNextInterface, fpSetConfiguration, fpNewInterfaceRef;    /* fork */
static TpPipeCall   fpResetPipe, fpAbortPipe;
static TpBlock      gBlk;
static TpScrollBlock gScroll;
static TpPrefs       gPrefs;
typedef struct { USBPB pb; UInt8 pad[128]; } TpIo;      /* the USL writes past the USBPB */
static TpIo            gIo;
static USBInterfaceRef gIface;         /* fork: 0 from a reset of the trackpad until it has been set up again */
static USBInterfaceRef gGiven;         /* fork: the one the system gave us; 0: none */
static USBDeviceRef    gDevice;        /* fork: the trackpad itself; 0: not found, and then it is never reset */
static USBPipeRef      gPipe;
static UInt8           gMode[8];
static UInt8           gReport[kReadLen > kTpReportMax ? kReadLen : kTpReportMax];
static volatile UInt32 gRemoving, gStage, gDepth, gReinits;
static TpMotion        gMotion;
static CursorDevicePtr gCursor;
static UInt8           gButton;
static UInt32          gClicking;
static UInt8           gControl;       /* we are holding Control down for a secondary click */

static void Step(void);
static Boolean CursorThere(void);       /* fork */
static void AfterReport(Boolean moved); /* fork */
static void AskForTask(Boolean now);    /* fork */

static void Fail(OSStatus err)
{
    gBlk.lastErr = err;
    gBlk.errStage = gStage;
}

static void Copy(volatile UInt8 *to, const UInt8 *from, UInt32 n)
{
    while (n--) *to++ = *from++;
}

/* Mac OS 9 has no second button: its secondary click is Control-click. Events take their modifiers from
 * the low-memory KeyMap, so Control (key code 0x3B) is set there for as long as the button is down. */
static void ControlKey(UInt8 down)
{
    volatile UInt8 *map = (volatile UInt8 *)0x174;
    if (down) {
        if (map[7] & 0x08) return;              /* already held on the keyboard: leave it to the user */
        map[7] |= 0x08;
        gControl = 1;
    } else if (gControl) {
        map[7] &= (UInt8)~0x08;
        gControl = 0;
    }
}

static void PressButton(UInt8 down, UInt8 secondary)
{
    if (down == gButton || !CursorThere()) return;      /* fork: CursorThere, Bruno's 1.1 trusted gCursor */
    gButton = down;
    if (down) {
        if (secondary) { ControlKey(1); gBlk.rightClicks++; }
        (void)CursorDeviceButtonDown(gCursor);
    } else {
        (void)CursorDeviceButtonUp(gCursor);
        ControlKey(0);
    }
}

static ScBlock *gHook;
static UInt32   gLoadTick;
static UInt8    gHooked, gSystemUp;

/* At system task time: the code goes to the system heap and sets itself up, but nothing calls it yet. */
static void LoadScrolling(void)
{
    Ptr code;
    long value;
    UInt32 appZone;
    if (gLoadTick) return;
    gLoadTick = TickCount();
    gBlk.scrollState = 1;
    code = NewPtrSys(sizeof(kHook));
    if (!code) return;
    gBlk.scrollState = 2;
    BlockMove(kHook, code, sizeof(kHook));              /* BlockMove, so the caches are flushed */
    /* The code puts its globals in the application heap if it lies above that heap's start, and while the
     * system is starting up the comparison means nothing. With no application zone it takes the system
     * heap. */
    appZone = *kApplZone;
    *kApplZone = 0;
    (void)CallUniversalProc((UniversalProcPtr)code, 0); /* 68K code, no arguments, no result */
    *kApplZone = appZone;
    gBlk.scrollState = 3;
    if (Gestalt(kScSelector, &value) == noErr && ((ScBlock *)value)->magic == kScMagic)
        gHook = (ScBlock *)value;
    if (gHook) gBlk.scrollState = 4;
}

/* Reports arrive all the time, so the Finder is noticed as soon as it runs: the system is then up. */
static void WatchForFinder(void)
{
    const UInt8 *n = kCurApName;
    if (!gSystemUp && n[0] == 6 && n[1] == 'F' && n[2] == 'i' && n[3] == 'n' && n[4] == 'd' && n[5] == 'e' && n[6] == 'r')
        gSystemUp = 1;
}

/* At interrupt level, on the first two-finger scroll: two stores put the event filter in place. */
static void StartScrolling(void)
{
    if (gHooked || !gHook || (!gSystemUp && TickCount() - gLoadTick < kHookDelay)) return;
    *(volatile UInt32 *)gHook->oldSlot = *kGNEFilter;
    *kGNEFilter = gHook->entry;
    gHooked = 1;
    gBlk.scrollState = 5;
}

static void Pointer(void)
{
    int dx, dy;
    gMotion.dragOn = gPrefs.drag;
    TpMotionFrame(&gMotion, gReport, &dx, &dy);
    gBlk.fingers = gMotion.fingers;
    WatchForFinder();
    if (gMotion.scroll && gPrefs.scroll) {
        gScroll.lines += gPrefs.invert ? -gMotion.scroll : gMotion.scroll;
        gScroll.tick = TickCount();
        StartScrolling();
    }
    if (!CursorThere()) return;                         /* fork: Bruno's 1.1 trusted gCursor */
    if (gBlk.flipX) dx = -dx;
    if (gBlk.flipY) dy = -dy;
    if (dx || dy) (void)CursorDeviceMove(gCursor, dx, dy);
    AfterReport(dx || dy);                              /* fork: for the log */
    {
        UInt32 tap = (gMotion.button && gPrefs.tap && !gBlk.tapOff);
        if (gMotion.click > 0 && gMotion.clickRight && !gPrefs.secondary) tap = 0;
        if (tap && !gClicking) gBlk.taps++;
        gClicking = tap;
        /* Secondary: a two-finger tap, or the button pressed with two fingers on the pad. */
        PressButton((UInt8)((gReport[kTpReportLen - 1] & 1) | tap),
                    (UInt8)(gPrefs.secondary && (tap ? gMotion.click > 0 && gMotion.clickRight : gMotion.twoRecently > 0)));
    }
}

/* fork: reading the trackpad so that it always comes back.
 *
 * Whatever error a transfer ends with, Apple's USB library marks the pipe as stalled and from then on refuses every read
 * with kUSBPipeStalledError, until the pipe is cleared (USBServicesLib in this Mac's ROM, code 64A0 and 1150, read on
 * 2026-12-28). Bruno's 1.1 and our 1.2 cleared it only when the transfer itself had ended with kUSBPipeStalledError, which
 * none does. So the first error of all was the end of the trackpad until the next start. On the iBook it came with the
 * sleep: once touched, the trackpad sends without a pause, a report is two packets, and
 * about half of the sleeps that began while it was sending left it dead.
 *
 *   a sleep        The read is taken back when the sleep is announced, so the bus cannot stop in the middle of a report.
 *                  At the wake the pipe is cleared at both ends, the raw mode is asked for as at the start, and the
 *                  reading begins again.
 *   an error       Of any kind, at any step: wait, clear the pipe at both ends, go on. A tenth of a second the first
 *                  time, twice that the next, a minute at most, and for as long as the trackpad is there.
 *   no answer      A sleep can lose the trackpad: it answers nothing at its address any more, and each transfer ends with
 *                  kUSBNotRespondingErr (seen on the iBook, at a second wake). No pipe can be cleared then. So its port is
 *                  asked for its state, and if the port is off, or at the second error in a row, the port is reset and the
 *                  trackpad set up anew (USB DDK reference, "USBResetDevice"). The same at the fifth error in a row of any
 *                  kind. "The reset" below says more.
 *   its signal     When Mac OS 9 sets up a device that can wake a computer, it allows it to (remote wakeup; the composite
 *                  driver, code 42C). This one can: its button wakes Bruno's iBook, whose ports are set up for that; a touch
 *                  does not (Bruno's MacOS9-Sleep, FINDINGS.md). Such a signal on a bus that is just going to sleep may be how a
 *                  sleep loses it. That is a guess: of the sleeps that began while it was sending 5 of 7 lost it, of those
 *                  that began in quiet none of 8, and one is unclear. With our Sleep Assistant
 *                  its port cannot wake the Mac, so nobody misses the signal: it is asked about at the start and forbidden.
 *   half a report  A read asks for two whole packets, so a report that is joined in its middle ends as one of the wrong
 *                  length and not as an error.
 *   no finger      For a minute, with reports still coming: the raw mode is asked for again, which should leave the
 *                  trackpad quiet until the next touch, as it is after the start. Mac OS 9 takes every interrupt of its
 *                  USB port for somebody at work (USBRemoteWakeupISR), so beside a trackpad that never stops it never
 *                  goes to sleep by itself.
 *   at rest        What the sensors say without a finger is taken anew from the first report after a mode request, as in Bruno's,
 *                  but only if that comes at once. From a trackpad that has been quiet the first report comes because of a
 *                  finger, and with the finger taken for rest that first stroke would move nothing. Then the old level holds.
 *
 * "At both ends" is Apple's rule (USB DDK reference, "Data Toggle Synchronization"): a pipe that was reset, aborted or
 * cleared expects DATA0 next, and the device has to be told with CLEAR_FEATURE(ENDPOINT_HALT). First the trackpad, then our
 * end: the block of that request names the pipe, so when it fails the library stalls the pipe once more (64A0 again, seen in
 * the emulator on 2026-12-28, whose mouse refuses the request). A reset after it, whatever the answer, takes that away too.
 *
 * The reset is asked for with the trackpad's own reference (gDevice, see FindDevice), so the hub driver does it and we stay
 * loaded. With the interface's reference the system's composite driver would: it takes this driver out, loads it again, and
 * after five resets that failed it never tries once more. The library ends the interface's reference and its pipes as the
 * first thing in the call, even if the reset is then refused; the trackpad's own stays good, also when the reset fails, so it
 * can be asked for as often as it takes. After it come the composite driver's own steps: the configuration, a new interface
 * reference, and then ours from the top. It takes every interface of the device along; this trackpad has only the one.
 * The waits are given with the trackpad's own reference too. When a device goes, the library takes back the delays that belong
 * to it (8264), but it can no longer tell that of one with an interface reference which a reset has ended (1EFC): that one
 * would come back to a driver that is gone.
 *
 * Every announcement is followed by a wake or by a call-off, for a doze as for a sleep (NativeSleepTask, code C980 of
 * USBFamilyExpertLib), so gPark cannot stay on. */
enum { kTpStClear = kTpStStopped + 1, kTpStWait, kTpStParked,       /* our steps: the log program is shown 7 for them */
       kTpStSignal, kTpStNoSignal,                                  /* 11 and 12: its signal */
       kTpStPort, kTpStReset, kTpStFindConfig, kTpStSetConfig, kTpStNewIface };     /* 13 to 17: the reset */
#define kAnyError   4                   /* so many errors in a row, and at the next the port is reset whatever they are */
#define kGoneTries  3                   /* so many, and a port that says "nothing connected" is reset all the same: it says so
                                         * until the system has seen to a change there, and that may never come after a sleep */
#define kFirstWait  100UL               /* ms */
#define kLastWait   60000UL
#define kQuietTicks 3600UL              /* no finger for so long: make the trackpad quiet */
#define kGapTicks   60UL                /* no report for so long: it was quiet by itself */
#define kFreshTicks 30UL                /* a report so soon after a mode request: nobody has touched the trackpad yet */
#define kRisen      5                   /* with every sensor up by so much, a touch might never seem to end (TPM_HOLD) */

static volatile UInt8 gFlight;          /* gIo is with the USB library, which takes a block twice if it is given twice */
static volatile UInt8 gPark;            /* from a sleep's announcement to the wake: nothing more is sent, nothing logged */
static UInt8  gSetUp;                   /* the interface has been configured */
static UInt8  gModeToo;                 /* after the pipe the raw mode as well */
static UInt32 gNext, gWait;             /* the step after a wait, and its ms */
static UInt32 gTries;                   /* errors in a row: no whole report since */
static UInt8  gUsed;                    /* a finger or the button since the trackpad was last made quiet */
static UInt32 gUsedTick, gLastTick;     /* the last time of that, and the last report of any kind */
static UInt32 gReinitTick;              /* the last mode request because of a report in the mouse mode */
static UInt8  gFresh;                   /* the next whole report is the first since a mode request or a wake, */
static UInt32 gFreshTick;               /* and that was then */
static TpIo   gPause;                   /* the waits' own block. One that a sleep falls into can end a minute late, for the
                                         * bus's 16-bit frame number may begin again at 0; gIo has to be free at the wake */
static volatile UInt8 gPauseOn;
static UInt16 gConfig, gNumber;         /* the reset: the configuration, and the interface's number in it */
static UInt8  gStatus[2];               /* the trackpad's own status: bit 1 of the first byte, it may signal */
/* for the log only */
#define kNotDone    1                   /* for an error: that step has not been taken */
static UInt32 gCut;                     /* reports of a wrong length: halves */
static UInt32 gResets, gRowResets, gBackResets, gWakeResets;    /* resets of the port so far; and when those began */
static UInt8  gPortAsked;               /* the port has been asked since the wake, and this was its first answer: */
static OSStatus gPortSt;
static OSStatus gPortErr;               /* what the last reset came to */
static OSStatus gDeviceErr;             /* why there is no gDevice */
static OSStatus gSignalErr, gNoSignalErr;               /* its signal: asked about, and forbidden */
static UInt8  gSignal;                  /* the first byte of its status then */
static UInt32 gWakeTick;                /* the last wake */
static UInt32 gAgain;                   /* the first read after it: so many ticks, and one */
static OSStatus gRowErr, gBackErr, gParkErr, gParkSt, gResetErr, gClearErr;
static UInt32 gRowStage, gRowTick, gBackTries, gBackTicks, gQuiets, gQuietReads, gQuietTick;
static UInt32 gWakeReads, gWakeErrs, gWakeCut, gWakeShort, gParkTicks;
static UInt8  gParkRead;                /* a read was out when the sleep was announced */
static volatile UInt8 gSayRow, gSayBack;                /* the log owes these lines */
static void Later(Boolean quiet);       /* a look at the log in ten seconds */

static void Forget(void)                /* the finger: the pointer must not jump, nor the button stay down */
{
    gMotion.touching = 0;
    gMotion.have = 0;
    gMotion.click = 0;
    gMotion.twoRecently = 0;
    gMotion.hold = gMotion.dragging = gMotion.again = gMotion.button = 0;
    PressButton(0, 0);
}

static void Fresh(void)
{
    gFresh = 1;
    gFreshTick = TickCount();
}

/* Is every sensor along the longer side above its level at rest? A finger is on some of them only, so it is the level that
 * has risen. (The other side has slots without a sensor. A touch has to be seen on both, so one is enough.) */
static Boolean Risen(void)
{
    UInt8 v[2 * TPM_N];
    int i;
    TpAxes(gReport, v);
    for (i = 0; i < TPM_N; i++) if ((SInt8)(v[i] - gMotion.base[i]) < kRisen) return false;
    return true;
}

static void Restart(void)
{
    gBlk.restarts++;
    Forget();
    gStage = kTpStReadMode;
}

/* What the waits and the requests to the trackpad as a whole are given with. */
static USBReference Own(void)
{
    return gDevice ? gDevice : gIface;
}

/* It has not answered at all, and its port can be asked and reset. */
static Boolean Silent(OSStatus err)
{
    return err == kUSBNotRespondingErr && gDevice;
}

/* After an error: a wait, then the step that has a chance of putting it right. */
static void Trouble(OSStatus err)
{
    UInt32 at = gStage;
    Fail(err);
    if (!gTries) { gRowErr = err; gRowStage = at; gRowTick = TickCount(); gRowResets = gResets; }
    if (gTries == 5) { gSayRow = 1; AskForTask(true); } /* about three seconds of them: worth a line */
    switch (at) {
    case kTpStConfigure:
    case kTpStFindPipe:   gNext = at; break;
    case kTpStSignal:
    case kTpStNoSignal:   gNext = kTpStReadMode; break;
    case kTpStReadMode:
    case kTpStWriteMode:
    case kTpStVerifyMode: gNext = kTpStFindPipe; break; /* as in Bruno's: without the mode it may still read */
    default:              gNext = kTpStClear; break;
    }
    if (gDevice && (at >= kTpStPort || gTries >= kAnyError)) gNext = kTpStPort;
    gWait = gTries < 10 ? kFirstWait << gTries : kLastWait;
    gTries++;
    gStage = at < kTpStPort && Silent(err) ? kTpStPort : kTpStWait;     /* the port is asked at once */
}

/* A step the reading can do without: true if it has failed. Then on to the next all the same, unless nobody answers. */
static Boolean Missed(OSStatus err, UInt32 next)
{
    if (err == noErr) return false;
    if (Silent(err)) Trouble(err);
    else { Fail(err); gStage = next; }
    return true;
}

/* Where to begin: at the top if the interface was never configured, otherwise with a clean pipe. A reset that did not come to
 * its end has left no interface: then with a new one. */
static void Begin(void)
{
    Forget();
    gStage = !gIface ? kTpStReset : !gSetUp ? kTpStConfigure : !gPipe ? kTpStReadMode : kTpStClear;
    gModeToo = 1;
}

/* The port's answer (USBPortStatus), and what follows from it. */
static void PortSays(OSStatus st)
{
    if (!gPortAsked) { gPortAsked = 1; gPortSt = st; }
    if (st == kUSBDeviceBusy || (st == kUSBDeviceDisconnected && gTries < kGoneTries)) Trouble(st);     /* asked again, later */
    else if (st == kUSBPortDisabled || st == kUSBDeviceSuspended || st == kUSBDeviceDisconnected || gTries > 1)
        gStage = kTpStReset;
    else {                                              /* the port is in order, or it cannot say: once more without a reset */
        Begin();
        gNext = gStage;
        gWait = kFirstWait;
        gStage = kTpStWait;
    }
}

/* A whole report has been read; before: when the one before it came. */
static void Whole(UInt32 before)
{
    gReinits = 0;
    if (gTries) {
        gBackErr = gBlk.lastErr;
        gBackTries = gTries;
        gBackResets = gResets - gRowResets;
        gBackTicks = TickCount() - gRowTick;
        gTries = 0;
        gSayBack = 1;
        AskForTask(true);
    }
    if (gFresh) {
        gFresh = 0;
        if (gLastTick - gFreshTick < kFreshTicks || Risen()) gMotion.started = 0;       /* this report is the level at rest */
    }
    Pointer();
    if (gMotion.touching || gButton) gUsed = 1;
    if (gMotion.touching || gButton || gLastTick - before > kGapTicks) gUsedTick = gLastTick;
    else if (gUsed && gLastTick - gUsedTick > kQuietTicks) {
        gUsed = 0;                                      /* once for each time it was used, whether it helps or not */
        gQuiets++;
        gStage = kTpStReadMode;
        Later(true);
    }
}

/* One completion routine for the whole chain: configure, mode switch, then reads for good. */
static void Done(USBPB *pb)
{
    OSStatus st = pb->usbStatus;
    UInt32 i;

    gFlight = 0;                                        /* fork: from here on gIo is ours again */
    if (gRemoving) return;
    if (gStage == kTpStConfigure && st == noErr) gSetUp = 1;
    if (gPark) { gParkSt = st; gStage = kTpStParked; gBlk.stage = kTpStStopped; return; }

    switch (gStage) {
    case kTpStConfigure:
        if (st != noErr) { Trouble(st); break; }        /* fork: Trouble, Bruno's 1.1 stopped here */
        gStage = kTpStSignal;                           /* fork: Bruno's went on with the mode */
        break;
    case kTpStSignal:                                   /* fork, and the next */
        gSignalErr = st;
        if (Missed(st, kTpStNoSignal)) break;
        gSignal = gStatus[0];
        gStage = gSignal & 2 ? kTpStNoSignal : kTpStReadMode;
        break;
    case kTpStNoSignal:
        gNoSignalErr = st;
        if (Missed(st, kTpStReadMode)) break;
        gStage = kTpStReadMode;
        break;
    case kTpStReadMode:
        if (Missed(st, kTpStFindPipe)) break;           /* fork: Bruno's lines, but for a trackpad that does not answer */
        for (i = 0; i < 8; i++) gBlk.modeBefore[i] = gMode[i];
        gMode[0] = 0x04;                                /* raw sensor mode */
        gStage = kTpStWriteMode;
        break;
    case kTpStWriteMode:
        if (Missed(st, kTpStFindPipe)) break;
        gStage = kTpStVerifyMode;
        break;
    case kTpStVerifyMode:
        if (Missed(st, kTpStFindPipe)) break;
        for (i = 0; i < 8; i++) gBlk.modeAfter[i] = gMode[i];
        gStage = kTpStFindPipe;
        break;
    case kTpStFindPipe:
        if (st != noErr) { Trouble(st); break; }        /* fork: Trouble, Bruno's 1.1 stopped here */
        gPipe = pb->usbReference;
        Fresh();                                        /* fork: every mode request ends here */
        gStage = kTpStRead;
        break;
    case kTpStClear:                                    /* fork */
        gClearErr = st;
        if (Silent(st)) { Trouble(st); break; }
        if (st != noErr) Fail(st);                      /* it may read all the same; if not, the read says so */
        gResetErr = fpResetPipe(gPipe);                 /* our end, now and not before: see "both ends" above */
        gStage = gModeToo ? kTpStReadMode : kTpStRead;
        gModeToo = 0;
        break;
    case kTpStPort:                                     /* fork, and the reset's steps down to the new interface */
        PortSays(st);
        break;
    case kTpStReset:
        gPortErr = st;
        if (st != noErr) { Trouble(st); break; }
        gStage = kTpStFindConfig;
        break;
    case kTpStFindConfig:
        if (st != noErr) { Trouble(st); break; }
        gConfig = pb->usb.cntl.WValue;
        gNumber = pb->usb.cntl.WIndex;
        gStage = kTpStSetConfig;
        break;
    case kTpStSetConfig:
        if (st != noErr) { Trouble(st); break; }
        gStage = kTpStNewIface;
        break;
    case kTpStNewIface:
        if (st != noErr) { Trouble(st); break; }
        gIface = pb->usbReference;
        gStage = kTpStConfigure;
        break;
    case kTpStRead:
        if (st == noErr) {
            UInt32 n = pb->usbActCount, before = gLastTick;
            if (n > kReadLen) n = kReadLen;
            gLastTick = TickCount();
            gBlk.reads++;
            gBlk.lastLen = n;
            Copy(gBlk.last, gReport, kTpReportMax);
            if (n == kTpReportLen) Whole(before);
            else if (n > kPacket || n == kTpReportLen - kPacket) gCut++;        /* fork: half a raw report; the next is whole */
            else if (n != 0 && (gReinits < kMaxReinits || gLastTick - gReinitTick > kReinitTicks)) {    /* back in mouse mode */
                gBlk.shortReports++;
                gReinits++;
                gReinitTick = gLastTick;
                Restart();
            }
        } else {                                        /* fork: Bruno's 1.1 stopped here, for every error but one */
            gBlk.readErrors++;
            Forget();
            Trouble(st);
        }
        break;
    default:
        gStage = kTpStStopped;
        break;
    }
    Step();
}

static void Request(UInt8 type, UInt8 request)
{
    gIo.pb.usb.cntl.BMRequestType = type;               /* class request to the interface */
    gIo.pb.usb.cntl.BRequest = request;
    gIo.pb.usb.cntl.WValue = 0x0300;                    /* feature report 0 */
    gIo.pb.usb.cntl.WIndex = 0;
    gIo.pb.usbBuffer = gMode;
    gIo.pb.usbReqCount = 8;
}

static void Blank(TpIo *io, USBReference ref, USBCompletion done)       /* fork: Bruno's lines from Step, for both blocks */
{
    io->pb.pbVersion = kUSBCurrentPBVersion;
    io->pb.pbLength = sizeof(TpIo);
    io->pb.usbReference = ref;
    io->pb.usbCompletion = done;
    io->pb.usbStatus = noErr;
    io->pb.usbBuffer = nil;
    io->pb.usbReqCount = 0;
    io->pb.usbActCount = 0;
    io->pb.usbFlags = 0;
    io->pb.usbClassType = 0;
    io->pb.usbSubclass = 0;
    io->pb.usbProtocol = 0;
    io->pb.usbOther = 0;
    io->pb.usb.cntl.WValue = 0;
    io->pb.usb.cntl.WIndex = 0;
}

static void PauseDone(USBPB *pb)        /* fork: a wait is over */
{
#pragma unused(pb)
    gPauseOn = 0;
    if (gRemoving || gStage != kTpStWait) return;       /* a sleep came in between, and the wake has begun again */
    gStage = gNext;
    Step();
}

static void Step(void)
{
    OSStatus err;

    if (gRemoving || gFlight) return;                   /* fork: gFlight */
    /* The depth limit stops a stack overflow if completions ever run inside the call.
     * fork: Bruno's 1.1 then sent nothing more; a delay's completion always comes later, so go on from there. */
    if (gDepth >= kMaxDepth && gStage != kTpStWait) { gNext = gStage; gWait = kFirstWait; gStage = kTpStWait; }
    gBlk.stage = gStage < kTpStStopped ? gStage : kTpStStopped;
    if (gStage == kTpStStopped || gStage == kTpStParked) return;
    if (gStage == kTpStWait) {                          /* fork */
        if (gPauseOn) return;                           /* one from before a sleep is still out: it ends this wait too */
        Blank(&gPause, Own(), PauseDone);
        gPause.pb.usbReqCount = gWait;
        gPauseOn = 1;
        err = fpDelay(&gPause.pb);
        if (err == noErr || err == kUSBPending) return;
        gPauseOn = 0;                                   /* refused: its one reason is a trackpad that is gone, and the */
        Fail(err);                                      /* system hands us a new one when there is one again */
        gStage = kTpStStopped;
        return;
    }
    gDepth++;
    Blank(&gIo, gStage == kTpStRead || gStage == kTpStClear ? gPipe : gStage >= kTpStSignal ? Own() : gIface, Done);
    gFlight = 1;                                        /* fork: before the call, for the completion may come first */

    switch (gStage) {
    case kTpStSignal:                                   /* fork, down to the new interface */
        gIo.pb.usb.cntl.BMRequestType = 0x80;           /* IN, a standard request, to the device: GET_STATUS */
        gIo.pb.usb.cntl.BRequest = 0;
        gIo.pb.usbBuffer = gStatus;
        gIo.pb.usbReqCount = 2;
        err = fpDeviceRequest(&gIo.pb);
        break;
    case kTpStNoSignal:
        gIo.pb.usb.cntl.BMRequestType = 0;              /* OUT, the same: CLEAR_FEATURE(DEVICE_REMOTE_WAKEUP) */
        gIo.pb.usb.cntl.BRequest = kUSBRqClearFeature;
        gIo.pb.usb.cntl.WValue = kUSBFeatureDeviceRemoteWakeup;
        err = fpDeviceRequest(&gIo.pb);
        break;
    case kTpStPort:
        err = fpPortStatus(&gIo.pb);
        break;
    case kTpStReset:
        gIface = 0;                                     /* first: they end in this call, whatever comes of it */
        gPipe = 0;
        gSetUp = 0;
        gResets++;
        err = fpResetDevice(&gIo.pb);
        break;
    case kTpStFindConfig:                               /* from here on as Apple's composite driver does it (294 to 4E8) */
        gIo.pb.usbOther = 0xFF;                         /* no alternate settings. The rest is 0: any interface, any power */
        err = fpFindNextInterface(&gIo.pb);
        break;
    case kTpStSetConfig:
        gIo.pb.usb.cntl.WValue = gConfig;
        err = fpSetConfiguration(&gIo.pb);
        break;
    case kTpStNewIface:
        gIo.pb.usb.cntl.WIndex = gNumber;
        err = fpNewInterfaceRef(&gIo.pb);
        break;
    case kTpStClear:                                    /* fork: the trackpad's end; ours when it has answered (Done) */
        gIo.pb.usbFlags = kUSBAddressRequest;           /* the library fills in the endpoint's address */
        gIo.pb.usb.cntl.BMRequestType = kUSBEndpoint;   /* OUT, a standard request, to the endpoint */
        gIo.pb.usb.cntl.BRequest = kUSBRqClearFeature;  /* WValue 0: ENDPOINT_HALT */
        err = fpDeviceRequest(&gIo.pb);
        break;
    case kTpStConfigure:
        err = fpConfigureInterface(&gIo.pb);
        break;
    case kTpStReadMode:
    case kTpStVerifyMode:
        Request(0xA1, 1);                               /* IN, GET_REPORT */
        err = fpDeviceRequest(&gIo.pb);
        break;
    case kTpStWriteMode:
        Request(0x21, 9);                               /* OUT, SET_REPORT */
        err = fpDeviceRequest(&gIo.pb);
        break;
    case kTpStFindPipe:
        gIo.pb.usbFlags = kUSBIn;
        gIo.pb.usbClassType = kUSBInterrupt;
        err = fpFindNextPipe(&gIo.pb);
        break;
    default:
        gIo.pb.usbBuffer = gReport;
        gIo.pb.usbReqCount = kReadLen;                  /* fork: Bruno's asked for one raw report, 81 bytes */
        if (!gAgain) gAgain = TickCount() - gWakeTick + 1;      /* fork: for the log */
        err = fpIntRead(&gIo.pb);
        break;
    }
    gDepth--;

    /* As in Apple's samples: noErr and kUSBPending both mean the completion will run. Never submit
     * the block a second time on a guess. Anything else: no completion is coming.
     * fork: Bruno's 1.1 stopped for good then. */
    if (err != noErr && err != kUSBPending) {
        gFlight = 0;
        if (gStage == kTpStReset) gPortErr = err;
        if (gStage == kTpStPort) PortSays(err);         /* "busy" comes this way */
        else Trouble(err);
        Step();
    }
}

/* fork: a sleep is coming (Notify, task level). Nothing more goes out, and a read that is out is taken back. */
static void Park(void)
{
    gPark = 1;                                          /* first: the read can come back inside the next call */
    gParkRead = gFlight && gStage == kTpStRead;
    gParkTicks = TickCount() - gLastTick;
    gParkErr = gParkSt = noErr;
    if (gParkRead) gParkErr = fpAbortPipe(gPipe);
    if (!gFlight) { gStage = kTpStParked; gBlk.stage = kTpStStopped; }
}

/* fork: the wake, or a sleep that was called off. */
static void Unpark(void)
{
    gPark = 0;
    gTries = gReinits = 0;
    gUsed = 1;                                          /* after a wake the trackpad sends, touched or not (measured) */
    gUsedTick = gLastTick = TickCount();
    Fresh();                                            /* for the way below that asks for no mode */
    if (!gGiven || gRemoving) return;
    if (gFlight) {                                      /* a request on the way to the reading goes on by itself; a read */
        if (gStage == kTpStRead) (void)fpAbortPipe(gPipe);      /* that could not be taken back comes now, as an error */
        return;
    }
    Begin();
    Step();
}

static OSStatus Find(CFragConnectionID conn, ConstStr255Param name, void *out)
{
    CFragSymbolClass cls;
    return FindSymbol(conn, name, (Ptr *)out, &cls);
}

static OSStatus LoadUSB(void)
{
    CFragConnectionID conn;
    Ptr mainAddr;
    Str255 why;
    OSStatus err = GetSharedLibrary("\pUSBServicesLib", kPowerPCCFragArch, kReferenceCFrag, &conn, &mainAddr, why);
    if (err == noErr) err = Find(conn, "\pUSBConfigureInterface", &fpConfigureInterface);
    if (err == noErr) err = Find(conn, "\pUSBDeviceRequest", &fpDeviceRequest);
    if (err == noErr) err = Find(conn, "\pUSBFindNextPipe", &fpFindNextPipe);
    if (err == noErr) err = Find(conn, "\pUSBIntRead", &fpIntRead);
    if (err == noErr) err = Find(conn, "\pUSBResetPipeByReference", &fpResetPipe);      /* fork, and the next two */
    if (err == noErr) err = Find(conn, "\pUSBAbortPipeByReference", &fpAbortPipe);
    if (err == noErr) err = Find(conn, "\pUSBDelay", &fpDelay);
    gDeviceErr = err;                                   /* the reset's: without one of them there is no reset, and no harm */
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBPortStatus", &fpPortStatus);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBResetDevice", &fpResetDevice);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBFindNextInterface", &fpFindNextInterface);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBSetConfiguration", &fpSetConfiguration);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBNewInterfaceRef", &fpNewInterfaceRef);
    return err;
}

/* fork: the trackpad's own reference, for the waits and the reset. The system gives us the interface's only. But its USB Expert
 * writes both into the interface's entry in the Name Registry before it loads a driver for it (USBFamilyExpertLib, code AC78,
 * the same in the ROM of 2001 and in this iBook's). At system task time. */
static void FindDevice(USBInterfaceRef ref)
{
    OSStatus (*entryOf)(RegEntryID *entry, USBDeviceRef ref);           /* for an interface's reference as well: B5C8 */
    OSStatus (*entryInit)(RegEntryID *entry);
    OSStatus (*entryDispose)(RegEntryID *entry);
    OSStatus (*propertyGet)(const RegEntryID *entry, const RegPropertyName *name, void *value, RegPropertyValueSize *size);
    CFragConnectionID conn;
    Ptr mainAddr;
    Str255 why;
    RegEntryID entry;
    USBDeviceRef device = 0;
    RegPropertyValueSize size = sizeof device;

    gDevice = 0;
    if (gDeviceErr == noErr) gDeviceErr = GetSharedLibrary("\pUSBManagerLib", kPowerPCCFragArch, kReferenceCFrag, &conn, &mainAddr, why);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pUSBReferenceToRegEntry", &entryOf);
    if (gDeviceErr == noErr) gDeviceErr = GetSharedLibrary("\pNameRegistryLib", kPowerPCCFragArch, kReferenceCFrag, &conn, &mainAddr, why);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pRegistryEntryIDInit", &entryInit);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pRegistryEntryIDDispose", &entryDispose);
    if (gDeviceErr == noErr) gDeviceErr = Find(conn, "\pRegistryPropertyGet", &propertyGet);
    if (gDeviceErr != noErr) return;
    gDeviceErr = entryInit(&entry);
    if (gDeviceErr != noErr) return;
    gDeviceErr = entryOf(&entry, ref);
    if (gDeviceErr == noErr) gDeviceErr = propertyGet(&entry, "parent-deviceRef", &device, &size);
    (void)entryDispose(&entry);                         /* the entry stays; this is about our note of it only */
    if (gDeviceErr == noErr && (size != sizeof device || !device || device == ref)) gDeviceErr = paramErr;
    if (gDeviceErr == noErr) gDevice = device;
}

/* At system task time. Anything wrong with the file leaves the defaults. */
static void LoadPrefs(void)
{
    short vRef, ref;
    long dir, n = sizeof(TpPrefs);
    FSSpec spec;
    TpPrefs p;
    gPrefs = kTpDefaults;
    if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kDontCreateFolder, &vRef, &dir) == noErr &&
        FSMakeFSSpec(vRef, dir, kTpPrefsFile, &spec) == noErr && FSpOpenDF(&spec, fsRdPerm, &ref) == noErr) {
        if (FSRead(ref, &n, &p) == noErr && n == sizeof(TpPrefs) && TpPrefsValid(&p)) gPrefs = p;
        (void)FSClose(ref);
    }
    if (NewGestaltValue(kTpPrefsSelector, (long)&gPrefs) != noErr)
        (void)ReplaceGestaltValue(kTpPrefsSelector, (long)&gPrefs);
}

/* fork: the pointer's record and Mac OS 9's list of them.
 *
 * ADBReInit throws every record out of the Cursor Device Manager's list and puts back the ADB mice's only. Mac OS 9
 * calls it when a USB keyboard comes up (the ROM's USBShimKeyboard, for every boot keyboard: so an external keyboard
 * that comes up after the trackpad does it) and in every wake. A move sent to a record that is not in the list does
 * nothing and says noErr, while the button still works; and the record may be somebody else's memory by then.
 *
 * So the record is looked for before each use. The list is whole at any moment, so this is safe at interrupt level:
 * Apple's code takes a record out with one store before it gives the memory back (CrsrDevDisposeDev). If ours is gone, a
 * notification with no mark, icon, sound or text brings us to system task time, where a new one can be made. The look
 * and the notification are Bruno's own, from the branch sleep-wake (bb459e82); the further tries once a second, the fixed
 * routine descriptor and the log are ours. */
#define kMovesSeen  100                 /* after so many moves the log says whether the pointer moved */
#define kRawMouse   (*(const volatile Point *)0x82C)

static UInt32 gListed;                  /* the records the last look went through */
static UInt32 gMade, gMadeTick;         /* our records so far, and when the last one was made */
static UInt32 gLost, gLostTick, gLostList;
static UInt8  gLostApp[32];             /* the program in front then: CurApName */
static UInt8  gTrust;                   /* the list does not show a record just made: do as 1.1 did */
static UInt32 gMoves;                   /* moves sent to this record, up to kMovesSeen */
static Point  gMoveFrom;
static UInt8  gMoved;
static volatile UInt8 gSayLoad, gSayLost, gSayMoves;    /* the log owes these lines */
static UInt32 gInitTick;

static Boolean Listed(CursorDevicePtr d)
{
    CursorDevicePtr dev = nil;
    for (gListed = 0; gListed < 64; gListed++) {
        if (CursorDeviceNextDevice(&dev) != noErr || !dev) break;
        if (dev == d && dev->refCon == (long)&gBlk) return true;
    }
    return false;
}

/* At system task time: the system takes memory and reads a resource for it. */
static void MakeCursor(void)
{
    OSErr err;
    CursorDevicePtr dev = nil;
    if (gCursor) return;
    gMadeTick = TickCount();
    err = CursorDeviceNewDevice(&dev);
    gBlk.cursorErr = err;
    if (err != noErr || !dev) return;
    dev->refCon = (long)&gBlk;                          /* how Listed knows it */
    (void)CursorDeviceSetAcceleration(dev, 0x00010000);
    (void)CursorDeviceSetButtons(dev, 1);
    gBlk.dpi = kTpPointerDpi[gPrefs.pointerSpeed - 1];
    (void)CursorDeviceUnitsPerInch(dev, (Fixed)gBlk.dpi << 16);
    gTrust = !Listed(dev);
    gMade++;
    gMoves = 0;
    gMoved = 0;
    gBlk.cursor = dev;
    gCursor = dev;                                      /* last: reports come in between */
}

/* The log's own rule (tplog.h): not in a sleep, and not until 5 s after a wake. */
static Boolean LogOK(void)
{
    return !gPark && (!gWakeTick || TickCount() - gWakeTick > 300);
}

/* Ten seconds after each wake, and after the trackpad was asked to be quiet, the log says what has come of it. That has a
 * delay of its own: when nobody touches the trackpad, or when it is dead, no report comes that could bring us there. */
#define kLookMs     10000UL
#define kLookTicks  590UL               /* a little less, in ticks: the two clocks differ */
#define kBackLines  20                  /* of these two kinds of line only so many from one load */
#define kQuietLines 5
static UInt32 gBacks;
static TpIo gClock;                     /* the third block, for this delay and nothing else */
static volatile UInt8 gClockOn;         /* it is with the USB library */
static volatile UInt8 gOweWake, gOweQuiet, gSayWake, gSayQuiet;

static void ClockDone(USBPB *pb);
static void StartClock(void)
{
    OSStatus err;
    if (gClockOn || gRemoving || !gGiven) return;
    Blank(&gClock, Own(), ClockDone);
    gClock.pb.usbReqCount = kLookMs;
    gClockOn = 1;
    err = fpDelay(&gClock.pb);
    if (err != noErr && err != kUSBPending) gClockOn = 0;       /* then the next report brings the line (AfterReport) */
}

static void LookDue(void)
{
    if (gOweWake && TickCount() - gWakeTick > kLookTicks) { gOweWake = 0; gSayWake = 1; }
    if (gOweQuiet && TickCount() - gQuietTick > kLookTicks) { gOweQuiet = 0; gSayQuiet = 1; }
}

static void ClockDone(USBPB *pb)
{
#pragma unused(pb)
    gClockOn = 0;
    if (gRemoving || gPark) return;                     /* in a sleep: the wake starts it again */
    LookDue();
    if (gSayWake || gSayQuiet) AskForTask(true);
    if (gOweWake || gOweQuiet) StartClock();            /* it was still the one from before a sleep */
}

static void Later(Boolean quiet)
{
    if (quiet) {
        if (gQuiets > kQuietLines) return;
        gQuietReads = gBlk.reads;
        gQuietTick = TickCount();
        gOweQuiet = 1;
    } else {
        gWakeReads = gBlk.reads; gWakeErrs = gBlk.readErrors; gWakeCut = gCut; gWakeShort = gBlk.shortReports;
        gBlk.modeBefore[0] = gBlk.modeAfter[0] = 0xFF;  /* until they are read again */
        gClearErr = gResetErr = kNotDone;
        gWakeResets = gResets;
        gPortAsked = 0;
        gAgain = 0;
        gOweWake = 1;
        gOweQuiet = 0;
    }
    StartClock();
}

static Boolean Owed(void)
{
    return gSayLoad || gSayLost || gSayMoves || gSayRow || gSayBack || gSayWake || gSayQuiet;
}

/* An error, and what it says. A transfer ends with -6916 plus the USB controller's own number for what went wrong. */
static void LgErr(OSStatus e)
{
    static const char *const what[] = { "bad checksum", "bad bits", "out of step with the trackpad", "the trackpad refused",
        "no answer from the trackpad", "a damaged packet", "an unexpected packet", "more data than there was room for" };
    LgNum(e, 1);
    if (e >= -6915 && e <= -6908) { LgPut(" ("); LgPut(what[e + 6915]); LgPut(")"); }
    else if (e == kUSBPipeStalledError) LgPut(" (the pipe is blocked by an earlier error)");
    else if (e == kUSBAbortedError) LgPut(" (taken back)");
    else if (e == kUSBPortDisabled) LgPut(" (the port is off)");
    else if (e == kUSBDeviceSuspended) LgPut(" (the port is suspended)");
    else if (e == kUSBDeviceDisconnected) LgPut(" (nothing connected, or a change there)");
    else if (e == kUSBDeviceBusy) LgPut(" (busy)");
    else if (e == kUSBUnknownDeviceErr) LgPut(" (no such device)");
    else if (e == kNotDone) LgPut(" (not done)");
}

static void LgStep(OSStatus e, UInt32 stage)
{
    LgErr(e); LgPut(" at step "); LgNum((long)stage, 1);
}

static void SayLog(void)
{
    Boolean first = !gLgLines;
    if (gLgLines >= kLgLines) { gSayLoad = gSayLost = gSayMoves = gSayRow = gSayBack = gSayWake = gSayQuiet = 0; return; }
    if (gSayLoad) {
        gSayLoad = 0;
        gLgLines++;
        LgPut("----\r");
        LgClock();
        LgPut("Trackpad Driver " TPD_VERSION ", built " __DATE__ " " __TIME__ " (a fork of Bruno Castell\227's 1.1), loaded, load ");   /* 0227: the o with its accent, in Mac Roman */
        LgNum((long)gBlk.inits, 1);
        if (gStage == kTpStRead) LgPut(". It is reading the trackpad: ");
        else {
            LgPut(gStage == kTpStWait ? ". It will try again (" : gStage == kTpStStopped ? ". It has STOPPED (" :
                  ". It is NOT reading the trackpad yet (step ");
            if (gStage != kTpStWait && gStage != kTpStStopped) { LgNum((long)gStage, 1); LgPut(", "); }
            LgPut("last error "); LgStep(gBlk.lastErr, gBlk.errStage); LgPut("): ");
        }
        LgNum((long)gBlk.reads, 1); LgPut(" reports, "); LgNum((long)gBlk.readErrors, 1); LgPut(" errors. ");
        if (gCursor) LgPut(gTrust ? "The pointer's record was made, but the system's list does NOT show it" : "The pointer's record is in the system's list");
        else { LgPut("NO record for the pointer, error "); LgNum(gBlk.cursorErr, 1); }
        LgPut(". The trackpad's signal to wake the Mac was ");
        if (gSignalErr != noErr) { LgPut("not read, "); LgErr(gSignalErr); } else LgPut(gSignal & 2 ? "on" : "off");
        if (gSignalErr != noErr || gSignal & 2) { LgPut(", and was forbidden with "); LgErr(gNoSignalErr); }
        if (gDevice) LgPut(". Its USB port can be reset");
        else { LgPut(". Its USB port can NOT be reset, error "); LgNum(gDeviceErr, 1); }
        LgPut(". Speeds: pointer "); LgNum((long)gPrefs.pointerSpeed, 1); LgPut(", scrolling "); LgNum((long)gPrefs.scrollSpeed, 1);
        LgPut(" of 5.\r");
    }
    if (gSayLost) {
        gSayLost = 0;
        gLgLines++;
        LgClock();
        LgPut("Mac OS 9 had thrown the pointer's record away (loss "); LgNum((long)gLost, 1);
        LgPut("): not among the "); LgNum((long)gLostList, 1); LgPut(" in its list, seen ");
        LgNum((long)(TickCount() - gLostTick), 1); LgPut(" ticks before this line, ");
        if (gLostApp[0]) { LgPut("with \""); LgName(gLostApp); LgPut("\" running; "); }
        else LgPut("before any program ran; ");
        LgNum((long)gBlk.sleeps, 1); LgPut(" sleeps and "); LgNum((long)gBlk.wakes, 1); LgPut(" wakes so far. ");
        if (gCursor) { LgPut("Made again "); LgNum((long)(gMadeTick - gLostTick), 1); LgPut(" ticks after that.\r"); }
        else { LgPut("NOT made again, error "); LgNum(gBlk.cursorErr, 1); LgPut("; tried again every second.\r"); }
    }
    if (gSayMoves) {
        gSayMoves = 0;
        gLgLines++;
        LgClock();
        LgPut("record "); LgNum((long)gMade, 1);
        LgPut(gMoved ? ": the pointer MOVES (" : ": the pointer does NOT move, though the record is in the list (");
        LgNum((long)gMoves, 1); LgPut(" moves sent; it was at "); LgNum(gMoveFrom.h, 1); LgPut(","); LgNum(gMoveFrom.v, 1); LgPut(" before them).\r");
    }
    if (gSayRow) {
        gSayRow = 0;
        gLgLines++;
        LgClock();
        LgNum((long)gTries, 1); LgPut(" errors in a row, the first "); LgStep(gRowErr, gRowStage);
        LgPut(", the last "); LgStep(gBlk.lastErr, gBlk.errStage);
        LgPut("; its USB port was reset "); LgNum((long)(gResets - gRowResets), 1);
        LgPut(" times. It goes on trying, at least once a minute.\r");
    }
    if (gSayBack) {
        gSayBack = 0;
        if (gBacks < kBackLines) {
            gBacks++;
            gLgLines++;
            LgClock();
            LgPut("the trackpad is back, "); LgNum((long)gBackTicks, 1); LgPut(" ticks after the first of ");
            LgNum((long)gBackTries, 1); LgPut(" errors in a row, "); LgStep(gRowErr, gRowStage);
            LgPut("; the last was "); LgErr(gBackErr);
            LgPut("; its USB port was reset "); LgNum((long)gBackResets, 1); LgPut(" times.\r");
        }
    }
    if (gSayWake) {
        gSayWake = 0;
        gLgLines++;
        LgClock();
        LgPut("wake "); LgNum((long)gBlk.wakes, 1); LgPut(", "); LgNum((long)((TickCount() - gWakeTick) / 60), 1);
        LgPut(" s ago (sleeps announced: "); LgNum((long)gBlk.sleeps, 1);
        LgPut("). At the sleep the last report was "); LgNum((long)gParkTicks, 1);
        if (gParkRead) { LgPut(" ticks old and the read was taken back: "); LgNum(gParkErr, 1); LgPut(", "); LgErr(gParkSt); }
        else LgPut(" ticks old and no read was out");
        LgPut(". At the wake the pipe was cleared: our end "); LgErr(gResetErr); LgPut(", the trackpad's "); LgErr(gClearErr);
        if (gPortAsked) { LgPut(". Its USB port was asked and said "); LgErr(gPortSt); }
        if (gResets != gWakeResets) {
            LgPut(". The port was reset "); LgNum((long)(gResets - gWakeResets), 1); LgPut(" times, the last time with "); LgErr(gPortErr);
        }
        if (gAgain) { LgPut(". The first read went out "); LgNum((long)gAgain - 1, 1); LgPut(" ticks after the wake"); }
        else LgPut(". No read has gone out since");
        LgPut("; its mode was "); LgNum((long)gBlk.modeBefore[0], 1); LgPut(" and is "); LgNum((long)gBlk.modeAfter[0], 1);
        LgPut(" (255: not read). Since then "); LgNum((long)(gBlk.reads - gWakeReads), 1); LgPut(" reports, ");
        LgNum((long)(gCut - gWakeCut), 1); LgPut(" of them halves and "); LgNum((long)(gBlk.shortReports - gWakeShort), 1);
        LgPut(" in mouse mode, and "); LgNum((long)(gBlk.readErrors - gWakeErrs), 1); LgPut(" errors. Now ");
        if (gStage == kTpStRead) LgPut("it is reading.\r");
        else {
            if (gStage == kTpStWait) LgPut("it waits to try again");
            else if (gStage == kTpStStopped) LgPut("it has STOPPED");
            else { LgPut("it is at step "); LgNum((long)gStage, 1); }
            LgPut(", after "); LgStep(gBlk.lastErr, gBlk.errStage); LgPut(".\r");
        }
    }
    if (gSayQuiet) {
        gSayQuiet = 0;
        gLgLines++;
        LgClock();
        LgPut("no finger for a minute, so the trackpad was asked to be quiet (time "); LgNum((long)gQuiets, 1);
        LgPut("). In the "); LgNum((long)((TickCount() - gQuietTick) / 60), 1); LgPut(" s since: ");
        LgNum((long)(gBlk.reads - gQuietReads), 1); LgPut(" reports.\r");
    }
    if (gLgLines >= kLgLines) LgPut("(no more lines from this load)\r");
    LgWrite(first);
}

static NMRec gNote;
static volatile UInt8 gNoteOn;          /* gNote is in the Notification Manager's queue */
static UInt32 gNoteTick;                /* when it was last put there */
static pascal void NoteDone(NMRecPtr note);
static RoutineDescriptor gNoteRD = BUILD_ROUTINE_DESCRIPTOR(uppNMProcInfo, NoteDone);   /* not NewNMUPP: that takes the
                                         * memory from whatever program is running when the driver is loaded */
_Static_assert(offsetof(NMRec, nmResp) == 28 && sizeof(NMRec) == 36, "NMRec is not the 68K layout");

/* Any level: NoteDone at the next system task time. Once a second at most, unless it is wanted at once. */
static void AskForTask(Boolean now)
{
    if (gNoteOn || gRemoving || (!now && TickCount() - gNoteTick < 60)) return;
    gNoteTick = TickCount();
    gNoteOn = 1;
    gNote.qType = nmType;
    gNote.nmResp = (NMUPP)&gNoteRD;                     /* no mark, icon, sound or text */
    if (NMInstall(&gNote) != noErr) gNoteOn = 0;
}

/* System task time. It can also be inside a wake: SayLog then waits for LogOK. */
static pascal void NoteDone(NMRecPtr note)
{
    (void)NMRemove(note);
    gNoteOn = 0;
    if (gRemoving) return;
    MakeCursor();                                       /* only if there is none */
    if (gSayLoad && gStage != kTpStRead && gStage != kTpStStopped && TickCount() - gInitTick < 180) {
        AskForTask(true);                               /* the first line can say more once the trackpad is read: 3 s at most */
        return;
    }
    if (Owed() && LogOK()) SayLog();
}

static Boolean IsName(const UInt8 *p)                   /* CurApName is no name until the first program runs */
{
    UInt32 i;
    if (p[0] == 0 || p[0] > 31) return false;
    for (i = 1; i <= p[0]; i++) if (p[i] < 32 || p[i] == 0xFF) return false;
    return true;
}

/* Any level: is our record in the system's list? If not, it is forgotten here and a new one asked for. */
static Boolean CursorThere(void)
{
    UInt32 i;
    if (!gCursor) { AskForTask(false); return false; }
    if (Listed(gCursor)) { gTrust = 0; return true; }
    if (gTrust) return true;
    gCursor = nil;
    gBlk.cursor = nil;
    gButton = 0;
    ControlKey(0);
    gLost++;
    gLostTick = TickCount();
    gLostList = gListed;
    for (i = 0; i < sizeof gLostApp; i++) gLostApp[i] = kCurApName[i];
    if (!IsName(gLostApp)) gLostApp[0] = 0;
    gSayLost = 1;
    AskForTask(gLostTick - gMadeTick > 60);             /* a record lost as soon as it is made: once a second */
    return false;
}

/* After each report: for the log, whether the pointer moves at all, and the way to task time while a line is owed. */
static void AfterReport(Boolean moved)
{
    if (moved && gMoves < kMovesSeen) {
        Point now = kRawMouse;
        if (!gMoves++) gMoveFrom = now;                 /* a move is carried out later, at the next vertical blank */
        else if (now.h != gMoveFrom.h || now.v != gMoveFrom.v) gMoved = 1;
        if (gMoves == kMovesSeen) gSayMoves = 1;
    }
    LookDue();
    if (Owed() && LogOK()) AskForTask(false);
}

static void DropCursor(void)
{
    if (!CursorThere()) return;                         /* fork: Bruno's 1.1 trusted gCursor */
    PressButton(0, 0);
    gBlk.cursor = nil;
    if (gCursor && Listed(gCursor)) (void)CursorDeviceDisposeDevice(gCursor);   /* fork: only one that is in the list */
    gCursor = nil;
}

static OSStatus ValidateHW(USBDeviceRef device, USBDeviceDescriptorPtr desc)
{
#pragma unused(device, desc)
    return noErr;
}

static OSStatus InitDevice(USBDeviceRef device, USBDeviceDescriptorPtr desc, UInt32 power)
{
#pragma unused(device, desc, power)
    return noErr;
}

static OSStatus InitInterface(UInt32 num, USBInterfaceDescriptorPtr iface,
                              USBDeviceDescriptorPtr dev, USBInterfaceRef ref)
{
#pragma unused(dev)
    OSStatus err;
    /* Take the mouse interface only, and let the system's own driver have anything else.
     * fork: this iBook's trackpad has no other; its keyboard is on ADB (the device tree, 2026-12-28). */
    if (iface == nil || iface->interfaceClass != 3 || iface->interfaceProtocol != 2) return paramErr;
    if (gGiven == ref && !gRemoving) return noErr;      /* fork: gGiven, for gIface changes with a reset */
    /* First load, or the system took the device away (sleep) and is handing it back. */
    gRemoving = 1;                                      /* fork: a read of the old one that is still out comes back for nothing */
    if (gFlight && gStage == kTpStRead) (void)fpAbortPipe(gPipe);       /* refused if that pipe is gone, and then no read is out */
    if (gPark) gWakeTick = TickCount();                 /* fork: handed back before the wake's own message */
    gFlight = gPark = gSetUp = gModeToo = gUsed = 0;
    gPauseOn = gClockOn = gOweWake = gOweQuiet = 0;     /* fork: a delay ends with the trackpad it was for (USB DDK) */
    gSignalErr = gNoSignalErr = kNotDone;
    gPipe = 0;
    gTries = 0;
    gReinits = gDepth = 0;
    gMotion.started = gMotion.touching = gMotion.have = gMotion.click = gMotion.twoRecently = gMotion.scrolling = 0;
    gMotion.hold = gMotion.dragging = gMotion.again = gMotion.button = 0;
    gBlk.inits++;

    gBlk.magic = kTpMagic;
    gBlk.ifaceNum = num;
    if (NewGestaltValue(kTpSelector, (long)&gBlk) != noErr)
        (void)ReplaceGestaltValue(kTpSelector, (long)&gBlk);
    gScroll.magic = kTpScrollMagic;
    if (NewGestaltValue(kTpScrollSelector, (long)&gScroll) != noErr)
        (void)ReplaceGestaltValue(kTpScrollSelector, (long)&gScroll);

    err = LoadUSB();
    if (err != noErr) { Fail(err); return err; }

    LoadPrefs();
    if (!CursorThere()) MakeCursor();                   /* fork: CursorThere, Bruno's 1.1 trusted gCursor */
    if (gCursor) {
        (void)CursorDeviceUnitsPerInch(gCursor, (Fixed)kTpPointerDpi[gPrefs.pointerSpeed - 1] << 16);
        gBlk.dpi = kTpPointerDpi[gPrefs.pointerSpeed - 1];
    }
    LoadScrolling();
    if (gHook) gHook->speed = kTpScrollRate[gPrefs.scrollSpeed - 1];
    FindDevice(ref);                                    /* fork */
    gIface = gGiven = ref;
    gRemoving = 0;
    gStage = kTpStConfigure;
    Step();
    gInitTick = TickCount();                            /* fork: the log's first line, from NoteDone */
    gSayLoad = 1;
    AskForTask(true);
    return noErr;
}

static OSStatus Finalize(USBDeviceRef device, USBDeviceDescriptorPtr desc)
{
#pragma unused(device, desc)
    gRemoving = 1;
    if (gFlight && gStage == kTpStRead) (void)fpAbortPipe(gPipe);       /* fork: nor must Done; refused if the pipe is gone */
    gIface = gGiven = 0;
    if (gNoteOn) { (void)NMRemove(&gNote); gNoteOn = 0; }       /* fork: it must not run once this code is gone */
    DropCursor();
    return noErr;
}

static OSStatus Notify(USBDriverNotification what, void *pointer, UInt32 refcon)
{
#pragma unused(pointer, refcon)
    if (what == kNotifyDriverBeingRemoved) gRemoving = 1;
    /* fork: Park and Unpark. Bruno's 1.1 began again at the wake only if the reading had stopped by then, and with the pipe as it
     * was. */
    if (what == kNotifySystemSleepDemand) { gBlk.sleeps++; Park(); }
    if (what == kNotifySystemSleepRevoke && gPark) Unpark();
    if (what == kNotifySystemSleepWakeUp) {
        gBlk.wakes++;
        gWakeTick = TickCount();
        Later(false);
        Unpark();
    }
    return noErr;
}

/* fork: Bruno's USBDriverDescription, laid out by hand. The system's USB Expert reads it as Apple's compilers lay it out, with
 * a byte of padding after the five about the interface. The gcc we build with leaves that byte out, and then every field
 * after it but the last comes one byte early (measured: the name at 21, not 22). The same values, in the right places;
 * the version is ours. */
typedef struct {
    OSType signature;
    UInt32 version;
    UInt16 vendor, product, release, deviceProtocol;
    UInt8  config, interfaceNum, interfaceClass, interfaceSubClass, interfaceProtocol, padding;
    UInt8  name[32];
    UInt8  driverClass, driverSubClass, verMajor, verMinor, verStage, verRev;
    UInt32 options;
} TpDescription;
_Static_assert(offsetof(TpDescription, vendor) == 8 && offsetof(TpDescription, config) == 16 &&
               offsetof(TpDescription, name) == 22 && offsetof(TpDescription, driverClass) == 54 &&
               offsetof(TpDescription, options) == 60 && sizeof(TpDescription) == 64, "not Apple's layout");

TpDescription TheUSBDriverDescription = {
    kTheUSBDriverDescriptionSignature,
    kCurrentUSBShimDescVers,
    kVendorApple, kProductTrackpad, 0, 0,
    0, 0, 3, 1, 2, 0,                                   /* HID, boot, mouse */
    { 15, 'T', 'r', 'a', 'c', 'k', 'p', 'a', 'd', ' ', 'D', 'r', 'i', 'v', 'e', 'r' },
    3, 0, TPD_VERS_MAJOR, TPD_VERS_MINOR, TPD_VERS_STAGE, TPD_VERS_REV,
    kUSBDoNotMatchGenericDevice | kUSBProtocolMustMatch | kUSBInterfaceMatchOnly
};

USBClassDriverPluginDispatchTable TheClassDriverPluginDispatchTable = {
    kClassDriverPluginVersion,
    ValidateHW,
    InitDevice,
    InitInterface,
    Finalize,
    Notify
};
