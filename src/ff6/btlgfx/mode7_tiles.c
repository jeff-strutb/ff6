/* Turning ordinary tiles into the ones that mode 7 shows. */
#include "ff6.h"

/* Moves a byte one bit to the left in its place and gives the bit that came out. */
static u8 shift_out(u32 place)
{
    u8 bits = rd8(place);

    wr8(place, (u8)(bits << 1));
    return bits >> 7;
}

/*
 * @routine C2:C027 BattleGfxTilesForMode7
 * WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles of a byte for each dot.
 * HOW: The four bits of a dot are shifted out of the four planes, highest first. A dot that
 * is not clear gets $30 added, so that it takes the 16 colours from number $30 on. The bytes
 * go to every second place from $7F:C401 on, as mode 7 keeps its map in the others.
 * WAITS: no.
 * Entry: a and x, bank and address of the tiles; $14, how many. Exit: 0; $10 behind the
 * last tile.
 */
u16 BattleGfxTilesForMode7(u8 a, u16 x)
{
    enum { ROWS = 8, DOTS = 8, UPPER_PLANES = 16, COLOURS_FROM = 0x30 };
    u16 to = 0;

    wr8(display_scratch_2, a);
    wr16(display_scratch_1, x);
    do {
        wr8(display_scratch_5, ROWS);
        do {
            u16 dot;

            wr16(display_scratch_7, rd16(rd24(display_scratch_1)));
            wr16(display_scratch_6, rd16(rd24(display_scratch_1) + UPPER_PLANES));
            for (dot = 0; dot != DOTS; dot++) {
                u8 colour = shift_out(display_scratch_6 + 1);

                colour = (u8)(colour << 1);
                colour |= shift_out(display_scratch_6);
                colour = (u8)(colour << 1);
                colour |= shift_out(display_scratch_7 + 1);
                colour = (u8)(colour << 1);
                colour |= shift_out(display_scratch_7);
                if (colour != 0) {
                    colour |= COLOURS_FROM;
                }
                wr8(layer1_frame_maps + 1 + to, colour);
                to += 2;
            }
            wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + 2));
        } while (dec8(display_scratch_5) != 0);
        wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + UPPER_PLANES));
    } while (dec8(display_scratch_3) != 0);
    return 0;
}
