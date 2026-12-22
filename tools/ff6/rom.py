"""rom.py: the two reference ROMs, pinned by SHA-1, and HiROM addressing."""
import hashlib, os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILD = os.path.join(ROOT, 'build', 'ff6')
VERSIONS = {
    'us': ('Final Fantasy III (USA) (Rev 1).sfc', '057ada1c641e3e0b3ca34e6e4f4eb1b05a87143a'),
    'jp': ('Final Fantasy VI (Japan).sfc', '1c6a6dd90d3463f4532202199885a2c0e9a485f6'),
}


def path(ver):
    return os.path.join(ROOT, 'references', VERSIONS[ver][0])


def load(ver):
    d = open(path(ver), 'rb').read()
    if hashlib.sha1(d).hexdigest() != VERSIONS[ver][1]:
        raise SystemExit('rom.py: %s is not the pinned dump' % path(ver))
    return d


# The cutscene program: packed at C2:686C, unpacked to $7E:5000 and run
# there. Its code is mapped as if it were ROM, in a bank of its own after the
# cartridge's last: $F0:5000 on.
CUT_ROM, CUT_RUN, CUT_BANK = 0x02686C, 0x7E5000, 0x300000


def image(ver):
    """The ROM with the unpacked cutscene program laid after it."""
    import lz
    d = load(ver)
    c = lz.unpack(d, CUT_ROM)
    return d + bytes(0x5000) + c + bytes(0x10000 - 0x5000 - len(c))


def off(addr):
    """Offset in image() of a CPU address (HiROM, 3 MB), or None."""
    b, a = addr >> 16, addr & 0xFFFF
    if b == 0x7E and 0x5000 <= a < 0x7D00 or b == 0xF0:
        return CUT_BANK | a
    if 0xC0 <= b <= 0xEF:
        return ((b - 0xC0) << 16) | a
    if (b < 0x40 or 0x80 <= b < 0xC0) and a >= 0x8000 and (b & 0x3F) < 0x30:
        return ((b & 0x3F) << 16) | a
    return None


def addr(o):
    return 0xC00000 + o
