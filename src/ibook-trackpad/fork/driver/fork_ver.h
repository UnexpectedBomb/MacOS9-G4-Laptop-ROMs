/* fork_ver.h -- the fork's version, read by driver.c (the log's first line and the driver description) and by driver.r
 * (Rez: 'vers' 1), so the log and Get Info cannot disagree. Get Info, Extensions Manager and Apple System Profiler show
 * the number alone (scripts/check-vers.py, in build-trackpad.sh); what a build is goes in its log's first line.
 *
 * This is a fork of Bruno's release 1.1: 1.2 (2026-12-27), 1.2.1 and 1.2.2 (2026-12-28) are ours. (Bruno's own 1.2, 1.3
 * and 1.4 are other programs than these.) */
#define TPD_VERSION     "1.2.2"
#define TPD_VERS_MAJOR  0x01
#define TPD_VERS_MINOR  0x22                /* BCD: the minor digit high, the bug-fix digit low (1.2 = 1.2.0) */
#define TPD_VERS_STAGE  final               /* 0x80; a development build: development, 0x20 = "d", and its number below */
#define TPD_VERS_REV    0
