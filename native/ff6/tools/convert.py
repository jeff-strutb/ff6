#!/usr/bin/env python3
"""convert.py: makes assets/game.dat, the game's data in both languages, from the player's own two cartridges.

    python3 native/ff6/tools/convert.py      (from the repository's root)

Each part's tables are described in convert/<part>.py by a function
build(rom, pack): it reads the cartridge through `rom` (convert/cartridge.py)
and adds sections to `pack` (convert/pack.py). The cartridge's places are
written there and nowhere else. Data the game would unpack is unpacked here.

With the two cartridges of the Game Boy Advance version there as well, the
bonus content is taken from them (convert/bonus.py). With the disc of the
PlayStation version its two movies are put beside game.dat (convert/movies.py).
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from convert import bonus, kefka_arena, kefka_chapter, kefka_monsters, kefka_trials, movies
from convert.cartridge import Cartridge
from convert.pack import Pack, write

PARTS = (
    'field_map',
    'field_objects',
    'field_events',
    'field_frame',
    'world_flight',
    'world_rides',
    'world_ground',
    'battle_rules',
    'battle_commands',
    'battle_script',
    'battle_flow',
    'btlgfx_anim_player',
    'btlgfx_anim_slots',
    'btlgfx_anim_screen',
    'btlgfx_acts',
    'btlgfx_effects',
    'btlgfx_enemies',
    'btlgfx_party',
    'btlgfx_menus',
    'btlgfx_targets',
    'btlgfx_windows',
    'ending_figures',
    'ending_scenes',
    'menu_core',
    'menu_items',
    'menu_gear',
    'menu_shops',
    'menu_party',
    'cutscene',
    'sound',
)


def convert(version):
    rom = Cartridge(version)
    pack = Pack()
    for part in PARTS:
        importlib.import_module('convert.' + part).build(rom, pack)
    return rom, pack


def main(argv):
    if argv:
        sys.exit(__doc__)
    out = os.path.join(os.path.dirname(HERE), 'assets', 'game.dat')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    (us, english), (jp, japanese) = convert('us'), convert('jp')
    has_bonus = bonus.build((us, jp), english, japanese)
    kefka_monsters.build((english, japanese))
    kefka_trials.build((english, japanese))
    kefka_arena.build((english, japanese))
    kefka_chapter.build((english, japanese))
    sections = write(out, english, japanese)
    print('%s: %d sections, %d bytes%s' % (out, sections, os.path.getsize(out),
                                           ', with the bonus content' if has_bonus else ''))
    if movies.take(os.path.dirname(out)):
        print('with the two movies')


if __name__ == '__main__':
    main(sys.argv[1:])
