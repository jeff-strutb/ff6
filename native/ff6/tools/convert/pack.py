"""pack.py: the sections of game.dat and the file's form (src/data/data.c reads it).

    pack.numbers('move_costs', 'u8', values)           an array of numbers
    pack.records('attack_records', 'BBHB3x', rows)     an array of structs: rows of values by a struct format
    pack.raw('title_tiles', data, element=32)          bytes, counted in elements of so many
    pack.blocks('messages', [b'...', b'...'])          blocks of different lengths (data_blocks)

A record's format is the C struct's own layout, its padding written out with x, little end first.
Section names are at most 39 letters (32 for blocks) and used once.

`write` makes one file of the packs of both versions. The game itself is one, the US version's: a section that is the
same in both, or that is in SHARED, is there once. Every other is there twice, for English and for Japanese.
"""
import struct

NAME_BYTES = 40
ALIGNMENT = 16
FORMAT = 2
BOTH, ENGLISH, JAPANESE = 0, 1, 2       # which language a section is for
NO_LETTER = b'\xff'                     # behind the names of the language that has the shorter ones

# What the game goes by, whichever language is shown: from the US version, though the Japanese one's is not the same.
SHARED = {
    'map_entrance_scripts', 'layer_movements', 'map_objects', 'overlay_pictures', 'level_mp_gains', 'event_script',
    'map_screens', 'map_triggers', 'attack_records', 'monster_name_kinds', 'script_steps', 'animation_records',
    'anim_pictures', 'anim_scripts', 'anim_frame_starts', 'anim_frame_parts', 'short_colours', 'animation_colours',
    'item_records',
}
# From the Japanese version, the only one that has names in it.
SHARED_JAPANESE = {'starting_technique_names'}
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


def widened(section, element):
    """A list of names with room in each for `element` letters."""
    name, narrow, count, data = section
    if narrow == element:
        return section
    if narrow > element or not name.endswith('_names'):
        raise ValueError('%s: %d and %d bytes for each' % (name, narrow, element))
    rows = (data[at:at + narrow] for at in range(0, len(data), narrow))
    return name, element, count, b''.join(row + NO_LETTER * (element - narrow) for row in rows)


def merged(english, japanese):
    """The sections of the file: language, name, element bytes, count, data. Those that only one version has come with
    BOTH as well: nothing of the other name is there to be found instead."""
    others = {section[0]: section for section in japanese.sections}
    sections = []
    for section in english.sections:
        name = section[0]
        other = others.get(name, section)
        if name in SHARED_JAPANESE:
            sections.append((BOTH,) + other)
        elif name in SHARED or section == other:
            sections.append((BOTH,) + section)
        else:
            element = max(section[1], other[1])
            sections.append((ENGLISH,) + widened(section, element))
            sections.append((JAPANESE,) + widened(other, element))
    return sections + [(BOTH,) + section for section in japanese.sections if section[0] not in english.names]


def write(path, english, japanese):
    sections = merged(english, japanese)
    head = 24 + (NAME_BYTES + 20) * len(sections)
    first = (head + ALIGNMENT - 1) // ALIGNMENT * ALIGNMENT
    table, body = [], []
    at = first
    for language, name, element, count, data in sections:
        table.append(struct.pack('<%ds5I' % NAME_BYTES, name.encode(), language, element, count, at, len(data)))
        body.append(data + bytes(-len(data) % ALIGNMENT))
        at += len(body[-1])
    header = struct.pack('<8s4I', b'FF6DATA', FORMAT, 0, len(sections), at)
    with open(path, 'wb') as f:
        f.write((header + b''.join(table)).ljust(first, b'\0') + b''.join(body))
    return len(sections)
