/* enemy_pictures.c: enemies' pictures drawn and sent: the formation's, one alone, or one for the turned layer. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_enemies.h"

enum { ONE_PICTURE = 6 };               /* the layout whose first room is one picture alone */

u8 shown_picture_width;

/* Drawing one picture alone. */

/*
 * @routine C1:24EC BattleGfxFindSinglePicture
 * @routine C1:24DC BattleGfxReadPictureSize
 * WHAT IT DOES: Finds a picture and notes its size and colours for whoever places it. For a number that has none it is
 * NULL, and has no size.
 */
static const EnemyPicture *find_picture(u16 number)
{
    const EnemyRoom *room = &enemy_rooms[ONE_PICTURE][0];
    const EnemyPicture *picture;

    if (number >= ENEMY_PICTURES) {
        picture_colours = 0;
        shown_picture_width = 0;
        shown_picture_height = 0;
        return NULL;
    }
    picture = &enemy_pictures[number];
    picture_colours = picture->colours;
    shown_picture_width = picture->width < room->width ? picture->width : room->width;
    shown_picture_height = picture->height < room->height ? picture->height : room->height;
    return picture;
}

/*
 * @routine C1:2484 BattleGfxDrawPicture
 * @routine C1:2483 BattleGfxDrawPictureKeepNumber
 * WHAT IT DOES: Draws one picture into the emptied room. It stays empty for a number without a picture.
 */
static void draw_picture(u16 number)
{
    const EnemyRoom *room = &enemy_rooms[ONE_PICTURE][0];
    const EnemyPicture *picture = find_picture(number);

    enemy_work_clear();
    if (picture != NULL) {
        enemy_picture_build(picture, (u16)(room->row * ENEMY_WORK_SIDE + room->column), shown_picture_width,
                            shown_picture_height);
    }
}

/*
 * @routine C1:244A BattleGfxShowPicture
 * @routine C1:245E BattleGfxSendPictureTiles
 * WHAT IT DOES: Draws one picture and sends the first of its tiles.
 */
static Flow show_picture(u16 number, u16 first, u16 count)
{
    enum { START, SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        draw_picture(number);
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendTiles(first, enemy_work, count) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:2455 BattleGfxShowPictureLow
 * @routine C1:2446 BattleGfxShowPictureLowFar
 * WHAT IT DOES: Draws a picture for layer 1.
 */
Flow BattleGfxShowPictureLow(u16 picture)
{
    return show_picture(picture, TILES_ANIMATION, 192);
}

/*
 * @routine C1:247F BattleGfxShowPictureHighFar
 * @routine_jp C1:245C BattleGfxShowPictureHigh
 * WHAT IT DOES: Draws a picture for the sprites of an animation.
 */
Flow BattleGfxShowPictureHigh(u16 picture)
{
    return show_picture(picture, TILES_SPRITES + SPRITE_TILES_ANIMATION, 160);
}

/*
 * @routine C1:2468 BattleGfxShowPicture18F
 * WHAT IT DOES: Draws picture 0x18F and puts its first 64 tiles in place of the party's.
 */
Flow BattleGfxShowPicture18F(void)
{
    return show_picture(0x18F, TILES_SPRITES + SPRITE_TILES_POSES, 64);
}

/*
 * @routine C1:24C0 BattleGfxShowPictureOrNone
 * @routine C1:24C8 BattleGfxShowEmptyPicture
 * @routine C1:24CB BattleGfxSendWholePicture
 * WHAT IT DOES: Draws a picture and sends all of it for layer 1, or an empty one: a sketch that failed has no
 * picture, nor has one of an enemy who is not there.
 */
Flow BattleGfxShowPictureOrNone(u16 picture)
{
    return show_picture(picture, TILES_ANIMATION, ENEMY_WORK_TILES);
}

/* The same for the turned layer. */

/*
 * @routine C1:2363 BattleGfxLayMode7Map
 * @routine C1:23CC BattleGfxPreparePicture
 * WHAT IT DOES: Puts a picture on the turned layer: its tiles one after the other, and a map that says where they
 * belong.
 * HOW: Every square of the picture gets a cell, one without a tile the blank one. No tile of a picture has the blank
 * one's number.
 */
static void lay_on_plane(u16 number, u8 first_row)
{
    const EnemyPicture *picture = find_picture(number);
    u8 tile = 0;

    tiles_clear(&battle_plane_tiles, 0, PLANE_BLANK + 1);
    if (picture == NULL) {
        return;
    }
    for (u8 row = 0; row < shown_picture_height; row++) {
        for (u8 column = 0; column < shown_picture_width; column++) {
            Cell cell = { .tile = PLANE_BLANK };

            if ((picture->rows[row] >> column & 1) != 0 && tile < PLANE_TILES) {
                cell.tile = tile++;
            }
            map_put(&battle_plane_map, column, first_row + row, cell);
        }
    }
    BattleGfxTilesForMode7(&enemy_picture_tiles[picture->first_tile], tile);
}

/*
 * @routine C1:23F4 BattleGfxShowMode7Enemy
 * @routine C1:2360 BattleGfxMapMode7Picture
 * @routine C1:23D7 BattleGfxSendMode7Picture
 * WHAT IT DOES: Puts an enemy's picture on the turned layer, one row down from the top, and lets the frames pass that
 * it has always taken.
 */
Flow BattleGfxShowMode7Enemy(u16 picture)
{
    enum { START, WAITING, FRAMES = 8 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        lay_on_plane(picture, 1);
        step->at = WAITING;
        // fall through
    case WAITING:
        if (BattleGfxWaitFrames(FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:23FE BattleGfxShowMode7EnemyFolded
 * WHAT IT DOES: The same for a picture whose right half belongs under its left one.
 * HOW: It is laid six rows down; then the eight cells from the ninth on in each of its first four rows move to the
 * start of the four rows below.
 */
Flow BattleGfxShowMode7EnemyFolded(u16 picture)
{
    enum { START, WAITING, FRAMES = 8, FIRST_ROW = 6, HALF_ROWS = 4, HALF_COLUMNS = 8 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        lay_on_plane(picture, FIRST_ROW);
        for (u8 row = 0; row < HALF_ROWS; row++) {
            for (u8 column = 0; column < HALF_COLUMNS; column++) {
                Cell moved = *map_at(&battle_plane_map, HALF_COLUMNS + column, FIRST_ROW + row);

                map_put(&battle_plane_map, column, FIRST_ROW + HALF_ROWS + row, moved);
                map_put(&battle_plane_map, HALF_COLUMNS + column, FIRST_ROW + row, (Cell){ .tile = PLANE_BLANK });
            }
        }
        step->at = WAITING;
        // fall through
    case WAITING:
        if (BattleGfxWaitFrames(FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* The formation's. */

/*
 * @routine C1:2579 BattleGfxDrawFormation
 * WHAT IT DOES: Draws the pictures of all the enemies of a formation.
 */
void BattleGfxDrawFormation(void)
{
    enemy_work_clear();
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_colour_sets[enemy] = NO_COLOURS;
        if (battlers[figure_of_enemy(enemy)].monster_number != NO_MONSTER) {
            enemy_picture_load(enemy);
            BattleGfxEnemyFromBackground(enemy);
            enemy_beside_load(enemy);
        }
    }
}

/*
 * @routine C1:25BE BattleGfxSendFormation
 * WHAT IT DOES: Sends the enemies' pictures while the battle runs.
 */
Flow BattleGfxSendFormation(void)
{
    return BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_ENEMIES, enemy_work, ENEMY_WORK_TILES);
}

/*
 * @routine C1:25CE BattleGfxSendFormationAtOnce
 * WHAT IT DOES: The same in one go, for when the screen is off.
 */
void BattleGfxSendFormationAtOnce(void)
{
    battle_tiles_write(TILES_SPRITES + SPRITE_TILES_ENEMIES, enemy_work, ENEMY_WORK_TILES);
}
