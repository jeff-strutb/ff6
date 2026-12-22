"""pack.py: the sections of game.dat and the file's form (src/data/data.c reads it).

    pack.numbers('move_costs', 'u8', values)           an array of numbers
    pack.records('attack_records', 'BBHB3x', rows)     an array of structs: rows of values by a struct format
    pack.raw('title_tiles', data, element=32)          bytes, counted in elements of so many
    pack.blocks('messages', [b'...', b'...'])          blocks of different lengths (data_blocks)

A record's format is the C struct's own layout, its padding written out with x, little end first.
Section names are at most 39 letters (32 for blocks) and used once.
"""
import struct

NAME_BYTES = 40
ALIGNMENT = 16
FORMAT = 1
CODES = {'u8': 'B', 's8': 'b', 'u16': 'H', 's16': 'h', 'u32': 'I', 's32': 'i'}


class Pack:
    def __init__(self):
        self.sections = []          # name, element bytes, count, data
        self.names = set()

    def raw(self, name, data, element=1):
        data = bytes(data)
        if name in self.names or len(name) >= NAME_BYTES:
            raise ValueError('section name used twice or too long: ' + name)
        if len(data) % element:
            raise ValueError('%s: %d bytes are not whole elements of %d' % (name, len(data), element))
        self.names.add(name)
        self.sections.append((name, element, len(data) // element, data))

    def numbers(self, name, kind, values):
        code = CODES[kind]
        self.raw(name, struct.pack('<%d%s' % (len(values), code), *values), struct.calcsize('<' + code))

    def records(self, name, form, rows):
        one = struct.Struct('<' + form)
        self.raw(name, b''.join(one.pack(*row) for row in rows), one.size)

    def blocks(self, name, blocks):
        starts = [0]
        for block in blocks:
            starts.append(starts[-1] + len(block))
        self.numbers(name + '.starts', 'u32', starts)
        self.raw(name, b''.join(blocks))

    def write(self, path, version):
        head = 24 + (NAME_BYTES + 16) * len(self.sections)
        at = (head + ALIGNMENT - 1) // ALIGNMENT * ALIGNMENT
        table, body = b'', b''
        first = at
        for name, element, count, data in self.sections:
            table += struct.pack('<%ds4I' % NAME_BYTES, name.encode(), element, count, first + len(body), len(data))
            body += data
            body += bytes(-len(body) % ALIGNMENT)
        header = struct.pack('<8s4I', b'FF6DATA', FORMAT, version == 'jp', len(self.sections), first + len(body))
        with open(path, 'wb') as f:
            f.write((header + table).ljust(first, b'\0') + body)
