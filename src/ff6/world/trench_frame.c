/* Riding the current of the trench under the sea: laying out the way ahead, frame by frame. */
#include "ff6.h"

/*
 * @routine EE:2326 WorldTrenchStep
 * WHAT IT DOES: One frame of the ride through the trench: brings in the next piece of the way when
 * the view has used up half of what is laid out, then moves on as the present piece asks.
 * HOW: The place along the piece in $36 runs through 64 columns. At 0 and at 32 the next piece of
 * the way, five bytes at the place in $34, is laid out in the half of the map that is not in view
 * (column $20 less the place). Its last byte is the kind of the piece, kept at $F0, which picks
 * the routine that moves the view.
 * WAITS: no.
 * Entry: place in the list of pieces in $34. Exit: nothing.
 */
void WorldTrenchStep(void)
{
    enum { HALF = 0x20, PIECE = 5 };
    u8 column = rd8(trench_row);
    u16 kind;

    if (column == 0 || column == HALF) {
        wr16(world_scratch_1, (u16)(HALF - rd16(trench_row)));
        wr16(world_scratch_7, rd16(world_place_x));
        WorldTrenchLoadStep();
        wr16(world_place_x, (u16)(rd16(world_place_x) + PIECE));
    }
    kind = (u16)((rd16(world_script_command) & 0x00FF) * 2);
    WorldTrenchOrderTable(kind, kind);
}
