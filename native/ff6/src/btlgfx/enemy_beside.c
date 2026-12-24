/* enemy_beside.c: what two enemies have beside their pictures in a wide picture. Both pictures were cut off where the
 * original's screen ended.
 *
 * The ghost train's is the front of the locomotive, 16 by 14 tiles. It is the same picture tile for tile that a map of
 * the field has, of the whole train. What comes behind the cut is taken from there: the rest of the boiler, the cab and
 * the coaches, to the lantern at the end.
 *
 * Poltergeist's ends in a straight line through his haunch and his foot, a few dots away from the screen's left edge.
 * There is no more of him anywhere, but not much is missing: both are rounded off with their own dots.
 *
 * It is drawn with the picture and from the same place, turned as that is and in its colours, so it comes in, is thrown
 * and fades with it. On layer 1, where the picture is for some spells, it goes on in cells.
 */
#include <string.h>

#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "data/btlgfx_anim_screen_tables.h"
#include "data/field_map_tables.h"

/* The map's layer 1 in tiles of 16 dots, and what of it is the train's from the cut on. The battle's picture faces the
   other way than the train on the map, and is shown the other way round. */
enum {
    TRAIN_MAP = 138, MAP_WIDE = 128, FIRST_COLUMN = 35, COLUMNS = MAP_WIDE - FIRST_COLUMN, FIRST_ROW = 5, ROWS = 7,
    KINDS = 256, DOTS = 16
};
/* The tiles among the sprites', behind the copies of pictures that are cut off: eight of 16 dots in two rows. */
enum { BESIDE_TILES = 1024, IN_ROW = 8, TILES_IN_ROW = 16, PLACES = 256 };
/* And for the layer, which has 16 columns beside the screen, those of 8 dots. */
enum { LAYER_TILES = TILES_NEXT_GROUND_EDGES, LAYER_COLUMNS = 16, LAYER_ROWS = 2 * ROWS, LAYER_CELLS = 64 };

/* Which of the tiles is there, from 1 on; 0: nothing. Columns count from the cut outwards, rows from the picture's
   first. */
static u16 beside_places[ROWS][COLUMNS];

/* Puts four tiles of 8 dots, two rows of two, at a place among those of 16. */
static void put_tiles(unsigned place, const Tile *tiles)
{
    unsigned to = BESIDE_TILES + place / IN_ROW * 2 * TILES_IN_ROW + place % IN_ROW * 2;

    tiles_write(&battle_sprite_tiles, to, &tiles[0], 2);
    tiles_write(&battle_sprite_tiles, to + TILES_IN_ROW, &tiles[2], 2);
}

/* The same for the layer: there the first column is the one at the cut, the right one of the two. */
static void put_layer_tiles(unsigned row, unsigned column, const Tile *tiles)
{
    for (unsigned corner = 0; corner < CORNERS && column < LAYER_COLUMNS / 2; corner++) {
        unsigned at = (row * 2 + corner / 2) * LAYER_COLUMNS + column * 2 + (corner % 2 ^ 1);

        battle_tiles_write((u16)(LAYER_TILES + at), &tiles[corner], 1);
    }
}

/* ---- the ghost train ---- */

/* A tile of 8 dots of the map's graphics. The last kinds are those that move; the wheels stand still in battle. */
static const Tile *map_tile(const MapProperties *map, u16 number)
{
    enum { MOVING_FIRST = 640, MOVING_END = MOVING_FIRST + MOVING_GROUPS * GROUP_TILES, WHEELS = 1 };
    static const u16 firsts[4] = { 0, 256, 384, 512 };
    unsigned part = 3;

    if (number >= MOVING_FIRST && number < MOVING_END) {
        unsigned moving = number - MOVING_FIRST;
        const MovingGroupSource *group = &moving_tile_sets[map->moving_tiles].moving[moving / GROUP_TILES];

        return &moving_tile_pictures[group->pictures[WHEELS]][moving % GROUP_TILES];
    }
    while (number < firsts[part]) {
        part--;
    }
    return &map_graphics[map->graphics[part]][(number - firsts[part]) % GRAPHICS_TILES];
}

static int colours_apart(u16 a, u16 b)
{
    int apart = 0;

    for (unsigned part = 0; part < 15; part += 5) {
        int by = (a >> part & 31) - (b >> part & 31);

        apart += by * by;
    }
    return apart;
}

/* For each of the map's colours the one of the monster's that is nearest to it. The locomotive's are the same ones, and
   of the coaches' all but a few. */
static void match_colours(const MapProperties *map, const u16 *monsters, u8 (*to)[16])
{
    for (unsigned colour = 0; colour < MAP_COLOURS; colour++) {
        u16 wanted = map_palettes[map->palette][colour];
        u8 best = colour % 16;

        for (u8 dot = 1; dot < 16 && best != 0; dot++) {
            if (colours_apart(monsters[dot], wanted) < colours_apart(monsters[best], wanted)) {
                best = dot;
            }
        }
        to[colour / 16][colour % 16] = best;
    }
}

/* A cell of the map the other way round, in the monster's colours. */
static Tile battle_tile(const MapProperties *map, Cell cell, u8 (*colours)[16])
{
    const Tile *from = map_tile(map, cell.tile);
    Tile tile;

    for (int down = 0; down < 8; down++) {
        for (int across = 0; across < 8; across++) {
            u8 dot = from->dots[cell.vflip ? 7 - down : down][cell.hflip ? across : 7 - across];

            tile.dots[down][across] = colours[cell.palette % 8][dot % 16];
        }
    }
    return tile;
}

/* The four tiles of a kind, turned round: the right ones are the left ones now. Whether there is anything in them. */
static bool battle_tiles_of(const MapProperties *map, u8 kind, u8 (*colours)[16], Tile *tiles)
{
    static const Tile nothing;
    const Cell *cells = map_tile_sets[map->tile_sets[0]].tiles[kind];
    bool any = false;

    for (unsigned corner = 0; corner < CORNERS; corner++) {
        tiles[corner] = battle_tile(map, cells[corner ^ 1], colours);
        any = any || memcmp(&tiles[corner], &nothing, sizeof nothing) != 0;
    }
    return any;
}

static void load_train(u8 enemy)
{
    const MapProperties *map = &map_property_records[TRAIN_MAP];
    Bytes layout = block(&map_layouts, map->layers[0].layout);
    u16 places_of[KINDS] = { 0 };
    u8 colours[MAP_COLOURS / 16][16];
    u16 places = 0;

    match_colours(map, enemy_palette_colours[enemy_colour_sets[enemy]], colours);
    for (unsigned row = 0; row < ROWS; row++) {
        for (unsigned column = 0; column < COLUMNS; column++) {
            u8 kind = layout.at[(FIRST_ROW + row) * MAP_WIDE + FIRST_COLUMN + column];
            Tile tiles[CORNERS];

            if (!battle_tiles_of(map, kind, colours, tiles)) {
                continue;
            }
            if (places_of[kind] == 0 && places < PLACES) {
                put_tiles(places, tiles);
                places_of[kind] = ++places;
            }
            beside_places[row][column] = places_of[kind];
            put_layer_tiles(row, column, tiles);
        }
    }
}

/* ---- Poltergeist ---- */

/* So many dots he goes on beyond the cut in each line of his picture, the last one of them his outline: a haunch down
   to line HAUNCH_END and then a foot. They are those on this side of the cut as in a mirror, one shade darker, and the
   haunch's lie lower the further out they are, for a mirror's lights would come in pairs. */
static void load_poltergeist(void)
{
    enum { FIRST_LINE = 66, HAUNCH_END = 91, OUTLINE = 1, ROOM_FIRST = 4, ROOM_END = 7 };
    static const u8 lengths[] = {
        1, 2, 3, 4, 6, 7, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 9, 8, 7, 7, 6, 6, 5, 6,
        6, 7, 7, 7, 7, 7, 7, 6, 4, 2, 1
    };
    static const u8 darker[16] = { 0, 1, 8, 9, 4, 5, 6, 7, 9, 10, 11, 12, 1, 13, 14, 15 };

    for (unsigned row = ROOM_FIRST; row < ROOM_END; row++) {
        Tile tiles[CORNERS] = { 0 };

        for (unsigned down = 0; down < DOTS; down++) {
            unsigned line = row * DOTS + down;
            unsigned length = line >= FIRST_LINE && line < FIRST_LINE + COUNT(lengths) ? lengths[line - FIRST_LINE] : 0;

            for (unsigned out = 0; out < length; out++) {
                unsigned lower = line + (out + 1) / 2, from = line >= HAUNCH_END ? line
                                                            : lower < HAUNCH_END ? lower : HAUNCH_END - 1;
                u8 dot = enemy_work[from / 8 * ENEMY_WORK_SIDE + out / 8].dots[from % 8][out % 8];
                unsigned across = DOTS - 1 - out;

                tiles[down / 8 * 2 + across / 8].dots[down % 8][across % 8] = out == length - 1 ? OUTLINE
                                                                            : out > 0 ? darker[dot % 16] : dot;
            }
        }
        put_tiles(row - ROOM_FIRST, tiles);
        put_layer_tiles(row, 0, tiles);
        beside_places[row][0] = (u16)(row - ROOM_FIRST + 1);
    }
}

/* ---- both ---- */

bool enemy_is_long_train(u8 enemy)
{
    return battlers[figure_of_enemy(enemy)].monster_number == MONSTER_FROM_BACKGROUND;
}

/* Not while he is an imp. */
static bool is_poltergeist(u8 enemy)
{
    enum { POLTERGEIST = 0x129 };

    return battlers[figure_of_enemy(enemy)].monster_number == POLTERGEIST && !enemy_figures[enemy].changed;
}

void enemy_beside_load(u8 enemy)
{
    if (!enemy_is_long_train(enemy) && !is_poltergeist(enemy)) {
        return;
    }
    memset(beside_places, 0, sizeof beside_places);
    battle_tiles_clear(LAYER_TILES, LAYER_ROWS * LAYER_COLUMNS);
    if (enemy_is_long_train(enemy)) {
        load_train(enemy);
    } else {
        load_poltergeist();
    }
}

void enemy_beside_put(u8 enemy, bool mirrored, bool upside_down, s16 top, u8 priority)
{
    const EnemyFigure *figure = &enemy_figures[enemy];

    /* A picture that is not wide has them cut off as they were. */
    if (view.margin == 0 || (!enemy_is_long_train(enemy) && !is_poltergeist(enemy))) {
        return;
    }
    for (int column = 0; column < COLUMNS; column++) {
        int x = figure->left_x + (mirrored ? figure->width * 8 + column * DOTS : -DOTS - column * DOTS);

        if (x + DOTS <= picture_first_column() || x > picture_last_column()) {
            continue;
        }
        for (int row = 0; row < ROWS; row++) {
            unsigned place = beside_places[row][column];
            int y = upside_down ? figure->height * 8 - DOTS - row * DOTS : row * DOTS;
            Sprite *sprite;

            if (place == 0 || (sprite = battle_side_sprite_take()) == NULL) {
                continue;
            }
            place--;
            *sprite = (Sprite){
                .x = (s16)x,
                .y = (s16)(top + y),
                .tile = (u16)(BESIDE_TILES + place / IN_ROW * 2 * TILES_IN_ROW + place % IN_ROW * 2),
                .palette = figure->palette,
                .priority = priority,
                .hflip = mirrored,
                .vflip = upside_down,
                .shown = true
            };
        }
    }
}

/* The picture's column at the cut is the first one of its tiles. */
void enemy_beside_on_layer(Cell *cells)
{
    enum { PICTURE = TILES_SPRITES + SPRITE_TILES_ENEMIES };
    bool either = false;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        either = either || enemy_is_long_train(enemy) || is_poltergeist(enemy);
    }
    if (!either) {
        return;
    }
    for (unsigned at = 0; at < LAYER_CELLS / 2; at++) {
        Cell cut = cells[at];
        unsigned row = (unsigned)(cut.tile - PICTURE) / ENEMY_WORK_SIDE;

        if (cut.tile < PICTURE || row >= LAYER_ROWS || (cut.tile - PICTURE) % ENEMY_WORK_SIDE != 0) {
            continue;
        }
        for (unsigned column = 0; column < LAYER_COLUMNS; column++) {
            unsigned to = (cut.hflip ? at + 1 + column : at - 1 - column) % LAYER_CELLS;

            cells[to] = cut;
            cells[to].tile = (u16)(LAYER_TILES + row * LAYER_COLUMNS + column);
        }
        return;
    }
}
