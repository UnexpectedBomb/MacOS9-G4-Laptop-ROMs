\ PowerBook6,7 only (iBook G4 14-inch, Mid 2005, A1134): run the processor at
\ its full clock under Mac OS 9.
\
\ This is dfs-high.fth, the block that took the AlBook
\ (PowerBook5,4, also a 7447A) from 745.2 to 1494.4 MHz under OS 9 (rung r2s3d,
\ run 12, 2026-12-09), with ONE change: the model it tests. The breadcrumb
\ names stay albook-dfs-*, so every executable line but the model test is the
\ AlBook's (scripts/dfs_block_openbios_test.py checks that before it runs).
\
\ The 7447A starts with HID1's DFS bit set, which halves its clock, and OS 9
\ has no driver that clears it. The firmware's own cpu-node method set-dfs-high
\ does, as decompiled from a PowerBook5,4: it reads the PVR register (pvr@),
\ returns unless the version is 8003 (the 7447A), writes 5 to GPIO 1 (the core
\ voltage up), waits 1 ms, and clears bit 9 of HID1 (DFS). This iBook's
\ core-voltage line is GPIO 1 as well: its device tree's mac-io gpio node
\ cpu-vcore-select has reg 6B, KeyLargo's GPIO 1 (GPIO 0 is mac-io + 6A), the
\ AlBook's offset (iBook run 6's Sound Tree, 2026-12-22).
\
\ Not known before this machine runs it: whether its firmware has the method.
\ NetBSD users ran it on an iBook G4 in 2005 (1.2 GHz, an earlier model). catch
\ keeps a firmware without it booting, and the breadcrumbs say which happened.
\
\ It calls set-dfs-high the way Apple's own script in this ROM calls cpu-node
\ methods: $call-method on /chosen's cpu ihandle, or on mmu if cpu is missing.
\
\ Breadcrumbs on the cpu node, read under OS 9 from R3xx CPU Probe's property
\ list. Only this block writes them:
\   albook-dfs-via    1 = called on /chosen's cpu ihandle, 2 = on its mmu
\                     ihandle, 0 = /chosen had neither, so no call
\   albook-dfs-catch  0 = set-dfs-high returned; anything else is the throw
\                     code from $call-method (absent when there was no call)
\
\ device-end first: a definition made while a package is active becomes that
\ package's method (IEEE 1275), so the three values would drop out of sight at
\ the block's first find-device (found in QEMU's OpenBIOS, 2026-12-09).
device-end
0 value albook-dfs-ih
0 value albook-dfs-via
0 value albook-dfs-err
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook6,7" $= if
    " /chosen" ['] find-device catch if
      2drop
    else
      " cpu" active-package get-package-property 0= if
        decode-int to albook-dfs-ih 2drop 1 to albook-dfs-via
      else
        " mmu" active-package get-package-property 0= if
          decode-int to albook-dfs-ih 2drop 2 to albook-dfs-via
        then
      then
    then
    albook-dfs-via if
      " set-dfs-high" albook-dfs-ih ['] $call-method catch to albook-dfs-err
      albook-dfs-err if 3drop then
    then
    " /cpus/PowerPC,G4@0" ['] find-device catch if
      2drop
    else
      albook-dfs-via encode-int " albook-dfs-via" property
      albook-dfs-via if
        albook-dfs-err encode-int " albook-dfs-catch" property
      then
    then
  then
then
device-end
