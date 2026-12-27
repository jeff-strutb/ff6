/* The old infusion rig in the research hall (tools/convert/kefka_infusion.py): the chair, parked on the upper walkway
   or standing in the aisle with its cables run to the two tubes, the current that runs down a cable to the chair, or
   back up it to whoever is in the tube, and the flask in the hand of the one who injects what was drawn. The chair
   and the brass wires are drawn here; the flask is the original's, off the signs of its shops. The chair is sprites
   under everybody else's, so whoever sits in it is in front.
   Where Kefka tries what the girl can do (LAB) there is no chair: one of the factory's own engines stands in the middle
   of the hall, with a wire to her tube, and works while there is current.
   The first time it is done in a room of its own (tools/convert/kefka_workrooms.py), with the girl in an Esper
   chamber: what she has runs through a glass tube to his chair and by a needle into his arm, and at last it races.
   While the hall is taken down the chair stands away in the east, and he takes it in tow; its cables lie about, and
   what was drawn from Celes stands among other flasks.
   In his hidden room (tools/convert/kefka_study.py) he has a chair and a glass tube like those of the first time, from
   the captive Esper's chamber, and does it himself.
   And in the bay (tools/convert/kefka_bay.py) he empties it into the great column, and what that has runs down the
   cables into three suits of Armor, as in the opening movie; those cables are the factory's own, and the sparks and
   the steam the original's. */
#include <string.h>

#include "data/field_map_tables.h"
#include "data/field_objects_tables.h"
#include "data/world_ground_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { LAB = 435, RESEARCH = 439, DISMANTLED = 442, STUDY = 443, BAY = 444, INJECTION = 445 };
                /* the hall, and as it is taken down; his hidden room; the bay; the first time */
/* event flags, as in kefka_infusion.py */
enum { LEFT_TUBE = 0x70, RIGHT_TUBE, OVERLOAD = 0x73, MEMORY, CHAIR_OUT, CHAIR_GONE, FILLS, EMPTIES };
enum { GENTLE = 0x60, DARK, BACKWARD, IN_TOW, LEFT_CABLE, RIGHT_CABLE, RUNIC };
enum { COLUMN_LIT = 0x79, CABLES_OFF, GATE_OPEN, DAYLIGHT };
enum { PALETTE = 7, FLASK_PALETTE = 4, SPARK_PALETTE = 2, CABLE_PALETTE = 5, STEAM_PALETTE = 6 };
enum { GLOW_TILES = 480, RIG_TILES = 512, UNDER_ALL = 112 };

static bool in_the_hall(void)
{
    return map_number == LAB || map_number == RESEARCH || map_number == DISMANTLED;
}

/* The two rooms in which he sits in the chair himself, and what he is given comes through a glass tube. */
static bool is_through_tube(void)
{
    return map_number == INJECTION || map_number == STUDY;
}

/* ---- the art ---- */

/* The left half of the chair; the right one is its mirror image. A letter is a colour of rig_colours, from a = 4. */
enum { CHAIR_LINES = 40, HALF_CHAIR = 16 };
static const char chair_art[CHAIR_LINES][HALF_CHAIR + 1] = {
    "...........aaaaa", "..........abcccc", ".........abcdddd", ".........abcdeee", "......aaaabccccc",
    ".....aijabbbbbbb", ".....aiiaaaaaaaa", "....aaiabfffffff", "....abcabfgggggg", "....abcabfghhhhh",
    "....abcabfgghhhg", "....abcabffggggg", "....abcabaffffff", "....abcabcaaaaaa", "....abcabcbfffff",
    "....abcabcbfgggg", "....abcabcbfgghg", "....abcabcbfgggg", "....abcabcbffggg", "..aaabcabcbfgggg",
    ".abccdcabcbfgggg", ".abcdeedabbffggg", ".aakkkkaabbfffff", ".abkkkkcabaaaaaa", ".abccddcabcccccc",
    ".aabbccbabcddddd", "..abfgcaabfggggg", "..abfgcabfgghhhh", "..abfgcabfgggggg", "..abbbcabffggggg",
    "..abcbbaabffffff", "..abcbaaabbbbbbb", "..abcba.abcccccc", "..abcba.abkkkkbb", "..abcba.abkkkkbb",
    ".aabcbaaabbbbbbb", ".abccccbbbbbbbbb", ".abcddddcccccccc", ".aabbbbbbbbbbbbb", "..aaaaaaaaaaaaaa"
};
/* the glow 1 to 3: it is gold, whatever runs in the wire, and the flask shows what that is; then a to l: outline, three irons, steel, three leathers, two brasses, canvas, red paint */
static const u8 rig_colours[16][3] = {
    { 0, 0, 0 }, { 248, 48, 0 }, { 248, 200, 56 }, { 248, 248, 248 },
    { 16, 8, 16 }, { 48, 40, 48 }, { 88, 80, 88 }, { 136, 120, 128 }, { 200, 184, 176 },
    { 64, 24, 24 }, { 104, 48, 32 }, { 152, 80, 56 }, { 144, 104, 48 }, { 224, 176, 96 },
    { 192, 160, 112 }, { 168, 32, 32 }
};
enum { OUTLINE = 4, BRASS = 12, BRASS_LIGHT = 13, GLOWS = 3 };

/* Squares of 16 by 16 dots, eight in a row. The upper four of the chair are one large sprite. In the bay there is no
   chair and no wire, and the cables, the sparks and the steam have their places. */
enum { CHAIR = 0, CHAIR_FOOT = 2, WIRE = 4, FLASK_EMPTY = 10, FLASK_FULL, FLASK_IN_HAND };
enum { HANGING = 0, SPARKS = 4, STEAM = 8, EFFECT_PICTURES = 4, SQUARES = 16, SQUARE = 16 };
enum { WIRE_SQUARES = 4, WIRE_DOTS = WIRE_SQUARES * SQUARE };

/* The tube from the chamber to his chair has the places of the wire and of the flasks. */
static const u8 tube_squares[] = { 4, 5, 6, 7, 10, 11, 12 };
enum { TUBE_SQUARES = COUNT(tube_squares) };
typedef struct Spot { int x, y; } Spot; /* in dots of the map */
typedef struct Tube {
    Spot begins, chair;
    int squares, sag;
    u8 palette;                         /* in the one room the girl has the other's, in the other the Esper */
} Tube;
static const Tube first_tube = { { 9 * 16 + 3, 13 * 16 }, { 16 * 16 - 8, 13 * 16 - 21 }, TUBE_SQUARES, 12, 5 };
static const Tube own_tube = { { 16 * 16 + 3, 13 * 16 }, { 19 * 16 - 8, 13 * 16 - 21 }, 3, 5, 4 };

static const Tube *tube_here(void)
{
    return map_number == STUDY ? &own_tube : &first_tube;
}

static int tube_dots(void)
{
    return tube_here()->squares * SQUARE;
}

enum { TUBE_OUTLINE = 1, TUBE_SHINE, TUBE_EMPTY, TUBE_BRASS, TUBE_BRASS_LIGHT, FLUID_FLASH, FLUID_PALE,
       FLUID_DEEP };
static int tube_first, tube_last, tube_moved;   /* the fluid is from the one dot to the other, and has come so far */

/* The engine, square by square, is of these kinds of the hall's second layer, all in one of its sets of colours. It has
   the places of the chair and the flasks, and the flasks' colours. */
enum { ENGINE_COLUMNS = 3, ENGINE_ROWS = 4, ENGINE_SQUARES = ENGINE_COLUMNS * ENGINE_ROWS };
enum { HALL_KINDS = 67, HALL_ART = 54, HALL_PALETTE = 24, ENGINE_COLOURS = 1, ENGINE_PALETTE = FLASK_PALETTE };
static const u8 engine_kinds[ENGINE_SQUARES] = {
    0x50, 0x51, 0x52, 0x60, 0x61, 0x62, 0x70, 0x71, 0x72, 0x80, 0x81, 0x82
};
static const u8 engine_squares[ENGINE_SQUARES] = { 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15 };

/* The cables of the bay are of the factory, whose colours are map palette 24. */
enum { FACTORY_ART = 67, CABLE_TILE = 112, CABLE_COLOURS = 3 };
/* In object_picture_sets; before the pictures of each comes an empty tile. They keep the people's sets of colours. */
enum { SPARK_PICTURE_SET = 111, STEAM_PICTURE_SET = 113 };

static int fluid_lines;                 /* in the flask in somebody's hand */

static Tile *corner_of(Tile *art, unsigned square, unsigned corner)
{
    return &art[(square / 8 * 2 + corner / 2) * 16 + square % 8 * 2 + corner % 2];
}

static void dot(Tile *art, unsigned square, int x, int y, int colour)
{
    unsigned column = square % 8 * SQUARE + (unsigned)x, line = square / 8 * SQUARE + (unsigned)y;

    if (colour != 0) {
        art[line / 8 * 16 + column / 8].dots[line % 8][column % 8] = (u8)colour;
    }
}

static int letter_colour(char letter)
{
    return letter == '.' ? 0 : letter - 'a' + OUTLINE;
}

/* How far a wire hangs below its square's top, so many dots from the tube: it sags, and ends a little lower. */
static int wire_drop(int from_tube)
{
    return 2 + from_tube * 5 / WIRE_DOTS + from_tube * (WIRE_DOTS - from_tube) / 200;
}

static void draw_chair(Tile *art)
{
    for (int y = 0; y < CHAIR_LINES; y++) {
        unsigned square = y < 2 * SQUARE ? CHAIR + y / SQUARE * 8u : CHAIR_FOOT;

        for (int x = 0; x < HALF_CHAIR; x++) {
            int colour = letter_colour(chair_art[y][x]);

            dot(art, square, x, y % SQUARE, colour);
            dot(art, square + 1, SQUARE - 1 - x, y % SQUARE, colour);
        }
    }
}

static void draw_wire(Tile *art)
{
    for (int x = 0; x < WIRE_DOTS; x++) {
        unsigned square = WIRE + (unsigned)x / SQUARE;
        int y = wire_drop(x);
        bool ring = x % 6 == 0;

        dot(art, square, x % SQUARE, y - 1, OUTLINE);
        dot(art, square, x % SQUARE, y, ring ? OUTLINE : BRASS_LIGHT);
        dot(art, square, x % SQUARE, y + 1, ring ? OUTLINE : BRASS);
        dot(art, square, x % SQUARE, y + 2, OUTLINE);
    }
}

/* Four pictures of the glow, growing, in the last two rows of the tiles that all maps share, which are empty. */
static void draw_glow(void)
{
    Tile art[32];

    memset(art, 0, sizeof art);
    for (int stage = 0; stage < EFFECT_PICTURES; stage++) {
        for (int y = 0; y < SQUARE; y++) {
            for (int x = 0; x < SQUARE; x++) {
                int u = x - 7, v = y - 7, d = u * u + v * v;
                int size = 3 + stage * 3;
                int colour = d < size ? 3 : d < size * 2 ? 2 : 0;

                if ((!u || !v) && d < size * 5) {
                    colour = d < size * 2 ? 3 : 1;
                }
                art[stage * 2 + x / 8 + (y / 8) * 16].dots[y % 8][x % 8] = (u8)colour;
            }
        }
    }
    tiles_write(&field_sprite_tiles, GLOW_TILES, art, COUNT(art));
}

static void copy_picture(Tile *art, unsigned square, unsigned set, unsigned picture_number)
{
    for (unsigned corner = 0; corner < 4; corner++) {
        *corner_of(art, square, corner) = object_tiles[object_picture_sets[set] + 1 + picture_number * 4 + corner];
    }
}

/* The flask is painted on a sign, among whose tiles it stands: these are its lines and columns. What is in it has the
   colours 6 and 7 of the sign. It stands so many lines high; where there is none the glass is dark. */
enum { SIGN_ART = 18, SIGN_COLOURS = 6, SIGN_PALETTE = 6, SIGN = 3 };
enum { FLASK_LEFT = 3, FLASK_RIGHT = 11, FLASK_TOP = 4, FLASK_FOOT = 13 };
enum { FLUID_LIGHT = 6, FLUID_DARK = 7, FLUID_BOTTOM = 11, FLUID_LINES = 6, DARK_GLASS = 4, SHADOW = 5 };

static void copy_flask(Tile *art, unsigned square, int lines)
{
    static const u8 tiles[4] = { 95, 96, 107, 108 };

    for (int y = FLASK_TOP; y <= FLASK_FOOT; y++) {
        for (int x = FLASK_LEFT; x <= FLASK_RIGHT; x++) {
            unsigned corner = (unsigned)(y / 8 * 2 + x / 8);
            u8 colour = map_graphics[SIGN_ART][tiles[corner]].dots[y % 8][x % 8];

            if ((colour == FLUID_LIGHT || colour == FLUID_DARK) && FLUID_BOTTOM - y >= lines) {
                colour = colour == FLUID_LIGHT ? DARK_GLASS : SHADOW;
            }
            corner_of(art, square, corner)->dots[y % 8][x % 8] = colour != SIGN ? colour : 0;
        }
    }
}

/* The cable as it hangs, one at either side of a square. */
static void copy_hanging_cables(Tile *art)
{
    const Tile *from = &map_graphics[FACTORY_ART][CABLE_TILE];

    for (unsigned corner = 0; corner < 4; corner++) {
        for (unsigned y = 0; y < 8; y++) {
            for (unsigned x = 0; x < 8; x++) {
                corner_of(art, HANGING, corner)->dots[y][x] = from->dots[corner % 2 != 0 ? 7 - x : x][y];
            }
        }
    }
}

/* How far the tube's upper edge is below its ends. */
static int tube_drop(int x)
{
    int last = tube_dots() - 1;

    return tube_here()->sag * 4 * x * (last - x) / (last * last);
}

/* A square of it hangs as low as the higher of its two sides. */
static int tube_square_drop(int n)
{
    int left = tube_drop(n * SQUARE), right = tube_drop(n * SQUARE + SQUARE - 1);

    return left < right ? left : right;
}

static int fluid_colour(int x)
{
    int wave = event_flag(OVERLOAD) ? 14 : 28, at = (x - tube_moved) % wave;

    if (x < tube_first || x >= tube_last) {
        return TUBE_EMPTY;
    }
    at += at < 0 ? wave : 0;
    return at * 4 < wave ? FLUID_FLASH : at * 4 < wave * 3 ? FLUID_PALE : FLUID_DEEP;
}

/* Glass, with brass at both ends and in the middle, and a needle at his. */
static void draw_tube(Tile *art)
{
    enum { THICK = 6, NEEDLE = 6, BRASS_AT_ENDS = 6, BRASS_IN_MIDDLE = 2, NOTHING = 0 };
    const int DOTS = tube_dots();

    for (int x = 0; x < DOTS; x++) {
        int n = x / SQUARE, top = tube_drop(x) - tube_square_drop(n), fluid = fluid_colour(x);
        int from_middle = 2 * x - (DOTS - 1);
        bool brass = x < BRASS_AT_ENDS || x >= DOTS - NEEDLE - BRASS_AT_ENDS
            || (from_middle > -2 * BRASS_IN_MIDDLE && from_middle < 2 * BRASS_IN_MIDDLE);
        const int glass[THICK] = { TUBE_OUTLINE, TUBE_SHINE, fluid, fluid, fluid, TUBE_OUTLINE };
        static const int metal[THICK] = { TUBE_OUTLINE, TUBE_BRASS_LIGHT, TUBE_BRASS_LIGHT, TUBE_BRASS, TUBE_BRASS,
                                          TUBE_OUTLINE };
        static const int needle[THICK] = { NOTHING, NOTHING, TUBE_OUTLINE, TUBE_SHINE, TUBE_OUTLINE, NOTHING };

        for (int y = 0; y < THICK; y++) {
            dot(art, tube_squares[n], x % SQUARE, top + y,
                x >= DOTS - NEEDLE ? needle[y] : brass ? metal[y] : glass[y]);
        }
    }
}

static void copy_engine(Tile *art)
{
    for (unsigned n = 0; n < ENGINE_SQUARES; n++) {
        for (unsigned corner = 0; corner < 4; corner++) {
            Cell cell = map_tile_sets[HALL_KINDS].tiles[engine_kinds[n]][corner];

            for (unsigned y = 0; y < 8; y++) {
                for (unsigned x = 0; x < 8; x++) {
                    corner_of(art, engine_squares[n], corner)->dots[y][x] =
                        map_graphics[HALL_ART][cell.tile].dots[cell.vflip ? 7 - y : y][cell.hflip ? 7 - x : x];
                }
            }
        }
    }
}

static void draw_rig(void)
{
    Tile art[SQUARES * 4];

    memset(art, 0, sizeof art);
    if (map_number == BAY) {
        copy_hanging_cables(art);
        for (unsigned n = 0; n < EFFECT_PICTURES; n++) {
            copy_picture(art, SPARKS + n, SPARK_PICTURE_SET, n);
            copy_picture(art, STEAM + n, STEAM_PICTURE_SET, n);
        }
    } else if (map_number == LAB) {
        copy_engine(art);
        draw_wire(art);
    } else {
        draw_chair(art);
    }
    if (is_through_tube()) {
        draw_tube(art);
    } else if (map_number != LAB) {
        copy_flask(art, FLASK_IN_HAND, fluid_lines);
    }
    if (in_the_hall() && map_number != LAB) {
        draw_wire(art);
        copy_flask(art, FLASK_EMPTY, 0);
        copy_flask(art, FLASK_FULL, FLUID_LINES);
    }
    tiles_write(&field_sprite_tiles, RIG_TILES, art, COUNT(art));
}

/* ---- the light of what was drawn ---- */

/* What is in the flask: two colours each, of the original's people. */
typedef struct Fluid { u8 set, light, dark; } Fluid;
static const Fluid red_fluid = { 1, 13, 12 }, green_fluid = { 0, 8, 9 }, blue_fluid = { 3, 13, 12 };
static const Fluid gold_fluid = { 3, 8, 9 }, purple_fluid = { 2, 10, 11 };

static Fluid what_is_drawn(void)
{
    bool cold = event_flag(RIGHT_TUBE), warm = event_flag(LEFT_TUBE);

    if (event_flag(GENTLE)) {
        return green_fluid;
    }
    if (map_number == INJECTION || map_number == BAY) {
        return red_fluid;
    }
    if (map_number == DISMANTLED || event_flag(DARK)) {
        return purple_fluid;
    }
    if (map_number == STUDY || (cold && warm)) {
        return gold_fluid;
    }
    return cold ? blue_fluid : red_fluid;
}

static bool flask_out;                  /* in somebody's hand: from when it is filled until it has been emptied */

static void change_flask(void)
{
    enum { FILLING = 12, EMPTYING = 7 };        /* frames for a line */
    static unsigned time;
    static bool emptying;
    static Fluid fluid;
    bool fills = event_flag(FILLS), empties = event_flag(EMPTIES);

    if (fills && !flask_out) {
        fluid_lines = map_number == BAY ? FLUID_LINES : 0;      /* there he has it with him */
        flask_out = true;
    } else if (!fills && !empties && (emptying || (map_number != BAY && !event_flag(CHAIR_OUT)))) {
        flask_out = false;
    }
    if (fills == empties || emptying != empties) {
        time = 0;
    }
    emptying = empties;
    if (fills != empties && ++time % (fills ? FILLING : EMPTYING) == 0) {
        fluid_lines += fills ? fluid_lines < FLUID_LINES : -(fluid_lines > 0);
    }
    if (fills || map_number == DISMANTLED) {
        fluid = what_is_drawn();
    }
    /* Nobody has this set of colours while a flask is to be seen. */
    if (flask_out || map_number == DISMANTLED) {
        u16 *colours = &picture.colours[128 + 16 * FLASK_PALETTE];

        for (unsigned n = 1; n < FLUID_LIGHT; n++) {
            colours[n] = map_palettes[SIGN_PALETTE][16 * SIGN_COLOURS + n];
        }
        colours[FLUID_LIGHT] = object_colour_sets[fluid.set][fluid.light];
        colours[FLUID_DARK] = object_colour_sets[fluid.set][fluid.dark];
    }
}

/* ---- where it stands, in dots of the map ---- */

static const Spot parked = { 6 * 16 + 8, 12 * 16 - 20 }, in_the_aisle = { 9 * 16 + 8, 15 * 16 - 21 };
static const Spot put_away = { 19 * 16 + 8, 12 * 16 - 20 };
static const Spot left_wire = { 6 * 16, 11 * 16 }, right_wire = { 8 * 16, 18 * 16 };
static const Spot flasks = { 15 * 16, 19 * 16 };   /* three in a row; the last is hers */
static Spot towed;                      /* the chair behind him */
enum { TUBE_LEFT = 94, TUBE_RIGHT = 242, WIRE_TOP = 15 * 16 - 4 };

static void put_sprite(unsigned *place, unsigned square, u8 palette, int x, int y, bool mirrored, bool large)
{
    int size = large ? 2 * SQUARE : SQUARE;

    x += MIDDLE_LEFT - map_scroll_x(LAYER_1) + field_slide;
    y += field_slide_down - map_scroll_y(LAYER_1) - 1 - shake_objects;
    if (*place < SPRITES && field_view_shows(x, y, size, size)) {
        field_sprites[(*place)++] = (Sprite){
            .x = (s16)x, .y = (s16)y, .tile = (u16)(RIG_TILES + square / 8 * 32 + square % 8 * 2),
            .palette = palette, .priority = 2, .hflip = mirrored, .large = large, .shown = true
        };
    }
}

static void put_square(unsigned *place, unsigned square, u8 palette, int x, int y)
{
    put_sprite(place, square, palette, x, y, false, false);
}

/* It comes after him when he is so far away. */
static void tow_chair(void)
{
    enum { ROPE = 26, FAR = 200 };
    const Object *leader = leader_object();
    int across = object_dots_x(leader) - 8 - towed.x, down = object_dots_y(leader) - 22 - towed.y;
    int most = across * across > down * down ? across : down;

    if (!event_flag(IN_TOW)) {
        towed = put_away;
        return;
    }
    if (most < 0) {
        most = -most;
    }
    if (most > ROPE && most < FAR) {
        towed.x += across * (most - ROPE) / most;
        towed.y += down * (most - ROPE) / most;
    }
}

static Spot chair_spot(void)
{
    if (event_flag(CHAIR_OUT)) {
        return in_the_aisle;
    }
    return map_number == DISMANTLED ? towed : parked;
}

/* From a tube towards the chair; what goes to the right one is turned round. */
static void put_wire(unsigned *place, bool to_the_right)
{
    for (int n = 0; n < WIRE_SQUARES; n++) {
        put_sprite(place, WIRE + (unsigned)n, PALETTE,
                   to_the_right ? TUBE_RIGHT - (n + 1) * SQUARE : TUBE_LEFT + n * SQUARE, WIRE_TOP, to_the_right, false);
    }
}

/* One that has been taken off: a piece of it on the floor. */
static void put_loose_wire(unsigned *place, Spot at)
{
    put_square(place, WIRE + 1, PALETTE, at.x, at.y);
    put_square(place, WIRE + 2, PALETTE, at.x + SQUARE, at.y);
}

/* What he has to find in the hall that is taken down, where it lies until he has it. */
static void put_the_rest(unsigned *place)
{
    if (!event_flag(LEFT_CABLE)) {
        put_loose_wire(place, left_wire);
    }
    if (!event_flag(RIGHT_CABLE)) {
        put_loose_wire(place, right_wire);
    }
    for (int n = 0; n < 3; n++) {
        if (n < 2 || !event_flag(RUNIC)) {
            put_square(place, n < 2 ? FLASK_EMPTY : FLASK_FULL, FLASK_PALETTE, flasks.x + n * SQUARE, flasks.y);
        }
    }
}

/* On the side he faces. */
static void put_flask_in_hand(unsigned *place)
{
    enum { AT_HIS_SIDE = 9 };
    const Object *holder = leader_object();

    if (flask_out) {
        put_square(place, FLASK_IN_HAND, FLASK_PALETTE,
                   object_dots_x(holder) + (holder->facing == FACING_LEFT ? -AT_HIS_SIDE : AT_HIS_SIDE),
                   object_dots_y(holder) - 11);
    }
}

static void put_chair(unsigned *place, Spot at)
{
    put_sprite(place, CHAIR, PALETTE, at.x, at.y, false, true);
    put_square(place, CHAIR_FOOT, PALETTE, at.x, at.y + 2 * SQUARE);
    put_square(place, CHAIR_FOOT + 1, PALETTE, at.x + SQUARE, at.y + 2 * SQUARE);
}

/* ---- the girl in the Esper chamber ---- */

/* Whether it is she, who stands in the middle of the round plate and not on a tile: her place in the picture is moved
   there. All of her is before the machine, whose rim would hide her legs, and the glass is before her. */
bool infusion_in_chamber(const Object *object, s16 *x, s16 *y)
{
    enum { IN_LAB = 29, IN_INJECTION = 17 };        /* her number, as in kefka_crown.py */
    enum { TO_THE_RIGHT = 4, DOWN_TO_IT = 17 };

    if (!(map_number == LAB && object_number(object) == IN_LAB)
        && !(map_number == INJECTION && object_number(object) == IN_INJECTION)) {
        return false;
    }
    *x += TO_THE_RIGHT;
    *y += DOWN_TO_IT;
    return true;
}

/* ---- his chair, and the tube to it from the chamber ---- */

static void put_chair_and_tube(unsigned *place)
{
    const Tube *tube = tube_here();

    for (int n = 0; n < tube->squares; n++) {
        put_square(place, tube_squares[n], tube->palette, tube->begins.x + n * SQUARE,
                   tube->begins.y + tube_square_drop(n));
    }
    put_chair(place, tube->chair);
}

/* It fills from the chamber, and runs dry from there when it is shut off. */
static void fluid_runs(bool running)
{
    int speed = event_flag(OVERLOAD) ? 5 : 1;

    tube_moved += speed;
    if (running) {
        tube_first = 0;
        tube_last += tube_last < tube_dots() ? speed : 0;
    } else if (tube_first < tube_last) {
        tube_first += 2;
    } else {
        tube_first = tube_last = tube_moved = 0;
    }
}

/* A colour so many 64ths of the way to another one. */
static u16 towards(u16 colour, u16 other, unsigned part)
{
    unsigned out = 0;

    for (unsigned shift = 0; shift < 15; shift += 5) {
        unsigned from = colour >> shift & 31, to = other >> shift & 31;

        out |= (from * (64 - part) + to * part) / 64 << shift;
    }
    return (u16)out;
}

/* ---- the engine in the middle of the hall, and the wire from it to her tube ---- */

static const Spot engine = { 9 * 16, 12 * 16 };

/* It shakes while it works, and more when it is driven too hard. */
static void put_engine(unsigned *place)
{
    unsigned beat = event_flag(OVERLOAD) ? 2 : 4;
    int shake = event_flag(LEFT_TUBE) ? (int)(field_frame_count / beat % 2) : 0;

    for (int n = 0; n < ENGINE_SQUARES; n++) {
        put_square(place, engine_squares[n], ENGINE_PALETTE, engine.x + n % ENGINE_COLUMNS * SQUARE,
                   engine.y + n / ENGINE_COLUMNS * SQUARE - shake);
    }
    put_wire(place, false);
}

/* Its own colours, and the brighter the more current it gives. */
static void colour_engine(unsigned time)
{
    enum { HOT = 31 | 26 << 5 | 12 << 10, SLOW = 48, FAST = 20 };
    unsigned round = event_flag(OVERLOAD) ? FAST : SLOW, at = time % round;
    unsigned wave = at < round / 2 ? at : round - at;
    unsigned light = time == 0 ? 0 : (event_flag(OVERLOAD) ? 16 : 6) + wave * 12 / (round / 2);

    for (unsigned n = 1; n < SET_COLOURS; n++) {
        u16 colour = map_palettes[HALL_PALETTE][16 * ENGINE_COLOURS + n];

        /* only the bright metal glows */
        picture.colours[128 + 16 * ENGINE_PALETTE + n] = towards(colour, HOT, light * 2 * (colour >> 5 & 31) / 32);
    }
}

/* ---- the bay: from the bridge the cables hang down to the three Armors ---- */

static const s16 armor_columns[] = { 11 * 16, 15 * 16, 19 * 16 };
enum { BRIDGE_FOOT = 15 * 16, ARMOR_TOP = 19 * 16 - 16, HANGING_SQUARES = 3 };
static unsigned time_off;               /* frames since the cables came off */

static void put_hanging_cables(unsigned *place)
{
    enum { DOTS_A_FRAME = 2 };
    int up = event_flag(CABLES_OFF) ? (int)time_off * DOTS_A_FRAME : 0;

    for (unsigned n = 0; n < COUNT(armor_columns); n++) {
        for (int square = 0; square < HANGING_SQUARES; square++) {
            int y = BRIDGE_FOOT + square * SQUARE - up;

            if (y > BRIDGE_FOOT - SQUARE) {
                put_square(place, HANGING, CABLE_PALETTE, armor_columns[n], y);
            }
        }
    }
}

/* With the frame's other sprites, behind them all. */
void infusion_place_rig(void)
{
    unsigned place = UNDER_ALL;

    if ((in_the_hall() && map_number != LAB) || map_number == BAY) {
        put_flask_in_hand(&place);
    }
    if (map_number == BAY) {
        put_hanging_cables(&place);
    }
    if (is_through_tube()) {
        put_chair_and_tube(&place);
    }
    if (map_number == LAB) {
        put_engine(&place);
    } else if (in_the_hall() && !event_flag(CHAIR_GONE)) {
        bool taken_down = map_number == DISMANTLED;

        tow_chair();
        put_chair(&place, chair_spot());
        if (event_flag(CHAIR_OUT)) {
            if (!taken_down || event_flag(LEFT_CABLE)) {
                put_wire(&place, false);
            }
            if (!taken_down || event_flag(RIGHT_CABLE)) {
                put_wire(&place, true);
            }
        }
        if (taken_down) {
            put_the_rest(&place);
        }
    }
}

/* ---- the colours and the current ---- */

/* Where a spark is so many of so many steps after it set out from the tube: on the wire, all the way to the chair. */
enum { WIRE_STEPS = 48 };
static Spot spark_spot(int step, bool cold)
{
    int along = step * (WIRE_DOTS - 1) / (WIRE_STEPS - 1);

    return (Spot){ cold ? TUBE_RIGHT - along : TUBE_LEFT + along, WIRE_TOP + wire_drop(along) };
}

/* The first tile of a square. */
static unsigned tile_of(unsigned square)
{
    return RIG_TILES + square / 8 * 32 + square % 8 * 2;
}

/* Drawn over everybody; `n` is its place among those that are. */
static void put_effect(unsigned n, unsigned tile, u8 palette, int x, int y)
{
    picture.sprites[n] = (Sprite){
        .x = (s16)(x - 7 - map_scroll_x(LAYER_1) + MIDDLE_LEFT + field_slide),
        .y = (s16)(y - 7 - map_scroll_y(LAYER_1) - 1 + field_slide_down),
        .tile = (u16)tile, .palette = palette, .priority = 3, .shown = true
    };
}

/* A flag's strength: so many frames after it was set it is whole, 64, and it goes as it came. */
static unsigned grows(unsigned *frames, bool on, unsigned whole)
{
    if (!on) {
        *frames -= *frames > 0;
    } else if (*frames < whole) {
        ++*frames;
    }
    return *frames * 64 / whole;
}

static void bay_frame(void)
{
    enum { RED_LIGHT = 31 | 4 << 5 | 3 << 10, RED_SHADE = 14, WHITE = 0x7FFF, LIGHT_FROM_GATE = 6 };
    enum { GLASS = 12, GLASS_COLOURS = 4, STEAM_FRAMES = 48, PUFFS = 5 };
    static unsigned time, lit, charged, darkened, opened, daylight;
    bool running = event_flag(LEFT_TUBE);
    unsigned heat, power, darkness, light, whiteness, pulse;

    time = running ? time + 1 : 0;
    time_off = event_flag(CABLES_OFF) ? time_off + 1 : 0;
    heat = grows(&lit, event_flag(COLUMN_LIT), 90);
    power = grows(&charged, running && time > 40, 60);
    darkness = grows(&darkened, event_flag(DARK), 40);
    light = grows(&opened, event_flag(GATE_OPEN), 100);
    whiteness = grows(&daylight, event_flag(DAYLIGHT), 200);
    pulse = field_frame_count % 32;
    pulse = pulse < 16 ? pulse : 31 - pulse;

    for (unsigned n = 1; n < SET_COLOURS; n++) {
        picture.colours[128 + 16 * CABLE_PALETTE + n] = map_palettes[24][16 * CABLE_COLOURS + n];
    }
    /* Whoever is there stays as he is; the machinery grows dark, and the Armors glow with what runs into them. */
    for (unsigned n = 16; n < 128; n++) {
        picture.colours[n] = towards(picture.colours[n], 0, darkness * 38 / 64);
    }
    for (unsigned n = 128 + 16 * PALETTE + 1; n < 256; n++) {
        picture.colours[n] = towards(towards(picture.colours[n], 0, darkness * 24 / 64), RED_LIGHT, power * (12 + pulse) / 64);
    }
    for (unsigned n = GLASS; n < GLASS + GLASS_COLOURS; n++) {
        u16 colour = picture.colours[n];
        u16 red = towards(RED_SHADE, RED_LIGHT, 2 * (colour >> 5 & 31));

        picture.colours[n] = towards(colour, red, heat * (48 + pulse) / 64);
    }
    /* First a red streak, then the day. */
    for (unsigned n = 16 * LIGHT_FROM_GATE; n < 16 * (LIGHT_FROM_GATE + 1); n++) {
        picture.colours[n] = towards(RED_LIGHT, WHITE, light);
    }
    for (unsigned n = 0; n < 256 && whiteness > 0; n++) {
        picture.colours[n] = towards(picture.colours[n], WHITE, whiteness);
    }

    if (running) {
        enum { SPARKS_AT_ONCE = 15, STEPS = 40, APART = 8 };

        for (unsigned n = 0; n < SPARKS_AT_ONCE; n++) {
            unsigned age = time - n / 3 * APART, armor = n % 3;
            bool right = (n / 3 + armor) % 2 != 0, leaps = event_flag(OVERLOAD) && n / 3 % 2 != 0;
            int step = (int)(age % STEPS);

            if (time > n / 3 * APART) {
                put_effect(n, tile_of(SPARKS + age / 4 % EFFECT_PICTURES), SPARK_PALETTE,
                           armor_columns[armor] + (right ? 14 : 1) + (leaps ? (right ? step : -step) / 2 : 0),
                           BRIDGE_FOOT + step * (ARMOR_TOP + 6 - BRIDGE_FOOT) / STEPS);
            }
        }
    }
    for (unsigned n = 0; n < COUNT(armor_columns) * PUFFS && time_off > 0; n++) {
        static const s8 across[PUFFS] = { -14, 26, -4, 18, 7 };
        int age = (int)time_off - (int)(n % PUFFS) * 7, side = across[n % PUFFS] - 7;

        if (age >= 0 && age < STEAM_FRAMES) {
            put_effect(n, tile_of(STEAM + (unsigned)age * EFFECT_PICTURES / STEAM_FRAMES), STEAM_PALETTE,
                       armor_columns[n / PUFFS] + 7 + side + side * age / 40, ARMOR_TOP + 8 - age / 2);
        }
    }
}

static void colour_tube(void)
{
    static const u8 glass[FLUID_FLASH][3] = {
        { 0, 0, 0 }, { 16, 8, 16 }, { 216, 232, 232 }, { 48, 56, 64 }, { 144, 104, 48 }, { 224, 176, 96 }
    };
    u16 *colours = &picture.colours[128 + 16 * tube_here()->palette];
    Fluid fluid = what_is_drawn();

    for (unsigned n = 1; n < COUNT(glass); n++) {
        colours[n] = (u16)(glass[n][0] >> 3 | glass[n][1] >> 3 << 5 | glass[n][2] >> 3 << 10);
    }
    colours[FLUID_PALE] = object_colour_sets[fluid.set][fluid.light];
    colours[FLUID_DEEP] = object_colour_sets[fluid.set][fluid.dark];
    colours[FLUID_FLASH] = towards(colours[FLUID_PALE], 0x7FFF, event_flag(OVERLOAD) ? 44 : 24);
    if (event_flag(GENTLE) || event_flag(DARK)) {       /* the glow is gold but for these */
        picture.colours[128 + 16 * PALETTE + 1] = colours[FLUID_DEEP];
        picture.colours[128 + 16 * PALETTE + 2] = colours[FLUID_PALE];
    }
}

/* The glow goes with the fluid, as fast as that. */
static void put_glow_in_tube(void)
{
    const Tube *tube = tube_here();
    const int DOTS = tube_dots();
    int count = ((event_flag(OVERLOAD) ? 9 : 3) * tube->squares + (int)TUBE_SQUARES - 1) / (int)TUBE_SQUARES;

    for (int n = 0; n < count; n++) {
        int x = (tube_moved + n * DOTS / count) % DOTS;

        if (x >= tube_first && x < tube_last) {
            put_effect((unsigned)n, GLOW_TILES + (field_frame_count / 4 + (unsigned)n) % EFFECT_PICTURES * 2, PALETTE,
                       tube->begins.x + x, tube->begins.y + tube_drop(x) + 3);
        }
    }
}

void infusion_frame(void)
{
    static unsigned time;
    bool cold, warm, memory, dark, running;
    unsigned t;

    if (is_through_tube()) {
        flask_out = false;
        fluid_runs(event_flag(LEFT_TUBE));
        draw_rig();
    } else if (map_number == LAB) {
        flask_out = false;
        draw_rig();
    } else if (in_the_hall() || map_number == BAY) {
        change_flask();
        draw_rig();
    } else {
        flask_out = false;
    }
    if (map_number == BAY) {
        bay_frame();
    }
    if (!in_the_hall() && !is_through_tube()) {
        time = 0;
        tube_first = tube_last = tube_moved = 0;
        return;
    }
    for (unsigned n = 1; n < COUNT(rig_colours); n++) {
        const u8 *rgb = rig_colours[n];

        picture.colours[128 + 16 * PALETTE + n] = (u16)(rgb[0] >> 3 | rgb[1] >> 3 << 5 | rgb[2] >> 3 << 10);
    }
    if (is_through_tube()) {
        colour_tube();
    }
    warm = event_flag(LEFT_TUBE);
    cold = event_flag(RIGHT_TUBE);
    dark = event_flag(DARK) && map_number != STUDY;     /* there it is only what runs in the tube */
    memory = event_flag(MEMORY);
    running = warm || cold;
    if (map_number == LAB) {
        colour_engine(running ? time + 1 : 0);
    }
    if (!running) {
        time = 0;
        if (!memory && !dark) {
            return;
        }
    }
    t = time++;
    /* Keep dialogue white. Dim the machinery first, the chair with it, then light it with each pulse. */
    for (unsigned i = 16; i < 256; i++) {
        unsigned c = picture.colours[i];
        unsigned r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;

        if (i == 128) {
            i = 128 + 16 * PALETTE + GLOWS;     /* past the people and the glow */
            continue;
        }
        if (memory) {
            unsigned grey = (r + 2 * g + b) / 4;

            picture.colours[i] = (u16)(grey | grey << 5 | grey << 10);
        } else {
            unsigned light = dark ? 26 : t < 32 ? 64 - t : 32 + (t % 24) / 2;

            picture.colours[i] = (u16)(r * light / 64 | g * light / 64 << 5 | b * light / 64 << 10);
        }
    }
    if (!running) {
        return;
    }
    draw_glow();
    if (is_through_tube()) {
        put_glow_in_tube();
        return;
    }
    /* overloaded, they come thicker */
    for (int n = 0, count = event_flag(OVERLOAD) ? 15 : 9; n < count; n++) {
        int age = (int)t - n * 5, age_on_wire;
        Spot spot;

        if (age < 0) {
            break;
        }
        age_on_wire = age % WIRE_STEPS;
        spot = spark_spot(event_flag(BACKWARD) ? WIRE_STEPS - 1 - age_on_wire : age_on_wire,
                          warm && cold ? n % 2 != 0 : cold);
        put_effect((unsigned)n, GLOW_TILES + (unsigned)age / 4 % EFFECT_PICTURES * 2, PALETTE, spot.x, spot.y);
    }
}
