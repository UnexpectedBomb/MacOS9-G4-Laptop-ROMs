/* fork_ver.h -- the fork's version, read by output.c (the log's banner) and by output.r (Rez: 'vers' 1), so the log
 * and Get Info cannot disagree. Get Info, Extensions Manager and Apple System Profiler show the number alone
 * (scripts/check-vers.py, in build-sound.sh); what a build is goes in its log's first line.
 *
 * Bruno's release is 1.0. This is that 1.0 with sleep and wake, for both 2005 iBooks (layout-ids 80 and 92). It was
 * tested as 1.1d1, whose code it is. (Bruno's own next release, Sound Support 1.1, is another program than this.) */
#define IBS_VERSION     "1.1"
#define IBS_VERS_MAJOR  0x01
#define IBS_VERS_MINOR  0x10                /* BCD: the minor digit high, the bug-fix digit low (1.1 = 1.1.0) */
#define IBS_VERS_STAGE  final               /* 0x80; a development build: development, 0x20 = "d", and its number below */
#define IBS_VERS_REV    0
