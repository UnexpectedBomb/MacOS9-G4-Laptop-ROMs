# Building the ROM files, the CPU plugin and the iBook's extensions

Everything on the Releases page can be made again from this source. Apple's files are not here: you need the community's ROM file and Apple's
CPU plugin from your own copy of Mac OS 9.

[The ROM files](#the-rom-files) | [The CPU plugin](#the-cpu-plugin) | [The iBook's extensions](#the-ibooks-extensions) |
[Reproducing the release](#reproducing-the-release) | [Source](#source) | [Reading the comments](#reading-the-comments)

## The ROM files

You need a Mac (the ROM file has two forks), Python 3, and these three repositories in one folder, side by side:

```bash
git clone https://github.com/UnexpectedBomb/MacOS9-G4-Laptop-ROMs
git clone https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus
git clone https://github.com/elliotnunn/tbxi-patches
```

And two Python packages: [tbxi](https://github.com/elliotnunn/tbxi), Elliot Nunn's program that takes a ROM file apart and puts it together again,
and capstone, a disassembler. The release was made with tbxi 0.13 and capstone 5.0.9.

```bash
cd MacOS9-G4-Laptop-ROMs
python3 -m venv build/python
build/python/bin/pip install tbxi capstone
```

**The file to start from** is the **Mac OS ROM** that the disc for unsupported G4s from
[macos9lives.com](https://macos9lives.com/downloads-macos9) installs, made by darthnVader. Its data fork has 2,796,822 bytes and the md5
`9dfbd3d5e43706ae44dfde03dd4ad6a0`, its resource fork 616,301 bytes and `391fd65a8a77b584290282a0a727d6fc`. Copy it to a disk of your Mac in a
way that keeps both forks. The commands below call it `$BASE`:

```bash
BASE="/path/to/Mac OS ROM"
```

The PowerBook5,4's:

```bash
build/python/bin/python3 src/rom/build-laptop-rom.py "$BASE" r3s4fdgk build/PowerBook5-4.hqx \
    --cpu --dfs --cardbus --nk --nonap --nosel12 --gmac --dfscall \
    --forth=src/rom/forth/sound-54.fth --forth=src/rom/forth/backlight-54.fth --forth=src/rom/forth/pmu-nospeed-54.fth
build/python/bin/python3 src/rom/make-rom-bin.py build/PowerBook5-4.hqx build/PowerBook5-4.bin
```

The iBook's:

```bash
build/python/bin/python3 src/rom/build-laptop-rom.py "$BASE" r6 build/iBook6-7.hqx --dfscall --nk --nonap --nosel12 \
    --forth=src/rom/forth/cpu-7447a-pb67.fth --forth=src/rom/forth/i2s-screamer-pb67.fth --forth=src/rom/forth/dfs-high-pb67.fth \
    --forth=src/rom/forth/pmu-nospeed-pb67.fth --forth=src/rom/forth/backlight-pb67.fth
build/python/bin/python3 src/rom/make-rom-bin.py build/iBook6-7.hqx build/iBook6-7.bin
```

The PowerBook5,1's:

```bash
build/python/bin/python3 src/rom/build-laptop-rom.py "$BASE" cb2 build/PowerBook5-1.hqx --cardbus
build/python/bin/python3 src/rom/make-rom-bin.py build/PowerBook5-1.hqx build/PowerBook5-1.bin
```

Each takes a few seconds. The builder takes its own result apart again and compares every file in it with the original. It stops if anything
differs that the chosen changes do not own.

| option | what it changes |
|---|---|
| `--cpu`, `cpu-7447a-pb67.fth` | the startup script: the processor is shown to Mac OS 9 as a 7455 |
| `--dfs`, `dfs-high-pb67.fth` | the startup script: full speed, with the firmware's own `set-dfs-high` |
| `sound-54.fth` | the startup script: the PowerBook5,4's sound chip, described for Mac OS 9's own driver |
| `i2s-screamer-pb67.fth` | the startup script: keeps Apple's sound driver away from the iBook's sound chip |
| `backlight-54.fth`, `backlight-pb67.fth` | the startup script: the brightness goes to the ATI display driver |
| `pmu-nospeed-54.fth`, `pmu-nospeed-pb67.fth` | the startup script: Mac OS 9 does not try to change the processor's speed by itself |
| `--nk --nonap --nosel12` | the NanoKernel: an entry for the 7447A in its table of processors. The entry is Elliot Nunn's; the two other options leave out the rest of that patch and set Apple's own way of idling |
| `--dfscall` | the NanoKernel: call 113, for CPU Speed |
| `--gmac` | Apple's Ethernet driver: the Marvell 88E1111 |
| `--cardbus` | the three changes for the PC Card slot |

Each Forth file (`.fth`) begins with why it is needed and where its values come from. **To make a ROM file for another PowerBook,** copy the PowerBook5,4's
Forth files, change the model name in them, and check every value against that PowerBook's firmware first.
[Other PowerBooks](Other-PowerBooks.md) says what is known about each.

## The CPU plugin

```bash
python3 src/rom/patch-cpu-plugin-7447a.py "/path/to/Apple CPU Plugins" build/AppleCPUPlugins_7447A.bin
```

The original is **Apple CPU Plugins** 4.0.1 from System Folder > Extensions > Multiprocessing of Mac OS 9.2.2. Its resource fork has 79,889 bytes and the
md5 `ea4317e22add043d3ef5c718154ffa97`, and the script refuses any other file.

## The iBook's extensions

You need:

- A Mac running macOS with Apple's command line tools, and [Retro68](https://github.com/autc04/Retro68) built for **both** targets,
  PowerPC and 68K. The scripts expect the source in `~/Retro68` and the build in `~/Retro68-build`, the PowerPC compiler in `toolchain/`
  and the 68K one in `toolchain-m68k/`. Retro68 puts both into `toolchain/`, so give that folder its second name once:
  `ln -s toolchain ~/Retro68-build/toolchain-m68k`. The release was built with GCC 12.2.0 from Retro68's commit 83b9c8d2c5.
  Retro68 of December 2026 has GCC 16.1, which I have not tried.
- With Homebrew's Boost 1.90 that commit stops at once, because Boost has no separate `system` library any more. Take the word
  `system` out of the line `find_package(Boost COMPONENTS ...)` in the `CMakeLists.txt` of Retro68's `ConvertObj`, `PEFTools`,
  `ResourceFiles` and `Rez`.
- Apple's Universal Interfaces 3.4, put into Retro68 before it is built (Retro68's README says how). The interfaces that come
  with Retro68 lack some of the headers used here, such as `NameRegistry.h`, `DriverServices.h` and `USB.h`.
- CMake 3.13 or later, and Python 3.

```bash
src/ibook-sound/build-sound.sh
```

```bash
src/ibook-trackpad/build-trackpad.sh
```

The results are `src/ibook-sound/build/normal/iBook Sound.bin` and `src/ibook-trackpad/build/normal/Trackpad Driver.bin`, two MacBinary files to copy to
the iBook and expand with StuffIt Expander. Each script first runs its tests on your Mac, with a model of the iBook's hardware and of Mac OS 9:

- **iBook Sound:** the steps of a sleep and a wake, and `irq-audit.py`, which follows every call from the routines that run at interrupt level
  and names each one that must not be made there.
- **Trackpad Driver:** Bruno Castelló's own test of the pointer's movement, the same kind of audit, and what happens when the trackpad or its pointer
  is lost, over many sleeps. To see that the tests would notice a fault, they also plant more than a hundred mistakes in the driver, one by one.

## Reproducing the release

| release file | bytes | md5 |
|---|---|---|
| `MacOSROM_PowerBook5-4_r3s4fdgk.bin` | 3,413,504 | `b751344a1eab8aa3d539eb39940843d1` |
| `MacOSROM_iBook_PowerBook6-7_r6.bin` | 3,413,376 | `681470526a706d81e8ef29c98698adea` |
| `MacOSROM_PowerBook5-1_cb2.bin` | 3,413,376 | `d3eb794755abda87f98569943552e578` |
| `AppleCPUPlugins_7447A.bin` | 80,128 | `83598611b67bb91a0cbca4ac041d63d9` |
| `iBookSound_1.1.bin` | 94,848 | `7b8d65544d56a7e3c6acf16ffc51e1a5` |
| `TrackpadDriver_1.2.2.bin` | 92,928 | `83fa7d662a640b328acea445d3ef2b49` |

Yours have other md5s, and differ in these things only:

- **The ROM files and the CPU plugin:** the dates in the MacBinary header, and that header's checksum. The contents are the same:

  | | data fork | resource fork |
  |---|---|---|
  | the PowerBook5,4's ROM file | 2,796,934 bytes, `95207fc166b91083c765065534874fcd` | 616,301 bytes, `a81923eb776781f9332275138cec3942` |
  | the iBook's ROM file | 2,796,918 bytes, `189c8be8d13069224eefc7bd4ff46954` | 616,301 bytes, `91dc38a0f3e0d49b7e7ade380d9c1aee` |
  | the PowerBook5,1's ROM file | 2,796,838 bytes, `22ad577f9e8c02defc0a3eed91485660` | 616,301 bytes, `8a4846ecf853d2bbe457a84b838f5fba` |
  | the CPU plugin | empty | 79,889 bytes, `2c5e46f8d8a751f50fa59a2ca575abb1` |

- **The two extensions:** the date and time of the build, in the program and in the MacBinary header. In iBook Sound also the paths of two source
  files of Retro68's C library, `dtoa.c` and `mprec.c`, which the compiler leaves in the program. In the release, the name of the account they were
  built under is replaced by a neutral word of the same length.

## Source

| file | what it is |
|---|---|
| `src/rom/build-laptop-rom.py` | makes a ROM file |
| `src/rom/forth/` | the parts of the ROM files' startup scripts, in Forth. Those with `pb67` in the name are the iBook's |
| `src/rom/make-rom-bin.py` | packs a ROM file as a MacBinary file |
| `src/rom/patch-cpu-plugin-7447a.py` | makes Apple CPU Plugins 7447A |
| `src/ibook-sound/fork/` | iBook Sound: Bruno Castelló's version 1.0 with my changes, which are marked `fork` |
| `src/ibook-sound/fork/extension/sleepwake.h` | its sleep and wake |
| `src/ibook-sound/fork/extension/soundlog.h` | its log |
| `src/ibook-trackpad/fork/` | Trackpad Driver: Bruno's version 1.1 with my changes, which are marked `fork` |
| `src/ibook-trackpad/fork/driver/tplog.h` | its log |
| `src/ibook-trackpad/test/emulator/` | the driver built for an ordinary USB mouse, for tests in the emulator QEMU |
| `scripts/` | the build's helpers and checks |

## Reading the comments

- **"The AlBook"** is the PowerBook5,4. **"albook-cb2"** is the PowerBook5,1's ROM file, under its name in
  [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus).
- **Names such as r1, r3s4fdgk and r6** are steps of the ROM files. Each letter of the PowerBook5,4's stands for a change that was added.
- **Numbered runs,** such as "run 41", are tests on my laptops, whose logs I keep to myself.
- **R3xx CPU Probe, AlBook Probe, Sound Tree and Sleep Check** are small test programs of mine that are not published.
- **[measured]** means seen in a log, **[read]** seen in code or a document, and **[inferred]** concluded from those.
