#!/usr/bin/env python3
"""Patch Apple CPU Plugins 4.0.1 for a G4 with a 7447A that a patched Mac OS ROM shows to Mac OS 9 as a 7455, and
pack the result as a MacBinary II .bin.

    python3 patch-cpu-plugin-7447a.py "<path>/Apple CPU Plugins" <out.bin>

The input is Apple's file with its resource fork, on a Mac's disk (the fork is read through ..namedfork/rsrc; the data
fork is empty). This script carries no Apple bytes except the instruction words it checks.

What it changes. In the Core99 plug-in (the 'cpup' resource whose PEF code matches every word in SITES), the Gestalt
'cput' 0x111
(7455) case ORs 0xCFF into the flags word at globals+0xB90 (code 0x700C), or 0x1CFF when the
revision is at most 0x1FF (code 0x7028). Bit 1 of that word gates every L3CR access and bit 2 the
thermal unit: THRM1-3, with the wait loop that never ends where THRM does not work, and ICTC. A 7447A
has no L3 and no working THRM. The patch clears both bits in both constants:

  code 0x700C  ori r3,r8,0xCFF    ->  ori r3,r8,0xCF9
  code 0x7028  ori r5,r8,0x1CFF   ->  ori r5,r8,0x1CF9

Two bytes; the resource fork keeps its length. Through the boot script's cpu-version a 7447A passes as a 7455 and takes
this case. So would a real 7455, whose L3 the patched copy would stop saving at sleep: the patched copy is only for Macs
with a 7447A and a ROM made for them.

The .bin holds OUT_NAME, type 'cpup', creator 'MACS', and is written and checked with make-rom-bin.py, which has to be
beside this script: the header's CRC, both forks, and what Apple's own decoder makes of it. The dates in it are the
input's modification date, so two runs give the same bytes. Its Finder flags are hasCustomIcon (0x0400) and nothing else,
as on Apple's own copy: without the flag the Finder shows a plain document in place of the plug-in's icon (-16455).
"""

import hashlib, importlib.util, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_RSRC_MD5 = 'ea4317e22add043d3ef5c718154ffa97'     # Apple CPU Plugins 4.0.1
SRC_RSRC_LEN = 79889
OUT_NAME = b'Apple CPU Plugins 7447A'
HAS_CUSTOM_ICON = 0x0400                              # the Finder flag: use the icon family at -16455

# code offset -> (word expected in 4.0.1's Core99 plug-in, word written, or None to check only)
SITES = {
    0x6EAC: (0x2C1C0111, None),          # cmpwi  r28,0x111       the 7455 case
    0x6EB0: (0x41820154, None),          # beq    0x7004
    0x7004: (0x811F0B90, None),          # lwz    r8,0xB90(r31)   the flags word
    0x700C: (0x61030CFF, 0x61030CF9),    # ori    r3,r8,0xCFF
    0x7014: (0x71290F0F, None),          # andi.  r9,r9,0xF0F     the revision field
    0x7018: (0x288901FF, None),          # cmplwi cr1,r9,0x1FF
    0x7028: (0x61051CFF, 0x61051CF9),    # ori    r5,r8,0x1CFF
    0x4F64: (0x70E70002, None),          # andi.  r7,r7,2         L3 gate, cache routine 0x4C20
    0x6374: (0x70840004, None),          # andi.  r4,r4,4         THRM gate, routine 0x6370
    0x60CC: (0x70A50004, None),          # andi.  r5,r5,4         ICTC gate, routine 0x60C8
}


def die(msg):
    raise SystemExit('REFUSING: ' + msg)


def md5(b):
    return hashlib.md5(b).hexdigest()


def load_packer():
    spec = importlib.util.spec_from_file_location('make_rom_bin', os.path.join(HERE, 'make-rom-bin.py'))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def resources(rf):
    """[(type, id, data start, data length)] from a resource fork."""
    doff, moff, dlen, mlen = struct.unpack_from('>IIII', rf, 0)
    if doff + dlen > len(rf) or moff + mlen > len(rf):
        die('resource fork header out of range')
    tl_off = struct.unpack_from('>H', rf, moff + 24)[0]
    tl = moff + tl_off
    out = []
    for i in range(struct.unpack_from('>H', rf, tl)[0] + 1):
        rtype, cnt, ref_off = struct.unpack_from('>4sHH', rf, tl + 2 + 8 * i)
        for j in range(cnt + 1):
            rid, _name, attr_off, _h = struct.unpack_from('>hHII', rf, tl + ref_off + 12 * j)
            start = doff + (attr_off & 0xFFFFFF)
            ln = struct.unpack_from('>I', rf, start)[0]
            out.append((rtype, rid, start + 4, ln))
    return out


def pef_code(b):
    """(container offset, length) of the PEF's code section, or None."""
    if len(b) < 40 or b[:12] != b'Joy!peffpwpc':
        return None
    for i in range(struct.unpack_from('>H', b, 32)[0]):
        _n, _a, _t, _u, packed, coff, kind = struct.unpack_from('>iIIIIIB', b, 40 + 28 * i)
        if kind == 0:
            return coff, packed
    return None


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    src, out = sys.argv[1:]
    if not out.endswith('.bin'):
        die('the output must end in .bin')
    data = open(src, 'rb').read()
    rsrc = open(src + '/..namedfork/rsrc', 'rb').read()
    if data:
        die('the data fork is %d bytes; 4.0.1 has none' % len(data))
    if len(rsrc) != SRC_RSRC_LEN or md5(rsrc) != SRC_RSRC_MD5:
        die('resource fork %d bytes md5 %s is not that of Apple CPU Plugins 4.0.1 (%d, %s)'
            % (len(rsrc), md5(rsrc), SRC_RSRC_LEN, SRC_RSRC_MD5))

    hits = []
    for rtype, rid, start, ln in resources(rsrc):
        if rtype != b'cpup':
            continue
        code = pef_code(rsrc[start:start + ln])
        if not code:
            continue
        coff, clen = code
        base = start + coff
        if all(off + 4 <= clen and struct.unpack_from('>I', rsrc, base + off)[0] == want
               for off, (want, _new) in SITES.items()):
            hits.append((rid, base))
    if len(hits) != 1:
        die('expected exactly one cpup resource matching every site, found %d' % len(hits))
    rid, base = hits[0]

    patched = bytearray(rsrc)
    for off, (want, new) in SITES.items():
        if new is not None:
            struct.pack_into('>I', patched, base + off, new)
    patched = bytes(patched)
    changed = [i for i in range(len(rsrc)) if rsrc[i] != patched[i]]
    expect = [base + 0x700C + 3, base + 0x7028 + 3]
    if changed != expect:
        die('changed bytes %s, expected %s' % ([hex(c) for c in changed], [hex(c) for c in expect]))

    pk = load_packer()
    ftype, creator, flags = b'cpup', b'MACS', HAS_CUSTOM_ICON
    b = pk.macbinary2(OUT_NAME, ftype, creator, flags, b'', patched, int(os.stat(src).st_mtime) + pk.MAC_EPOCH)
    if pk.parse(b) != (OUT_NAME, ftype, creator, flags, b'', patched):
        die('the .bin does not read back')
    tmp = out + '.tmp'
    with open(tmp, 'wb') as f:
        f.write(b)
    note = "not checked with Apple's decoder (no Mac)"
    if sys.platform == 'darwin':
        probe, ad, ars, finfo = pk.apple_roundtrip(tmp, OUT_NAME)
        if probe != 0 or ad != b'' or ars != patched or finfo[:10] != ftype + creator + struct.pack('>H', flags):
            os.unlink(tmp)
            die("Apple's macbinary does not give the file back")
        note = "Apple's macbinary gives back the resource fork, the type and creator and the custom-icon flag"
    os.replace(tmp, out)

    print('input   %s' % src)
    print('  resource fork %d bytes, md5 %s (Apple CPU Plugins 4.0.1)' % (len(rsrc), md5(rsrc)))
    print('  Core99 plug-in: cpup id %d, PEF code section at fork offset %#x' % (rid, base))
    for off, (want, new) in sorted(SITES.items()):
        if new is not None:
            print('  code %#06x (fork %#07x): %08X -> %08X' % (off, base + off, want, new))
    print('output  %s: %d bytes, md5 %s' % (out, len(b), md5(b)))
    print('  "%s", type cpup, creator MACS, Finder flags %04X (custom icon)' % (OUT_NAME.decode(), flags))
    print('  resource fork %d bytes, md5 %s; changed bytes at %s'
          % (len(patched), md5(patched), ', '.join(hex(c) for c in changed)))
    print('  ' + note)


if __name__ == '__main__':
    main()
