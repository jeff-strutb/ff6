/* Showing the chests that were opened before as open when a map comes up. */
#include "ff6.h"

/*
 * @routine C0:15D7 MapOpenEmptiedChests
 * WHAT IT DOES: Swaps the closed chest tile for the open one wherever this
 * map's treasure has already been taken.
 * HOW: The map's treasures are a run of five-byte entries: the tile's place
 * (x, y), then a word whose low nine bits number the treasure's bit at $1E40.
 * Where the bit is set and layer 1 has tile $13, it becomes $12.
 * WAITS: no.
 * Entry: the map at $82, its layer 1 at $7F:0000. Exit: nothing.
 */
void MapOpenEmptiedChests(void)
{
    enum { ENTRY = 5, CHEST_CLOSED = 0x13, CHEST_OPEN = 0x12 };

    u16 map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(map_chest_offsets + 2 + map));
    u16 entry = rd16(map_chest_offsets + map);
    if (entry == rd16(field_scratch_3)) {
        return;
    }

    do {
        wr16(field_scratch_pointer, rd16(map_chests + entry));
        wr16(field_scratch_pointer + 1, rd16(map_chests + 1 + entry));
        u16 byte = (rd16(map_chests + 2 + entry) & 0x01FF) >> 3;
        u16 bit = rd16(map_chests + 2 + entry) & 0x0007;

        u8 taken = rd8(chest_flags + byte);
        taken &= rd8(bit_table + bit);
        if (taken != 0) {
            u16 place = rd16(field_scratch_pointer);
            if (rd8(layer1_layout + place) == CHEST_CLOSED) {
                wr8(layer1_layout + place, CHEST_OPEN);
            }
        }
        entry = (u16)(entry + ENTRY);
    } while (entry != rd16(field_scratch_3));
}
