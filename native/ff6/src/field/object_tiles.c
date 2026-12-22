/* object_tiles.c: the poses of walking people, put among the sprites' tiles. */
#include "data/field_objects_tables.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/* A tile of a pose, by row from the head down and side, of the person or thing with these pictures. */
static const Tile *pose_tile(u8 pictures, u8 pose, unsigned row, unsigned side)
{
    return &object_tiles[object_picture_sets[pictures] + poses[pose].tiles[row][side]];
}

/*
 * @routine C0:677B ObjectSendPictures
 * WHAT IT DOES: Puts the present poses of a quarter of the 24 objects that have a place for one into the sprites'
 * tiles; four frames in a row do them all.
 * HOW: A place is four tiles across and two down. The upper half's four tiles are its left square; the lower half's
 * two are right of them, over two that are always empty.
 */
void ObjectSendPictures(void)
{
    enum { ROW = 16 };                  /* tiles from one to the one below it */
    unsigned first = (object_frame_count & 3) * TILE_SLOTS_A_FRAME;

    for (unsigned slot = first; slot < first + TILE_SLOTS_A_FRAME; slot++) {
        u8 owner = tile_slot_objects[slot];
        u32 to = tile_slot_tile((u8)slot);
        const Object *object;

        if (owner == OBJECT_NOBODY) {
            continue;
        }
        object = &objects[owner];
        for (unsigned side = 0; side < 2; side++) {
            /* The upper two rows, and beside them the third. */
            tiles_write(&field_sprite_tiles, to + side,
                        pose_tile(object->pictures, object->pose_drawn, 0, side), 1);
            tiles_write(&field_sprite_tiles, to + ROW + side,
                        pose_tile(object->pictures, object->pose_drawn, 1, side), 1);
            tiles_write(&field_sprite_tiles, to + 2 + side,
                        pose_tile(object->pictures, object->pose_drawn, 2, side), 1);
        }
    }
}

/*
 * @routine C0:6879 ObjectSendOnePose
 * WHAT IT DOES: Puts one pose of a person into any set of tiles: its six tiles one after the other, from the head down.
 */
void ObjectSendOnePose(u8 pictures, u8 pose, TileSet *to, u32 first_tile)
{
    for (unsigned i = 0; i < 6; i++) {
        tiles_write(to, first_tile + i, pose_tile(pictures, pose, i / 2, i % 2), 1);
    }
}
