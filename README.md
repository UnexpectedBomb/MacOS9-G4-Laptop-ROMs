# MacOS9-G4-Laptop-ROMs

**Mac OS ROM files that make Mac OS 9.2.2 run well on three of Apple's last G4 laptops, and one page for each laptop that lists everything
it needs.** Apple made the aluminum PowerBook G4 and the iBook G4 for Mac OS X only. The community of
[Mac OS 9 Lives](https://macos9lives.com) found ways to start Mac OS 9 on most of them, but much did not work afterwards. On the 15-inch
PowerBook and the 14-inch iBook here there was no sound, the brightness keys were dead, and Mac OS 9 could not put them to sleep; the
PowerBook's processor ran at half its speed. On the 17-inch PowerBook, the PC Card slot was dead. With these ROM files, and the extensions
that the pages list, all of that works.

> **Status: it works on real hardware,** on three models running Mac OS 9.2.2. The 15-inch PowerBook G4 1.5 GHz (PowerBook5,4) and the
> 14-inch iBook G4 Mid 2005 (PowerBook6,7) are mine. The file for the 17-inch PowerBook G4 1.0 GHz (PowerBook5,1) was tested by two owners. It
> is a hobby project, offered as-is.

## Which laptop do you have?

| Laptop | Model identifier | Where to go |
|---|---|---|
| PowerBook G4 15-inch, 1.5 GHz (2004) | PowerBook5,4 | **[Its page](PowerBook5-4.md)** |
| PowerBook G4 15-inch, 1.33 GHz (2004) | PowerBook5,4 | [The same page](PowerBook5-4.md). It is the same model, but nobody has tried this ROM file on it yet |
| iBook G4 14-inch, 1.42 GHz (Mid 2005) | PowerBook6,7 | **[Its page](iBook-PowerBook6-7.md)** |
| iBook G4 12-inch, 1.33 GHz (Mid 2005) | PowerBook6,7 | Bruno Castelló's [MacOS9-Sleep](https://github.com/brunocastello/MacOS9-Sleep), which is made for it and tested on it. [Why not mine](iBook-PowerBook6-7.md#the-12-inch-ibook) |
| PowerBook G4 17-inch, 1.0 GHz (2003) | PowerBook5,1 | **[Its page](PowerBook5-1.md)** |
| PowerBook G4 12-inch, 867 MHz (2003) | PowerBook6,1 | [knobsnswitches' ROM file](https://forums.macos9lives.com/index.php?topic=7904.0) with working sound |
| PowerBook G4 12-inch, 1.0 GHz (2003) | PowerBook6,2 | [ssp3's ROM file](https://forums.macos9lives.com/index.php?topic=6894.0), made for it |
| All other aluminum PowerBooks | PowerBook5,2, 5,3, 5,5 to 5,9, 6,4 and 6,8 | **[Other PowerBooks](Other-PowerBooks.md)**: what the PowerBook5,4's ROM file should do for them. Nobody has tried it yet |
| iBook G4 of 2004 | PowerBook6,5 | [Other PowerBooks](Other-PowerBooks.md#the-ibook-g4-of-2004): with the iBook's ROM file and CPU Speed it should run at full speed. Nobody has tried it yet |
| iBook G4 of 2003 | PowerBook6,3 | Nothing here yet. See the Field Guide below |

**To find the model identifier,** choose About This Mac from the Apple menu in Mac OS X, and click More Info. It is in the hardware
overview, in the line Model Identifier or Machine Model. An iBook G4 calls itself PowerBook6,3, 6,5 or 6,7.

My [Field Guide for all unsupported G4 machines](https://forums.macos9lives.com/index.php?topic=7920.0) on macos9lives shows what works
on every one of the later G4 Macs.

## What is here, and for which laptops

These files are on the [Releases](../../releases) page. **Your laptop's page says what else to get, and in which order to install it.**

| File | What it is | Compatible laptops |
|---|---|---|
| `MacOSROM_PowerBook5-4_r3s4fdgk.bin` | The PowerBook5,4's **Mac OS ROM** file | **Tested:** PowerBook5,4 (1.5 GHz)<br>**Expected, all of it:** PowerBook5,4 (1.33 GHz)<br>**Expected, parts of it:** PowerBook5,1, 5,2, 5,3, 5,5, 5,6, 5,7, 6,4 and 6,8. [Which parts](Other-PowerBooks.md#what-to-expect) |
| `MacOSROM_iBook_PowerBook6-7_r6.bin` | The iBook's **Mac OS ROM** file | **Tested:** PowerBook6,7 (14-inch)<br>**Expected, all of it:** PowerBook6,7 (12-inch), [but there is something better](iBook-PowerBook6-7.md#the-12-inch-ibook)<br>**Expected, full speed only, and only together with CPU Speed:** [PowerBook6,5](Other-PowerBooks.md#the-ibook-g4-of-2004) |
| `MacOSROM_PowerBook5-1_cb2.bin` | The PowerBook5,1's **Mac OS ROM** file: the PC Card slot works | **Tested:** PowerBook5,1, by two owners, vectrex and LarsG5<br>**Expected:** PowerBook5,2, 5,3, 5,5, 5,6 and 5,7, but take the PowerBook5,4's file there. It has the same change, and more |
| `AppleCPUPlugins_7447A.bin` | **Apple CPU Plugins 7447A**: Apple's CPU plugin, changed for the 7447A, the processor of the PowerBook5,4 and the iBook. They need it to sleep | **Tested:** PowerBook5,4 (1.5 GHz), PowerBook6,7 (14-inch)<br>**Expected:** PowerBook5,4 (1.33 GHz), PowerBook6,7 (12-inch)<br>Only together with that laptop's ROM file. **On no other Mac,** and never on the PowerBook5,1 |
| `iBookSound_1.1.bin` | **iBook Sound** 1.1: sound from the speakers and in headphones | **Tested:** PowerBook6,7 (14-inch)<br>**Expected:** PowerBook6,7 (12-inch)<br>It does nothing on any other Mac |
| `TrackpadDriver_1.2.2.bin` | **Trackpad Driver** 1.2.2: a pointer that moves at a normal speed, taps, and scrolling with two fingers | **Tested:** PowerBook6,7 (14-inch)<br>**Expected:** PowerBook6,7 (12-inch)<br>It does nothing on any other Mac |

**Tested** means that it ran on that laptop: on my own two, and the PowerBook5,1's file on those of vectrex and LarsG5. **Expected** means that
nobody has tried it there yet, but the laptop has the parts that the file is made for. On the 12-inch iBook, use either these files or Bruno's set, not
a mix.

## What the ROM files change

All three start from the ROM file that the community uses on these Macs, by darthnVader. **The PowerBook5,1's changes one thing only: the PC
Card slot works.** This is what the other two change:

| | PowerBook5,4 | PowerBook6,7 |
|---|---|---|
| **Starting up:** Mac OS 9 sees a processor that it knows, so nothing has to be typed in Open Firmware. Mac OS X still sees the real one | yes | yes |
| **Speed:** the processor runs at full speed from the start. Without this change the PowerBook's ran at half | yes | yes |
| **Sound** | works, with samoflange's fix | Apple's own sound driver crashes this iBook at startup, so it is kept out. iBook Sound takes its place |
| **Brightness:** the keys and the slider in the Monitors control panel work | yes | yes |
| **Sleep:** Apple's CPU plugin can load, which puts the processor to sleep | yes | yes |
| **CPU Speed:** the control panel can switch between full and half speed | yes | yes |
| **Ethernet** works on a gigabit network too | yes | not needed |
| **The PC Card slot** works | yes | has none |

The first five work on that one model only. The last three work on every Mac that has the same parts, whatever its model. That is why the
PowerBook5,4's file is worth a try on [other PowerBooks](Other-PowerBooks.md).

## How it works

**Mac OS ROM** is the file in the System Folder that Open Firmware, the Mac's own firmware, loads first. It holds a small script, and after
it the innermost part of Mac OS 9, the NanoKernel, with the first drivers. Mac OS X never uses it, so nothing here changes how Mac OS X
runs.

- **Starting up:** the script sets the processor's version (`cpu-version`) to 80010201, that of a 7455. The community has typed the
  same line in Open Firmware for years. Mac OS 9 does not know the 7447A, and stops at a gray screen without it.
- **Speed:** the firmware starts the 7447A at half its clock. The script calls the firmware's own word for full speed, `set-dfs-high`.
  Under Mac OS 9 the PowerBook5,4's processor now runs at 1494 MHz, before at 745. The iBook's runs at 1407 MHz.
- **Sound on the PowerBook5,4:** the script describes the sound chip the way Mac OS 9's own driver expects it. samoflange worked that out. I
  added the end of one list, without which Apple Audio Extension crashed at two startups of three.
- **Sound on the iBook:** the script changes one name (to `screamer`), so that Mac OS 9 does not load its sound driver, the one that
  crashed.
- **Brightness:** the firmware's description sends Mac OS 9's brightness driver to an NVIDIA display driver, which these laptops do not
  have. The script changes it to `ati`. On the PowerBook5,4 it also changes the panel's number, by which the driver knows in which
  direction the light gets brighter.
- **Sleep:** the script clears the bits that say that the processor can change its speed. With them set, and a CPU plugin installed, Mac OS 9
  tried to change it at the end of the startup, and froze. The NanoKernel gets an entry for the 7447A in its table of processors, by Elliot
  Nunn.
- **CPU Speed:** the speed switch is a bit that only the NanoKernel can write, so the NanoKernel gets a call for it, number 113.
- **Ethernet:** Apple's driver does not know the PowerBook5,4's Ethernet chip, a Marvell 88E1111, and set the wrong speed for it. Five changed
  words in the driver make it treat the chip like a similar one that it knows.
- **The PC Card slot,** in the files for the PowerBook5,1 and 5,4: the three changes of
  [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus), whose page explains them.

**Apple CPU Plugins 7447A** is Apple CPU Plugins 4.0.1 with two bytes changed. Mac OS 9 takes the 7447A for a 7455, so Apple's plugin would
use a level 3 cache and a temperature sensor that this processor does not have, and would wait for the sensor forever. The changed one
leaves both alone. **Never use it on a Mac that has a real 7455,** such as the PowerBook5,1 or a Power Mac G4 MDD: it would no longer save
that Mac's level 3 cache before a sleep.

## Building

See [BUILD.md](BUILD.md). All six files can be made again from this source, together with the community's ROM file and Apple's own CPU
plugin.

## Credits and license

Developed by UnexpectedBomb, with engineering assistance from Claude (Anthropic). The source here is released under the **MIT License**;
see [LICENSE](LICENSE). [NOTICES.md](NOTICES.md) has the notices of the parts by others:

- **darthnVader** (macos9lives) made the Mac OS ROM file that all three of mine are built on. Without it none of this would exist.
- **samoflange** (macos9lives) found out how to get [sound on the PowerBook5,4](https://forums.macos9lives.com/index.php?topic=7880.0).
- **Bruno Castelló** wrote the iBook's sound and trackpad drivers. iBook Sound 1.1 is Bruno's version 1.0
  ([MacOS9-Audio](https://github.com/brunocastello/MacOS9-Audio)), and Trackpad Driver 1.2.2 is Bruno's 1.1
  ([MacOS9-Trackpad](https://github.com/brunocastello/MacOS9-Trackpad)). I added what they need to keep working after a sleep, and the
  14-inch iBook to the sound driver. Bruno's own newer versions of both are different programs, made to go with Bruno's sleep extension.
- **[Elliot Nunn](https://github.com/elliotnunn)** wrote `tbxi`, which takes these ROM files apart and puts them together again, and the
  NanoKernel's entry for the 7447A, made for the Mac mini.
- **vectrex** and **LarsG5** (macos9lives) did all the testing of the PC Card slot on the PowerBook5,1, on their own. **DieHard** was the first to
  report that the slot was dead.
- **[Retro68](https://github.com/autc04/Retro68)** is the compiler and toolchain of the two extensions.

The Mac OS ROM files and the CPU plugin are Apple's, with the changes described here. They are not under this license, and are not in
the source. Mac OS, iBook and PowerBook are trademarks of Apple Inc. This is an independent, unofficial project, not affiliated with or
endorsed by Apple.

## Related

- [MacOS9-Sleep-Assistant](https://github.com/UnexpectedBomb/MacOS9-Sleep-Assistant): sleep and wake for G4 Macs with an NEC USB chip, as
  the PowerBook5,4 and the iBook have
- [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx): 3D games, faster windows and screen drivers for the Mobility
  Radeon 9550, 9600 and 9700
- [MacOS9-CPU-Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed): full, half or automatic processor speed
- [MacOS9-Keyboard-Backlight](https://github.com/UnexpectedBomb/MacOS9-Keyboard-Backlight): the keys for the keyboard light of aluminum PowerBooks
- [MacOS9-Airport-Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme): AirPort Extreme for Mac OS 9
- [MacOS9-Bluetooth](https://github.com/UnexpectedBomb/MacOS9-Bluetooth): Bluetooth for Mac OS 9
- [MacOS9-G4-CPU-Temp](https://github.com/UnexpectedBomb/MacOS9-G4-CPU-Temp): the processor's temperature in the Control Strip
- [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus): how the fault of the PC Card slot was found, with the test
  program and the owners' logs
