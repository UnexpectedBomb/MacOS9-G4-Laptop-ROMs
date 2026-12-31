# MacOS9-G4-Laptop-ROMs

**Two Mac OS ROM files for running Mac OS 9.2.2 on Apple's last G4 laptops:** one for the aluminum PowerBook G4 (the "AlBook") and one for the mid-2005
iBook G4.

| If you have | use this ROM file |
|---|---|
| an **AlBook** (aluminum PowerBook G4) | **`MacOSROM_AlBook_1.0.bin`** |
| an **iBook G4 (mid 2005)** | **`MacOSROM_iBook2005_1.0.bin`** |

Both are on the [Releases](../../releases) page. How much the ROM does for you [depends on the model](#which-laptop-do-you-have).
**Four AlBooks should not use it:** the 12-inch models of 2003 (PowerBook6,1 and 6,2) have ROM files of their own, and on those of late 2005
(PowerBook5,8 and 5,9 also known as the "DLSD" models) there are zero reports (so far) of Mac OS 9 being able to actually boot at all.

Apple made these laptops for Mac OS X only. The community of [Mac OS 9 Lives](https://macos9lives.com) found ways to start Mac OS 9 on most
of them, but much did not work afterwards. On my 15-inch PowerBook and my 14-inch iBook there was no sound, the brightness keys were dead, and
Mac OS 9 could not put them to sleep (among other problems). The PowerBook's processor was locked at half its speed. With these ROM files, and the extensions that each
laptop's page lists, all of those issues have been fixed.

> **Status: it works on real hardware,** on my own two laptops with Mac OS 9.2.2: a 15-inch PowerBook G4 1.5 GHz (PowerBook5,4) and a 14-inch mid-2005
> iBook G4 (PowerBook6,7). I would appreciate reports of these ROMs working on other models as well.

## Which laptop do you have?

**Go by the model identifier,** not by size and clock: a 15-inch with 1.5 GHz can be a PowerBook5,4 or a PowerBook5,6. To find it, choose About
This Mac from the Apple menu in Mac OS X, and click More Info. It is in the hardware overview, in the line Model Identifier or Machine
Model. An iBook G4 calls itself PowerBook6,3, 6,5 or 6,7.

| Laptop | Model identifier | ROM file | Features added/fixed |
|---|---|---|---|
| **PowerBook G4 15-inch,** 1.5 GHz (2004) | PowerBook5,4 | AlBook | **Tested:** all features listed **[here](PowerBook5-4.md)** |
| PowerBook G4 15-inch, 1.33 GHz (2004) | PowerBook5,4 | AlBook | **Expected:** all features listed [here](PowerBook5-4.md) |
| PowerBook G4 17-inch, 1.5 GHz (2004) | PowerBook5,5 | AlBook | **Expected:** full speed with [CPU Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed), gigabit Ethernet, CardBus |
| PowerBook G4 15-inch, 1.5 and 1.67 GHz (early 2005) | PowerBook5,6 | AlBook | **Expected:** full speed with CPU Speed, gigabit Ethernet, CardBus |
| PowerBook G4 17-inch, 1.67 GHz (early 2005) | PowerBook5,7 | AlBook | **Expected:** full speed with CPU Speed, gigabit Ethernet, CardBus |
| PowerBook G4 15-inch, 1.0 and 1.25 GHz (late 2003) | PowerBook5,2 | AlBook | **Expected:** gigabit Ethernet, CardBus |
| PowerBook G4 17-inch, 1.33 GHz (late 2003) | PowerBook5,3 | AlBook | **Expected:** gigabit Ethernet, CardBus. If your brightness keys work, keep the ROM file you have |
| PowerBook G4 17-inch, 1.0 GHz (early 2003) | PowerBook5,1 | AlBook | **Expected:** gigabit Ethernet, CardBus. Two owners have tested the slot's repair on theirs, in [an earlier ROM file](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus) |
| PowerBook G4 12-inch, 1.33 and 1.5 GHz (2004 and 2005) | PowerBook6,4 and 6,8 | AlBook | **Expected:** full speed with CPU Speed |
| **iBook G4 14-inch,** 1.42 GHz (mid 2005) | PowerBook6,7 | iBook | **Tested:** all features listed **[here](iBook-PowerBook6-7.md)** |
| iBook G4 12-inch, 1.33 GHz (mid 2005) | PowerBook6,7 | iBook | **Expected:** all features listed [here](iBook-PowerBook6-7.md). Bruno Castelló has made [another set](iBook-PowerBook6-7.md#the-12-inch-ibook) for this one and tested it there, so for now that is the safer choice. Install one set or the other; don't mix them |
| iBook G4 12- and 14-inch (2004) | PowerBook6,5 | iBook | **Expected:** full speed with CPU Speed, and [nothing else](Other-PowerBooks.md#the-ibook-g4-of-2004) |
| PowerBook G4 12-inch, 867 MHz (early 2003) | PowerBook6,1 | [knobsnswitches](https://forums.macos9lives.com/index.php?topic=7904.0) | Use knobsnswitches' ROM: it was made for this model, and it fixes sound. |
| PowerBook G4 12-inch, 1.0 GHz (late 2003) | PowerBook6,2 | [ssp3](https://forums.macos9lives.com/index.php?topic=6894.0) | Use ssp3's ROM |
| PowerBook G4 15- and 17-inch (late 2005) | PowerBook5,8 and 5,9 | none | N/A (Mac OS 9 doesn't boot) |
| iBook G4 12- and 14-inch (late 2003) | PowerBook6,3 | none | N/A; see Field Guide below |

**Tested** means that I run the file on that laptop. **Expected** means I haven't gotten any confirmed reports of the ROM working, but the laptop has the parts that the
ROM is made for. Where the table names single things, everything else should stay as it is with the community's ROM file, which mine is based
on. If yours was changed for your model, mine takes that away. **[Other PowerBooks](Other-PowerBooks.md)** says more about each of these
models, and how to try it. If you do, please [tell me](../../issues) how it went.

knobsnswitches' and ssp3's ROM files are attached to their posts on macos9lives. You only see them when you are logged in there.

My [Field Guide for all unsupported G4 machines](https://forums.macos9lives.com/index.php?topic=7920.0) on macos9lives shows what works
on every one of the later G4 Macs.

## The ROM files

These files are on the [Releases](../../releases) page. For the PowerBook5,4 and the iBook of mid 2005, **the laptop's page says what else to get,
and in which order to install it.** On the other laptops it is the ROM file, with CPU Speed where the table above names it.
[Other PowerBooks](Other-PowerBooks.md#how-to-try-it) has the steps.

| File | What it is | Compatible laptops |
|---|---|---|
| `MacOSROM_AlBook_1.0.bin` | The **Mac OS ROM** file for AlBooks | **Tested:** PowerBook5,4 (1.5 GHz)<br>**Expected, all features:** PowerBook5,4 (1.33 GHz)<br>**Expected, some features:** PowerBook5,1, 5,2, 5,3, 5,5, 5,6, 5,7, 6,4 and 6,8. The table above says which parts |
| `MacOSROM_iBook2005_1.0.bin` | The **Mac OS ROM** file for the iBook G4 of mid 2005 | **Tested:** PowerBook6,7 (14-inch)<br>**Expected, all features:** PowerBook6,7 (12-inch)<br>**Expected, full speed only, using CPU Speed:** PowerBook6,5 |
| `AppleCPUPlugins_7447A.bin` | **Apple CPU Plugins 7447A**: Apple's CPU plugin, changed for the 7447A, the processor of the PowerBook5,4 and the iBook. They need it to sleep | **Tested:** PowerBook5,4 (1.5 GHz), PowerBook6,7 (14-inch)<br>**Expected:** PowerBook5,4 (1.33 GHz), PowerBook6,7 (12-inch)<br>Only together with my ROM file. **For no other Mac,** and no other AlBook |
| `iBookSound_1.1.bin` | **iBook Sound** 1.1: sound from the speakers and in headphones | **Tested:** PowerBook6,7 (14-inch)<br>**Expected:** PowerBook6,7 (12-inch)<br>It does nothing on any other Mac |
| `TrackpadDriver_1.2.2.bin` | **Trackpad Driver** 1.2.2: a pointer that moves at a normal speed, taps, and scrolling with two fingers | **Tested:** PowerBook6,7 (14-inch)<br>**Expected:** PowerBook6,7 (12-inch)<br>It does nothing on any other Mac |

The last two have run on my iBook as test builds with the same code.

## What the ROM files change

Both start from the ROM file that the community uses on these Macs, by darthnVader. This is what they change, and on which models:

| | AlBook | iBook |
|---|---|---|
| **Starting up:** Mac OS 9 sees a processor that it knows, so nothing has to be typed in Open Firmware. Mac OS X still sees the real one | PowerBook5,4 | PowerBook6,7 |
| **Speed:** the processor runs at full speed from the start. Without this change the PowerBook's ran at half | PowerBook5,4 | PowerBook6,7 |
| **Sound** | PowerBook5,4: it works, with samoflange's fix | PowerBook6,7: Apple's own sound driver crashes this iBook at startup, so it is kept out. iBook Sound takes its place |
| **Brightness:** the keys and the slider in the Monitors control panel work, together with the [display driver for the laptop's Radeon](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx) | PowerBook5,4 | PowerBook6,7 |
| **Sleep:** a CPU plugin can load without freezing the startup. Apple CPU Plugins 7447A then puts the processor to sleep | PowerBook5,4 | PowerBook6,7 |
| **CPU Speed:** the control panel can switch between full and half speed | PowerBook5,4 to 5,7, 6,4 and 6,8 | PowerBook6,5 and 6,7 |
| **Gigabit Ethernet:** the Ethernet port works on a gigabit network too | PowerBook5,2 to 5,7, and perhaps 5,1 | not needed |
| **CardBus:** the PC Card slot works | PowerBook5,1 to 5,7 | has none |

The first five ask for the model's name first, so each acts only on the model that I made it for. Sound and brightness also need values that
differ from model to model. The last three act wherever Mac OS 9 finds the part that they are for. Only the PowerBook5,4 and the 14-inch iBook
are tested: on the other models in the last three rows it is what I expect. The slot's repair has also run on two PowerBook5,1s.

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
  have. The script changes it to `ati`, so ATI's display driver gets to set the light. That driver is not in the ROM file: it is ATI Jasper
  Display Driver for the PowerBook, or ATI Snowy Display Driver for the iBook, from [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx). On the PowerBook5,4 it also changes the panel's number, by which the driver knows in which
  direction the light gets brighter.
- **Sleep:** the script clears the bits that say that the processor can change its speed. With them set, and a CPU plugin installed, my
  PowerBook froze at the end of the startup, when Mac OS 9 tried to change the speed. I haven't tried the iBook without this change. The
  NanoKernel gets an entry for the 7447A in its table of processors, by Elliot Nunn.
- **CPU Speed:** the speed switch is a bit that only the NanoKernel can write, so the NanoKernel gets a call for it, number 113.
- **Ethernet:** Apple's driver does not know the PowerBook5,4's Ethernet chip, a Marvell 88E1111, and set the wrong speed for it. Five changed
  words in the driver make it treat the chip like a similar one that it knows.
- **The PC Card slot:** the three changes of [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus), whose page
  explains them.

**Apple CPU Plugins 7447A** is Apple CPU Plugins 4.0.1 with two bytes changed. Mac OS 9 takes the 7447A for a 7455, so Apple's plugin would
use a level 3 cache and a temperature sensor that this processor does not have, and would wait for the sensor forever. The changed one
leaves both alone. **Never use it on a Mac that has a real 7455,** such as the PowerBook5,1 or a Power Mac G4 MDD: it would no longer save
that Mac's level 3 cache before a sleep. **Do not use it on another AlBook either,** even one with a 7447A: my ROM file clears the speed bits on
the PowerBook5,4 only, and without that Mac OS 9 would most likely freeze at the end of the startup.

## Building

See [BUILD.md](BUILD.md). All five files can be made again from this source, together with the community's ROM file and Apple's own CPU
plugin.

## Credits and license

Developed by UnexpectedBomb, with engineering assistance from Claude (Anthropic). The source here is released under the **MIT License**;
see [LICENSE](LICENSE). [NOTICES.md](NOTICES.md) has the notices of the parts by others:

- **darthnVader** (macos9lives) made the Mac OS ROM file that both of mine are built on. Without it none of this would exist.
- **samoflange** (macos9lives) found out how to get [sound on the PowerBook5,4](https://forums.macos9lives.com/index.php?topic=7880.0).
- **Bruno Castelló** wrote the iBook's sound and trackpad drivers. iBook Sound 1.1 is Bruno's version 1.0
  ([MacOS9-Audio](https://github.com/brunocastello/MacOS9-Audio)), and Trackpad Driver 1.2.2 is Bruno's 1.1
  ([MacOS9-Trackpad](https://github.com/brunocastello/MacOS9-Trackpad)). I added what they need to keep working after a sleep, and the
  14-inch iBook to the sound driver. Bruno's own newer versions of both are different programs, made to go with Bruno's sleep extension.
- **[Elliot Nunn](https://github.com/elliotnunn)** wrote `tbxi`, which takes these ROM files apart and puts them together again, and the
  NanoKernel's entry for the 7447A, made for the Mac mini.
- **vectrex** and **LarsG5** (macos9lives) did all the testing of the PC Card slot's repair, on their PowerBook5,1s. **DieHard** was the first to
  report that the slot was dead.
- **[Retro68](https://github.com/autc04/Retro68)** is the compiler and toolchain of the two extensions.

The Mac OS ROM files and the CPU plugin are Apple's, with the changes described here. They are not under this license, and are not in
the source. Mac OS, iBook and PowerBook are trademarks of Apple Inc. This is an independent, unofficial project, not affiliated with or
endorsed by Apple.

## Related

- [MacOS9-Sleep-Assistant](https://github.com/UnexpectedBomb/MacOS9-Sleep-Assistant): sleep and wake for G4 Macs with an NEC USB chip, as
  the PowerBook5,4 and the iBook of mid 2005 have. Not for the other laptops here
- [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx): 3D games, faster windows and screen drivers for the Mobility
  Radeon 9550, 9600 and 9700
- [MacOS9-CPU-Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed): full, half or automatic processor speed
- [MacOS9-Keyboard-Backlight](https://github.com/UnexpectedBomb/MacOS9-Keyboard-Backlight): the keys for the keyboard light of aluminum PowerBooks
- [MacOS9-Airport-Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme): AirPort Extreme for Mac OS 9
- [MacOS9-Bluetooth](https://github.com/UnexpectedBomb/MacOS9-Bluetooth): Bluetooth for Mac OS 9
- [MacOS9-G4-CPU-Temp](https://github.com/UnexpectedBomb/MacOS9-G4-CPU-Temp): the processor's temperature in the Control Strip
- [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus): how the fault of the PC Card slot was found, with the test
  program and the owners' logs
