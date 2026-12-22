/* What events have changed on the world map: pieces of the map, and colours. */
#include "ff6.h"

/* Lays one piece over the map at $7F:0000: a word with its corner, a byte with its size, columns
   in the upper half, and then its tiles, row by row. */
static void lay_piece(u32 bank, u16 piece)
{
    enum { MAP_ROW = 0x0100 };
    u16 to = rd16(bank + piece);

    wr8(world_loop_count_2, rd8(bank + 2 + piece) >> 4);
    wr8(world_loop_count_2 + 1, rd8(bank + 2 + piece) & 0x0F);
    do {
        wr8(world_scratch_4, rd8(world_loop_count_2));
        wr16(world_scratch_5, to);
        do {
            wr8(world_map + to, rd8(bank + 3 + piece));
            piece++;
            to++;
        } while (dec8(world_scratch_4) != 0);
        to = (u16)(rd16(world_scratch_5) + MAP_ROW);
    } while (dec8(world_loop_count_2 + 1) != 0);
}

/*
 * @routine EE:942F WorldApplyMapChanges
 * WHAT IT DOES: Puts the changes that the story has made to the world into the freshly unpacked
 * map.
 * HOW: The table of three-byte pointers at EEB260 gives, for the world at $1F64, a list of pairs:
 * an event bit, counted from $1E80, and the offset of a piece of map. The list ends where the next
 * world's begins. Each piece whose bit is set is laid over the map, 256 tiles a row. The offsets
 * of both worlds count from the first world's list. The top bit of an event number is ignored.
 * WAITS: no.
 * Entry: the map at $7F:0000, the world, 0 or 1, in $1F64. Exit: nothing.
 */
void WorldApplyMapChanges(void)
{
    u32 list, bank;
    u16 at, length, event, piece;
    u8 row;

    row = (u8)(rd8(map_number_with_flags) << 1);
    row = (u8)(row + rd8(map_number_with_flags));
    wr8(world_scratch_long_1, rd8(world_map_change_lists + row));
    wr8(world_scratch_long_1 + 1, rd8(world_map_change_lists + 1 + row));
    wr8(world_scratch_long_1 + 2, rd8(world_map_change_lists + 2 + row));
    length = rd16(world_map_change_lists + 3 + row);
    length = (u16)(length - rd16(world_map_change_lists + row));
    wr16(world_loop_count_1, length);
    list = rd24(world_scratch_long_1);
    bank = list & 0xFF0000;

    at = 0;
    do {
        event = rd16(list + at);
        at += 2;
        wr16(world_scratch_2, event);
        wr16(world_scratch_3, rd16(world_bit_masks + (event & 7)));
        event = (rd16(world_scratch_2) & 0x7FFF) >> 3;
        row = rd8(event_flags + event);
        if (row & rd8(world_scratch_3)) {
            piece = rd16(list + at);
            piece = (u16)(piece + rd16(world_map_change_lists));
            lay_piece(bank, piece);
        }
        at += 2;
    } while (at != rd16(world_loop_count_1));
}

/*
 * @routine EE:9AF1 WorldApplyColourChange
 * WHAT IT DOES: In the first world, once event bit $9E is set, gives three colours of a sprite
 * palette the value of a fourth, so that what they draw can no longer be told apart.
 * HOW: If $1F64 is 0 and bit 6 of $1E93 is set, colour 1 of sprite palette 5 at $7E:E1A2 goes over
 * colours 6, 7 and 8.
 * WAITS: no.
 * Entry: the palettes at $7E:E000. Exit: nothing.
 */
void WorldApplyColourChange(void)
{
    u16 colour;

    if (rd8(map_number_with_flags) == 0 && (rd8(event_flags + 19) & 0x40)) {
        colour = rd16(world_sprite_colors + 162);
        wr16(world_sprite_colors + 172, colour);
        wr16(world_sprite_colors + 174, colour);
        wr16(world_sprite_colors + 176, colour);
    }
}
