\ PowerBook5,4 only: tell Mac OS 9 that this PowerBook cannot switch its
\ processor speed, so the end of start-up never tries to.
\
\ Read from the ROM's own code, 2026-12-08:
\ phase 1 of the PMU plug-in's secondary init (via-pmu-99, P99SecondaryInit,
\ code 0x139C) calls InitializeMinMaxProcessorSpeeds (0xD3A4). When the
\ power-mgt node's prim-info says "reduced speed" (public features, bit 4),
\ it switches the processor to the other speed and back, only to measure
\ both clocks. The switch (P99HandleVstepSpeedChange, 0x1F74) sends PMU
\ command 0x7D with "WOOF" and a speed byte, then asks the CPU plug-in to
\ take the processor through its sleep and restore (selector 12, sub-ops 11,
\ then 9 or 10). That is the Titanium PowerBook G4's method; Linux does the
\ same there (pmu_set_speed). This PowerBook's 7447A changes speed by DFS
\ instead (dfs-high.fth), and its sleep has never worked under Mac OS 9.
\ P99SetProcessorSpeed (0x369C) goes ahead only when a CPU plug-in is
\ registered, which is why OS 9 starts with the Multiprocessing folder out
\ and froze at the end of start-up with it in (runs 8, 9 and 10).
\
\ The bits, as NativePowerMgrLib and via-pmu-99 read them:
\  - public bit 4, reduced speed: SetProcessorSpeed does nothing without it,
\    and InitializeMinMaxProcessorSpeeds then only reads the clock;
\  - public bit 5, dynamic speed change;
\  - private bits 17 and 24 (VStep) and 25 (dynamic speed switch): they set
\    the Power Manager's byte 0x4E0, which P99SetProcessorSpeed checks before
\    the PMU command, and without them P99PluginInitialize clears bits 4 and
\    5 itself.
\ The PowerBook5,6 (A1106) firmware says public 00017FB5, private 0222D607
\ (an ofwdump at people.freebsd.org/~alfredo/tmp/A1106-alfredo.txt); this
\ machine's own value is not yet read. Clearing those five bits leaves
\ 00017F85 and 0020D607. Elliot Nunn's Mac mini script (macmini.py) writes a
\ whole desktop prim-info for the same plug-in, with none of these bits.
\
\ Only these three bytes change. Byte 0F holds public bits 0-7, byte 10
\ private bits 24-31 and byte 11 private bits 16-23 (prim-info is a list of
\ big-endian words; public is the fourth, private the fifth). The value is
\ copied with encode-bytes, edited, and set back, so the length stays. A
\ value shorter than 20 bytes (h# 14, both words whole) is left alone;
\ "max over =" tests that without a comparison sign, which the bootinfo
\ markup would read as a tag.
\ via-pmu@16000 is the A1106's unit address; the bare name is Apple's own
\ alias string for via-pmu on that machine. Each is tried under catch, as in
\ backlight-54.fth; if neither resolves, the root is selected, which has no
\ prim-info, and nothing changes. Words Apple's own script in this ROM does
\ not use: encode-bytes, c!, max, swap and =. They are core Forth or IEEE
\ 1275 FCode words, which the firmware needs for every PCI card's FCode
\ driver; c@, over, dup, and and + are in Apple's script already.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook5,4" $= if
    " /pci@f2000000/mac-io@17/via-pmu@16000/power-mgt" ['] find-device catch if
      2drop
      " /pci@f2000000/mac-io@17/via-pmu/power-mgt" ['] find-device catch if
        2drop " /" find-device
      then
    then
    " prim-info" active-package get-package-property 0= if
      dup h# 14 max over = if
        encode-bytes
        over h# f + dup c@ h# cf and swap c!
        over h# 10 + dup c@ h# fc and swap c!
        over h# 11 + dup c@ h# fd and swap c!
        " prim-info" property
      else
        2drop
      then
    then
  then
then
device-end
