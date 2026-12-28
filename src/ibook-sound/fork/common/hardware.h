/* The audio hardware of the 12" iBook G4 mid 2005: registers, codec, addresses. Tested with tonetest/.
 * See docs/TECHNICAL.md. Include after the Toolbox headers.
 *
 * Fork (2026-12-24): the 14-inch model (layout-id 92) has the same addresses and pins (read from its device tree, and
 * its sound heard). Added, each marked "fork": the cell's FCR bits and registers, read for the log and put
 * back after a sleep; where a failed codec write stopped (gI2cFail); SetUpCodecEx, which can stop at the first
 * failed write. Bruno's code below is otherwise unchanged. */
/* offsets from the start of mac-io */
#define kFcr1       0x003C
#define kGpio       0x0050
#define kHpDetect   (kGpio + 0x17)
#define kHpMute     (kGpio + 0x1F)
#define kAmpMute    (kGpio + 0x20)
#define kHwReset    (kGpio + 0x25)
#define kDmaOut     0x8000
#define kI2S        0x10000
#define kI2C        0x18000

#define kCodec      0x6A                /* 8 bit write address */

/* DBDMA channel registers */
#define kDmaControl 0x00
#define kDmaStatus  0x04
#define kDmaCmdHi   0x08
#define kDmaCmdLo   0x0C
#define kRun        0x8000UL
#define kPause      0x4000UL
#define kFlush      0x2000UL
#define kWake       0x1000UL
#define kActive     0x0400UL

/* fork: the rest of what the log reads and a wake puts back */
#define kDead       0x0800UL                /* DBDMA status: the channel stopped on an error */
#define kBt         0x0100UL                /* DBDMA status: the last branch was taken */
#define kFcr3       0x0044                  /* KeyLargo FCR3 (Linux keylargo.h) */
#define kFcr1Cell   0x00000400UL            /* FCR1, I2S0: the cell on     (the 14-inch's own platform-do functions, */
#define kFcr1Reset  0x00000800UL            /*             held in reset    read there: cell-enable, sw-reset,          */
#define kFcr1Clock  0x00001000UL            /*             its clock on     clock-enable and enable, each a write-reg32 */
#define kFcr1Enable 0x00002000UL            /*             enabled          on mac-io + 0x3C)                          */
#define kFcr1I2s0   (kFcr1Cell | kFcr1Reset | kFcr1Clock | kFcr1Enable)
#define kFcr1On     (kFcr1Cell | kFcr1Clock | kFcr1Enable)   /* as the firmware leaves it: on, running, not in reset */
#define kFcr3Clk49  0x00000200UL            /* FCR3: the 49.152 MHz clock (Linux keylargo.h KL3_CLK49_ENABLE)  */
#define kFcr3Clk45  0x00000400UL            /*       the 45.1584 MHz clock, the cell's source at 44.1 kHz      */
#define kFcr3I2s18  0x00004000UL            /*       I2S0's 18.432 MHz clock (KL3_I2S0_CLK18_ENABLE)           */
#define kFcr3Audio  (kFcr3Clk49 | kFcr3Clk45 | kFcr3I2s18)
#define kI2sIntCtl  (kI2S + 0x00)           /* the I2S cell's registers (TECHNICAL.md 3.3; Linux i2sbus interface.h) */
#define kI2sFormat  (kI2S + 0x10)
#define kI2sFrames  (kI2S + 0x40)
#define kI2sSizes   (kI2S + 0x60)
#define kGpioOut    0x04                    /* a GPIO byte: output enable, output data, input level */
#define kGpioHigh   0x01
#define kGpioIn     0x02

static volatile UInt8 *gBase = 0;

/* ---- register access: memory mapped, little endian, in order ---- */
static void Sync(void) { __asm__ volatile("eieio"); }
static UInt8 Read8(UInt32 at) { UInt8 v = gBase[at]; Sync(); return v; }
static void Write8(UInt32 at, UInt8 v) { gBase[at] = v; Sync(); }
static UInt32 Read32LE(UInt32 at)
{
    UInt32 v;
    __asm__ volatile("lwbrx %0,0,%1" : "=r"(v) : "r"(gBase + at));
    Sync();
    return v;
}
static void Write32LE(UInt32 at, UInt32 v)
{
    __asm__ volatile("stwbrx %0,0,%1" : : "r"(v), "r"(gBase + at) : "memory");
    Sync();
}
static UInt32 Swap32(UInt32 v) { return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24); }
static UInt16 Swap16(UInt16 v) { return (UInt16)((v >> 8) | (v << 8)); }

/* ---- the codec, over the Keywest I2C controller (registers 0x10 apart) ---- */
enum { kMode = 0x00, kCtl = 0x10, kStat = 0x20, kIsr = 0x30, kIer = 0x40, kAddr = 0x50, kSub = 0x60, kData = 0x70 };

static int WaitIsr(UInt8 bit)
{
    long n;
    for (n = 0; n < 400000; n++)
        if (Read8(kI2C + kIsr) & bit) return 1;
    return 0;
}

static void Stop(void)
{
    Write8(kI2C + kCtl, 0x04);
    (void)WaitIsr(0x04);
    Write8(kI2C + kIsr, 0x0F);
}

/* fork: where the last failed codec write stopped, read before its STOP: phase << 24 (1 the bus stayed busy, 2 the
 * address phase, 3 a data byte), the KeyWest status << 16, its interrupt status << 8, the data byte's index */
static UInt32 gI2cFail = 0;
static UInt32 I2cWhere(UInt32 phase, int i)
{
    return (phase << 24) | ((UInt32)Read8(kI2C + kStat) << 16) | ((UInt32)Read8(kI2C + kIsr) << 8) | (UInt32)(i & 0xFF);
}

static int CodecWrite(UInt8 reg, const UInt8 *data, int count)
{
    long n;
    int i;
    Write8(kI2C + kIsr, 0x0F);
    for (n = 0; n < 400000 && (Read8(kI2C + kStat) & 0x01); n++) {}
    if (n == 400000) { gI2cFail = I2cWhere(1, 0); return 0; }
    Write8(kI2C + kMode, 0x08);             /* address, register, data: all by the controller */
    Write8(kI2C + kIer, 0);
    Write8(kI2C + kIsr, 0x0F);
    Write8(kI2C + kAddr, kCodec);
    Write8(kI2C + kSub, reg);
    Write8(kI2C + kCtl, 0x02);
    if (!WaitIsr(0x02) || !(Read8(kI2C + kStat) & 0x02)) { gI2cFail = I2cWhere(2, 0); Stop(); return 0; }
    Write8(kI2C + kIsr, 0x02);
    for (i = 0; i < count; i++) {
        Write8(kI2C + kData, data[i]);
        if (!WaitIsr(0x01)) { gI2cFail = I2cWhere(3, i); Stop(); return 0; }
        Write8(kI2C + kIsr, 0x01);
    }
    Stop();
    return 1;
}

/* Normal operation, unity volume, only the computer's sound in the mix. Returns how many writes failed.
 * fork: with stopAtFirst it stops at the first write that fails; *failAt gets that write's index (9: none failed). */
static int SetUpCodecEx(int stopAtFirst, int *failAt)
{
    static const UInt8 mcs[1] = { 0x60 }, mcs2[1] = { 0x02 }, acs[1] = { 0x00 }, tone[1] = { 0x72 };
    static const UInt8 drc[6] = { 0x51, 0x02, 0x00, 0xB0, 0x60, 0xA0 };
    static const UInt8 volume[6] = { 0x01, 0x00, 0x00, 0x01, 0x00, 0x00 };
    static const UInt8 mix[9] = { 0x10, 0, 0, 0, 0, 0, 0, 0, 0 };
    static const struct { UInt8 reg; const UInt8 *data; int count; } kWrites[] = {
        { 0x01, mcs, 1 }, { 0x43, mcs2, 1 }, { 0x40, acs, 1 }, { 0x02, drc, 6 }, { 0x04, volume, 6 },
        { 0x05, tone, 1 }, { 0x06, tone, 1 }, { 0x07, mix, 9 }, { 0x08, mix, 9 }};
    int i, failed = 0;
    if (failAt) *failAt = 9;
    for (i = 0; i < 9; i++)
        if (!CodecWrite(kWrites[i].reg, kWrites[i].data, kWrites[i].count)) {
            if (failAt && *failAt == 9) *failAt = i;
            failed++;
            if (stopAtFirst) break;
        }
    return failed;
}
static int SetUpCodec(void) { return SetUpCodecEx(0, 0); }   /* fork: Bruno's start-up call, unchanged */

/* fork: the register each of SetUpCodecEx's writes goes to, for the log */
static const UInt8 kCodecRegs[9] = { 0x01, 0x43, 0x40, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08 };

/* ---- the machine ---- */
static int FindMacIO(void)
{
    RegEntryIter cookie;
    RegEntryID entry;
    Boolean done = false;
    UInt32 address = 0;
    RegPropertyValueSize size = sizeof(address);
    int found = 0;
    if (RegistryEntryIDInit(&entry) != noErr || RegistryEntryIterateCreate(&cookie) != noErr) return 0;
    if (RegistryEntrySearch(&cookie, kRegIterSubTrees, &entry, &done, "name", "mac-io", 7) == noErr && !done &&
        RegistryPropertyGet(&entry, "AAPL,address", &address, &size) == noErr)
        found = address == 0x80000000UL;            /* where it is on the machine this was measured on */
    (void)RegistryEntryIterateDispose(&cookie);
    if (found) gBase = (volatile UInt8 *)address;
    return found;
}

