/* mac.h -- as much of the Mac's headers as driver.c needs, for the host tests. Every header driver.c names is this one
 * (run-test.sh makes the names). The calls are the model in model.h. */
#ifndef HOST_MAC_H
#define HOST_MAC_H
#include <stddef.h>
#define pascal
#define nil NULL
#define true 1
#define false 0
#define _Static_assert(c, m) extern int the_ppc_build_checks_this

typedef unsigned char  UInt8, Boolean, Str31[32], Str255[256];
typedef signed char    SInt8;
typedef unsigned short UInt16;
typedef short          SInt16, OSErr;
typedef unsigned int   UInt32, OSType, CFragConnectionID, USBReference, USBPipeRef, USBInterfaceRef, USBDeviceRef, USBDriverNotification;
typedef int            SInt32, OSStatus, Fixed;
typedef char          *Ptr;
typedef const unsigned char *ConstStr255Param;
typedef unsigned char  CFragSymbolClass;
typedef struct { short v, h; } Point;
typedef struct { short vRefNum; long parID; Str31 name; } FSSpec;
typedef struct { short year, month, day, hour, minute, second, dayOfWeek; } DateTimeRec;
typedef void *UniversalProcPtr;

enum { noErr = 0, paramErr = -50, fnfErr = -43, qErr = -1, memFullErr = -108, eofErr = -39,
       kUSBPending = 1, kUSBPipeStalledError = -6979, kUSBAbortedError = -6982,
       kUSBNotRespondingErr = -6911, kUSBPortDisabled = -6969, kUSBDeviceDisconnected = -6972, kUSBDeviceSuspended = -6974,
       kUSBDeviceBusy = -6977, kUSBUnknownDeviceErr = -6998,
       kUSBIn = 1, kUSBInterrupt = 3, kUSBCurrentPBVersion = 0x0100,
       kUSBAddressRequest = 16, kUSBEndpoint = 2, kUSBRqClearFeature = 1, kUSBFeatureDeviceRemoteWakeup = 1,
       kPowerPCCFragArch = 1, kReferenceCFrag = 1,
       kOnSystemDisk = -32768, kPreferencesFolderType = 1, kSystemFolderType = 2, kDontCreateFolder = 0,
       fsRdPerm = 1, fsRdWrPerm = 3, fsFromLEOF = 2, smSystemScript = -1, nmType = 8, uppNMProcInfo = 0xC0,
       kNotifySystemSleepRequest = 1, kNotifySystemSleepDemand = 2, kNotifySystemSleepWakeUp = 3,
       kNotifySystemSleepRevoke = 4, kNotifyDriverBeingRemoved = 11,
       kTheUSBDriverDescriptionSignature = 1, kCurrentUSBShimDescVers = 1, kClassDriverPluginVersion = 1,
       kUSBDoNotMatchGenericDevice = 1, kUSBProtocolMustMatch = 2, kUSBInterfaceMatchOnly = 4, developStage = 0x20 };

/* ---- USB ---- */
typedef struct USBPB USBPB;
typedef void (*USBCompletion)(USBPB *);
struct USBPB {
    UInt16 pbLength, pbVersion;
    USBCompletion usbCompletion;
    OSStatus usbStatus;
    UInt32 usbReference;
    void *usbBuffer;
    UInt32 usbReqCount, usbActCount, usbFlags;
    union { struct { UInt8 BMRequestType, BRequest; UInt16 WValue, WIndex; } cntl; } usb;
    UInt8 usbClassType, usbSubclass, usbProtocol, usbOther;
};
typedef struct { UInt8 interfaceClass, interfaceSubClass, interfaceProtocol; } USBInterfaceDescriptor, *USBInterfaceDescriptorPtr;
typedef struct { UInt16 vendor; } *USBDeviceDescriptorPtr;
typedef struct {
    UInt32 version;
    OSStatus (*validate)(USBDeviceRef, USBDeviceDescriptorPtr);
    OSStatus (*initDevice)(USBDeviceRef, USBDeviceDescriptorPtr, UInt32);
    OSStatus (*initInterface)(UInt32, USBInterfaceDescriptorPtr, USBDeviceDescriptorPtr, USBInterfaceRef);
    OSStatus (*finalize)(USBDeviceRef, USBDeviceDescriptorPtr);
    OSStatus (*notify)(USBDriverNotification, void *, UInt32);
} USBClassDriverPluginDispatchTable;

/* ---- the Name Registry ---- */
typedef struct { UInt32 contents[4]; } RegEntryID;
typedef char RegPropertyName;
typedef UInt32 RegPropertyValueSize;

/* ---- the Cursor Device Manager ---- */
typedef struct CursorDevice {
    struct CursorDevice *nextCursorDevice;
    long refCon;
    int  no, inList, buttons, moves, downs, ups, acc, dpi;      /* the model's own */
} CursorDevice, *CursorDevicePtr;
OSErr CursorDeviceNewDevice(CursorDevicePtr *);
OSErr CursorDeviceNextDevice(CursorDevicePtr *);
OSErr CursorDeviceDisposeDevice(CursorDevicePtr);
OSErr CursorDeviceMove(CursorDevicePtr, long, long);
OSErr CursorDeviceButtonDown(CursorDevicePtr);
OSErr CursorDeviceButtonUp(CursorDevicePtr);
OSErr CursorDeviceSetAcceleration(CursorDevicePtr, Fixed);
OSErr CursorDeviceSetButtons(CursorDevicePtr, short);
OSErr CursorDeviceUnitsPerInch(CursorDevicePtr, Fixed);

/* ---- the Notification Manager ---- */
typedef struct NMRec *NMRecPtr;
typedef struct { void (*proc)(NMRecPtr); } RoutineDescriptor, *NMUPP;
#define BUILD_ROUTINE_DESCRIPTOR(info, p) { p }
typedef struct NMRec { short qType; int queued; NMUPP nmResp; long nmRefCon; } NMRec;
OSErr NMInstall(NMRecPtr);
OSErr NMRemove(NMRecPtr);

/* ---- the rest ---- */
UInt32 TickCount(void);
OSErr Gestalt(OSType, long *);
OSErr NewGestaltValue(OSType, long);
OSErr ReplaceGestaltValue(OSType, long);
Ptr NewPtrSys(long);
void BlockMove(const void *, void *, long);
long CallUniversalProc(UniversalProcPtr, UInt32, ...);
OSErr GetSharedLibrary(ConstStr255Param, OSType, UInt32, CFragConnectionID *, Ptr *, Str255);
OSErr FindSymbol(CFragConnectionID, ConstStr255Param, Ptr *, CFragSymbolClass *);
OSErr FindFolder(short, OSType, Boolean, short *, long *);
OSErr FSMakeFSSpec(short, long, ConstStr255Param, FSSpec *);
OSErr FSpCreate(const FSSpec *, OSType, OSType, short);
OSErr FSpOpenDF(const FSSpec *, SInt8, short *);
OSErr FSRead(short, long *, void *);
OSErr FSWrite(short, long *, const void *);
OSErr FSClose(short);
OSErr GetEOF(short, long *);
OSErr SetEOF(short, long);
OSErr SetFPos(short, short, long);
OSErr FlushVol(ConstStr255Param, short);
void GetDateTime(unsigned long *);
void SecondsToDate(unsigned long, DateTimeRec *);

extern unsigned char gLow[0x1000];      /* low memory: run-test.sh turns driver.c's addresses into places in it */
#endif
