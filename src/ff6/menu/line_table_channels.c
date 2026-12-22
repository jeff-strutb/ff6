/* The channels that change screen registers line by line: shaded windows, and the ending's ground. */
#include "ff6.h"

/*
 * A channel's mode: how many registers it writes at each step, and whether its table holds the values
 * themselves or the addresses of values. The bits of $43 say which channels the vertical blank turns on.
 */
enum {
    ONE_REGISTER = 0x00,
    FOUR_REGISTERS = 0x04,
    BY_ADDRESS = 0x40,
    ONE_REGISTER_TWICE = 0x02,
    TWO_REGISTERS_TWICE = 0x03,

    TABLES_BANK = 0xD4,
    CHANNEL_1 = 0x02,
    CHANNEL_2 = 0x04,
    CHANNEL_3 = 0x08,
    CHANNEL_4 = 0x10,
    CHANNELS_4_TO_7 = 0xF0
};

/* Channels 4 to 7 write the four numbers of the mode 7 matrix, each a word written byte by byte. */
static void matrix_modes(void)
{
    wr8(DMAP4, BY_ADDRESS | ONE_REGISTER_TWICE);
    wr8(DMAP5, BY_ADDRESS | ONE_REGISTER_TWICE);
    wr8(DMAP6, BY_ADDRESS | ONE_REGISTER_TWICE);
    wr8(DMAP7, BY_ADDRESS | ONE_REGISTER_TWICE);
}

static void matrix_registers(void)
{
    wr8(BBAD4, LO(M7A));
    wr8(BBAD5, LO(M7B));
    wr8(BBAD6, LO(M7C));
    wr8(BBAD7, LO(M7D));
}

/* The first and the last number of the matrix are the same, the angle's cosine. */
static void matrix_tables(u16 cosines, u16 sines, u16 negative_sines)
{
    wr16(A1T4L, cosines);
    wr16(A1T5L, sines);
    wr16(A1T6L, negative_sines);
    wr16(A1T7L, cosines);
}

static void matrix_table_banks(void)
{
    wr8(A1B4, TABLES_BANK);
    wr8(A1B5, TABLES_BANK);
    wr8(A1B6, TABLES_BANK);
    wr8(A1B7, TABLES_BANK);
}

/* The numbers themselves are in low work RAM, which bank 0 shows too. */
static void matrix_number_banks(void)
{
    wr8(DASB4, 0x00);
    wr8(DASB5, 0x00);
    wr8(DASB6, 0x00);
    wr8(DASB7, 0x00);
}

/*
 * @routine D4:CA1D MenuWindowShading
 * WHAT IT DOES: Gives the menu's windows their shading, light at the top and dark at the bottom.
 * HOW: Two channels change the colour sum on layer 2 down the picture. Channel 3 writes the grey to COLDATA,
 * from the table that the list at D4:CA7C names; channel 4 writes CGADSUB, from the list at D4:CA71, so
 * that the grey is added in the upper half of a window and taken away in the lower. The registers get
 * the setting for the first line: take away, from layer 2 alone, a grey of 0.
 * WAITS: no.
 * Entry: A is the arrangement of windows: 0 one shading for the whole screen, 1 the four windows
 * of the saved games, 2 the colosseum's. Exit: nothing.
 */
void MenuWindowShading(u8 arrangement)
{
    enum { NO_GREY = 0xE0, LAYER_2_TAKEN_FROM = 0x82, LAYERS_1_TO_3_AND_SPRITES = 0x17 };
    /* The index's high byte is the zero byte at $00. */
    u16 entry = W(rd8(zero_word), (u8)(arrangement << 1));
    u16 table;

    table = rd16(menu_shading_grey_tables + entry);
    wr16(A1T3L, table);
    table = rd16(menu_shading_sum_tables + entry);
    wr16(A1T4L, table);

    wr8(DMAP3, ONE_REGISTER);
    wr8(BBAD3, LO(COLDATA));
    wr8(A1B3, TABLES_BANK);
    wr8(DASB3, TABLES_BANK);
    wr8(A1B4, TABLES_BANK);
    wr8(DASB4, TABLES_BANK);
    wr8(DMAP4, ONE_REGISTER);
    wr8(BBAD4, LO(CGADSUB));
    set8(menu_table_channels, CHANNEL_3 | CHANNEL_4);

    wr8(CGWSEL, 0x80);
    wr8(CGADSUB, LAYER_2_TAKEN_FROM);
    wr8(TM, LAYERS_1_TO_3_AND_SPRITES);
    wr8(TS, LAYERS_1_TO_3_AND_SPRITES);
    wr8(COLDATA, NO_GREY);
}

/*
 * @routine D4:CB8F EndingGroundWholeChannels
 * WHAT IT DOES: Has the ending's turning ground fill the whole picture.
 * HOW: Channels 4 to 7 write the mode 7 matrix on every line, through three small tables at D4:CBE7 that
 * point at the numbers from $0604 (cosines), $07C6 (sines) and $0988 (the sines' negatives).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundWholeChannels(void)
{
    enum { COSINES = 0xCBE7, SINES = 0xCBEE, NEGATIVE_SINES = 0xCBF5 };

    matrix_modes();
    matrix_registers();
    matrix_tables(COSINES, SINES, NEGATIVE_SINES);
    matrix_table_banks();
    matrix_number_banks();
    set8(menu_table_channels, CHANNELS_4_TO_7);
}

/*
 * @routine D4:CBFC EndingGroundHorizonChannels
 * WHAT IT DOES: Has the ending show one part of the map upright in the upper 124 lines and the ground, turned
 * and slanting away, in the 100 below, with a haze that is brightest just above the line between them.
 * HOW: Channels 4 to 7 write the mode 7 matrix, through the tables at D4:CD25: one set of numbers for all of
 * the upper part, a new one on every line below. Channel 1 gives each part its own scroll, from
 * $7E:B68D and $7E:B691, and channel 2 its own centre, from $7E:B695 and $7E:B699. Channel 3 writes CGWSEL,
 * CGADSUB, COLDATA and SETINI from D4:CC98: a grey added to layer 1 that grows from line 99 on
 * and fades again, and after it the ground scenes' own setting, which takes the sprites' colours away.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundHorizonChannels(void)
{
    enum {
        HAZE = 0xCC98,
        COSINES = 0xCD25,
        SINES = 0xCD2C,
        NEGATIVE_SINES = 0xCD33,
        SCROLLS = 0xCD3A,
        CENTRES = 0xCD41,
        NUMBERS_BANK = 0x7E
    };

    wr8(DMAP1, BY_ADDRESS | TWO_REGISTERS_TWICE);
    wr8(DMAP2, BY_ADDRESS | TWO_REGISTERS_TWICE);
    matrix_modes();
    wr8(BBAD1, LO(BG1HOFS));
    wr8(BBAD2, LO(M7X));
    matrix_registers();
    wr16(A1T1L, SCROLLS);
    wr16(A1T2L, CENTRES);
    matrix_tables(COSINES, SINES, NEGATIVE_SINES);
    wr8(A1B1, TABLES_BANK);
    wr8(A1B2, TABLES_BANK);
    matrix_table_banks();
    matrix_number_banks();
    wr8(DASB1, NUMBERS_BANK);
    wr8(DASB2, NUMBERS_BANK);

    wr8(DMAP3, FOUR_REGISTERS);
    wr8(BBAD3, LO(CGWSEL));
    wr16(A1T3L, HAZE);
    wr8(A1B3, TABLES_BANK);
    wr8(DASB3, TABLES_BANK);
    set8(menu_table_channels, CHANNEL_1 | CHANNEL_2 | CHANNEL_3 | CHANNELS_4_TO_7);
}

/*
 * @routine D4:CE55 EndingGroundAndSpritesOnly
 * WHAT IT DOES: Has the ending scene in which the ground draws away show layer 1 and the sprites, no more.
 * HOW: Builds a table at $7E:9D89, twice 112 lines with the value $11, and lets channel 1 write it to TM. The
 * table has no end mark, but its 224 lines are the whole picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundAndSpritesOnly(void)
{
    enum { HALF_PICTURE = 112, LAYER_1_AND_SPRITES = 0x11 };

    wr8(menu_list_entries, HALF_PICTURE);
    wr8(menu_counted_list + 1, HALF_PICTURE);
    wr8(menu_counted_list, LAYER_1_AND_SPRITES);
    wr8(menu_counted_list + 2, LAYER_1_AND_SPRITES);
    wr8(DMAP1, ONE_REGISTER);
    wr8(BBAD1, LO(TM));
    wr16(A1T1L, PTR(menu_list_entries));
    wr8(A1B1, BANK(menu_list_entries));
    wr8(DASB1, BANK(menu_list_entries));
    set8(menu_table_channels, CHANNEL_1);
}
