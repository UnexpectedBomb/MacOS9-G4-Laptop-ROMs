/* sw_test.c -- the iBook Sound fork's host test: run-test.sh builds it with the Mac's own clang; build-sound.sh runs
 * it first. Ours, 2026-12-24, under the MIT terms of Bruno Castelló's LICENSE (../fork/LICENSE).
 *
 * WHAT RUNS. sleepwake.h unchanged, and the real Route and Tick (output.c), the codec's I2C writes (hardware.h:
 * WaitIsr, Stop, I2cWhere, CodecWrite, SetUpCodecEx) and the log's consumer (soundlog.h: SwTake, SlNMResp), each cut
 * out of its file by run-test.sh, so this tests the code that ships, not a copy of it.
 *
 * AGAINST WHAT. A model of the hardware they touch: KeyLargo's FCR1 and FCR3, the I2S cell, the output DMA channel,
 * the four GPIO lines, the KeyWest I2C controller and the codec on it. Every check is on what the model's hardware
 * ends up doing (which line is driven high and when, what the codec's registers hold, when the reset line moved,
 * whether a register was touched while the Mac slept), never on a return code alone.
 *
 * WHAT THE MODEL ASSUMES, none of it measured on the iBook beforehand (the log is there to measure the first):
 *   - what a sleep resets: each scenario picks (the codec, the cell and its clocks, the DMA channel, the GPIOs);
 *   - the codec ignores its address until 10 ms after its reset is released (Linux's tas_reset_init waits that long);
 *   - the cell's format and word sizes must be written with its clock off (Linux's i2sbus_pcm_prepare);
 *   - reading the cell's registers while FCR1 has it off is an error (Linux never does it).
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t UInt8;
typedef uint16_t UInt16;
typedef uint32_t UInt32;
typedef int16_t SInt16;
typedef void *QElemPtr;
typedef struct { int unused; } TMTask, *TMTaskPtr;
typedef struct { int unused; } SleepQRec, *SleepQRecPtr;
typedef struct { int unused; } NMRec, *NMRecPtr;
#define pascal
enum { kSleepRequest = 1, kSleepDemand = 2, kSleepWakeUp = 3, kSleepRevoke = 4, kDozeDemand = 7, kDozeWakeUp = 8,
       kSuspendDemand = 13, kSuspendWakeUp = 15, kWakeToDoze = 19, kDozeToFullWakeUp = 20 };   /* Power.h's values */

#include "hw_defs.h"                            /* hardware.h's #defines: the addresses and bits */

/* ------------------------------------------------------------------------------------------- the checks ---- */
static int gFails = 0, gChecks = 0;
static const char *gScenario = "";
static void Fail(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void Fail(const char *fmt, ...)
{
    va_list ap;
    printf("  FAIL [%s] ", gScenario);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    gFails++;
}
#define CHECK(c, ...) do { gChecks++; if (!(c)) Fail(__VA_ARGS__); } while (0)

static unsigned long long gUs = 1000000;        /* the timebase, in microseconds */
static UInt32 gClock = 3900000000UL;            /* the clock, seconds since 1904 */

/* ----------------------------------------------------------------------------------------------- the model ---- */
#define GP(at) ((at) - kGpio)
static struct {
    int off;                            /* the Mac sleeps: no register answers */
    int quiet;                          /* from the sleep demand to the wake message: nothing may touch a register */
    UInt32 fcr1, fcr3, fmt, sizes, frames;
    UInt32 dmaStat, dmaCmdHi, dmaCmdLo;
    int dmaPos;                         /* the command the DMA is on (0 to 3) */
    unsigned long long dmaAt;           /* when it began that block */
    long dmaStarts;
    int wantEmptyBlocks;                /* the next DMA start must find the 4 blocks silent */
    UInt8 gpio[0x30];
    int jackIn;                         /* headphones in */
    UInt8 kwStat, kwIsr, kwAddr, kwSub;
    int kwBusy;                         /* the bus held busy */
    int xfer, xferReg, xferLen;         /* a codec transfer under way */
    UInt8 xferData[16];
    long kwPolls, touches;
} M;

static struct {
    int dead, stuck, noData;            /* takes nothing, ever; deaf until a reset pulse; acks, takes no data byte */
    int inReset;                        /* its reset line low */
    unsigned long long lowAt, relAt;    /* when the line went low, when it was last released */
    UInt8 reg[256][16];
    int len[256];
    long writes;                        /* register writes taken */
    unsigned long long lastWrite;
} C;

static struct { unsigned long long at; UInt8 v; } gRst[64];   /* the reset line's writes */
static int gRstN = 0;
static int gSinceSleep = 0;             /* from a sleep demand to the first line driven high after it */
static unsigned long long gOnAt = 0;    /* when a line was last driven high */
static UInt8 gStartReg[256][16];
static int gStartLen[256];
static UInt32 gStartFmt, gStartSizes;
static UInt8 *gBuffer = 0;              /* the driver's (output.c): 4 blocks of 4096 bytes, then the commands */
static UInt32 gCmdPhys = 0x01234000UL;  /* where the commands are, physically */

static int CodecAsAtStart(void);
static void CodecDefaults(void)
{
    memset(C.reg, 0xEE, sizeof C.reg);  /* not what the driver writes */
    memset(C.len, 0, sizeof C.len);
}

static int CellOnModel(void) { return (M.fcr1 & kFcr1I2s0) == kFcr1On; }

static void Touch(UInt32 at, int write)
{
    M.touches++;
    if (M.off) Fail("register 0x%05X %s while the Mac sleeps", at, write ? "written" : "read");
    else if (M.quiet) Fail("register 0x%05X %s between the sleep demand and the wake message", at, write ? "written" : "read");
}

static void Sync(void) {}

static UInt32 Read32LE(UInt32 at)
{
    Touch(at, 0);
    switch (at) {
    case kFcr1: return M.fcr1;
    case kFcr3: return M.fcr3;
    case kI2sFormat: case kI2sSizes: case kI2sFrames:
        if (!CellOnModel()) { Fail("the cell's register 0x%05X read while the cell is off (FCR1 0x%08X)", at, M.fcr1); return 0xFFFFFFFFUL; }
        return at == kI2sFormat ? M.fmt : at == kI2sSizes ? M.sizes : M.frames;
    case kDmaOut + kDmaStatus: return M.dmaStat;
    case kDmaOut + kDmaCmdHi: return M.dmaCmdHi;
    case kDmaOut + kDmaCmdLo: return M.dmaCmdLo;
    }
    Fail("a read of register 0x%05X, which the model does not have", at);
    return 0;
}

static void DmaStarted(void)
{
    UInt32 d = M.dmaCmdLo - gCmdPhys;
    long i;
    M.dmaStarts++;
    if (M.dmaCmdHi != 0 || d >= 5 * 16 || d % 16)
        Fail("the DMA started at 0x%08X:%08X, not in our program", M.dmaCmdHi, M.dmaCmdLo);
    M.dmaPos = (int)(d / 16) % 4;
    M.dmaAt = gUs;
    if (M.wantEmptyBlocks) {
        for (i = 0; i < 4 * 4096L; i++)
            if (gBuffer[i]) { Fail("the DMA started again with sound from before the sleep in block %ld", i / 4096); break; }
        M.wantEmptyBlocks = 0;
    }
}

static void Write32LE(UInt32 at, UInt32 v)
{
    Touch(at, 1);
    switch (at) {
    case kFcr1: M.fcr1 = v; return;
    case kFcr3: M.fcr3 = v; return;
    case kI2sFormat: case kI2sSizes:
        if ((M.fcr1 & (kFcr1Cell | kFcr1Enable | kFcr1Reset)) != (kFcr1Cell | kFcr1Enable))
            Fail("the cell's register 0x%05X written while the cell is off or in reset (FCR1 0x%08X)", at, M.fcr1);
        else if (M.fcr1 & kFcr1Clock)
            Fail("the cell's register 0x%05X written with its clock on (Linux turns the clock off first)", at);
        if (at == kI2sFormat) M.fmt = v; else M.sizes = v;
        return;
    case kDmaOut + kDmaControl: {
        UInt32 mask = v >> 16, was = M.dmaStat;
        M.dmaStat = (M.dmaStat & ~mask) | (v & mask & 0xFFFF);
        M.dmaStat &= ~kFlush;           /* done at once */
        if ((M.dmaStat & kRun) && !(M.dmaStat & (kPause | kDead))) {
            M.dmaStat |= kActive;
            if (!(was & kActive)) DmaStarted();
        } else
            M.dmaStat &= ~kActive;
        return;
    }
    case kDmaOut + kDmaCmdHi: M.dmaCmdHi = v; return;
    case kDmaOut + kDmaCmdLo:
        if (M.dmaStat & kActive) Fail("the DMA's command pointer written while the DMA runs");
        M.dmaCmdLo = v;
        return;
    }
    Fail("a write of register 0x%05X, which the model does not have", at);
}

static int CodecAcks(void) { return !C.dead && !C.stuck && !C.inReset && gUs - C.relAt >= 10000; }

/* Time on the bus: a byte at 100 kHz is 90 us (9 clocks); a poll of the controller 0.25 us (a guess: an uncached
 * read across mac-io). The ISR bits are set at once; the time is added when the byte is sent. */
static void KwControl(UInt8 v)
{
    if (v & 0x02) {                     /* the address phase */
        M.kwIsr |= 0x02;
        gUs += 90;                      /* the address byte */
        if (M.kwAddr == kCodec && CodecAcks()) {
            gUs += 90;                  /* the subaddress */
            M.kwStat |= 0x02;
            M.xfer = 1;
            M.xferReg = M.kwSub;
            M.xferLen = 0;
        } else {
            M.kwStat &= (UInt8)~0x02;
            M.xfer = 0;
        }
    }
    if (v & 0x04) {                     /* the stop */
        M.kwIsr |= 0x04;
        if (M.xfer && M.xferLen) {
            memcpy(C.reg[M.xferReg], M.xferData, (size_t)M.xferLen);
            C.len[M.xferReg] = M.xferLen;
            C.writes++;
            C.lastWrite = gUs;
        }
        M.xfer = 0;
    }
}

static void KwData(UInt8 v)
{
    if (!M.xfer || C.noData) return;    /* no DATA interrupt: the driver's wait runs out */
    if (M.xferLen < 16) M.xferData[M.xferLen++] = v;
    gUs += 90;
    M.kwIsr |= 0x01;
}

static void ResetLineWritten(UInt8 v)
{
    int low = (v & 0x04) && !(v & 0x01);
    if (gRstN < 64) { gRst[gRstN].at = gUs; gRst[gRstN].v = v; gRstN++; }
    if (v != 0x04 && v != 0x05) Fail("the codec's reset line written 0x%02X", v);
    if (low && !C.inReset) { C.inReset = 1; C.lowAt = gUs; }
    else if (!low && C.inReset) {
        C.inReset = 0;
        C.relAt = gUs;
        if (gUs - C.lowAt >= 1000 && !C.dead) { C.stuck = 0; C.noData = 0; CodecDefaults(); }
    }
}

static void LineWritten(UInt32 at, UInt8 v)
{
    const char *which = at == kHpMute ? "headphone" : "speaker";
    if (v != 0x04 && v != 0x05) Fail("the %s line written 0x%02X (the driver writes only 0x04 and 0x05)", which, v);
    if (v == 0x05 && gSinceSleep) {     /* the first line on after a sleep */
        CHECK(CodecAsAtStart(), "the %s line on before the codec holds its start registers again", which);
        CHECK(CellOnModel() && M.fmt == gStartFmt && M.sizes == gStartSizes, "the %s line on before the cell is back", which);
        CHECK(M.dmaStat & kActive, "the %s line on with the DMA stopped", which);
        CHECK(gUs - C.lastWrite >= 20000, "the %s line on %llu us after the codec's last write, not 20 ms", which,
              gUs - C.lastWrite);
        gSinceSleep = 0;
    }
    if (v == 0x05) gOnAt = gUs;
}

static UInt8 Read8(UInt32 at)
{
    Touch(at, 0);
    if (at >= kGpio && at < kGpio + 0x30) {
        UInt8 v = M.gpio[GP(at)];
        if (at == kHpDetect) return (UInt8)(M.jackIn ? 0x00 : 0x02);   /* the pin low: headphones in (Route) */
        return (UInt8)((v & 0x05) | (((v & 0x04) && (v & 0x01)) ? 0x02 : 0x00));
    }
    switch (at) {
    case kI2C + 0x20:                                                       /* status */
        if ((++M.kwPolls & 3) == 0) gUs++;
        return (UInt8)((M.kwBusy ? 0x01 : 0x00) | M.kwStat | 0x18);
    case kI2C + 0x30:                                                       /* interrupts */
        if ((++M.kwPolls & 3) == 0) gUs++;
        return M.kwIsr;
    }
    Fail("a read of byte register 0x%05X, which the model does not have", at);
    return 0;
}

static void Write8(UInt32 at, UInt8 v)
{
    Touch(at, 1);
    if (at >= kGpio && at < kGpio + 0x30) {
        if (at == kHwReset) ResetLineWritten(v);
        else if (at == kHpMute || at == kAmpMute) LineWritten(at, v);
        else Fail("GPIO 0x%05X written", at);
        M.gpio[GP(at)] = v;
        return;
    }
    switch (at) {
    case kI2C + 0x00: case kI2C + 0x40: return;           /* mode, interrupt enable */
    case kI2C + 0x30: M.kwIsr &= (UInt8)~v; return;       /* interrupts: a 1 clears */
    case kI2C + 0x50: M.kwAddr = v; return;
    case kI2C + 0x60: M.kwSub = v; return;
    case kI2C + 0x10: KwControl(v); return;
    case kI2C + 0x70: KwData(v); return;
    }
    Fail("a write of byte register 0x%05X, which the model does not have", at);
}

#include "ext_codec.h"                          /* hardware.h: WaitIsr, Stop, I2cWhere, CodecWrite, SetUpCodecEx */

static int CodecAsAtStart(void)
{
    int i;
    for (i = 0; i < 9; i++) {
        int r = kCodecRegs[i];
        if (C.len[r] != gStartLen[r] || memcmp(C.reg[r], gStartReg[r], (size_t)gStartLen[r])) return 0;
    }
    return 1;
}

/* --------------------------------------------------------------------------- the driver's globals (output.c) ---- */
#define kBlocks 4
typedef struct { UInt16 reqCount, command; UInt32 address, dependent; UInt16 resCount, status; } Dbdma;
static int gNextFill = 0;
static int gPlugged = -1;
static int gSeen = -1, gSeenFor = 0;
static long gBlocks = 0, gWithSound = 0, gSwitches = 0;
static int gMixerSound = 1;                     /* the mixer has sound to give */
static void PrimeTime(QElemPtr t, long ms) { (void)t; (void)ms; }
static void FillBlock(int block)                /* output.c's counts, the model's frames */
{
    if (block == M.dmaPos && (M.dmaStat & kActive)) Fail("block %d filled while the DMA plays it", block);
    memset(gBuffer + block * 4096L, gMixerSound ? 0x11 : 0, 4096);
    gBlocks++;
    if (gMixerSound) gWithSound++;
}
#include "ext_route.h"                          /* output.c: Route */

/* the hooks sleepwake.h asks of its includer */
static int gPostOk = 1, gPosts = 0, gNmQueued = 0;
static unsigned long long gPostAt = 0;
static long gSpins = 0;
static int TestCas(UInt32 o, UInt32 n, UInt32 *p) { if (*p != o) return 0; *p = n; return 1; }
static int TestPost(void)
{
    gPosts++;
    if (!gPostOk) return 0;
    CHECK(!gNmQueued, "the log's response queued while queued");
    gNmQueued = 1;
    gPostAt = gUs;
    return 1;
}
#define SW_NOW(h, l)     do { (h) = (UInt32)(gUs >> 32); (l) = (UInt32)gUs; } while (0)
#define SW_ELAPSED_US(h, l) ((UInt32)(gUs - (((unsigned long long)(h) << 32) | (l))))
#define SW_SPIN_US(us)   do { gUs += (us); gSpins++; } while (0)
#define SW_CAS(o, n, p)  TestCas((o), (n), (p))
#define SW_FLUSH(p, n)   do { (void)(p); (void)(n); } while (0)
#define SW_CLOCK()       (gClock)
#define SW_POST_LOG()    TestPost()
#include "sleepwake.h"

/* soundlog.h's consumer, with the log itself (the File Manager) replaced by a list */
static SwRec gGot[256];
static int gGotN = 0;
static int NMRemove(NMRecPtr nm) { (void)nm; return 0; }
static int SwTake(SwRec *out);
static void SlFlush(void)
{
    SwRec r;
    while (SwTake(&r))
        if (gGotN < 256) gGot[gGotN++] = r;
}
#include "ext_take.h"                           /* soundlog.h: SwTake */
#include "ext_nmresp.h"                         /* soundlog.h: SlNMResp */
#include "ext_tick.h"                           /* output.c: Tick */

/* ------------------------------------------------------------------------------------------- the harness ---- */
static NMRec gNm;
static TMTask gTm;
static void RunNM(void) { if (gNmQueued) { gNmQueued = 0; SlNMResp(&gNm); } }

static void DmaAdvance(void)
{
    if (!(M.dmaStat & kActive)) return;
    while (gUs - M.dmaAt >= 23220) {    /* a block of 1024 frames at 44.1 kHz */
        M.dmaAt += 23220;
        M.dmaPos = (M.dmaPos + 1) % 4;
        M.dmaCmdLo = gCmdPhys + (UInt32)M.dmaPos * 16;
    }
}

static void Ticks(int n, int nm)                /* n ticks of 5 ms; nm: the NM runs a queued response after each */
{
    while (n-- > 0) {
        gUs += 5000;
        if (!M.off) DmaAdvance();
        Tick(&gTm);
        if (nm) RunNM();
    }
}

enum { kLoseCodec = 1, kLoseCodecStuck = 2, kLoseCodecNoData = 4, kLoseCodecDead = 8, kLoseCell = 0x10,
       kLoseFormat = 0x20, kLoseDma = 0x40, kLoseGpio = 0x80, kLoseResetLine = 0x100,
       kLinesComeBackOn = 0x200 };              /* the wake's own code drives both mute lines high (on) */

static void Boot(const char *name, int cellOn)  /* the firmware's state, then StartHardware's order */
{
    gScenario = name;
    memset(&M, 0, sizeof M);
    memset(&C, 0, sizeof C);
    CodecDefaults();
    if (!gBuffer) gBuffer = calloc(5, 4096);
    memset(gBuffer, 0, 5 * 4096);
    gRstN = 0; gSinceSleep = 0; gOnAt = 0; gPostOk = 1; gPosts = 0; gNmQueued = 0; gPostAt = 0; gSpins = 0;
    gGotN = 0; gMixerSound = 1;
    gSwAsleep = gSwWoke = 0; gSwAsleepTicks = gSwSleeps = gSwOtherMsgs = gSwOtherLast = 0;
    memset(&gSwStart, 0, sizeof gSwStart); gSwStartRead = 0;
    gCs = kCsGood; gCsWait = 0; gSwJustUnmuted = 0; gSwFlowIn = gSwFlowBlocks = gSwFlowSound = 0;
    gSwPostIn = 0; gSwPosted = 0; memset(gSwRing, 0, sizeof gSwRing); gSwHead = gSwTail = gSwDropped = 0;
    gI2cFail = 0;
    gUs += 1000000;

    M.fcr1 = cellOn ? 0x01803440UL : 0x01800040UL;      /* Bruno's reading (TECHNICAL.md), or the cell off */
    M.fcr3 = 0x00084600UL;                              /* the audio clocks on, and a bit of something else */
    M.fmt = gStartFmt = 0x41190000UL;                   /* 45.1584 MHz / 4 / 4 / 64 = 44100 Hz */
    M.sizes = gStartSizes = 0x02000200UL;               /* 2 channels of 16 bits each way */
    M.frames = 4321;
    M.gpio[GP(kHpMute)] = 0x04;
    M.gpio[GP(kAmpMute)] = 0x04;
    M.gpio[GP(kHwReset)] = 0x05;                        /* reads 0x07, as the 14-inch's did */
    M.dmaCmdLo = 0x00ABCDE0UL;                          /* the firmware's */

    SwSnapNow(&gSwStart);                               /* output.c StartHardware, the fork's order */
    gSwStartRead = 1;
    CHECK(SetUpCodec() == 0, "the start's codec writes failed");
    memcpy(gStartReg, C.reg, sizeof gStartReg);
    memcpy(gStartLen, C.len, sizeof gStartLen);
    gNextFill = 0;
    Write32LE(kDmaOut + kDmaControl, ((kRun | kPause) << 16) | kPause);
    Write32LE(kDmaOut + kDmaControl, (kRun | kPause | kFlush | kWake) << 16);
    Write32LE(kDmaOut + kDmaCmdHi, 0);
    Write32LE(kDmaOut + kDmaCmdLo, gCmdPhys);
    Write32LE(kDmaOut + kDmaControl, ((kRun | kWake) << 16) | (kRun | kWake));
    gPlugged = gSeen = -1;
    gBlocks = gWithSound = gSwitches = 0;
    Route();
}

static void SleepDemand(long msg)
{
    gSinceSleep = 1;
    (void)SwSleepProc(msg, 0);
    M.quiet = 1;
}

static void PowerCut(int lose)
{
    CHECK(M.gpio[GP(kHpMute)] == 0x04 && M.gpio[GP(kAmpMute)] == 0x04,
          "a line not driven low when the power went (headphones 0x%02X, speakers 0x%02X)", M.gpio[GP(kHpMute)],
          M.gpio[GP(kAmpMute)]);
    CHECK(!(M.dmaStat & kActive), "the DMA running when the power went");
    M.off = 1;
    if (lose & (kLoseCodec | kLoseCodecStuck | kLoseCodecNoData | kLoseCodecDead)) CodecDefaults();
    if (lose & kLoseCodecStuck) C.stuck = 1;
    if (lose & kLoseCodecNoData) C.noData = 1;
    if (lose & kLoseCodecDead) C.dead = 1;
    if (lose & kLoseCell) { M.fcr1 &= ~kFcr1I2s0; M.fcr3 &= ~kFcr3Audio; M.fmt = M.sizes = 0; }
    if (lose & kLoseFormat) { M.fmt = 0x12345678UL; M.sizes = 0; }
    if (lose & kLoseDma) { M.dmaStat = 0; M.dmaCmdHi = 0; M.dmaCmdLo = 0; }
    if (lose & kLoseGpio) { M.gpio[GP(kHpMute)] = M.gpio[GP(kAmpMute)] = 0x00; }
    if (lose & kLinesComeBackOn) { M.gpio[GP(kHpMute)] = M.gpio[GP(kAmpMute)] = 0x05; }
    if (lose & kLoseResetLine) { M.gpio[GP(kHwReset)] = 0x00; C.inReset = 1; C.lowAt = gUs; }   /* pulled low */
    M.xfer = 0;
    M.kwIsr = 0;
    M.kwStat = 0;
}

static void PowerBack(void) { gUs += 60 * 1000000ULL; gClock += 60; M.off = 0; }   /* a minute's sleep */

static void WakeMsg(long msg)
{
    M.quiet = 0;
    (void)SwSleepProc(msg, 0);
}

static unsigned long long SleepWake(int lose, long wakeMsg)   /* the sleep and the wake; returns the restore's time */
{
    SleepDemand(kSleepDemand);
    Ticks(20, 1);                               /* the Power Manager's work after the demand */
    PowerCut(lose);
    PowerBack();
    Ticks(3, 1);                                /* the timer runs before the wake message (it is sent last) */
    M.wantEmptyBlocks = 1;
    WakeMsg(wakeMsg);
    Ticks(1, 1);                                /* the restore */
    return gUs;
}

static int Kinds(int first, const int *want, int n)   /* gGot[first..] has these kinds, and no more */
{
    int i, ok = gGotN - first == n;
    for (i = 0; ok && i < n; i++) ok = gGot[first + i].kind == want[i];
    if (!ok) {
        printf("    the records:");
        for (i = first; i < gGotN; i++) printf(" %u(a%u b%u)", gGot[i].kind, gGot[i].a, gGot[i].b);
        printf("\n    wanted:     ");
        for (i = 0; i < n; i++) printf(" %d", want[i]);
        printf("\n");
    }
    return ok;
}

static int LinesAre(UInt8 hp, UInt8 amp) { return M.gpio[GP(kHpMute)] == hp && M.gpio[GP(kAmpMute)] == amp; }

/* ------------------------------------------------------------------------------------------- the scenarios ---- */
static void TestStart(void)
{
    Boot("start", 1);
    CHECK(gSwStart.cellRead == 1 && gSwStart.fmt == 0x41190000UL && gSwStart.sizes == 0x02000200UL,
          "the start's snapshot did not read the cell (fmt 0x%08X)", gSwStart.fmt);
    CHECK(gSwStart.rst == 0x07 && gSwStart.hp == 0x04 && gSwStart.amp == 0x04 && gSwStart.jack == 0x02,
          "the start's snapshot of the lines: rst 0x%02X hp 0x%02X amp 0x%02X jack 0x%02X", gSwStart.rst, gSwStart.hp,
          gSwStart.amp, gSwStart.jack);
    CHECK(C.writes == 9 && C.reg[0x40][0] == 0x00, "the start's codec writes: %ld taken", C.writes);
    CHECK(LinesAre(0x04, 0x05), "after the start the speakers should be on, the headphones off");
    Ticks(200, 1);
    CHECK(gBlocks >= 40 && gBlocks <= 45 && gWithSound == gBlocks, "a second of sound: %ld blocks, %ld with sound",
          gBlocks, gWithSound);
    CHECK(gSwHead == 0 && gPosts == 0, "records or a log post with no sleep (%u records, %d posts)", gSwHead, gPosts);
    M.jackIn = 1;
    Ticks(20, 1);
    CHECK(LinesAre(0x05, 0x04), "headphones in: their line on, the speakers off");
    CHECK(gSwitches == 1, "one switch of the jack, %ld counted", gSwitches);
}

static void TestSleepKeepsAll(void)
{
    unsigned long long tR;
    static const int want[] = { kEvSleep, kEvWake, kEvFound, kEvCell, kEvCodec, kEvUnmute, kEvFlow };
    long touches, writes;
    Boot("a sleep that keeps everything", 1);
    Ticks(100, 1);
    writes = C.writes;
    SleepDemand(kSleepDemand);
    CHECK(LinesAre(0x04, 0x04), "both lines low after the sleep demand");
    CHECK(C.writes == writes + 1 && C.reg[0x40][0] == 0x01, "the codec's analog section off at the sleep demand");
    CHECK(!(M.dmaStat & kActive), "the DMA stopped at the sleep demand");
    touches = M.touches;
    Ticks(20, 1);
    CHECK(M.touches == touches, "the timer touched the hardware between the demand and the sleep");
    PowerCut(0);
    PowerBack();
    Ticks(3, 1);
    CHECK(M.touches == touches, "the timer touched the hardware before the wake message");
    M.wantEmptyBlocks = 1;
    WakeMsg(kSleepWakeUp);
    CHECK(LinesAre(0x04, 0x04), "both lines low after the wake message");
    Ticks(1, 1);
    tR = gUs;
    CHECK(M.dmaStat & kActive && M.dmaStarts == 2, "the DMA running again at the restore");
    CHECK(M.wantEmptyBlocks == 0, "the DMA's restart was not seen");
    Ticks(3, 1);
    CHECK(LinesAre(0x04, 0x04), "a line on less than 20 ms after the codec's writes");
    Ticks(1, 1);
    CHECK(LinesAre(0x04, 0x05) && gOnAt == tR + 20000, "the speakers on 20 ms after the restore (at +%lld us)",
          (long long)(gOnAt - tR));
    Ticks(250, 1);
    gGotN = 0;
    SlFlush();
    CHECK(Kinds(0, want, 7), "the records of a sleep that keeps everything");
    if (gGotN == 7) {
        CHECK(gGot[0].a == 1 && gGot[0].s.cellRead && gGot[0].s.amp == 0x07, "the sleep record: acr %u", gGot[0].a);
        CHECK(gGot[1].a == 0, "the wake record says no wake message came");
        CHECK(gGot[3].a == 0, "the cell record says something was put back (0x%X)", gGot[3].a);
        CHECK(gGot[4].a == 0 && gGot[4].b == 9, "the codec record: try %u, failAt %u", gGot[4].a, gGot[4].b);
        CHECK(gGot[4].d >= 53 * 90 && gGot[4].d < 53 * 90 + 500, "the codec's 53 bytes took %u us", gGot[4].d);
        CHECK(gGot[0].d >= 3 * 90 && gGot[0].d < 3 * 90 + 100, "the analog-off write took %u us", gGot[0].d);
        CHECK(gGot[5].a == 0, "the unmute record: gPlugged %u", gGot[5].a);
        CHECK(gGot[6].a >= 40 && gGot[6].a <= 45 && gGot[6].b == gGot[6].a, "the flow record: %u blocks, %u with sound",
              gGot[6].a, gGot[6].b);
        CHECK(gGot[0].sleepNo == 1 && gGot[6].sleepNo == 1, "the sleep's number");
    }
}

static void TestSleepLosesAll(void)
{
    unsigned long long tR;
    long spins;
    Boot("a sleep that loses everything", 1);
    Ticks(50, 1);
    spins = gSpins;
    tR = SleepWake(kLoseCodec | kLoseCell | kLoseDma | kLoseGpio, kSleepWakeUp);
    CHECK((M.fcr1 & kFcr1I2s0) == kFcr1On && (M.fcr1 & ~kFcr1I2s0) == (0x01803440UL & ~kFcr1I2s0),
          "FCR1 after the restore: 0x%08X", M.fcr1);
    CHECK(M.fcr3 == 0x00084600UL, "FCR3 after the restore: 0x%08X", M.fcr3);
    CHECK(M.fmt == gStartFmt && M.sizes == gStartSizes, "the cell's format 0x%08X and sizes 0x%08X", M.fmt, M.sizes);
    CHECK(gSpins - spins >= 3, "%ld waits after FCR writes", gSpins - spins);
    CHECK(M.dmaStat & kActive, "the DMA running after the restore");
    Ticks(10, 1);
    CHECK(LinesAre(0x04, 0x05) && gOnAt == tR + 20000, "the speakers on 20 ms after the restore (at +%lld us)",
          (long long)(gOnAt - tR));
    CHECK(CodecAsAtStart(), "the codec's registers as at start");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 4 && gGot[3].kind == kEvCell && gGot[3].a == (kDidFcr3 | kDidFcr1 | kDidFormat),
          "the cell record: 0x%X", gGotN >= 4 ? gGot[3].a : 0);
    CHECK(gGotN >= 2 && !gGot[1].s.cellRead && gGot[1].s.hp == 0x00, "the wake record's snapshot");
}

static void TestFormatLost(void)
{
    Boot("the cell on, its format lost", 1);
    (void)SleepWake(kLoseFormat, kSleepWakeUp);
    CHECK(M.fcr1 == 0x01803440UL && M.fmt == gStartFmt && M.sizes == gStartSizes, "FCR1 0x%08X, format 0x%08X",
          M.fcr1, M.fmt);
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 4 && gGot[3].a == kDidFormat, "the cell record: 0x%X", gGotN >= 4 ? gGot[3].a : 0);
}

static void TestCodecStuck(void)
{
    unsigned long long tR;
    static const int want[] = { kEvSleep, kEvWake, kEvFound, kEvCell, kEvCodec, kEvCodec, kEvReset, kEvReset, kEvReset,
                                kEvCodec, kEvUnmute, kEvFlow };
    Boot("the codec deaf until a reset", 1);
    tR = SleepWake(kLoseCodecStuck | kLoseDma, kSleepWakeUp);
    Ticks(13, 1);
    CHECK(LinesAre(0x04, 0x04), "a line on before the codec took its writes");
    Ticks(1, 1);
    CHECK(LinesAre(0x04, 0x05) && gOnAt >= tR + 70000 && gOnAt < tR + 76000,
          "the speakers on 70 ms after the restore, plus the bus's time (at +%lld us)", (long long)(gOnAt - tR));
    CHECK(gRstN == 3, "%d writes of the reset line, not 3", gRstN);
    if (gRstN == 3) {
        CHECK(gRst[0].v == 0x05 && gRst[1].v == 0x04 && gRst[2].v == 0x05, "the reset line's values");
        CHECK(gRst[0].at >= tR + 15000 && gRst[0].at < tR + 16000,
              "the pulse began at +%lld us, not 15 ms (the retry 10 ms after the first try)", (long long)(gRst[0].at - tR));
        CHECK(gRst[1].at - gRst[0].at == 5000, "released %llu us before the low, not 5 ms", gRst[1].at - gRst[0].at);
        CHECK(gRst[2].at - gRst[1].at == 20000, "low %llu us, not 20 ms", gRst[2].at - gRst[1].at);
    }
    CHECK(CodecAsAtStart(), "the codec's registers as at start");
    Ticks(250, 1);
    gGotN = 0;
    SlFlush();
    CHECK(Kinds(0, want, 12), "the records of a stuck codec");
    if (gGotN == 12) {
        CHECK(gGot[4].a == 0 && gGot[4].b == 0 && (gGot[4].c >> 24) == 2, "the first try: try %u failAt %u where 0x%08X",
              gGot[4].a, gGot[4].b, gGot[4].c);
        CHECK(gGot[5].a == 1 && gGot[5].b == 0, "the second try");
        CHECK(gGot[6].a == 1 && gGot[6].b == 0x07 && gGot[7].a == 2 && gGot[7].b == 0x04 && gGot[8].a == 3 &&
              gGot[8].b == 0x07, "the reset records' readbacks: 0x%02X 0x%02X 0x%02X", gGot[6].b, gGot[7].b, gGot[8].b);
        CHECK(gGot[9].a == 2 && gGot[9].b == 9, "the try after the pulse: try %u failAt %u", gGot[9].a, gGot[9].b);
        CHECK(gRstN == 3 && C.lastWrite - gRst[2].at >= 10000, "the codec written %llu us after the release",
              C.lastWrite - gRst[2].at);
    }
}

static void TestCodecDead(void)
{
    static const int want[] = { kEvSleep, kEvWake, kEvFound, kEvCell, kEvCodec, kEvCodec, kEvReset, kEvReset, kEvReset,
                                kEvCodec, kEvGiveUp };
    Boot("the codec dead, then back at the next wake", 1);
    (void)SleepWake(kLoseCodecDead, kSleepWakeUp);
    Ticks(400, 1);
    CHECK(LinesAre(0x04, 0x04), "a line on with the codec dead");
    CHECK(gCs == kCsDead, "the codec's state %d", gCs);
    M.jackIn = 1;
    Ticks(100, 1);
    CHECK(LinesAre(0x04, 0x04), "the jack turned a line on with the codec dead");
    gGotN = 0;
    SlFlush();
    CHECK(Kinds(0, want, 11), "the records of a dead codec");
    C.dead = 0;                                 /* the next wake finds it working */
    (void)SleepWake(0, kSleepWakeUp);
    Ticks(10, 1);
    CHECK(LinesAre(0x05, 0x04), "the headphones on after the next wake");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN > 0 && gGot[0].sleepNo == 2 && gGot[gGotN - 1].kind == kEvUnmute && gGot[gGotN - 1].a == 1,
          "the second sleep's records");
}

static void TestCodecNoData(void)
{
    long polls;
    Boot("the codec takes no data until a reset", 1);
    polls = M.kwPolls;
    (void)SleepWake(kLoseCodecNoData, kSleepWakeUp);
    CHECK(M.kwPolls - polls >= 400000, "the data wait polled %ld times", M.kwPolls - polls);
    Ticks(20, 1);
    CHECK(LinesAre(0x04, 0x05), "the speakers on after the pulse");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 5 && gGot[4].kind == kEvCodec && (gGot[4].c >> 24) == 3 && (gGot[4].c & 0xFF) == 0,
          "the first try's failure: 0x%08X", gGotN >= 5 ? gGot[4].c : 0);
    CHECK(gGotN >= 5 && gGot[4].d >= 100000, "the failed try's time, %u us, does not show the 400,000 polls",
          gGotN >= 5 ? gGot[4].d : 0);
    printf("    (a write the codec does not take: %ld polls of the controller in two tries, %u us each at 0.25 us a "
           "poll, at interrupt level)\n", M.kwPolls - polls, gGotN >= 5 ? gGot[4].d : 0);
}

static void TestBusBusyAtSleep(void)
{
    Boot("the bus busy at the sleep demand", 1);
    M.kwBusy = 1;
    SleepDemand(kSleepDemand);
    CHECK(LinesAre(0x04, 0x04) && !(M.dmaStat & kActive), "muted and stopped although the codec write failed");
    M.kwBusy = 0;
    Ticks(5, 1);
    PowerCut(0);
    PowerBack();
    WakeMsg(kSleepWakeUp);
    Ticks(10, 1);
    CHECK(LinesAre(0x04, 0x05), "the speakers on after the wake");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 1 && gGot[0].kind == kEvSleep && gGot[0].a == 0 && (gGot[0].b >> 24) == 1,
          "the sleep record: acr %u where 0x%08X", gGotN ? gGot[0].a : 9, gGotN ? gGot[0].b : 0);
}

static void TestNoWakeMessage(void)
{
    long touches;
    Boot("no wake message", 1);
    SleepDemand(kSleepDemand);
    touches = M.touches;
    Ticks(5999, 1);
    CHECK(M.touches == touches && LinesAre(0x04, 0x04), "the hardware touched before the 30 s were up");
    M.quiet = 0;
    Ticks(1, 1);
    CHECK(gSwAsleep == 0 && M.dmaStat & kActive, "no restore after 30 s");
    Ticks(4, 1);
    CHECK(LinesAre(0x04, 0x05), "the speakers on after the 30 s");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 3 && gGot[1].kind == kEvWake && gGot[1].a == 1 && gGot[2].kind == kEvFound, "the records");
}

static void TestOtherMessages(void)
{
    static const long msgs[] = { kSleepRequest, kSleepRevoke, kDozeDemand, kDozeWakeUp, kDozeToFullWakeUp,
                                 kSleepWakeUp, kWakeToDoze, kSuspendWakeUp };
    long touches;
    unsigned i;
    Boot("messages that are not a sleep", 1);
    Ticks(10, 1);
    touches = M.touches;
    for (i = 0; i < sizeof msgs / sizeof msgs[0]; i++) (void)SwSleepProc(msgs[i], 0);
    CHECK(M.touches == touches, "a message that is not a sleep touched the hardware");
    CHECK(gSwOtherMsgs == sizeof msgs / sizeof msgs[0] && gSwOtherLast == kSuspendWakeUp, "%u messages counted",
          gSwOtherMsgs);
    Ticks(10, 1);
    CHECK(LinesAre(0x04, 0x05) && (M.dmaStat & kActive) && gSwHead == 0, "the sound as it was");
}

static void TestWakeKinds(void)
{
    Boot("a wake to doze", 1);
    (void)SleepWake(kLoseDma, kWakeToDoze);
    Ticks(10, 1);
    CHECK(LinesAre(0x04, 0x05), "the speakers on after a wake to doze");
    Boot("a suspend", 1);
    SleepDemand(kSuspendDemand);
    CHECK(LinesAre(0x04, 0x04) && C.reg[0x40][0] == 0x01, "muted and powered down at a suspend");
    PowerCut(kLoseCodec | kLoseDma);
    PowerBack();
    WakeMsg(kSuspendWakeUp);
    Ticks(10, 1);
    CHECK(LinesAre(0x04, 0x05) && CodecAsAtStart(), "the speakers on after a suspend");
}

static void TestLinesComeBackOn(void)
{
    Boot("the lines come back on from the sleep", 1);
    SleepDemand(kSleepDemand);
    PowerCut(kLoseCodec | kLoseDma | kLinesComeBackOn);
    PowerBack();
    WakeMsg(kSleepWakeUp);
    CHECK(LinesAre(0x04, 0x04), "the wake message left a line on (headphones 0x%02X, speakers 0x%02X)",
          M.gpio[GP(kHpMute)], M.gpio[GP(kAmpMute)]);
    Ticks(5, 1);
    CHECK(LinesAre(0x04, 0x05) && CodecAsAtStart(), "the speakers on after the restore");
}

static void TestHeadphonesAtWake(void)
{
    Boot("headphones in at the wake", 1);
    SleepDemand(kSleepDemand);
    PowerCut(kLoseCodec);
    M.jackIn = 1;
    PowerBack();
    WakeMsg(kSleepWakeUp);
    Ticks(5, 1);
    CHECK(LinesAre(0x05, 0x04), "the headphones on, the speakers off");
    CHECK(gSwitches == 0, "an unmute counted as a switch of the jack");
}

static void TestLogResponse(void)
{
    unsigned long long tR;
    Boot("the log's response", 1);
    tR = SleepWake(0, kSleepWakeUp);
    Ticks(599, 1);
    CHECK(gPosts == 0, "the log's response queued %lld us after the restore", (long long)(gPostAt - tR));
    gGotN = 0;
    Ticks(1, 1);
    CHECK(gPosts == 1 && gPostAt == tR + 3000000ULL, "the response queued at +%lld us, not 3 s",
          (long long)(gPostAt - tR));
    CHECK(gGotN == 7 && gSwPosted == 0, "the response took %d records", gGotN);
    Ticks(400, 1);
    CHECK(gPosts == 1, "a response queued with nothing to write");

    Boot("the log's response refused once", 1);
    tR = SleepWake(0, kSleepWakeUp);
    gPostOk = 0;
    Ticks(600, 1);
    CHECK(gPosts == 1 && gSwPosted == 0, "the refused response");
    gPostOk = 1;
    Ticks(200, 1);
    CHECK(gPosts == 1, "queued again before a second");
    Ticks(1, 1);
    CHECK(gPosts == 2 && gGotN == 7, "queued again after a second: %d posts, %d records", gPosts, gGotN);

    Boot("the log's response inside a wake", 1);
    tR = SleepWake(0, kSleepWakeUp);
    Ticks(600, 0);                              /* queued; the NM does not run it (a busy game, say) */
    CHECK(gNmQueued == 1 && gSwPosted == 1, "the response queued");
    SleepDemand(kSleepDemand);
    Ticks(5, 0);
    PowerCut(0);
    PowerBack();
    WakeMsg(kSleepWakeUp);
    gGotN = 0;
    RunNM();                                    /* it runs inside the wake, before any tick */
    CHECK(gGotN == 0 && gSwPosted == 0, "the response wrote inside a wake (%d records)", gGotN);
    Ticks(1, 1);
    tR = gUs;
    Ticks(599, 1);
    CHECK(gGotN == 0, "the response ran within 3 s of the wake");
    Ticks(1, 1);
    CHECK(gGotN == 14 && gGot[0].sleepNo == 1 && gGot[13].sleepNo == 2 && gGot[7].kind == kEvSleep,
          "the two sleeps' records in order: %d", gGotN);
}

static void TestRingFull(void)
{
    UInt32 i;
    Boot("the ring full", 1);
    for (i = 0; i < kSwRecs + 2; i++) SwPutN(kEvFlow, i, 0, 0, 0, 0);
    CHECK(gSwDropped == 2, "%u records dropped, not 2", gSwDropped);
    gGotN = 0;
    SlFlush();
    CHECK(gGotN == kSwRecs, "%d records taken", gGotN);
    for (i = 0; i < (UInt32)gGotN; i++)
        if (gGot[i].a != i) { Fail("record %u out of order (%u)", i, gGot[i].a); break; }
    SwPutN(kEvFlow, 99, 0, 0, 0, 0);
    gGotN = 0;
    SlFlush();
    CHECK(gGotN == 1 && gGot[0].a == 99, "the ring after a wrap");
}

static void TestCellOffAtStart(void)
{
    UInt32 f1;
    Boot("the cell off at start", 0);
    CHECK(!gSwStart.cellRead, "the cell read while off at start");
    f1 = M.fcr1;
    (void)SleepWake(kLoseDma, kSleepWakeUp);
    CHECK(M.fcr1 == f1, "FCR1 written although nothing was known of the cell");
    gGotN = 0;
    SlFlush();
    CHECK(gGotN >= 4 && gGot[3].a == kDidNoStart, "the cell record: 0x%X", gGotN >= 4 ? gGot[3].a : 0);
}

static void TestSleepMidPulse(void)
{
    Boot("a sleep in the middle of the reset pulse", 1);
    (void)SleepWake(kLoseCodecStuck, kSleepWakeUp);
    Ticks(5, 1);                                /* the line low (step 2 at +20 ms, high again at +40 ms) */
    CHECK(C.inReset == 1, "the reset line not low at +25 ms");
    SleepDemand(kSleepDemand);
    PowerCut(0);
    PowerBack();
    WakeMsg(kSleepWakeUp);
    Ticks(1, 1);
    Ticks(30, 1);
    CHECK(LinesAre(0x04, 0x05) && CodecAsAtStart(), "the sound back after a sleep in the pulse");
}

static void TestResetLineLost(void)
{
    Boot("the reset line lost (pulled low)", 1);
    (void)SleepWake(kLoseCodec | kLoseResetLine | kLoseGpio, kSleepWakeUp);
    Ticks(30, 1);
    CHECK(LinesAre(0x04, 0x05) && CodecAsAtStart() && M.gpio[GP(kHwReset)] == 0x05, "the sound back");
}

int main(void)
{
    TestStart();
    TestSleepKeepsAll();
    TestSleepLosesAll();
    TestFormatLost();
    TestCodecStuck();
    TestCodecDead();
    TestCodecNoData();
    TestBusBusyAtSleep();
    TestNoWakeMessage();
    TestOtherMessages();
    TestWakeKinds();
    TestLinesComeBackOn();
    TestHeadphonesAtWake();
    TestLogResponse();
    TestRingFull();
    TestCellOffAtStart();
    TestSleepMidPulse();
    TestResetLineLost();
    printf("%s: %d checks, %d failed\n", gFails ? "HOST TEST FAILED" : "host test passed", gChecks, gFails);
    return gFails ? 1 : 0;
}
