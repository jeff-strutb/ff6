/*
 * picture_draw.c: the picture given to the engine (picture.h).
 *
 * This reads the picture and changes nothing of it: what is drawn may be the game some updates ahead of itself, and is
 * then put back. What is kept here from one picture to the next is for the drawing alone.
 */
#include <stdlib.h>
#include <string.h>

#include "video/picture.h"
#include "video/picture_lines.h"
#include "video/shades.h"

/* ---- maps made for the drawing ---- */

typedef struct DrawnMap { nshvc_map handle; u32 width, height; Cell *cells; } DrawnMap;

static void drawn_map_make(DrawnMap *map, u32 width, u32 height)
{
    if (map->width == width && map->height == height) {
        return;
    }
    free(map->cells);
    map->cells = malloc((size_t)width * height * sizeof *map->cells);
    if (map->cells == NULL) {
        abort();
    }
    map->width = width;
    map->height = height;
    map->handle = nshvc_map_create(width, height);
}

static nshvc_map drawn_map_send(const DrawnMap *map)
{
    nshvc_map_write(map->handle, 0, 0, map->width, map->height, map->cells);
    return map->handle;
}

/* A layer whose tiles do not start at the set's first is shown through a map of its own with the start added in. */
static nshvc_map map_shifted(const TileMap *map, u16 first_tile, unsigned layer)
{
    static DrawnMap shifted[LAYERS];
    DrawnMap *to = &shifted[layer];
    size_t cells = (size_t)map->width * map->height;

    drawn_map_make(to, map->width, map->height);
    for (size_t i = 0; i < cells; i++) {
        to->cells[i] = map->cells[i];
        to->cells[i].tile = (u16)(to->cells[i].tile + first_tile);
    }
    return drawn_map_send(to);
}

/* Whether what lies round the screen shows the pattern that the screen has for it. */
static bool ground_at_sides(void)
{
    return picture.side_ground_on && !picture.wide && picture.layer[LAYER_2].map != NULL;
}

/* Whether nothing was ever put into a cell: the menus clear their maps with it. */
static bool cell_is_empty(const Cell *cell)
{
    return cell->tile == 0 && cell->palette == 0;
}

/* What the pattern, or the picture in its place, has in a cell. */
static Cell side_cell(size_t row, size_t column)
{
    if (picture.side_picture != NULL) {
        row = row < SIDE_PICTURE_ROWS ? row : SIDE_PICTURE_ROWS - 1;
        return picture.side_picture[row * SIDE_PICTURE_COLUMNS + column % SIDE_PICTURE_COLUMNS];
    }
    return picture.side_ground[row % SIDE_GROUND_CELLS][column % SIDE_GROUND_CELLS];
}

/* Layer 2's map with as many rows of the pattern under its own. The pattern is also where the map has no window, so
   that a screen whose windows do not fill it has no black between them. */
static nshvc_map map_with_ground(const TileMap *map)
{
    static DrawnMap both;
    size_t cells = (size_t)map->width * map->height;

    drawn_map_make(&both, map->width, map->height * 2u);
    memcpy(both.cells, map->cells, cells * sizeof *both.cells);
    for (size_t i = 0; i < cells; i++) {
        size_t row = i / map->width, column = i % map->width;

        both.cells[cells + i] = side_cell(row, column);
        if (cell_is_empty(&both.cells[i])) {
            both.cells[i] = side_cell(picture.side_picture != NULL ? row + SIDE_PICTURE_ABOVE : row, column);
        }
    }
    return drawn_map_send(&both);
}

/* ---- the whole ---- */

/* A layer's scrolls by column as the engine takes them: a table of two rows, those across (none here) and those down.
   An entry's tile number is the scroll, and two of its marks say which of the layers 1 and 2 goes by it; without them
   the column keeps the layer's scroll. Only lines that are lowered, if any are, go by columns. The table goes round at
   its width, so that the columns left of the screen are its last. */
static nshvc_map columns_send(const Layer *layer, unsigned number)
{
    enum { SCROLL = 0x03FF, LEAST_WIDTH = 64 };
    static struct { nshvc_map handle; int width; Cell *rows; } tables[2];
    int beside = view.margin / 8 + 2;   /* with one more at each side for a scroll across */
    int width = tables[number].width != 0 ? tables[number].width : LEAST_WIDTH;
    Cell *down;

    while (width < SCREEN_COLUMNS + 1 + 2 * beside) {
        width *= 2;
    }
    if (width != tables[number].width) {
        tables[number].width = width;
        tables[number].handle = nshvc_map_create((u32)width, 2);
        tables[number].rows = realloc(tables[number].rows, (size_t)width * 2 * sizeof(Cell));
        if (tables[number].rows == NULL) {
            abort();
        }
    }
    memset(tables[number].rows, 0, (size_t)width * 2 * sizeof(Cell));
    down = &tables[number].rows[width];
    for (int column = -beside; column < SCREEN_COLUMNS + beside; column++) {
        bool own = column >= 0 && column < SCREEN_COLUMNS;

        if (own || layer->side_scroll_y != NULL) {
            s16 scroll = own ? layer->column_scroll_y[column] : layer->side_scroll_y(column);

            down[(column + 1 + width) % width] = (Cell){
                .tile = (scroll - picture_rows_above() - picture.lowered_by) & SCROLL,
                .priority = number == LAYER_1, .hflip = number == LAYER_2
            };
        }
    }
    nshvc_map_write(tables[number].handle, 0, 0, (u32)width, 2, tables[number].rows);
    return tables[number].handle;
}

static void draw_layers(void)
{
    nshvc_mode_set(picture.mode, picture.layer_3_front, 0);
    for (unsigned i = 0; i < LAYERS; i++) {
        const Layer *from = &picture.layer[i];
        nshvc_layer to = { 0 };

        if (from->tiles != NULL && from->map != NULL) {
            to.enabled_main = (picture.main >> i) & 1;
            to.enabled_sub = (picture.sub >> i) & 1;
            to.tiles = from->tiles->handle;
            if (i == LAYER_2 && ground_at_sides()) {
                to.map = map_with_ground(from->map);
            } else {
                to.map = from->first_tile == 0 ? from->map->handle : map_shifted(from->map, from->first_tile, i);
            }
            to.tile_size = from->big_tiles ? 16 : 8;
            to.scroll_x = from->scroll_x;
            to.scroll_y = from->scroll_y - picture_rows_above();
            to.mosaic = from->mosaic;
            to.wrap = 1;
            if (from->by_column && i <= LAYER_2) {
                to.offset_per_tile = columns_send(from, i);
                to.offset_per_tile_own = 2;     /* the screen's first column too */
            }
            if (i != LAYER_2 || !ground_at_sides()) {
                layer_shades_draw(i, &to);
            }
        } else if (picture.mode7.tiles != NULL && i == LAYER_1) {   /* the plane, on the lines that show it */
            to.enabled_main = picture.main & 1;
            to.enabled_sub = picture.sub & 1;
            to.mosaic = from->mosaic;
        }
        nshvc_layer_set((uint8_t)i, &to);
    }
    if (picture.mode7.tiles != NULL && picture.mode7.map != NULL) {
        nshvc_mode7 plane = {
            .a = picture.mode7.a, .b = picture.mode7.b, .c = picture.mode7.c, .d = picture.mode7.d,
            .centre_x = picture.mode7.centre_x, .centre_y = picture.mode7.centre_y,
            .scroll_x = picture.mode7.scroll_x, .scroll_y = (s16)(picture.mode7.scroll_y - picture_rows_above()),
            .outside = picture.mode7.outside, .whole_map = picture.mode7.map->width > 128,
            .flip_x = picture.mode7.flip_x, .flip_y = picture.mode7.flip_y,
            .tiles = picture.mode7.tiles->handle, .map = picture.mode7.map->handle
        };

        nshvc_mode7_set(&plane);
    }
}

/* The engine counts a sprite's place from the picture's corner. */
static nshvc_sprite sprite_send(const Sprite *from, nshvc_tiles tiles)
{
    u16 size = (from->large ? picture.sprite_large : picture.sprite_small) / 8;

    return (nshvc_sprite){
        .x = from->x + view.margin, .y = from->y + picture_rows_above(), .width = size, .height = size,
        .tiles = tiles, .tile = from->tile,
        .palette = from->palette, .priority = from->priority, .hflip = from->hflip, .vflip = from->vflip
    };
}

static void draw_sprites(void)
{
    static nshvc_sprite *list;
    static u32 room;
    u32 beside = picture.wide ? picture.side_sprite_count : 0;
    u32 most = SPRITES + beside + haze_sprites_most();
    u32 count = 0;

    if (list == NULL || room < most) {
        room = most;
        list = realloc(list, room * sizeof *list);
        if (list == NULL) {
            abort();
        }
    }

    nshvc_sprites_show((picture.main >> LAYER_SPRITES) & 1, (picture.sub >> LAYER_SPRITES) & 1);
    if (picture.sprite_tiles != NULL) {
        nshvc_tiles tiles = picture.sprite_tiles->handle;

        for (unsigned i = 0; i < SPRITES; i++) {
            if (picture.sprites[i].shown) {
                list[count++] = sprite_send(&picture.sprites[i], tiles);
            }
        }
        for (unsigned i = 0; i < beside; i++) {
            list[count++] = sprite_send(&picture.side_sprites[i], tiles);
        }
        count += haze_draw(&list[count]);
    }
    nshvc_sprites_set(list, count, 0);
}

static void draw_windows_and_math(void)
{
    nshvc_windows windows = { 0 };
    nshvc_blend blend = {
        .subtract = picture.math_subtract, .half = picture.math_half, .use_fixed = !picture.math_with_sub,
        .layers = picture.math_layers, .clip = (uint8_t)picture.math_black, .prevent = (uint8_t)picture.math_off,
        .fixed_bgr15 = picture.fixed_colour
    };

    for (unsigned w = 0; w < 2; w++) {  /* the engine counts a window's columns from the picture's edge */
        windows.w[w].left = picture.window[w].left + view.margin;
        windows.w[w].right = picture.window[w].right + view.margin;
    }
    memcpy(windows.layer_use, picture.window_use, sizeof windows.layer_use);
    for (unsigned i = 0; i < 5; i++) {
        windows.mask_main[i] = (picture.window_main >> i) & 1;
        windows.mask_sub[i] = (picture.window_sub >> i) & 1;
    }
    nshvc_windows_set(&windows);
    nshvc_blend_set(&blend);
}

/* What a field of the screen's own lines has on one of them. */
static s32 screen_line_value(nshvc_line_field field, int line)
{
    return line_on[field] ? line_values[field][MARGIN_ROWS_MOST + line] : line_present_value(field);
}

/* The sprites are on the other screen to be added to the ground. Above it they would be added to the sky, which only
   shows where one has a part of a pixel: along the edge of the haze, as a bright line. */
static void draw_sky_alone(void)
{
    static s32 rows[LINES_KEPT];
    u32 count = SCREEN_LINES + 2u * (u32)view.margin_rows;

    for (u32 row = 0; row < count; row++) {
        bool ground = screen_line_value(NSHVC_LINE_MODE, (int)row - picture_rows_above()) == 7;

        rows[row] = ground && ((picture.sub >> LAYER_SPRITES) & 1);
    }
    nshvc_lines(0, count, NSHVC_LINE_SPRITES_SUB, rows);
}

/* What the engine has to be told more than the value: it counts a window's columns from the picture's edge, and the
   rows that a scroll begins at from the picture's top. */
static s32 for_engine(nshvc_line_field field)
{
    if (field >= NSHVC_LINE_WIN1_LEFT && field <= NSHVC_LINE_WIN2_RIGHT) {
        return view.margin;
    }
    if ((field >= NSHVC_LINE_SCROLL_Y && field < NSHVC_LINE_SCROLL_Y + LAYERS) || field == NSHVC_LINE_M7_SCROLL_Y) {
        return -picture_rows_above();
    }
    return 0;
}

/* A field's values for all rows of the picture. */
static void draw_rows(nshvc_line_field field, const s32 *values)
{
    static s32 rows[LINES_KEPT];
    u32 count = SCREEN_LINES + 2u * (u32)view.margin_rows;
    s32 more = for_engine(field);

    for (u32 row = 0; row < count; row++) {
        rows[row] = values[(int)row - picture_rows_above()] + more;
    }
    nshvc_lines(0, count, field, rows);
}

/* Where a line's sides are another thing than its middle, the changes inside it. */
static void draw_middle(nshvc_line_field field, const s32 *middle, const s32 *sides)
{
    s32 more = for_engine(field);

    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        if (middle[line] != sides[line]) {
            u32 row = (u32)(line + picture_rows_above());

            nshvc_line_from(row, MIDDLE_LEFT, field, middle[line] + more);
            nshvc_line_from(row, MIDDLE_RIGHT + 1, field, sides[line] + more);
        }
    }
}

/* Values that are there for the screen's own lines alone, gone on with above and below as the first and the last are.
   */
static const s32 *lines_gone_on(const s32 *own, s32 *room)
{
    s32 *to = room + MARGIN_ROWS_MOST;

    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        to[line] = own[line < 0 ? 0 : line < SCREEN_LINES ? line : SCREEN_LINES - 1];
    }
    return to;
}

static bool field_of_windows(unsigned field)
{
    return (field >= NSHVC_LINE_WIN1_LEFT && field <= NSHVC_LINE_WIN2_RIGHT)
        || (field >= NSHVC_LINE_WIN_USE && field <= NSHVC_LINE_WIN_USE + LAYER_BACKDROP);
}

/* The lines that are seen further down (picture.lowered_by). A scroll down counts from the line it is for, and what cuts
   the sprites at the sides goes along. */
static void lower_lines(nshvc_line_field field, const s32 **middle, const s32 **sides)
{
    static s32 rooms[2][LINES_KEPT];
    s32 *to = rooms[0] + MARGIN_ROWS_MOST, *to_sides = rooms[1] + MARGIN_ROWS_MOST;
    bool scroll = field >= NSHVC_LINE_SCROLL_Y && field < NSHVC_LINE_SCROLL_Y + LAYERS;

    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        int from = line - picture.lowered_by;
        bool lowered = from >= picture.lowered_first && from < picture.lowered_end;

        to_sides[line] = (*sides)[lowered && field_of_windows(field) ? from : line];
        if (lowered) {
            to[line] = (*middle)[from] + (scroll ? from - line : 0);
        } else {
            to[line] = line < picture.lowered_first ? (*middle)[line] : to_sides[line];
        }
    }
    *middle = to;
    *sides = to_sides;
}

/* A field's lines as they are drawn; false if the sides are as the middle. */
static bool lines_drawn(nshvc_line_field field, const s32 **middle, const s32 **sides)
{
    static s32 rooms[2][LINES_KEPT];
    bool other_sides = beside_on[field] && (picture.wide || ground_at_sides());

    *middle = line_values[field] + MARGIN_ROWS_MOST;
    *sides = other_sides ? beside_values[field] + MARGIN_ROWS_MOST : *middle;
    if (!tall_on[field] && view.margin_rows != 0) {
        *middle = lines_gone_on(*middle, rooms[0]);
        *sides = other_sides ? lines_gone_on(*sides, rooms[1]) : *middle;
    }
    if (other_sides && picture.lowered_by > 0) {
        lower_lines(field, middle, sides);
    }
    return other_sides;
}

static void draw_lines(nshvc_line_field field)
{
    const s32 *middle, *sides;
    bool other_sides = lines_drawn(field, &middle, &sides);

    draw_rows(field, sides);
    if (other_sides) {
        draw_middle(field, middle, sides);
    }
}

void picture_lines_seen(nshvc_line_field field, s32 *middle, s32 *sides)
{
    const s32 *from, *from_sides;

    if (!line_on[field]) {
        s32 value = line_present_value(field);

        for (int row = 0; row < LINES_KEPT; row++) {
            middle[row] = sides[row] = value;
        }
        return;
    }
    lines_drawn(field, &from, &from_sides);
    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        middle[MARGIN_ROWS_MOST + line] = from[line];
        sides[MARGIN_ROWS_MOST + line] = from_sides[line];
    }
}

/* ---- a shade drawn smooth ---- */

/* Where the smooth lines go to the screen's edge, the rows past it go on as that line is, unless they have shades of
   their own. */
static void draw_smooth_shade(void)
{
    enum { FINE = 32 };                 /* the engine's fractions of a step */
    static u32 rows[LINES_KEPT];
    u32 *shade = rows + MARGIN_ROWS_MOST + smooth_first;
    int from = smooth_first, to = smooth_end;
    const s32 *lines = line_values[NSHVC_LINE_FIXED] + MARGIN_ROWS_MOST + smooth_first;
    int count = smooth_end - smooth_first;

    memset(shade, 0, (size_t)count * sizeof *shade);
    for (unsigned part = 0; part < SHADE_PARTS; part++) {
        u8 steps[SCREEN_LINES];
        float smooth[SCREEN_LINES];

        for (int line = 0; line < count; line++) {
            steps[line] = lines[line] >> 5 * part & SHADE_PART;
        }
        shade_between(steps, count, 1, false, smooth);
        for (int line = 0; line < count; line++) {
            shade[line] |= (u32)(smooth[line] * FINE + 0.5f) << 10 * part;
        }
    }
    if (!tall_on[NSHVC_LINE_FIXED]) {
        while (from <= 0 && from > -picture_rows_above()) {
            from--;
            rows[MARGIN_ROWS_MOST + from] = shade[0];
        }
        while (to >= SCREEN_LINES && to < SCREEN_LINES + picture_rows_below()) {
            rows[MARGIN_ROWS_MOST + to++] = shade[count - 1];
        }
    }
    nshvc_fixed_fade((u32)(from + picture_rows_above()), (u32)(to - from), &rows[MARGIN_ROWS_MOST + from]);
}

/* What a field is where the pattern is shown: layer 2, in the rows under its own map, and window 1, which the menus
   cut their picture with, open. The sprites are there too beside the windows, as the hand stands half on their edge.
   False for a field that is there as the screen has it. */
static bool side_ground_value(nshvc_line_field field, int line, bool inside, s32 *value)
{
    enum { TILE = 8, PATTERN = SIDE_GROUND_CELLS * TILE };

    switch ((unsigned)field) {
    case NSHVC_LINE_MAIN + LAYER_1:
    case NSHVC_LINE_MAIN + LAYER_3:
        *value = 0;
        return true;
    case NSHVC_LINE_SPRITES_MAIN:
        *value = inside ? screen_line_value(field, line) : 0;
        return true;
    case NSHVC_LINE_MAIN + LAYER_2:
        *value = 1;
        return true;
    case NSHVC_LINE_SCROLL_X + LAYER_2:     /* the pattern slides along with the windows, a picture stays */
        *value = picture.side_picture != NULL ? 0 : picture.layer[LAYER_2].scroll_x;
        return true;
    case NSHVC_LINE_SCROLL_Y + LAYER_2:
        *value = picture.layer[LAYER_2].map->height * TILE
               + (picture.side_picture != NULL ? SIDE_PICTURE_ABOVE * TILE
                                               : ((line + 1) & (PATTERN - 1)) - (line + 1));
        return true;
    case NSHVC_LINE_WIN1_LEFT:
        *value = PICTURE_LEFT;
        return true;
    case NSHVC_LINE_WIN1_RIGHT:
        *value = PICTURE_RIGHT;
        return true;
    default:
        return false;
    }
}

/* The same for a field all over the picture; false if it is everywhere as the screen has it. The menus leave the lines
   above SIDE_GROUND_FIRST and from SIDE_GROUND_END on black, and the outermost columns: the pattern is there too. */
static bool draw_side_ground(nshvc_line_field field)
{
    static s32 all[2][LINES_KEPT];
    s32 *middle = all[0] + MARGIN_ROWS_MOST, *sides = all[1] + MARGIN_ROWS_MOST;

    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        bool inside = line >= SIDE_GROUND_FIRST && line < SIDE_GROUND_END;

        if (!side_ground_value(field, line, inside, &sides[line])) {
            return false;
        }
        middle[line] = inside ? screen_line_value(field, line) : sides[line];
    }
    draw_rows(field, sides);
    draw_middle(field, middle, sides);
    return true;
}

void picture_draw(void)
{
    bool ground = ground_at_sides();
    bool wide = picture.wide || ground, tall = picture.tall || ground;
    s16 margin = view.margin, rows = view.margin_rows;
    nshvc_screen screen = {
        .width = SCREEN_WIDTH + 2 * margin, .height = SCREEN_LINES + 2 * rows, .origin_x = margin, .aspect = view.shape,
        .show_left = wide ? 0 : margin, .show_right = SCREEN_WIDTH + (wide ? 2 : 1) * margin,
        .show_top = tall ? 0 : picture_rows_above(),
        .show_bottom = SCREEN_LINES + (tall ? 2 * rows : picture_rows_above()),
        .brightness = picture.brightness, .blank = picture.off
    };

    nshvc_screen_set(&screen);
    nshvc_palette_write(0, 256, picture.colours);
    draw_layers();
    draw_sprites();
    draw_windows_and_math();
    for (unsigned field = 0; field < LINE_FIELDS; field++) {
        if (ground && draw_side_ground((nshvc_line_field)field)) {
            continue;
        }
        if (line_on[field]) {
            draw_lines((nshvc_line_field)field);
        }
    }
    if (picture.haze.pieces != NULL) {
        draw_sky_alone();
    }
    if (line_on[NSHVC_LINE_FIXED] && smooth_first < smooth_end) {
        draw_smooth_shade();
    }
}
