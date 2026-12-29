# Other aluminum PowerBooks, and the iBook G4 of 2004

I made the ROM file for AlBooks, `MacOSROM_AlBook_1.0.bin`, on my [PowerBook5,4](PowerBook5-4.md), and it has run on no other model. Five of its
changes are for that model only. The other three should help every AlBook that has the same parts: gigabit Ethernet, CardBus (the PC Card slot),
and the speed switch for CPU Speed. This page says what I expect the file to do on each of the others.

> **I haven't gotten any reports of this file on these models yet.** What the page says is concluded from the parts that these PowerBooks have, as startup logs and
> their owners describe them, and from what works on my PowerBook5,4 and my iBook. Only the PC Card slot's repair has been tested on another
> model, the PowerBook5,1. If you try the file, please [tell me](../../issues) how it went, also if it did nothing.

[Front page](README.md) | [What to expect](#what-to-expect) | [The iBook G4 of 2004](#the-ibook-g4-of-2004) | [How to try it](#how-to-try-it) |
[Good to know](#good-to-know) | [What you could find out in a few minutes](#what-you-could-find-out-in-a-few-minutes) |
[Where this comes from](#where-this-comes-from)

## What to expect

| PowerBook | What the file should do for it, as it is | What a later version could add (not in this file) |
|---|---|---|
| **PowerBook5,5**<br>17-inch, 1.5 GHz (2004) | Gigabit Ethernet, CardBus, full speed with [CPU Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed) | Start without typing, full speed from the start, the brightness keys, and start with a CPU plugin installed, a first step toward sleep |
| **PowerBook5,6**<br>15-inch, 1.5 and 1.67 GHz (early 2005) | Gigabit Ethernet, CardBus, full speed with CPU Speed | Start without typing, full speed from the start, the brightness keys, and start with a CPU plugin installed, a first step toward sleep |
| **PowerBook5,7**<br>17-inch, 1.67 GHz (early 2005) | Gigabit Ethernet, CardBus, full speed with CPU Speed | Start without typing, full speed from the start, the brightness keys, and start with a CPU plugin installed, a first step toward sleep |
| **PowerBook5,2** and **5,3**<br>15- and 17-inch, 1.0 to 1.33 GHz (late 2003) | Gigabit Ethernet, CardBus | Start without typing, the brightness keys |
| **PowerBook6,4** and **6,8**<br>12-inch, 1.33 and 1.5 GHz (2004 and 2005) | Full speed with CPU Speed | Start without typing, full speed from the start |
| **PowerBook5,1**<br>17-inch, 1.0 GHz (early 2003) | CardBus, and perhaps gigabit Ethernet | Perhaps a cure for its speakers, which only play with a plug in the headphone jack |
| **PowerBook6,1** and **6,2**<br>12-inch, 867 MHz and 1.0 GHz (2003) | Nothing. **Keep the ROM file made for your model,** see the [front page](README.md#which-laptop-do-you-have) | Nothing |
| **PowerBook5,8** and **5,9**<br>15- and 17-inch, 1.67 GHz (late 2005) | Nothing: I haven't found any reports of Mac OS 9 starting on them | Nothing yet |

**The PowerBook5,5 is the closest relative of the 5,4,** and should gain the most. One thing is open there: CPU Speed needs the pin that sets the
processor's voltage, and I have not seen yet where a 5,5 has it. If it is not where the others have it, CPU Speed switches nothing. The other
models differ more:

- **PowerBook5,6: the sound.** Its owners type a line with the word `screamer`, which hides the sound chip from Mac OS 9 ([topic
  4781](https://forums.macos9lives.com/index.php?topic=4781.0)). The one who found it could not start without it, and wrote first that there
  is no sound with it, and later that there was. I haven't found any report of a 5,6 starting without that line: the owner in that topic who got
  sound by leaving it out has a [PowerBook5,2](https://forums.macos9lives.com/index.php?topic=7607.0). There may be another way: it is the
  same chip as in the iBook, wired in the same way, so [iBook Sound](iBook-PowerBook6-7.md) could probably be taught to play on it.
- **PowerBook5,7: the sound.** The one owner I know of who runs Mac OS 9 on it could not start without that line, and so has no sound. The
  5,7 has another sound chip, for which I know no Mac OS 9 driver.
- **PowerBook5,6, 5,7 and 6,8: the trackpad.** It is on USB, as in the iBook, and Mac OS 9 moves the pointer very slowly with it.
- **PowerBook5,2 and 5,3: the speed.** Their processor, a 7447, also starts at a lower speed (a 1.25 GHz one at 768 MHz, as a startup log
  shows), but it is switched in another way than the 7447A, so CPU Speed cannot do it. *NV34 CPU* from Martin Stedron's
  [macos9-nv34-driver](https://github.com/matrasoriginal/macos9-nv34-driver) switches the same processor in the 12-inch PowerBook6,2. Whether it
  works in a 5,2 or 5,3 I do not know.
- **PowerBook5,3: two owners already have ROM files with working brightness keys,** in the topics [4841](https://forums.macos9lives.com/index.php?topic=4841.0) and
  [6878](https://forums.macos9lives.com/index.php?topic=6878.0). Mine would take that away again.
- **PowerBook6,8: the sound.** It has none under Mac OS 9 so far. It may be another case for iBook Sound.
- **PowerBook5,1: the slot's repair is tested on this model.** vectrex and LarsG5 of macos9lives ran it on theirs, in a ROM file that had nothing
  else new in it. This file takes its place, and has the same repair, byte for byte. (If it makes trouble, please tell me. The earlier one is
  still in [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus).) The 5,1's processor is a real 7455, which Mac OS 9 knows and runs
  at full speed. So there is nothing to type in Open Firmware, and CPU Speed is not needed.

**What gigabit Ethernet means here:** with the community's ROM file, owners of a 5,1 and a 5,2 report that Ethernet works at 10 or 100 Mbit/s, but
that nothing arrives on a gigabit network. Nothing arrived there on my PowerBook5,4 either, and this file cured it.

## The iBook G4 of 2004

This is the PowerBook6,5, with a 12- or 14-inch screen and 1.07 (sold as 1 GHz), 1.2 or 1.33 GHz. It has the same processor as the iBook of mid 2005. A startup
log shows that it, too, [starts at half speed](https://dmesgd.nycbug.org/index.cgi?do=view&id=4306), and Mac OS 9
[leaves it there](https://forums.macos9lives.com/index.php?topic=4841.0), as darthnVader found.

The ROM file for the iBook of mid 2005, `MacOSROM_iBook2005_1.0.bin`, should help it with one thing: together with
[CPU Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed) it should run at full speed. The rest should stay as it is with the community's
file, which mine is based on. To try it, follow the steps below with the iBook's file instead of the AlBook's.

iBook Sound and Trackpad Driver are not for this iBook. The first only accepts the two iBooks of mid 2005, and the second is for a trackpad
on USB, which this one does not have.

## How to try it

These steps are for a laptop that already starts Mac OS 9.2.2. If yours does not, start it from the disc for unsupported G4s from
[macos9lives.com](https://macos9lives.com/downloads-macos9) and install Mac OS 9 from there. **Back up first:** Mac OS 9 only starts from a disk that has its own
drivers on it, and putting them on erases the whole disk, Mac OS X too. Keep the partition for Mac OS 9 under 190 GB: with a larger one,
vectrex's PowerBook5,1 did not start.

1. **Make sure that you can start the laptop with Mac OS X,** from another disk or partition. If it has no Mac OS X, another Mac will do: connect
   the two with a FireWire cable, and start the laptop with the T key held down. Its disk appears on the other Mac's desktop, and you can exchange
   the file there.
2. In Mac OS 9, expand `MacOSROM_AlBook_1.0.bin` with StuffIt Expander (on the iBook, `MacOSROM_iBook2005_1.0.bin`), and put the new
   **Mac OS ROM** into a folder at the top of the Mac OS 9 disk.
3. Start Mac OS X: hold Option at the startup sound, and choose its disk. If you made your Open Firmware lines permanent, they may keep it from starting: then type `setenv use-nvramrc? false` and
   `reset-all` in Open Firmware first.
4. Move the old **Mac OS ROM** out of the System Folder into another folder, and the new one in. No second ROM file may be in the System Folder,
   not even under another name. **Keep the old one:** if Mac OS 9 does not start, put it back the same way.
5. **Change nothing else,** and start Mac OS 9 as you did before. It still needs the Open Firmware lines that you use today, if your model needs any. (If you turned them off
   in step 3, `setenv use-nvramrc? true` and `reset-all` turn them on again.) If the Multiprocessing folder is out of Extensions, leave it out.
   **Do not install the CPU plugin or Sleep Assistant:** they are for the PowerBook5,4 and the iBook of mid 2005 only. With the plugin, Mac OS 9
   would most likely freeze at startup.
6. On a PowerBook with a 7447A (5,5, 5,6, 5,7, 6,4 and 6,8) and on the iBook, install [CPU Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed).
   It runs the processor at full speed by itself. Read [Heat](#good-to-know) first.

I found nothing in the two files that should make a start worse than with the community's file they are based on. Every change but one asks for
the model first, or only acts on the part that it is for. The one: the AlBook's also tells Mac OS 9 that the Mac can take PC Cards, even where
there is no slot, as in the 12-inch models. I have no reports on that yet.

## Good to know

- **Memory:** use 1.5 GB at most. With more, two bugs in Mac OS 9 itself can make it write into memory that is in use.
- **Heat:** CPU Speed runs the processor at full speed from its first start on. It has a heat brake with Mac OS X's limits for each model whose
  speed it can switch, but I have no reports from any of them yet. **If yours gets hot, choose Automatic or Half speed.** On my PowerBook5,4 the fan comes on by
  itself, at about 60 °C. But the owner of a PowerBook5,3 reports in
  [topic 4841](https://forums.macos9lives.com/index.php?topic=4841.0) that it got quite hot, because its fans never run under Mac OS 9, and shows a startup
  script there that turns them on.
- **PC Cards:** vectrex and LarsG5 tried four cards on their PowerBook5,1s. FirmTek's SeriTek/1SM2 (eSATA) and RME's Hammerfall DSP (audio) work with
  their makers' drivers, a USB 2.0 card works at USB 1.1 speed, and an Adaptec SCSI card is recognized. On my PowerBook5,4 a USB card
  runs a mouse and a keyboard. Leave my extension for USB 2.0 cards out: with it, a USB stick in that card did not work. With the SeriTek, keep
  each disk on the same port of the card: on the other one, Silverlining warned that the disk might be damaged. A RAID enclosure with two
  disks locked up during long transfers. [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus) has the details, and a test
  program for a card that does not work.
- **Sleep:** none of these laptops can sleep with these files. It takes the model's name in the ROM file, the CPU plugin, and work on Sleep
  Assistant, which knows only the PowerBook5,4 and the PowerBook6,7.
- **The other pieces** do not need a ROM file of mine: the [ATI extensions](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx) for the PowerBooks with a
  Mobility Radeon 9600 or 9700 (5,2 to 5,7), the [keyboard light](https://github.com/UnexpectedBomb/MacOS9-Keyboard-Backlight), and
  [AirPort Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme). Their pages say on which models they should work. With the ATI
  extensions the screen may stay dark on an untested PowerBook, so read that page first.

### Full speed without any ROM file

On a laptop with a 7447A, this line should do it too. Type it in Open Firmware (hold Command-Option-O-F at startup), before the lines that
start Mac OS 9:

```
dev /cpus/PowerPC,G4 set-dfs-high
```

Nothing slows the processor down then, however hot it gets.

The line is what my ROM files do on the PowerBook5,4 and on the iBook of mid 2005 at each start. The owner of a PowerBook6,4 typed it in 2005 and then
[measured](https://mail-index.netbsd.org/port-macppc/2005/01/22/0003.html) 1337 MHz instead of 669. The owner of an iBook of late 2004
[measured](https://mail-index.netbsd.org/port-macppc/2005/01/30/0002.html) 1204 MHz. Both did that in NetBSD, not in Mac OS 9.

## What you could find out in a few minutes

If you own a 5,5, 5,6, 5,7, 6,4 or 6,8, or the iBook 6,5, these two answers would show whether its name can simply be added to the file:

1. In Open Firmware, type `dev /cpus/PowerPC,G4@0 words`. Is `set-dfs-high` in the list?
2. In Mac OS X, type this in the Terminal, and send me what it prints:

   ```
   ioreg -p IODeviceTree -l -w0 | egrep 'phy-id|backlight-control|panel-family|prim-info|layout-id|cpu-vcore-select'
   ```

   Please send only these lines. The whole list also holds your serial number and your Ethernet address.

An [issue](../../issues) is the best place for them.

## Where this comes from

- **Parts:** startup logs of these PowerBooks under BSD systems, at the [NYC*BUG dmesg archive](https://dmesgd.nycbug.org/index.cgi):
  [5,5](https://dmesgd.nycbug.org/index.cgi?do=view&id=4435), [5,7](https://dmesgd.nycbug.org/index.cgi?do=view&id=2478),
  [5,2](https://dmesgd.nycbug.org/index.cgi?do=view&id=5373), [5,8](https://dmesgd.nycbug.org/index.cgi?do=view&id=4574),
  [6,4](https://dmesgd.nycbug.org/index.cgi?do=view&id=2604), [6,5](https://dmesgd.nycbug.org/index.cgi?do=view&id=2324) and
  [6,8](https://dmesgd.nycbug.org/index.cgi?do=view&id=3573), and the firmware's
  [description of a 5,6](https://people.freebsd.org/~alfredo/tmp/A1106-alfredo.txt).
- **What owners see under Mac OS 9:** topics on macos9lives, above all
  [4781](https://forums.macos9lives.com/index.php?topic=4781.0) (5,6 and later), [4766](https://forums.macos9lives.com/index.php?topic=4766.0) (5,5),
  [4841](https://forums.macos9lives.com/index.php?topic=4841.0) and [6878](https://forums.macos9lives.com/index.php?topic=6878.0) (5,3),
  [3912](https://forums.macos9lives.com/index.php?topic=3912.0) (5,1 and 5,2), [4216](https://forums.macos9lives.com/index.php?topic=4216.0) (6,8) and
  [7880](https://forums.macos9lives.com/index.php?topic=7880.0) (several).
- **What the changes need:** my own notes on the PowerBook5,4 and the iBook G4.
