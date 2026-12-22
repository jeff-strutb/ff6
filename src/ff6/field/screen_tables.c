/* The HDMA tables the field screen is drawn from: laying them out on entering a map. */
#include "ff6.h"

/*
 * Each table has 27 entries of 3 bytes: a line count, 8 with the top bit set
 * for a new value every line, and a 16-bit pointer into bank $7E to the 8
 * lines' values. After them comes a count of $80, below the screen's end. The
 * pointers are what the rest of the field code changes. $0000 always holds a
 * zero word, which the loops start from.
 */
enum { TABLE_BYTES = 27 * 3 };

/* The table of the tilemap registers, which the two versions name apart. */
#if JP
#define TILEMAP_TABLE (tilemap_table + 48)
#else
#define TILEMAP_TABLE tilemap_table
#endif

/*
 * @routine C0:3821 FieldScreenTablesInit
 * WHAT IT DOES: Sets all eight HDMA channels for the field screen and builds
 * the tables they read, so that every 8 lines can have their own scroll,
 * tilemaps, layers, colour math and window shape.
 * HOW: Every channel reads pointers from its table in bank $7E and data from
 * the same bank. Channel by channel the registers fed are: 0 layer 2 scroll,
 * 7 mosaic and tilemap places, 4 layer 1 scroll, 3 layer 3 scroll, 2 the fixed
 * colour, 5 window 2's edges, 6 the layers on both screens, 1 colour math.
 * All the tables get the same line counts, the first entry one line less.
 * Then each table's pointers and data are filled in by a routine of its own.
 * The table at $7B40 gets counts too, but no channel is set to it here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldScreenTablesInit(void)
{
    static const struct {
        u32 mode_reg, port_reg, table_reg, bank_reg, data_bank_reg;
        u8 mode, port;
        u32 table;
    } channels[] = {
        {DMAP0, BBAD0, A1T0L, A1B0, DASB0, 0x43, LO(BG2HOFS), layer2_scroll_table},
        {DMAP7, BBAD7, A1T7L, A1B7, DASB7, 0x44, LO(MOSAIC), TILEMAP_TABLE},
        {DMAP4, BBAD4, A1T4L, A1B4, DASB4, 0x43, LO(BG1HOFS), layer1_scroll_table},
        {DMAP3, BBAD3, A1T3L, A1B3, DASB3, 0x43, LO(BG3HOFS), layer3_scroll_table},
        {DMAP2, BBAD2, A1T2L, A1B2, DASB2, 0x42, LO(COLDATA), fixed_colour_table},
        {DMAP5, BBAD5, A1T5L, A1B5, DASB5, 0x41, LO(WH2), window_shape_table},
        {DMAP6, BBAD6, A1T6L, A1B6, DASB6, 0x41, LO(TM), layers_table},
        {DMAP1, BBAD1, A1T1L, A1B1, DASB1, 0x41, LO(CGWSEL), colour_math_table},
    };
    static const u32 tables[] = {
        unused_colour_table, TILEMAP_TABLE, layer1_scroll_table, layer2_scroll_table, layer3_scroll_table, fixed_colour_table, window_shape_table, layers_table, colour_math_table,
    };
    enum {
        CHANNELS = sizeof channels / sizeof channels[0],
        TABLES = sizeof tables / sizeof tables[0],
        EIGHT_LINES = 0x88,
        SEVEN_LINES = 0x87,
        LAST_ENTRY = 0x80,
    };

    for (int i = 0; i < CHANNELS; i++) {
        wr8(channels[i].mode_reg, channels[i].mode);
        wr8(channels[i].port_reg, channels[i].port);
        wr16(channels[i].table_reg, PTR(channels[i].table));
        wr8(channels[i].bank_reg, 0x7E);
        wr8(channels[i].data_bank_reg, 0x7E);
    }

    u16 entry = rd16(zero_word);
    do {
        for (int i = 0; i < TABLES; i++) {
            wr8(tables[i] + entry, EIGHT_LINES);
        }
        entry += 3;
    } while (entry != TABLE_BYTES);
    for (int i = 0; i < TABLES; i++) {
        wr8(tables[i], SEVEN_LINES);
    }
    for (int i = 0; i < TABLES; i++) {
        wr8(tables[i] + entry, LAST_ENTRY);
    }

    FieldSpareTableInit();
    FieldScrollTablesInit();
    FieldTilemapRowsInit();
    FieldColourMathPointersInit();
    FieldColourMathSetsInit();
    (void)FieldShapeShowCopy();
    FieldShapeSetsInit();
    FieldLayersPointersInit();
    FieldLayersSetsInit();
    FieldFixedColourPointersInit();
    FieldFixedColourSetsInit();
}

/*
 * @routine C0:396B FieldSpareTableInit
 * WHAT IT DOES: Fills the pointers of the table at $7B40, which no channel is
 * set to, and the one block of 8 lines they all point at.
 * HOW: All 27 entries point at $8143, which gets eight greys from ROM, from
 * dark to light. The copy is 32 bytes long but there are only 16 of data, so
 * the first 16 bytes of the next routine's code follow them. It does no
 * harm, as nothing is shown from there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSpareTableInit(void)
{
    enum { COPIED_BYTES = 32 };

    for (u16 entry = rd16(zero_word); entry != TABLE_BYTES; entry += 3) {
        wr16(unused_colour_table + 1 + entry, PTR(unused_colour_lines));
    }
    for (u16 i = rd16(zero_word); i != COPIED_BYTES; i += 2) {
        wr16(unused_colour_lines + i, rd16(unused_greys + i));
    }
}

/*
 * @routine C0:39A8 FieldScreenSplitForText
 * WHAT IT DOES: If the event bit at $1ED8 bit 0 is set, lays the screen out
 * with the lowest 64 lines given over to the text layer alone, and the picture
 * above them darkened softly along its top and bottom edges.
 * HOW: Changes pointers in the tables made on entering the map: the fixed
 * colour and colour math of rows 1, 2, 17 and 18 (two
 * for each edge, a fixed colour subtracted that weakens line by line), and for
 * rows 19 to 26 the layers shown (layer 3 only), the scroll of layer 3, the
 * tilemaps and the colour math.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldScreenSplitForText(void)
{
    enum {
        LOWER_ROWS_BYTES = 8 * 3,
        TOP_EDGE = 0x8903,
        TOP_EDGE_LOWER = 0x8913,
        BOTTOM_EDGE = 0x8923,
        BOTTOM_EDGE_LOWER = 0x8933,
        SUBTRACT_FROM_ALL = 0x8C93,
        TEXT_LAYER_ONLY = 0x81A3,
        TEXT_SCROLL = 0x8733,
        TEXT_TILEMAPS = 0x8253,
        NO_COLOUR_ADDED = 0x8C73,
    };

    if ((rd8(event_flags + 88) & 1) == 0) {
        return;
    }
    wr16(fixed_colour_table + 4, TOP_EDGE);
    wr16(fixed_colour_table + 7, TOP_EDGE_LOWER);
    wr16(fixed_colour_table + 52, BOTTOM_EDGE);
    wr16(fixed_colour_table + 55, BOTTOM_EDGE_LOWER);
    wr16(colour_math_table + 4, SUBTRACT_FROM_ALL);
    wr16(colour_math_table + 7, SUBTRACT_FROM_ALL);
    wr16(colour_math_table + 52, SUBTRACT_FROM_ALL);
    wr16(colour_math_table + 55, SUBTRACT_FROM_ALL);
    for (u16 entry = rd16(zero_word); entry != LOWER_ROWS_BYTES; entry += 3) {
        wr16(layers_table + 58 + entry, TEXT_LAYER_ONLY);
        wr16(layer3_scroll_table + 58 + entry, TEXT_SCROLL);
        wr16(tilemap_table + VER(58, 106) + entry, TEXT_TILEMAPS);
        wr16(colour_math_table + 58 + entry, NO_COLOUR_ADDED);
    }
}
