/* vblank_transfers.c: what each frame shows of tiles and maps: the members' poses, moving signs, rows of windows, the
   pictures of an animation. */
#include <string.h>

#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_party.h"
#include "system/state.h"

WindowSend window_send, ready_map_send;
STATE_LINK(window_send.cells);
STATE_LINK(window_send.map);
STATE_LINK(ready_map_send.cells);
STATE_LINK(ready_map_send.map);
bool window_row_sent;
u8 pose_wanted_at_once;
s16 animation_scroll_x, animation_scroll_y;

/*
 * @routine C1:0469 BattleGfxSendScreenRows
 * WHAT IT DOES: Puts a row of a frame that lies ready into its map.
 */
void BattleGfxSendScreenRows(void)
{
    u8 row = display_frame_count % WINDOW_SEND_ROWS;

    if (ready_map_send.rows_left != 0) {
        battle_map_put(ready_map_send.map, ready_map_send.column, ready_map_send.row + row, SCREEN_COLUMNS, 1,
                       ready_map_send.cells + row * SCREEN_COLUMNS);
        ready_map_send.rows_left--;
    }
}

/*
 * @routine C1:04CA BattleGfxSendWindowRows
 * WHAT IT DOES: Puts a row of a drawn window into its map.
 */
void BattleGfxSendWindowRows(void)
{
    u8 row = display_frame_count % WINDOW_SEND_ROWS;

    if (window_send.rows_left != 0) {
        battle_map_put(window_send.map, window_send.column, window_send.row + row, SCREEN_COLUMNS, 1,
                       window_send.cells + row * SCREEN_COLUMNS);
        window_send.rows_left--;
        window_row_sent = true;
    }
}

/* Puts a picture's cells into its quarter of the map, the first one if none was asked for. */
static void picture_map_put(TileMap *map, LayerPicture *layer)
{
    enum { SIDE = 16 };
    u8 column = (layer->quarter & 1) != 0 ? SIDE : 0;
    u8 row = (layer->quarter & 2) != 0 ? SIDE : 0;

    if (!layer->keep_map) {
        battle_map_put(map, column, PICTURE_ROWS + row, SIDE, SIDE, layer->map);
        layer->quarter = 0;
    }
}

/*
 * @routine C1:05A1 BattleGfxSendAnimationPicture
 * WHAT IT DOES: Shows the next picture of an animation on layer 1 and on layer 3, and works out the scroll that puts
 * it in its place. Layer 3 gets it only while one scroll does for all its lines.
 */
void BattleGfxSendAnimationPicture(void)
{
    if (layer_1_picture.asked) {
        layer_1_picture.asked = false;
        picture_map_put(&battle_map_1, &layer_1_picture);
        animation_scroll_x = (s16)(layer_1_picture.middle_x - layer_1_picture.at_x);
        animation_scroll_y = (s16)(layer_1_picture.middle_y - layer_1_picture.at_y);
    }
    if (layer_3_picture.asked) {
        layer_3_picture.asked = false;
        picture_map_put(&battle_map_3, &layer_3_picture);
        if (scroll_choice[LAYER_3] == SCROLL_3_ONE_LINE) {
            layer_3_lines[0].x = (s16)(layer_3_picture.middle_x - layer_3_picture.at_x);
            layer_3_lines[0].y = (s16)(layer_3_picture.middle_y - layer_3_picture.at_y);
        }
    }
}

/* One of the eight pieces that the four pictures of the moving signs have each: four tiles of the upper or of the lower
   row. A picture is whole after eight frames. */
static void moving_piece_show(void)
{
    enum { PICTURES = 4, PIECES = 8, PIECE_TILES = 4, ROW = 16 };
    u8 piece = display_frame_count % PIECES;
    u8 picture_now = display_frame_count / PIECES % PICTURES;
    u16 tile = (u16)(piece / 2 * PIECE_TILES + piece % 2 * ROW);

    battle_tiles_write(TILES_SPRITES + SPRITE_TILES_MOVING + tile,
                       &shared_battle_tiles[SHARED_TILES_MOVING + picture_now * SHARED_TILES_MOVING_EACH + tile],
                       PIECE_TILES);
}

/*
 * @routine C1:0A16 BattleGfxSendFrame
 * WHAT IT DOES: What every frame starts with: the sprites, all colours, and this frame's share of the members' tiles.
 * HOW: Unless an animation has their place, a piece of the moving signs and one member's pose go among the sprites'
 * tiles, and a second member's if it is wanted at once. The background's colours are those of this frame.
 */
void BattleGfxSendFrame(void)
{
    if (!party_tiles_held) {
        u8 member = display_frame_count % MEMBERS;

        moving_piece_show();
        BattleGfxSendFigureQuarter(member);
        if (pose_wanted_at_once != NOBODY && !armour_tiles_asked()) {
            if (pose_wanted_at_once != member) {
                BattleGfxSendFigureQuarter(pose_wanted_at_once);
            }
            pose_wanted_at_once = NOBODY;
        }
    }
    armour_tiles_show();
    battle_sprites_show();
    memcpy(picture.colours, battle_colours, sizeof picture.colours);
    memcpy(&picture.colours[COLOURS_GROUND], background_colours_now, sizeof background_colours_now);
    summon_show_colours(picture.colours);
}

void vblank_transfers_start(void)
{
    window_send = (WindowSend){ 0 };
    ready_map_send = (WindowSend){ 0 };
    window_row_sent = false;
    pose_wanted_at_once = NOBODY;
    animation_scroll_x = 0;
    animation_scroll_y = 0;
}
