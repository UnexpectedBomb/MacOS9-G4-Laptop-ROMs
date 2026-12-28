/* The component's description. Laid out by hand: ComponentResource, then ComponentResourceExtension and
 * one ComponentPlatformInfo (Components.h). 'sdev' 'iBkS' 'TPsn'. */
data 'thng' (128, "iBook Sound", purgeable) {
    $"73646576" $"69426B53" $"5450736E"     /* type, subtype, manufacturer */
    $"80000000" $"00000000"                 /* wants the register message; mask */
    $"00000000" $"0000"                     /* no 68K code: PowerPC only, see below */
    $"53545220" $"0080"                     /* name: 'STR ' 128 */
    $"00000000" $"0000"                     /* no info string */
    $"49434F4E" $"0080"                     /* icon: 'ICON' 128 (icons.r) */
    $"00020000"                             /* version */
    $"00000008"                             /* componentHasMultiplePlatforms */
    $"0080"                                 /* icon family 128 (icons.r) */
    $"00000001"                             /* one platform: */
    $"80000000" $"50504363" $"0080" $"0002" /* flags, 'PPCc' 128, PowerPC */
};

data 'STR ' (128, purgeable) {
    $"0E" "iBook Speakers"
};

/* fork: the version from fork_ver.h, the number alone in all three forms (scripts/check-vers.py); Bruno's 1.0 said
 * "1.0, sound output for the iBook G4 2005" in its long string */
#include "Types.r"
#include "fork_ver.h"
resource 'vers' (1) {
    IBS_VERS_MAJOR,
    IBS_VERS_MINOR,
    IBS_VERS_STAGE,
    IBS_VERS_REV,
    verUS,
    IBS_VERSION,
    IBS_VERSION
};

data 'PPCc' (128, sysheap, locked) {
    $$read("iBookSound.pef")
};
