/* touch_art.c: the pictures of the touch controls (touch_art.h). */
#include <math.h>
#include <string.h>

#include "data/btlgfx_party_tables.h"
#include "data/btlgfx_windows_tables.h"
#include "data/field_objects_tables.h"
#include "data/menu_core_tables.h"
#include "data/world_flight_tables.h"
#include "data/world_ground_tables.h"
#include "data/world_rides_tables.h"
#include "input/touch_art.h"

enum { TILE = 8, PIECE = 16, SHEET_ROW = 16 };
enum { LAST_COLOURS = 12 };             /* those of a sprite's palette that the menus and battles share */

/* ---- the game's tiles ---- */

/* Two tiles by two of a sheet. */
static void put_piece(ArtScreen *screen, int x, int y, const Tile *sheet, unsigned first, const u16 *colours,
                      bool mirrored)
{
    for (int row = 0; row < PIECE; row++) {
        for (int column = 0; column < PIECE; column++) {
            const Tile *tile = &sheet[first + (unsigned)(column / TILE + row / TILE * SHEET_ROW)];
            u8 dot = tile->dots[row % TILE][column % TILE];

            if (dot != 0) {
                art_dot(screen, x + (mirrored ? PIECE - 1 - column : column), y + row, colours[dot]);
            }
        }
    }
}

/* The colours that the hand, the shield and the other signs of menus and battles have. */
static const u16 *sign_colours(void)
{
    return menu_second_sprite_colours;
}

/* The hand points to the right, or turned down or up. Its shadow lies on the ground under it; a turned one has none, as
   that would stand beside it. */
typedef enum Turned { AS_IT_IS, POINTS_DOWN, POINTS_UP } Turned;

static void put_hand(ArtScreen *screen, int x, int y, Turned turned)
{
    enum { HAND = 0, SHADOW_ROW = 12, SHADOW_COLUMN = 9 };

    if (turned == AS_IT_IS) {
        put_piece(screen, x, y, menu_sprite_tiles, HAND, sign_colours(), false);
        return;
    }
    for (int row = 0; row <= SHADOW_ROW; row++) {
        for (int column = 0; column < PIECE; column++) {
            u8 dot = menu_sprite_tiles[HAND + column / TILE + row / TILE * SHEET_ROW].dots[row % TILE][column % TILE];

            if (dot != 0 && (row < SHADOW_ROW || column < SHADOW_COLUMN)) {
                art_dot(screen, x + (turned == POINTS_DOWN ? SHADOW_ROW + 1 - row : row + 2),
                        y + (turned == POINTS_DOWN ? column : PIECE - 1 - column), sign_colours()[dot]);
            }
        }
    }
}

/* The signs beside a battle's figures that move: four pictures, each two rows of the sheet. */
static void put_moving_sign(ArtScreen *screen, int x, int y, unsigned column, u8 beat)
{
    put_piece(screen, x, y, shared_battle_tiles, SHARED_TILES_MOVING + beat % 4u * SHARED_TILES_MOVING_EACH + column,
              sign_colours(), false);
}
enum { MOVING_BUBBLE = 8, MOVING_ARROW = 14 };

/* ---- people ---- */

enum { POSE_WIDE = 16, POSE_HIGH = 24 };

static void put_pose(ArtScreen *screen, int x, int y, unsigned pictures, u8 colours, unsigned number)
{
    const Pose *pose = &poses[number % OBJECT_POSES];
    unsigned first = object_picture_sets[pictures];

    for (int row = 0; row < 3; row++) {
        bool mirrored = row < 2 ? pose->upper_mirrored : pose->lower_mirrored;

        for (int column = 0; column < 2; column++) {
            unsigned tile = first + pose->tiles[row][column];

            if (tile < OBJECT_TILES) {
                art_tile(screen, x + (mirrored ? 1 - column : column) * TILE, y + row * TILE, &object_tiles[tile],
                         object_colour_sets[colours % 8], mirrored);
            }
        }
    }
}

static void put_figure(ArtScreen *screen, int x, int y, const TouchFigure *figure, unsigned pose)
{
    if (figure->there && figure->pictures < PICTURE_SETS) {
        put_pose(screen, x, y, figure->pictures, figure->colours, pose);
    }
}

/* As in object_picture_sets' walk_pictures and standing_pictures: up, right, down, left. */
enum { TO_THE_RIGHT = 1, TO_THE_FRONT = 2, TO_THE_LEFT = 3, STEPS = 4 };

/* On the run to the right, with the lines behind him. */
static void put_runner(ArtScreen *screen, int x, int y, const TouchLook *look)
{
    enum { LINES = 3, LINE_LONG = 7, APART = 6, FIRST = 6, BEHIND = 10 };
    static const u8 starts[LINES] = { 2, 0, 3 };

    put_figure(screen, x, y, &look->figure, walk_pictures[TO_THE_RIGHT][(look->beat + STEPS - 1) % STEPS]);
    for (int line = 0; line < LINES; line++) {
        int from = x - BEHIND + (starts[line] + (look->held ? look->beat : 0)) % STEPS;

        for (int i = 0; i < LINE_LONG; i++) {
            art_dot(screen, from + i, y + FIRST + line * APART, sign_colours()[LAST_COLOURS + (i < 2 ? 2 : 1)]);
            art_dot(screen, from + i, y + FIRST + line * APART + 1, sign_colours()[LAST_COLOURS]);
        }
    }
}

/* The light of a save point, a star that grows, as the maps' objects show it. */
static void put_save_light(ArtScreen *screen, int x, int y, u8 beat)
{
    enum { LIGHT = 111, COLOURS = 6, FIRST_POSE = 50, ABOVE = 8 };

    put_pose(screen, x, y - ABOVE, LIGHT, COLOURS, FIRST_POSE + (unsigned)beat);
}

/* The menus' own portrait; who has none is there himself. */
static void put_leader(ArtScreen *screen, int x, int y, int side, const TouchFigure *leader)
{
    enum { PORTRAIT = PORTRAIT_SIDE * TILE, LOOKS_WITH_PORTRAIT = 22 };

    if (leader->there && leader->pictures < LOOKS_WITH_PORTRAIT) {
        art_portrait(screen, x + (side - PORTRAIT) / 2, y + (side - PORTRAIT) / 2, portrait_of_looks[leader->pictures]);
    } else {
        put_figure(screen, x + (side - POSE_WIDE) / 2, y + (side - POSE_HIGH) / 2, leader,
                   standing_pictures[TO_THE_FRONT]);
    }
}

/* ---- the world ---- */

enum { AIRSHIP_LEVEL = 0, AIRSHIP_LEANS = 3, AIRSHIP_RISES = 7, AIRSHIP_SINKS = 13 };   /* world_picture_shapes */
enum { AIRSHIP_WIDE = 24, AIRSHIP_HIGH = 32 };

/* By its upper left corner. Its tiles are those the world map loads: what all ways to travel use, then its own. */
static void put_airship(ArtScreen *screen, int x, int y, unsigned shape, u8 world)
{
    enum { OWN_FIRST = 64, SPRITE_SET = 16 };
    const Tile *own = world == 0 ? world_party_sprites_1 : world_party_sprites_2;
    const WorldPictureShape *picture = &world_picture_shapes[shape];

    for (unsigned n = picture->count; n-- > 0;) {
        const WorldPicturePart *part = &world_picture_parts[picture->first + n];
        const u16 *colours = &world_color_sets[WORLD_COLOURS_SPRITES_1 + world][part->palette * SPRITE_SET];

        if (part->tile >= OWN_FIRST && part->tile < OWN_FIRST + WORLD_PARTY_SPRITE_TILES) {
            art_tile(screen, x + AIRSHIP_WIDE / 2 + part->x, y + AIRSHIP_HIGH / 2 + part->y,
                     &own[part->tile - OWN_FIRST], colours, part->hflip);
        }
    }
}

static void put_chocobo(ArtScreen *screen, int x, int y, u8 beat)
{
    enum { COMMON_FIRST = 288 };        /* where the sprites' tiles have the common ones (SPRITE_TILES_COMMON) */
    const VehicleQuarters *bird = &chocobo_right_pictures[(beat + 1) % STEPS];
    const VehiclePiece *pieces[] = { &bird->upper_left, &bird->upper_right, &bird->lower_left, &bird->lower_right };

    for (int i = 0; i < 4; i++) {
        put_piece(screen, x + i % 2 * PIECE, y + i / 2 * PIECE, &object_tiles[COMMON_OBJECT_TILES_START],
                  pieces[i]->tile - COMMON_FIRST, object_colour_sets[pieces[i]->palette], pieces[i]->hflip);
    }
}

/* A dot of the world's small map, which is 64 dots square and lies in the tiles as eight large sprites to a row. */
static u8 map_dot(const Tile *tiles, int x, int y)
{
    int sprite = y / PIECE * 4 + x / PIECE;
    int first = sprite % 8 * 2 + sprite / 8 * 2 * SHEET_ROW;

    return tiles[first + x % PIECE / TILE + y % PIECE / TILE * SHEET_ROW].dots[y % TILE][x % TILE];
}

/* The small map at half its size: the window's ground is the sea. */
static void put_map(ArtScreen *screen, int x, int y, u8 world)
{
    enum { SIDE = 32, COLOURS = 5 * 16, SEA = 1, TOWN = 5 };
    const Tile *tiles = world_sprites_of[world].tiles;

    for (int row = 0; row < SIDE; row++) {
        for (int column = 0; column < SIDE; column++) {
            u8 land = 0, dots = 0;

            for (int i = 0; i < 4; i++) {
                u8 dot = map_dot(tiles, 2 * column + i % 2, 2 * row + i / 2);

                dots += dot > SEA;
                land = dot > land ? dot : land;
            }
            if (dots >= 2 || land == TOWN) {
                art_dot(screen, x + column, y + row, world_color_sets[WORLD_COLOURS_SPRITES_1 + world][COLOURS + land]);
            }
        }
    }
}

/* ---- a battle ---- */

/* The shield that wards a blow off. */
static void put_shield(ArtScreen *screen, int x, int y)
{
    enum { SHIELD = 170 };

    put_piece(screen, x, y, shared_battle_tiles, SHIELD, sign_colours(), false);
}

static void put_blades(ArtScreen *screen, int x, int y)
{
    enum { BLADES = 128 };

    put_piece(screen, x, y, shared_battle_tiles, BLADES, sign_colours(), false);
}

/* The arc of a sword, two pieces wide. */
static void put_slash(ArtScreen *screen, int x, int y)
{
    enum { SLASH = 166 };

    put_piece(screen, x, y, shared_battle_tiles, SLASH, sign_colours(), false);
    put_piece(screen, x + PIECE, y, shared_battle_tiles, SLASH + 2, sign_colours(), false);
}

/* The seven of the reels, two pieces wide. */
static void put_seven(ArtScreen *screen, int x, int y)
{
    put_piece(screen, x, y, window_sign_tiles, 0, letter_colours, false);
    put_piece(screen, x + PIECE, y, window_sign_tiles, 2, letter_colours, false);
}

/* ---- arrows ---- */

typedef enum ArtWay { WAY_UP, WAY_DOWN, WAY_LEFT, WAY_RIGHT } ArtWay;

/* So wide at its back and half as high, by its upper left dot, with a dark edge. */
enum { ARROW_WIDE = 12, ARROW_HIGH = 6 };

static bool in_arrow(int across, int down)
{
    int beside = across < ARROW_WIDE / 2 ? ARROW_WIDE / 2 - 1 - across : across - ARROW_WIDE / 2;

    return across >= 0 && across < ARROW_WIDE && down >= 0 && down < ARROW_HIGH && beside <= down;
}

static void put_arrow(ArtScreen *screen, int x, int y, ArtWay way, bool lit)
{
    for (int down = -1; down <= ARROW_HIGH; down++) {
        for (int across = -1; across <= ARROW_WIDE; across++) {
            bool in = in_arrow(across, down);
            bool edge = !in && (in_arrow(across - 1, down) || in_arrow(across + 1, down) || in_arrow(across, down - 1)
                                || in_arrow(across, down + 1));
            int along = way == WAY_UP || way == WAY_LEFT ? down : ARROW_HIGH - 1 - down;
            bool upright = way == WAY_UP || way == WAY_DOWN;

            if (in || edge) {
                art_dot(screen, x + (upright ? across : along), y + (upright ? along : across),
                        sign_colours()[LAST_COLOURS + (edge ? 0 : lit ? 1 : 3)]);
            }
        }
    }
}

/* ---- windows ---- */

static void lighten(ArtScreen *screen, int wide, int high)
{
    for (int y = TOUCH_ART_Y; y < TOUCH_ART_Y + high; y++) {
        for (int x = TOUCH_ART_X; x < TOUCH_ART_X + wide; x++) {
            u32 *dot = &screen->dots[y][x], made = *dot & 0xFF000000;

            for (int part = 0; part < 24 && *dot != 0; part += 8) {
                u32 light = *dot >> part & 0xFF;

                made |= (light + (0xFF - light) / 4) << part;
            }
            *dot = made;
        }
    }
}

/* The first design's border is round, and its corners have three dots of the ground outside it. In a menu they go on in
   the ground beside the window; a button stands alone, so there they are see-through. The other designs are square. */
static void draw_window(ArtScreen *screen, int x, int wide, int high, const TouchLook *look)
{
    enum { ROUND_DESIGN = 0 };
    static const struct { u8 x, y; } outside[] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
    const MenuBox box = { 0, TOUCH_ART_Y / TILE, (u8)(wide / TILE - 2), (u8)(high / TILE - 2) };
    static ArtScreen drawn;             /* windows are drawn by whole tiles, and this one may stand between two */
    int right = wide - 1, bottom = TOUCH_ART_Y + high - 1;

    art_clear(&drawn);
    art_window(&drawn, &box, 0);
    for (size_t i = 0; i < COUNT(outside) && look->design == ROUND_DESIGN; i++) {
        int across = outside[i].x, down = outside[i].y;

        drawn.dots[TOUCH_ART_Y + down][across] = drawn.dots[TOUCH_ART_Y + down][right - across] = 0;
        drawn.dots[bottom - down][across] = drawn.dots[bottom - down][right - across] = 0;
    }
    for (int y = TOUCH_ART_Y; y <= bottom; y++) {
        memcpy(&screen->dots[y][x], &drawn.dots[y][0], (size_t)wide * sizeof(u32));
    }
}

/* A word with an edge of its own, so that it can be read where it lies over the window's frame. */
static void draw_caption(ArtScreen *screen, int x, int y, const char *word)
{
    enum { MARKS = 8, HIGH = 9 };       /* the marks of the kana stand above the line */
    static ArtScreen letters;

    art_clear(&letters);
    art_text(&letters, x, y, word, LETTERS_WHITE);
    for (int down = y - MARKS; down < y + HIGH; down++) {
        for (int across = x - 1; across < SCREEN_WIDTH - 1; across++) {
            bool beside = false;

            for (int i = 0; i < 9; i++) {
                beside |= letters.dots[down + i / 3 - 1][across + i % 3 - 1] != 0;
            }
            if (letters.dots[down][across] != 0) {
                screen->dots[down][across] = letters.dots[down][across];
            } else if (beside) {
                art_dot(screen, across, down, sign_colours()[LAST_COLOURS]);
            }
        }
    }
}

/* ---- what is on each ---- */

/* Whom or what the party stands before; else the hand alone. */
static void draw_hand(ArtScreen *screen, int x, int y, const TouchLook *look)
{
    if (look->figure.there) {
        put_figure(screen, x + 8, y + 15, &look->figure, look->figure.pose);
        put_moving_sign(screen, x + 24, y + 7, MOVING_BUBBLE, look->beat);
    } else if (look->opens) {
        put_hand(screen, x + 16, y + 6, POINTS_DOWN);
        touch_sign(screen, x + 16, y + 23, SIGN_CHEST);
    } else {
        put_hand(screen, x + 16, y + 16, AS_IT_IS);
    }
}

static void draw_all_hands(ArtScreen *screen, int x, int y)
{
    for (int i = 0; i < 3; i++) {
        put_hand(screen, x + 7 + i % 2 * 9, y + 3 + i * 8, AS_IT_IS);
    }
}

/* What stands in a window of `wide` by `high` dots, by its upper left corner. */
static void draw_inside(ArtScreen *screen, TouchSpot spot, int x, int y, int wide, int high, const TouchLook *look)
{
    const int sign_x = x + (wide - PIECE) / 2, sign_y = y + (high - PIECE) / 2;
    const int figure_x = x + (wide - POSE_WIDE) / 2, figure_y = y + (high - POSE_HIGH) / 2 - 2;
    const int ship_x = x + (wide - AIRSHIP_WIDE) / 2, ship_y = y + (high - AIRSHIP_HIGH) / 2 - 1;
    const int beat = look->beat % 2, arrow_y = y + (high - ARROW_WIDE) / 2;

    switch (spot) {
    case SPOT_HAND:
        draw_hand(screen, x, y, look);
        break;
    case SPOT_MENU:
        put_leader(screen, x, y, wide, &look->figure);
        break;
    case SPOT_SAVE:
        put_save_light(screen, sign_x, sign_y - 2, look->beat);
        break;
    case SPOT_PARTY:
        put_figure(screen, figure_x, figure_y, &look->figure, standing_pictures[TO_THE_FRONT]);
        break;
    case SPOT_DASH:
    case SPOT_RUN:
        put_runner(screen, figure_x + 4, figure_y, look);
        break;
    case SPOT_MAP:
        put_map(screen, x + 4, y + 3, look->world);
        break;
    case SPOT_PAUSE:
        art_pause(screen, x + (wide - TILE) / 2, y + (high - TILE) / 2);
        break;
    case SPOT_NEXT:
        put_moving_sign(screen, sign_x, sign_y - 3, MOVING_ARROW, look->beat);    /* it is low in its piece */
        break;
    case SPOT_BACK:
        touch_sign(screen, sign_x, sign_y, SIGN_BACK);
        break;
    case SPOT_DONE:
        touch_sign(screen, sign_x, sign_y + 1, SIGN_DONE);
        break;
    case SPOT_ERASE:
        touch_sign(screen, sign_x, sign_y, SIGN_ERASE);
        break;
    case SPOT_TYPE:
        touch_sign(screen, sign_x, sign_y, SIGN_KEYBOARD);
        break;
    case SPOT_LESS:
        touch_sign(screen, sign_x, sign_y, SIGN_LESS);
        break;
    case SPOT_MORE:
        touch_sign(screen, sign_x, sign_y, SIGN_MORE);
        break;
    case SPOT_ALL:
        draw_all_hands(screen, x, y);
        break;
    case SPOT_ONE:
        put_hand(screen, sign_x, sign_y - 2, AS_IT_IS);
        break;
    case SPOT_ROW:
        put_figure(screen, figure_x, figure_y, &look->figure, standing_pictures[TO_THE_LEFT]);
        put_arrow(screen, x + 5, arrow_y - 2, WAY_LEFT, true);
        put_arrow(screen, x + wide - 5 - ARROW_HIGH, arrow_y - 2, WAY_RIGHT, true);
        break;
    case SPOT_DEFEND:
        put_shield(screen, sign_x, sign_y - 2);
        break;
    case SPOT_ESPER:
        art_ailment(screen, sign_x + 2, sign_y - 2, 1);     /* the crystal, as magicite is one */
        break;
    case SPOT_HANDS:
        put_blades(screen, sign_x, sign_y - 2);
        break;
    case SPOT_STRIKE:
        put_slash(screen, x + (wide - 2 * PIECE) / 2, sign_y - 2);
        break;
    case SPOT_STOP:
        if (look->reels) {
            put_seven(screen, x + (wide - 2 * PIECE) / 2, sign_y - 2);
        } else {
            put_hand(screen, sign_x, sign_y - 2, AS_IT_IS);
        }
        break;
    case SPOT_BOARD:
        put_airship(screen, ship_x, ship_y, AIRSHIP_RISES + beat, look->world);
        break;
    case SPOT_FLY:
        put_airship(screen, ship_x, ship_y, AIRSHIP_LEVEL + beat, look->world);
        break;
    case SPOT_SLIDE:
        put_airship(screen, ship_x, ship_y, AIRSHIP_LEANS + beat, look->world);
        put_arrow(screen, x + 5, arrow_y, WAY_LEFT, true);
        put_arrow(screen, x + wide - 5 - ARROW_HIGH, arrow_y, WAY_RIGHT, true);
        break;
    case SPOT_LAND:
        put_airship(screen, ship_x - 5, ship_y, AIRSHIP_SINKS + beat, look->world);
        put_arrow(screen, x + wide - 5 - ARROW_WIDE, y + (high - ARROW_HIGH) / 2, WAY_DOWN, true);
        break;
    case SPOT_DECK:
        put_figure(screen, figure_x, figure_y, &look->figure, standing_pictures[TO_THE_FRONT]);
        break;
    case SPOT_RIDE:
        put_chocobo(screen, x + (wide - 2 * PIECE) / 2, y + (high - 2 * PIECE) / 2 - 1, look->beat);
        break;
    case SPOT_GET_OFF:
        put_figure(screen, figure_x - 5, figure_y, &look->figure, standing_pictures[TO_THE_FRONT]);
        put_arrow(screen, x + wide - 5 - ARROW_WIDE, y + (high - ARROW_HIGH) / 2, WAY_DOWN, true);
        break;
    default:
        art_text(screen, x + (wide - (int)touch_word_letters(spot) * TILE) / 2, y + (high - TILE) / 2 + 1,
                 touch_spot_word(spot), LETTERS_WHITE);
        break;
    }
}

/* The prompts are on the picture itself, and have no window: the bubble over who speaks, and the hand that points at the
   chest. */
static bool draw_prompt(ArtScreen *screen, TouchSpot spot, const TouchLook *look)
{
    const int x = TOUCH_ART_X + (TOUCH_PROMPT - PIECE) / 2, y = TOUCH_ART_Y + (TOUCH_PROMPT - PIECE) / 2;

    if (spot == SPOT_TALK) {
        put_moving_sign(screen, x, y, MOVING_BUBBLE, look->beat);
    } else if (spot == SPOT_OPEN) {
        put_hand(screen, x, y + look->beat % 2, look->opens ? POINTS_DOWN : POINTS_UP);
    }
    return spot == SPOT_TALK || spot == SPOT_OPEN;
}

void touch_art_spot(ArtScreen *screen, TouchSpot spot, const TouchLook *look)
{
    enum { CAPTION_OVER = 5 };          /* so many of its rows lie over the window */
    const TouchShape shape = touch_spot_shape(spot);
    int x = TOUCH_ART_X + (touch_spot_wide(spot) - shape.wide) / 2;

    if (draw_prompt(screen, spot, look)) {
        return;
    }
    draw_window(screen, x, shape.wide, shape.high, look);
    if (look->held) {
        lighten(screen, touch_spot_wide(spot), shape.high);
    }
    draw_inside(screen, spot, x, TOUCH_ART_Y + look->held, shape.wide, shape.high, look);
    if (shape.captioned) {
        int letters = (int)touch_word_letters(spot) * TILE;

        draw_caption(screen, TOUCH_ART_X + (touch_spot_wide(spot) - letters) / 2, TOUCH_ART_Y + shape.high - CAPTION_OVER,
                     touch_spot_word(spot));
    }
}

/* ---- the stick ---- */

/* A round window. Its frame has the lines of the straight one's, light from the upper left. */
enum { RIM = 4 };

static void round_off(ArtScreen *screen, int side, const TouchLook *look)
{
    static const u8 lines[2][RIM] = { { 1, 3, 5, 6 }, { 5, 3, 1, 6 } };         /* of the design's colours, from 1 */
    float half = (float)side / 2;

    for (int y = 0; y < side; y++) {
        for (int x = 0; x < side; x++) {
            float across = (float)x + 0.5f - half, down = (float)y + 0.5f - half;
            float in = half - hypotf(across, down);

            if (in < 0) {
                screen->dots[TOUCH_ART_Y + y][TOUCH_ART_X + x] = 0;
            } else if (in < RIM) {
                art_dot(screen, TOUCH_ART_X + x, TOUCH_ART_Y + y,
                        look->colours[lines[across + down > 0][(int)in] - 1]);
            }
        }
    }
}

void touch_art_stick(ArtScreen *screen, const TouchLook *look)
{
    enum { FROM_EDGE = 8, MIDDLE = (TOUCH_STICK - ARROW_WIDE) / 2, FAR = TOUCH_STICK - FROM_EDGE - ARROW_HIGH };
    const MenuBox box = { TOUCH_ART_X / TILE - 1, TOUCH_ART_Y / TILE - 1, TOUCH_STICK / TILE, TOUCH_STICK / TILE };
    const int x = TOUCH_ART_X, y = TOUCH_ART_Y;

    art_window(screen, &box, 0);        /* its frame is outside, and is taken off again */
    for (int i = -TILE; i < TOUCH_STICK + TILE; i++) {
        for (int j = 0; j < TILE; j++) {
            screen->dots[y - 1 - j][x + i] = screen->dots[y + TOUCH_STICK + j][x + i] = 0;
            screen->dots[y + i][x - 1 - j] = screen->dots[y + i][x + TOUCH_STICK + j] = 0;
        }
    }
    round_off(screen, TOUCH_STICK, look);
    put_arrow(screen, x + MIDDLE, y + FROM_EDGE, WAY_UP, look->ways >> ACTION_UP & 1);
    put_arrow(screen, x + MIDDLE, y + FAR, WAY_DOWN, look->ways >> ACTION_DOWN & 1);
    put_arrow(screen, x + FROM_EDGE, y + MIDDLE, WAY_LEFT, look->ways >> ACTION_LEFT & 1);
    put_arrow(screen, x + FAR, y + MIDDLE, WAY_RIGHT, look->ways >> ACTION_RIGHT & 1);
}

/* So much of the way from a colour to white, or below 0 to black, in eighths. */
static u16 shaded(u16 colour, int eighths)
{
    u16 made = 0;

    for (int shift = 0; shift <= 10; shift += 5) {
        int part = colour >> shift & 31;

        part += (eighths > 0 ? 31 - part : part) * eighths / 8;
        made |= (u16)(part << shift);
    }
    return made;
}

/* A ball in the ground's colour, lit from the upper left. */
void touch_art_knob(ArtScreen *screen, const TouchLook *look)
{
    enum { GROUND = 6 };
    static const s8 shades[] = { 6, 4, 3, 2, 1, 0, -2 };
    const float half = (float)TOUCH_KNOB / 2;

    for (int y = 0; y < TOUCH_KNOB; y++) {
        for (int x = 0; x < TOUCH_KNOB; x++) {
            float from_light = hypotf((float)x + 0.5f - 0.36f * TOUCH_KNOB, (float)y + 0.5f - 0.33f * TOUCH_KNOB) / half;
            int band = (int)(from_light * 5);

            band = band < (int)COUNT(shades) ? band : (int)COUNT(shades) - 1;
            art_dot(screen, TOUCH_ART_X + x, TOUCH_ART_Y + y,
                    shaded(look->colours[GROUND], shades[band] + (look->held ? 1 : 0)));
        }
    }
    round_off(screen, TOUCH_KNOB, look);
}

/* ---- what moves ---- */

u8 touch_art_beat(TouchSpot spot, bool held, u32 clock)
{
    static const u8 star[] = { 1, 2, 3, 2 };    /* not its first pose, a single dot: the button would look empty */

    switch (spot) {
    case SPOT_SAVE:
        return star[clock / 6 % COUNT(star)];
    case SPOT_HAND:
    case SPOT_TALK:
    case SPOT_NEXT:
        return (u8)(clock / 8 % 4);
    case SPOT_OPEN:
        return (u8)(clock / 16 % 2);
    case SPOT_DASH:
    case SPOT_RUN:
    case SPOT_RIDE:
        return held ? (u8)(clock / 5 % STEPS) : 0;
    case SPOT_BOARD:
    case SPOT_FLY:
    case SPOT_SLIDE:
    case SPOT_LAND:
        return held ? (u8)(clock / 4 % 2) : 0;
    default:
        return 0;
    }
}
