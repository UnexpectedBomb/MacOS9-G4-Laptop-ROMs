\ PowerBook6,7 only (iBook G4 14-inch, Mid 2005, A1134): present the 7447A to
\ Mac OS 9 as a 7455, so the NanoKernel takes the 7455 path instead of hanging
\ at the hand-off from Open Firmware ("DO-QUIESCE finished", grey screen).
\ This is cpu-7447a.fth, the block that started OS 9 on the
\ AlBook (PowerBook5,4) with no NVRAM spoof on 2026-12-07 (rung r1), with ONE
\ change: the model it tests. Every word in it already occurs in Apple's own
\ boot script in this ROM. The value 80010201 is the one that can be typed at
\ the Open Firmware prompt. Open Firmware runs this script only when it loads
\ the Mac OS ROM file, which is only on the Mac OS 9 boot path, so Mac OS X
\ never sees the spoof, and the real PVR is not touched.
\ The cpu node path /cpus/PowerPC,G4@0 is the one the AlBook and Elliot Nunn's
\ Mac mini script use; if this firmware named it differently, find-device would
\ abort the script, and the boot would stop with an Open Firmware message.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook6,7" $= if
    " /cpus/PowerPC,G4@0" find-device
    h# 80010201 encode-int " cpu-version" property
  then
then
device-end
