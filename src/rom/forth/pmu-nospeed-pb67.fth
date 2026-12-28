\ PowerBook6,7 only (iBook G4 14-inch, Mid 2005, A1134): tell Mac OS 9 that
\ this iBook cannot switch its processor speed, so the end of start-up never
\ tries to.
\
\ This is pmu-nospeed-54.fth, the block that let the AlBook
\ (PowerBook5,4, also a 7447A) start Mac OS 9 with a CPU plug-in registered
\ (rung r3s4f, run 11, 2026-12-09; runs 8, 9 and 10 froze at the end of
\ start-up without it), with ONE change: the model it tests. Every other
\ executable line is the AlBook's.
\
\ Why, read from the ROM's own code: phase 1
\ of the PMU plug-in's secondary init (via-pmu-99, P99SecondaryInit) calls
\ InitializeMinMaxProcessorSpeeds. When the power-mgt node's prim-info says
\ "reduced speed" (public features, bit 4), it switches the processor to the
\ other speed and back, only to measure both clocks, by the Titanium
\ PowerBook G4's method: PMU command 0x7D, then the CPU plug-in's sleep and
\ restore (selector 12). A 7447A changes speed by DFS instead
\ (dfs-high-pb67.fth). P99SetProcessorSpeed goes ahead only when a CPU
\ plug-in is registered, so Mac OS 9 starts with the Multiprocessing folder
\ out of Extensions, and the plug-in is what Sleep needs.
\
\ This iBook's power-mgt node is the AlBook's: compatible via-pmu-99, under
\ via-pmu (reg 16000) under mac-io (reg B800, device 17). Its prim-info, 35
\ bytes, as Mac OS 9's Name Registry read it (iBook run 6's Sound Tree,
\ 2026-12-22): 000000FF 00000060 00003E80 00017FB5 0202D607 00000000
\ 00011300 46000220 101400. Public 00017FB5 is the AlBook's; private
\ 0202D607 differs from the AlBook's 0222D607 only in bit 21, which this
\ block does not touch. Of the five bits below, public 4 and 5 and private
\ 17 and 25 are set here, and private 24 is clear. Cleared: public
\ 00017F85, private 0000D607.
\
\ The bits, as NativePowerMgrLib and via-pmu-99 read them:
\  - public bit 4, reduced speed: SetProcessorSpeed does nothing without it,
\    and InitializeMinMaxProcessorSpeeds then only reads the clock;
\  - public bit 5, dynamic speed change;
\  - private bits 17 and 24 (VStep) and 25 (dynamic speed switch): they set
\    the Power Manager's byte 0x4E0, which P99SetProcessorSpeed checks before
\    the PMU command, and without them P99PluginInitialize clears bits 4 and
\    5 itself.
\ Clearing bit 4 also takes away Mac OS 9's own reduced-speed setting; CPU
\ Speed switches this iBook's clock by DFS through the ROM instead (r4).
\
\ Only these three bytes change. Byte 0F holds public bits 0-7, byte 10
\ private bits 24-31 and byte 11 private bits 16-23 (prim-info is a list of
\ big-endian words; public is the fourth, private the fifth). The value is
\ copied with encode-bytes, edited, and set back, so the length stays. A
\ value shorter than 20 bytes (h# 14, both words whole) is left alone;
\ "max over =" tests that without a comparison sign, which the bootinfo
\ markup would read as a tag. Each path is tried under catch; if neither
\ resolves, the root is selected, which has no prim-info, and nothing
\ changes.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook6,7" $= if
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
