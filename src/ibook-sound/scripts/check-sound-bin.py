#!/usr/bin/env python3
"""check-sound-bin.py -- the iBook Sound fork's build checks (build-sound.sh). Read-only. Exit 0 only if all hold.

    check-sound-bin.py --pef iBookSound.pef
    check-sound-bin.py --bin "iBook Sound.bin" [--upstream upstream/iBookSound-1.0.bin] --pef iBookSound.pef --name NAME

--pef alone: the PEF's main entry is set and points at a routine descriptor (0xAAFE, Mixed Mode's trap word, first).
The Component Manager calls main as a universal procedure pointer; Bruno's first extension, whose main was the
PowerPC function itself, hung the start-up (the note in output.c, TN 1004). Main is MainRD only because of -eMainRD.

--bin: the MacBinary file
  * is named NAME, type 'thng', creator 'iBkS', with hasCustomIcon set and a valid MacBinary II CRC;
  * its 'PPCc' 128 is the PEF given, byte for byte;
  * with --upstream, Bruno's 1.0 release: holds every resource of that release, each byte for byte the same, except
    'PPCc' 128 (the code) and 'vers' 1 (the version); and no resource the release does not hold.
"""
import argparse
import binascii
import struct
import sys

KEEP_OURS = {(b"PPCc", 128), (b"vers", 1)}


def fail(msg):
    print("FATAL: " + msg)
    sys.exit(1)


def macbinary(raw):
    if len(raw) < 128 or raw[0] != 0 or raw[74] != 0 or raw[82] != 0:
        fail("not a MacBinary file")
    if binascii.crc_hqx(bytes(raw[:124]), 0) != struct.unpack(">H", raw[124:126])[0]:
        fail("the MacBinary II CRC does not verify")
    name = raw[2:2 + raw[1]].decode("mac-roman")
    ftype, creator = raw[65:69], raw[69:73]
    dlen, rlen = struct.unpack(">II", raw[83:91])
    start = 128 + (dlen + 127) // 128 * 128
    return name, ftype, creator, raw[73], raw[start:start + rlen]


def resources(fork):
    doff, moff, _dl, ml = struct.unpack(">IIII", fork[:16])
    m = fork[moff:moff + ml]
    tl = struct.unpack(">H", m[24:26])[0]
    nl = struct.unpack(">H", m[26:28])[0]
    out = {}
    for i in range(struct.unpack(">h", m[tl:tl + 2])[0] + 1):
        t, n, ro = struct.unpack(">4shH", m[tl + 2 + 8 * i:tl + 10 + 8 * i])
        for j in range(n + 1):
            rid, no, w = struct.unpack(">hhI", m[tl + ro + 12 * j:tl + ro + 12 * j + 8])
            at = doff + (w & 0xFFFFFF)
            data = fork[at + 4:at + 4 + struct.unpack(">I", fork[at:at + 4])[0]]
            name = b"" if no == -1 else m[nl + no + 1:nl + no + 1 + m[nl + no]]
            out[(t, rid)] = (data, name, w >> 24)
    return out


def check_pef(path):
    p = open(path, "rb").read()
    if p[:8] != b"Joy!peff" or p[8:12] != b"pwpc":
        fail("%s is not a PowerPC PEF" % path)
    count = struct.unpack(">H", p[32:34])[0]
    secs = [struct.unpack(">iIIIIIBBBB", p[40 + 28 * i:68 + 28 * i]) for i in range(count)]
    loader = [s for s in secs if s[6] == 4]
    if len(loader) != 1:
        fail("the PEF has %d loader sections" % len(loader))
    lo = loader[0][5]
    main_sec, main_off = struct.unpack(">iI", p[lo:lo + 8])
    if main_sec < 0 or main_sec >= count:
        fail("the PEF has no main entry (section %d)" % main_sec)
    sec = secs[main_sec]
    if sec[6] != 1:
        fail("main is in section %d of kind %d, not unpacked data (the routine descriptor)" % (main_sec, sec[6]))
    word = struct.unpack(">H", p[sec[5] + main_off:sec[5] + main_off + 2])[0]
    if word != 0xAAFE:
        fail("main (section %d + 0x%X) begins 0x%04X, not a routine descriptor's 0xAAFE" % (main_sec, main_off, word))
    print("  [ok] the PEF's main is a routine descriptor (section %d + 0x%X begins 0xAAFE)" % (main_sec, main_off))
    return p


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pef", required=True)
    ap.add_argument("--bin")
    ap.add_argument("--upstream")
    ap.add_argument("--name")
    a = ap.parse_args()
    pef = check_pef(a.pef)
    if not a.bin:
        return
    name, ftype, creator, flags_hi, fork = macbinary(open(a.bin, "rb").read())
    if name != a.name:
        fail("the MacBinary name is %r, not %r" % (name, a.name))
    if ftype != b"thng" or creator != b"iBkS":
        fail("type/creator %r/%r, not thng/iBkS" % (ftype, creator))
    if not flags_hi & 0x04:
        fail("hasCustomIcon is not set")
    ours = resources(fork)
    if (b"PPCc", 128) not in ours or ours[(b"PPCc", 128)][0] != pef:
        fail("'PPCc' 128 is not the PEF given")
    print("  [ok] %r: thng/iBkS, hasCustomIcon, CRC good; 'PPCc' 128 is the PEF, %d bytes" % (name, len(pef)))
    if not a.upstream:
        return
    _n, _t, _c, _f, ufork = macbinary(open(a.upstream, "rb").read())
    theirs = resources(ufork)
    for key in sorted(set(theirs) | set(ours)):
        if key in KEEP_OURS:
            if key not in ours:
                fail("%s %d is missing" % (key[0].decode(), key[1]))
            continue
        if key not in ours:
            fail("%s %d of Bruno's 1.0 is missing" % (key[0].decode(), key[1]))
        if key not in theirs:
            fail("%s %d is not in Bruno's 1.0" % (key[0].decode(), key[1]))
        if ours[key] != theirs[key]:
            fail("%s %d differs from Bruno's 1.0 (data, name or attributes)" % (key[0].decode(), key[1]))
    if ours[(b"PPCc", 128)][2] != theirs[(b"PPCc", 128)][2]:
        fail("'PPCc' 128's attributes (0x%02X) are not those of Bruno's 1.0 (0x%02X)"
             % (ours[(b"PPCc", 128)][2], theirs[(b"PPCc", 128)][2]))
    print("  [ok] all %d resources are those of Bruno's 1.0, byte for byte, but the code and 'vers' 1" % len(ours))


main()
