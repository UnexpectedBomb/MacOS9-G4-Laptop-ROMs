# Mac OS 9 on the 17-inch PowerBook G4 of early 2003 (PowerBook5,1)

This page is for the first 17-inch aluminum PowerBook G4, with 1.0 GHz. Mac OS 9 runs on it with the community's ROM file alone, and nothing has to
be typed in Open Firmware. But its PC Card slot was dead: no icon, no driver, no error. **This ROM file makes the slot work,** and changes nothing
else.

I do not have this PowerBook. **vectrex** and **LarsG5** of macos9lives tested the file on theirs. Most of what else is written here comes from them
and from other owners in [their topic](https://forums.macos9lives.com/index.php?topic=3912.0), the rest from my work on other Macs.

[Front page](README.md) | [PC Cards](#pc-cards) | [What works](#what-works) | [What to install](#what-to-install) |
[How to install the ROM file](#how-to-install-the-rom-file) | [Good to know](#good-to-know) | [Where the file comes from](#where-the-file-comes-from)

## PC Cards

| Card | With this ROM file | Tested by |
|---|---|---|
| **FirmTek SeriTek/1SM2** (eSATA) | Works, with FirmTek's extension. vectrex measured 98 MB/s reading and 96 MB/s writing. To Mac OS 9 its disks are SCSI disks, and vectrex mounts them with Silverlining | vectrex |
| **RME Hammerfall DSP** (audio) | Works with RME's drivers: the mixer, the settings, and playback over ASIO. Recording was not tried | vectrex |
| **USB 2.0 card** with an NEC chip | Works, at USB 1.1 speed. Leave my extension for USB 2.0 cards out: with it, a USB stick in this card did not work, on LarsG5's Titanium PowerBook either | LarsG5 |
| **Adaptec SCSI card** | Mac OS 9 recognizes it. Nobody has reported a disk on it yet | vectrex |

**Any other card** should work if it works in a Titanium PowerBook under Mac OS 9, because the slot now runs the same software. But only these four
have been tried, all of them CardBus cards, and no older 16-bit PC Card. If you try one, please [tell me](../../issues) how it went.

## What works

| What | On this PowerBook |
|---|---|
| **Starting up** | Nothing to type in Open Firmware: Mac OS 9 knows this processor, a 7455 |
| **Processor** | Full speed, 1.0 GHz |
| **Screen and graphics** | 1440 x 900, drawn by the NVIDIA chip |
| **Sound** | The built-in speakers only play while something is plugged into the headphone jack. A bare plug is enough |
| **Ethernet** | At 10 or 100 Mbit/s. On a gigabit network it does not work until you set the port of your switch to 100 Mbit/s. If yours cannot be set, a 100 Mbit/s switch in between should do |
| **AirPort Extreme** | With my driver, also with WPA2 |
| **USB** | At USB 1.1 speed |
| **FireWire** | Not the same for everybody. DieHard's FireWire 800 port works like a FireWire 400 port, and the FireWire 400 port is dead. vectrex's FireWire did not work until Silverlining was installed |
| **Sleep** | Does not work |

## What to install

| | What | Where to get it | Where it goes |
|---|---|---|---|
| 1 | **Mac OS ROM**, from `MacOSROM_PowerBook5-1_cb2.bin` | [Releases](../../releases) | System Folder, in place of the one there. The steps are [below](#how-to-install-the-rom-file) |
| 2 | The driver of your PC Card, if it needs one | The maker of the card | As its maker says |
| 3 | **AirPort Extreme** 3.0 or later | [MacOS9-Airport-Extreme](https://github.com/UnexpectedBomb/MacOS9-Airport-Extreme) | Three files, see its page |
| 4 | **Keyboard Backlight Extension**. It should work here, but nobody has tried it on this PowerBook yet | [MacOS9-Keyboard-Backlight](https://github.com/UnexpectedBomb/MacOS9-Keyboard-Backlight) | Extensions |

**Not for this PowerBook:**

- **Apple CPU Plugins 7447A.** Never install it here: this PowerBook has a real 7455.
- **CPU Speed.** The processor runs at full speed already.
- **Sleep Assistant.** It looks after a USB chip that this PowerBook does not have.
- **My ATI extensions.** The graphics chip is NVIDIA's.

## How to install the ROM file

These steps are for a PowerBook that already starts Mac OS 9.2.2. If yours does not, start it from the disc for unsupported G4s from
[macos9lives.com](https://macos9lives.com/downloads-macos9) and install Mac OS 9 from there. Two things to know before:

- **Mac OS 9 only starts from a disk that has Mac OS 9's drivers on it.** If yours does not have them, putting them on erases the whole disk, Mac
  OS X too. Save your files first, and make a second partition for Mac OS X.
- **Keep the partition for Mac OS 9 under 190 GB.** With a larger one, vectrex's did not start.

Then exchange the ROM file:

1. **Make sure that you can start the PowerBook with Mac OS X,** from another disk or partition. If Mac OS 9 ever does not start, that is how
   you put the old file back.
2. In Mac OS 9, expand `MacOSROM_PowerBook5-1_cb2.bin` with StuffIt Expander, and put the new **Mac OS ROM** into a folder at the top of the Mac OS 9
   disk.
3. Start Mac OS X: hold Option at the startup sound, and choose its disk. Move the old **Mac OS ROM** out of the System Folder into another folder, and
   the new one in. No second ROM file may be in the System Folder, not even under another name. **Keep the old one.**
4. Restart, hold Option at the startup sound, and choose Mac OS 9. Then install the driver of your card.

**If you do not have Mac OS X on it,** exchange the file from another Mac, as vectrex did. Connect the two with a FireWire cable, and start the
PowerBook with the T key held down: its disk appears on the other Mac's desktop.

## Good to know

- **The card's icon:** vectrex's cards came up on the desktop as a gray card without a name. With FirmTek's driver installed the icon goes away,
  with RME's it stays. Both cards work that way.
- **SeriTek:** keep each disk on the same port of the card. On the other port, Silverlining warned that the disk might be damaged, but mounted it.
  A RAID enclosure with two disks locked up during long transfers. The one with a single SSD did not.
- **A message about an unknown USB device at each start** comes from the built-in Bluetooth module: it was gone when an owner took the module
  out. My [Bluetooth driver](https://github.com/UnexpectedBomb/MacOS9-Bluetooth) ended a similar message on a Power Mac G4. Nobody has reported yet
  whether it does so here.
- **Memory:** use 1.5 GB at most. With more, two bugs in Mac OS 9 itself can make it write into memory that is in use.
- **Heat:** vectrex writes that this PowerBook gets very hot, and that a lower processor speed in the energy saving settings helps a lot, but not
  whether that was in Mac OS 9 or in Mac OS X. The memory in the lower slot, the one next to the battery, had gone bad in vectrex's, and both
  systems froze.
- **Gigabit Ethernet:** the PowerBook5,4's ROM file might bring it here too, and it has the same changes for the PC Card slot. Nobody has tried it on
  this PowerBook. See [Other PowerBooks](Other-PowerBooks.md).

**Not tried:** starting Mac OS 9 from a disk on a PC Card.

**If a card does not work,** run [CardBusCompat](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus/blob/main/dist/CardBusCompat_v30.bin) with the card in the slot. It
changes nothing, and writes a file called `CardBus Compatibility Log` on the startup disk. Open an [issue](../../issues) and attach it.

## Where the file comes from

It is the file that vectrex and LarsG5 tested, `MacOSROM.albook-cb2` from [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus), only packed as a
`.bin` like the others here. That repository tells how the fault was found, and has the test program and the owners' logs. **DieHard** (macos9lives)
was the first to report that the slot was dead.
