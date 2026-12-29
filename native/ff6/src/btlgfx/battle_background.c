/* battle_background.c: loading a battle's background: its tiles, its two maps and its colours. */
#include <string.h>
#include "battle/kefka_figaro.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

enum { NOTHING_LOADED = 0xFF, HALF_SET = 128, NO_MAP = 0xFF };

/* A map's cells on their way to battle_map_2. */
static Cell ground_cells[BACKGROUND_SIDE][BACKGROUND_SIDE];

u8 battle_background_shown;
bool next_background_above;
u8 ground_loaded, next_ground_loaded;

/* Where the background's sets of tiles go. One that comes in beside another has only the first two. */
static const u16 set_places[3] = { TILES_GROUND, TILES_GROUND + HALF_SET, TILES_GROUND_3 };
static const u16 next_set_places[2] = { TILES_NEXT_GROUND, TILES_NEXT_GROUND + HALF_SET };

/* One that names a tile where this background has none is empty. The cells of a next background name the tiles and the
   palettes that it has for the time being. */
Cell ground_cell(const BattleBackground *background, Cell cell, bool next)
{
    enum { THIRD_SET = TILES_GROUND_3 - TILES_GROUND, NEXT_PALETTES_BEFORE = 2 };
    bool none = cell.tile < HALF_SET && background->sets[0].count == 0;

    if (none || (cell.tile >= THIRD_SET ? background->sets[2].count == 0 || next : cell.tile >= 2 * HALF_SET)) {
        cell.tile = TILE_EMPTY;
    } else {
        cell.tile = (u16)(cell.tile + (next ? TILES_NEXT_GROUND : TILES_GROUND));
    }
    if (next) {
        cell.palette -= NEXT_PALETTES_BEFORE;
    }
    return cell;
}

/*
 * @routine C1:1C7B BattleGfxLoadBackgroundMap
 * WHAT IT DOES: Gets a map ready to be put into layer 2.
 * HOW: Its cells count from the background's first tile.
 */
static void make_cells(const BattleBackground *background, u8 map, bool next)
{
    for (u16 n = 0; n < BACKGROUND_SIDE * BACKGROUND_SIDE; n++) {
        ground_cells[n / BACKGROUND_SIDE][n % BACKGROUND_SIDE] = ground_cell(background, background_maps[map][n], next);
    }
}

/*
 * @routine C1:1BE2 BattleGfxLoadBackgroundInBattle
 * @routine C1:1CF5 BattleGfxLoadBackgroundTiles
 * WHAT IT DOES: Loads a background's tiles, maps and colours while the battle is on the screen.
 * HOW: A next background is loaded beside the present one: into tiles of its own, one map only, into rows and columns
 * that are not seen, and the first 32 of its colours into the palettes of layer 1. Colours go to those shown and to
 * their copy. Last, the way the background's lines move is chosen by the one on record. Number 0xFF loads nothing.
 */
static Flow load_in_battle(u8 number, bool next, bool keep_second_map)
{
    enum { START, TILES, LEFT_HALF, RIGHT_HALF, NEXT_ROWS = 19, NEXT_COLOURS = 32 };
    struct { u8 set; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const BattleBackground *background = number != NOTHING_LOADED ? &battle_backgrounds[number] : NULL;

    switch (step->at) {
    case START:
        if (background == NULL) {
            BattleGfxPickBackgroundScroll();
            return flow_done();
        }
        step->at = TILES;
        // fall through
    case TILES:
        while (k->set < (next ? COUNT(next_set_places) : COUNT(set_places))) {
            const BackgroundTiles *set = &background->sets[k->set];

            if (set->count != 0 && BattleGfxSendTiles(next ? next_set_places[k->set] : set_places[k->set],
                                                      &background_tiles[set->first], set->count) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->set++;
        }
        if (background->maps[0] != NO_MAP) {
            make_cells(background, background->maps[0], next);
        }
        step->at = LEFT_HALF;
        // fall through
    case LEFT_HALF:
        if (background->maps[0] != NO_MAP
            && BattleGfxSendCells(&battle_map_2, next ? NEXT_GROUND_COLUMN : 0, next ? NEXT_GROUND_ROW : PICTURE_ROWS,
                                  BACKGROUND_SIDE, next ? NEXT_ROWS : BACKGROUND_SIDE,
                                  &ground_cells[0][0]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (background->maps[0] != NO_MAP) {
            *(next ? &next_ground_loaded : &ground_loaded) = number;
        }
        if (!next && !keep_second_map && background->maps[1] != NO_MAP) {
            make_cells(background, background->maps[1], false);
        }
        step->at = RIGHT_HALF;
        // fall through
    case RIGHT_HALF:
        if (!next && !keep_second_map && background->maps[1] != NO_MAP
            && BattleGfxSendCells(&battle_map_2, BACKGROUND_SIDE, PICTURE_ROWS, BACKGROUND_SIDE, BACKGROUND_SIDE,
                                  &ground_cells[0][0]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        background_wave_on = background->waves;
        for (u8 n = 0; n < (next ? NEXT_COLOURS : BACKGROUND_COLOURS); n++) {
            u16 to = (u16)((next ? COLOURS_LAYER : COLOURS_GROUND) + n);

            battle_colours[to] = background_colours[background->colours][n];
            battle_colours_kept[to] = background_colours[background->colours][n];
        }
        if (!next) {
            ground_carry_colours(number, &battle_colours[COLOURS_GROUND]);
            ground_carry_colours(number, &battle_colours_kept[COLOURS_GROUND]);
        }
        BattleGfxPickBackgroundScroll();
    }
    return flow_done();
}

/*
 * @routine C1:1BD1 BattleGfxLoadNextBackground
 * WHAT IT DOES: Brings in the next background beside the one on the screen, for the battles that travel from one
 * background to another.
 */
Flow BattleGfxLoadNextBackground(u8 background)
{
    return load_in_battle(background, true, false);
}

/*
 * @routine C1:1BDC BattleGfxLoadOtherBackground
 * WHAT IT DOES: Replaces the background while the battle is on the screen.
 */
Flow BattleGfxLoadOtherBackground(u8 background)
{
    return load_in_battle(background, false, false);
}

/*
 * @routine C1:1BDF BattleGfxChangeBackgroundPart
 * WHAT IT DOES: The same, but the second map stays as it is: a next background is still seen in it.
 */
Flow BattleGfxChangeBackgroundPart(u8 background)
{
    return load_in_battle(background, false, true);
}

/* Takes from the background's colours what the event script takes from the map's when night falls
   (tools/convert/kefka_figaro.py: gets_dark): most of the red, and little of the blue. */
static void darken_background(void)
{
    enum { LEVELS = 32, LESS_RED = 12, LESS_GREEN = 8, LESS_BLUE = 2 };

    for (u8 n = 0; n < BACKGROUND_COLOURS; n++) {
        u16 colour = battle_colours[COLOURS_GROUND + n];
        u16 red = colour % LEVELS, green = colour / LEVELS % LEVELS, blue = colour / (LEVELS * LEVELS) % LEVELS;

        red = red > LESS_RED ? red - LESS_RED : 0;
        green = green > LESS_GREEN ? green - LESS_GREEN : 0;
        blue = blue > LESS_BLUE ? blue - LESS_BLUE : 0;
        battle_colours[COLOURS_GROUND + n] = (u16)(red | green * LEVELS | blue * LEVELS * LEVELS);
    }
}

/*
 * @routine C1:1DAF BattleGfxLoadBackground
 * WHAT IT DOES: Loads the background of a battle that is about to open, all at once.
 */
void BattleGfxLoadBackground(void)
{
    const BattleBackground *background = &battle_backgrounds[battle_background_shown];

    for (u8 n = 0; n < COUNT(set_places); n++) {
        if (background->sets[n].count != 0) {
            battle_tiles_write(set_places[n], &background_tiles[background->sets[n].first], background->sets[n].count);
        }
    }
    for (u8 half = 0; half < 2; half++) {
        if (background->maps[half] != NO_MAP) {
            make_cells(background, background->maps[half], false);
            battle_map_put(&battle_map_2, (u8)(half * BACKGROUND_SIDE), PICTURE_ROWS, BACKGROUND_SIDE, BACKGROUND_SIDE,
                           &ground_cells[0][0]);
        }
    }
    ground_loaded = battle_background_shown;
    background_wave_on = background->waves;
    memcpy(&battle_colours[COLOURS_GROUND], background_colours[background->colours], BACKGROUND_COLOURS * sizeof(u16));
    ground_carry_colours(battle_background_shown, &battle_colours[COLOURS_GROUND]);
    if (BattleInFigarosNight()) {
        darken_background();
    }
}
