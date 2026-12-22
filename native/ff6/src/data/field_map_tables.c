/* field_map_tables.c: the maps' tables bound to their sections. */
#include "data/field_map_tables.h"

const MapProperties *map_property_records;
BlockSet map_titles;
const u32 *map_entrance_scripts;
const LayerMovement (*layer_movements)[2];
const u16 *tile_exit_starts;
const TileExit *tile_exits;
const u16 *long_exit_starts;
const LongExit *long_exits;
const u16 *chest_starts;
const Chest *chests;
const TilePatch *tile_patches;
const u16 *map_object_starts;
const MapObject *map_objects;
const u8 *object_shown_flags_new_game;
BlockSet map_layouts;
const TileProperties *map_tile_properties;
const Tile (*map_graphics)[GRAPHICS_TILES];
const MapTileSet *map_tile_sets;
const Layer3Graphics *layer3_graphics;
const u16 (*map_palettes)[MAP_COLOURS];
const MovingTileSet *moving_tile_sets;
const Tile (*moving_tile_pictures)[GROUP_TILES];
const Layer3Animation *layer3_animations;
const Tile (*layer3_animation_tiles)[LAYER3_TILES];
const PaletteCycle (*palette_cycles)[CYCLES_AT_ONCE];
const u16 *palette_cycle_colours;
const u8 *palette_glow_shares;
const MapOverlay *map_overlays;
const Tile (*overlay_pictures)[CORNERS];
const OverlayPiece (*overlay_stair_pieces)[3];
const OverlayPiece (*overlay_move_pieces)[2];

void data_bind_field_map(void)
{
    DATA_BIND(map_property_records, "map_property_records", MAPS);
    map_titles = data_blocks("map_titles", MAP_TITLES);
    DATA_BIND(map_entrance_scripts, "map_entrance_scripts", MAPS);
    DATA_BIND(layer_movements, "layer_movements", LAYER_MOVEMENTS);

    DATA_BIND(tile_exit_starts, "tile_exit_starts", MAPS + 1);
    DATA_BIND(tile_exits, "tile_exits", 0);
    DATA_BIND(long_exit_starts, "long_exit_starts", MAPS + 1);
    DATA_BIND(long_exits, "long_exits", 0);

    DATA_BIND(chest_starts, "chest_starts", MAPS + 1);
    DATA_BIND(chests, "chests", 0);
    DATA_BIND(tile_patches, "tile_patches", TILE_PATCHES);

    DATA_BIND(map_object_starts, "map_object_starts", MAPS + 1);
    DATA_BIND(map_objects, "map_objects", 0);
    DATA_BIND(object_shown_flags_new_game, "object_shown_flags_new_game", 128);

    map_layouts = data_blocks("map_layouts", MAP_LAYOUTS);
    DATA_BIND(map_tile_properties, "map_tile_properties", TILE_PROPERTY_SETS);
    DATA_BIND(map_graphics, "map_graphics", MAP_GRAPHICS);
    DATA_BIND(map_tile_sets, "map_tile_sets", MAP_TILE_SETS);
    DATA_BIND(layer3_graphics, "layer3_graphics", LAYER3_GRAPHICS);
    DATA_BIND(map_palettes, "map_palettes", MAP_PALETTES);

    DATA_BIND(moving_tile_sets, "moving_tile_sets", MOVING_TILE_SETS);
    DATA_BIND(moving_tile_pictures, "moving_tile_pictures", 0);
    DATA_BIND(layer3_animations, "layer3_animations", LAYER3_ANIMATIONS);
    DATA_BIND(layer3_animation_tiles, "layer3_animation_tiles", LAYER3_ANIMATIONS);

    DATA_BIND(palette_cycles, "palette_cycles", PALETTE_CYCLES);
    DATA_BIND(palette_cycle_colours, "palette_cycle_colours", CYCLE_COLOURS);
    DATA_BIND(palette_glow_shares, "palette_glow_shares", GLOW_STEPS);

    DATA_BIND(map_overlays, "map_overlays", MAP_OVERLAYS);
    DATA_BIND(overlay_pictures, "overlay_pictures", 256);
    DATA_BIND(overlay_stair_pieces, "overlay_stair_pieces", STAIR_WAYS);
    DATA_BIND(overlay_move_pieces, "overlay_move_pieces", MOVE_WAYS);
}
