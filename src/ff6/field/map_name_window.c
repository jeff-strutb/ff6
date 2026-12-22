/* The band of the screen where a map's name is shown: its window put in and taken out. */
#include "ff6.h"

/*
 * Scroll places, layers, colour arithmetic and window edges change down the
 * screen by HDMA. Each table has an entry for every 8 screen lines, three
 * bytes: a count and a pointer to the values in bank $7E. The places here are
 * the pointers. Before a window is put in, the pointers it covers are saved
 * in a second set of tables, which the text window uses too.
 */
enum { ENTRY = 3, NAME_ENTRIES = 4, NAME_TABLES = 7 };

struct hdma_pointers {
    u32 shown;                      /* pointers in use, from the band's first entry on */
    u32 saved;                      /* where they are kept meanwhile */
    u16 window[NAME_ENTRIES];       /* what they are while the name is shown */
};

static const struct hdma_pointers name_band[NAME_TABLES] = {
    /* scroll places of layers 1 and 2 */
    { layer1_scroll_table + 4, layer1_scroll_table_saved + 3, { 0x8533, 0x8533, 0x8533, 0x8553 } },
    /* scroll place of layer 3 */
    { layer3_scroll_table + 4, layer3_scroll_table_saved + 3, { 0x8573, 0x8583, 0x8593, 0x85A3 } },
    /* left and right edges of window 2 */
    { window_shape_table + 4, window_shape_table_saved + 3, { 0x8CA3, 0x8CA3, 0x8CA3, 0x8CA3 } },
    /* what colour arithmetic is done, and where */
    { colour_math_table + 4, colour_math_table_saved + 3, { 0x8BD3, 0x8BE3, 0x8BF3, 0x8C03 } },
    /* mosaic, and where the layers' tilemaps are */
    { tilemap_table + VER(4, 52), tilemap_table_saved + 3, { 0x81B3, 0x81B3, 0x81B3, 0x81B3 } },
    /* the fixed colour */
    { fixed_colour_table + 4, fixed_colour_table_saved + 3, { 0x8A43, 0x8A53, 0x8A63, 0x8A73 } },
    /* which layers are on the main and sub screen */
    { layers_table + 4, VER(layers_table_saved + 3, layers_table_saved + 3), { 0x8183, 0x8183, 0x8183, 0x8183 } },
};

/*
 * @routine C0:2EA8 MapNameOpenWindow
 * WHAT IT DOES: Puts the window for a map's name on the screen, 32 lines high,
 * from line 8 on, and saves what was there.
 * HOW: Of each of seven HDMA tables four pointers are saved and then turned
 * to the window's own values. The original writes all 56 moves out one by one.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapNameOpenWindow(void)
{
    for (int table = 0; table < NAME_TABLES; table++) {
        const struct hdma_pointers *p = &name_band[table];
        for (int i = 0; i < NAME_ENTRIES; i++) {
            wr16(p->saved + i * ENTRY, rd16(p->shown + i * ENTRY));
        }
    }
    for (int table = 0; table < NAME_TABLES; table++) {
        const struct hdma_pointers *p = &name_band[table];
        for (int i = 0; i < NAME_ENTRIES; i++) {
            wr16(p->shown + i * ENTRY, p->window[i]);
        }
    }
    return 0;
}

/*
 * @routine C0:2FED MapNameCloseWindow
 * WHAT IT DOES: Takes the window with the map's name off the screen, if there
 * is one. It goes when an event is started on the map, and when
 * its own clock runs out.
 * HOW: Puts the saved pointers back into the seven HDMA tables, then clears
 * the flag, the clock at $0567 and the state of the text at $0568.
 * WAITS: no.
 * Entry: a's high byte is handed back when there is no such window. Exit: 9,
 * or a with 0 in its low byte when there was nothing to do.
 */
u16 MapNameCloseWindow(u16 a)
{
    u8 shown = rd8(map_name_wanted);
    if (shown == 0) {
        return W(HI(a), 0);
    }

    u16 at = rd16(zero_word);        /* a word that is always 0 */
    do {
        for (int table = 0; table < NAME_TABLES; table++) {
            wr16(name_band[table].shown + at, rd16(name_band[table].saved + at));
        }
        at = (u16)(at + ENTRY);
    } while (at != NAME_ENTRIES * ENTRY);

    wr8(map_name_wanted, 0);
    wr8(map_name_clock, 0);
    wr8(dialog_state, 0);
    wr8(dialog_clear_step, 9);
    return 9;
}

/*
 * @routine C0:3040 FieldSaveWindowBand
 * WHAT IT DOES: Saves eight entries, 64 screen lines, of six HDMA tables from
 * the text window's top line on. Nothing calls it: the opening of the text
 * window saves its entries itself.
 * HOW: The first entry is the number at $BC. The table of what is on the main and sub screen is left out.
 * WAITS: no.
 * Entry: a's high byte would be added to the offset times 256. Exit: nothing.
 */
void FieldSaveWindowBand(u16 a)
{
    enum { TABLES = 6, ENTRIES = 8 };
    static const u32 shown[TABLES] = { tilemap_table + VER(1, 49), layer1_scroll_table + 1, layer3_scroll_table + 1, window_shape_table + 1, fixed_colour_table + 1, (colour_math_table + 1) };
    static const u32 saved[TABLES] = { tilemap_table_saved, layer1_scroll_table_saved, layer3_scroll_table_saved, window_shape_table_saved, fixed_colour_table_saved, colour_math_table_saved };

    u8 twice = (u8)(rd8(dialog_window_first_row) * 2);
    u16 at = W(HI(a), (u8)(twice + rd8(dialog_window_first_row)));

    for (int i = 0; i < ENTRIES; i++) {
        for (int table = 0; table < TABLES; table++) {
            wr16(saved[table] + at, rd16(shown[table] + at));
        }
        at = (u16)(at + ENTRY);
    }
}
