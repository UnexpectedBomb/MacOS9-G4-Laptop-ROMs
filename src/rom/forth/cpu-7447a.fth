\ PowerBook5,4 only: present the 7447A to Mac OS 9 as a 7455.
\ This is the same property the hand-entered nvramrc sets (cpu-version 80010201),
\ moved into the OS 9 ROM's own boot script. Open Firmware runs this script only
\ when it loads the Mac OS ROM file, which is only on the Mac OS 9 boot path, so
\ Mac OS X never sees the spoof. The real PVR is not touched.
\ Model test and property write follow Elliot Nunn's Mac mini boot script
\ (tbxi-patches macmini.py), which does the same for the mini's 7447A, with one
\ change: find-device in place of select-dev. Every word below already occurs in
\ Apple's own boot script in this ROM (find-device, active-package,
\ get-package-property, decode-string, $=, encode-int, property, device-end), and
\ the PowerBook5,4 runs that script to its end, so none of them can be missing
\ from this machine's firmware. select-dev occurs only in ELN's script, proven on
\ the mini's firmware, and it also opens an instance that nothing here needs.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook5,4" $= if
    " /cpus/PowerPC,G4@0" find-device
    h# 80010201 encode-int " cpu-version" property
  then
then
device-end
