/* The ground of the world maps: its tiles, laid on the Mode 7 layer whole or a row or column at a time. */
#include "ff6.h"

/*
 * A map is bytes at $7F:0000, one for each square of 16 by 16 dots. The table at $7E:6F50 gives the four
 * characters of each kind of square: the two above, then the two below. The layer is 128 by 128 characters,
 * which is 64 by 64 squares.
 */
enum {
    LAYER_SQUARES = 64,
    VIEW_BACK = 0x0200,       /* the layer begins 512 dots up and left of the party */
    ONE_SQUARE = 0x1000,      /* 16 dots, counted in 1/256 */
    NOTHING_NEW = 0x8000,
    LAYER_ROWS = 0x3F00,      /* a row of squares is two rows of 128 characters */
    LAYER_COLUMNS = 0x007E
};

struct ground_map {
    u16 dots;                 /* wraps a place on the map, in dots */
    u8 row_shift;             /* from dots down to the start of a row */
    u16 row_bytes;
    u16 rows;                 /* wraps the start of a row */
    u16 columns;              /* wraps a column */
};

static const struct ground_map large_map = { 0x0FFF, 4, 0x0100, 0xFF00, 0x00FF };
static const struct ground_map small_map = { 0x07FF, 3, 0x0080, 0x3F80, 0x007F };

/* Offset in the table of characters of the square at `at` past the pointer in $5E. */
static u16 square_kind(u16 at)
{
    return (u16)((rd16(rd24(world_scratch_4) + at) & 0x00FF) * 4);
}

/* A new row at the edge the map scrolls in from. Hands back whether there is one. */
static bool new_row(const struct ground_map *map, u16 across, u16 down)
{
    u16 slot = (u16)((across >> 3) & LAYER_COLUMNS);
    u16 gone = rd16(world_gone_y);
    u16 column;

    if (!((u16)(gone - ONE_SQUARE) & 0x8000)) {
        wr16(world_gone_y, (u16)(rd16(world_gone_y) - ONE_SQUARE));
        wr16(world_scratch_4, (u16)(((down << map->row_shift) + (LAYER_SQUARES - 1) * map->row_bytes) & map->rows));
        wr16(world_row_to_send, (u16)(((down << 4) - 0x0100) & LAYER_ROWS));
    } else if (gone & 0x8000) {
        wr16(world_gone_y, (u16)(rd16(world_gone_y) + ONE_SQUARE));
        wr16(world_scratch_4, (u16)((down << map->row_shift) & map->rows));
        wr16(world_row_to_send, (u16)((down << 4) & LAYER_ROWS));
    } else {
        wr16(world_row_to_send, NOTHING_NEW);
        return false;
    }

    column = (u16)((across >> 4) & map->columns);
    wr16(world_loop_count_1, LAYER_SQUARES);
    do {
        u16 kind = square_kind(column);

        wr16(world_new_row_tiles + slot, rd16(world_tile_quarters + kind));
        wr16(world_new_row_tiles + 128 + slot, rd16(world_tile_quarters + 2 + kind));
        column = (u16)((column + 1) & map->columns);
        slot = (u16)((slot + 2) & 0x7F);
    } while (dec16(world_loop_count_1) != 0);
    return true;
}

/* A new column, if there is one. */
static void new_column(const struct ground_map *map, u16 across, u16 down)
{
    u16 slot = (u16)((down >> 3) & LAYER_COLUMNS);
    u16 gone = rd16(world_gone_x);
    u16 row;

    if (!((u16)(gone - ONE_SQUARE) & 0x8000)) {
        wr16(world_gone_x, (u16)(rd16(world_gone_x) - ONE_SQUARE));
        wr16(world_scratch_4, (u16)(((across >> 4) + LAYER_SQUARES - 1) & map->columns));
        wr16(world_column_to_send, (u16)(((across >> 3) - 2) & LAYER_COLUMNS));
    } else if (gone & 0x8000) {
        wr16(world_gone_x, (u16)(rd16(world_gone_x) + ONE_SQUARE));
        wr16(world_scratch_4, (u16)((across >> 4) & map->columns));
        wr16(world_column_to_send, (u16)((across >> 3) & LAYER_COLUMNS));
    } else {
        wr16(world_column_to_send, NOTHING_NEW);
        return;
    }

    row = (u16)((down << map->row_shift) & map->rows);
    wr16(world_loop_count_1, LAYER_SQUARES);
    do {
        u16 kind = square_kind(row);

        /* The left halves together and the right halves together, one character under the other. */
        wr8(world_new_column_left + slot, rd8(world_tile_quarters + kind));
        wr8(world_new_column_right + slot, rd8(world_tile_quarters + 1 + kind));
        wr8(world_new_column_left + 1 + slot, rd8(world_tile_quarters + 2 + kind));
        wr8(world_new_column_right + 1 + slot, rd8(world_tile_quarters + 3 + kind));
        row = (u16)((row + map->row_bytes) & map->rows);
        slot = (u16)((slot + 2) & 0x7F);
    } while (dec16(world_loop_count_1) != 0);
}

/* What scrolled in this frame: a row, or else a column. */
static void scroll_in(const struct ground_map *map)
{
    u16 across, down;

    wr8(world_scratch_5, 0x7F);
    across = (u16)((rd16(world_place_x) - VIEW_BACK) & map->dots);
    wr16(world_scratch_2, across);
    down = (u16)((rd16(world_place_y) - VIEW_BACK) & map->dots);
    wr16(world_scratch_3, down);

    if (new_row(map, across, down)) {
        wr16(world_column_to_send, NOTHING_NEW);
    } else {
        new_column(map, across, down);
    }
}

/* The 64 by 64 squares round the party as characters at $7E:2000. `down` is where they begin. */
static void lay_whole(const struct ground_map *map, u16 down)
{
    u16 across, slot, column;

    wr16(world_scratch_4, (u16)((down << map->row_shift) & map->rows));
    wr16(world_scratch_long_1, (u16)((down << 4) & LAYER_ROWS));
    across = (u16)((rd16(world_place_x) - VIEW_BACK) & map->dots);
    wr16(world_scratch_2, across);
    slot = (u16)(((across >> 3) & LAYER_COLUMNS) | rd16(world_scratch_long_1));
    column = (u16)((across >> 4) & map->columns);

    wr16(world_loop_count_1, LAYER_SQUARES);
    do {
        wr16(world_loop_count_2, LAYER_SQUARES);
        do {
            u16 kind = square_kind(column);

            wr16(tunnel_pictures + slot, rd16(world_tile_quarters + kind));
            wr16(tunnel_pictures + 128 + slot, rd16(world_tile_quarters + 2 + kind));
            column = (u16)((column + 1) & map->columns);
            slot = (u16)((slot + 2) & 0x3F7F);
        } while (dec16(world_loop_count_2) != 0);
        column = (u16)((column - LAYER_SQUARES) & map->columns);
        slot = (u16)((slot + 0x0100) & 0x3F7F);
        wr16(world_scratch_4, (u16)((rd16(world_scratch_4) + map->row_bytes) & map->rows));
    } while (dec16(world_loop_count_1) != 0);
}

/* The 16 KB at $7E:2000 to the low bytes of video memory from 0 on, by channel 0. */
static void send_whole(void)
{
    wr16(VMAIN, 0);
    wr16(VMADDL, 0);
    wr16(DMAP0, 0x1800);
    wr16(A1T0L, PTR(tunnel_pictures));
    wr16(A1B0, 0x007E);
    wr16(DAS0L, 0x4000);
    wr16(VTIMEH, 0x0100);
}

/*
 * @routine EE:3363 WorldGroundScrollLarge
 * WHAT IT DOES: On the large world maps, gets ready the row or the column of ground that comes into the
 * layer when the party has gone 16 dots.
 * HOW: $40 and $3C count how far the party has gone down and across, in 1/256 dot. When $40 has reached
 * 16 dots either way, they are taken off and the row of 64 squares at that edge is put as characters at
 * $7E:6D50, with its place in the layer in $44; $46 is then $8000, for no column, and a column waits for the
 * next frame. If there is no row, $44 is $8000 and $3C is looked at the same way for a column, at $7E:6E50
 * with its place in $46. The map is 256 by 256 squares and wraps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGroundScrollLarge(void)
{
    scroll_in(&large_map);
}

/*
 * @routine EE:34D5 WorldGroundLayLarge
 * WHAT IT DOES: Lays the whole ground layer round the party on the large world maps.
 * HOW: The 64 by 64 squares are put as characters at $7E:2000, each where the scrolling will look for it,
 * and sent to video memory by DMA. A word store to $420A starts the DMA with its high byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGroundLayLarge(void)
{
    u16 down;

    wr8(world_scratch_5, 0x7F);
    down = (u16)(rd16(world_place_y) - VIEW_BACK);
    wr16(world_scratch_3, down);
    lay_whole(&large_map, down);
    send_whole();
}

/*
 * @routine EE:358B WorldGroundScrollSmall
 * WHAT IT DOES: On the small world map, gets ready the row or the column of ground that comes into the
 * layer when the party has gone 16 dots.
 * HOW: The same as for the large maps, with a map of 128 by 128 squares.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGroundScrollSmall(void)
{
    scroll_in(&small_map);
}

/*
 * @routine EE:36FA WorldGroundLaySmall
 * WHAT IT DOES: Lays the whole ground layer round the party on the small world map.
 * HOW: The same as for the large maps, with a map of 128 by 128 squares.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGroundLaySmall(void)
{
    u16 down;

    wr8(world_scratch_5, 0x7F);
    down = (u16)((rd16(world_place_y) - VIEW_BACK) & small_map.dots);
    wr16(world_scratch_3, down);
    lay_whole(&small_map, down);
    send_whole();
}
