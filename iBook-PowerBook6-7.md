# Mac OS 9 on the iBook G4 of mid 2005 (PowerBook6,7)

This page is for Apple's last iBook G4. Every piece here has run on mine, the 14-inch one with 1.42 GHz (model A1134), with Mac OS 9.2.2,
some of them as test builds from before the release. The 12-inch one with 1.33 GHz has the same model identifier. All of it should work there
too, but I haven't gotten any reports from one yet: see [The 12-inch iBook](#the-12-inch-ibook).

[Front page](README.md) | [The 12-inch iBook](#the-12-inch-ibook) | [What works](#what-works) | [What to install](#what-to-install) |
[How to install it](#how-to-install-it) | [If Mac OS 9 is not on it yet](#if-mac-os-9-is-not-on-it-yet) | [Good to know](#good-to-know) |
[If something goes wrong](#if-something-goes-wrong)

## The 12-inch iBook

There are two sets for the iBook with a 12-inch screen:

- **This one.** It has only ever run on the 14-inch. As far as I know, the 12-inch has the same chips, and iBook Sound and Trackpad Driver accept
  it too.
- **Bruno Castelló's:** [MacOS9-Sleep](https://github.com/brunocastello/MacOS9-Sleep) and what its
  [install guide](https://github.com/brunocastello/MacOS9-Sleep/blob/main/docs/INSTALL.md) lists. Bruno made it for the 12-inch and tests it there,
  so for now it is the safer choice.

**Install one of the two, not a mix.** They do the same things in different ways, and I have not tried them together. Bruno's set keeps the ROM
file of the installation, for example, and mine replaces it.

On the 14-inch I have not tried Bruno's set. Its sound driver, Sound Support, only accepts the 12-inch.

## What works

| What | On this iBook |
|---|---|
| **Starting up** | Nothing to type in Open Firmware |
| **Processor** | Full speed, 1.42 GHz. With CPU Speed also half speed, by hand or automatically |
| **Screen** | 1024 x 768, 800 x 600 and 640 x 480, in 256 colors, Thousands and Millions |
| **Windows and games** | Drawn by the graphics chip. Unreal Tournament runs at 62 to 84 frames per second in 640 x 480 |
| **Sound** | From the speakers and in headphones |
| **Keys** | Brightness and volume, also after a sleep |
| **Trackpad** | Two fingers scroll, and a click with two fingers is a Control-click. It comes back after a sleep |
| **Network** | Ethernet. AirPort Extreme with WPA2 |
| **Sleep** | With Special > Sleep, by closing the lid, and by itself after about one and a half times the time you set in Energy Saver (but see [Good to know](#good-to-know)) |
| **USB** | At USB 1.1 speed |

## What to install

In this order. Every file is a `.bin` that StuffIt Expander opens, unless its own page says something else.

| | What | Where to get it | Where it goes |
|---|---|---|---|
| 1 | **Mac OS ROM**, from `MacOSROM_iBook2005_1.0.bin` | [Releases](../../releases) | System Folder, in place of the one there |
| 2 | **Apple CPU Plugins 7447A**, for sleep | [Releases](../../releases) | System Folder > Extensions > Multiprocessing, in place of **Apple CPU Plugins** |
| 3 | **Sleep Assistant** 2.0 or later, for sleep | [MacOS9-Sleep-Assistant](https://github.com/UnexpectedBomb/MacOS9-Sleep-Assistant) | Extensions |
| 4 | **iBook Sound** 1.1 | [Releases](../../releases) | Extensions |
| 5 | **Trackpad Driver** 1.2.2 | [Releases](../../releases) | Extensions |
| 6 | **Trackpad**, the control panel for it | `Trackpad.bin` in [version 1.1 of Bruno's MacOS9-Trackpad](https://github.com/brunocastello/MacOS9-Trackpad/releases/tag/v1.1) | Control Panels |
| 7 | **ATI Snowy Display Driver**, **ATI R3xx 2D Accelerator**, **ATI R3xx 3D Accelerator** and **OpenGLRendererATI** 1.3.5, for the screen, the brightness keys, windows and games | [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx) | Extensions. OpenGLRendererATI replaces the one there. **First turn off nine of ATI's own extensions,** as that page says |
| 8 | **CPU Speed** | [MacOS9-CPU-Speed](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed) | Control Panels |
| 9 | **AirPort Extreme** 3.0 or later | [MacOS9-Airport-Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme) | Three files, see its page |

And if you want them:

- **CPUTempCSM** 2.0 or later: the temperatures in the Control Strip, from
  [MacOS9-G4-CPU-Temp](https://github.com/UnexpectedBomb/MacOS9-G4-CPU-Temp).
- **ATI DVD Decoder:** DVDs, from [MacOS9-Radeon-R3xx](https://github.com/UnexpectedBomb/MacOS9-Radeon-R3xx#dvds). The modified Apple DVD
  Player that it needs opens on mine, but I could not play a disc, because the iBook's drive is broken.

## How to install it

These steps are for an iBook that already has Mac OS 9.2.2 on its disk. If yours does not have it yet, see
[below](#if-mac-os-9-is-not-on-it-yet).

1. **Make sure that you can start the iBook with Mac OS X,** from another disk or partition. You need it in step 4, and if Mac OS 9 ever does
   not start, that is how you put the old files back.
2. **In Mac OS 9, get the new files ready.** Expand the first five downloads with StuffIt Expander. At the top of the Mac OS 9 disk, make two
   folders: an empty one, **Old files**, and **New files** with **Mac OS ROM**, **Apple CPU Plugins 7447A**, **Sleep Assistant**,
   **iBook Sound** and **Trackpad Driver** in it.
3. **If you made Open Firmware lines for Mac OS 9 permanent** (in `nvramrc`), turn them off. The new ROM file does their work, and they may
   keep Mac OS X from starting. Hold Command-Option-O-F at startup, type `setenv use-nvramrc? false`, press Return, then type `reset-all`
   and press Return.
4. **Start Mac OS X:** hold Option at the startup sound, and choose its disk.
5. **Exchange the files there, all of them before Mac OS 9 starts again.** On the Mac OS 9 disk (Mac OS X may ask you to authenticate):
   - Move **Mac OS ROM** from the System Folder to **Old files**, and the new one into the System Folder. No second ROM file may be in the
     System Folder, not even under another name.
   - Move **Apple CPU Plugins** from System Folder > Extensions > Multiprocessing to **Old files**, and **Apple CPU Plugins 7447A** into the
     Multiprocessing folder. It has to be the only CPU plugin there. If you have taken that folder out of Extensions, as is often
     advised for these Macs, put it back first.
   - Move **Sleep Assistant**, **iBook Sound** and **Trackpad Driver** into System Folder > Extensions. If older versions of them are there,
     move those to **Old files** first.
6. **Restart,** hold Option at the startup sound, and choose Mac OS 9.
7. Open the **Sound** control panel. **iBook Speakers** is in its list of outputs: choose it, if it is not chosen already.
8. **Install the rest,** each file as its own page says. Turn virtual memory off in the Memory control panel, and restart once more.

This is how I exchange the ROM file myself: from Mac OS X or another Mac, not from the Mac OS 9 that runs from it. And the files belong
together: on my PowerBook, the new CPU plugin with an older ROM file froze the startup.

## If Mac OS 9 is not on it yet

The disc for unsupported G4s from [macos9lives.com](https://macos9lives.com/downloads-macos9) ("Unsupported G4's") has the right files, but its
Mac OS 9 does not start on this iBook by itself: first it stops at a gray screen, and once that is cured, Apple's sound driver crashes it. My iBook's
optical drive is broken too. So I installed from another Mac, one that can start Mac OS 9:

1. **Back up the iBook.**
2. Connect the two Macs with a FireWire cable, and start the iBook with the T key held down. Its disk appears on the other Mac's desktop.
3. Start the other Mac from the disc. If the iBook's disk has to be initialized, do that first, with the installer on the disc. That is how I
   initialized mine. **It erases everything on the disk, Mac OS X too,** so make sure that it is the
   iBook's, and not the other Mac's.
4. Install Mac OS 9 on the iBook's disk.
5. **Before the first start of the iBook,** follow steps 2 and 5 [above](#how-to-install-it) on the other Mac, with the two folders and the
   System Folder on the iBook's disk.
6. Eject the iBook's disk from the other Mac's desktop, restart the iBook, hold Option and choose Mac OS 9. Then go on with step 7 above. If
   Mac OS 9 does not start, you need the other Mac again.

I did this once, on one iBook, and put the files in one after the other as I made them.

## Good to know

- **Choosing what to start:** I always hold Option at the startup sound and choose the disk. Which one the iBook starts by itself I have not
  noted.
- **Going to sleep by itself:** a touched trackpad reports to the Mac all the time, and Mac OS 9 takes that for work and stays awake. This
  Trackpad Driver silences it a minute after the last touch, so the iBook should then go to sleep by itself. I have not checked
  that yet. An iBook whose trackpad nobody has touched since the startup does go to sleep by itself.
- **After a sleep** it takes about 10 to 13 seconds until the pointer moves again. The whole iBook needs that long.
- **Heat:** at full speed the iBook gets warmer. Choose Automatic in CPU Speed if you do not want that. CPU Speed also switches to half
  speed when it gets too hot, at [Mac OS X's limits](https://github.com/UnexpectedBomb/MacOS9-CPU-Speed#the-heat-brake). Under the processor that is 83 °C,
  where mine has read 68 °C at most. Without CPU Speed nothing slows it down: the ROM file alone already runs it at full speed.
- **Virtual memory:** turn it off in the Memory control panel. OpenGL games need that, and so does CPUTempCSM, because CPU Speed reads the same
  sensors.
- **Newer versions of Bruno's trackpad driver** (1.2 to 1.4) are made to go with Bruno's sleep extension. I have not tried them with this set.

**Not tried on the 14-inch, or not written down:** playing a DVD, an external display, Bluetooth, FireWire disks, burning discs, AirPort after
a sleep, and a sleep on battery power. The microphone has no driver. If you know, please [tell me](../../issues).

## If something goes wrong

- **It stops at a gray screen right after the startup sound:** the ROM file in the System Folder is not the new one. That is how this iBook
  stops with the community's file.
- **It freezes later in the startup:** start from Mac OS X or another disk, and take out what you installed last. Holding Shift during
  startup turns extensions off, but most likely neither the display driver nor the CPU plugin.
- **To go back,** start from Mac OS X or another disk, put your old ROM file back **and** take the CPU plugin out. The old ROM file also needs
  the Open Firmware lines again that you used with it: if you turned them off in step 3, type `setenv use-nvramrc? true` and `reset-all`.
- **To report a problem,** open an [issue](../../issues) with your iBook's screen size, what you installed, and the log it is about from the
  System Folder: `Sleep Assistant Log`, `iBook Sound Log` or `Trackpad Driver Log`. The other pages name the logs of their extensions.
