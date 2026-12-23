#!/usr/bin/env python3
"""Looks for pointers in the game's state that no STATE_LINK or STATE_LINKS names (src/system/state.h), so that a quick save
would have them lead nowhere: in the variables, and in the records that routines keep across a wait (flow.h). On macOS, for
both versions; exits 1 if there are any.

It compiles every file by itself, not optimised, so that each variable has its name. Expects nativeshvc beside this
repository, or where NSHVC_ROOT says."""
import argparse
import os
import pathlib
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

GAME = pathlib.Path(__file__).resolve().parents[1]
SOURCES = GAME / 'src'
ENGINE = pathlib.Path(os.environ.get('NSHVC_ROOT') or GAME.parents[2] / 'nativeshvc')
# Those that state_room sets, which notes them itself, and the room, which stays this run's.
ROOM_POINTERS = re.compile(r'(TileSet\.tiles|TileMap\.cells|line_values|beside_values|room)$')


def left_out():
    """The files whose variables no quick save has: those of no group, and those of the run's own."""
    text = (GAME / 'CMakeLists.txt').read_text()
    return [re.compile(re.search(rf'^set\({name} "(.*)"\)$', text, re.M)[1]) for name in ('NOT_STATE', 'STATE_1')]


def debug_entries(file):
    """What the compiler tells of variables and types: by their places, each with its kind, attributes and children."""
    out = subprocess.run(['dwarfdump', '--debug-info', str(file)], capture_output=True, text=True, check=True).stdout
    entries, above, entry = {}, [], None
    for line in out.splitlines():
        if m := re.match(r'(0x[0-9a-f]+):(\s+)(?:DW_TAG_(\w+)|NULL)', line):
            deep = len(m[2])
            while above and above[-1][0] >= deep:
                above.pop()
            entry = {'kind': m[3], 'children': []} if m[3] else None
            if entry:
                entries[int(m[1], 16)] = entry
                if above:
                    above[-1][1]['children'].append(entry)
                above.append((deep, entry))
        elif entry is not None and (m := re.match(r'\s+DW_AT_(name|type|location)\s+\((.*)\)\s*$', line)):
            entry[m[1]] = int(re.search(r'0x[0-9a-f]+', m[2])[0], 16) if m[1] == 'type' else m[2].strip('"')
    return entries


def pointers_in(entries, place, name, inside=''):
    """The pointers in what has the type at this place, each as `name.member[].member` with the record it is in."""
    found = entries.get(place, {'kind': None})
    if found['kind'] == 'pointer_type':
        return {(name, inside)}
    if found['kind'] == 'typedef' and entries.get(found.get('type'), {}).get('kind') == 'structure_type':
        inside = found['name']
        found = entries[found['type']]
    if found['kind'] in ('structure_type', 'union_type'):
        return {p for member in found['children'] if member['kind'] == 'member'
                for p in pointers_in(entries, member.get('type'), f"{name}.{member.get('name', '')}",
                                     f"{inside}.{member.get('name', '')}")}
    if 'type' not in found:
        return set()
    return pointers_in(entries, found['type'], name + '[]' * (found['kind'] == 'array_type'), inside)


def variables(made):
    """The names of what can change. One that other files share has no place of its own in an object."""
    out = subprocess.run(['nm', '-m', str(made)], capture_output=True, text=True, check=True).stdout
    return {line.split()[-1].removeprefix('_').split('.')[-1] for line in out.splitlines()
            if re.search(r'\(__DATA,__(data|bss|common)\)|\(common\)', line)}


def links_of(source):
    named = set()
    for first, member in re.findall(r'^STATE_LINKS?\(([^,()]+)(?:, ([^()]+))?\);', source.read_text(), re.M):
        named.add(re.sub(r'\[\d*\]', '[]', f'{first}[].{member}' if member else first))
    return named


def look_through(source, version, folder):
    """How many pointers the file's variables have, and those that are forgotten."""
    name = source.relative_to(SOURCES).as_posix()
    made = pathlib.Path(folder) / f"{name.replace('/', '-')}.{version}.o"
    subprocess.run(['cc', '-std=gnu11', '-O0', '-gdwarf-4', '-w', '-c', f'-DJP={version}', '-DSTATE_RUNS_AHEAD=1',
                    '-DSTATE_BY_ORDER=0', f'-I{SOURCES}', f'-I{ENGINE / "include"}', str(source), '-o', str(made)], check=True)
    entries, changing, named = debug_entries(made), variables(made), links_of(source)
    count, forgotten = 0, []
    for entry in entries.values():
        if entry['kind'] != 'variable' or 'name' not in entry:
            continue
        if entry['name'] == 'k':
            record = entries.get(entry.get('type'), {}).get('type')
            forgotten += [f'{name}: a pointer in a record that is kept across a wait: {p}'
                          for p, _ in pointers_in(entries, record, 'k')]
        elif 'DW_OP_addr' in entry.get('location', '') and entry['name'] in changing:
            for pointer, inside in pointers_in(entries, entry.get('type'), entry['name']):
                plain = re.sub(r'(\[\])+$', '', pointer)
                count += 1
                if plain not in named and not ROOM_POINTERS.search(inside) and not ROOM_POINTERS.match(plain):
                    forgotten.append(f'{name}: no STATE_LINK names the pointer {pointer}')
    return count, forgotten


def main():
    argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter).parse_args()
    skipped = left_out()
    sources = [s for s in sorted(SOURCES.rglob('*.c')) if not any(p.search(f'/{s.relative_to(GAME).as_posix()}') for p in skipped)]
    count, forgotten = 0, set()
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(4) as pool:
        for job in [pool.submit(look_through, source, version, folder) for version in (0, 1) for source in sources]:
            found, names = job.result()
            count += found
            forgotten.update(names)
    for line in sorted(forgotten):
        print(line)
    print(f'{count} pointers in the state of the two versions, {len(forgotten)} forgotten')
    return 1 if forgotten or not count else 0


if __name__ == '__main__':
    sys.exit(main())
