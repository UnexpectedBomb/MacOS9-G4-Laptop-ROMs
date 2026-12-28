#include "CodeFragments.r"
#include "Types.r"          /* fork: 'vers' */
#include "Balloons.r"       /* fork: 'hfdr' */
#include "fork_ver.h"       /* fork */

/* fork: the version, the number alone in all three forms (scripts/check-vers.py) */
resource 'vers' (1, purgeable) {
    TPD_VERS_MAJOR, TPD_VERS_MINOR, TPD_VERS_STAGE, TPD_VERS_REV, verUS, TPD_VERSION, TPD_VERSION
};

/* fork: the description, for Extensions Manager's "Show Item Information" (scripts/check-desc.py): 255 characters at most,
 * lines broken with \r */
resource 'hfdr' (-5696, purgeable) {
    HelpMgrVersion, hmDefaultOptions, 0, 0,
    {
        HMStringItem {
            "Trackpad Driver\r\rRuns the trackpad of the iBook G4 (mid 2005): the pointer, tap to click, two-finger "
            "scrolling and Control-click. By Bruno Castell\0x97; this version also keeps the trackpad working after a "
            "sleep."
        }
    }
};

resource 'cfrg' (0) {
    {
        kPowerPCCFragArch, kIsCompleteCFrag, kNoVersionNum, kNoVersionNum,
        kDefaultStackSize, kNoAppSubFolder, kImportLibraryCFrag,
        kDataForkCFragLocator, kZeroOffset, kCFragGoesToEOF,
        "TrackpadDriver"
    }
};
