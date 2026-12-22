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

/* What a row of the picture belongs to. Above the screen the battle's picture goes on, below the windows their ground.
   */
typedef enum { ROW_OF_PICTURE, ROW_OF_WINDOWS, ROW_OF_REELS, ROW_BELOW } RowKind;
enum { WINDOWS_END = BATTLE_PICTURE_LINES + 64 };

static RowKind row_kind(int line)
{
    enum { REELS_FIRST = BATTLE_PICTURE_LINES + 12, REELS_ROWS = 48 };

    if (line < BATTLE_PICTURE_LINES) {
        return ROW_OF_PICTURE;
    }
    if (line >= WINDOWS_END) {
        return ROW_BELOW;
    }
    if (slots_open && line >= REELS_FIRST && line < REELS_FIRST + REELS_ROWS) {
        return ROW_OF_REELS;
    }
    return ROW_OF_WINDOWS;
}

/* A row less than 0 as in a mirror that stands above row 0, and as in a second one below the last. */
static int mirrored(int row, int rows)
{
    int at = (-1 - row) % (2 * rows);

    return at < rows ? at : 2 * rows - 1 - at;
}

/* The scroll that shows a layer's scroll on this line within the picture's rows of its map or within the windows' rows,
   which each go round at their end. The line shows the row after its scroll (video/picture.h). */
static s32 scroll_in_rows(int line, s16 scroll, int first_row, int tile_dots)
{
    enum { ROWS = 32 };
    int height = ROWS * tile_dots;
    int row = (scroll + line + 1) % height;

    if (row < 0) {
        row += height;
    }
    return first_row * tile_dots + row - line - 1;
}

/* The scroll that shows this row of a layer's map on a line. */
static s32 scroll_to_row(int line, int row)
{
    return row - line - 1;
}

/* The background: above the screen, and where shaking bares what lies over its first row, it goes on as in a mirror;
   while the next one comes in from above, that one lies there. */
static s32 ground_scroll(unsigned layer, int line, const LineScroll *own, const u8 *pattern, s32 *x)
{
    enum { TILE = 8, ROWS = 152, NEXT_FIRST = 256 - ROWS, SHAKEN_MOST = 16 };
    int from = line < 0 && !(layer == LAYER_2 && next_background_above) ? mirrored(line, BATTLE_PICTURE_LINES) : line;
    LineScroll scroll = own[pattern[from < 0 ? 0 : from]];
    int row = scroll.y + from + 1, first_row;

    *x = scroll.x;
    first_row = wide_layer_part(layer, x);
    if (row >= 0 || (row < -SHAKEN_MOST && from >= 0 && !next_background_above)) {
        return scroll_in_rows(from, scroll.y, first_row, TILE) + from - line;
    }
    if (layer == LAYER_2 && next_background_above) {
        row = row >= -ROWS ? ROWS + row : mirrored(row + ROWS, ROWS);
        return scroll_to_row(line, wide_next_ground_part() * TILE + NEXT_FIRST + row);
    }
    return scroll_to_row(line, first_row * TILE + mirrored(row, ROWS));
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

/*
 * @routine C1:03FB BattleGfxPickScrollTables
 * WHAT IT DOES: Gives the three layers' scrolls to the picture, each line that of the layer's own line which its
 * pattern names.
 */
static void show_scrolls(void)
{
    enum { TILE = 8, BIG_TILE = 16 };
    const LineScroll *const lines[] = { layer_1_lines, layer_2_lines, layer_3_lines };
    const bool big[] = { battle_look.big_tiles_1, false, battle_look.big_tiles_3 };

    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        const u8 *pattern = scroll_patterns[scroll_choice[layer]];
        bool ground = layer == LAYER_2 || (layer == LAYER_1 && layer_1_shows_ground);
        s32 *x = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer));
        s32 *y = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer));
        s32 *tile_size = picture_lines((nshvc_line_field)(NSHVC_LINE_TILE_SIZE + layer));

        for (int line = picture_first_line(); line <= picture_last_line(); line++) {
            RowKind kind = row_kind(line);
            int tile_dots = kind == ROW_OF_PICTURE && big[layer] ? BIG_TILE : TILE;
            LineScroll scroll;

            if (line >= 0 && line < SCREEN_LINES) {
                tile_size[line] = tile_dots;
            }
            if (kind == ROW_BELOW) {
                x[line] = 0;
                y[line] = scroll_in_rows(line, -(BATTLE_PICTURE_LINES + 1), wide_window_ground_part(), TILE);
                continue;
            }
            if (kind == ROW_OF_PICTURE && ground) {
                y[line] = ground_scroll(layer, line, lines[layer], pattern, &x[line]);
                continue;
            }
            if (line < 0) {
                y[line] = animation_scroll_above(layer, line, lines[layer][pattern[0]], tile_dots, &x[line]);
                continue;
            }
            scroll = lines[layer][pattern[line]];
            x[line] = scroll.x;
            y[line] = scroll_in_rows(line, scroll.y,
                                     kind == ROW_OF_PICTURE ? wide_layer_part(layer, &x[line]) : WINDOW_ROWS,
                                     tile_dots);
            if (layer == LAYER_1 && kind == ROW_OF_REELS) {
                x[line] = REEL_COLUMNS * TILE;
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
        x[line] = layer_1_lines[pattern[line]].x;
        y[line] = layer_1_lines[pattern[line]].y;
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
    s32 *mode = picture_lines(NSHVC_LINE_MODE);
    s32 *layer_3_front = picture_lines(NSHVC_LINE_BG3_PRIORITY);

    for (int line = 0; line < SCREEN_LINES; line++) {
        RowKind kind = row_kind(line);
        u8 main = kind == ROW_OF_PICTURE ? battle_main_layers
                  : kind == ROW_BELOW ? menu_main_layers & SHOW_2 : menu_main_layers;
        u8 sub = kind == ROW_OF_PICTURE ? battle_sub_layers : kind == ROW_BELOW ? 0 : menu_sub_layers;

        mode[line] = MODE_ORDINARY;
        layer_3_front[line] = true;
        if (kind == ROW_OF_REELS) {
            mode[line] = MODE_BY_COLUMN;
        } else if (kind == ROW_OF_PICTURE) {
            mode[line] = battle_look.mode_7 ? MODE_TURNED : MODE_ORDINARY;
            layer_3_front[line] = battle_look.layer_3_front;
        }
        picture_line_set(LINE_SET_MAIN, (unsigned)line, main);
        picture_line_set(LINE_SET_SUB, (unsigned)line, sub);
    }

    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        s32 *mosaic = picture_lines(NSHVC_LINE_MOSAIC + layer);
        bool in_blocks = (battle_look.mosaic_layers & (SHOW_1 << layer)) != 0 && battle_look.mosaic > WHOLE_DOTS;

        for (int line = 0; line < SCREEN_LINES; line++) {
            mosaic[line] = in_blocks && line < BATTLE_PICTURE_LINES ? battle_look.mosaic : WHOLE_DOTS;
        }
    }
}

/* A window's edges in the picture. Of the original's screen 8 dots at each side are never seen; a window that is open
   from there to there is open all across. */
static LineEdges edges_in_picture(LineEdges edges, int line)
{
    if (line >= WINDOWS_END) {
        return (LineEdges){ PICTURE_LEFT, PICTURE_RIGHT };
    }
    if (line < BATTLE_PICTURE_LINES && edges.left <= WINDOW_LEFTMOST && edges.right >= WINDOW_RIGHTMOST) {
        return (LineEdges){ PICTURE_LEFT, PICTURE_RIGHT };
    }
    return edges;
}

/* The windows. All layers are seen inside the menu's window only, those in windowed_layers inside the effect's
   instead. */
static void show_windows(void)
{
    enum { IN_MENU_WINDOW = NSHVC_WIN1 | NSHVC_WIN1_INVERT, IN_EFFECT_WINDOW = NSHVC_WIN2 | NSHVC_WIN2_INVERT };
    s32 *menu_left = picture_lines(NSHVC_LINE_WIN1_LEFT);
    s32 *menu_right = picture_lines(NSHVC_LINE_WIN1_RIGHT);
    s32 *effect_left = picture_lines(NSHVC_LINE_WIN2_LEFT);
    s32 *effect_right = picture_lines(NSHVC_LINE_WIN2_RIGHT);

    for (int line = 0; line < SCREEN_LINES; line++) {
        LineEdges menu = edges_in_picture(line_effects_on ? window_lines[line].menu : EDGES_OPEN, line);
        LineEdges effect = edges_in_picture(line_effects_on ? window_lines[line].effect : EDGES_SHUT, line);

        menu_left[line] = menu.left;
        menu_right[line] = menu.right;
        effect_left[line] = effect.left;
        effect_right[line] = effect.right;
    }
    for (int layer = LAYER_1; layer <= LAYER_BACKDROP; layer++) {
        picture.window_use[layer] = (windowed_layers & (SHOW_1 << layer)) != 0 ? IN_EFFECT_WINDOW : IN_MENU_WINDOW;
    }
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.window_sub = 0;
}

/* What is laid over a line while the picture opens at the battle's start: a grey that is taken from everything. */
static LineBlend opening_blend(int line)
{
    u16 dark = picture_opening.dark[line];

    return (LineBlend){
        .fixed = (u16)(dark | dark << 5 | dark << 10),
        .layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES,
        .subtract = true
    };
}

static void show_blends(void)
{
    s32 *fixed = picture_lines(NSHVC_LINE_FIXED);
    s32 *subtract = picture_lines(NSHVC_LINE_SUBTRACT);
    s32 *half = picture_lines(NSHVC_LINE_HALF);
    s32 *use_fixed = picture_lines(NSHVC_LINE_USE_FIXED);
    s32 *layers = picture_lines(NSHVC_LINE_BLEND_LAYERS);
    s32 *black = picture_lines(NSHVC_LINE_CLIP);
    s32 *off = picture_lines(NSHVC_LINE_PREVENT);

    for (int line = 0; line < SCREEN_LINES; line++) {
        LineBlend blend = line_blend[line < WINDOWS_END ? line : WINDOWS_END - 1];      /* shaded on as it ends */

        if (!line_effects_on && line < OPENING_LINES) {
            blend = opening_blend(line);
        }
        fixed[line] = blend.fixed;
        subtract[line] = blend.subtract;
        half[line] = blend.half;
        use_fixed[line] = !blend.with_sub;
        layers[line] = blend.layers;
        black[line] = blend.black;
        off[line] = blend.off;
    }
}

/* Beside the menu's windows the picture shows their ground, with their shading. */
static void show_beside_windows(void)
{
    enum { TILE = 8, MODE_ORDINARY = 1 };
    s32 *mode = picture_lines_beside(NSHVC_LINE_MODE);
    s32 *x = picture_lines_beside(NSHVC_LINE_SCROLL_X + LAYER_2);
    s32 *y = picture_lines_beside(NSHVC_LINE_SCROLL_Y + LAYER_2);
    s32 *left = picture_lines_beside(NSHVC_LINE_WIN1_LEFT);
    s32 *right = picture_lines_beside(NSHVC_LINE_WIN1_RIGHT);

    for (int line = 0; line < SCREEN_LINES; line++) {
        bool in_picture = line < BATTLE_PICTURE_LINES;

        picture_line_set_beside(LINE_SET_MAIN, line, in_picture ? battle_main_layers : menu_main_layers & SHOW_2);
        picture_line_set_beside(LINE_SET_SUB, line, in_picture ? battle_sub_layers : 0);
        /* the picture's lines are the same from edge to edge */
        mode[line] = in_picture ? picture_lines(NSHVC_LINE_MODE)[line] : MODE_ORDINARY;
        left[line] = in_picture ? picture_lines(NSHVC_LINE_WIN1_LEFT)[line] : PICTURE_LEFT;
        right[line] = in_picture ? picture_lines(NSHVC_LINE_WIN1_RIGHT)[line] : PICTURE_RIGHT;
    }
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        bool in_picture = line < BATTLE_PICTURE_LINES;

        x[line] = in_picture ? picture_lines_tall(NSHVC_LINE_SCROLL_X + LAYER_2)[line] : 0;
        y[line] = in_picture ? picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_2)[line]
                             : scroll_in_rows(line, -(BATTLE_PICTURE_LINES + 1), wide_window_ground_part(), TILE);
    }
}

/*
 * @routine C1:0347 BattleGfxLoadHdma7
 * WHAT IT DOES: Gives the picture all that changes from line to line, once a frame.
 */
void BattleGfxShowLines(void)
{
    BattleGfxUpdateScrollTables();
    wide_layers_make();
    show_modes_and_layers();
    show_scrolls();
    show_plane();
    show_windows();
    show_blends();
    show_beside_windows();
}
