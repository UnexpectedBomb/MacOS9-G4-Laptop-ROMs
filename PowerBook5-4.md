# Mac OS 9 on the 15-inch PowerBook G4 of 2004 (PowerBook5,4)

This page is for the 15-inch aluminum PowerBook G4 of 2004, model identifier PowerBook5,4. **Do not follow it on a PowerBook5,6,** the 15-inch of
early 2005, which was also sold with 1.5 GHz: Mac OS 9 would most likely not start there. See [Other PowerBooks](Other-PowerBooks.md) for that one.

Every piece here has run on mine, a 1.5 GHz one (model A1095), with Mac OS 9.2.2. The 1.33 GHz one has the same model identifier, and samoflange
worked out the sound part on one. So all of it should work there too, but I haven't gotten any reports from one yet.

[Front page](README.md) | [What works](#what-works) | [What to install](#what-to-install) | [How to install it](#how-to-install-it) |
[If Mac OS 9 is not on it yet](#if-mac-os-9-is-not-on-it-yet) | [Good to know](#good-to-know) |
[If something goes wrong](#if-something-goes-wrong)

## What works

| What | On this PowerBook |
|---|---|
| **Starting up** | Nothing to type in Open Firmware |
| **Processor** | Full speed, 1.5 GHz. With CPU Speed also half speed, by hand or automatically |
| **Screen** | Seven sizes from 640 x 480 to 1280 x 854, in 256 colors, Thousands and Millions. The brightness keys work |
| **Windows and games** | Drawn by the graphics chip. Unreal Tournament runs at 71 to 91 frames per second in 1024 x 768 |
| **Second display** | On the DVI port |
| **Sound** | From the speakers and in headphones |
| **Network** | Gigabit Ethernet. AirPort Extreme with WPA2 |
| **Sleep** | With Special > Sleep, and by itself after about one and a half times the time you set in Energy Saver. It woke up after each of its last 19 sleeps |
| **Keyboard light** | With its keys F8, F9 and F10 |
| **CardBus** | The PC Card slot works. Tried with a USB card, a mouse and a keyboard |
| **USB** | At USB 1.1 speed |
| **DVDs** | Two films played at full speed, with a modified Apple DVD Player |
| **Temperatures** | In the Control Strip |

## What to install

In this order. Every file is a `.bin` that StuffIt Expander opens, unless its own page says something else.

| | What | Where to get it | Where it goes |
|---|---|---|---|
| 1 | **Mac OS ROM**, from `MacOSROM_AlBook_1.0.bin` | [Releases](../../releases) | System Folder, in place of the one there |
| 2 | **Apple CPU Plugins 7447A**, for sleep | [Releases](../../releases) | System Folder > Extensions > Multiprocessing, in place of **Apple CPU Plugins** |
| 3 | **Sleep Assistant** 2.0 or later, for sleep | [MacOS9-Sleep-Assistant](https://github.com/UnexpectedBomb/MacOS9-Sleep-Assistant) | Extensions |
| 4 | **ATI Jasper Display Driver**, **ATI R3xx 2D Accelerator**, **ATI R3xx 3D Accelerator** and **OpenGLRendererATI** 1.3.5, for the screen, the brightness keys, windows and games | [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx) | Extensions. OpenGLRendererATI replaces the one there. **First turn off nine of ATI's own extensions,** as that page says |
| 5 | **CPU Speed** | [MacOS9-CPU-Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed) | Control Panels |
| 6 | **Keyboard Backlight Extension** | [MacOS9-Keyboard-Backlight](https://github.com/UnexpectedBomb/MacOS9-Keyboard-Backlight) | Extensions |
| 7 | **AirPort Extreme** 3.0 or later | [MacOS9-Airport-Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme) | Three files, see its page |

And if you want them:

| What | Where to get it | Good to know |
|---|---|---|
| **CPUTempCSM** 2.0 or later: the temperatures in the Control Strip | [MacOS9-G4-CPU-Temp](https://github.com/UnexpectedBomb/MacOS9-G4-CPU-Temp) | Not an older version, and keep virtual memory off: CPU Speed and the keyboard light use the same internal bus, and only then do they take turns on it |
| **ATI DVD Decoder**: DVDs | [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx#dvds) | It needs a modified Apple DVD Player, see there |
| **Bluetooth** | [MacOS9-Bluetooth](https://github.com/UnexpectedBomb/MacOS9-Bluetooth) | Version 18.7 and older keep the PowerBook from going to sleep by itself. The next version fixes that. The driver starts here, but I have not paired a device with this PowerBook yet |

## How to install it

These steps are for a PowerBook that already starts Mac OS 9.2.2. If yours does not have it yet, see [below](#if-mac-os-9-is-not-on-it-yet).

1. **Make sure that you can start the PowerBook with Mac OS X,** from another disk or partition. You need it in step 4, and if Mac OS 9 ever
   does not start, that is how you put the old files back.
2. **In Mac OS 9, get the new files ready.** Expand the first three downloads with StuffIt Expander. At the top of the Mac OS 9 disk, make
   two folders: an empty one, **Old files**, and **New files** with **Mac OS ROM**, **Apple CPU Plugins 7447A** and **Sleep Assistant** in it.
3. **If you made Open Firmware lines for Mac OS 9 permanent** (in `nvramrc`), turn them off. The new ROM file does their work, and the line
   for the processor may keep Mac OS X from starting. Hold Command-Option-O-F at startup, type `setenv use-nvramrc? false`, press Return,
   then type `reset-all` and press Return.
4. **Start Mac OS X:** hold Option at the startup sound, and choose its disk.
5. **Exchange the files there, all of them before Mac OS 9 starts again.** On the Mac OS 9 disk (Mac OS X may ask you to authenticate):
   - Move **Mac OS ROM** from the System Folder to **Old files**, and the new one into the System Folder. No second ROM file may be in the
     System Folder, not even under another name.
   - Move **Apple CPU Plugins** from System Folder > Extensions > Multiprocessing to **Old files**, and **Apple CPU Plugins 7447A** into the
     Multiprocessing folder. It has to be the only CPU plugin there. If you have taken that folder out of Extensions, as is often
     advised for these Macs, put it back first.
   - Move **Sleep Assistant** into System Folder > Extensions.
6. **Restart,** hold Option at the startup sound, and choose Mac OS 9.
7. **Install the rest,** each file as its own page says. Turn virtual memory off in the Memory control panel, and restart once more.

This is how I exchange the ROM file myself: from Mac OS X, not from the Mac OS 9 that runs from it. And the files belong together: the new
CPU plugin with an older ROM file froze my PowerBook at startup.

### Choosing what the PowerBook starts

Hold Option at the startup sound, and choose the disk. Mac OS 9's Startup Disk control panel cannot change it on this PowerBook: the
memory for that setting is of a kind that Mac OS 9 cannot write to.

To have Mac OS 9 start by itself, hold Command-Option-O-F at startup and type these two lines:

```
setenv boot-device hd:9,\\:tbxi
reset-all
```

The 9 is the number of the Mac OS 9 partition on mine. Mac OS X's Terminal shows yours with `diskutil list`: `disk0s9` is number 9.

## If Mac OS 9 is not on it yet

This is how I did it, once, on one PowerBook. I did not have this ROM file then, so step 6 is new. **It erases the disk, so back up first.**

1. Get the disc for unsupported G4s from [macos9lives.com](https://macos9lives.com/downloads-macos9) ("Unsupported G4's"), and burn it to a CD.
   Apple's own Mac OS 9 discs do not start this PowerBook.
2. Insert the CD, restart, and hold Command-Option-O-F. Type these four lines, with Return after each. There is a space after the first
   quotation mark:

   ```
   dev /cpus/PowerPC,G4@0
   80010201 encode-int " cpu-version" property
   device-end
   boot cd:,\\:tbxi
   ```

   The words "checksum error" on the way are harmless. If a message says that the built-in memory test has found a problem, you can go on, but
   check in About This Computer that all your memory is there. On mine it most likely meant a memory module that failed now and then. I have
   taken it out since.
3. Open Drive Setup on the CD, and initialize the disk with two partitions: the first for Mac OS 9, the second for Mac OS X. It has to be Drive
   Setup, because it also writes the drivers that Mac OS 9 needs on the disk. Mac OS X's Disk Utility does not offer them on this PowerBook.
4. Install Mac OS 9 on the first partition.
5. Install Mac OS X on the second partition. First erase that partition, and only that one, with Disk Utility on the installer disc:
   without that, Mac OS X did not start on mine. Never erase the whole disk, or Mac OS 9's drivers are gone again.
6. In Mac OS X, do what step 2 [above](#how-to-install-it) says, with the two folders on the first partition, and go on with step 5 there. You need
   StuffIt Expander for Mac OS X for it: Mac OS X's own Archive Utility does not open all of these files.

## Good to know

- **Memory:** use 1.5 GB at most. With more, two bugs in Mac OS 9 itself can make it write into memory that is in use.
- **Virtual memory:** turn it off in the Memory control panel. OpenGL games need that, and so does CPUTempCSM, see [above](#what-to-install).
- **Going to sleep by itself:** with 10 minutes in Energy Saver, mine went to sleep after 14 minutes and 46 seconds. I have only seen it with the
  next version of my Bluetooth driver installed. Version 18.7 and older keep the PowerBook awake, and without any Bluetooth driver I have not
  tried it.
- **The lid:** closing it does nothing on mine, in Mac OS X either, so that is a fault of my PowerBook. It should put yours to sleep, but
  I have no reports on that yet.
- **Heat:** at full speed the PowerBook gets warmer. Choose Automatic in CPU Speed if you do not want that. CPU Speed also switches to half
  speed when it gets too hot, as Mac OS X does. Without CPU Speed nothing slows it down: the ROM file alone already runs it at full speed.
- **The second display:** choose its own size in Monitors. A smaller picture gets a black border, because ATI's driver can enlarge the
  picture of the built-in screen only.

**Not tried, or not written down:** the mute and eject keys, the internal microphone, the line input, FireWire 400 and 800, burning discs, the
sound, the brightness keys and AirPort after a sleep, more than two sleeps without a restart, a sleep on battery power, and a sleep with a
card in the PC Card slot. If you know, please [tell me](../../issues).

## If something goes wrong

- **It stops at a gray screen right after the startup sound:** the ROM file in the System Folder is not the new one. That is how this PowerBook
  stops with the community's file.
- **It freezes later in the startup:** start from Mac OS X or another disk, and take out what you installed last. Holding Shift during
  startup turns extensions off, but most likely neither the display driver nor the CPU plugin.
- **To go back,** start from Mac OS X or another disk, put your old ROM file back **and** take the CPU plugin out. With the older ROM files, my
  PowerBook froze with either plugin, Apple's or this one. The old ROM file also needs the Open Firmware lines again that you used with it: if
  you turned them off in step 3, type `setenv use-nvramrc? true` and `reset-all`.
- **To report a problem,** open an [issue](../../issues) with your PowerBook's model identifier, what you installed, and `Sleep Assistant Log`
  from the System Folder if it is about sleep. The other pages name the logs of their extensions.
