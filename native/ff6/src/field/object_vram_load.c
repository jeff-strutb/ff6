/* object_vram_load.c: the tiles and colours of the objects when a map opens. */
#include "data/field_objects_tables.h"
#include "data/menu_core_tables.h"
#include "data/world_ground_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

#include <string.h>

enum { TILES_IN_ROW = 16 };

TileSet field_sprite_tiles = TILES(16, FIELD_SPRITE_TILES);
u8 portrait_number;
u8 object_on_tile[256][256];

/*
 * @routine C0:50EB FieldLoadObjectPalettes
 * WHAT IT DOES: Loads the objects' eight palettes.
 */
void FieldLoadObjectPalettes(void)
{
    enum { PALETTES = 8 };

    for (unsigned i = 0; i < PALETTES * SET_COLOURS; i++) {
        u16 colour = object_colour_sets[i / SET_COLOURS][i % SET_COLOURS];

        field_colours_kept[FIRST_OBJECT_COLOUR + i] = colour;
        field_colours[FIRST_OBJECT_COLOUR + i] = colour;
    }
}

/*
 * @routine C0:5104 FieldLoadPortrait
 * WHAT IT DOES: Loads a character's portrait for showing on the map, if an event has asked for one.
 * HOW: Its colours become the last of the objects' palettes, though not as the ones to be kept. Its tiles lie as a
 * square of 5 by 5, the rest of their part of the set empty.
 */
void FieldLoadPortrait(void)
{
    enum { PORTRAIT_PALETTE = 7, PORTRAIT_ROOM = 128 };

    if (!event_flag(FLAG_PORTRAIT)) {
        return;
    }
    for (unsigned i = 0; i < SET_COLOURS; i++) {
        field_colours[FIRST_OBJECT_COLOUR + PORTRAIT_PALETTE * SET_COLOURS + i] = portrait_palettes[portrait_number][i];
    }
    tiles_clear(&field_sprite_tiles, SPRITE_TILES_MAP, PORTRAIT_ROOM);
    for (unsigned i = 0; i < PORTRAIT_TILES; i++) {
        unsigned to = SPRITE_TILES_MAP + i / PORTRAIT_SIDE * TILES_IN_ROW + i % PORTRAIT_SIDE;

        tiles_write(&field_sprite_tiles, to, &portraits[portrait_number][portrait_tile_order[i]], 1);
    }
}

/*
 * @routine C0:547E ObjectLoadSpecialGraphics
 * WHAT IT DOES: Loads the pictures of one special map object, side by side: each 2 by 2 tiles, or 4 by 4 of a large
 * one.
 */
static void ObjectLoadSpecialGraphics(Object *object)
{
    const Tile *from = &object_tiles[object_picture_sets[object->pictures]];
    unsigned side = object->special.large ? 4 : 2;
    unsigned to = SPRITE_TILES_MAP + object->special.place * 2u;

    object->movement.passes_others = true;
    object->look.walks = object->special.mirrored;
    for (unsigned picture = 0; picture <= (unsigned)object->clock.way; picture++) {
        for (unsigned row = 0; row < side; row++) {
            tiles_write(&field_sprite_tiles, to + row * TILES_IN_ROW, from, side);
            from += side;
        }
        to += side;
    }
}

/*
 * @routine C0:5454 ObjectLoadSpecialGraphicsAll
 * WHAT IT DOES: Loads the pictures of every special object the map brought.
 */
void ObjectLoadSpecialGraphicsAll(void)
{
    for (unsigned n = 0; n < map_object_count; n++) {
        Object *object = &objects[OBJECT_MAP_FIRST + n];

        if (object_is_special(object)) {
            ObjectLoadSpecialGraphics(object);
        }
    }
}

/*
 * @routine C0:566A ObjectClearPlaceMap
 * WHAT IT DOES: Empties the map of who stands where.
 */
void ObjectClearPlaceMap(void)
{
    memset(object_on_tile, TILE_FREE, sizeof object_on_tile);
}

/*
 * @routine C0:567F FieldLoadCommonObjectTiles
 * WHAT IT DOES: Loads the tiles all maps share for their objects.
 */
void FieldLoadCommonObjectTiles(void)
{
    tiles_write(&field_sprite_tiles, SPRITE_TILES_COMMON, &object_tiles[COMMON_OBJECT_TILES_START],
                COMMON_OBJECT_TILES);
}

/*
 * @routine C0:56B1 FieldClearObjectTiles
 * WHAT IT DOES: Clears the tiles of the people's poses and the overlay pictures.
 */
void FieldClearObjectTiles(void)
{
    tiles_clear(&field_sprite_tiles, 0, SPRITE_TILES_MAP);
}
