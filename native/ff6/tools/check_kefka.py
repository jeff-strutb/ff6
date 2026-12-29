#!/usr/bin/env python3
"""Check the converted chapter data and isolated battle rules without starting the game.

Run after tools/convert.py. Like the native build, this uses the engine headers from NSHVC_ROOT.
"""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

from convert import battle_script, cartridge, pack
from convert import kefka_battles as fights, kefka_chapter, kefka_gate as gate, kefka_infusion as rig, story_choice
from convert.event_writer import Writer

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ.get('NSHVC_ROOT', ROOT.parents[2] / 'nativeshvc'))


def sections(data):
    magic, version, _, count, size = struct.unpack_from('<8s4I', data)
    assert magic == b'FF6DATA\0' and version == 2 and size == len(data)
    header = struct.Struct('<40s5I')
    for name, language, width, n, at, length in header.iter_unpack(data[24:24 + count * header.size]):
        assert width * n == length and at + length <= len(data)
        if language != 2:
            yield name.rstrip(b'\0').decode(), data[at:at + length]


def check_events(tables):
    # Check the actual event commands, including the order of character setup and seating.
    events = tables['event_script']
    base = len(events) - kefka_chapter.SCRIPT_ROOM
    writer, script = kefka_chapter.written(base, tables['letter_widths'], 0, events)
    # The rows of the list, their places in the script and what opens them must stay in the same order.
    chapters = story_choice.CHAPTERS
    assert len({number for _, _, number, _ in chapters}) == len(chapters)
    header = bytes((0x17, 0x18, story_choice.CHAPTERS_WON))
    menu, = [one for one in writer.texts if one.startswith(header)]
    masks = struct.unpack_from('<%dH' % len(chapters), menu, len(header))
    for mask, (_, _, number, before) in zip(masks, chapters):
        assert mask == (1 << number | sum(1 << one for one in before) if before else story_choice.ALWAYS_OPEN)
    rows = menu[len(header) + 2 * len(chapters):].split(b'\0', 1)[0].split(b'\x01')
    assert len(rows) == len(chapters) + 1 and all(row.startswith(b'\x15') for row in rows)
    # The game reads as many masks as its window has lines, less the way out.
    lines = re.search(r'\bCHAPTER_LINES = (\d+)', (ROOT / 'src/field/field_events.h').read_text())
    assert int(lines[1]) == len(rows)
    labels = *(label for _, label, _, _ in chapters), 'stays'
    jumps = b''.join(writer.labels[name].to_bytes(3, 'little') for name in labels)
    assert events[writer.labels['stays'] - len(jumps):writer.labels['stays']] == jumps
    start = writer.labels['gate chapter']
    assert events[start:base + len(script)] == script[start - base:]
    seat = Writer(0, 0, tables['letter_widths'])
    gate.kefka_leads(seat)
    orders = seat.finish()
    assigned = orders.index(bytes((0x3F, gate.KEFKA, 1)))
    assert bytes((0x40, gate.KEFKA)) not in orders[assigned:]
    start = writer.labels['face the espers']
    assert events.startswith(orders, start)
    retry = writer.labels['espers escaped'].to_bytes(3, 'little')
    leave = writer.labels['back to the choice'].to_bytes(3, 'little')
    sequence = events[start:writer.labels['ruse begins']]
    cursor = 0
    for destination, formation in ((retry, fights.FIRST_ESPER), (leave, fights.FLATTENED)):
        cursor = sequence.index(bytes((gate.DEFEAT_LEADS_TO,)) + destination, cursor) + 4
        cursor = sequence.index(struct.pack('<BBBH', gate.FIGHT, 0, gate.AT_ONCE, formation), cursor) + 5
    assert {1, 2, 3, 4, 6, 30} <= set(rig.NARSHE)
    assert len(set(gate.KNOWN + rig.LAST)) == len(gate.KNOWN + rig.LAST)


def check_original(tables):
    # The trials and the arena use empty formations and three unused monster
    # slots. In particular, keep the guest scripts for the Gate and Colosseum.
    original = pack.Pack()
    battle_script.build(cartridge.Cartridge('us'), original)
    unused = {55, 64, 380}
    empty = range(563, 571)
    for n, row in enumerate(struct.iter_unpack('<6H2B', original.data('formation_records'))):
        if n in empty:
            assert not row[6]
        assert all(monster not in unused for i, monster in enumerate(row[:6]) if row[6] & (1 << i))
    for name in ('formation_records', 'battle_records', 'monster_records', 'monster_scripts'):
        width, count = original.shape(name)
        allowed = unused if name.startswith('monster') else empty
        before = original.data(name)
        for n in range(count):
            if n not in allowed:
                row = slice(n * width, (n + 1) * width)
                assert tables[name][row] == before[row], (name, n)
    assert tables['script_steps'].startswith(original.data('script_steps'))


def check_battles(tables):
    records = tables['party_battles']
    for n in range(fights.FIRST_ESPER, fights.FLATTENED):
        for name, size in (('battle_records', 12), ('formation_records', 14)):
            records += tables[name][n * size:(n + 1) * size]
    with tempfile.TemporaryDirectory() as folder:
        exe = Path(folder) / 'check'
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        units = ['party_lineup', 'member_figures', 'kefkas_pupil', 'kefkas_side', 'kefka_figaro',
                 'kefka_narshe', 'kefka_statues', 'kefka_worldfall']
        subprocess.run([os.environ.get('CC', 'cc'), '-O2', '-ffunction-sections', strip,
                        '-Isrc', '-I' + str(ENGINE / 'include'), 'tools/check_kefka.c',
                        *(f'src/battle/{unit}.c' for unit in units), '-o', exe], cwd=ROOT, check=True)
        subprocess.run([exe], input=records, check=True)


if __name__ == '__main__':
    tables = dict(sections((ROOT / 'assets/game.dat').read_bytes()))
    check_events(tables)
    check_original(tables)
    check_battles(tables)
    print('Kefka chapter checks passed.')
