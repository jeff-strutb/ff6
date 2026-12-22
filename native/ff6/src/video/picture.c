/* picture.c: the picture given to the engine (picture.h). */
#include <stdlib.h>
#include <string.h>

#include "video/picture.h"

Picture picture;

/* ---- tiles ---- */

static void tiles_make(TileSet *set)
{
    if (set->tiles == NULL) {
        set->tiles = calloc(set->count, sizeof *set->tiles);
        if (set->tiles == NULL) {
            abort();
        }
        set->handle = nshvc_tiles_create(set->colours == 4 ? 2 : set->colours == 16 ? 4 : 8, set->count, 1);
    }
}

Tile *tile_at(TileSet *set, u32 tile)
{
    tiles_make(set);
    return &set->tiles[tile];
}

void tiles_changed(TileSet *set, u32 first, u32 count)
{
    u32 end = first + count;

    if (count == 0) {
        return;
    }
    if (set->changed_from == set->changed_to) {
        set->changed_from = first;
        set->changed_to = end;
        return;
    }
    if (first < set->changed_from) {
        set->changed_from = first;
    }
    if (end > set->changed_to) {
        set->changed_to = end;
    }
}

void tiles_write(TileSet *set, u32 first, const Tile *tiles, u32 count)
{
    memcpy(tile_at(set, first), tiles, count * sizeof *tiles);
    tiles_changed(set, first, count);
}

void tiles_clear(TileSet *set, u32 first, u32 count)
{
    memset(tile_at(set, first), 0, count * sizeof *set->tiles);
    tiles_changed(set, first, count);
}

static nshvc_tiles tiles_send(TileSet *set)
{
    tiles_make(set);
    if (set->changed_from != set->changed_to) {
        nshvc_tiles_write(set->handle, set->changed_from, &set->tiles[set->changed_from],
                          set->changed_to - set->changed_from, NSHVC_TILES_PACKED);
        set->changed_from = 0;
        set->changed_to = 0;
    }
    return set->handle;
}

/* ---- maps ---- */

static void map_make(TileMap *map)
{
    if (map->cells == NULL) {
        map->cells = calloc((size_t)map->width * map->height, sizeof *map->cells);
        if (map->cells == NULL) {
            abort();
        }
        map->handle = nshvc_map_create(map->width, map->height);
    }
}

Cell *map_at(TileMap *map, u32 x, u32 y)
{
    map_make(map);
    return &map->cells[(y % map->height) * map->width + x % map->width];
}

void map_changed(TileMap *map, u32 y, u32 rows)
{
    u32 from = y % map->height;
    u32 to = from + rows;

    if (rows == 0) {
        return;
    }
    if (to > map->height) {             /* round the edge: all of it */
        from = 0;
        to = map->height;
    }
    if (map->changed_from == map->changed_to) {
        map->changed_from = (u16)from;
        map->changed_to = (u16)to;
        return;
    }
    if (from < map->changed_from) {
        map->changed_from = (u16)from;
    }
    if (to > map->changed_to) {
        map->changed_to = (u16)to;
    }
}

void map_put(TileMap *map, u32 x, u32 y, Cell cell)
{
    *map_at(map, x, y) = cell;
    map_changed(map, y, 1);
}

void map_fill(TileMap *map, u32 x, u32 y, u32 width, u32 height, Cell cell)
{
    for (u32 row = 0; row < height; row++) {
        for (u32 column = 0; column < width; column++) {
            *map_at(map, x + column, y + row) = cell;
        }
    }
    map_changed(map, y, height);
}

static nshvc_map map_send(TileMap *map)
{
    map_make(map);
    if (map->changed_from != map->changed_to) {
        nshvc_map_write(map->handle, 0, map->changed_from, map->width, (u32)(map->changed_to - map->changed_from),
                        &map->cells[(size_t)map->changed_from * map->width]);
        map->changed_from = 0;
        map->changed_to = 0;
    }
    return map->handle;
}

/* A layer whose tiles do not start at the set's first is shown through a map of its own with the start added in. */
typedef struct ShiftedMap { nshvc_map handle; u16 width, height; Cell *cells; } ShiftedMap;
static ShiftedMap shifted[LAYERS];

static nshvc_map map_send_shifted(TileMap *map, u16 first_tile, unsigned layer)
{
    ShiftedMap *to = &shifted[layer];
    size_t cells = (size_t)map->width * map->height;

    map_make(map);
    if (to->width != map->width || to->height != map->height) {
        free(to->cells);
        to->cells = malloc(cells * sizeof *to->cells);
        if (to->cells == NULL) {
            abort();
        }
        to->width = map->width;
        to->height = map->height;
        to->handle = nshvc_map_create(map->width, map->height);
    }
    for (size_t i = 0; i < cells; i++) {
        to->cells[i] = map->cells[i];
        to->cells[i].tile = (u16)(to->cells[i].tile + first_tile);
    }
    nshvc_map_write(to->handle, 0, 0, map->width, map->height, to->cells);
    return to->handle;
}

/* ---- lines ---- */

/* every field a program of the game changes by line but the palette's, which has a place for each colour */
enum { LINE_FIELDS = NSHVC_LINE_PALETTE + 256 };

static s32 *line_values[LINE_FIELDS];
static bool line_on[LINE_FIELDS];
static s32 *beside_values[LINE_FIELDS];
static bool beside_on[LINE_FIELDS];     /* only of a field whose line_on is set */

static s32 present_value(nshvc_line_field field)
{
    if (field >= NSHVC_LINE_PALETTE) {
        return picture.colours[field - NSHVC_LINE_PALETTE];
    }
    if (field >= NSHVC_LINE_SCROLL_X && field < NSHVC_LINE_SCROLL_X + LAYERS) {
        return picture.layer[field - NSHVC_LINE_SCROLL_X].scroll_x;
    }
    if (field >= NSHVC_LINE_SCROLL_Y && field < NSHVC_LINE_SCROLL_Y + LAYERS) {
        return picture.layer[field - NSHVC_LINE_SCROLL_Y].scroll_y;
    }
    if (field >= NSHVC_LINE_MAIN && field < NSHVC_LINE_MAIN + LAYERS) {
        return (picture.main >> (field - NSHVC_LINE_MAIN)) & 1;
    }
    if (field >= NSHVC_LINE_SUB && field < NSHVC_LINE_SUB + LAYERS) {
        return (picture.sub >> (field - NSHVC_LINE_SUB)) & 1;
    }
    if (field >= NSHVC_LINE_MOSAIC && field < NSHVC_LINE_MOSAIC + LAYERS) {
        return picture.layer[field - NSHVC_LINE_MOSAIC].mosaic;
    }
    if (field >= NSHVC_LINE_TILE_SIZE && field < NSHVC_LINE_TILE_SIZE + LAYERS) {
        return picture.layer[field - NSHVC_LINE_TILE_SIZE].big_tiles ? 16 : 8;
    }
    if (field >= NSHVC_LINE_WIN_USE && field < NSHVC_LINE_WIN_USE + 6) {
        return picture.window_use[field - NSHVC_LINE_WIN_USE];
    }
    if (field >= NSHVC_LINE_MASK_MAIN && field < NSHVC_LINE_MASK_MAIN + 5) {
        return (picture.window_main >> (field - NSHVC_LINE_MASK_MAIN)) & 1;
    }
    if (field >= NSHVC_LINE_MASK_SUB && field < NSHVC_LINE_MASK_SUB + 5) {
        return (picture.window_sub >> (field - NSHVC_LINE_MASK_SUB)) & 1;
    }
    switch (field) {
    case NSHVC_LINE_WIN1_LEFT: return picture.window[0].left;
    case NSHVC_LINE_WIN1_RIGHT: return picture.window[0].right;
    case NSHVC_LINE_WIN2_LEFT: return picture.window[1].left;
    case NSHVC_LINE_WIN2_RIGHT: return picture.window[1].right;
    case NSHVC_LINE_FIXED: return picture.fixed_colour;
    case NSHVC_LINE_BRIGHTNESS: return picture.brightness;
    case NSHVC_LINE_MODE: return picture.mode;
    case NSHVC_LINE_M7_A: return picture.mode7.a;
    case NSHVC_LINE_M7_B: return picture.mode7.b;
    case NSHVC_LINE_M7_C: return picture.mode7.c;
    case NSHVC_LINE_M7_D: return picture.mode7.d;
    case NSHVC_LINE_M7_CENTRE_X: return picture.mode7.centre_x;
    case NSHVC_LINE_M7_CENTRE_Y: return picture.mode7.centre_y;
    case NSHVC_LINE_M7_SCROLL_X: return picture.mode7.scroll_x;
    case NSHVC_LINE_M7_SCROLL_Y: return picture.mode7.scroll_y;
    case NSHVC_LINE_M7_OUTSIDE: return picture.mode7.outside;
    case NSHVC_LINE_M7_FLIP_X: return picture.mode7.flip_x;
    case NSHVC_LINE_M7_FLIP_Y: return picture.mode7.flip_y;
    case NSHVC_LINE_BLANK: return picture.off;
    case NSHVC_LINE_BG3_PRIORITY: return picture.layer_3_front;
    case NSHVC_LINE_SUBTRACT: return picture.math_subtract;
    case NSHVC_LINE_HALF: return picture.math_half;
    case NSHVC_LINE_USE_FIXED: return !picture.math_with_sub;
    case NSHVC_LINE_BLEND_LAYERS: return picture.math_layers;
    case NSHVC_LINE_CLIP: return picture.math_black;
    case NSHVC_LINE_PREVENT: return picture.math_off;
    case NSHVC_LINE_SPRITES_MAIN: return (picture.main >> LAYER_SPRITES) & 1;
    case NSHVC_LINE_SPRITES_SUB: return (picture.sub >> LAYER_SPRITES) & 1;
    default: return 0;
    }
}

static void lines_make(s32 **values)
{
    if (*values == NULL) {
        *values = malloc(SCREEN_LINES * sizeof(s32));
        if (*values == NULL) {
            abort();
        }
    }
}

s32 *picture_lines(nshvc_line_field field)
{
    lines_make(&line_values[field]);
    if (!line_on[field]) {
        s32 value = present_value(field);

        for (unsigned line = 0; line < SCREEN_LINES; line++) {
            line_values[field][line] = value;
        }
        line_on[field] = true;
    }
    return line_values[field];
}

s32 *picture_lines_beside(nshvc_line_field field)
{
    lines_make(&beside_values[field]);
    if (!beside_on[field]) {
        memcpy(beside_values[field], picture_lines(field), SCREEN_LINES * sizeof(s32));
        beside_on[field] = true;
    }
    return beside_values[field];
}

void picture_lines_off(nshvc_line_field field)
{
    line_on[field] = false;
    beside_on[field] = false;
}

void picture_lines_off_all(void)
{
    memset(line_on, 0, sizeof line_on);
    memset(beside_on, 0, sizeof beside_on);
}

/* The engine's field for a layer's bit in one of the sets. */
static nshvc_line_field set_field(LineSet set, unsigned layer)
{
    switch (set) {
    case LINE_SET_MAIN:
        return layer == LAYER_SPRITES ? NSHVC_LINE_SPRITES_MAIN : (nshvc_line_field)(NSHVC_LINE_MAIN + layer);
    case LINE_SET_SUB:
        return layer == LAYER_SPRITES ? NSHVC_LINE_SPRITES_SUB : (nshvc_line_field)(NSHVC_LINE_SUB + layer);
    case LINE_SET_WINDOW_MAIN:
        return (nshvc_line_field)(NSHVC_LINE_MASK_MAIN + layer);
    default:
        return (nshvc_line_field)(NSHVC_LINE_MASK_SUB + layer);
    }
}

void picture_line_set(LineSet set, unsigned line, u8 layers)
{
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        picture_lines(set_field(set, layer))[line] = (layers >> layer) & 1;
    }
}

void picture_line_set_beside(LineSet set, unsigned line, u8 layers)
{
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        picture_lines_beside(set_field(set, layer))[line] = (layers >> layer) & 1;
    }
}

void picture_line_sets_off(LineSet set)
{
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        picture_lines_off(set_field(set, layer));
    }
}

/* ---- the whole ---- */

void picture_reset(void)
{
    memset(&picture, 0, sizeof picture);
    picture.off = true;
    picture.mode = 1;
    picture.sprite_small = 8;
    picture.sprite_large = 16;
    for (unsigned w = 0; w < 2; w++) {
        picture.window[w] = (nshvc_window){ 1, 0 };
    }
    picture_lines_off_all();
}

/* A layer's scrolls by column as the engine takes them: a table of two rows, those across (none here) and those down.
   An entry's tile number is the scroll, and two of its marks say which of the layers 1 and 2 goes by it; without them
   the column keeps the layer's scroll. The table goes round at its width, so that the columns left of the screen are
   its last. */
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
                .tile = scroll & SCROLL, .priority = number == LAYER_1, .hflip = number == LAYER_2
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
            to.tiles = tiles_send(from->tiles);
            to.map = from->first_tile == 0 ? map_send(from->map) : map_send_shifted(from->map, from->first_tile, i);
            to.tile_size = from->big_tiles ? 16 : 8;
            to.scroll_x = from->scroll_x;
            to.scroll_y = from->scroll_y;
            to.mosaic = from->mosaic;
            to.wrap = 1;
            if (from->by_column && i <= LAYER_2) {
                to.offset_per_tile = columns_send(from, i);
                to.offset_per_tile_own = 2;     /* the screen's first column too */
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
            .scroll_x = picture.mode7.scroll_x, .scroll_y = picture.mode7.scroll_y,
            .outside = picture.mode7.outside, .whole_map = picture.mode7.map->width > 128,
            .flip_x = picture.mode7.flip_x, .flip_y = picture.mode7.flip_y,
            .tiles = tiles_send(picture.mode7.tiles), .map = map_send(picture.mode7.map)
        };

        nshvc_mode7_set(&plane);
    }
}

/* The engine counts a sprite's column from the picture's edge, as it does a window's. */
static nshvc_sprite sprite_send(const Sprite *from, nshvc_tiles tiles)
{
    u16 size = (from->large ? picture.sprite_large : picture.sprite_small) / 8;

    return (nshvc_sprite){
        .x = from->x + view.margin, .y = from->y, .width = size, .height = size, .tiles = tiles, .tile = from->tile,
        .palette = from->palette, .priority = from->priority, .hflip = from->hflip, .vflip = from->vflip
    };
}

static void draw_sprites(void)
{
    static nshvc_sprite *list;
    static u32 room;
    u32 beside = picture.wide ? picture.side_sprite_count : 0;
    u32 count = 0;

    if (list == NULL || room < SPRITES + beside) {
        room = SPRITES + beside;
        list = realloc(list, room * sizeof *list);
        if (list == NULL) {
            abort();
        }
    }

    nshvc_sprites_show((picture.main >> LAYER_SPRITES) & 1, (picture.sub >> LAYER_SPRITES) & 1);
    if (picture.sprite_tiles != NULL) {
        nshvc_tiles tiles = tiles_send(picture.sprite_tiles);

        for (unsigned i = 0; i < SPRITES; i++) {
            if (picture.sprites[i].shown) {
                list[count++] = sprite_send(&picture.sprites[i], tiles);
            }
        }
        for (unsigned i = 0; i < beside; i++) {
            list[count++] = sprite_send(&picture.side_sprites[i], tiles);
        }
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

/* A field's values line by line, and where a line's sides are another thing than its middle, the changes inside it. */
static void draw_lines(nshvc_line_field field)
{
    bool edges = field >= NSHVC_LINE_WIN1_LEFT && field <= NSHVC_LINE_WIN2_RIGHT;
    s32 from_edge = edges ? view.margin : 0;
    bool two = beside_on[field] && picture.wide && view.margin != 0;
    const s32 *middle = line_values[field];
    const s32 *sides = two ? beside_values[field] : middle;
    s32 values[SCREEN_LINES];

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        values[line] = sides[line] + from_edge;
    }
    nshvc_lines(0, SCREEN_LINES, field, values);
    if (!two) {
        return;
    }
    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        if (middle[line] != sides[line]) {
            nshvc_line_from(line, MIDDLE_LEFT, field, middle[line] + from_edge);
            nshvc_line_from(line, MIDDLE_RIGHT + 1, field, sides[line] + from_edge);
        }
    }
}

void picture_draw(void)
{
    s16 margin = view.margin;
    nshvc_screen screen = {
        .width = SCREEN_WIDTH + 2 * margin, .height = SCREEN_LINES, .origin_x = margin, .aspect = view.shape,
        .show_left = picture.wide ? 0 : margin, .show_right = SCREEN_WIDTH + (picture.wide ? 2 : 1) * margin,
        .brightness = picture.brightness, .blank = picture.off
    };

    nshvc_screen_set(&screen);
    nshvc_palette_write(0, 256, picture.colours);
    draw_layers();
    draw_sprites();
    draw_windows_and_math();
    for (unsigned field = 0; field < LINE_FIELDS; field++) {
        if (line_on[field]) {
            draw_lines((nshvc_line_field)field);
        }
    }
}
