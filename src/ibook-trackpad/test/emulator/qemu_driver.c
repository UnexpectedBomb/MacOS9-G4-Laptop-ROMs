/* qemu_driver.c -- the trackpad driver, made to run QEMU's USB mouse, so that what happens to its pointer can be seen in
 * the emulator. TEST ONLY, never installed on a Mac.
 *
 * The driver's own source is included whole and unchanged. Different are only:
 *   the numbers it matches     QEMU's mouse is 0627:0001 (the keyboard too, but its interface is a keyboard's)
 *   the length of a report     4 bytes (buttons, dx, dy, wheel) for the trackpad's 81, and of a read: 4 for the 128 (its
 *                              packets are as long as its reports, so a longer read would wait for more)
 *   the step from a report to a movement      QemuFrame for TpMotionFrame (motion.h)
 * QEMU's mouse refuses the trackpad's mode switch; the driver goes on without it, as it does on a real error.
 *
 * run.sh builds it twice: around our fork, and, with TPD_BRUNO, around Bruno Castelló's unchanged 1.1, the control. That
 * description does not compile here as it stands (a \p string in an array), so run.sh writes that one string out in a
 * copy, and this file gives the control a description in Apple's layout. */
#include <MacTypes.h>
#include <USB.h>
#include "tp_shared.h"
#include "motion.h"

#undef kTpReportLen
#define kTpReportLen 4
#define kReadLen     4

static void QemuFrame(TpMotion *m, UInt8 *r, int *dx, int *dy)
{
    m->fingers = 1;
    m->scroll = m->click = m->button = m->twoRecently = 0;
    *dx = (SInt8)r[1];
    *dy = (SInt8)r[2];
    r[3] = r[0] & 1;                    /* the driver takes the button from the last byte */
}
#define TpMotionFrame(m, r, x, y) QemuFrame(m, r, x, y)

#ifdef TPD_BRUNO
#define TheUSBDriverDescription HisDescription
#include DRIVER_FILE
#undef TheUSBDriverDescription
struct {
    OSType signature;
    UInt32 version;
    UInt16 vendor, product, release, deviceProtocol;
    UInt8  config, interfaceNum, interfaceClass, interfaceSubClass, interfaceProtocol, padding;
    UInt8  name[32];
    UInt8  driverClass, driverSubClass, verMajor, verMinor, verStage, verRev;
    UInt32 options;
} TheUSBDriverDescription = {
    kTheUSBDriverDescriptionSignature, kCurrentUSBShimDescVers, 0x0627, 0x0001, 0, 0, 0, 0, 3, 1, 2, 0,
    { 15, 'T', 'r', 'a', 'c', 'k', 'p', 'a', 'd', ' ', 'D', 'r', 'i', 'v', 'e', 'r' }, 3, 0, 1, 1, developStage, 1,
    kUSBDoNotMatchGenericDevice | kUSBProtocolMustMatch | kUSBInterfaceMatchOnly
};
#else
#define kVendorApple     0x0627
#define kProductTrackpad 0x0001
#include DRIVER_FILE
#endif
