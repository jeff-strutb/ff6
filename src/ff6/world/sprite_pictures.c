/* The world map's sprite pictures: how each is put together from small sprites. */
#include "ff6.h"

static void copy_words(u32 to, u32 from, u16 bytes)
{
    u16 i;

    for (i = 0; i != bytes; i = (u16)(i + 2)) {
        wr16(to + i, rd16(from + i));
    }
}

/*
 * @routine EE:5711 WorldSpritePicturesLoad
 * WHAT IT DOES: Brings the table of the world map's sprite pictures into work RAM.
 * HOW: Copies 108 words from EE:573E to $7E:93D0, the offset of each picture, and $13D6 bytes from
 * EE:5816 to $7E:95D0, the pictures: a count, then for each small sprite its place across and down
 * and its two bytes of tile and attributes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSpritePicturesLoad(void)
{
    copy_words(world_picture_offsets, world_picture_offsets_rom, 0x00D8);
    copy_words(world_picture_parts, world_pictures_rom, 0x13D6);
}
