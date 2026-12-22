/*
 * enemy_crumble.c: the enemy that is drawn from a battle background, and how it crumbles away.
 *
 * Its picture is 16 by 16 tiles, shown by sprites. To crumble, it gives up a few points of every tile at a time to an
 * empty picture of the same size, which layer 1 shows at the same place and which slides down line by line. The
 * bottom row starts, the others follow. Meanwhile the frame's work sends both pictures without end, an eighth each
 * frame.
 */
#include <string.h>
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "sound/sound.h"

enum { DUST_TILES = TILES_NEXT_GROUND, DUST_COLUMNS = 64, DUST_ROWS = 32 };

bool enemy_crumbling;

static Tile dust[ENEMY_WORK_TILES];
static Cell dust_cells[DUST_ROWS][DUST_COLUMNS];        /* layer 1's rows: 32 cells wide, twice side by side */
static struct {
    u8 wait;                            /* $ECBC: steps until it begins to crumble */
    u8 stage;                           /* $ECCC: how far it has crumbled, CRUMBLE_STAGES at the end */
} crumbling_rows[ENEMY_WORK_SIDE];      /* from the bottom up */
static u8 sink_rest;                    /* $ECEE: counts from 4; the sinking rests each time it runs out */

void enemy_crumble_clear(void)
{
    enemy_crumbling = false;
    memset(dust, 0, sizeof dust);
    memset(crumbling_rows, 0, sizeof crumbling_rows);
    sink_rest = 0;
}

/*
 * @routine C2:A88F BattleGfxSendCrumblePart
 * WHAT IT DOES: Sends an eighth of the two pictures of a crumbling enemy: four parts of the solid one, then four of the
 * dust, the lowest first.
 */
void BattleGfxSendCrumblePart(void)
{
    enum { PART_TILES = 64, PARTS = 4 };
    u16 part = battle_frames % (2 * PARTS);
    u16 first = (u16)((PARTS - 1 - part % PARTS) * PART_TILES);

    if (!enemy_crumbling) {
        return;
    }
    if (part < PARTS) {
        battle_tiles_write(TILES_SPRITES + SPRITE_TILES_ENEMIES + first, &enemy_work[first], PART_TILES);
    } else {
        battle_tiles_write(DUST_TILES + first, &dust[first], PART_TILES);
    }
}

/*
 * @routine C2:A942 BattleGfxSinkCrumbling
 * WHAT IT DOES: Moves the enemy a line down, three times out of four, and layer 1 with it, once the crumbling is
 * under way.
 * HOW: The layer's rows go round. Before the dust's lowest row, long out of sight behind the windows, would come in
 * again at the top of the screen, it is taken away.
 */
static void sink(u8 steps_gone)
{
    enum { FIRST_STEP = 12, REST_EVERY = 4, LOWEST_ROW = ENEMY_WORK_SIDE - 1, ROW_COMES_ROUND = -8 * ENEMY_WORK_SIDE };

    if (steps_gone < FIRST_STEP) {
        return;
    }
    if (--sink_rest == 0) {
        sink_rest = REST_EVERY;
        return;
    }
    animation_scroll_y--;
    enemy_figures[0].top_y++;
    if (animation_scroll_y == ROW_COMES_ROUND) {
        battle_map_empty(&battle_map_1, 0, PICTURE_ROWS + LOWEST_ROW, DUST_COLUMNS, 1);
    }
}

/* The cells of layer 1: the dust's tiles in order at the upper left, in the first of the layer's palettes. */
static void make_dust_cells(void)
{
    for (u8 row = 0; row < DUST_ROWS; row++) {
        for (u8 column = 0; column < DUST_COLUMNS; column++) {
            u8 across = column % (DUST_COLUMNS / 2);
            Cell cell = { .tile = TILE_EMPTY };

            if (row < ENEMY_WORK_SIDE && across < ENEMY_WORK_SIDE) {
                cell = (Cell){
                    .tile = (u16)(DUST_TILES + row * ENEMY_WORK_SIDE + across),
                    .palette = COLOURS_LAYER / 16,
                    .priority = 1,
                };
            }
            dust_cells[row][column] = cell;
        }
    }
}

/*
 * @routine C2:AAF8 BattleGfxDustFallsLine
 * WHAT IT DOES: Moves the picture of the dust one line down. Nothing comes in at its top.
 */
static void dust_falls_line(void)
{
    for (int n = ENEMY_WORK_TILES - 1; n >= 0; n--) {
        memmove(dust[n].dots[1], dust[n].dots[0], 7 * sizeof dust[n].dots[0]);
        if (n >= ENEMY_WORK_SIDE) {
            memcpy(dust[n].dots[0], dust[n - ENEMY_WORK_SIDE].dots[7], sizeof dust[n].dots[0]);
        } else {
            memset(dust[n].dots[0], 0, sizeof dust[n].dots[0]);
        }
    }
}

/*
 * @routine C2:AB5A BattleGfxCrumbleRow
 * WHAT IT DOES: Moves some points of a row of tiles into the picture of the dust, the same ones for every tile.
 * HOW: What the pattern of the stage names of each dot's colour number leaves it and is added to the dust's.
 */
static void crumble_row(u8 row, u8 stage)
{
    const Tile *leaving = &crumble_patterns[stage];

    for (u8 column = 0; column < ENEMY_WORK_SIDE; column++) {
        Tile *solid = &enemy_work[row * ENEMY_WORK_SIDE + column];
        Tile *to = &dust[row * ENEMY_WORK_SIDE + column];

        for (u8 line = 0; line < 8; line++) {
            for (u8 dot = 0; dot < 8; dot++) {
                to->dots[line][dot] |= solid->dots[line][dot] & leaving->dots[line][dot];
                solid->dots[line][dot] &= (u8)~leaving->dots[line][dot];
            }
        }
    }
}

/* Every row whose time has come loses the next points; the rows go from the bottom up. */
static void crumble_rows(void)
{
    for (u8 n = 0; n < ENEMY_WORK_SIDE; n++) {
        if (crumbling_rows[n].wait != 0) {
            crumbling_rows[n].wait--;
        } else if (crumbling_rows[n].stage < CRUMBLE_STAGES) {
            crumble_row((u8)(ENEMY_WORK_SIDE - 1 - n), crumbling_rows[n].stage);
            crumbling_rows[n].stage++;
        }
    }
}

/*
 * @routine C2:A96B BattleGfxEnemyCrumbles
 * @routine C2:A961 BattleGfxWaitWhileCrumbling
 * WHAT IT DOES: Lets the enemy that is drawn from a background crumble to dust and sink, then darkens the screen.
 * HOW: The first enemy's palette becomes the layer's as well, and each row begins four steps after the one below it.
 * Each of the 90 steps takes four frames, in which the dust falls four lines and the whole sinks up to two; then the
 * next points go over. Near the end the music fades. Last the brightness is counted down, 16 frames for each level.
 * The menus stay shut and the pictures are sent on.
 */
Flow BattleGfxEnemyCrumbles(void)
{
    enum { START, SENDING_CELLS, READY_SOON, CRUMBLING, DUST_SETTLES, DARKENING };
    enum {
        PICTURE_AT = 16, ROW_DELAY = 4, STEP_FRAMES = 4, STEPS = 90, SOUND_STEP = 74, READY_FRAMES = 8,
        SETTLING_FRAMES = 128, LEVEL_FRAMES = 16
    };
    struct { u8 steps_gone, frame; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        enemy_crumbling = true;
        menus_forbidden = true;
        memset(menu_queue_place, NOT_QUEUED, sizeof menu_queue_place);
        sink_rest = 1;
        depth_order_ready = true;
        battle_main_layers = SHOW_SPRITES | SHOW_2 | SHOW_3;
        memcpy(&battle_colours[COLOURS_LAYER], &battle_colours[COLOURS_ENEMIES], 16 * sizeof(u16));
        memset(dust, 0, sizeof dust);
        make_dust_cells();
        animation_scroll_x = -PICTURE_AT;
        animation_scroll_y = -PICTURE_AT;
        layer_1_picture.middle_x = -PICTURE_AT;
        layer_1_picture.middle_y = -PICTURE_AT;
        layer_1_picture.at_x = 0;
        layer_1_picture.at_y = 0;
        step->at = SENDING_CELLS;
        // fall through
    case SENDING_CELLS:
        if (BattleGfxSendCells(&battle_map_1, 0, PICTURE_ROWS, DUST_COLUMNS, DUST_ROWS,
                               &dust_cells[0][0]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.big_tiles_1 = false;
        battle_look.big_tiles_3 = false;
        layer_1_shows_ground = false;
        for (u8 n = 0; n < ENEMY_WORK_SIDE; n++) {
            crumbling_rows[n].wait = (u8)(n * ROW_DELAY);
            crumbling_rows[n].stage = 0;
        }
        step->at = READY_SOON;
        // fall through
    case READY_SOON:
        if (BattleGfxWaitFrames(READY_FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_main_layers = SHOW_SPRITES | SHOW_1 | SHOW_2 | SHOW_3;
        step->at = CRUMBLING;
        // fall through
    case CRUMBLING:
        while (k->steps_gone < STEPS) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (k->frame % 2 == 0) {
                sink(k->steps_gone);
            }
            dust_falls_line();
            if (++k->frame == STEP_FRAMES) {
                k->frame = 0;
                crumble_rows();
                if (++k->steps_gone == SOUND_STEP) {
                    SoundRequest(0x82, 0xC0, 0, 0);
                }
            }
        }
        step->at = DUST_SETTLES;
        // fall through
    case DUST_SETTLES:
        if (BattleGfxWaitFrames(SETTLING_FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = DARKENING;
        // fall through
    case DARKENING:
        while (battle_brightness != 0) {
            if (BattleGfxWaitFrames(LEVEL_FRAMES) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            battle_brightness--;
        }
    }
    return flow_done();
}

/*
 * @routine C2:B532 BattleGfxEnemyFromBackground
 * WHAT IT DOES: Gives one certain monster its picture, which is made of the tiles and the map of battle background
 * 50. Any other enemy is left as he is.
 */
void BattleGfxEnemyFromBackground(u8 enemy)
{
    if (battlers[figure_of_enemy(enemy)].monster_number == MONSTER_FROM_BACKGROUND) {
        memcpy(enemy_work, background_enemy_tiles, sizeof enemy_work);
    }
}
