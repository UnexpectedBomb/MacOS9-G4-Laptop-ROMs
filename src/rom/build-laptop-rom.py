#!/usr/bin/env python3
"""Build the Mac OS ROM of the 15-inch aluminum PowerBook G4 (PowerBook5,4) or, with the Forth blocks written for it,
that of the 14-inch iBook G4 of mid 2005 (PowerBook6,7).

    python3 THIS_SCRIPT <base-ROM> <tag> <out.hqx> [features] [--forth=FILE ...]

Run it with a Python that has Elliot Nunn's tbxi (it is called as `python -m tbxi`) and, for --dfscall, capstone.
<base-ROM> is a raw "Mac OS ROM" that still has its resource fork, or a .hqx.
--forth=FILE inserts one more Forth block (forth/*.fth), after those of --cpu and --dfs, in the order given.

Three things it looks for by itself; an environment variable of the same name can point elsewhere:
    FORTH_DIR        the Forth blocks of --cpu and --dfs: the forth folder beside this script
    CARDBUS_SCRIPTS  for --cardbus: the scripts folder of MacOS9-AlBook-CardBus, cloned beside this repository
    ELN_MACMINI      for --nk: macmini.py of Elliot Nunn's tbxi-patches, cloned beside this repository

FEATURES (composable; each was added and tested as a step of its own):
    --cpu        boot script: cpu-version 80010201 on PowerBook5,4 only (forth/cpu-7447a.fth).
                 Replaces the hand-entered nvramrc spoof, so use-nvramrc? can go back to false
                 and Mac OS X boots again.
    --nk         NanoKernel: Elliot Nunn's two 7447A patches, applied by running macmini.py itself on
                 the NanoKernel file alone (the tool is used, its code is not copied). One gives
                 PVR 0x8003 a processor-table entry, the other stops the CPU plugin hanging when
                 it asks a 7447A for its temperature.
    --nonap      with --nk only: put back Apple's own idle byte for PVR 0x8003 (CpuSpecificByte1
                 0x03, where macmini.py writes 0x23), so the NanoKernel's idle call (PwrIdle) never
                 puts the 7447A into NAP. The processor flags and the MPCpuPlugin patch stay. The
                 byte is read only by PwrIdle (NKPowerCalls.s). Run 8 hung at the end of start-up
                 with r3s3 and Apple CPU Plugins back; this is the one-byte test of the NAP that
                 r3s3 is the first ROM to allow.
    --nosel12    with --nk only: drop the second patch, the MPCpuPlugin one. Its MPDispatchTable entry
                 goes back to the base's and its 40 appended bytes go, so every selector-12 call
                 reaches the registered CPU plug-in again. That patch answers ALL of selector 12 on
                 PVR 0x8003 with -13013, and selector 12 is also the only way into Apple CPU Plugins'
                 own CPU sleep save (4.0.1 Core99, code 0x51FC, called from 0xBC4 and 0xE80). The
                 processor table bytes stay. Meant to pair with the copy of the plug-in that
                 patch-cpu-plugin-7447a.py makes, which keeps the plug-in out of the THRM loop that
                 this patch was written to avoid.
    --dfs        boot script: Apple's own set-dfs-high, so the CPU runs at full clock
                 (forth/dfs-high.fth).
    --cardbus    the three albook-cb2 CardBus gates, by the usb2-ehci scripts that built the
                 shipped, field-proven MacOSROM.albook-cb2.hqx (parcel, ti1210 whitelist,
                 ProductInfo bit).
    --gmac       the GMAC Ethernet driver (Parcels.src/gmac_lanLib.pef, md5 e401835d): five words
                 that file the AlBook's Marvell 88E1111 (PHY ID 2 = 0x0CC1, masked 0x0CC0) in the
                 driver's own Marvell class, and power a Marvell PHY down the way the driver powers
                 the LXT971 down (BMCR 0x0800). Run 41 measured the PHY at 1000 full and the MAC in
                 MII half duplex, because the driver has no class for 0x0CC0. Apple's Darwin driver
                 names this chip "88E1111 - rev 1 - no patch
                 required" and drives it with its 88E1011 code. Code offsets (the PEF's code
                 section): 0x1208, 0x1234, 0x1238, 0x123C, 0x2FAC; the table GMAC_WORDS below.
    --dfscall    NanoKernel: MP call 113 sets or reads the 7447A's DFS bit (HID1 bit 9, divide the
                 clock by two), for the CPU Speed control panel. HID1 is a supervisor register, and
                 all Mac OS code runs in user mode (a user-mode mtspr is System Error 7). Call 113 is
                 one of five slots (109-113) whose MPCallTable entry is MPCallBad, the -4 (unimpErr)
                 handler, in v2.28 and in QEMU's v2.27. The ROM's glue has an `li r0,113; sc` stub, so
                 the new code acts only when r4 carries 'DFS!' (0x44465321); any other r4 goes on to
                 MPCallBad, as before. In: r3 = 0 read, 1 full speed (DFS clear), 2 half (DFS set).
                 Out: r3 = 0 and r4 = HID1 read back; or r3 = -50 (bad op) or -2 (PVR not 0x8003),
                 with r4 = PVR. The write is Linux's low_choose_7447a_dfs: sync; mtspr; isync; sync,
                 run with MSR[EE] = 0 as all kernel code is. 26 instructions appended to the
                 NanoKernel; one table word repointed. The voltage GPIO stays the caller's (it is MMIO,
                 open to user mode): raise it 1 ms before going to full speed, lower it after half.

THE RULES THIS FOLLOWS, each one paid for on this project:
  * Build through tbxi only. It recomputes the boot script's adler32 trailer; a stale trailer
    stops a stock script, and darthnVader's base only survives one because its script has clear
    where Apple's has abort.
  * .hqx output only: it carries the resource fork, which holds the System Enabler.
  * Add NOTHING to the resource fork. No vers (1) stamp (it stops the machine booting).
    The build tag lives in the file name.
  * Temp file + rename for every edit; never open(original, 'w').
  * Verify by dumping the output back and diffing EVERY file against the base's dump. Only the
    files the chosen features own may differ, and each feature's bytes must be found in place.
"""
import hashlib, importlib.util, os, re, shutil, struct, subprocess, sys, tempfile, zlib
from os import path

HERE = path.dirname(path.abspath(__file__))
UP = path.dirname(HERE)
TOP = path.dirname(UP)


def first_found(env, *places):
    """What the environment variable names, else the first of the places that exists, else the last one."""
    return os.environ.get(env) or next((p for p in places if path.exists(p)), places[-1])


FORTH_DIR = first_found('FORTH_DIR', path.join(HERE, 'forth'), path.join(UP, 'forth'))
NEXT = path.dirname(TOP)                                    # clones beside this repository
CARDBUS_SCRIPTS = first_found('CARDBUS_SCRIPTS', path.join(TOP, 'usb2-ehci', 'scripts'),
                              path.join(NEXT, 'MacOS9-AlBook-CardBus', 'scripts'))
ELN_MACMINI = first_found('ELN_MACMINI', path.join(TOP, 'rom-tools', 'upstream', 'tbxi-patches', 'macmini.py'),
                          path.join(NEXT, 'tbxi-patches', 'macmini.py'))

MARKER = 'supports-bootinfo'                  # insert after this line: past the checksum test,
# before all memory work. Two comments mark the place in the ROM's boot script; the name in them is the PowerBook5,4's,
# the first laptop this was written for, and it stays in the iBook's ROM too, so that a build equals the tested file.
TAG_BEGIN = '\\ ---- albook54 patch ----'
TAG_END = '\\ ---- end albook54 patch ----'

NK_REL = path.join('Parcels.src', 'MacROM.src', 'NanoKernel-v02.28')
CARDBUS_FILES = {
    path.join('Parcels.src', 'Parcelfile'),
    path.join('Parcels.src', 'ti1210-1.0d1.pef'),
    path.join('Parcels.src', 'MacROM.src', 'Mac68KROM.src', 'MainCode'),
    path.join('Parcels.src', 'MacROM.src', 'Mac68KROM'),        # the blob: rebuilt, new checksum
}
# Whole-image products that change whenever anything inside them does. They are checked by the
# re-dump succeeding and by the component files above, not byte-for-byte.
DERIVED = {'Parcels', path.join('Parcels.src', 'MacROM')}

# --gmac: the GMAC driver's PHY class switch (code+0x11C8 masks MII register 3 with 0xFFF0) and its
# power-down (code+0x2E2C). Each row: code offset, the word there now, the word put there, what it does.
GMAC_REL = path.join('Parcels.src', 'gmac_lanLib.pef')
GMAC_MD5 = 'e401835d7e858758d8d2752506d6da0e'
GMAC_WORDS = [
    # 0x1208 is where an ID between 0x0C60 and 0x6050 that no row matched gave up (b 0x12B4, no
    # class): 0x0CC0 is one. It now goes to 0x1234, three words that were dead code (lis r30,0;
    # ori r29,r30,0xFFFF; cmpw r3,r29, whose beq and b both went to 0x12B4; r29 and r30 are set
    # again before any use after 0x12B4). IDs above 0x6050 that no row matched reached 0x1234
    # already (QEMU's BCM5201, 0x6210, is one): they meet the same compare and leave by 0x123C.
    (0x1208, 0x480000AC, 0x4800002C, 'b 0x12B4 -> b 0x1234'),
    (0x1234, 0x3FC00000, 0x2C030CC0, 'lis r30,0 -> cmpwi r3,0x0CC0'),
    (0x1238, 0x63DDFFFF, 0x41820070, 'ori r29,r30,0xFFFF -> beq 0x12A8 (class |= 0x400, Marvell)'),
    (0x123C, 0x7C03E800, 0x48000078, 'cmpw r3,r29 -> b 0x12B4 (no class, as before)'),
    # Power-down, mode 0: class 0x200 (the LXT971) writes BMCR 0x0800 (power down) and stops there;
    # every class not named (Marvell included) wrote the BCM5201's 0x1B &= ~0x08 and 0x1E = 0x08.
    # On the 88E1111, 0x1B bits 3-0 are HWCFG_MODE (run 41 read 0xF), so that write would change the
    # interface mode at the next reset. Testing 0x600 sends Marvell down the LXT path, the write
    # Apple's Darwin stopPHY makes for Marvell and Linux's generic_suspend makes for every PHY.
    (0x2FAC, 0x552405AD, 0x71240600, 'rlwinm. r4,r9,0,22,22 (class 0x200) -> andi. r4,r9,0x600'),
]


def die(msg):
    raise SystemExit('REFUSING TO BUILD: ' + msg)


def load_module(name, filename):
    spec = importlib.util.spec_from_file_location(name, filename)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tbxi(*args, quiet=True):
    r = subprocess.run([sys.executable, '-m', 'tbxi'] + list(args),
                       stdout=subprocess.DEVNULL if quiet else None)
    return r.returncode == 0


def decode_hqx(p):
    """(data fork, resource fork) of a .hqx, by tbxi's own BinHex reader."""
    from tbxi import binhex
    with open(p, 'rb') as f:
        hb = binhex.HexBin(f)
        data = hb.read()
        rsrc = hb.read_rsrc()
    return data, rsrc


def trailer_ok(data):
    m = re.fullmatch(rb'\r\\ h# ([0-9A-F]{8})', data[-14:])
    return bool(m) and int(m.group(1), 16) == zlib.adler32(data[:-14])


def md5(b):
    return hashlib.md5(b).hexdigest()


# ---------------------------------------------------------------- boot script

def forth_lines(fname):
    """Executable Forth only: comment-only and blank lines dropped (they bloat a script the firmware
    parses at every boot and are where non-ASCII hides), then anything non-ASCII REFUSED."""
    raw = open(fname, 'rb').read().replace(b'\r\n', b'\n').replace(b'\r', b'\n')
    keep = [l.rstrip() for l in raw.split(b'\n') if l.strip() and not l.lstrip().startswith(b'\\')]
    for l in keep:
        if any(c > 0x7E or (c < 0x20 and c != 0x09) for c in l):
            die('non-ASCII or control byte in %s: %r' % (fname, l))
        if re.search(rb'h#\s+[0-9A-Fa-f]+\s+constant', l):
            die('%s: "h# <hex> constant" is rewritten by tbxi\'s bootinfo builder' % fname)
        # The script sits inside the bootinfo's markup (<BOOT-SCRIPT>), and Apple's own lines write
        # r> as r&gt;, so the firmware unescapes entities there. A raw < > or & would be read as markup.
        if re.search(rb'[<>]|&(?!(?:lt|gt|amp);)', l):
            die('%s: raw "<", ">" or "&" in %r; write &lt; &gt; &amp; as Apple\'s script does'
                % (fname, l))
    if not keep:
        die('%s has no executable lines' % fname)
    return keep


def patch_bootscript(dump, forth_files):
    p = path.join(dump, 'Bootscript')
    raw = open(p, 'rb').read()
    if TAG_BEGIN.encode() in raw:
        die('Bootscript already carries an albook54 patch; start from a clean base')
    nl = b'\r' if raw.count(b'\r') > raw.count(b'\n') else b'\n'     # tbxi dump normalises to LF
    lines = raw.split(nl)
    hits = [i for i, l in enumerate(lines) if MARKER.encode() in l]
    if len(hits) != 1:
        die('expected exactly one %r line in the Bootscript, found %d' % (MARKER, len(hits)))
    block = [TAG_BEGIN.encode()]
    for f in forth_files:
        block += forth_lines(f)
    block.append(TAG_END.encode())
    out = lines[:hits[0] + 1] + block + lines[hits[0] + 1:]
    tmp = p + '.tmp'
    with open(tmp, 'wb') as fh:
        fh.write(nl.join(out))
    os.replace(tmp, p)
    return block


# ---------------------------------------------------------------- NanoKernel

def patch_nanokernel(dump, work, nonap=False, nosel12=False):
    """Run Elliot Nunn's macmini.py on a directory holding ONLY the NanoKernel, so only its two NK
    patches can apply (it also edits Bootscript, Parcelfile and cicn_-20020 when it finds them).
    Its functions return the input unchanged on failure and only print 'patch failed', so the
    printout is checked, and then the bytes. With nonap, the one idle byte it sets for PVR 0x8003
    goes back to the base's own value (see --nonap). With nosel12, its MPCpuPlugin patch is taken
    back out (see --nosel12)."""
    if not path.isfile(ELN_MACMINI):
        die('Elliot Nunn\'s macmini.py is not at %s: get tbxi-patches and set ELN_MACMINI to its macmini.py'
            % ELN_MACMINI)
    src = path.join(dump, NK_REL)
    if not path.isfile(src):
        die('%s is not in this dump (the patch is written against NanoKernel v2.28)' % NK_REL)
    before = open(src, 'rb').read()
    d = path.join(work, 'nk-only')
    os.mkdir(d)
    shutil.copy(src, d)
    r = subprocess.run([sys.executable, path.basename(ELN_MACMINI), d, '-o', d],
                       cwd=path.dirname(ELN_MACMINI), capture_output=True, text=True)
    out = r.stdout + r.stderr
    if r.returncode != 0 or 'patch failed' in out:
        die('macmini.py did not patch the NanoKernel:\n' + out)
    for need in ('NK PowerCall table patch: location @', 'NK MPCpuPlugin patch: new MPCpuPlugin @'):
        if need not in out:
            die('macmini.py printout lacks %r:\n%s' % (need, out))
    after = open(path.join(d, path.basename(src)), 'rb').read()
    tbl = int(re.search(r'table patch: location @ (0x[0-9a-f]+)', out).group(1), 16)
    newfn = int(re.search(r'new MPCpuPlugin @ (0x[0-9a-f]+)', out).group(1), 16)
    if newfn != len(before) or len(after) != len(before) + 40:
        die('NanoKernel grew from %d to %d, expected +40 at %#x' % (len(before), len(after), newfn))
    changed = [i for i in range(len(before)) if before[i] != after[i]]
    # PVR 0x8003 = table index 19: HID0 select byte, flags long (low byte), plus <=4 bytes of the
    # MPDispatchTable entry for kMPCPUPlugin.
    exp = {tbl + 19, tbl + 64 + 4 * 19 + 3}
    if not exp.issubset(changed) or len(changed) > len(exp) + 4:
        die('unexpected NanoKernel byte changes at %s' % [hex(c) for c in changed])
    if after[tbl + 19] != 0x23 or after[tbl + 64 + 4 * 19:tbl + 64 + 4 * 20] != b'\0\0\0\x1f':
        die('the PVR 0x8003 table entry is not what macmini.py is documented to write')
    if nonap:
        # CpuSpecificByte1: PwrIdle takes (byte >> 4) & 3 for argument 1 (0 = no state, 2 = NAP)
        # and (byte >> 6) & 3 for argument 0. Apple's 0x03 gives no state for either, as r2s3 has.
        if before[tbl + 19] != 0x03:
            die('the base NanoKernel\'s PVR 0x8003 idle byte is %#04x, not Apple\'s 0x03'
                % before[tbl + 19])
        after = after[:tbl + 19] + before[tbl + 19:tbl + 20] + after[tbl + 20:]
        left = [i for i in range(len(before)) if before[i] != after[i]]
        if tbl + 19 in left or left != [c for c in changed if c != tbl + 19]:
            die('--nonap changed more than the one idle byte: %s' % [hex(c) for c in left])
        out += '\n--nonap: PVR 0x8003 idle byte at %#x put back to 0x03 (macmini.py wrote 0x23)' % (tbl + 19)
    if nosel12:
        # The MPCpuPlugin patch is the kMPCPUPlugin MPDispatchTable word (the changed bytes outside
        # the table entry) pointed at the 40 bytes it appends. Restore the word, drop the bytes.
        table = {tbl + 19, tbl + 64 + 4 * 19 + 3}
        disp = [c for c in changed if c not in table]
        if not disp or len(disp) > 4 or (max(disp) & ~3) != (min(disp) & ~3):
            die('--nosel12: the dispatch-entry changes are not within one word: %s'
                % [hex(c) for c in disp])
        b = bytearray(after[:len(before)])
        for c in disp:
            b[c] = before[c]
        after = bytes(b)
        left = [i for i in range(len(before)) if before[i] != after[i]]
        if len(after) != len(before) or not left or not set(left) <= table:
            die('--nosel12 left changes outside the PVR 0x8003 table entry: %s'
                % [hex(c) for c in left])
        if nonap and left != [tbl + 64 + 4 * 19 + 3]:
            die('--nonap --nosel12 should leave only the flags byte changed: %s'
                % [hex(c) for c in left])
        out += ('\n--nosel12: MPCpuPlugin dispatch word at %#x put back and the 40 appended bytes '
                'dropped; left changed: %s' % (min(disp) & ~3, ', '.join(hex(c) for c in left)))
    tmp = src + '.tmp'
    with open(tmp, 'wb') as fh:
        fh.write(after)
    os.replace(tmp, src)
    return out.strip().splitlines(), md5(before), md5(after)


# ---------------------------------------------------------------- NanoKernel: the DFS call

DFS_CALL = 113                  # MP call number (see --dfscall)
DFS_MAGIC = 0x44465321          # 'DFS!' in r4, or the call is MPCallBad as before
DFS_PVR = 0x8003                # MPC7447A: HID1 bit 9 (0x00400000) divides the core clock by two
DFS_SLOTS = range(109, 114)     # the MPCallBad slots of v2.27 and v2.28; all five must still be free
MP_CALLS = 134                  # MaxMPCallCount: kcMPDispatch's `cmplwi r15,134`
SPR_PVR, SPR_HID1 = 287, 1009
R3, R4, R16, CR7 = 3, 4, 16, 7


def ppc_w(nk, o):
    return struct.unpack('>I', nk[o:o + 4])[0]


def _d_form(op, rt, ra, imm):
    return (op << 26) | (rt << 21) | (ra << 16) | (imm & 0xFFFF)


def _spr(spr):
    return ((spr & 0x1F) << 5) | ((spr >> 5) & 0x1F)


def _bc(bo, bi, at, target):
    d = target - at
    if not (-0x8000 <= d < 0x8000) or d % 4:
        die('bc from %#x cannot reach %#x' % (at, target))
    return (16 << 26) | (bo << 21) | (bi << 16) | (d & 0xFFFC)


def _b(at, target):
    d = target - at
    if not (-0x2000000 <= d < 0x2000000) or d % 4:
        die('b from %#x cannot reach %#x' % (at, target))
    return (18 << 26) | (d & 0x03FFFFFC)


def _branch_target(w, at):
    """Target of an unconditional relative b (opcode 18, AA = LK = 0), else None."""
    if (w >> 26) != 18 or (w & 3):
        return None
    d = w & 0x03FFFFFC
    return at + (d - 0x04000000 if d & 0x02000000 else d)


def nk_mp_layout(nk):
    """kcMPDispatch's MPCallTable and the four MP return helpers the DFS call branches to, found by
    their bytes as ELN's NKMPCalls.s lays them out, refusing on any surprise."""
    hits = [o for o in range(0, len(nk) - 4, 4) if ppc_w(nk, o) == 0x4800021C]  # b MPCallTableEnd
    if len(hits) != 1:
        die('expected one "b MPCallTableEnd" (48 00 02 1C) in the NanoKernel, found %d' % len(hits))
    tbl = hits[0] + 4
    disp = tbl + 4 * MP_CALLS
    if tbl >> 16:
        die('MPCallTable at %#x: the dispatcher\'s lis/ori pair is only checked below 0x10000' % tbl)
    expect = [(0x1C, 0x280F0000 | MP_CALLS, 'cmplwi r15,134'),
              (0x20, 0x51EE157A, 'rlwimi r14,r15,2,21,29'),
              (0x24, 0x3E000000, 'lis r16,0'),
              (0x28, 0x62100000 | tbl, 'ori r16,r16,MPCallTable'),
              (0x2C, 0x7DF0702E, 'lwzx r15,r16,r14'),
              (0x30, 0x7DEF7214, 'add r15,r15,r14'),
              (0x34, 0x7DE803A6, 'mtlr r15'),
              (0x38, 0x4D800020, 'bltlr'),
              (0x3C, 0x3860FFFC, 'li r3,-4 (MPCallBad)')]
    for off, word, what in expect:
        if ppc_w(nk, disp + off) != word:
            die('kcMPDispatch+%#x reads %08X, expected %08X (%s)'
                % (off, ppc_w(nk, disp + off), word, what))
    bad = disp + 0x3C
    common = _branch_target(ppc_w(nk, bad + 4), bad + 4)
    if common is None or ppc_w(nk, common) != 0x4D4A5242:                # crset 10
        die('MPCallBad does not branch to CommonMPCallReturnPath (crset 10)')

    def helper(li_word):
        return [o for o in range(0, len(nk) - 8, 4)
                if ppc_w(nk, o) == li_word and _branch_target(ppc_w(nk, o + 4), o + 4) == common]
    zero = [o for o in helper(0x38600000) if o > bad]                     # li r3,0 ; b Common
    param = helper(0x3860FFCE)                                            # li r3,-50 ; b Common
    if not zero or len(param) != 1:
        die('ReturnZeroFromMPCall (%s) or ReturnParamErrFromMPCall (%s) not found once'
            % ([hex(o) for o in zero], [hex(o) for o in param]))
    target = [(ppc_w(nk, tbl + 4 * n) + 4 * n) & 0xFFFFFFFF for n in range(MP_CALLS)]
    free = [n for n in range(MP_CALLS) if target[n] == bad]
    if free != list(DFS_SLOTS):
        die('MPCallTable entries at MPCallBad are %s, expected %s' % (free, list(DFS_SLOTS)))
    return dict(table=tbl, dispatch=disp, bad=bad, common=common, zero=zero[0], param=param[0])


# capstone's reading of each word, the check that the encoder wrote what the listing says
DFS_LISTING = [
    ('lis', 'r16, 0x4446'), ('ori', 'r16, r16, 0x5321'),          # r16 = 'DFS!'
    ('cmplw', 'cr7, r4, r16'), ('beq', 'cr7, @magic'),
    ('b', '@bad'),                                                # not ours: unimpErr, as before
    ('mfpvr', 'r4'),                                              # @magic
    ('cmplwi', 'cr7, r3, 2'), ('ble', 'cr7, @op'),                # unsigned: op 0..2 only
    ('b', '@param'),                                              # -50, r4 = PVR
    ('srwi', 'r16, r4, 0x10'),                                    # @op
    ('cmplwi', 'cr7, r16, 0x8003'), ('beq', 'cr7, @7447a'),
    ('li', 'r3, -2'), ('b', '@common'),                           # no DFS on this CPU, r4 = PVR
    ('mfspr', 'r16, 0x3f1'),                                      # @7447a: HID1
    ('cmplwi', 'cr7, r3, 1'), ('blt', 'cr7, @done'),              # op 0: read only
    ('rlwinm', 'r16, r16, 0, 0xa, 8'),                            # DFS (bit 9) clear
    ('beq', 'cr7, @write'),                                       # op 1: full speed
    ('oris', 'r16, r16, 0x40'),                                   # op 2: DFS set, half speed
    ('sync', ''), ('mtspr', '0x3f1, r16'), ('isync', ''), ('sync', ''),   # @write
    ('mfspr', 'r4, 0x3f1'),                                       # @done: r4 = HID1 read back
    ('b', '@zero'),                                               # r3 = 0
]


def dfscall_code(at, lay):
    """The handler's words for address `at`, and its labels."""
    lab = {}
    seq = []                                                      # (label, fn(pc) -> word)

    def e(fn, label=None):
        seq.append((label, fn))
    e(lambda pc: _d_form(15, R16, 0, DFS_MAGIC >> 16))                          # lis
    e(lambda pc: _d_form(24, R16, R16, DFS_MAGIC & 0xFFFF))                     # ori
    e(lambda pc: (31 << 26) | (CR7 << 23) | (R4 << 16) | (R16 << 11) | (32 << 1))  # cmplw
    e(lambda pc: _bc(12, 4 * CR7 + 2, pc, lab['magic']))                        # beq cr7
    e(lambda pc: _b(pc, lay['bad']))
    e(lambda pc: (31 << 26) | (R4 << 21) | (_spr(SPR_PVR) << 11) | (339 << 1), 'magic')
    e(lambda pc: (10 << 26) | (CR7 << 23) | (R3 << 16) | 2)                     # cmplwi
    e(lambda pc: _bc(4, 4 * CR7 + 1, pc, lab['op']))                            # ble cr7
    e(lambda pc: _b(pc, lay['param']))
    e(lambda pc: (21 << 26) | (R4 << 21) | (R16 << 16) | (16 << 11) | (16 << 6) | (31 << 1), 'op')
    e(lambda pc: (10 << 26) | (CR7 << 23) | (R16 << 16) | DFS_PVR)              # cmplwi
    e(lambda pc: _bc(12, 4 * CR7 + 2, pc, lab['7447a']))                        # beq cr7
    e(lambda pc: _d_form(14, R3, 0, -2))                                        # li r3,-2
    e(lambda pc: _b(pc, lay['common']))
    e(lambda pc: (31 << 26) | (R16 << 21) | (_spr(SPR_HID1) << 11) | (339 << 1), '7447a')
    e(lambda pc: (10 << 26) | (CR7 << 23) | (R3 << 16) | 1)                     # cmplwi
    e(lambda pc: _bc(12, 4 * CR7 + 0, pc, lab['done']))                         # blt cr7
    e(lambda pc: (21 << 26) | (R16 << 21) | (R16 << 16) | (0 << 11) | (10 << 6) | (8 << 1))
    e(lambda pc: _bc(12, 4 * CR7 + 2, pc, lab['write']))                        # beq cr7
    e(lambda pc: _d_form(25, R16, R16, 0x0040))                                 # oris
    e(lambda pc: 0x7C0004AC, 'write')                                           # sync
    e(lambda pc: (31 << 26) | (R16 << 21) | (_spr(SPR_HID1) << 11) | (467 << 1))  # mtspr
    e(lambda pc: 0x4C00012C)                                                    # isync
    e(lambda pc: 0x7C0004AC)                                                    # sync
    e(lambda pc: (31 << 26) | (R4 << 21) | (_spr(SPR_HID1) << 11) | (339 << 1), 'done')
    e(lambda pc: _b(pc, lay['zero']))
    for i, (label, _fn) in enumerate(seq):
        if label:
            lab[label] = at + 4 * i
    return [fn(at + 4 * i) for i, (_l, fn) in enumerate(seq)], lab


def dfscall_check(nk, lay, at):
    """Disassemble the handler at `at` with capstone and compare it, word by word, with DFS_LISTING
    (labels resolved); check the table entry points at it. Returns the listing lines."""
    try:
        from capstone import Cs, CS_ARCH_PPC, CS_MODE_32, CS_MODE_BIG_ENDIAN
    except ImportError:
        die('--dfscall needs capstone in this Python')
    _w, lab = dfscall_code(at, lay)
    names = dict(lay)
    names.update(lab)
    n = len(DFS_LISTING)
    if len(nk) < at + 4 * n:
        die('the NanoKernel ends before the DFS call\'s %d words at %#x' % (n, at))
    ins = list(Cs(CS_ARCH_PPC, CS_MODE_32 | CS_MODE_BIG_ENDIAN).disasm(nk[at:at + 4 * n], at))
    if len(ins) != n:
        die('capstone decoded %d of the DFS call\'s %d words' % (len(ins), n))
    lines = []
    for i, (mn, ops) in zip(ins, DFS_LISTING):
        want = re.sub(r'@(\w+)', lambda m: hex(names[m.group(1)]), ops)
        if (i.mnemonic, i.op_str) != (mn, want):
            die('DFS call word at %#x reads "%s %s", expected "%s %s"'
                % (i.address, i.mnemonic, i.op_str, mn, want))
        lines.append('%#07x  %08X  %-7s %s' % (i.address, ppc_w(nk, i.address), mn, i.op_str))
    entry = ppc_w(nk, lay['table'] + 4 * DFS_CALL)
    if (entry + 4 * DFS_CALL) & 0xFFFFFFFF != at:
        die('MPCallTable entry %d is %08X: it does not reach the DFS call at %#x' % (DFS_CALL, entry, at))
    return lines


def dfscall_patch(nk):
    """(new NanoKernel bytes, listing lines). Appends the handler at the file's end and repoints
    MPCallTable entry 113; nothing else may change. Also used by the QEMU test, on QEMU's v2.27."""
    lay = nk_mp_layout(nk)
    at = len(nk)
    if at % 4:
        die('the NanoKernel is %d bytes, not a whole number of words' % at)
    words, _lab = dfscall_code(at, lay)
    slot = lay['table'] + 4 * DFS_CALL
    out = bytearray(nk)
    out[slot:slot + 4] = struct.pack('>I', (at - 4 * DFS_CALL) & 0xFFFFFFFF)
    out += b''.join(struct.pack('>I', w) for w in words)
    out = bytes(out)
    changed = [i for i in range(len(nk)) if nk[i] != out[i]]
    if not changed or not set(changed) <= set(range(slot, slot + 4)):
        die('--dfscall changed bytes outside table entry %d: %s' % (DFS_CALL, [hex(c) for c in changed]))
    lines = dfscall_check(out, lay, at)
    head = ['MPCallTable %#x, MPCallBad %#x, ReturnZero %#x, ReturnParamErr %#x, CommonReturn %#x'
            % (lay['table'], lay['bad'], lay['zero'], lay['param'], lay['common']),
            'entry %d at %#x: %08X -> %08X (MPCallBad -> %#x)'
            % (DFS_CALL, slot, ppc_w(nk, slot), ppc_w(out, slot), at)]
    return out, head + lines


def patch_dfscall(dump):
    p = path.join(dump, NK_REL)
    if not path.isfile(p):
        die('%s is not in this dump (the DFS call is written against NanoKernel v2.28)' % NK_REL)
    before = open(p, 'rb').read()
    after, lines = dfscall_patch(before)
    tmp = p + '.tmp'
    with open(tmp, 'wb') as fh:
        fh.write(after)
    os.replace(tmp, p)
    return lines, md5(before), md5(after)


# ---------------------------------------------------------------- CardBus

def patch_cardbus(dump):
    """The albook-cb2 recipe, by the scripts that built it. They refuse loudly on any surprise."""
    for f in ('build-cardbus-rom.py', 'build-productinfo-rom.py'):
        if not path.isfile(path.join(CARDBUS_SCRIPTS, f)):
            die('%s is not in %s: get MacOS9-AlBook-CardBus and set CARDBUS_SCRIPTS to its scripts folder'
                % (f, CARDBUS_SCRIPTS))
    cb = load_module('build_cardbus_rom', path.join(CARDBUS_SCRIPTS, 'build-cardbus-rom.py'))
    pi = load_module('build_productinfo_rom', path.join(CARDBUS_SCRIPTS, 'build-productinfo-rom.py'))
    cb.patch_parcelfile(dump)                       # gate 1: ac50 parcel re-keyed on cardbus-bridge
    cb.patch_driver(dump)                           # gate 2: ti1210 ac1e -> ac56
    pi.patch_maincode(dump, pi.GATE_BIT)            # gate 3: ProductInfo extValid1 |= 0x00020000
    return cb, pi


# ---------------------------------------------------------------- GMAC

def gmac_code_offset(pef):
    """The file offset of the PEF's code section: section 0 must be code (kind 0), not packed, and
    long enough to hold every word GMAC_WORDS names."""
    import struct
    if pef[:12] != b'Joy!peffpwpc':
        die('gmac_lanLib.pef is not a PowerPC PEF container')
    n = struct.unpack('>H', pef[32:34])[0]
    if n < 1:
        die('gmac_lanLib.pef has no sections')
    _name, _addr, total, unpacked, packed, coff = struct.unpack('>iIIIII', pef[40:64])
    kind = pef[64]
    if kind != 0 or unpacked != packed or total < unpacked:
        die('gmac_lanLib.pef section 0 is kind %d (unpacked %#x, packed %#x): expected plain code'
            % (kind, unpacked, packed))
    if max(w[0] for w in GMAC_WORDS) + 4 > unpacked:
        die('gmac_lanLib.pef code section is only %#x bytes' % unpacked)
    return coff


def patch_gmac(dump):
    """Five words in the GMAC driver, each checked against the word it replaces first."""
    import struct
    p = path.join(dump, GMAC_REL)
    if not path.isfile(p):
        die('%s is not in this dump' % GMAC_REL)
    before = open(p, 'rb').read()
    if md5(before) != GMAC_MD5:
        die('%s has md5 %s; the patch is written against %s only' % (GMAC_REL, md5(before), GMAC_MD5))
    coff = gmac_code_offset(before)
    b = bytearray(before)
    lines = []
    for off, old, new, what in GMAC_WORDS:
        have = struct.unpack('>I', b[coff + off:coff + off + 4])[0]
        if have != old:
            die('gmac_lanLib code+%#x holds %08X, expected %08X' % (off, have, old))
        b[coff + off:coff + off + 4] = struct.pack('>I', new)
        lines.append('code+%#06x  %08X -> %08X  %s' % (off, old, new, what))
    after = bytes(b)
    changed = [i for i in range(len(before)) if before[i] != after[i]]
    allowed = {coff + off + k for off, _o, _n, _w in GMAC_WORDS for k in range(4)}
    if not changed or not set(changed) <= allowed:
        die('--gmac changed bytes outside its five words: %s' % [hex(c) for c in changed])
    tmp = p + '.tmp'
    with open(tmp, 'wb') as fh:
        fh.write(after)
    os.replace(tmp, p)
    return lines, md5(before), md5(after)


def gmac_check(vfile):
    """The five words, read back out of a re-dumped artefact; every other byte as in the base."""
    import struct
    v = open(vfile, 'rb').read()
    coff = gmac_code_offset(v)
    for off, _old, new, _what in GMAC_WORDS:
        have = struct.unpack('>I', v[coff + off:coff + off + 4])[0]
        if have != new:
            die('--gmac: code+%#x reads %08X after the build, not %08X' % (off, have, new))
    return md5(v)


# ---------------------------------------------------------------- main

def tree(root):
    out = {}
    for dp, dn, fn in os.walk(root):
        for f in fn:
            full = path.join(dp, f)
            out[path.relpath(full, root)] = full
    return out


def main():
    args = sys.argv[1:]
    feats = {a for a in args if a in ('--cpu', '--nk', '--nonap', '--nosel12', '--dfs', '--cardbus', '--gmac',
                                      '--dfscall')}
    extra = [a.split('=', 1)[1] for a in args if a.startswith('--forth=')]
    pos = [a for a in args if not a.startswith('--')]
    unknown = [a for a in args if a.startswith('--') and a not in feats and not a.startswith('--forth=')]
    if len(pos) != 3 or unknown:
        raise SystemExit(__doc__ + ('\nunknown option(s): %s' % unknown if unknown else ''))
    base, tag, out = pos
    if not out.lower().endswith('.hqx'):
        die('output must end in .hqx (the fork-safe format)')
    if not (feats or extra):
        die('no features chosen (for a no-op round trip, run tbxi dump + build by hand)')
    if '--nonap' in feats and '--nk' not in feats:
        die('--nonap edits the --nk NanoKernel; give --nk too')
    if '--nosel12' in feats and '--nk' not in feats:
        die('--nosel12 edits the --nk NanoKernel; give --nk too')

    forth_files = []
    if '--cpu' in feats:
        forth_files.append(path.join(FORTH_DIR, 'cpu-7447a.fth'))
    if '--dfs' in feats:
        forth_files.append(path.join(FORTH_DIR, 'dfs-high.fth'))
    forth_files += [path.abspath(f) for f in extra]
    for f in forth_files:
        if not path.isfile(f):
            die('no such Forth file: %s' % f)

    work = tempfile.mkdtemp(prefix='laptop-rom-')
    try:
        bdump, odump = path.join(work, 'base'), path.join(work, 'out')
        print('1. dumping the base ROM %s ...' % base)
        if not tbxi('dump', '-o', bdump, base):
            die('tbxi could not dump the base ROM')
        if not path.isfile(path.join(bdump, 'SysEnabler.rdump')):
            die('no SysEnabler.rdump: the base arrived WITHOUT ITS RESOURCE FORK. On macOS the fork '
                'is an xattr (ditto can drop it, xattr -c destroys it); re-copy via ..namedfork/rsrc')
        shutil.copytree(bdump, odump)

        owned = set()
        if forth_files:
            print('2. boot script: inserting %s after the %r line ...'
                  % (', '.join(path.basename(f) for f in forth_files), MARKER))
            block = patch_bootscript(odump, forth_files)
            for l in block:
                print('   | ' + l.decode('ascii'))
            owned.add('Bootscript')
        if '--nk' in feats:
            print('3. NanoKernel: Elliot Nunn\'s 7447A patches (macmini.py, NK file only) ...')
            lines, m0, m1 = patch_nanokernel(odump, work, nonap='--nonap' in feats,
                                             nosel12='--nosel12' in feats)
            for l in lines:
                print('   ' + l)
            print('   NanoKernel md5 %s -> %s' % (m0, m1))
            owned.add(NK_REL)
        if '--dfscall' in feats:
            print('3b. NanoKernel: MP call %d, the 7447A DFS bit (HID1 bit 9) ...' % DFS_CALL)
            lines, m0, m1 = patch_dfscall(odump)
            for l in lines:
                print('   ' + l)
            print('   NanoKernel md5 %s -> %s' % (m0, m1))
            owned.add(NK_REL)
        if '--cardbus' in feats:
            print('4. CardBus: the three albook-cb2 gates ...')
            patch_cardbus(odump)
            owned |= CARDBUS_FILES
        if '--gmac' in feats:
            print('4b. GMAC: the Marvell 88E1111 in the Marvell class, and its power-down ...')
            lines, m0, m1 = patch_gmac(odump)
            for l in lines:
                print('   ' + l)
            print('   gmac_lanLib.pef md5 %s -> %s' % (m0, m1))
            owned.add(GMAC_REL)
        print('5. NOT stamping a vers resource. Tag %r lives in the file name only.' % tag)

        print('6. building %s ...' % out)
        if not tbxi('build', '-o', out, odump, quiet=False):
            die('tbxi build FAILED')

        # ---------------------------------------------------------- verify the artefact itself
        print('\nverifying the built file by dumping it back ...')
        vdump = path.join(work, 'verify')
        if not tbxi('dump', '-o', vdump, out):
            die('the built .hqx could not be dumped back -- do NOT boot it')
        bt, vt = tree(bdump), tree(vdump)
        if set(bt) != set(vt):
            die('the dump trees differ in file set: +%s -%s'
                % (sorted(set(vt) - set(bt)), sorted(set(bt) - set(vt))))
        diff = sorted(k for k in bt if open(bt[k], 'rb').read() != open(vt[k], 'rb').read())
        stray = [k for k in diff if k not in owned and k not in DERIVED]
        if stray:
            die('files changed that no chosen feature owns: %s' % stray)
        missing = [k for k in owned if k not in diff]
        if missing:
            die('a chosen feature did not change its file (silently discarded?): %s' % missing)
        if 'SysEnabler.rdump' in diff or 'SysEnabler' in diff:
            die('the System Enabler or the resource fork changed')

        # each feature's bytes, read back out of the re-dumped artefact
        if forth_files:
            vb = open(vt['Bootscript'], 'rb').read()
            for f in forth_files:
                for l in forth_lines(f):
                    if l not in vb:
                        die('Forth line missing after build: %r' % l)
        if '--nk' in feats or '--dfscall' in feats:
            vnk = open(vt[NK_REL], 'rb').read()
            if vnk != open(path.join(odump, NK_REL), 'rb').read():
                die('the patched NanoKernel did not survive the build')
        if '--dfscall' in feats:
            # Read the call back out of the re-dumped kernel: the table entry and every word, by
            # capstone. The layout comes from the BASE kernel (--nk does not move the table or the
            # helpers; in the patched kernel entry 113 no longer points at MPCallBad).
            vlay = nk_mp_layout(open(bt[NK_REL], 'rb').read())
            at = len(vnk) - 4 * len(DFS_LISTING)
            dfscall_check(vnk, vlay, at)
            print('  NanoKernel        DFS call read back at %#x (%d words); md5 %s'
                  % (at, len(DFS_LISTING), md5(vnk)))
        if '--cardbus' in feats:
            vp = open(vt[path.join('Parcels.src', 'Parcelfile')], encoding='mac-roman').read()
            if 'a=cardbus-bridge b=cardbus' not in vp or 'a=pci104c,ac50' in vp:
                die('CardBus gate 1 did not survive the build')
            vd = open(vt[path.join('Parcels.src', 'ti1210-1.0d1.pef')], 'rb').read()
            if vd.count(b'\x38\x80\xac\x56') != 1 or vd.count(b'\x38\x80\xac\x1e'):
                die('CardBus gate 2 did not survive the build')
            mc = open(vt[path.join('Parcels.src', 'MacROM.src', 'Mac68KROM.src', 'MainCode')], 'rb').read()
            if mc[0x1D90:0x1D94] != bytes.fromhex('61000010') or \
               mc[0x1DA2:0x1DB0] != bytes.fromhex('00ac00020000002821cc0dd84e75'):
                die('CardBus gate 3 did not survive the build')
        if '--gmac' in feats:
            vg = gmac_check(vt[GMAC_REL])
            if open(vt[GMAC_REL], 'rb').read() != open(path.join(odump, GMAC_REL), 'rb').read():
                die('the patched gmac_lanLib.pef did not survive the build (re-dumped md5 %s)' % vg)
            print('  gmac_lanLib.pef   five words read back; md5 %s' % vg)

        data, rsrc = decode_hqx(out)
        if not trailer_ok(data):
            die('the adler32 trailer of the built data fork does not verify')
        print('  file set          identical to the base dump')
        print('  changed           %s' % ', '.join(diff))
        print('  resource fork     System Enabler and SysEnabler.rdump identical to the base')
        print('  adler32 trailer   verifies (%s)' % data[-8:].decode())
        print('  data fork         %d bytes, md5 %s' % (len(data), md5(data)))
        print('  resource fork     %d bytes, md5 %s' % (len(rsrc), md5(rsrc)))
        print('  .hqx              md5 %s' % md5(open(out, 'rb').read()))
        print('\ndone: %s  [%s]' % (out, ' '.join(sorted(feats) + ['--forth=' + path.basename(f) for f in extra])))
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
