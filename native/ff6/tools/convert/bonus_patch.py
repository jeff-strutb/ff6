"""bonus_patch.py: the bonus content of the game's Game Boy Advance version, from the player's copy of the patch that
brings it to the US cartridge (FFVI SNES Advance 1.8.2, its Regular edition). The patch is looked for in references/,
in its zip as it comes or on its own; without it the game is the original.
"""
import glob
import os
import struct
import zipfile
import zlib

from .cartridge import ROOT, Cartridge

PATCHED_CRC = 0x5F2A451D
PATCHED_SIZE = 4 * 1024 * 1024
MAGIC, CHECKS = b'BPS1', 12             # what a patch begins with, and the bytes of the three checks it ends with
SOURCE_READ, TARGET_READ, SOURCE_COPY = 0, 1, 2


def apply(patch, source):
    """A BPS patch's result: commands with a length each, for bytes that stay, new ones, or copies of either file."""
    at = len(MAGIC)

    def number():
        nonlocal at
        value, shift = 0, 1
        while True:
            byte = patch[at]
            at += 1
            value += (byte & 0x7F) * shift
            if byte & 0x80:
                return value
            shift <<= 7
            value += shift

    number()                            # the source's size
    size = number()
    words = number()                    # about the patch
    at += words
    out = bytearray()
    from_source = from_target = 0
    while at < len(patch) - CHECKS:
        command = number()
        length = (command >> 2) + 1
        kind = command & 3
        if kind == SOURCE_READ:
            out += source[len(out):len(out) + length]
        elif kind == TARGET_READ:
            out += patch[at:at + length]
            at += length
        else:
            step = number()
            step = -(step >> 1) if step & 1 else step >> 1
            if kind == SOURCE_COPY:
                from_source += step
                out += source[from_source:from_source + length]
                from_source += length
            else:
                from_target += step
                for _ in range(length):         # what is copied can be what was just written
                    out.append(out[from_target])
                    from_target += 1
    if len(out) != size:
        raise ValueError('the patch gives a cartridge of another size')
    return bytes(out)


def patches():
    """The patches in references/, on their own and in zips."""
    for path in sorted(glob.glob(os.path.join(glob.escape(ROOT), 'references', '*'))):
        ending = path.lower()[-4:]
        if ending == '.bps':
            with open(path, 'rb') as f:
                yield f.read()
        elif ending == '.zip':
            with zipfile.ZipFile(path) as z:
                for name in z.namelist():
                    if name.lower().endswith('.bps'):
                        yield z.read(name)


class BonusCartridge(Cartridge):
    """The patched US cartridge, which has 4 MB."""

    def __init__(self, data):
        self.data = data
        self.version, self.jp = 'us', False

    def _offset(self, place):
        if not 0xC00000 <= place <= 0xFFFFFF:
            raise ValueError('not a place in the cartridge: %06X' % place)
        return place - 0xC00000


def bonus_cartridge(rom):
    """The patched cartridge, or None when there is no patch or the version is not the US one."""
    if rom.jp:
        return None
    checks = struct.pack('<2I', zlib.crc32(rom.data), PATCHED_CRC)
    for patch in patches():
        # it ends with checks of the source, of the result and of itself
        if patch[:4] == MAGIC and patch[-12:-4] == checks:
            data = apply(patch, rom.data)
            if len(data) != PATCHED_SIZE or zlib.crc32(data) != PATCHED_CRC:
                raise SystemExit('the patch with the bonus content does not fit the cartridge')
            return BonusCartridge(data)
    return None
