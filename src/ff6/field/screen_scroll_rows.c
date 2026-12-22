/* The field screen's rows of scroll: the layers' places, waves on them, and the dialogue window's. */
#include "ff6.h"

/*
 * A line's scroll is four bytes, across then down, and an HDMA set is 8
 * lines. $0000 always holds a zero word, which the loops start from.
 */
enum { LINE_BYTES = 4, SET_BYTES = 8 * LINE_BYTES };

/* No scroll across, and the same scroll down, for one set. */
static void put_level_set(u32 across_place, u32 down_place, u16 down)
{
    for (u16 line = rd16(zero_word); line != SET_BYTES; line += LINE_BYTES) {
        wr16(down_place + line, down);
        wr16(across_place + line, 0);
    }
}

/*
 * @routine C0:4032 FieldScrollTablesInit
 * WHAT IT DOES: Points the rows of the three scroll tables at the layers'
 * lines, and builds the scroll the dialogue window's frame and text need.
 * HOW: Layers 1 and 2 have 16 lines each that repeat down the screen, two sets
 * that take turns; layer 3 has 8. That is 26 rows; row 0 is left alone. The
 * window's lines come next: $8313 no scroll, then 128 lines that squeeze the
 * frame while it opens, 56 for 7 rows, 40 for 5, 24 for 3 and 8 for 1; $8533
 * and $8553 two even sets; $8573 32 lines and $85F3 72 lines that space out the
 * lines of text; $8713 and $8733 even sets that bring the text elsewhere on the
 * screen. The ROM tables' high bytes are not used: only the low 8 bits
 * matter, as the maps are 256 lines high there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldScrollTablesInit(void)
{
    enum {
        LAYER1_LINES = 0x8273,
        LAYER2_LINES = 0x82B3,
        LAYER3_LINES = 0x82F3,
        CLEARED_BYTES = 0x220,
        SQUEEZE_LINES = 56 + 40 + 24 + 8,
        TEXT_LINES = 72,
        OTHER_TEXT_LINES = 32,
    };

    for (u16 pair = rd16(zero_word); pair != 13 * 6; pair += 6) {
        wr16(layer1_scroll_table + 4 + pair, LAYER1_LINES);
        wr16(layer1_scroll_table + 7 + pair, LAYER1_LINES + SET_BYTES);
        wr16(layer2_scroll_table + 4 + pair, LAYER2_LINES);
        wr16(layer2_scroll_table + 7 + pair, LAYER2_LINES + SET_BYTES);
        wr16(layer3_scroll_table + 4 + pair, LAYER3_LINES);
        wr16(layer3_scroll_table + 7 + pair, LAYER3_LINES);
    }

    for (u16 i = rd16(zero_word); i != CLEARED_BYTES; i += 2) {
        wr16(frame_scroll_open + i, 0);
    }
    u16 line = rd16(zero_word);
    u16 to = line;
    do {
        wr16(frame_scroll_squeezed + 2 + to, rd16(window_squeeze_scroll + line) & 0xFF);
        to += LINE_BYTES;
        line++;
    } while (line != SQUEEZE_LINES);

    u16 from = rd16(zero_word);
    to = from;
    do {
        wr16(dialog_text_scroll + to, 0);
        wr16(dialog_text_scroll + 2 + to, rd16(window_text_line_scroll + from) & 0xFF);
        from += 2;
        to += LINE_BYTES;
    } while (to != TEXT_LINES * LINE_BYTES);

    from = rd16(zero_word);
    to = from;
    do {
        wr16(title_text_scroll + to, 0);
        wr16(title_text_scroll + 2 + to, rd16(window_text_line_scroll_b + from) & 0xFF);
        from += 2;
        to += LINE_BYTES;
    } while (to != OTHER_TEXT_LINES * LINE_BYTES);

    for (u16 i = rd16(zero_word); i != SET_BYTES; i += 2) {
        wr16(title_frame_scroll + i, 0);
    }
    for (u16 i = rd16(zero_word); i != SET_BYTES; i += LINE_BYTES) {
        wr16(title_frame_scroll + 32 + i, 0);
        wr16(title_frame_scroll + 34 + i, 0x28);
    }
    put_level_set(spare_text_scroll, spare_text_scroll + 2, 0xB0);
    put_level_set(low_text_scroll, low_text_scroll + 2, 0xB8);
}

/* The same value for so many lines, every fourth byte. */
static void put_lines(u32 first, u16 lines, u16 value)
{
    for (u16 line = 0; line < lines; line++) {
        wr16(first + line * LINE_BYTES, value);
    }
}

/* A value that sways from line to line by the words of a wave table. */
static void put_waving_lines(u32 first, u16 lines, u16 value, u32 wave)
{
    for (u16 line = 0; line < lines; line++) {
        wr16(first + line * LINE_BYTES, (u16)(value + rd16(wave + line * 2)));
    }
}

/*
 * @routine C0:42B6 FieldScrollUpdate
 * WHAT IT DOES: Brings the three layers' scroll to the screen. It runs every
 * vertical blank.
 * HOW: Layer 2 goes straight to its registers, down with its shake offset.
 * Then the 16 lines of layers 1 and 2 and the 8 of layer 3 are written with
 * the scroll across less 8, as the screen starts 8 dots into the map. The
 * scroll down has the shake offset too, and for a layer whose bit in $0521 is
 * set the lines sway by a wave table: bit 4 layer 1, bit 3 layer 2 (its lines
 * down are only written then, as its HDMA is off otherwise), bit 2 layer 3.
 * The wave moves on with the frame counter, every 2 frames, or 8 for layer 3,
 * and with the scroll, so that it stays with the map. Layer 3 without a wave
 * uses the zeros after its table. A waving layer 1 or 2 loses its shake.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldScrollUpdate(void)
{
    enum {
        LAYER1_WAVES = 0x10,
        LAYER2_WAVES = 0x08,
        LAYER3_WAVES = 0x04,
        LEFT_MARGIN = 8,
        NO_WAVE = 0x20,
    };

    u16 scroll = (u16)(rd16(layer2_scroll_x) - LEFT_MARGIN);
    wr8(BG2HOFS, LO(scroll));
    wr8(BG2HOFS, HI(scroll));
    scroll = rd16(layer2_scroll_y);
    scroll = (u16)(scroll + rd16(shake_layer_2));
    wr8(BG2VOFS, LO(scroll));
    wr8(BG2VOFS, HI(scroll));

    put_lines(layer1_scroll_lines, 16, (u16)(rd16(layer1_scroll_x) - LEFT_MARGIN));
    put_lines(layer2_scroll_lines, 16, (u16)(rd16(layer2_scroll_x) - LEFT_MARGIN));
    put_lines(layer3_scroll_lines, 8, (u16)(rd16(layer3_scroll_x) - LEFT_MARGIN));
    scroll = rd16(layer1_scroll_y);
    scroll = (u16)(scroll + rd16(shake_layer_1));
    put_lines(layer1_scroll_lines + 2, 16, scroll);

    if ((rd8(map_flags) & LAYER1_WAVES) != 0) {
        u8 phase = rd8(field_frame_count_2) >> 1;
        phase = (u8)(phase + rd8(layer1_scroll_y)) & 15;
        put_waving_lines(layer1_scroll_lines + 2, 16, rd16(layer1_scroll_y), wave_table + phase * 2);
    }
    if ((rd8(map_flags) & LAYER2_WAVES) != 0) {
        u8 phase = rd8(field_frame_count_2) >> 1;
        phase = (u8)(phase + rd8(layer2_scroll_y) + 8) & 15;
        put_waving_lines(layer2_scroll_lines + 2, 16, rd16(layer2_scroll_y), wave_table + phase * 2);
    }

    u8 phase = rd8(field_frame_count_2) >> 3;
    u16 wave = ((phase + rd8(layer3_scroll_y)) & 7) * 2;
    if ((rd8(map_flags) & LAYER3_WAVES) == 0) {
        wave = NO_WAVE;
    }
    scroll = rd16(layer3_scroll_y);
    scroll = (u16)(scroll + rd16(shake_layer_3));
    put_waving_lines(layer3_scroll_lines + 2, 8, scroll, layer3_wave_table + wave);
    return 0;
}
