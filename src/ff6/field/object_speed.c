/* A map object's tile, the tile ahead of it, its speed, and the screen that follows it. */
#include "ff6.h"

enum { CAMERA = 0x07B0, NO_LIMIT = 0xFF };

/* The product, times -1 where the table for this direction has $FFFF. */
static u16 signed_product(u8 share, u32 sign)
{
    u16 speed;

    wr8(WRMPYA, share);
    wr8(WRMPYB, rd8(field_scratch_1 + 1));
    speed = rd16(RDMPYL);
    speed ^= rd16(sign);
    if (speed & 0x8000) {
        speed++;
    }
    return speed;
}

/* One further layer's speed: its share, in sixteenths, of the first layer's. */
static void layer_speed(u32 share, bool backwards, u32 speed_at)
{
    u16 speed;

    wr8(WRMPYB, rd8(share));
    speed = rd16(RDMPYL);
    if (backwards) {
        speed ^= rd16(all_ones_word);
        speed++;
    }
    wr16(speed_at, speed);
}

/* Layers 2 and 3 for one axis, from the first layer's speed along it. */
static void follow_first_layer(u16 speed, u32 share_2, u32 speed_2, u32 share_3, u32 speed_3)
{
    bool backwards = (speed & 0x8000) != 0;

    if (backwards) {
        speed ^= rd16(all_ones_word);
        speed++;
    }
    wr8(WRMPYA, (u8)(speed >> 4));
    layer_speed(share_2, backwards, speed_2);
    layer_speed(share_3, backwards, speed_3);
}

/* Whether the screen may go on along one axis, or the map's edge holds it. */
static bool inside_limits(u32 tile_at, u32 speed_at, u32 first, u32 last)
{
    u8 tile;

    if (rd8(last) == NO_LIMIT) {
        return true;
    }
    tile = rd8(tile_at);
    if (rd16(speed_at) & 0x8000) {
        tile--;
    }
    if (tile < rd8(first)) {
        return false;
    }
    return tile < rd8(last);
}

/*
 * @routine C0:7CE1 ObjectFindTile
 * WHAT IT DOES: Works out the tile an object is on.
 * HOW: Its place in dots, across and down, divided by sixteen and cut to the map's size by
 * the masks at $86 and $87.
 * WAITS: no.
 * Entry: the object. Exit: A is 0.
 */
u16 ObjectFindTile(u16 object)
{
    u8 tile = (u8)(rd16(object_x + object) >> 4);

    wr8(object_tile_x + object, tile & rd8(layer1_mask_x));
    tile = (u8)(rd16(object_y + object) >> 4);
    wr8(object_tile_y + object, tile & rd8(layer1_mask_y));
    return 0;
}

/*
 * @routine C0:7D03 ObjectTileAhead
 * WHAT IT DOES: Finds the tile next to an object in a direction.
 * HOW: Works out the object's own tile, then adds the direction's step from two tables
 * and cuts the sum to the map's size. The tile goes to $1E (across) and $1F (down),
 * together an index into the map.
 * WAITS: no.
 * Entry: the direction (0 none, 1 up, 2 right, 3 down, 4 left), all 16 bits of it, and the object.
 * Exit: A is the tile down.
 */
u16 ObjectTileAhead(u16 direction, u16 object)
{
    u8 tile;

    (void)ObjectFindTile(object);
    tile = rd8(object_tile_x + object);
    tile = (u8)(tile + rd8(direction_step_x + direction));
    wr8(field_scratch_3, tile & rd8(layer1_mask_x));
    tile = rd8(object_tile_y + object);
    tile = (u8)(tile + rd8(direction_step_y + direction));
    tile &= rd8(layer1_mask_y);
    wr8(field_scratch_3 + 1, tile);
    return tile;
}

/*
 * @routine C0:7D2A ScrollLayerSpeeds
 * WHAT IT DOES: Sets the speed of the second and third layer from that of the first.
 * HOW: Each speed's size, divided by sixteen, times the layer's share at $0553 to $0556, and
 * the sign put back; the first layer's speeds are at $73 and $75, the others at $77 to $7D.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 ScrollLayerSpeeds(void)
{
    follow_first_layer(rd16(scroll_speed_1_x), scroll_share_2_x, scroll_speed_2_x, scroll_share_3_x, scroll_speed_3_x);
    follow_first_layer(rd16(scroll_speed_1_y), scroll_share_2_y, scroll_speed_2_y, scroll_share_3_y, scroll_speed_3_y);
    return 0;
}

/*
 * @routine C0:7E08 ScrollFollowObject
 * WHAT IT DOES: Sets the screen's speed for this step, so that it goes with the party or the camera.
 * HOW: While $0559 is set only the camera object moves the screen, at its own speed. Else
 * the screen takes the speed of the party's first object, each axis by itself, and stands
 * where the first object's tile (at $AF and $B0) is outside the map's limits at $062C to
 * $062F; a limit of $FF is none. Going up or left the tile counts as one less. Layers 2
 * and 3 follow by their shares.
 * WAITS: no.
 * Entry: A, of which only the high byte lives on, and the object. Exit: A, and the object:
 * the party's first one when the screen follows the party, whichever was given.
 */
struct r_a16_y16 ScrollFollowObject(u16 a, u16 object)
{
    struct r_a16_y16 out = { 0, object };
    u8 camera_only = rd8(camera_held);
    u16 speed;

    if (camera_only != 0) {
        if (object != CAMERA) {
            out.a = W(HI(a), camera_only);
            return out;
        }
        wr16(scroll_speed_1_x, rd16(camera_speed_x));
        wr16(scroll_speed_1_y, rd16(camera_speed_y));
        out.a = ScrollLayerSpeeds();
        return out;
    }

    object = rd16(leader_object);
    if (inside_limits(leader_tile_x, object_speed_x + object, scroll_limit_left, scroll_limit_right)) {
        wr16(scroll_speed_1_x, rd16(object_speed_x + object));
    } else {
        speed = rd16(zero_word);
        wr16(scroll_speed_1_x, speed);
        wr16(scroll_speed_2_x, speed);
        wr16(scroll_speed_3_x, speed);
    }
    if (inside_limits(leader_tile_y, object_speed_y + object, scroll_limit_top, scroll_limit_bottom)) {
        wr16(scroll_speed_1_y, rd16(object_speed_y + object));
    } else {
        speed = rd16(zero_word);
        wr16(scroll_speed_1_y, speed);
        wr16(scroll_speed_2_y, speed);
        wr16(scroll_speed_3_y, speed);
    }
    out.a = ScrollLayerSpeeds();
    out.y = object;
    return out;
}

/*
 * @routine C0:7E77 ObjectSetSpeed
 * WHAT IT DOES: Sets an object's speed across and down for its direction.
 * HOW: The speed number at $0875 gives a factor (1, 2, 4, 8, 16, 32), the direction at
 * $087E (1 to 4 straight, 5 to 16 slanting) a share of $40, $20 or 0 for each axis. Their
 * product is a sixteenth of a dot and less a frame; tables of 0 and $FFFF words give the sign.
 * WAITS: no.
 * Entry: A, whose high byte is part of the tables' indexes (0 in the game), and the object.
 * Exit: A is 0.
 */
u16 ObjectSetSpeed(u16 a, u16 object)
{
    u8 number = rd8(object_speed + object);
    u16 way;

    wr8(field_scratch_1 + 1, rd8(object_speed_factors + W(HI(a), number)));
    number = (u8)((rd8(object_direction + object) - 1) << 1);
    way = W(HI(a), number);
    wr16(object_speed_x + object, signed_product(rd8(direction_share_x + way), direction_sign_x + way));
    wr16(object_speed_y + object, signed_product(rd8(direction_share_y + way), direction_sign_y + way));
    return 0;
}
