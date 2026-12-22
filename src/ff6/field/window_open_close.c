/* The dialogue window opening and shutting, a step a frame. */
#include "ff6.h"

/*
 * The screen is drawn from HDMA tables of 27 entries, 3 bytes each: a line
 * count (8 lines) and a pointer to the 8 lines' settings. The window covers
 * nine entries. While it is there, the entries' own pointers are kept aside.
 */
enum { WINDOW_ROWS = 9, WINDOW_STEPS = 5, STEP_BYTES = WINDOW_ROWS * 2 };

struct row_table {
    u32 live;  /* pointers the screen is drawn from */
    u32 saved; /* where they wait while the window is there */
};

/* With the window's own background. */
static const struct row_table full_window[] = {
    {layer1_scroll_table + 1, layer1_scroll_table_saved}, /* layer 1 scroll */
    {layer3_scroll_table + 1, layer3_scroll_table_saved}, /* layer 3 scroll */
    {window_shape_table + 1, window_shape_table_saved}, /* window shape */
    {colour_math_table + 1, colour_math_table_saved}, /* colour math */
    {tilemap_table + VER(1, 49), tilemap_table_saved}, /* tilemaps */
    {fixed_colour_table + 1, fixed_colour_table_saved}, /* fixed colour */
    {layers_table + 1, layers_table_saved}, /* layers shown */
};

/* With the text alone over the map. */
static const struct row_table text_only[] = {
    {layer3_scroll_table + 1, layer3_scroll_table_saved},
    {window_shape_table + 1, window_shape_table_saved},
    {tilemap_table + VER(1, 49), tilemap_table_saved},
    {colour_math_table + 1, colour_math_table_saved},
    {layers_table + 1, layers_table_saved},
};

enum {
    FULL_TABLES = sizeof full_window / sizeof full_window[0],
    TEXT_TABLES = sizeof text_only / sizeof text_only[0],
};

static void save_row(const struct row_table *tables, int count, u16 row)
{
    for (int i = 0; i < count; i++) {
        wr16(tables[i].saved + row, rd16(tables[i].live + row));
    }
}

static void restore_row(const struct row_table *tables, int count, u16 row)
{
    for (int i = 0; i < count; i++) {
        wr16(tables[i].live + row, rd16(tables[i].saved + row));
    }
}

/* One row of the full window at this step; 0 in the table means not reached yet. */
static void show_full_row(u16 row, u16 step)
{
    u16 frame_scroll = rd16(window_step_frame_scroll + step);
    if (frame_scroll == 0) {
        return;
    }
    wr16(layer1_scroll_table + 1 + row, frame_scroll);
    wr16(layer3_scroll_table + 1 + row, rd16(window_step_text_scroll + step));
    wr16(window_shape_table + 1 + row, rd16(window_step_shape + step));
    wr16(colour_math_table + 1 + row, rd16(window_step_math + step));
    wr16(tilemap_table + VER(1, 49) + row, rd16(window_step_tilemaps + step));
    wr16(fixed_colour_table + 1 + row, rd16(window_step_colour + step));
    wr16(layers_table + 1 + row, rd16(window_step_layers + step));
}

/* The same for the text alone. */
static void show_text_row(u16 row, u16 step)
{
    enum { TEXT_LAYER_ONLY = 0x81A3, NO_COLOUR_ADDED = 0x8C73 };

    u16 text_scroll = rd16(window_step_text_scroll + step);
    if (text_scroll == 0) {
        return;
    }
    wr16(layer3_scroll_table + 1 + row, text_scroll);
    wr16(window_shape_table + 1 + row, rd16(window_step_shape + step));
    wr16(tilemap_table + VER(1, 49) + row, rd16(text_step_tilemaps + step));
    if ((rd16(event_flags + 88) & 1) != 0) {
        wr16(layers_table + 1 + row, TEXT_LAYER_ONLY);
    } else {
        wr16(colour_math_table + 1 + row, NO_COLOUR_ADDED);
        wr16(layers_table + 1 + row, rd16(text_step_layers + step));
    }
}

/*
 * @routine C0:3081 FieldWindowOpenClose
 * WHAT IT DOES: Takes the dialogue window one step further open or shut. It
 * is called once a frame; opening grows it from one row of 8 lines to nine.
 * HOW: $BA is the window's state (0 none, top bit set shutting, else opening),
 * $BB the step, 0 to 5, $BC the row of the screen it starts at. Each step has
 * nine words in the ROM tables, one for each row. Opening, a row that the
 * step reaches for the first time has its pointers saved, and every row
 * inside the window gets the window's. Shutting, the row's pointers are put
 * back in the same order of steps, backwards. $0564 says whether the window
 * has a background or is text over the map, which has fewer tables to change.
 * At step 5 opening does nothing more; shutting past step 0 clears $BA.
 * The high byte of A goes into both indexes; it is always 0.
 * WAITS: no.
 * Entry: a, only its high byte counts. Exit: A.
 */
u16 FieldWindowOpenClose(u16 a)
{
    u8 high = HI(a);

    u8 state = rd8(dialog_window_state);
    if (state == 0) {
        return W(high, 0);
    }
    u8 first_row = rd8(dialog_window_first_row);
    first_row = (u8)(first_row * 2 + rd8(dialog_window_first_row));
    u16 row = W(high, first_row);

    bool shutting = (rd8(dialog_window_state) & 0x80) != 0;
    u8 at = rd8(dialog_window_step);
    if (shutting) {
        if (at == 0) {
            wr8(dialog_window_state, 0);
            return W(high, 0);
        }
        dec8(dialog_window_step);
        at = rd8(dialog_window_step);
    } else if (at == WINDOW_STEPS) {
        return W(high, WINDOW_STEPS);
    }
    wr8(field_scratch_1, (u8)(at * 2));
    u16 step = W(high, at * STEP_BYTES);
    bool only_text = rd8(dialog_text_only) != 0;
    const struct row_table *tables = only_text ? text_only : full_window;
    int count = only_text ? TEXT_TABLES : FULL_TABLES;

    wr16(field_scratch_3, WINDOW_ROWS);
    do {
        bool first_reached = rd16(window_step_new_rows + step) != 0;
        if (shutting) {
            if (first_reached) {
                restore_row(tables, count, row);
            }
        } else {
            if (first_reached) {
                save_row(tables, count, row);
            }
            if (only_text) {
                show_text_row(row, step);
            } else {
                show_full_row(row, step);
            }
        }
        step += 2;
        row += 3;
    } while (dec16(field_scratch_3) != 0);

    if (!shutting) {
        inc8(dialog_window_step);
    }
    return 0;
}
