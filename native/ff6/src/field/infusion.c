/* The old infusion rig in the research hall (tools/convert/kefka_infusion.py): the chair, parked on the upper walkway
   or standing in the aisle with its cables run to the two tubes, the dummy for target practice, and the current that
   runs down a cable to the chair. The chair and the dummy are sprites under everybody else's, so whoever sits in the
   chair is in front of it. The original's own scene in this hall has none of it.
   While the hall is taken down the chair stands away in the east, and he takes it in tow; its cables lie about, and
   what was drawn from Celes stands among other glasses. */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { LAB = 435, RESEARCH = 439, DISMANTLED = 442 };      /* the hall, and as it is taken down */
/* event flags, as in kefka_infusion.py */
enum { LEFT_TUBE = 0x70, RIGHT_TUBE, TEST_FLAME, OVERLOAD, MEMORY, CHAIR_OUT, CHAIR_GONE, DUMMY, DUMMY_BURNT };
enum { GENTLE = 0x60, DARK, BACKWARD, IN_TOW, LEFT_CABLE, RIGHT_CABLE, GLASS };
enum { PALETTE = 7, SPARK_TILES = 480, RIG_TILES = 512, UNDER_ALL = 112 };

/* ---- the art ---- */

/* The left half of the chair; the right one is its mirror image. A letter is a colour of rig_colours, from a = 4. */
enum { CHAIR_LINES = 40, DUMMY_LINES = 24, HALF_CHAIR = 16 };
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
static const char dummy_art[DUMMY_LINES][HALF_CHAIR + 1] = {
    ".....aaaaaa.....", "....akkkkkka....", "....akjjkkga....", "....akakakga....", "....akkkkkga....",
    "....aakaakga....", ".....agkkga.....", "......aiia......", ".aaaaakkkkaaaaa.", "akkgakkkkkkakkga",
    "ajkgakjllkgakkga", "akggakllllgakgga", ".aaakkljjlggaaa.", "....aklljlga....", "....akkllkga....",
    "....aiiiiiia....", "....akkkkkga....", ".....akkkga.....", "......agha......", "......agha......",
    "......agha......", "....aaaghaaa....", "...aghhhhhgfa...", "....aaaaaaaa...."
};
/* sparks 1 to 3, then a to l: outline, three irons, steel, three leathers, two brasses, canvas, red paint */
static const u8 rig_colours[16][3] = {
    { 0, 0, 0 }, { 248, 48, 0 }, { 248, 200, 56 }, { 248, 248, 248 },
    { 16, 8, 16 }, { 48, 40, 48 }, { 88, 80, 88 }, { 136, 120, 128 }, { 200, 184, 176 },
    { 64, 24, 24 }, { 104, 48, 32 }, { 152, 80, 56 }, { 144, 104, 48 }, { 224, 176, 96 },
    { 192, 160, 112 }, { 168, 32, 32 }
};
enum { OUTLINE = 4, BRASS = 12, BRASS_LIGHT = 13, DARK_IRON = 5 };

/* Squares of 16 by 16 dots, eight in a row: six of the chair, two of the dummy; two of the burnt one, four of a cable, and an empty glass
   and a full one. */
enum { CHAIR = 0, DUMMY_WHOLE = 6, DUMMY_ASHES = 8, CABLE = 10, GLASS_EMPTY = 14, GLASS_FULL = 15, SQUARES = 16, CABLE_SQUARES = 4, SQUARE = 16 };
enum { CABLE_DOTS = CABLE_SQUARES * SQUARE };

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

/* How far a cable hangs below its square's top, so many dots from the tube: it sags, and ends a little lower. */
static int cable_drop(int from_tube)
{
    return 2 + from_tube * 5 / CABLE_DOTS + from_tube * (CABLE_DOTS - from_tube) / 200;
}

/* A glass with brass at both ends, and what is in it. */
static void draw_glass(Tile *art, unsigned square, bool full)
{
    enum { IRON = 7, IRON_LIGHT = 8, SHINE = 3, LEFT_SIDE = 4, RIGHT_SIDE = 11, TOP = 1, FOOT = 15 };

    for (int y = TOP; y <= FOOT; y++) {
        bool cap = y <= TOP + 2 || y >= FOOT - 2;

        for (int x = LEFT_SIDE; x <= RIGHT_SIDE; x++) {
            bool edge = x == LEFT_SIDE || x == RIGHT_SIDE || y == TOP || y == FOOT;
            int inside = !full ? DARK_IRON : (x + y) % 5 == 0 ? SHINE : (x * 3 + y) % 4 == 0 ? IRON_LIGHT : IRON;

            dot(art, square, x, y, edge ? OUTLINE : cap ? y % 2 ? BRASS : BRASS_LIGHT : x == LEFT_SIDE + 1 ? IRON_LIGHT
                : inside);
        }
    }
}

static void draw_rig(void)
{
    Tile art[2 * 2 * 16];

    memset(art, 0, sizeof art);
    for (int y = 0; y < CHAIR_LINES; y++) {
        for (int x = 0; x < HALF_CHAIR; x++) {
            int colour = letter_colour(chair_art[y][x]);

            dot(art, CHAIR + y / SQUARE * 2u, x, y % SQUARE, colour);
            dot(art, CHAIR + y / SQUARE * 2u + 1, SQUARE - 1 - x, y % SQUARE, colour);
        }
    }
    for (int y = 0; y < DUMMY_LINES; y++) {
        for (int x = 0; x < SQUARE; x++) {
            int colour = letter_colour(dummy_art[y][x]);
            bool gone = y < 10 + (x * 7 % 5) || x < 4 || x > 11;

            dot(art, DUMMY_WHOLE + y / SQUARE, x, y % SQUARE, colour);
            if (!gone || y > 20) {
                dot(art, DUMMY_ASHES + y / SQUARE, x, y % SQUARE, colour > DARK_IRON ? DARK_IRON : colour);
            }
        }
    }
    for (int x = 0; x < CABLE_DOTS; x++) {
        int y = cable_drop(x);
        bool ring = x % 6 == 0;

        dot(art, CABLE + x / SQUARE, x % SQUARE, y - 1, OUTLINE);
        dot(art, CABLE + x / SQUARE, x % SQUARE, y, ring ? OUTLINE : BRASS_LIGHT);
        dot(art, CABLE + x / SQUARE, x % SQUARE, y + 1, ring ? OUTLINE : BRASS);
        dot(art, CABLE + x / SQUARE, x % SQUARE, y + 2, OUTLINE);
    }
    draw_glass(art, GLASS_EMPTY, false);
    draw_glass(art, GLASS_FULL, true);
    tiles_write(&field_sprite_tiles, RIG_TILES, art, COUNT(art));
}

/* ---- where it stands, in dots of the map ---- */

typedef struct Spot { int x, y; } Spot;
static const Spot parked = { 6 * 16 + 8, 12 * 16 - 20 }, in_the_aisle = { 9 * 16 + 8, 15 * 16 - 21 };
static const Spot put_away = { 19 * 16 + 8, 12 * 16 - 20 };
static const Spot dummy_spot = { 13 * 16, 12 * 16 - 8 };
static const Spot left_coil = { 4 * 16, 12 * 16 - 8 }, right_coil = { 8 * 16, 18 * 16 - 8 };
static const Spot glasses = { 15 * 16, 18 * 16 - 4 };   /* three in a row; the last is hers */
static Spot towed;                      /* the chair behind him */
enum { TUBE_LEFT = 94, TUBE_RIGHT = 242, CABLE_TOP = 15 * 16 - 4 };

static bool in_the_hall(void)
{
    return map_number == LAB || map_number == RESEARCH || map_number == DISMANTLED;
}

static void put_square(unsigned *place, unsigned square, int x, int y, bool mirrored)
{
    x += MIDDLE_LEFT - map_scroll_x(LAYER_1) + field_slide;
    y += field_slide_down - map_scroll_y(LAYER_1) - 1 - shake_objects;
    if (*place < SPRITES && field_view_shows(x, y, SQUARE, SQUARE)) {
        field_sprites[(*place)++] = (Sprite){
            .x = (s16)x, .y = (s16)y, .tile = (u16)(RIG_TILES + square / 8 * 32 + square % 8 * 2),
            .palette = PALETTE, .priority = 2, .hflip = mirrored, .shown = true
        };
    }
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

/* What he has to find in the hall that is taken down, where it lies until he has it. */
static void put_the_rest(unsigned *place)
{
    if (!event_flag(LEFT_CABLE)) {
        put_square(place, CABLE + 1, left_coil.x, left_coil.y, false);
    }
    if (!event_flag(RIGHT_CABLE)) {
        put_square(place, CABLE + 1, right_coil.x, right_coil.y, true);
    }
    for (int n = 0; n < 3; n++) {
        if (n < 2 || !event_flag(GLASS)) {
            put_square(place, n < 2 ? GLASS_EMPTY : GLASS_FULL, glasses.x + n * SQUARE, glasses.y, false);
        }
    }
}

/* With the frame's other sprites, behind them all. */
void infusion_place_rig(void)
{
    unsigned place = UNDER_ALL;

    if (!in_the_hall()) {
        return;
    }
    if (!event_flag(CHAIR_GONE)) {
        bool taken_down = map_number == DISMANTLED;
        Spot at;

        tow_chair();
        at = chair_spot();

        for (unsigned n = 0; n < 6; n++) {
            put_square(&place, CHAIR + n, at.x + (int)(n % 2) * SQUARE, at.y + (int)(n / 2) * SQUARE, false);
        }
        for (int n = 0; n < CABLE_SQUARES && event_flag(CHAIR_OUT); n++) {
            if (!taken_down || event_flag(LEFT_CABLE)) {
                put_square(&place, CABLE + (unsigned)n, TUBE_LEFT + n * SQUARE, CABLE_TOP, false);
            }
            if (!taken_down || event_flag(RIGHT_CABLE)) {
                put_square(&place, CABLE + (unsigned)n, TUBE_RIGHT - (n + 1) * SQUARE, CABLE_TOP, true);
            }
        }
        if (taken_down) {
            put_the_rest(&place);
        }
    }
    if (event_flag(DUMMY) || event_flag(DUMMY_BURNT)) {
        unsigned first = event_flag(DUMMY_BURNT) ? DUMMY_ASHES : DUMMY_WHOLE;

        put_square(&place, first, dummy_spot.x, dummy_spot.y, false);
        put_square(&place, first + 1, dummy_spot.x, dummy_spot.y + SQUARE, false);
    }
}

/* ---- the colours and the current ---- */

static void draw_sparks(void)
{
    /* Four pictures of a spark, growing, in the last two rows of the tiles that all maps share, which are empty. */
    Tile art[32];

    memset(art, 0, sizeof art);
    for (int stage = 0; stage < 4; stage++) {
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
    tiles_write(&field_sprite_tiles, SPARK_TILES, art, COUNT(art));
}

/* Where a spark is so many of 48 steps after it set out: down the cable, then up into whoever sits in the chair; or
   from his hand over to the dummy. */
static Spot spark_spot(int step, bool cold, bool at_target)
{
    enum { DOWN_THE_CABLE = 40, ALL = 48 };
    int along, x, y;

    if (at_target) {
        int gone = step < 24 ? step : 24;

        return (Spot){ 168 + gone * 2, 238 - gone * 36 / 24 - (step > 24 ? (step - 24) / 2 : 0) };
    }
    along = (step < DOWN_THE_CABLE ? step : DOWN_THE_CABLE) * (CABLE_DOTS - 1) / DOWN_THE_CABLE;
    x = cold ? TUBE_RIGHT - along : TUBE_LEFT + along;
    y = CABLE_TOP + cable_drop(along);
    if (step >= DOWN_THE_CABLE) {
        int up = step - DOWN_THE_CABLE;

        x += (168 - x) * up / (ALL - DOWN_THE_CABLE);
        y -= up * 2;
    }
    return (Spot){ x, y };
}

/* Fire's are red, ice's blue. From both tubes comes lightning, or what heals and helps, or what he makes of Runic. */
static void colour_sparks(bool warm, bool cold)
{
    static const u16 blue[2] = { 0x7e48, 0x7f92 }, violet[2] = { 0x7d50, 0x4bff }, green[2] = { 0x1ae4, 0x53f2 };
    static const u16 purple[2] = { 0x6010, 0x7e9c };
    const u16 *pair = event_flag(BACKWARD) ? purple : event_flag(GENTLE) ? green : warm ? violet : blue;

    if (cold) {
        picture.colours[128 + 16 * PALETTE + 1] = pair[0];
        picture.colours[128 + 16 * PALETTE + 2] = pair[1];
    }
}

void infusion_frame(void)
{
    static unsigned time;
    bool cold, warm, at_target, memory, dark, running;
    unsigned t;

    if (!in_the_hall()) {
        time = 0;
        return;
    }
    draw_rig();
    for (unsigned n = 1; n < COUNT(rig_colours); n++) {
        const u8 *rgb = rig_colours[n];

        picture.colours[128 + 16 * PALETTE + n] = (u16)(rgb[0] >> 3 | rgb[1] >> 3 << 5 | rgb[2] >> 3 << 10);
    }
    warm = event_flag(LEFT_TUBE);
    cold = event_flag(RIGHT_TUBE);
    dark = event_flag(DARK);
    at_target = event_flag(TEST_FLAME);
    memory = event_flag(MEMORY);
    running = warm || cold || at_target;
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
            i = 128 + 16 * PALETTE + 3;         /* past the people and the sparks */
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
    draw_sparks();
    colour_sparks(warm, cold);
    for (int n = 0, count = event_flag(OVERLOAD) ? 15 : 9; n < count; n++) {
        int age = (int)t - n * 5;
        Spot spot;

        if (age < 0) {
            break;
        }
        spot = spark_spot(event_flag(BACKWARD) ? 47 - age % 48 : age % 48, warm && cold ? n % 2 != 0 : cold, at_target);
        /* overloaded, every other one leaps off the cable */
        if (event_flag(OVERLOAD) && n % 2 != 0) {
            spot.y -= age % 48 * (48 - age % 48) / 20;
        }
        picture.sprites[n] = (Sprite){
            .x = (s16)(spot.x - 7 - map_scroll_x(LAYER_1) + MIDDLE_LEFT + field_slide),
            .y = (s16)(spot.y - 7 - map_scroll_y(LAYER_1) - 1 + field_slide_down),
            .tile = (u16)(SPARK_TILES + 2 * (age / 4 % 4)), .palette = PALETTE, .priority = 3, .shown = true
        };
    }
}
