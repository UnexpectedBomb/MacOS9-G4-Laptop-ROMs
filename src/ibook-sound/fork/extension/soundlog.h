/* soundlog.h -- iBook Sound fork: "iBook Sound Log", in the System Folder. Ours (2026-12-24), under the MIT terms of
 * Bruno Castelló's LICENSE beside it. TASK LEVEL ONLY (irq-audit.py checks that nothing below task level reaches it).
 *
 * Written at start (SlStart, from InitOutputDevice: the banner, the hardware as the firmware left it, the codec's
 * writes, the DMA) and by the Notification Manager response that SwTickTail queues 3 s after a wake (SlFlush: the
 * ring's records, every field decoded). Each write opens the file, appends, closes it and flushes the volume, so a
 * later hang cannot take the lines with it. At a start, a log over 256 KB becomes "iBook Sound Log (previous)"; past
 * 1 MB nothing more is written (the project's 10 MB rule). Never written between a sleep demand and 3 s after the
 * wake: the response returns at once then (memory: an NM response can run INSIDE the wake), and is queued again. */

#define kSlRotate   (256L * 1024)
#define kSlCap      (1024L * 1024)
static short gSlVRef = 0;
static long gSlDir = 0;
static int gSlWhere = 0;                /* 1: the System Folder was found */
static int gSlCapped = 0;               /* 1: the log reached kSlCap */
static char gSlBuf[6144];               /* the lines of one write */
static long gSlLen = 0;
static AbsoluteTime gSlT0;              /* the start, for "+12.345 s" */
static UInt32 gSlDroppedSaid = 0, gSlOtherSaid = 0;

/* ------------------------------------------------------------------------------------------------ the file ---- */
static void SlLocate(void)
{
    if (!gSlWhere && FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder, &gSlVRef, &gSlDir) == noErr)
        gSlWhere = 1;
}

static void SlEmit(void)                /* the buffer to the end of the log */
{
    FSSpec sp;
    short ref;
    long eof = 0, len;
    OSErr e;
    if (!gSlLen) return;
    SlLocate();
    if (gSlWhere && !gSlCapped) {
        e = FSMakeFSSpec(gSlVRef, gSlDir, "\piBook Sound Log", &sp);
        if (e == fnfErr) e = FSpCreate(&sp, 'ttxt', 'TEXT', smSystemScript);
        if (e == noErr && FSpOpenDF(&sp, fsRdWrPerm, &ref) == noErr) {
            if (GetEOF(ref, &eof) == noErr && eof + gSlLen <= kSlCap) {
                len = gSlLen;
                if (SetFPos(ref, fsFromLEOF, 0) == noErr) (void)FSWrite(ref, &len, gSlBuf);
            } else
                gSlCapped = 1;
            (void)FSClose(ref);
            (void)FlushVol(0, gSlVRef);
        }
    }
    gSlLen = 0;
}

static void SlF(const char *fmt, ...)   /* one line into the buffer (written first if full) */
{
    char line[700];
    va_list ap;
    int k;
    va_start(ap, fmt);
    k = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (k < 0) return;
    if (k >= (int)sizeof line) k = (int)sizeof line - 1;
    if (gSlLen + k + 1 > (long)sizeof gSlBuf) SlEmit();
    BlockMoveData(line, gSlBuf + gSlLen, k);
    gSlLen += k;
    gSlBuf[gSlLen++] = '\r';
}

static void SlRotate(void)              /* at start: a log over kSlRotate becomes "(previous)" */
{
    FSSpec sp, prev;
    short ref;
    long eof = 0;
    SlLocate();
    if (!gSlWhere || FSMakeFSSpec(gSlVRef, gSlDir, "\piBook Sound Log", &sp) != noErr) return;
    if (FSpOpenDF(&sp, fsRdPerm, &ref) != noErr) return;
    if (GetEOF(ref, &eof) != noErr) eof = 0;
    (void)FSClose(ref);
    if (eof <= kSlRotate) return;
    if (FSMakeFSSpec(gSlVRef, gSlDir, "\piBook Sound Log (previous)", &prev) == noErr) (void)FSpDelete(&prev);
    (void)FSpRename(&sp, "\piBook Sound Log (previous)");
}

/* ------------------------------------------------------------------------------------------ the decoders ---- */
static const char *SlOn(UInt32 v, UInt32 bit) { return (v & bit) ? "on" : "OFF"; }

static void SlFcr(char *o, size_t n, UInt32 f1, UInt32 f3)
{
    snprintf(o, n, "FCR1 0x%08lX (I2S0 cell %s, its clock %s, %s, %s); FCR3 0x%08lX (clocks: 45 MHz %s, "
             "49 MHz %s, I2S0 18 MHz %s)", (unsigned long)f1, SlOn(f1, kFcr1Cell), SlOn(f1, kFcr1Clock),
             (f1 & kFcr1Enable) ? "enabled" : "DISABLED", (f1 & kFcr1Reset) ? "HELD IN RESET" : "not in reset",
             (unsigned long)f3, SlOn(f3, kFcr3Clk45), SlOn(f3, kFcr3Clk49), SlOn(f3, kFcr3I2s18));
}

static unsigned long SlMdiv(unsigned f) { return f == 0x14 ? 1 : f == 0x13 ? 3 : f == 0x12 ? 5 : f == 0x0E ? 14 : (f + 1) * 2UL; }
static unsigned long SlSdiv(unsigned f) { return f == 8 ? 1 : f == 9 ? 3 : (f + 1) * 2UL; }

static void SlCell(char *o, size_t n, const SwSnap *s)
{
    static const char *const kSrc[4] = { "18.432 MHz", "45.1584 MHz", "49.152 MHz", "source 3" };
    static const unsigned long kHz[4] = { 18432000UL, 45158400UL, 49152000UL, 0 };
    UInt32 v = s->fmt, w = s->sizes;
    unsigned src = (unsigned)(v >> 30), ser = (unsigned)((v >> 16) & 7);
    unsigned long md = SlMdiv((unsigned)((v >> 24) & 0x1F)), sd = SlSdiv((unsigned)((v >> 20) & 0xF));
    unsigned long per = ser == 1 ? 64 : ser == 2 ? 32 : 0;
    unsigned wo = (unsigned)(w & 3), wi = (unsigned)((w >> 16) & 3);
    if (!s->cellRead) { snprintf(o, n, "the cell: not read (FCR1 says it is not on)"); return; }
    snprintf(o, n, "the cell: format 0x%08lX (%s / %lu / %lu, %s, %s: %lu Hz); word sizes 0x%08lX (out %u channel(s) "
             "of %s, in %u of %s); frame count %lu", (unsigned long)v, kSrc[src], md, sd,
             (v & 0x00080000UL) ? "clock master" : "CLOCK SLAVE",
             ser == 0 ? "Sony" : ser == 1 ? "I2S 64x" : ser == 2 ? "I2S 32x" : ser == 4 ? "DAV" : ser == 5 ? "SiLabs" : "format ?",
             kHz[src] && per ? kHz[src] / md / sd / per : 0UL, (unsigned long)w, (unsigned)((w >> 8) & 0x1F),
             wo == 0 ? "16 bits" : wo == 3 ? "24 bits" : "?", (unsigned)((w >> 24) & 0x1F),
             wi == 0 ? "16 bits" : wi == 3 ? "24 bits" : "?", (unsigned long)s->frames);
}

static void SlDma(char *o, size_t n, UInt32 st, UInt32 cmd)
{
    char at[64], fl[64];
    UInt32 d = cmd - gCmdPhys;
    fl[0] = 0;
    if (st & kRun) strcat(fl, " RUN");
    if (st & kPause) strcat(fl, " PAUSE");
    if (st & kFlush) strcat(fl, " FLUSH");
    if (st & kWake) strcat(fl, " WAKE");
    if (st & kDead) strcat(fl, " DEAD");
    if (st & kActive) strcat(fl, " ACTIVE");
    if (st & kBt) strcat(fl, " BT");
    if (gCmdPhys && d < (kBlocks + 1) * sizeof(Dbdma) && !(d % sizeof(Dbdma)))
        snprintf(at, sizeof at, "our command %lu of %d", (unsigned long)(d / sizeof(Dbdma)), kBlocks + 1);
    else
        snprintf(at, sizeof at, "0x%08lX, NOT in our program", (unsigned long)cmd);
    snprintf(o, n, "the DMA: status 0x%08lX (%s), at %s", (unsigned long)st, fl[0] ? fl + 1 : "stopped", at);
}

static void SlGpio(char *o, size_t n, UInt8 v, int kind)    /* 0 a mute line, 1 the reset line, 2 the jack */
{
    const char *drive = !(v & kGpioOut) ? "not driven" : (v & kGpioHigh) ? "driven high" : "driven low";
    const char *means = kind == 2 ? ((v & kGpioIn) ? "no headphones" : "headphones in")
                      : !(v & kGpioOut) ? "?"
                      : kind == 1 ? ((v & kGpioHigh) ? "codec running" : "CODEC HELD IN RESET")
                      : (v & kGpioHigh) ? "playing" : "muted";
    snprintf(o, n, "0x%02X (%s, pin %s: %s)", v, drive, (v & kGpioIn) ? "high" : "low", means);
}

static void SlI2c(char *o, size_t n, UInt32 f)
{
    unsigned ph = (unsigned)(f >> 24), st = (unsigned)((f >> 16) & 0xFF), is = (unsigned)((f >> 8) & 0xFF);
    char where[40];
    if (ph == 1) snprintf(where, sizeof where, "the bus stayed busy");
    else if (ph == 2) snprintf(where, sizeof where, "no answer to the address");
    else if (ph == 3) snprintf(where, sizeof where, "data byte %u not taken", (unsigned)(f & 0xFF));
    else snprintf(where, sizeof where, "where unknown");
    snprintf(o, n, "%s; KeyWest status 0x%02X (busy %s, last ack %s, SDA %s, SCL %s), interrupt status 0x%02X "
             "(data %s, address %s, stop %s, start %s)", where, st, (st & 1) ? "yes" : "no", (st & 2) ? "yes" : "no",
             (st & 8) ? "high" : "low", (st & 0x10) ? "high" : "low", is, (is & 1) ? "yes" : "no",
             (is & 2) ? "yes" : "no", (is & 4) ? "yes" : "no", (is & 8) ? "yes" : "no");
}

static void SlSnap(const char *lead, const SwSnap *s)
{
    char a[400], b[160], c[160];
    SlFcr(a, sizeof a, s->fcr1, s->fcr3);
    SlF("%s%s", lead, a);
    SlCell(a, sizeof a, s);
    SlF("%s%s", lead, a);
    SlDma(a, sizeof a, s->dmaStat, s->dmaCmd);
    SlF("%s%s", lead, a);
    SlGpio(b, sizeof b, s->hp, 0);
    SlGpio(c, sizeof c, s->amp, 0);
    SlF("%sheadphone line %s; speaker line %s", lead, b, c);
    SlGpio(b, sizeof b, s->rst, 1);
    SlGpio(c, sizeof c, s->jack, 2);
    SlF("%scodec reset line %s; jack %s", lead, b, c);
}

/* what differs from the start, for the wake's records */
static void SlDiff(const char *lead, const SwSnap *s)
{
    char o[400];
    int k = 0;
    o[0] = 0;
    if (!gSwStartRead) return;
    if ((s->fcr1 & kFcr1I2s0) != (gSwStart.fcr1 & kFcr1I2s0))
        k += snprintf(o + k, sizeof o - k, ", FCR1's I2S0 bits (0x%04lX, at start 0x%04lX)",
                      (unsigned long)(s->fcr1 & kFcr1I2s0), (unsigned long)(gSwStart.fcr1 & kFcr1I2s0));
    if (k < (int)sizeof o && (s->fcr3 & kFcr3Audio) != (gSwStart.fcr3 & kFcr3Audio))
        k += snprintf(o + k, sizeof o - k, ", FCR3's audio clocks (0x%04lX, at start 0x%04lX)",
                      (unsigned long)(s->fcr3 & kFcr3Audio), (unsigned long)(gSwStart.fcr3 & kFcr3Audio));
    if (k < (int)sizeof o && s->cellRead && gSwStart.cellRead && s->fmt != gSwStart.fmt)
        k += snprintf(o + k, sizeof o - k, ", the cell's format");
    if (k < (int)sizeof o && s->cellRead && gSwStart.cellRead && s->sizes != gSwStart.sizes)
        k += snprintf(o + k, sizeof o - k, ", the cell's word sizes");
    if (k < (int)sizeof o && s->rst != gSwStart.rst)
        k += snprintf(o + k, sizeof o - k, ", the codec reset line (0x%02X, at start 0x%02X)", s->rst, gSwStart.rst);
    SlF("%schanged since the start%s", lead, k ? o : ": none of FCR1's I2S0 bits, FCR3's audio clocks, the cell's "
        "format and word sizes, the codec reset line");
}

/* ------------------------------------------------------------------------------------------------ records ---- */
static void SlStamp(char *o, size_t n, UInt32 secs, UInt32 tHi, UInt32 tLo)
{
    DateTimeRec d;
    AbsoluteTime t;
    Nanoseconds ns, ns0;
    unsigned long long ms;
    t.hi = tHi; t.lo = tLo;
    ns = AbsoluteToNanoseconds(t);
    ns0 = AbsoluteToNanoseconds(gSlT0);
    ms = ((((unsigned long long)ns.hi << 32) | ns.lo) - (((unsigned long long)ns0.hi << 32) | ns0.lo)) / 1000000ULL;
    SecondsToDate(secs, &d);
    snprintf(o, n, "%02d:%02d:%02d, awake %lu.%03lu s since the start", d.hour, d.minute, d.second,
             (unsigned long)(ms / 1000), (unsigned long)(ms % 1000));
}

static void SlRec(const SwRec *r)
{
    char t[80], a[400];
    static const char *const kTry[3] = { "first try", "again, 10 ms on", "after the reset pulse" };
    SlStamp(t, sizeof t, r->secs, r->tHi, r->tLo);
    switch (r->kind) {
    case kEvSleep:
        SlF("sleep %u (the sleep demand, %s): the hardware as the sleep found it:", r->sleepNo, t);
        SlSnap("    ", &r->s);
        if (r->a) a[0] = 0; else SlI2c(a, sizeof a, r->b);
        SlF("  then: both lines muted; the codec's analog section off: %s%s; the DMA stopped (%lu status reads); "
            "the write and the stop took %lu us", r->a ? "taken" : "NOT TAKEN: ", a, (unsigned long)r->c,
            (unsigned long)r->d);
        break;
    case kEvWake:
        SlF("wake %u (%s, %s): the hardware as the wake left it, before anything of ours:", r->sleepNo,
            r->a ? "NO WAKE MESSAGE: 30 s of ticks after the sleep demand" : "the wake message", t);
        SlSnap("    ", &r->s);
        SlDiff("    ", &r->s);
        SlF("  then: both lines muted");
        break;
    case kEvFound:
        SlF("wake %u, the first tick after it (%s):", r->sleepNo, t);
        SlSnap("    ", &r->s);
        break;
    case kEvCell:
        if (r->a & kDidNoStart) SlF("wake %u: the cell was not on at start, so nothing of it is put back", r->sleepNo);
        else SlF("wake %u: put back: %s%s%s%s", r->sleepNo, (r->a & kDidFcr3) ? "FCR3's audio clocks; " : "",
                 (r->a & kDidFcr1) ? "the cell's switches (FCR1); " : "", (r->a & kDidFormat) ? "its format and word sizes; " : "",
                 (r->a & (kDidFcr3 | kDidFcr1 | kDidFormat)) ? "the rest was as at start" : "nothing: the cell was as at start");
        SlF("  the DMA restarted at our first command, its blocks emptied (%lu status reads for the pause); the cell "
            "and the DMA took %lu us; now:", (unsigned long)r->b, (unsigned long)r->d);
        SlSnap("    ", &r->s);
        break;
    case kEvCodec:
        if (r->b >= 9) SlF("wake %u: the codec (%s, %s): all 9 writes taken, in %lu us at interrupt level", r->sleepNo,
                           kTry[r->a % 3], t, (unsigned long)r->d);
        else {
            SlI2c(a, sizeof a, r->c);
            SlF("wake %u: the codec (%s, %s): write %lu of 9 (register 0x%02X) NOT TAKEN, %lu before it taken, %lu us "
                "at interrupt level: %s", r->sleepNo, kTry[r->a % 3], t, (unsigned long)r->b + 1, kCodecRegs[r->b],
                (unsigned long)r->b, (unsigned long)r->d, a);
        }
        break;
    case kEvReset:
        SlGpio(a, sizeof a, (UInt8)r->b, 1);
        SlF("wake %u: the reset pulse, step %lu of 3 (%s): the line %s, read back %s", r->sleepNo, (unsigned long)r->a,
            r->a == 2 ? "low for 20 ms" : r->a == 1 ? "high for 5 ms" : "high, 10 ms before the writes",
            r->a == 2 ? "driven low" : "driven high", a);
        break;
    case kEvUnmute:
        SlF("wake %u: sound on (%s), after 20 ms of silence from the DMA:", r->sleepNo, t);
        SlSnap("    ", &r->s);
        break;
    case kEvFlow:
        SlF("wake %u: in the second after the sound came on, %lu blocks played, %lu with sound (a block is 1024 "
            "frames, 23.2 ms: about 43 a second while the DMA runs)", r->sleepNo, (unsigned long)r->a,
            (unsigned long)r->b);
        SlDma(a, sizeof a, r->s.dmaStat, r->s.dmaCmd);
        SlF("    %s", a);
        break;
    case kEvGiveUp:
        SlF("wake %u: the codec took no writes even after the reset pulse: the sound stays muted until the next "
            "restart", r->sleepNo);
        break;
    default:
        SlF("record of unknown kind %u", r->kind);
        break;
    }
}

static int SwTake(SwRec *out)           /* the oldest complete record; 0 if none is ready */
{
    SwRec *r;
    if (gSwTail == gSwHead) return 0;
    r = &gSwRing[gSwTail % kSwRecs];
    if (!r->ready) return 0;            /* taken by a writer that is still filling it: next time */
    *out = *r;
    r->ready = 0;
    Sync();
    gSwTail++;
    return 1;
}

static void SlFlush(void)               /* the ring to the log: the NM response's work */
{
    static SwRec r;
    while (SwTake(&r)) SlRec(&r);
    if (gSwDropped != gSlDroppedSaid) {
        SlF("(%lu record(s) met a full ring and are not above)", (unsigned long)(gSwDropped - gSlDroppedSaid));
        gSlDroppedSaid = gSwDropped;
    }
    if (gSwOtherMsgs != gSlOtherSaid) {
        SlF("(sleep-queue messages not acted on so far: %lu, the last %lu)", (unsigned long)gSwOtherMsgs,
            (unsigned long)gSwOtherLast);
        gSlOtherSaid = gSwOtherMsgs;
    }
    SlEmit();
}

/* The start's lines: from InitOutputDevice, which the Sound Manager calls at task level (Bruno's code allocates and
 * reads the sound preferences around it). Checked all the same: below task level nothing is written. */
static void SlStart(int started, ComponentResult err)
{
    SwSnap s;
    char t[80];
    unsigned long secs = 0;
    if (CurrentExecutionLevel() != kTaskLevel) return;
    SlRotate();
    GetDateTime(&secs);
    SlStamp(t, sizeof t, (UInt32)secs, gSlT0.hi, gSlT0.lo);
    SlF("");
    SlF("iBook Sound %s, built %s %s: Bruno Castell\227's iBook Sound 1.0 with sleep and wake, for both 2005 iBooks",
        IBS_VERSION, __DATE__, __TIME__);                       /* 0227: the o with its accent, in Mac Roman */
    SlF("start (%s): the sound node's layout-id %lu, %s", t, (unsigned long)gLayout,
        gLayout == 80 ? "the 12-inch iBook G4 (Bruno's)" : gLayout == 92 ? "the 14-inch iBook G4" : "not a known model");
    if (gSwStartRead) {
        SlF("  the hardware as the firmware left it:");
        SlSnap("    ", &gSwStart);
    }
    if (gSwStartFails >= 0) SlF("  the codec: %d of 9 writes taken", 9 - gSwStartFails);
    if (started) {
        SwSnapNow(&s);
        SlF("  now, the DMA running and the lines routed:");
        SlSnap("    ", &s);
        SlF("  the sleep queue: %s", gSwSqIn ? "our entry is in; each sleep and wake is written here about 3 s after "
            "the wake" : "NOT IN: a sleep will not be handled");
    } else
        SlF("  NOT STARTED (error %ld): no sound from this driver until the next restart", (long)err);
    SlEmit();
}

static pascal void SlNMResp(NMRecPtr nm)   /* task level, in whatever application is current */
{
    (void)NMRemove(nm);
    gSwPosted = 0;
    if (gSwAsleep || gSwWoke || gSwPostIn) return;   /* inside a sleep or a wake: the tick queues it again later */
    SlFlush();
}
