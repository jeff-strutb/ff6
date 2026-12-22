/* From the list of pictures at $7E:B5D0 to sprites: each picture is made of several. */
#include "ff6.h"

enum { PICTURE = 8, SPRITE = 4, FIRST_SPRITE = 0x50 };

/*
 * Where one part of a picture stands across, cut off at the picture's edges: the high byte of the
 * place says whether it is on the screen, right of it or left of it, and the part's own offset is
 * signed. A part that would come round the other edge is put at 0.
 */
static u8 across_cut(u32 offset_at)
{
    u8 page = rd8(world_scratch_1 + 1);
    u8 offset = rd8(offset_at);
    bool to_left = (offset & 0x80) != 0;
    u8 place;

    if (page == 0) {
        if (to_left) {
            place = (u8)(offset + rd8(world_scratch_1));
            return place >= rd8(world_scratch_1) ? 0 : place;
        }
        place = (u8)(offset + rd8(world_scratch_1));
        return place < offset ? 0 : place;
    }
    if (page & 0x80) {
        if (to_left) {
            return 0;
        }
        place = (u8)(offset + rd8(world_scratch_1));
        return place & 0x80 ? 0 : place;
    }
    if (!to_left) {
        return 0;
    }
    place = (u8)(offset + rd8(world_scratch_1));
    return place & 0x80 ? place : 0;
}

/* The parts of one picture, each four bytes: across, down, tile, attributes. */
static void draw_picture(u16 picture, bool cut)
{
    u16 part = rd16(world_picture_offsets + (u16)(picture << 1));
    u16 sprite;
    bool carry;

    wr8(world_loop_count_2, rd8(world_picture_parts + part));
    part++;
    sprite = rd16(world_scratch_3);
    do {
        u8 across, down;

        if (cut) {
            across = across_cut(world_picture_parts + part);
        } else {
            across = rd8(world_picture_parts + part);
            across = (u8)(across + rd8(world_scratch_1));
        }
        wr8(world_sprites + sprite, across);
        down = rd8(world_picture_parts + 1 + part);
        down = (u8)(down + rd8(world_scratch_2));
        wr8(world_sprites + 1 + sprite, down);
        wr16(world_sprites + 2 + sprite, rd16(world_picture_parts + 2 + part));
        /* The second sum takes the first one's carry, which is 0 for any picture of the table. */
        carry = false;
        part = add16(part, SPRITE, &carry);
        sprite = add16(sprite, SPRITE, &carry);
    } while (dec8(world_loop_count_2) != 0);
    wr16(world_scratch_3, sprite);
}

/* Draws the list, then hides the sprites from there to `sprites_end`. */
static void draw_list(u16 list_end, u16 sprites_end, bool cut)
{
    u16 entry, sprite;

    wr16(world_scratch_3, FIRST_SPRITE);
    for (entry = 0; entry < list_end; entry += PICTURE) {
        u16 picture;

        wr16(world_scratch_1, rd16(world_picture_list + 2 + entry));
        wr16(world_scratch_2, rd16(world_picture_list + 4 + entry));
        picture = rd16(world_picture_list + entry);
        if (picture != 0) {
            draw_picture(picture, cut);
        }
    }
    for (sprite = rd16(world_scratch_3); sprite < sprites_end; sprite += SPRITE) {
        wr16(world_sprites + sprite, 0xE000);
    }
}

/*
 * @routine EE:427C WorldPicturesDrawMap
 * WHAT IT DOES: Turns the first eight pictures of the list into sprites while the map is up: the
 * party, what it rides and what stands by.
 * HOW: A list entry is a picture number (0 for none), its place across and its place down, words,
 * and a spare word. $7E:93D0 gives each picture's place in $7E:95D0: a count, then four bytes to a
 * part. The parts go to the sprites from the 20th on; what is left up to the 51st is hidden. The
 * places are added as bytes, so a picture at an edge comes round the other side.
 * WAITS: no.
 * Entry: the list. Exit: nothing.
 */
void WorldPicturesDrawMap(void)
{
    wr16(world_loop_count_1, 8);
    draw_list(8 * PICTURE, 0xD0, false);
}

/*
 * @routine EE:4302 WorldPicturesDrawCut
 * WHAT IT DOES: Turns all ten pictures of the list into sprites, for flight and scenes in which a
 * picture may leave the screen at the sides.
 * HOW: As WorldPicturesDrawMap, but each part's place across is worked out with the high byte of
 * the picture's place, and a part that is off the screen goes to column 0 instead of coming round
 * the other side. Everything up to the 128th sprite is hidden after the last part.
 * WAITS: no.
 * Entry: the list. Exit: nothing.
 */
void WorldPicturesDrawCut(void)
{
    draw_list(10 * PICTURE, 0x200, true);
}
