/* The world map's sprite table at $7E:6B30: clearing it and setting the sizes. */
#include "ff6.h"

enum {
    OFF_SCREEN = 0xE0,          /* a line below the picture */
    SPRITE = 4,                 /* bytes to a sprite: across, down, tile, attributes */
    SPRITES = 128,
    ROW = 15,                   /* sprites in one of the five rows of small ones */
    SIZES = 0x6D30,             /* two bits to a sprite, after the 128 sprites */
    FOUR_LARGE = 0xAA
};

static void hide_all_sprites(void)
{
    int i;

    for (i = 0; i < SPRITES; i++) {
        wr8(world_sprites + 1 + (u32)i * SPRITE, OFF_SCREEN);
    }
}

/* Points the work RAM port at the sizes and makes the first 20 sprites large. */
static void begin_sizes(void)
{
    int i;

    wr16(WMADDL, SIZES);
    wr8(WMADDH, 0);
    for (i = 0; i < 5; i++) {
        wr8(WMDATA, FOUR_LARGE);
    }
}

static void write_sizes(u8 four, int bytes)
{
    while (bytes-- > 0) {
        wr8(WMDATA, four);
    }
}

/*
 * @routine EE:3FC4 WorldSpritesInit
 * WHAT IT DOES: Sets up five rows of 15 small sprites, 16 dots apart, and hides every sprite.
 * HOW: The rows are the sprites from the 52nd on. Each gets its place across, from 8, and its
 * attributes, $16 in the first two rows and $08 in the other three. Then all 128 sprites are put
 * below the picture. $58 is left with the last place across.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpritesInit(void)
{
    u8 across = 8;
    u16 at;

    for (at = 0; at < ROW * SPRITE; at += SPRITE) {
        wr8(world_scratch_1, across);
        wr8(world_sprites + 208 + at, across);
        wr8(world_sprites + 268 + at, across);
        wr8(world_sprites + 328 + at, across);
        wr8(world_sprites + 388 + at, across);
        wr8(world_sprites + 448 + at, across);
        wr8(world_sprites + 211 + at, 0x16);
        wr8(world_sprites + 271 + at, 0x16);
        wr8(world_sprites + 331 + at, 0x08);
        wr8(world_sprites + 391 + at, 0x08);
        wr8(world_sprites + 451 + at, 0x08);
        across = (u8)(rd8(world_scratch_1) + 0x10);
    }
    hide_all_sprites();
}

/*
 * @routine EE:4015 WorldSpritesHide
 * WHAT IT DOES: Hides all 128 sprites of the world map.
 * HOW: Each is put on line $E0, below the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpritesHide(void)
{
    hide_all_sprites();
}

/*
 * @routine EE:4032 WorldSpriteSizesMapBoot
 * WHAT IT DOES: Sets the sprite sizes for the world map: 20 large, 32 small, 76 large.
 * HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port. The
 * same as WorldSpriteSizesMap, for a caller whose data bank reaches the hardware.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpriteSizesMapBoot(void)
{
    begin_sizes();
    write_sizes(0, 8);
    write_sizes(FOUR_LARGE, 19);
}

/*
 * @routine EE:4074 WorldSpriteSizesMap
 * WHAT IT DOES: Sets the sprite sizes for the world map: 20 large, 32 small, 76 large.
 * HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port, with
 * the data bank set for it and put back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpriteSizesMap(void)
{
    begin_sizes();
    write_sizes(0, 8);
    write_sizes(FOUR_LARGE, 19);
}

/*
 * @routine EE:40BE WorldSpriteSizesFlight
 * WHAT IT DOES: Sets the sprite sizes for flight and for scenes: 20 large, all others small.
 * HOW: Writes the 32 bytes of size bits after the sprite table through the work RAM port, with
 * the data bank set for it and put back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpriteSizesFlight(void)
{
    begin_sizes();
    write_sizes(0, 27);
}

/*
 * @routine EE:40F0 WorldSpriteRowsHide
 * WHAT IT DOES: Hides the five rows of 15 small sprites.
 * HOW: Puts the 75 sprites from the 52nd on below the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpriteRowsHide(void)
{
    enum { FIRST = 0xD0 };
    u16 at;

    for (at = FIRST; at != FIRST + ROW * SPRITE; at += SPRITE) {
        wr8(world_sprites + 1 + at, OFF_SCREEN);
        wr8(world_sprites + 61 + at, OFF_SCREEN);
        wr8(world_sprites + 121 + at, OFF_SCREEN);
        wr8(world_sprites + 181 + at, OFF_SCREEN);
        wr8(world_sprites + 241 + at, OFF_SCREEN);
    }
}

/*
 * @routine EE:4118 WorldPicturesClear
 * WHAT IT DOES: Clears the list of pictures the world map draws with sprites.
 * HOW: Zeroes 128 bytes from $7E:B5D0. A picture number of 0 draws nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPicturesClear(void)
{
    int i;

    for (i = 0; i < 0x80; i++) {
        wr8(world_picture_list + (u32)i, 0);
    }
}
