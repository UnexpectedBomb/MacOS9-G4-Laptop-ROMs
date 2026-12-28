\ PowerBook5,4 only: run the processor at its full clock under Mac OS 9.
\
\ The 7447A starts with HID1's DFS bit set, which halves its clock (745.2 MHz
\ measured under OS 9 by R3xx CPU Probe, 2026-12-08), and OS 9 has no driver
\ that clears it. The firmware's own cpu-node method set-dfs-high does. Its
\ decompiled source was posted to port-macppc (Tim Kelly, 2005-01-19) and
\ freebsd-ppc (Andreas Tobler's, quoted 2008-11-02, from a 1.5 GHz
\ PowerBook5,4; read 2026-12-09): it reads the PVR register with pvr@, returns
\ unless the version is 8003 (the 7447A), writes 5 to GPIO 1 (the core voltage
\ up), waits 1 ms, and clears bit 9 of HID1 (DFS). It takes no arguments,
\ leaves nothing, and uses no instance data. It reads the register, not the
\ cpu-version property, so cpu-7447a.fth's spoof does not stop it.
\
\ Apple's own script in this ROM calls cpu-node methods with $call-method on
\ the mmu ihandle from /chosen (Bootscript lines 121-127; line 144 does it
\ under catch). This block calls set-dfs-high the same way: on /chosen's cpu
\ ihandle, or on mmu if cpu is missing (on the PowerBook5,6 the two are one
\ instance). catch keeps a firmware without the method booting.
\
\ Breadcrumbs on the cpu node, read under OS 9 from R3xx CPU Probe's property
\ list. Only this block writes them:
\   albook-dfs-via    1 = called on /chosen's cpu ihandle, 2 = on its mmu
\                     ihandle, 0 = /chosen had neither, so no call
\   albook-dfs-catch  0 = set-dfs-high returned; anything else is the throw
\                     code from $call-method (absent when there was no call)
\ Every word here already runs on this machine: in Apple's script (value, to,
\ decode-int, $call-method, 3drop) or in the blocks of earlier rungs.
\
\ device-end first: a definition made while a package is active becomes that
\ package's method (IEEE 1275), so the three values would drop out of sight at
\ the block's first find-device. Apple's line 108 and every block before this
\ one end in device-end already; this keeps the block from depending on that.
\ QEMU's OpenBIOS showed it (2026-12-09): run with /chosen left active, every
\ use of the values was an undefined word.
device-end
0 value albook-dfs-ih
0 value albook-dfs-via
0 value albook-dfs-err
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook5,4" $= if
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
