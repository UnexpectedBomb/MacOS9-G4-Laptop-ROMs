#!/usr/bin/env python3
"""Package a Mac OS ROM as a MacBinary II .bin, the form in which a file with two forks travels to a classic Mac whole.

    python3 make-rom-bin.py <rom.hqx> <out.bin>

Run it with a Python that has Elliot Nunn's tbxi, whose BinHex reader it uses.

StuffIt Expander in OS 9 turns the .bin back into "Mac OS ROM" with both forks, type 'tbxi' and creator 'chrp'.
Open Firmware boots the file of type tbxi in the blessed System Folder, so the type is not cosmetic.

The script refuses to write unless the ROM's adler32 trailer, its BinHex CRCs and its type/creator check. It
writes MacBinary II itself: the header's CRC is
CRC-16/XMODEM over its first 124 bytes (binascii.crc_hqx), and both dates are the .hqx's modification time, so
two runs give the same bytes. (Retro68's Rez writes a header CRC that strict decoders reject; this one checks.)
Then it verifies what it wrote: it re-reads the header and both forks, and on a Mac it has Apple's own decoder,
`macbinary probe` and `macbinary decode`, unpack it, and compares the data fork, the resource fork and the
type/creator byte for byte.
"""

import binascii, hashlib, os, re, struct, subprocess, sys, tempfile, zlib

ROM_NAME = b'Mac OS ROM'
MAC_EPOCH = 2082844800                                   # seconds from 1904-01-01 to 1970-01-01


def die(msg):
    raise SystemExit('REFUSING: ' + msg)


def md5(b):
    return hashlib.md5(b).hexdigest()


def as_bytes(s):
    return s.encode('latin-1') if isinstance(s, str) else bytes(s)


def decode_hqx(p):
    """(data, rsrc, type, creator, flags), by tbxi's BinHex reader; close() checks the resource CRC."""
    from tbxi import binhex
    with open(p, 'rb') as f:
        hb = binhex.HexBin(f)
        fi = hb.FInfo
        ftype, creator, flags = as_bytes(fi.Type), as_bytes(fi.Creator), int(fi.Flags)
        data = hb.read()
        rsrc = hb.read_rsrc()
        hb.close()
    return data, rsrc, ftype, creator, flags


def trailer_ok(data):
    """Does the checksum at the end of the data fork, which Open Firmware tests at every start, fit the rest?"""
    m = re.fullmatch(rb'\r\\ h# ([0-9A-F]{8})', data[-14:])
    return bool(m) and int(m.group(1), 16) == zlib.adler32(data[:-14])


def pad128(b):
    return b + bytes(-len(b) % 128)


def macbinary2(name, ftype, creator, flags, data, rsrc, when):
    h = bytearray(128)
    h[1] = len(name)
    h[2:2 + len(name)] = name
    h[65:69], h[69:73] = ftype, creator
    h[73] = flags >> 8                                    # Finder flags, high byte
    struct.pack_into('>II', h, 83, len(data), len(rsrc))
    struct.pack_into('>II', h, 91, when, when)            # creation and modification dates
    h[101] = flags & 0xFF                                 # Finder flags, low byte (MacBinary II)
    h[122], h[123] = 129, 129                             # written by MacBinary II; needs MacBinary II to read
    struct.pack_into('>H', h, 124, binascii.crc_hqx(bytes(h[:124]), 0))
    return bytes(h) + pad128(data) + pad128(rsrc)


def parse(b):
    h = b[:128]
    if h[0] != 0 or h[74] != 0 or h[82] != 0:
        die('header bytes 0/74/82 not zero')
    if (h[122], h[123]) != (129, 129):
        die('header version bytes %d/%d' % (h[122], h[123]))
    if struct.unpack_from('>H', h, 124)[0] != binascii.crc_hqx(h[:124], 0):
        die('header CRC does not check')
    n = h[1]
    dl, rl = struct.unpack_from('>II', h, 83)
    d0 = 128
    r0 = d0 + dl + (-dl % 128)
    if len(b) != r0 + rl + (-rl % 128):
        die('file length %d does not match its forks' % len(b))
    return h[2:2 + n], h[65:69], h[69:73], (h[73] << 8) | h[101], b[d0:d0 + dl], b[r0:r0 + rl]


def apple_roundtrip(path, name=ROM_NAME):
    """Apple's own decoder: (probe status, data, rsrc, Finder Info)."""
    probe = subprocess.run(['macbinary', 'probe', path], capture_output=True, text=True).returncode
    tmp = tempfile.mkdtemp(prefix='rombin-')
    r = subprocess.run(['macbinary', 'decode', '-C', tmp, path], capture_output=True, text=True)
    if r.returncode != 0:
        die('macbinary decode failed (%d): %s' % (r.returncode, r.stderr.strip()))
    f = os.path.join(tmp, name.decode())
    if not os.path.exists(f):
        die('macbinary decode wrote %r, not %r' % (os.listdir(tmp), name.decode()))
    data = open(f, 'rb').read()
    rsrc = open(f + '/..namedfork/rsrc', 'rb').read()
    fi = subprocess.run(['xattr', '-px', 'com.apple.FinderInfo', f], capture_output=True, text=True)
    finfo = bytes.fromhex(fi.stdout.replace(' ', '').replace('\n', '')) if fi.returncode == 0 else b''
    subprocess.run(['rm', '-rf', tmp])
    return probe, data, rsrc, finfo


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    hqx, out = sys.argv[1:]
    if not out.endswith('.bin'):
        die('the output must end in .bin')
    data, rsrc, ftype, creator, flags = decode_hqx(hqx)     # close() inside checks the BinHex CRCs
    if (ftype, creator) != (b'tbxi', b'chrp'):
        die('type/creator %r/%r, not tbxi/chrp' % (ftype, creator))
    if not trailer_ok(data):
        die('adler32 trailer of %s does not check' % hqx)
    if not rsrc:
        die('no resource fork')

    when = int(os.path.getmtime(hqx)) + MAC_EPOCH
    b = macbinary2(ROM_NAME, ftype, creator, flags, data, rsrc, when)

    # ---- verify the file as written
    name, t, c, fl, d, rs = parse(b)
    if (name, t, c, fl) != (ROM_NAME, ftype, creator, flags) or d != data or rs != rsrc:
        die('the .bin does not carry the ROM as read')

    tmp = out + '.tmp'
    with open(tmp, 'wb') as fh:
        fh.write(b)

    # ---- verify Apple's decoder takes it and gives back both forks and the type/creator
    if sys.platform == 'darwin':
        probe, ad, ars, afi = apple_roundtrip(tmp)
        if probe != 0:
            os.unlink(tmp)
            die('macbinary probe does not take it (%d)' % probe)
        if ad != data or ars != rsrc or afi[:8] != ftype + creator:
            os.unlink(tmp)
            die('macbinary decode gave back a different file')
        applenote = "Apple's macbinary: probe takes it; decode gives back the data fork, resource fork and type/creator"
    else:
        applenote = "Apple's macbinary check skipped (not a Mac)"

    os.replace(tmp, out)
    bb = open(out, 'rb').read()
    print('%s  %s' % (md5(bb), out))
    print('  MacBinary II, %d bytes; holds "%s"' % (len(bb), ROM_NAME.decode()))
    print('  data %d bytes md5 %s (adler32 trailer OK)' % (len(data), md5(data)))
    print('  rsrc %d bytes md5 %s' % (len(rsrc), md5(rsrc)))
    print('  type %s creator %s flags %04x' % (ftype.decode(), creator.decode(), flags))
    print('  ' + applenote)


if __name__ == '__main__':
    main()
