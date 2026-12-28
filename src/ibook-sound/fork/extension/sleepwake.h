/* sleepwake.h -- iBook Sound fork: what a sleep and a wake do to the sound. Ours (2026-12-24), under the MIT terms of
 * Bruno Castelló's LICENSE beside it. Included once, by output.c, after Route (it calls it) and before Tick.
 *
 * WHY. Bruno's iBook Sound 1.0 has no sleep code. On the 14-inch (2026-12-24): a pop at the sleep and at the wake, and
 * after a second wake the sound was very loud and distorted, most likely the codec running on its power-on defaults
 * [inferred]. What a sleep does on this iBook to the I2S cell, its DMA, the two mute lines and the codec is not
 * measured. So this does two things: it records each of them at start, at the sleep and at the wake, for the log
 * (soundlog.h decodes every field); and after each wake it puts back what the driver had at start.
 *
 * ORDER, from Linux v6.6, whose sound/aoa drives both 2005 iBooks (layout-ids 80 and 92, codec "tas"):
 *   sleep  tas_suspend turns the codec's analog section off (register 0x40, bit 0); the I2S bus waits for its DMA to
 *          stop. snd-powermac's tumbler_suspend mutes the amplifier and headphone lines first; so do we.
 *   wake   i2sbus_resume sets the cell's format and word sizes again (i2sbus_pcm_prepare: written with the cell's
 *          clock off, then the clock on); then tas_resume runs tas_reset_init: a reset pulse (high 5 ms, low 20 ms,
 *          high 10 ms) and every codec register again.
 *   Here the wake first writes the codec's registers WITHOUT the pulse: that is Bruno's start-up path, the one
 *   proven on this hardware, and Bruno's TECHNICAL.md 6.4 found that a pulse with guessed timing left the codec unable to
 *   take writes until a restart. Only if a write fails, and fails again 10 ms later, does Linux's pulse follow, then
 *   the writes once more. If those fail too, the sound stays muted until the next restart, and the log says so.
 *
 * MUTE. The 14-inch's own firmware (its device tree: platform-do-headphone-mute and -amp-mute both write-gpio 0
 * on assert) and Bruno's ears (TECHNICAL.md "First sound" and "Headphones") agree: a line driven LOW (0x04) is
 * silent. Both lines go low at the sleep demand and again at the wake message. After a wake, Route turns the right
 * one back on only once the codec has taken its writes and the restarted DMA has played 20 ms of silence.
 *
 * THE BUS. The mac-io KeyWest (mac-io + 0x18000) has one device, the codec (the 14-inch's device tree: i2c:i2c-bus:codec,
 * "tas3004", reg 0x6A). The ADT7467 that CPU Temperature Monitor reads is on the other controller, uni-n's (seen in the
 * 14-inch's CPU Speed Log). So no other driver's transfer can interleave with the codec writes made here.
 *
 * LEVELS. SwSleepProc is the Power Manager's sleep-queue procedure: any level. SwTickHead and SwTickTail run in the
 * Time Manager task, at interrupt level. Nothing here calls the File Manager, the Memory Manager, the Name Registry
 * or the text formatter: each event is a binary record in a ring (SwPut); soundlog.h formats and writes the ring at
 * task level, at start and from a Notification Manager response posted 3 s after a wake. irq-audit.py checks this.
 *
 * THE INCLUDER provides: Bruno's register access and codec writes (hardware.h), Route, the driver's globals (gBuffer,
 * gCmdPhys, gNextFill, gPlugged, gBlocks, gWithSound) and seven hooks, so the host test can run this file unchanged:
 *   SW_NOW(hi, lo)   the timebase (UpTime)          SW_SPIN_US(us)   a short busy wait
 *   SW_CAS(o, n, p)  CompareAndSwap                 SW_FLUSH(p, n)   FlushProcessorCache
 *   SW_CLOCK()       the clock, seconds since 1904  SW_POST_LOG()    queue the log's NM response: nonzero if queued
 *   SW_ELAPSED_US(hi, lo)  microseconds since SW_NOW gave hi, lo
 *
 * COST. The codec's writes run at interrupt level, in the timer's tick: 53 bytes at the bus's 100 kHz, about 5 ms
 * [inferred], once per wake. A write the codec does not take waits out Bruno's 400,000 polls of the controller
 * (hardware.h), once per try, three tries at most. Each record says how long its work took (d), so the log measures
 * both on the iBook instead of this estimate.
 */

/* ------------------------------------------------------------------------------------------- the records ---- */
typedef struct {                        /* the sound hardware at one moment */
    UInt32 fcr1, fcr3;                  /* KeyLargo FCR1 and FCR3 */
    UInt32 fmt, sizes, frames;          /* the I2S cell: serial format, word sizes, frame count (if cellRead) */
    UInt32 dmaStat, dmaCmd;             /* the output DMA channel: status, command pointer */
    UInt8  hp, amp, rst, jack;          /* GPIO bytes: headphone line, speaker line, codec reset, headphone detect */
    UInt8  cellRead, pad[3];            /* 1: the cell was on (FCR1), so its three registers were read */
} SwSnap;

enum {                                  /* what a record's a, b, c, d and snapshot hold */
    kEvSleep = 1,   /* a 1 = the codec took the analog-off write, b gI2cFail if not, c DMA stop's status reads, d the
                     * write and the stop's microseconds; s before */
    kEvWake,        /* a 0 = the wake message, 1 = none came (30 s of ticks); s = as the wake left it, before us */
    kEvFound,       /* s = at the first tick after the wake message, just before the restore */
    kEvCell,        /* a = what was put back (kDid*), b = the DMA restart's status reads, d the two's microseconds;
                     * s = after */
    kEvCodec,       /* a = the try (0 first, 1 again, 2 after the reset pulse), b = failAt (9: all 9 taken), c gI2cFail,
                     * d the try's microseconds */
    kEvReset,       /* a = the step (1 high, 2 low, 3 high), b = the reset line's byte read back */
    kEvUnmute,      /* a = gPlugged (1 headphones); s = after Route */
    kEvFlow,        /* a = blocks played in the second after the unmute, b = of them with sound; s = then */
    kEvGiveUp       /* the codec took no writes even after the pulse: muted until the next restart */
};
enum { kDidFcr3 = 1, kDidFcr1 = 2, kDidFormat = 4, kDidNoStart = 0x100 };

typedef struct {
    UInt32 tHi, tLo;                    /* the timebase (UpTime) at the record; it stops while the Mac sleeps */
    UInt32 secs;                        /* the clock, seconds since 1904 */
    UInt16 kind, sleepNo;               /* the kind, and the sleep it belongs to (1 = the first) */
    UInt32 a, b, c;
    UInt32 d;                           /* how long the record's work took, in microseconds (0: not timed) */
    SwSnap s;
    volatile UInt32 ready;              /* 1 once complete: a record can be interrupted while being filled */
} SwRec;

/* ----------------------------------------------------------------------------------------------- state ---- */
static volatile int gSwAsleep = 0;      /* from the sleep demand to the restore: the tick leaves the hardware alone */
static volatile int gSwWoke = 0;        /* set last by the wake message: the next tick puts the sound back */
static UInt32 gSwAsleepTicks = 0;       /* ticks that ran while gSwAsleep (the Mac was awake for them) */
static UInt32 gSwSleeps = 0;            /* sleeps seen */
static UInt32 gSwOtherMsgs = 0, gSwOtherLast = 0;   /* sleep-queue messages not acted on (requests, dozes) */
static SwSnap gSwStart;                 /* the hardware as the firmware left it, read at the start */
static int gSwStartRead = 0;            /* gSwStart has been read */

enum { kCsGood = 0, kCsTry, kCsUnmute, kCsRetry, kCsReset1, kCsReset2, kCsReset3, kCsReset4, kCsDead };
static int gCs = kCsGood;               /* the codec: Route runs only in kCsGood (always, until a wake) */
static int gCsWait = 0;                 /* whole ticks to skip before the codec's next step (a tick is 5 ms); every
                                         * step runs in SwTickTail, so a wait of n is (n + 1) x 5 ms */
static int gSwJustUnmuted = 0;
static UInt32 gSwFlowIn = 0, gSwFlowBlocks = 0, gSwFlowSound = 0;   /* the flow record: ticks to go, counts then */
static UInt32 gSwPostIn = 0;            /* ticks until the log's NM response may be queued (3 s after a wake) */
static volatile UInt32 gSwPosted = 0;   /* the response is queued and has not run */

static const UInt8 kAcrOff[1] = { 0x01 };   /* the codec's 0x40, Bruno's 0x00 with bit 0 (analog power-down) set */

/* ------------------------------------------------------------------------------------------------ the ring ---- */
#define kSwRecs 48
static SwRec gSwRing[kSwRecs];
static UInt32 gSwHead = 0;              /* the next slot to fill, taken with CompareAndSwap (any level) */
static UInt32 gSwTail = 0;              /* the next slot for the log (task level only, soundlog.h) */
static UInt32 gSwDropped = 0;           /* records that met a full ring */

static void SwPutN(UInt16 kind, UInt32 a, UInt32 b, UInt32 c, UInt32 d, const SwSnap *s)
{
    static const SwSnap kNone = { 0 };
    UInt32 h;
    SwRec *r;
    do {
        h = gSwHead;
        if (h - gSwTail >= kSwRecs) { gSwDropped++; return; }
    } while (!SW_CAS(h, h + 1, &gSwHead));
    r = &gSwRing[h % kSwRecs];
    SW_NOW(r->tHi, r->tLo);
    r->secs = SW_CLOCK();
    r->kind = kind;
    r->sleepNo = (UInt16)gSwSleeps;
    r->a = a; r->b = b; r->c = c; r->d = d;
    r->s = s ? *s : kNone;
    Sync();
    r->ready = 1;                       /* last: the log takes only complete records */
}

/* --------------------------------------------------------------------------------------------- the hardware ---- */
static int SwCellOn(UInt32 fcr1) { return (fcr1 & kFcr1I2s0) == kFcr1On; }   /* on, clocked, enabled, not in reset */

/* Every read here is safe whatever state a wake leaves: the FCRs, the DMA channel and the GPIOs always answer; the
 * cell's own registers are read only while FCR1 says the cell is on and clocked, as Linux reads them. */
static void SwSnapNow(SwSnap *s)
{
    s->fcr1 = Read32LE(kFcr1);
    s->fcr3 = Read32LE(kFcr3);
    s->cellRead = (UInt8)SwCellOn(s->fcr1);
    if (s->cellRead) {
        s->fmt = Read32LE(kI2sFormat);
        s->sizes = Read32LE(kI2sSizes);
        s->frames = Read32LE(kI2sFrames);
    } else
        s->fmt = s->sizes = s->frames = 0;
    s->dmaStat = Read32LE(kDmaOut + kDmaStatus);
    s->dmaCmd = Read32LE(kDmaOut + kDmaCmdLo);
    s->hp = Read8(kHpMute);
    s->amp = Read8(kAmpMute);
    s->rst = Read8(kHwReset);
    s->jack = Read8(kHpDetect);
    s->pad[0] = s->pad[1] = s->pad[2] = 0;
}

static void SwMute(void)                /* both lines low: silent (the firmware's own "mute" for each) */
{
    Write8(kHpMute, kGpioOut);
    Write8(kAmpMute, kGpioOut);
}

/* the DMA stopped, as StopHardware and OnShutDown stop it; returns the status reads it waited for ACTIVE to drop */
static long SwDmaStop(void)
{
    long n;
    Write32LE(kDmaOut + kDmaControl, (kRun | kPause | kFlush | kWake) << 16);
    for (n = 0; n < 400000 && (Read32LE(kDmaOut + kDmaStatus) & kActive); n++) {}
    return n;
}

/* The DMA started again at the first command, with the blocks emptied: StartHardware's sequence. The command list is
 * in memory, which a sleep keeps; the channel's registers may not be. Returns the status reads the pause waited. */
static long SwDmaRestart(void)
{
    long n, i;
    UInt32 *p = (UInt32 *)gBuffer;
    Write32LE(kDmaOut + kDmaControl, ((kRun | kPause) << 16) | kPause);
    for (n = 0; n < 400000 && (Read32LE(kDmaOut + kDmaStatus) & kActive); n++) {}
    Write32LE(kDmaOut + kDmaControl, (kRun | kPause | kFlush | kWake) << 16);
    for (i = 0; i < (long)(kBlocks * 4096L / 4); i++) p[i] = 0;    /* no block from before the sleep plays again */
    SW_FLUSH(gBuffer, kBlocks * 4096L);
    gNextFill = 0;
    Write32LE(kDmaOut + kDmaCmdHi, 0);
    Write32LE(kDmaOut + kDmaCmdLo, gCmdPhys);
    Write32LE(kDmaOut + kDmaControl, ((kRun | kWake) << 16) | (kRun | kWake));
    return n;
}

/* The cell as at start: FCR3's audio clocks that were on, then the cell (FCR1) with its clock last, its format and
 * word sizes written with that clock off (Linux's order). A clock or switch is only ever turned ON here, never off:
 * whatever else the wake set is left alone. Returns kDid* bits. */
static UInt32 SwCellBack(void)
{
    UInt32 did = 0, f1, f3, want3;
    if (!gSwStartRead || !gSwStart.cellRead) return kDidNoStart;   /* the cell was not on at start: nothing known */
    f3 = Read32LE(kFcr3);
    want3 = gSwStart.fcr3 & kFcr3Audio;
    if ((f3 & want3) != want3) {
        Write32LE(kFcr3, f3 | want3);
        (void)Read32LE(kFcr3);
        SW_SPIN_US(10);
        did |= kDidFcr3;
    }
    f1 = Read32LE(kFcr1);
    if (!SwCellOn(f1)) {
        Write32LE(kFcr1, (f1 & ~kFcr1I2s0) | (kFcr1On & ~kFcr1Clock));     /* on and out of reset, no clock yet */
        (void)Read32LE(kFcr1);
        SW_SPIN_US(10);
        Write32LE(kI2sFormat, gSwStart.fmt);
        Write32LE(kI2sSizes, gSwStart.sizes);
        Write32LE(kFcr1, Read32LE(kFcr1) | kFcr1Clock);
        (void)Read32LE(kFcr1);
        SW_SPIN_US(10);
        did |= kDidFcr1 | kDidFormat;
    } else if (Read32LE(kI2sFormat) != gSwStart.fmt || Read32LE(kI2sSizes) != gSwStart.sizes) {
        Write32LE(kFcr1, f1 & ~kFcr1Clock);                                 /* the clock off for the write */
        (void)Read32LE(kFcr1);
        SW_SPIN_US(10);
        Write32LE(kI2sFormat, gSwStart.fmt);
        Write32LE(kI2sSizes, gSwStart.sizes);
        Write32LE(kFcr1, f1);
        (void)Read32LE(kFcr1);
        SW_SPIN_US(10);
        did |= kDidFormat;
    }
    return did;
}

/* ------------------------------------------------------------------------------------------------ the codec ---- */
static void SwCodecTry(int attempt)     /* 0 the first try, 1 again, 2 after the reset pulse */
{
    int failAt = 9, failed;
    UInt32 h, l;
    SW_NOW(h, l);
    failed = SetUpCodecEx(1, &failAt);
    SwPutN(kEvCodec, (UInt32)attempt, (UInt32)failAt, failed ? gI2cFail : 0, SW_ELAPSED_US(h, l), 0);
    if (!failed) { gCs = kCsUnmute; gCsWait = 3; return; }   /* 20 ms of the DMA's silence, then Route */
    if (attempt == 0) { gCs = kCsRetry; gCsWait = 1; }       /* once more, 10 ms on, as it was */
    else if (attempt == 1) { gCs = kCsReset1; gCsWait = 0; } /* Linux's reset pulse, then the writes */
    else { gCs = kCsDead; SwPutN(kEvGiveUp, 0, 0, 0, 0, 0); }   /* muted until the next restart */
}

static void SwCodecStep(void)           /* one step per tick while the codec is not kCsGood */
{
    if (gCsWait > 0) { gCsWait--; return; }
    switch (gCs) {
    case kCsTry:                        /* the restore's tick: the first try */
        SwCodecTry(0);
        break;
    case kCsUnmute:                     /* Route, right after this in the same tick, turns the right line on */
        gPlugged = -1;
        gCs = kCsGood;
        gSwJustUnmuted = 1;
        break;
    case kCsRetry:
        SwCodecTry(1);
        break;
    case kCsReset1:                     /* tas_reset_init: released (high) 5 ms */
        Write8(kHwReset, kGpioOut | kGpioHigh);
        SwPutN(kEvReset, 1, Read8(kHwReset), 0, 0, 0);
        gCs = kCsReset2; gCsWait = 0;
        break;
    case kCsReset2:                     /* held (low) 20 ms */
        Write8(kHwReset, kGpioOut);
        SwPutN(kEvReset, 2, Read8(kHwReset), 0, 0, 0);
        gCs = kCsReset3; gCsWait = 3;
        break;
    case kCsReset3:                     /* released (high), 10 ms before the writes */
        Write8(kHwReset, kGpioOut | kGpioHigh);
        SwPutN(kEvReset, 3, Read8(kHwReset), 0, 0, 0);
        gCs = kCsReset4; gCsWait = 1;
        break;
    case kCsReset4:
        SwCodecTry(2);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------------------------ sleep, wake, the tick ---- */
static void SwRestore(void)             /* the first tick after a wake message */
{
    SwSnap s;
    UInt32 did, h, l, us;
    long n;
    SwSnapNow(&s);
    SwPutN(kEvFound, 0, 0, 0, 0, &s);
    SwMute();
    SW_NOW(h, l);
    did = SwCellBack();
    n = SwDmaRestart();
    us = SW_ELAPSED_US(h, l);
    SwSnapNow(&s);
    SwPutN(kEvCell, did, (UInt32)n, 0, us, &s);
    gCs = kCsTry;                       /* the first try in this tick's SwTickTail, as every later step */
    gCsWait = 0;
}

static pascal long SwSleepProc(long message, SleepQRecPtr q)   /* ANY LEVEL; never denies a sleep */
{
    SwSnap s;
    long n;
    int acr;
    UInt32 h, l;
    (void)q;
    switch (message) {
    case kSleepDemand:
    case kSuspendDemand:
        gSwWoke = 0;                    /* (a sleep within a tick of a wake: no restore into it) */
        gSwAsleepTicks = 0;
        gSwAsleep = 1;                  /* from here the tick leaves the hardware alone */
        Sync();
        gSwSleeps++;
        SwSnapNow(&s);                  /* the hardware as the sleep finds it */
        SwMute();                       /* both lines low before anything loses power */
        SW_NOW(h, l);
        acr = CodecWrite(0x40, kAcrOff, 1);   /* the codec's analog section off (Linux tas_suspend) */
        n = SwDmaStop();
        SwPutN(kEvSleep, (UInt32)acr, acr ? 0 : gI2cFail, (UInt32)n, SW_ELAPSED_US(h, l), &s);
        break;
    case kSleepWakeUp:
    case kSuspendWakeUp:
    case kWakeToDoze:                   /* a wake to doze (the hardware is on, the screen dark): the same */
        if (!gSwAsleep) { gSwOtherMsgs++; gSwOtherLast = (UInt32)message; break; }   /* no sleep of ours to undo */
        SwSnapNow(&s);                  /* as the wake left it, before anything of ours */
        SwMute();
        SwPutN(kEvWake, 0, 0, 0, 0, &s);
        Sync();
        gSwWoke = 1;                    /* last: the next tick puts the sound back */
        break;
    default:                            /* requests, revokes, dozes: nothing to do */
        gSwOtherMsgs++;
        gSwOtherLast = (UInt32)message;
        break;
    }
    return 0;
}

/* The tick's first words: 1 = stop here (asleep). The restore runs here, before the tick reads the DMA's position.
 * A tick runs only while the Mac is awake, so 30 s of them after a sleep demand with no wake message means the sleep
 * did not happen or its message never came: the sound is put back all the same (a wake record with a = 1 says so). */
static int SwTickHead(void)
{
    if (gSwAsleep && !gSwWoke && ++gSwAsleepTicks >= 6000) {
        SwSnap s;
        SwSnapNow(&s);
        SwPutN(kEvWake, 1, 0, 0, 0, &s);
        gSwWoke = 1;
    }
    if (gSwWoke) {
        gSwWoke = 0;
        SwRestore();
        gSwAsleep = 0;
        gSwAsleepTicks = 0;
        gSwPostIn = 600;                /* 3 s: an NM response can run inside the wake (memory), so not before */
        return 0;
    }
    return gSwAsleep;
}

/* The tick's last words, in place of Bruno's Route(): the codec's steps, Route once the codec is set up, the flow
 * record a second after an unmute, and the log's NM response when there are records and the wake is 3 s past. */
static void SwTickTail(void)
{
    SwSnap s;
    if (gCs != kCsGood) SwCodecStep();
    if (gCs == kCsGood) Route();
    if (gSwJustUnmuted) {
        gSwJustUnmuted = 0;
        SwSnapNow(&s);
        SwPutN(kEvUnmute, (UInt32)gPlugged, 0, 0, 0, &s);
        gSwFlowIn = 200;
        gSwFlowBlocks = (UInt32)gBlocks;
        gSwFlowSound = (UInt32)gWithSound;
    }
    if (gSwFlowIn && --gSwFlowIn == 0) {
        SwSnapNow(&s);
        SwPutN(kEvFlow, (UInt32)gBlocks - gSwFlowBlocks, (UInt32)gWithSound - gSwFlowSound, 0, 0, &s);
    }
    if (gSwPostIn) gSwPostIn--;
    else if (gSwHead != gSwTail && !gSwPosted) {
        gSwPosted = 1;
        if (!SW_POST_LOG()) { gSwPosted = 0; gSwPostIn = 200; }   /* not queued: again in a second */
    }
}
