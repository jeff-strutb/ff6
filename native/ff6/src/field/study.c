/* The room behind the desk in kefka_room.py. Draw into the map itself so the
   figures, the camera, the dialogue and the fades work as in the palace. */
#include <stdlib.h>
#include <string.h>
#include "field/field_map.h"
#include "field/field_frame.h"

enum { PALACE = 432, LEFT = 96, TOP = 20, WIDTH = 112, HEIGHT = 128, PALETTE = 6 };
enum { INK = 1, SHADE, SLATE, STONE, WOOD, OAK, BRASS, PARCHMENT, WAX, WINE, RED, FIRE, GLOW, LIGHT, WHITE };
enum { BOLT = 1, POISON, BIO, RITUAL_FLAG = 0x41 };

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

/* One octant reflected round the dial. The floor is seen from above at a slant. */
static void ring(Tile *art, int cx, int cy, int radius, int colour)
{
    int x = radius, error = 1 - radius;
    for (int y = 0; y <= x; y++) {
        for (int s = -1; s <= 1; s += 2) {
            for (int t = -1; t <= 1; t += 2) {
                dot(art, cx + s * x, cy + t * (y * 3 / 4), colour);
                dot(art, cx + s * y, cy + t * (x * 3 / 4), colour);
            }
        }
        if (error >= 0) {
            x--;
            error -= 2 * x;
        }
        error += 2 * y + 3;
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

static void candle(Tile *a, int x, int y, int frame, bool lit)
{
    bar(a, x - 3, y, 7, 2, INK);
    bar(a, x - 2, y, 5, 1, BRASS);
    bar(a, x - 1, y - 6, 3, 6, OAK);
    bar(a, x - 1, y - 6, 2, 5, PARCHMENT);
    bar(a, x - 1, y - 6, 1, 3, WAX);
    if (lit) {
        /* Dither the halo into the stonework. */
        for (int dy = -6; dy <= 6; dy++) {
            for (int dx = -6; dx <= 6; dx++) {
                int d = dx * dx + dy * dy;
                if (d < 35 && (dx + dy) % 2 == 0 && (d < 17 || dx % 2 == 0)) {
                    dot(a, x + dx, y - 9 + dy, d < 9 ? BRASS : d < 17 ? OAK : WOOD);
                }
            }
        }
        int sway = ((frame / 5 + x + y) % 3) - 1;
        bar(a, x - 1, y - 10, 3, 3, FIRE);
        bar(a, x + sway, y - 12, 1, 3, FIRE);
        bar(a, x, y - 10, 1, 3, WHITE);
        dot(a, x + sway, y - 11, WAX);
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
    flask(a, 42, 46, RED);
    flask(a, 70, 47, GLOW);
    flask(a, 100, 72, RED);
    flask(a, 106, 77, GLOW);
    flask(a, 5, 69, GLOW);

    /* A skull on the west bench, with the light falling from the right. */
    static const char skull[][12] = {
        "   12221   ", "  2344431  ", " 234444432 ", " 233344432 ",
        " 211132112 ", " 211131112 ", "  2321232  ", "   32223   ",
        "   21212   ", "    111    "
    };
    static const u8 bone[] = { INK, OAK, BRASS, PARCHMENT };
    for (int y = 0; y < 10; y++) {
        for (int x = 0; x < 11; x++) {
            if (skull[y][x] != ' ') {
                dot(a, 4 + x, 70 + y, bone[skull[y][x] - '1']);
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        int x = (int[]){ 36, 76, 24, 88, 33, 79 }[i];
        int y = (int[]){ 48, 48, 71, 71, 106, 106 }[i];
        candle(a, x, y, frame, age < 0 || age < 10 * i + 10 || age > 215 - 6 * i);
    }
}

/* Points of the seal, clockwise from the far edge. */
static const int dx[] = { 0, 13, 23, 27, 23, 13, 0, -13, -23, -27, -23, -13 };
static const int dy[] = { -20, -17, -10, 0, 10, 17, 20, 17, 10, 0, -10, -17 };

static void seal(Tile *a, int age, int spell)
{
    bool active = age >= 45 && age < 192;
    int rim = active ? GLOW : WOOD;
    ring(a, 56, 86, 31, rim);
    ring(a, 56, 86, 23, rim);
    ring(a, 56, 86, 17, active ? GLOW : WINE);
    for (int n = 0; n < 12; n++) {
        int x = 56 + dx[n], y = 86 + dy[n];
        int colour = BRASS;
        if (age >= 10 + n * 5 && age < 200) {
            colour = (age / 4 + n) % 6 < 2 ? WHITE : LIGHT;
        }
        bar(a, x, y - 1, 1, 4, colour);
        bar(a, x - 1, y - 1 + n % 3, 3, 1, colour);
        dot(a, x + (n % 2 ? 1 : -1), y + 2, colour);
        if (active && n % 2 == 0) {
            int other = (n + 4) % 12;
            for (int i = 0; i < 48; i++) {
                dot(a, x + (dx[other] - dx[n]) * i / 48, y + (dy[other] - dy[n]) * i / 48, GLOW);
            }
        }
    }
    if (!active) {
        return;
    }
    /* Use the field's four-frame pose cadence. Each mote follows one
       spoke, with a single bright glint as it reaches the shard. */
    int step = (age - 45) / 4;
    for (int n = 0; n < 12; n++) {
        int t = (step + n * 7) % 16;
        int x = 56 + dx[n] * (16 - t) / 16;
        int y = 86 + dy[n] - (dy[n] + 46) * t / 16;
        if (t == 12) {
            bar(a, x - 2, y, 5, 1, LIGHT);
            bar(a, x, y - 3, 1, 7, LIGHT);
        }
        dot(a, x, y + 1, GLOW);
        dot(a, x, y, t == 12 ? WHITE : LIGHT);
    }
    if (age < 90 || age >= 174) {
        return;
    }
    int frame = (age - 90) / 4;
    if (spell == BOLT) {
        /* A stroke, a pause, then a forked stroke. */
        if (frame % 7 >= 4) {
            return;
        }
        for (int side = -1; side <= 1; side += 2) {
            if (frame < 7 && side > 0) {
                continue;
            }
            int last = 56 + side * 24;
            for (int y = 0; y <= 40; y++) {
                int jag = (frame * 7 + y / 6 * 5 + y / 3 * 2) % 13 - 6;
                int x = 56 + side * (40 - y) * (24 + jag) / 40;
                bar(a, x - 1, y, 3, 1, GLOW);
                bar(a, last < x ? last : x, y, abs(x - last) + 1, 1, LIGHT);
                if (y % 13 == 5) {
                    for (int b = 0; b < 9; b++) {
                        dot(a, x + side * (b + b / 3), y + b, GLOW);
                    }
                }
                dot(a, x, y, WHITE);
                last = x;
            }
        }
    } else if (spell == POISON) {
        /* Stagger the rising bubbles. A highlight breaks up each contour. */
        for (int n = 0; n < 11; n++) {
            int t = (frame + 5 * n) % 17;
            int x = 56 + (n % 2 ? 1 : -1) * (13 + n * 7 % 20) + dx[t % 12] / 6;
            int y = 92 - t * 4;
            int size = t < 4 ? 1 : t > 14 ? 4 : 2 + n % 2;
            for (int j = -size; j <= size; j++) {
                for (int i = -size; i <= size; i++) {
                    if (i * i + j * j <= size * size) {
                        dot(a, x + i, y + j, GLOW);
                    }
                }
            }
            dot(a, x - 1, y - size / 2, LIGHT);
            dot(a, x, y - size / 2, WHITE);
        }
    } else {
        /* Paired wisps spiral inward. Interpolate between the twelve marks
           so the tails follow the heads rather than jumping between marks. */
        for (int n = 0; n < 24; n++) {
            int angle = (frame * 3 + 48 - n) % 48;
            int i = angle / 4, j = (i + 1) % 12, f = angle % 4;
            int r = 42 - frame * 2 + n / 2;
            int x = (dx[i] * (4 - f) + dx[j] * f) * r / 108;
            int y = (dy[i] * (4 - f) + dy[j] * f) * r / 108;
            for (int side = -1; side <= 1; side += 2) {
                int u = 56 + side * x, v = 44 + side * y;
                int width = 1 + (23 - n) / 6;
                bar(a, u - width / 2, v, width, 2, GLOW);
                dot(a, u, v, n < 4 ? WHITE : LIGHT);
            }
        }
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
        if (event_flag(RITUAL_FLAG + n)) {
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
    seal(art, age, spell);
    tiles_changed(&field_map_tiles, STUDY_FIRST, STUDY_TILES);
}
