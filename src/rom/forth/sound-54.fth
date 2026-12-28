\ PowerBook5,4 only: rewrite the built-in sound node from its OS X-era form
\ (layout-id) into the Mac OS 9-era "snapper" form, so Mac OS 9's own TAS3004
\ driver binds: speakers, headphone jack switching, volume, built-in mic, line in.
\
\ Values and structure: samoflange's "PowerBook54 SOUND-test13 v8" block,
\ macos9lives topic 7880, 2026-09-17 (PB54-ROM-block.txt in the archive there),
\ tested by samoflange on a 1.33 GHz PowerBook5,4. The vocabulary comes from an
\ iBook G4's sound node and the PowerBook's own gpio nodes. samoflange's ROM is
\ this same base with only that block added to the boot script (verified by tbxi
\ dump, 2026-12-07). Two points from those notes are load-bearing:
\  - Two input objects and no NoInput, as in that v8 (779 bytes of
\    sound-objects). That is the list that gave sound on this machine (run 2).
\  - find-device, never dev: dev sets a dictionary prune mark that the next
\    device-end prunes back to, which frees the property data just encoded.
\ Changes from that block: cpu-version is left to cpu-7447a.fth; the sound
\ node is selected under catch, the way Apple's own script selects /rom/macos,
\ so a board without this path skips the block instead of aborting the script;
\ and (r1s2, 2026-12-08) the object list ends with a terminator.
\
\ Why the terminator. Read in Apple Audio Extension 2.4, component nift -20493:
\ it reads sound-objects into a buffer exactly the property's size (NewPtr),
\ then walks the strings until one starts with a zero byte. It is never given
\ the length. Every list that Apple's own code builds ends with an empty
\ string for that reason (SndHWUtilitiesLib: each of its five list builders
\ appends one). Without it the walk reads past the property
\ into leftover memory, and its line reader (code 0x1ace4) copies the first
\ word up to the next space, not the next zero byte, into a 256-byte stack
\ buffer. Leftover bytes with no space among them overwrite the saved return
\ address: the intermittent crash at extension load. r1s, without it: 2 of 3
\ starts on this machine; samoflange saw LR = AAAAAAAA with 807 bytes and ten
\ clean starts with 779. Here 0 encode-int adds four zero bytes; the walk
\ stops at the first. encode-int and encode+ are words this block already
\ uses, so the terminator needs no new Forth.
" /" find-device " model" active-package get-package-property 0= if
  decode-string 2swap 2drop " PowerBook5,4" $= if
    " /pci@f2000000/mac-io@17/i2s@10000/i2s-a@10000/sound" ['] find-device catch if
      2drop
    else
      " layout-id" delete-property
      " snapper"   encode-string " compatible"   property
      " soundchip" encode-string " device_type"  property
      " 353S0303"  encode-string " model"        property
      " 353S0303"  encode-string " equalizer-id" property
      " none"      encode-string " default-monitor" property
      h# 1  encode-int " object-model-version" property
      h# 26 encode-int " device-id" property
      d# 2 encode-int " #-outputs"  property
      d# 2 encode-int " #-inputs"   property
      d# 2 encode-int " #-detects"  property
      d# 2 encode-int " #-features" property
      h# 3   encode-int " hardware-types" property
      h# 0   encode-int " sub-frame" property
      h# 2   encode-int " i2s-serial-format" property
      h# 100 encode-int " mclk-sample-rate-ratio" property
      h# ffffbf44 encode-int " info-id" property
      h# ffffbf4d encode-int " name-id" property
      h# ffffbf4d encode-int " icon-id" property
      d# 2 encode-int
      h# ac440000 encode-int encode+
      h# bb800000 encode-int encode+
      " sample-rates" property
      " feature index 0 model Proj16PowerControl" encode-string
      " feature index 1 model Equalizer" encode-string encode+
      " detect index 0 bit-mask 2 bit-match 0 device 2 registry-name extint-gpio15 model GPIOGenericDetect" encode-string encode+
      " detect index 1 bit-mask 2 bit-match 0 device 2048 registry-name extint-gpio4 model GPIOGenericDetect" encode-string encode+
      " input index 0 icon-id -16521 name-id -20630 port-connection 1 port-type 0x6C696E65 zero-gain 0x00000000 model LineInput" encode-string encode+
      " input index 1 icon-id -16521 name-id -20532 port-connection 4 port-type 0x696D6963 zero-gain 0x00000000 model InternalMic" encode-string encode+
      " output index 0 device-mask 2 device-match 2 icon-id -16563 name-id -20524 port-connection 1 port-type 0x6864706E model OutputEQPort" encode-string encode+
      " output index 1 device-mask 2 device-match 0 icon-id -16563 name-id -20525 port-connection 2 port-type 0x6973706B model OutputEQPort" encode-string encode+
      0 encode-int encode+
      " sound-objects" property
    then
  then
then
device-end
