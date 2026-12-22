/* The small map in the lower right corner: 16 large sprites and the marks on it. */
#include "ff6.h"

enum {
    SPRITE = 4,                 /* bytes to a sprite */
    MAP_ROW = 4 * SPRITE,       /* the map is four sprites by four */
    MAP = 4 * MAP_ROW,
    MAP_LEFT = 0xB0,
    MAP_TOP = 0x9C,
    OFF_SCREEN = 0xE0
};

/*
 * @routine EE:412D WorldSmallMapShow
 * WHAT IT DOES: Puts up the small map, four by four large sprites from $B0 across and $9C down.
 * HOW: The sprites are the fourth to the nineteenth. Tiles go by twos within a row, and the
 * masked step of $12 at a row's end takes them to the next row that large sprites use. The
 * attributes are $0B: second tile page, color group 5, lowest priority.
 * WAITS: no.
 * Entry: nothing. Exit: $40, the size of the map in the sprite table.
 */
u8 WorldSmallMapShow(void)
{
    u8 at, tile, place;

    tile = 0;
    for (at = 0; at < MAP; at += SPRITE) {
        wr8(world_sprites + 18 + at, tile);
        tile = (u8)((tile + 0x12) & 0x2E);
        wr8(world_sprites + 19 + at, 0x0B);
    }

    place = MAP_LEFT;
    for (at = 0; at < MAP_ROW; at += SPRITE) {
        wr8(world_sprites + 16 + at, place);
        wr8(world_sprites + 32 + at, place);
        wr8(world_sprites + 48 + at, place);
        wr8(world_sprites + 64 + at, place);
        place = (u8)(place + 0x10);
    }

    place = MAP_TOP;
    for (at = 0; at < MAP; at += MAP_ROW) {
        wr8(world_sprites + 17 + at, place);
        wr8(world_sprites + 21 + at, place);
        wr8(world_sprites + 25 + at, place);
        wr8(world_sprites + 29 + at, place);
        place = (u8)(place + 0x10);
    }
    return at;
}

/*
 * @routine EE:418F WorldSmallMapHide
 * WHAT IT DOES: Takes the small map off the screen.
 * HOW: Puts its 16 sprites below the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSmallMapHide(void)
{
    u8 at;

    for (at = 0; at < MAP; at += MAP_ROW) {
        wr8(world_sprites + 17 + at, OFF_SCREEN);
        wr8(world_sprites + 21 + at, OFF_SCREEN);
        wr8(world_sprites + 25 + at, OFF_SCREEN);
        wr8(world_sprites + 29 + at, OFF_SCREEN);
    }
}

/*
 * @routine EE:41B5 WorldSmallMapMarks
 * WHAT IT DOES: Puts the mark of the party's place on the small map, and by it the dot that shows
 * which way the view looks.
 * HOW: A dot of the small map is 64 dots of the world, so the place ($34 across, $38 down) is
 * divided by 64. The second dot stands off by the top two bits of the sine and cosine left in $9B
 * and $9D, on the side the quarter of the angle $73 (0 to 359 degrees) calls for. In mode 3 of $20
 * there is no second dot. The words written to the sprite table overlap; what the later one puts
 * there counts.
 * WAITS: no.
 * Entry: $34 and $38 the place, $73, $9B, $9D the direction. Exit: nothing.
 */
void WorldSmallMapMarks(void)
{
    enum { NO_DIRECTION = 3, QUARTER = 0x5A, HALF = 0xB4, THREE_QUARTERS = 0x10E };
    u16 across, down, angle, off_across, off_down;

    across = (u16)((rd16(world_place_x) >> 6) + 0xAF);
    wr16(world_scratch_long_1, across);
    wr16(world_sprites, across);
    down = (u16)((rd16(world_place_y) >> 6) + 0x9B);
    wr16(world_scratch_long_2, down);
    wr16(world_sprites + 1, down);
    wr16(world_sprites + 2, 0x1B80);

    if (rd8(world_view_mode) == NO_DIRECTION) {
        return;
    }

    wr16(world_scratch_1, (rd16(world_cosine) >> 6) & 3);
    wr16(world_scratch_2, (rd16(world_sine) >> 6) & 3);
    angle = rd16(world_heading);

    across = (u16)(rd16(world_scratch_long_1) + 1);
    off_across = rd16(world_scratch_2);
    wr16(world_sprites + 4, (u16)(angle >= HALF ? across + off_across : across - off_across));

    down = (u16)(rd16(world_scratch_long_2) + 1);
    off_down = rd16(world_scratch_1);
    wr16(world_sprites + 5, (u16)(angle >= QUARTER && angle < THREE_QUARTERS ? down + off_down : down - off_down));

    wr16(world_sprites + 6, 0x1B82);
}

/*
 * @routine EE:426C WorldSmallMapMarksHide
 * WHAT IT DOES: Takes the two marks of the small map off the screen.
 * HOW: Puts the first two sprites below the picture. The writes are words, so their tiles become 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSmallMapMarksHide(void)
{
    wr16(world_sprites + 1, OFF_SCREEN);
    wr16(world_sprites + 5, OFF_SCREEN);
}
