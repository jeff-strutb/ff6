/* The room behind the desk in kefka_room.py. Draw into the map itself so the
   figures, the camera, the dialogue and the fades work as in the palace. */
#include <stdlib.h>
#include <string.h>
#include "field/field_map.h"
#include "field/field_frame.h"

enum { PALACE = 432, LEFT = 96, TOP = 20, WIDTH = 112, HEIGHT = 128, PALETTE = 6 };
enum { INK = 1, SHADE, SLATE, STONE, WOOD, OAK, BRASS, PARCHMENT, WAX, WINE, RED, FIRE, GLOW, LIGHT, WHITE };
enum { BOLT = 1, POISON, BIO, PUMP_FLAG = 0x41 };

bool study_cells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS])
{
    if (map_number != PALACE || column < LEFT || column >= LEFT + WIDTH / 16 ||
        row < TOP || row >= TOP + HEIGHT / 16) {
        return false;
    }
    /* The two palace layers scroll together. Put the palace art on the
       lower one and leave the upper one transparent except for the props
       and effects. Collision still comes from the script's first layer. */
    if (layer == LAYER_2) {
        static const u8 backdrop[8][7] = {
            { 0x51, 0x31, 0x51, 0x51, 0x51, 0x31, 0x51 },
            { 0x61, 0x65, 0x61, 0x80, 0x61, 0x65, 0x61 },
            { 0x71, 0x75, 0x2b, 0x2e, 0x2d, 0x75, 0x71 },
            { 0x45, 0x63, 0x3b, 0x3c, 0x3d, 0x63, 0x45 },
            { 0x2b, 0x45, 0x63, 0x45, 0x63, 0x45, 0x2d },
            { 0x3b, 0x63, 0x45, 0x63, 0x45, 0x63, 0x3d },
            { 0x45, 0x63, 0x45, 0x63, 0x45, 0x63, 0x45 },
            { 0x63, 0x45, 0x88, 0x89, 0x8a, 0x45, 0x63 },
        };
        u8 tile = backdrop[row - TOP][column - LEFT];
        for (int n = 0; n < CORNERS; n++) {
            cells[n] = map_tile_sets[map_properties.tile_sets[LAYER_1]].tiles[tile][n];
            /* Under the lip of a desk the palace normally shows its second
               layer through the transparent lower cells. */
            if (tile >= 0x3b && tile <= 0x3d && n >= 2) {
                cells[n] = map_tile_sets[map_properties.tile_sets[LAYER_1]].tiles[0x45][n];
            }
            cells[n].priority = 0;
        }
        return true;
    }
    unsigned first = STUDY_FIRST + (row - TOP) * 28 + (column - LEFT) * 2;
    for (unsigned n = 0; n < CORNERS; n++) {
        cells[n] = (Cell){ .tile = first + n / 2 * 14 + n % 2, .palette = PALETTE };
    }
    return true;
}

static void dot(Tile *art, int x, int y, int colour)
{
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT) {
        art[y / 8 * 14 + x / 8].dots[y % 8][x % 8] = colour;
    }
}

static void bar(Tile *art, int x, int y, int w, int h, int colour)
{
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            dot(art, x + i, y + j, colour);
        }
    }
}

static void shelves(Tile *a, int x)
{
    /* Recessed shelves between the palace ribs. */
    for (int side = 0; side < 2; side++) {
        int edge = x - 2 + side * 27;
        bar(a, edge, 7, 1, 44, OAK);
        for (int y = 8; y < 49; y += 10) {
            bar(a, edge - 1, y, 3, 1, BRASS);
            dot(a, edge, y + 1, WOOD);
        }
    }
    for (int y = 18; y <= 48; y += 10) {
        bar(a, x, y - 9, 24, 10, INK);
        for (int i = 1; i < 22; ) {
            int seed = i * 17 + y * 13 + x + i * y / 5 + x / 7;
            int h = 4 + seed % 4;
            int binding = (int[]){ WINE, SLATE, OAK, WOOD, STONE }[seed % 5];
            int w = 1 + seed % 3;
            bar(a, x + i, y - h, w, h, WOOD);
            bar(a, x + i, y - h, 1, h - 1, binding);
            dot(a, x + i, y - h, seed % 3 ? OAK : BRASS);
            dot(a, x + i, y - 2, seed % 2 ? WOOD : BRASS);
            i += w + 1;
        }
        bar(a, x - 1, y, 26, 1, OAK);
        for (int i = 1; i < 23; i += 5) {
            bar(a, x + i, y, 3, 1, BRASS);
        }
    }
}

static void flask(Tile *a, int x, int y, int liquid)
{
    bar(a, x - 1, y - 9, 3, 5, STONE);
    bar(a, x - 2, y - 9, 5, 1, BRASS);
    bar(a, x - 3, y - 5, 7, 5, SLATE);
    bar(a, x - 2, y - 6, 5, 7, STONE);
    bar(a, x - 2, y - 3, 5, 3, liquid);
    dot(a, x - 1, y - 5, WAX);
    dot(a, x - 2, y - 3, WHITE);
}

static void study(Tile *a, int frame, int age)
{
    memset(a, 0, STUDY_TILES * sizeof *a);
    shelves(a, 3);
    shelves(a, 85);
    /* A cut-down Magitek tube. Its two pipes run to the infusion chair. */
    for (int side = -1; side <= 1; side += 2) {
        int x = 56 + side * 12;
        bar(a, x - 1, 16, 3, 44, INK);
        bar(a, x, 16, 1, 44, BRASS);
        bar(a, x - side * 2, 21, 1, 34, LIGHT);
        bar(a, x - side * 3, 26, 1, 14, GLOW);
        for (int y = 24; y < 58; y += 11) {
            bar(a, x - 2, y, 5, 2, STONE);
        }
    }
    for (int y = 14; y <= 57; y += 43) {
        bar(a, 42, y, 28, 5, INK);
        bar(a, 43, y + 1, 26, 3, BRASS);
        bar(a, 44, y + 1, 24, 1, PARCHMENT);
        for (int x = 46; x < 69; x += 6) {
            dot(a, x, y + 3, SHADE);
        }
    }
    int bubbles = event_flag(0x3d) ? 0 : event_flag(0x3c) ? 2 : event_flag(0x3b) ? 4 : 7;
    for (int i = 0; i < bubbles; i++) {
        dot(a, 48 + i * 7 % 16, 55 - (frame / 4 + 11 * i) % 35, LIGHT);
    }
    flask(a, 39, 46, RED);
    flask(a, 70, 47, GLOW);
    flask(a, 100, 72, RED);
    flask(a, 106, 77, GLOW);
    flask(a, 5, 69, GLOW);

    /* Two salvaged piston pumps. The pressure travels down the brass
       feed pipes, through the pumps, then into the chair's contacts. */
    bool running = age >= 0 && age < 210;
    int tick = running ? age / 3 : 0;
    bar(a, 45, 67, 22, 25, INK);
    bar(a, 46, 68, 20, 23, STONE);
    bar(a, 48, 69, 16, 20, WOOD);
    for (int row = 70; row < 89; row += 4) {
        bar(a, 49, row, 14, 2, OAK);
    }
    for (int side = -1; side <= 1; side += 2) {
        int x = 56 + 27 * side;
        bar(a, x - 9, 58, 19, 34, INK);
        bar(a, x - 8, 59, 17, 32, SLATE);
        bar(a, x - 7, 60, 15, 1, STONE);
        bar(a, x - 5, 63, 11, 18, INK);
        int stroke = tick % 16;
        if (stroke > 8) {
            stroke = 16 - stroke;
        }
        int y = 64 + (side < 0 ? stroke : 8 - stroke);
        bar(a, x - 1, 63, 3, y - 62, STONE);
        bar(a, x - 4, y, 9, 6, BRASS);
        bar(a, x - 4, y + 1, 9, 1, PARCHMENT);
        for (int i = 0; i < 4; i++) {
            bar(a, x - 5 + i * 3, 84, 2, 3, running && tick % 5 >= i ? LIGHT : WINE);
        }
        for (int i = 0; i <= 15; i++) {
            int c = running && (tick - i + 32) % 12 < 3 ? LIGHT : BRASS;
            bar(a, 56 + side * (12 + i), 51, 1, 4, INK);
            bar(a, 56 + side * (12 + i), 52, 1, 2, c);
            bar(a, x - side * i, 76, 1, 4, INK);
            bar(a, x - side * i, 77, 1, 2, running && (tick - i + 27) % 12 < 3 ? LIGHT : BRASS);
        }
        bar(a, x - 1, 52, 3, 7, BRASS);
        bar(a, 55 + 11 * side, 72, 3, 13, running ? GLOW : STONE);
    }
}

static u16 rgb(unsigned r, unsigned g, unsigned b)
{
    return (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10;
}

void study_frame(void)
{
    static unsigned elapsed;
    if (map_number != PALACE || !object_order_length) {
        elapsed = 0;
        return;
    }
    MapPlace where = leader_object()->tile;
    if (where.x < LEFT || where.x >= LEFT + 7 || where.y < TOP || where.y > TOP + 8) {
        elapsed = 0;
        return;
    }
    int spell = 0;
    for (int n = 0; n < 3; n++) {
        if (event_flag(PUMP_FLAG + n)) {
            spell = n + 1;
        }
    }
    if (!spell) {
        elapsed = 0;
    }
    int age = spell ? (int)elapsed++ : -1;
    static const unsigned colours[] = {
        0, 0x100808, 0x211821, 0x303838, 0x586060, 0x382820, 0x584038, 0x907058,
        0xc8b898, 0xffdf92, 0x601810, 0x982820, 0xf07828, 0x306858, 0x78c8a8, 0xfff8d8
    };
    u16 *palette = picture.colours + PALETTE * 16;
    unsigned dark = age < 0 ? 0 : age < 60 ? age : age < 165 ? 60 : age < 225 ? 225 - age : 0;
    /* Fade the room, leaving the actors and message window alone. */
    for (int n = 16; dark && n < PALETTE * 16; n++) {
        unsigned c = picture.colours[n];
        unsigned f = 96 - dark;
        picture.colours[n] = rgb((c & 31) * f / 12, (c >> 5 & 31) * f / 12, (c >> 10 & 31) * f / 12);
    }
    for (unsigned i = 1; i < COUNT(colours); i++) {
        unsigned c = colours[i];
        unsigned f = i >= GLOW ? 96 : 96 - dark;
        palette[i] = rgb((c >> 16) * f / 96, (c >> 8 & 255) * f / 96, (c & 255) * f / 96);
    }
    /* The magic flash reaches the shadows under the desks too. The field
       restores the map's own layer math when the flash dies away. */
    if (spell && screen_tint_runs()) {
        layer_math.layers |= SHOW_BACKDROP;
    }
    if (spell) {
        palette[GLOW] = (u16[]){ 0, rgb(160, 88, 16), rgb(0, 104, 8), rgb(104, 48, 136) }[spell];
        palette[LIGHT] = (u16[]){ 0, rgb(255, 216, 88), rgb(96, 224, 32), rgb(224, 136, 208) }[spell];
    }
    Tile *art = tile_at(&field_map_tiles, STUDY_FIRST);
    study(art, field_frame_count, age);
    tiles_changed(&field_map_tiles, STUDY_FIRST, STUDY_TILES);
}
