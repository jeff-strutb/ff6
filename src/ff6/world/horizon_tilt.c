/* The sky and the horizon, which lean with the picture of the world map. */
#include "ff6.h"

/*
 * $83 is how far the picture leans, below zero for the other way, and $87 how many lines of ground there are
 * under the horizon. The table at $7E:B862 has a line of 32 bytes for every lean: the height of a slope at 32
 * places.
 */
enum {
    SCREEN_LINES = 0xE0,
    SLOPE_PLACES = 32,
    HAZE_ROWS = 5,
    HAZE_COLUMNS = 15
};

/* Where the slope for a lean begins in the table: the lean times 32, for any lean under 256. */
static u16 slope_line(u16 lean)
{
    return (u16)(W(LO(lean), HI(lean)) >> 3);
}

static u16 sky_lines(void)
{
    return (u16)(SCREEN_LINES - rd16(world_ground_lines));
}

/* The same scroll for eight lines of the picture. */
static void eight_lines(u16 at, u16 scroll)
{
    wr16(world_sky_line_scrolls + at, scroll);
    wr16(world_sky_line_scrolls + 2 + at, scroll);
    wr16(world_sky_line_scrolls + 4 + at, scroll);
    wr16(world_sky_line_scrolls + 6 + at, scroll);
    wr16(world_sky_line_scrolls + 8 + at, scroll);
    wr16(world_sky_line_scrolls + 10 + at, scroll);
    wr16(world_sky_line_scrolls + 12 + at, scroll);
    wr16(world_sky_line_scrolls + 14 + at, scroll);
}

/*
 * @routine EE:37B6 WorldSkyLeanLines
 * WHAT IT DOES: Gives every line of the sky its scroll across, so that the sky leans with the picture.
 * HOW: Eight lines at a time take the sky's scroll in $70 less the slope's height, or plus it for a lean
 * below zero; with no lean all lines have the same. The scrolls stand at $7E:690E, and the line table for
 * the HDMA at $BB is made here too: as many lines as there is sky, a new value on each, from $690E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSkyLeanLines(void)
{
    u16 lean = rd16(world_lean);
    u16 at = 0;

    if (lean != 0) {
        bool other_way = (lean & 0x8000) != 0;
        u16 slope = slope_line(other_way ? (u16)-lean : lean);

        wr16(world_loop_count_1, (u16)((u16)(sky_lines() + 8) >> 3));
        do {
            u16 scroll = (u16)(rd16(world_slopes + slope) & 0x00FF);

            if (other_way) {
                scroll = (u16)(scroll + rd16(world_backdrop_x));
            } else {
                wr16(world_scratch_1, scroll);
                scroll = (u16)(rd16(world_backdrop_x) - scroll);
            }
            eight_lines(at, scroll);
            at = (u16)(at + 16);
            slope++;
        } while (dec16(world_loop_count_1) != 0);
    } else {
        u16 lines = sky_lines();

        if (lines != 0) {
            u16 scroll = rd16(world_backdrop_x);

            for (; lines != 0; lines--) {
                wr16(world_sky_line_scrolls + at, scroll);
                at = (u16)(at + 2);
            }
        }
    }

    wr16(world_sky_table, (u16)(sky_lines() | 0x0080));
    wr16(world_sky_table + 1, PTR(world_sky_line_scrolls));
}

/* The sprites of the haze: five rows of fifteen, four bytes for each sprite. */
static const u32 haze_heights[HAZE_ROWS] = { world_sprites + 209, world_sprites + 269, world_sprites + 329, world_sprites + 389, (world_sprites + 449) };
static const u32 haze_tiles[HAZE_ROWS] = { world_sprites + 210, world_sprites + 270, world_sprites + 330, world_sprites + 390, (world_sprites + 450) };
static const u8 haze_level_tiles[HAZE_ROWS] = { 0x00, 0x04, 0x08, 0x0C, 0x20 };

/* The height in $58 for the first row, and 16 more for each row under it. */
static void set_heights(u16 sprite)
{
    u8 height = rd8(world_scratch_1);
    bool carry = false;
    int row;

    wr8(haze_heights[0] + sprite, height);
    for (row = 1; row < HAZE_ROWS; row++) {
        height = add8(height, 0x10, &carry);     /* a carry goes on into the next row's sum */
        wr8(haze_heights[row] + sprite, height);
    }
}

/* `kind` is 0 for a level piece, 1 for one that goes up and 2 for one that goes down. */
static void set_tiles(u16 sprite, u8 kind)
{
    int row;

    for (row = 0; row < HAZE_ROWS; row++) {
        wr8(haze_tiles[row] + sprite, (u8)(haze_level_tiles[row] + kind));
    }
}

/* Whether the slope has another height here than at the place looked at before. */
static bool slope_changes(u16 slope)
{
    u8 height = rd8(world_slopes + slope);

    if (height == rd8(world_scratch_2)) {
        return false;
    }
    wr8(world_scratch_2, height);
    return true;
}

/*
 * @routine EE:3888 WorldHorizonLeanSprites
 * WHAT IT DOES: Sets the heights and the tiles of the sprites that lie along the horizon, so that they follow
 * it when it leans.
 * HOW: There are five rows of fifteen sprites. With no lean every row is level. With one, the slope is
 * followed two places for each sprite: a change at the first of them takes the sloping tile, a change at
 * either moves the sprites after it one line, up for a lean above zero and down for one below. Above zero the
 * sprite's own height is set before its first change, below zero after it. The sums that make the heights of
 * the five rows are not cut off from each other, so a sum that passes 255 puts the rows under it one line
 * lower.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldHorizonLeanSprites(void)
{
    enum { FIRST_HEIGHT = 0xC0 };
    u16 lean = rd16(world_lean);
    u16 sprite = 0;
    u16 slope;

    if (lean == 0) {
        wr16(world_scratch_1, (u16)(FIRST_HEIGHT - rd16(world_ground_lines)));
        wr8(world_scratch_2, 0);
        do {
            int column;

            for (column = 0; column < HAZE_COLUMNS; column++) {
                wr8(world_sprites + 209 + sprite, rd8(world_scratch_1));
                wr8(world_sprites + 210 + sprite, rd8(world_scratch_2));
                sprite = (u16)(sprite + 4);
            }
            /* 0, 4, 8, $0C, then $20: the next line of the pictures. */
            wr8(world_scratch_2, (u8)((rd8(world_scratch_2) + 0x14) & 0x2F));
            wr8(world_scratch_1, (u8)(rd8(world_scratch_1) + 0x10));
        } while (sprite != HAZE_ROWS * HAZE_COLUMNS * 4);
        return;
    }

    if (!(lean & 0x8000)) {
        u16 height;

        slope = slope_line(lean);
        height = (u16)(FIRST_HEIGHT - rd16(world_ground_lines));
        wr16(world_scratch_1, (u16)(height + rd16(world_lean)));
        wr8(world_loop_count_1, HAZE_COLUMNS);
        wr8(world_scratch_2, rd8(world_slopes + slope));
        for (;;) {
            slope++;
            set_heights(sprite);
            if (slope_changes(slope)) {
                dec8(world_scratch_1);
                set_tiles(sprite, 1);
            } else {
                set_tiles(sprite, 0);
            }
            slope++;
            if (slope_changes(slope)) {
                dec8(world_scratch_1);
            }
            if (dec8(world_loop_count_1) == 0) {
                return;
            }
            sprite = (u16)(sprite + 4);
        }
    }

    slope = slope_line((u16)-lean);
    wr16(world_scratch_1, (u16)(FIRST_HEIGHT - rd16(world_ground_lines)));
    wr8(world_loop_count_1, HAZE_COLUMNS);
    wr8(world_scratch_2, rd8(world_slopes + slope));
    for (;;) {
        slope++;
        if (slope_changes(slope)) {
            inc8(world_scratch_1);
            set_tiles(sprite, 2);
        } else {
            set_tiles(sprite, 0);
        }
        set_heights(sprite);
        slope++;
        if (slope_changes(slope)) {
            inc8(world_scratch_1);
        }
        if (dec8(world_loop_count_1) == 0) {
            return;
        }
        sprite = (u16)(sprite + 4);
    }
}

/* The sky's scroll down, for the layer as a whole. */
static void set_sky_scroll(u8 scroll)
{
    wr8(BG2VOFS, scroll);
    wr8(BG2VOFS, 0);
}

/*
 * @routine EE:39FF WorldSkyLeanColumns
 * WHAT IT DOES: Gives the sky its scroll down, for each of its 32 columns, so that it leans with the picture.
 * HOW: Layer 2 is scrolled to the horizon, $87 less 100 lines (and less the lean itself, for a lean above
 * zero). The same number, with the slope's height at each column added or, for a lean below zero, taken off,
 * is written to the low bytes of the 32 words at $4C20 of video memory.
 * WAITS: no; it has to be called while video memory can be written.
 * Entry: nothing. Exit: nothing.
 */
void WorldSkyLeanColumns(void)
{
    enum { SKY_COLUMNS = 0x4C20, HORIZON_IN_SKY = 0x64 };
    u16 lean, slope;
    u8 scroll, column;

    wr16(VMAIN, 0);
    wr16(VMADDL, SKY_COLUMNS);
    lean = rd16(world_lean);

    if (lean == 0) {
        scroll = (u8)(LO(rd16(world_ground_lines)) - HORIZON_IN_SKY);
        set_sky_scroll(scroll);
        for (column = 0; column < SLOPE_PLACES; column++) {
            wr8(VMDATAL, scroll);
        }
    } else if (!(lean & 0x8000)) {
        wr16(world_scratch_2, lean);
        slope = slope_line(lean);
        scroll = (u8)(LO(rd16(world_ground_lines)) - HORIZON_IN_SKY);
        scroll = (u8)(scroll - rd8(world_scratch_2));
        wr8(world_scratch_1, scroll);
        set_sky_scroll(scroll);
        for (column = 0; column < SLOPE_PLACES; column++) {
            scroll = rd8(world_scratch_1);
            scroll = (u8)(scroll + rd8(world_slopes + slope));
            wr8(VMDATAL, scroll);
            slope++;
        }
    } else {
        slope = slope_line((u16)-lean);
        scroll = (u8)(LO(rd16(world_ground_lines)) - HORIZON_IN_SKY);
        wr8(world_scratch_1, scroll);
        set_sky_scroll(scroll);
        for (column = 0; column < SLOPE_PLACES; column++) {
            scroll = rd8(world_scratch_1);
            scroll = (u8)(scroll - rd8(world_slopes + slope));
            wr8(VMDATAL, scroll);
            slope++;
        }
    }
}
