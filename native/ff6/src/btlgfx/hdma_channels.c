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

/* Layer 1's map while it shows the background: the background's rows, and the layer's own for the windows. */
enum { MAP_COLUMNS = 64, MAP_ROWS = 64 };
static TileMap ground_on_layer_1 = MAP(MAP_COLUMNS, MAP_ROWS);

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

/* What a row of the screen belongs to. */
typedef enum { ROW_OF_PICTURE, ROW_OF_WINDOWS, ROW_OF_REELS } RowKind;

static RowKind row_kind(int line)
{
    enum { REELS_FIRST = BATTLE_PICTURE_LINES + 12, REELS_ROWS = 48 };

    if (line < BATTLE_PICTURE_LINES) {
        return ROW_OF_PICTURE;
    }
    if (slots_open && line >= REELS_FIRST && line < REELS_FIRST + REELS_ROWS) {
        return ROW_OF_REELS;
    }
    return ROW_OF_WINDOWS;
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

    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        const u8 *pattern = scroll_patterns[scroll_choice[layer]];
        s32 *x = picture_lines(NSHVC_LINE_SCROLL_X + layer);
        s32 *y = picture_lines(NSHVC_LINE_SCROLL_Y + layer);
        s32 *tile_size = picture_lines(NSHVC_LINE_TILE_SIZE + layer);

        for (int line = 0; line < SCREEN_LINES; line++) {
            LineScroll scroll = lines[layer][pattern[line]];
            RowKind kind = row_kind(line);
            int tile_dots = kind == ROW_OF_PICTURE && big[layer] ? BIG_TILE : TILE;

            int first_row = kind == ROW_OF_PICTURE ? PICTURE_ROWS : WINDOW_ROWS;

            tile_size[line] = tile_dots;
            x[line] = scroll.x;
            if (kind == ROW_OF_PICTURE && view.margin != 0) {
                first_row = wide_layer_part((unsigned)layer, &x[line]);
            }
            y[line] = scroll_in_rows(line, scroll.y, first_row, tile_dots);
            if (layer == LAYER_1 && kind == ROW_OF_REELS) {
                x[line] = REEL_COLUMNS * TILE;
            }
            if (layer == LAYER_2 && kind == ROW_OF_PICTURE && next_background_above && scroll.y + line + 1 < 0) {
                if (view.margin != 0) {
                    y[line] = scroll_in_rows(line, scroll.y, wide_next_ground_part(), tile_dots);
                } else {
                    x[line] = scroll.x + NEXT_GROUND_COLUMN * TILE;
                }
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

/* The layers' maps. Layer 1 has its own, or one put together with the background's rows. */
static void show_maps(void)
{
    if (view.margin != 0) {
        wide_layers_make();
        return;
    }
    picture.layer[LAYER_2].map = &battle_map_2;
    picture.layer[LAYER_3].map = &battle_map_3;
    if (!layer_1_shows_ground) {
        picture.layer[LAYER_1].map = &battle_map_1;
        return;
    }
    for (unsigned row = 0; row < MAP_ROWS; row++) {
        TileMap *from = row < WINDOW_ROWS ? &battle_map_2 : &battle_map_1;

        memcpy(map_at(&ground_on_layer_1, 0, row), map_at(from, 0, row), MAP_COLUMNS * sizeof(Cell));
    }
    map_changed(&ground_on_layer_1, 0, MAP_ROWS);
    picture.layer[LAYER_1].map = &ground_on_layer_1;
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
        u8 main = kind == ROW_OF_PICTURE ? battle_main_layers : menu_main_layers;
        u8 sub = kind == ROW_OF_PICTURE ? battle_sub_layers : menu_sub_layers;

        mode[line] = MODE_ORDINARY;
        layer_3_front[line] = true;
        if (kind == ROW_OF_REELS) {
            mode[line] = MODE_BY_COLUMN;
        } else if (kind == ROW_OF_PICTURE) {
            mode[line] = battle_look.mode_7 ? MODE_TURNED : MODE_ORDINARY;
            layer_3_front[line] = battle_look.layer_3_front;
        }
        if (line < BATTLE_EDGE_TOP || line >= SCREEN_LINES - BATTLE_EDGE_BOTTOM) {
            main = 0;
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
   from there to there is open all across a wide picture's rows. */
static LineEdges edges_in_picture(LineEdges edges, int line)
{
    if (line >= BATTLE_PICTURE_LINES) {
        return edges;
    }
    if (view.margin == 0) {
        return (LineEdges){
            .left = edges.left < WINDOW_LEFTMOST ? WINDOW_LEFTMOST : edges.left,
            .right = edges.right > WINDOW_RIGHTMOST ? WINDOW_RIGHTMOST : edges.right
        };
    }
    if (edges.left <= WINDOW_LEFTMOST && edges.right >= WINDOW_RIGHTMOST) {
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
        LineBlend blend = line_blend[line];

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

/*
 * @routine C1:0347 BattleGfxLoadHdma7
 * WHAT IT DOES: Gives the picture all that changes from line to line, once a frame.
 */
void BattleGfxShowLines(void)
{
    BattleGfxUpdateScrollTables();
    show_maps();
    show_modes_and_layers();
    show_scrolls();
    show_plane();
    show_windows();
    show_blends();
}
