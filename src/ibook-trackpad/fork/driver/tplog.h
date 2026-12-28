/* tplog.h -- our fork: "Trackpad Driver Log", in the System Folder: when the driver was loaded, each time OS 9 threw the
 * pointer's record away (see CursorThere, driver.c), what came of each wake, and the errors in reading the trackpad (see
 * Trouble). Ours (2026-12-27), under the MIT terms of Bruno Castelló's LICENSE.
 *
 * SYSTEM TASK TIME ONLY: from the notification's response (NoteDone), which asks LogOK first: a response can run INSIDE
 * a wake, with the disk still asleep, so nothing is written between a sleep demand and 5 s after the wake (iBook Sound's
 * log has the same rule). Each write opens the file, appends, closes it and flushes the volume. A log over 64 KB is
 * begun anew at the driver's next load, and one load writes at most 200 lines, so the file stays below 150 KB. No C
 * library: the lines are built here. */

#define kLgAnew   (64L * 1024)
#define kLgLines  200

static char gLgBuf[3000];               /* every kind of line at once, after a game that let nobody else run */
static long gLgLen;
static UInt32 gLgLines;

static void LgPut(const char *s)
{
    while (*s && gLgLen < (long)sizeof gLgBuf) gLgBuf[gLgLen++] = *s++;
}

static void LgName(const UInt8 *p)                      /* a Pascal string of at most 31 characters */
{
    int i, n = p[0] > 31 ? 31 : p[0];
    for (i = 1; i <= n && gLgLen < (long)sizeof gLgBuf; i++) gLgBuf[gLgLen++] = p[i] < 32 ? '?' : (char)p[i];
}

static void LgNum(long v, int width)                    /* width: at least so many digits, zeros before them */
{
    char t[12];
    int n = 0;
    unsigned long u = v < 0 ? (unsigned long)-v : (unsigned long)v;
    if (v < 0) LgPut("-");
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u && n < 11);
    while (n < width && n < 11) t[n++] = '0';
    while (n && gLgLen < (long)sizeof gLgBuf) gLgBuf[gLgLen++] = t[--n];
}

static void LgClock(void)                               /* the date and time now, and the seconds since start-up */
{
    DateTimeRec d;
    unsigned long secs = 0;
    GetDateTime(&secs);
    SecondsToDate(secs, &d);
    LgNum(d.year, 4); LgPut("-"); LgNum(d.month, 2); LgPut("-"); LgNum(d.day, 2); LgPut(" ");
    LgNum(d.hour, 2); LgPut(":"); LgNum(d.minute, 2); LgPut(":"); LgNum(d.second, 2);
    LgPut(", "); LgNum((long)(TickCount() / 60), 1); LgPut(" s after start-up: ");
}

/* The buffer to the end of the log. first: this load's first write; a log that has grown too long is begun anew. */
static void LgWrite(Boolean first)
{
    short vRef, ref;
    long dir, eof = 0, n = gLgLen;
    FSSpec spec;
    OSErr err;
    gLgLen = 0;
    if (!n || FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder, &vRef, &dir) != noErr) return;
    err = FSMakeFSSpec(vRef, dir, "\pTrackpad Driver Log", &spec);
    if (err == fnfErr) err = FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
    if (err != noErr || FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
    if (first && GetEOF(ref, &eof) == noErr && eof > kLgAnew) (void)SetEOF(ref, 0);
    if (SetFPos(ref, fsFromLEOF, 0) == noErr) (void)FSWrite(ref, &n, gLgBuf);     /* a full disk: this log has no other place */
    (void)FSClose(ref);
    (void)FlushVol(nil, vRef);
}
