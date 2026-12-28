\ PowerBook5,4 only: let Mac OS 9's backlight driver reach the ATI display
\ driver, so the brightness keys and Monitors' Brightness slider work.
\
\ Read from the binaries, 2026-12-08:
\ the ROM's BacklightDriver 2.1.1 (".Backlight", on /backlight) picks its
\ route from this node's backlight-control, compared exactly:
\  - "ati": each level goes to the display driver of a Name Registry entry
\    whose name starts ATY, as Control csCode 0xC0;
\  - "mnca": the same, but only for a name starting NVDA (NVIDIA);
\  - "pmu", or no property: the PMU.
\ This PowerBook's firmware says "mnca", but its graphics chip is ATI, so OS 9
\ never finds a display driver and drops every level (run 4: no response from
\ the keys, under the ROM's cofb driver and under Apple's Jasper alike).
\ Apple's ATY,Jasper driver answers csCode 0xC0 and writes the level into
\ LVDS_GEN_CNTL. Linux's radeonfb already reads "mnca" as the Radeon's own
\ backlight.
\
\ panel-family picks BacklightDriver's 32-entry level table. Families 3 to 9
\ rise (the ATI PWM). Every other family, the firmware's 14 included, falls
\ from 127 to 25, which would drive this panel inverted and at half range.
\ Family 3 runs 0, 63, 69 ... 247, 255: brightest at the top, level 0 off.
\
\ Only BacklightDriver reads these two properties (checked in every ROM
\ parcel, the 68K ROM and the OS 9.2.2 System file), and Mac OS X never runs
\ this script.
\
\ The node's unit address comes from a PowerBook5,2 dump (backlight@f300).
\ This machine's own was not recorded, so the bare name is tried next. Each
\ try is made under catch, the way sound-54.fth selects its node, so a board
\ without the node skips the block instead of aborting the script. Every
\ word here already runs on this machine in cpu-7447a.fth or sound-54.fth.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook5,4" $= if
    " /pci@f2000000/mac-io@17/backlight@f300" ['] find-device catch if
      2drop
      " /pci@f2000000/mac-io@17/backlight" ['] find-device catch if
        2drop
      else
        " ati" encode-string " backlight-control" property
        d# 3 encode-int " panel-family" property
      then
    else
      " ati" encode-string " backlight-control" property
      d# 3 encode-int " panel-family" property
    then
  then
then
device-end
