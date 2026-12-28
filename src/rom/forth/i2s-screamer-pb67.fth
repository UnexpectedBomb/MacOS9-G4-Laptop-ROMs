\ PowerBook6,7 only (iBook G4 14-inch, Mid 2005, A1134): change the sound
\ cell i2s-a's "compatible" from i2sbus to screamer, so that Mac OS 9 does not
\ load Apple's I2SAudioPlugin for it.
\
\ Why. On this model that plugin hangs the start-up: "progress bar barely
\ moving, one extension icon shown, then a bomb". That is brunocastello's
\ MacOS9-Audio, docs/TECHNICAL.md section 6.2, measured on Bruno's PowerBook6,7:
\ native i2sbus hangs the boot; naming TumblerPlugin as the codec plugin still
\ hangs it; compatible = screamer on i2s-a boots, with no sound output device.
\ It is the iBook's run 1 symptom, Apple Enet's icon then the bomb.
\
\ The change is the MacOS9Lives Open Firmware patch, with the same path and
\ the same value. Here it runs from the boot script instead of nvramrc: Open
\ Firmware runs this script only when it loads the Mac OS ROM file, so Mac OS X
\ never sees the change and its own sound is untouched.
\
\ Extensions Off does not avoid the plugin. Mac OS 9.2.2's System file carries
\ its own copy of the sound stack: nift -20493 (the plugin manager, the same
\ component whose Apple Audio Extension copy the header of sound-54.fth
\ reads), nlib -20920 SndIOLib (it names i2sbus, sndio-frag-name and
\ I2SAudioPlugin) and nlib -20919 I2SAudioPlugin, 23042 bytes. Read on
\ 2026-12-22 in the System file of a Mac OS 9 test disk. That nift runs at start-up
\ from the System file itself is inferred from its type, not measured; it
\ matches run 1's Extensions Off start, which bombed the same way.
\
\ With screamer, OS 9 binds its old AWACS driver instead, which looks for a
\ davbus node that this machine does not have and publishes nothing (the
\ same section 6.2). So: no Apple sound output. The iBook Sound extension
\ supplies one; it goes by the sound node's layout-id, and this block leaves
\ the sound node alone.
\
\ find-device, never dev (sound-54.fth says why). The node is
\ selected under catch, as Apple's own script selects /rom/macos, so a board
\ without this path skips the block instead of aborting the script. On a
\ failed find-device, catch leaves the two string cells under the throw code;
\ if consumes the code and 2drop the cells (measured in OpenBIOS: no such
\ device is -22).
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook6,7" $= if
    " /pci@f2000000/mac-io/i2s/i2s-a" ['] find-device catch if
      2drop
    else
      " screamer" encode-string " compatible" property
    then
  then
then
device-end
