#!/usr/bin/env python3
"""convert.py: makes assets/us/game.dat and assets/jp/game.dat from the player's own cartridges.

    python3 native/ff6/tools/convert.py [us|jp]      (from the repository's root; both when not given)

Each part's tables are described in convert/<part>.py by a function
build(rom, pack): it reads the cartridge through `rom` (convert/cartridge.py)
and adds sections to `pack` (convert/pack.py). The cartridge's places are
written there and nowhere else. Data the game would unpack is unpacked here.
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from convert.cartridge import Cartridge
from convert.pack import Pack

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
    out = os.path.join(os.path.dirname(HERE), 'assets', version, 'game.dat')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    pack.write(out, version)
    print('%s: %d sections, %d bytes' % (out, len(pack.sections), os.path.getsize(out)))


def main(argv):
    if len(argv) > 1 or argv and argv[0] not in ('us', 'jp'):
        sys.exit(__doc__)
    for version in argv or ('us', 'jp'):
        convert(version)


if __name__ == '__main__':
    main(sys.argv[1:])
