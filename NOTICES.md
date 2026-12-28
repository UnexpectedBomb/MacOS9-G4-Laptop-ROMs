# Notices

This project's own code is under the MIT License, see [LICENSE](LICENSE). These parts are by others, or began with their work.

## iBook Sound and Trackpad Driver, by Bruno Castelló

`src/ibook-sound/fork/` began as version 1.0 of iBook Sound, from [MacOS9-Audio](https://github.com/brunocastello/MacOS9-Audio) at commit
584e992. `src/ibook-trackpad/fork/` began as version 1.1 of Trackpad Driver, from
[MacOS9-Trackpad](https://github.com/brunocastello/MacOS9-Trackpad) at commit d8f999d. A comment with the word `fork` marks what I changed. Both
are under this license, which is also in each of the two folders:

```text
MIT License

Copyright (c) 2026 Bruno Castelló

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## The PowerBook's sound, by samoflange

`src/rom/forth/sound-54.fth` has the values and the structure of samoflange's "PowerBook54 SOUND-test13 v8", published in
[topic 7880](https://forums.macos9lives.com/index.php?topic=7880.0) on macos9lives in September 2026. The file says what I changed.

## Not in this source

- **Mac OS ROM and Apple CPU Plugins** are Apple's. The files on the Releases page are Apple's, with the changes that this source makes. The ROM file
  that they start from was put together by darthnVader for the community of [Mac OS 9 Lives](https://macos9lives.com).
- **[tbxi](https://github.com/elliotnunn/tbxi)** and **[tbxi-patches](https://github.com/elliotnunn/tbxi-patches),** by Elliot Nunn. The builder runs them
  from your own copy. The NanoKernel's entry for the 7447A, in the PowerBook5,4's and the iBook's ROM files, comes from the second one.
- **The PC Card slot's changes** come from the scripts of [MacOS9-AlBook-CardBus](https://github.com/UnexpectedBomb/MacOS9-AlBook-CardBus), which the
  builder runs as well.

## References

These were read to learn how the hardware and Mac OS work. None of their code is here:

- **Linux:** `sound/aoa` and `keylargo.h` for the iBook's sound during a sleep, `drivers/input/mouse/appletouch.c` for the trackpad's reports,
  `pmac32-cpufreq.c` for the processor's speed switch, and `sungem_phy.c` for the Ethernet chip.
- **Apple's Darwin:** the driver of the same Ethernet chip in AppleGMACEthernet.
- **Apple's firmware:** the word `set-dfs-high`, whose code an owner published in 2005 on
  [NetBSD's port-macppc list](https://mail-index.netbsd.org/port-macppc/2005/01/19/0001.html).
- **[lofree-flow2-os9-driver](https://github.com/piperamirez/lofree-flow2-os9-driver)** and **[USBMIDI9](https://github.com/downwithbgp/USBMIDI9),** two
  drivers for Mac OS 9 whose structure Bruno Castelló followed in Trackpad Driver.
