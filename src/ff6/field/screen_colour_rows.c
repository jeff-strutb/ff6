/* The field screen's rows of fixed colour and colour math, and the dialogue window's shading. */
#include "ff6.h"

/* The HDMA tables' entries: 27 of 3 bytes, the pointer after the line count. */
enum { TABLE_BYTES = 27 * 3 };

/* A set is 8 lines of two bytes. */
enum { LINE_BYTES = 2, SET_BYTES = 8 * LINE_BYTES };

static void work_ram_port_at(u16 place)
{
    wr16(WMADDL, place);
    wr8(WMADDH, 0x7E);
}

/*
 * @routine C0:3C33 FieldFixedColourPointersInit
 * WHAT IT DOES: Gives every row of the screen no fixed colour.
 * HOW: Points the 27 entries of the fixed colour table at the set in $8753.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldFixedColourPointersInit(void)
{
    enum { NO_COLOUR = 0x8753 };

    for (u16 entry = rd16(zero_word); entry != TABLE_BYTES; entry += 3) {
        wr16(fixed_colour_table + 1 + entry, NO_COLOUR);
    }
}

/*
 * @routine C0:3C50 FieldFixedColourSetsInit
 * WHAT IT DOES: Builds the lines of fixed colour: none, the dialogue window's
 * shading at each of its sizes, and two fades for a picture with soft edges.
 * HOW: Sent through the work RAM port. A line's two bytes go one after the
 * other to the fixed colour register, so each value is there twice. $8943 on
 * holds 200 lines from ROM, the shading for a window of 9, 7, 5, 3 and 1 rows;
 * $8903 16 lines from strong to weak; $8923 the same 16 the other way round.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldFixedColourSetsInit(void)
{
    enum {
        NO_COLOUR = 0x8753,
        WINDOW_SHADES = 0x8943,
        WINDOW_LINES = (9 + 7 + 5 + 3 + 1) * 8,
        FADE_WEAKER = 0x8903,
        FADE_STRONGER = 0x8923,
        FADE_LINES = 16,
        ALL_COLOURS_ZERO = 0xE0,
    };

    work_ram_port_at(NO_COLOUR);
    for (u16 line = rd16(zero_word); line != 8; line++) {
        wr8(WMDATA, ALL_COLOURS_ZERO);
        wr8(WMDATA, 0x00);
    }

    work_ram_port_at(WINDOW_SHADES);
    for (u16 line = rd16(zero_word); line != WINDOW_LINES; line++) {
        wr8(WMDATA, rd8(window_shade_colours + line));
        wr8(WMDATA, rd8(window_shade_colours + line));
    }

    work_ram_port_at(FADE_WEAKER);
    for (u16 line = rd16(zero_word); line != FADE_LINES; line++) {
        u8 colour = rd8(soft_edge_colours + line);
        wr8(WMDATA, colour);
        wr8(WMDATA, colour);
    }

    work_ram_port_at(FADE_STRONGER);
    for (u16 left = FADE_LINES; left != 0; left--) {
        u8 colour = rd8(soft_edge_colours_end_base + left);
        wr8(WMDATA, colour);
        wr8(WMDATA, colour);
    }
}

/*
 * @routine C0:3D9F FieldColourMathPointersInit
 * WHAT IT DOES: Gives every row of the screen the map's own colour math.
 * HOW: Points the 27 entries of the colour math table at the set in $8C63.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldColourMathPointersInit(void)
{
    enum { MAP_MATH = 0x8C63 };

    for (u16 entry = rd16(zero_word); entry != TABLE_BYTES; entry += 3) {
        wr16(colour_math_table + 1 + entry, MAP_MATH);
    }
}

/*
 * @routine C0:3DBC FieldColourMathSetsInit
 * WHAT IT DOES: Builds the lines of colour math: the map's own, the dialogue
 * window's at each of its sizes, and three for text and soft edges.
 * HOW: A line is two bytes, how the math works and which layers it is for.
 * $8C63 has the map's, from $50 and $4E; $8C73 the same for no layer; $8C83
 * adds on every layer, $8C93 subtracts. $8AD3 on is the shading of a window of
 * 9, 7, 5, 3 and 1 rows: the upper half of each adds the fixed colour to layer
 * 1, the lower half subtracts it, which is why the halves are counted in
 * pieces of 4 lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldColourMathSetsInit(void)
{
    enum {
        WINDOW_SETS = 9 + 7 + 5 + 3 + 1,
        HALF_SET_BYTES = SET_BYTES / 2,
        USE_FIXED_COLOUR = 0x20,
        SUBTRACT = 0x80,
        ON_LAYER_1 = 0x01,
        ON_EVERY_LAYER = 0x1F,
    };
    static const u8 window_rows[] = {9, 7, 5, 3, 1};
    enum { WINDOW_SIZES = sizeof window_rows };

    for (u16 line = rd16(zero_word); line != SET_BYTES; line += LINE_BYTES) {
        u8 how = rd8(colour_math_control);
        wr8(colour_math_set_map + line, how);
        wr8(colour_math_set_none + line, how);
        wr8(colour_math_set_map + 1 + line, rd8(colour_math_layers));
        wr8(colour_math_set_none + 1 + line, 0);
        for (u16 set = 0; set < WINDOW_SETS; set++) {
            wr8(window_shade_math + set * SET_BYTES + line, USE_FIXED_COLOUR);
        }
        wr8(colour_math_set_add + line, USE_FIXED_COLOUR);
        wr8(colour_math_set_subtract + line, USE_FIXED_COLOUR);
    }

    for (u16 line = rd16(zero_word); line != HALF_SET_BYTES; line += LINE_BYTES) {
        /* Of each size the upper half first adds, the lower half subtracts. */
        u32 piece = window_shade_math + 1 + line;
        for (int size = 0; size < WINDOW_SIZES; size++) {
            for (int i = 0; i < window_rows[size]; i++) {
                wr8(piece + i * HALF_SET_BYTES, ON_LAYER_1);
            }
            piece += window_rows[size] * SET_BYTES;
        }
        wr8(colour_math_set_add + 1 + line, ON_EVERY_LAYER);
        wr8(colour_math_set_add + 9 + line, ON_EVERY_LAYER);
        piece = window_shade_math + 1 + line;
        for (int size = 0; size < WINDOW_SIZES; size++) {
            for (int i = window_rows[size]; i < 2 * window_rows[size]; i++) {
                wr8(piece + i * HALF_SET_BYTES, SUBTRACT | ON_LAYER_1);
            }
            piece += window_rows[size] * SET_BYTES;
        }
        wr8(colour_math_set_subtract + 1 + line, SUBTRACT | ON_EVERY_LAYER);
        wr8(colour_math_set_subtract + 9 + line, SUBTRACT | ON_EVERY_LAYER);
    }
}
