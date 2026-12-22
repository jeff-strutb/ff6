"""cartridge.py: reading the player's cartridge.

A place is written as the game's own number, bank and address together
(0xC46AC0); `ver` picks between the two versions' places:

    rom.u8(rom.ver(0xC46AC0, 0xC46AC0), 14)      a list of bytes
"""
import hashlib
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
FILES = {
    'us': ('Final Fantasy III (USA) (Rev 1).sfc', '057ada1c641e3e0b3ca34e6e4f4eb1b05a87143a'),
    'jp': ('Final Fantasy VI (Japan).sfc', '1c6a6dd90d3463f4532202199885a2c0e9a485f6'),
}


class Cartridge:
    def __init__(self, version):
        name, sha1 = FILES[version]
        path = os.path.join(ROOT, 'references', name)
        with open(path, 'rb') as f:
            self.data = f.read()
        if hashlib.sha1(self.data).hexdigest() != sha1:
            raise SystemExit('wrong dump: ' + path)
        self.version = version
        self.jp = version == 'jp'

    def ver(self, us, jp):
        """The value for this version."""
        return jp if self.jp else us

    def _offset(self, place):
        bank = place >> 16
        if not 0xC0 <= bank <= 0xEF:
            raise ValueError('not a place in the cartridge: %06X' % place)
        return place - 0xC00000

    def bytes(self, place, size):
        at = self._offset(place)
        return self.data[at:at + size]

    def _numbers(self, place, count, code, size):
        return list(struct.unpack('<%d%s' % (count, code), self.bytes(place, count * size)))

    def u8(self, place, count=1):
        return self._numbers(place, count, 'B', 1)

    def s8(self, place, count=1):
        return self._numbers(place, count, 'b', 1)

    def u16(self, place, count=1):
        return self._numbers(place, count, 'H', 2)

    def s16(self, place, count=1):
        return self._numbers(place, count, 'h', 2)

    def u24(self, place, count=1):
        raw = self.bytes(place, count * 3)
        return [raw[i] | raw[i + 1] << 8 | raw[i + 2] << 16 for i in range(0, count * 3, 3)]

    def u32(self, place, count=1):
        return self._numbers(place, count, 'I', 4)

    def unpack(self, place):
        """A packed block unpacked. It begins with its own packed length, which counts itself. Each byte of
        flags stands for eight items, lowest bit first: 1 a byte as it is, 0 two bytes, a place in the last 2 KB
        unpacked (eleven bits) and a length of 3 to 34 (the top five). The window starts as zeros and is first
        written 34 bytes before its end."""
        length = self.u16(place)[0]
        packed = self.bytes(place, length)
        window = bytearray(0x800)
        out = bytearray()
        at, to = 2, 0x7DE

        def put(byte):
            nonlocal to
            out.append(byte)
            window[to] = byte
            to = (to + 1) & 0x7FF

        while at < length:
            flags = packed[at]
            at += 1
            for bit in range(8):
                if at >= length:
                    break
                if flags >> bit & 1:
                    put(packed[at])
                    at += 1
                else:
                    word = packed[at] | packed[at + 1] << 8
                    at += 2
                    start = word & 0x7FF
                    for i in range((word >> 11) + 3):
                        put(window[(start + i) & 0x7FF])
        return bytes(out)
