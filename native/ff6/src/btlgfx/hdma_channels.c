/* All that changes from line to line in the battle's picture: layers, scrolls, windows and colour. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

#include <string.h>

u16 battle_colours[256], battle_colours_kept[256];
PlaneValues battle_plane;
u8 scroll_choice[3];
LineWindows window_lines[SCREEN_LINES], window_lines_clean[SCREEN_LINES];
bool window_restore_asked;
u8 windowed_layers;
LineBlend line_blend[SCREEN_LINES];
bool line_effects_on;
bool layer_1_shows_ground;
bool plane_mirrored;
u8 plane_spin_scale;
bool member_arrow_hidden;
u8 display_random_next;

/*
 * @routine C1:03E2 BattleGfxPickBackgroundScroll
 * WHAT IT DOES: Picks by which of its lines the background is drawn: three of them have lower parts that scroll apart.
 */
void BattleGfxPickBackgroundScroll(void)
{
    switch (battle_background_shown) {
    case 0x0F:
    case 0x2C:
        scroll_choice[LAYER_2] = SCROLL_2_LOWER_PART_A;
        break;
    case 0x2E:
        scroll_choice[LAYER_2] = SCROLL_2_LOWER_PART_B;
        break;
    default:
        scroll_choice[LAYER_2] = SCROLL_2_32_LINES;
        break;
    }
}

/*
 * @routine C1:03A2 BattleGfxStartHdma
 * WHAT IT DOES: Sets all of this part's state as it is at a battle's start: no animation on the layers, the windows
 * open, nothing laid over the picture, all colours black. The waves of ripples are made apart, by
 * BattleGfxMakeWaveTables.
 */
void BattleGfxAnimScreenStart(void)
{
    memset(battle_colours, 0, sizeof battle_colours);
    memset(battle_colours_kept, 0, sizeof battle_colours_kept);
    memset(colour_amounts, 0, sizeof colour_amounts);
    picture_colours = 0;
    colour_wave_at = 0;
    colour_wave_darkness = 0;

    scroll_choice[LAYER_1] = SCROLL_1_ONE_LINE;
    scroll_choice[LAYER_2] = SCROLL_2_32_LINES;
    scroll_choice[LAYER_3] = SCROLL_3_ONE_LINE;
    memset(layer_1_lines, 0, sizeof layer_1_lines);
    memset(layer_3_lines, 0, sizeof layer_3_lines);
    memset(layer_1_line_shifts, 0, sizeof layer_1_line_shifts);
    memset(layer_2_line_shifts, 0, sizeof layer_2_line_shifts);
    memset(swirl_wave, 0, sizeof swirl_wave);
    background_wave_on = false;
    layer_1_shows_ground = false;
    layer_1_shakes_along = false;
    BattleGfxClearSwings();
    BattleGfxAnimWavesStop();
    BattleGfxAnimFallClear();

    for (int line = 0; line < SCREEN_LINES; line++) {
        bool in_picture = line < BATTLE_PICTURE_LINES;

        window_lines_clean[line] = (LineWindows){
            .menu = { in_picture ? WINDOW_LEFTMOST : 0, WINDOW_RIGHTMOST },
            .effect = { 0, WINDOW_RIGHTMOST }
        };
        window_lines[line] = window_lines_clean[line];
        line_blend[line] = (LineBlend){ 0 };
    }
    window_restore_asked = true;
    windowed_layers = 0;
    line_effects_on = false;
    round_window = (RoundWindow){ 0 };

    battle_plane = (PlaneValues){ 0 };
    plane_mirrored = false;
    plane_spin_scale = 0;
    member_arrow_hidden = false;
    display_random_next = 0;
}

/* What a row of the picture belongs to. The battle's picture fills all of it, and the windows lie over that: their rows
   are the windows' in the middle alone (MIDDLE_LEFT to MIDDLE_RIGHT), and beside them the battle's picture goes on. */
typedef enum { ROW_OF_PICTURE, ROW_OF_WINDOWS, ROW_OF_REELS } RowKind;

static RowKind row_kind(int line)
{
    enum { REELS_FIRST = BATTLE_PICTURE_LINES + 12, REELS_ROWS = 48 };

    if (line < BATTLE_PICTURE_LINES || line >= WINDOWS_END_LINE) {
        return ROW_OF_PICTURE;
    }
    if (slots_open && line >= REELS_FIRST && line < REELS_FIRST + REELS_ROWS) {
        return ROW_OF_REELS;
    }
    return ROW_OF_WINDOWS;
}

/* A field for each of the screen's lines, in the middle and at the sides. */
typedef struct LineField { s32 *middle, *sides; } LineField;

static LineField line_field(unsigned field)
{
    return (LineField){ picture_lines((nshvc_line_field)field), picture_lines_beside((nshvc_line_field)field) };
}

/* A line's value where the windows are, and that of the battle's picture everywhere else. */
static void put_line(LineField field, int line, s32 windows, s32 battle)
{
    field.middle[line] = row_kind(line) == ROW_OF_PICTURE ? battle : windows;
    field.sides[line] = battle;
}

/* A row less than 0 as in a mirror that stands above row 0, and as in a second one below the last. */
static int mirrored(int row, int rows)
{
    int at = (-1 - row) % (2 * rows);

    return at < rows ? at : 2 * rows - 1 - at;
}

/* The line of the original's picture that a line goes by: below the last of them as in a mirror that stands there. */
static int picture_line(int line)
{
    enum { LAST = BATTLE_PICTURE_LINES - 1 };

    return line <= LAST ? line : LAST - mirrored(LAST - line, BATTLE_PICTURE_LINES);
}

/* A row within so many that go round. */
static int row_in_round(int row, int rows)
{
    return (row % rows + rows) % rows;
}

/* The scroll that shows this row of a layer's map on a line. */
static s32 scroll_to_row(int line, int row)
{
    return row - line - 1;
}

/* The next background has been loaded in the present one's place, and its colours, which come a frame later, are there
   too. */
static bool next_is_present(void)
{
    return ground_loaded == next_ground_loaded
        && memcmp(background_colours_now, &battle_colours[COLOURS_GROUND], sizeof background_colours_now) == 0;
}

/* The background: above the screen, and where shaking bares what lies over its first row, it goes on
   (wide_ground_map_row); while the next one comes in from above, that one lies there. Below its last row it goes on
   too. */
static s32 ground_scroll(unsigned layer, int line, const LineScroll *own, const u8 *pattern, s32 *x)
{
    enum { ROUND = 256, SHAKEN_MOST = 16 };
    bool next_above = layer == LAYER_2 && next_background_above;
    int under = wide_ground_under(line);
    bool as_in_mirror = view.margin_rows == 0 || ground_above(ground_loaded) == ABOVE_NOTHING;
    int from = under < 0 && !next_above && as_in_mirror ? mirrored(under, BATTLE_PICTURE_LINES) : under;
    LineScroll scroll = own[pattern[from < 0 ? 0 : wide_ground_line(from)]];
    int row = scroll.y + from + 1;

    *x = scroll.x;
    /* Once the next one is there, nothing is left of the present one. */
    if (next_above && row >= 0 && scroll.y <= -GROUND_ROWS && next_is_present()) {
        return scroll_to_row(line, wide_ground_map_row(false, row + GROUND_ROWS));
    }
    if (next_above && (row < 0 || scroll.y <= -GROUND_ROWS)) {
        return scroll_to_row(line, wide_ground_map_row(true, row + GROUND_ROWS));
    }
    if (row < -SHAKEN_MOST && from >= 0) {
        row = row_in_round(row, ROUND);
    }
    return scroll_to_row(line, wide_ground_map_row(false, row));
}

/* An animation above the screen: what its layer has there, and past the layer's first row its mirror image if it
   reaches up to that one, as a beam from the sky does. Else nothing. */
static s32 animation_scroll_above(unsigned layer, int line, LineScroll top, int tile_dots, s32 *x)
{
    enum { ROWS = 32 };
    int height = ROWS * tile_dots;
    int top_row = ((top.y + 1) % height + height) % height, row = top_row + line;
    int first_row;

    *x = top.x;
    first_row = wide_layer_part(layer, x) * tile_dots;
    if (row >= 0) {
        return scroll_to_row(line, first_row + row);
    }
    if (wide_layer_row_blank(layer, *x, first_row, tile_dots)) {
        return scroll_to_row(line, wide_empty_part() * tile_dots);
    }
    row = mirrored(row, top_row + BATTLE_PICTURE_LINES);
    return scroll_to_row(line, first_row + row % height);
}

/* An animation below the original's picture: one that fills the screen goes on as in a mirror, as the background under
   it does. Else nothing. */
static s32 animation_scroll_below(unsigned layer, int line, const LineScroll *own, const u8 *pattern, int tile_dots,
                                  s32 *x)
{
    enum { ROWS = 32 };
    int from = picture_line(line), first_row;
    LineScroll scroll = own[pattern[from]];

    *x = scroll.x;
    first_row = wide_layer_part(layer, x) * tile_dots;
    if (!wide_layer_fills_screen(layer)) {
        return scroll_to_row(line, wide_empty_part() * tile_dots);
    }
    return scroll_to_row(line, first_row + row_in_round(scroll.y + from + 1, ROWS * tile_dots));
}

/* The scroll down of a layer of the battle's picture on any line, and the one across. */
static s32 battle_scroll(unsigned layer, int line, const LineScroll *own, int tile_dots, s32 *x)
{
    enum { ROWS = 32 };
    const u8 *pattern = scroll_patterns[scroll_choice[layer]];
    LineScroll scroll;
    int first_row;

    if (layer == LAYER_2 || (layer == LAYER_1 && layer_1_shows_ground)) {
        return ground_scroll(layer, line, own, pattern, x);
    }
    if (line < 0) {
        return animation_scroll_above(layer, line, own[pattern[0]], tile_dots, x);
    }
    if (line >= BATTLE_PICTURE_LINES) {
        return animation_scroll_below(layer, line, own, pattern, tile_dots, x);
    }
    scroll = own[pattern[line]];
    *x = scroll.x;
    first_row = wide_layer_part(layer, x) * tile_dots;
    return scroll_to_row(line, first_row + row_in_round(scroll.y + line + 1, ROWS * tile_dots));
}

/*
 * @routine C1:03FB BattleGfxPickScrollTables
 * WHAT IT DOES: Gives the three layers' scrolls to the picture, each line that of the layer's own line which its
 * pattern names. The windows' rows take their own, each layer's within the windows' rows of its map.
 */
static void show_scrolls(void)
{
    enum { TILE = 8, BIG_TILE = 16, WINDOW_DOTS = 32 * TILE };
    const LineScroll *const lines[] = { layer_1_lines, layer_2_lines, layer_3_lines };
    const bool big[] = { battle_look.big_tiles_1, false, battle_look.big_tiles_3 };

    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        const u8 *pattern = scroll_patterns[scroll_choice[layer]];
        int tile_dots = big[layer] ? BIG_TILE : TILE;
        s32 *x = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer));
        s32 *y = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer));
        s32 *x_beside = picture_lines_beside((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer));
        s32 *y_beside = picture_lines_beside((nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer));
        LineField tile_size = line_field(NSHVC_LINE_TILE_SIZE + layer);

        for (int line = picture_first_line(); line <= picture_last_line(); line++) {
            RowKind kind = row_kind(line);

            y_beside[line] = battle_scroll(layer, line, lines[layer], tile_dots, &x_beside[line]);
            x[line] = x_beside[line];
            y[line] = y_beside[line];
            if (kind != ROW_OF_PICTURE) {
                LineScroll scroll = lines[layer][pattern[line]];

                x[line] = layer == LAYER_1 && kind == ROW_OF_REELS ? REEL_COLUMNS * TILE : scroll.x;
                y[line] = scroll_to_row(line, WINDOW_ROWS * TILE + row_in_round(scroll.y + line + 1, WINDOW_DOTS));
            }
            if (line >= 0 && line < SCREEN_LINES) {
                put_line(tile_size, line, TILE, tile_dots);
            }
        }
    }
}

/* The turned picture in place of layer 1. */
static void show_plane(void)
{
    s32 *x = picture_lines(NSHVC_LINE_M7_SCROLL_X);
    s32 *y = picture_lines(NSHVC_LINE_M7_SCROLL_Y);
    const u8 *pattern = scroll_patterns[scroll_choice[LAYER_1]];

    for (int line = 0; line < SCREEN_LINES; line++) {
        unsigned own = pattern[line < BATTLE_PICTURE_LINES ? line : BATTLE_PICTURE_LINES - 1];

        x[line] = layer_1_lines[own].x;
        y[line] = layer_1_lines[own].y;
    }
    picture.mode7.a = battle_plane.a;
    picture.mode7.b = battle_plane.b;
    picture.mode7.c = battle_plane.c;
    picture.mode7.d = battle_plane.d;
    picture.mode7.centre_x = battle_plane.centre_x;
    picture.mode7.centre_y = battle_plane.centre_y;
    picture.mode7.outside = 0;          /* it repeats */
    picture.mode7.flip_x = plane_mirrored;
    picture.mode7.flip_y = false;
}

/*
 * @routine C1:02FA BattleGfxLoadHdma3And5
 * @routine C1:0373 BattleGfxLoadHdma6
 * WHAT IT DOES: Gives each line its mode, its layers and the blocks they are drawn in. The slot machine's rows have a
 * mode in which each column of layer 1 has a scroll of its own.
 */
static void show_modes_and_layers(void)
{
    enum { MODE_ORDINARY = 1, MODE_BY_COLUMN = 2, MODE_TURNED = 7, WHOLE_DOTS = 1 };
    LineField mode = line_field(NSHVC_LINE_MODE), layer_3_front = line_field(NSHVC_LINE_BG3_PRIORITY);

    for (int line = 0; line < SCREEN_LINES; line++) {
        RowKind kind = row_kind(line);
        bool of_picture = kind == ROW_OF_PICTURE;

        put_line(mode, line, kind == ROW_OF_REELS ? MODE_BY_COLUMN : MODE_ORDINARY,
                 battle_look.mode_7 ? MODE_TURNED : MODE_ORDINARY);
        put_line(layer_3_front, line, true, battle_look.layer_3_front);
        picture_line_set(LINE_SET_MAIN, (unsigned)line, of_picture ? battle_main_layers : menu_main_layers);
        picture_line_set(LINE_SET_SUB, (unsigned)line, of_picture ? battle_sub_layers : menu_sub_layers);
        picture_line_set_beside(LINE_SET_MAIN, line, battle_main_layers);
        picture_line_set_beside(LINE_SET_SUB, line, battle_sub_layers);
    }

    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        LineField mosaic = line_field(NSHVC_LINE_MOSAIC + (unsigned)layer);
        bool in_blocks = (battle_look.mosaic_layers & (SHOW_1 << layer)) != 0 && battle_look.mosaic > WHOLE_DOTS;

        for (int line = 0; line < SCREEN_LINES; line++) {
            put_line(mosaic, line, WHOLE_DOTS, in_blocks ? battle_look.mosaic : WHOLE_DOTS);
        }
    }
}

/* A window's edges in the battle's picture. Of the original's screen 8 dots at each side are never seen; a window that
   was opened from there to there, or from the first column on, is open all across. A shape's line that comes to reach
   as far has its own edges, so that a circle is round at the sides too. */
static LineEdges edges_in_picture(LineEdges edges)
{
    if ((edges.left == WINDOW_LEFTMOST || edges.left == 0) && edges.right == WINDOW_RIGHTMOST) {
        return (LineEdges){ PICTURE_LEFT, PICTURE_RIGHT };
    }
    return edges;
}

/* The windows. All layers are seen inside the menu's window only, those in windowed_layers inside the effect's
   instead. */
static void show_windows(void)
{
    enum { IN_MENU_WINDOW = NSHVC_WIN1 | NSHVC_WIN1_INVERT, IN_EFFECT_WINDOW = NSHVC_WIN2 | NSHVC_WIN2_INVERT };
    static const LineEdges middle_open = { 0, WINDOW_RIGHTMOST };
    LineField menu_left = line_field(NSHVC_LINE_WIN1_LEFT), menu_right = line_field(NSHVC_LINE_WIN1_RIGHT);
    LineField effect_left = line_field(NSHVC_LINE_WIN2_LEFT), effect_right = line_field(NSHVC_LINE_WIN2_RIGHT);

    for (int line = 0; line < SCREEN_LINES; line++) {
        LineEdges own_menu = line_effects_on ? window_lines[line].menu : EDGES_OPEN;
        LineEdges own_effect = line_effects_on ? middle_open : EDGES_SHUT;
        LineEdges menu = edges_in_picture(own_menu);
        LineEdges effect = edges_in_picture(line_effects_on ? window_lines[line].effect : EDGES_SHUT);

        if (row_kind(line) != ROW_OF_PICTURE) {     /* it is for the menus' hands alone there, see below */
            menu = own_menu;
        }
        put_line(menu_left, line, own_menu.left, menu.left);
        put_line(menu_right, line, own_menu.right, menu.right);
        put_line(effect_left, line, own_effect.left, effect.left);
        put_line(effect_right, line, own_effect.right, effect.right);
    }
    for (int layer = LAYER_1; layer <= LAYER_BACKDROP; layer++) {
        bool windowed = (windowed_layers & (SHOW_1 << layer)) != 0;
        LineField use = line_field(NSHVC_LINE_WIN_USE + (unsigned)layer);

        picture.window_use[layer] = windowed ? IN_EFFECT_WINDOW : IN_MENU_WINDOW;
        for (int line = 0; line < SCREEN_LINES; line++) {
            put_line(use, line, picture.window_use[layer], picture.window_use[layer]);
            /* beside the windows: the menus' hands and arrows reach over their edge as far as the original showed them,
               and the battle's picture is seen all across */
            if (row_kind(line) != ROW_OF_PICTURE) {
                use.sides[line] = layer == LAYER_SPRITES ? IN_MENU_WINDOW : windowed ? IN_EFFECT_WINDOW : 0;
            }
        }
    }
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.window_sub = 0;
}

/* What is laid over a line while the picture opens at the battle's start: a grey that is taken from everything. The
   light comes from the middle, so it reaches what lies below with the original's last line, and what lies above with its
   second: the first was never seen, and stays dark until the end. */
static LineBlend opening_blend(int line)
{
    enum { FIRST_LIT = 1, LAST = BATTLE_PICTURE_LINES - 1 };
    u16 dark = picture_opening.dark[line < FIRST_LIT ? FIRST_LIT : line < LAST ? line : LAST];

    return (LineBlend){
        .fixed = (u16)(dark | dark << 5 | dark << 10),
        .layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES,
        .subtract = true
    };
}

static void show_blends(void)
{
    LineField fixed = line_field(NSHVC_LINE_FIXED), subtract = line_field(NSHVC_LINE_SUBTRACT);
    LineField half = line_field(NSHVC_LINE_HALF), use_fixed = line_field(NSHVC_LINE_USE_FIXED);
    LineField layers = line_field(NSHVC_LINE_BLEND_LAYERS);
    LineField black = line_field(NSHVC_LINE_CLIP), off = line_field(NSHVC_LINE_PREVENT);

    for (int line = 0; line < SCREEN_LINES; line++) {
        LineBlend battle = line_effects_on ? line_blend[picture_line(line)] : opening_blend(line);
        LineBlend windows = !line_effects_on && line < OPENING_LINES ? opening_blend(line) : line_blend[line];

        put_line(fixed, line, windows.fixed, battle.fixed);
        put_line(subtract, line, windows.subtract, battle.subtract);
        put_line(half, line, windows.half, battle.half);
        put_line(use_fixed, line, !windows.with_sub, !battle.with_sub);
        put_line(layers, line, windows.layers, battle.layers);
        put_line(black, line, windows.black, battle.black);
        put_line(off, line, windows.off, battle.off);
    }
}

/*
 * @routine C1:0347 BattleGfxLoadHdma7
 * WHAT IT DOES: Gives the picture all that changes from line to line, once a frame.
 */
void BattleGfxShowLines(void)
{
    BattleGfxUpdateScrollTables();
    wide_layers_stand();
    wide_layers_make();
    show_modes_and_layers();
    show_scrolls();
    show_plane();
    show_windows();
    show_blends();
}
