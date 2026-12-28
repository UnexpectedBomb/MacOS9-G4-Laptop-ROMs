\ PowerBook6,7 only (iBook G4 14-inch, Mid 2005, A1134): let Mac OS 9's
\ backlight driver reach the ATI display driver, so the brightness keys and
\ Monitors' Brightness slider work.
\
\ This is backlight-54.fth, the block that gave the AlBook
\ (PowerBook5,4) its brightness keys, with TWO changes: the model it tests,
\ and panel-family, which stays as this iBook's firmware sets it.
\
\ Why (read from the binaries):
\ the ROM's BacklightDriver 2.1.1 (".Backlight", on this node) picks its
\ route from backlight-control, compared exactly:
\  - "ati": each level goes to the display driver of a Name Registry entry
\    whose name starts ATY, as Control csCode 0xC0;
\  - "mnca": the same, but only for a name starting NVDA (NVIDIA);
\  - "pmu", or no property: the PMU.
\ This iBook's firmware says "mnca" and its graphics chip is ATI (Mobility
\ Radeon 9550), so OS 9 never finds a display driver and drops every level.
\ Apple's ATY,Snowy driver answers csCode 0xC0 and writes the level into
\ LVDS_GEN_CNTL, as ATY,Jasper does on the AlBook.
\
\ panel-family 8 may stay (the AlBook's 14 had to become 3). It picks one of
\ BacklightDriver's rising tables by the panel's EDID product; this panel's
\ (9C3F) is not among those it names, so it gets the family's default: 0,
\ 66, 71, 76 ... 216, 222, 255 (its data section, 6B0). Mac OS X's own table
\ for this panel runs over the same range: 0, 70 ... 249, 255 (its
\ ApplePanelRawTable).
\
\ Only BacklightDriver reads this property (checked in every ROM parcel, the
\ 68K ROM and the OS 9.2.2 System file), and Mac OS X never runs this
\ script.
\
\ The path is this iBook's own (the same tree: pci@f2000000, mac-io@17,
\ backlight@f300). The bare name is tried next, as on the AlBook. Each try
\ is made under catch, so a tree without the node skips the block instead
\ of aborting the script.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook6,7" $= if
    " /pci@f2000000/mac-io@17/backlight@f300" ['] find-device catch if
      2drop
      " /pci@f2000000/mac-io@17/backlight" ['] find-device catch if
        2drop
      else
        " ati" encode-string " backlight-control" property
      then
    else
      " ati" encode-string " backlight-control" property
    then
  then
then
device-end
