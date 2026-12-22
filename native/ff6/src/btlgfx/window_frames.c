/* window_frames.c: the frames of the battle's windows, drawn once and kept in the maps' rows for the windows, where the
   lines' scroll finds them. */
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

/* Where a frame is drawn: in the map at hand, for a message in that of layer 1's picture. */
typedef struct FrameForm { u8 width, height, column, row; } FrameForm;

enum {
    FRAME_ENEMIES, FRAME_PARTY, FRAME_COMMANDS, FRAME_REELS, FRAME_LIST, FRAME_BESIDE_MAGIC, FRAME_HANDS,
    FRAME_MAGIC, FRAME_COST, FRAME_SIDE_WORD, FRAME_SWORDTECH,
    /* FRAME_LONG_MESSAGE, FRAME_SHORT_MESSAGE */
    FRAME_COMMANDS_SHORT = 0x0D, FRAME_COMMANDS_CONTROL, FRAMES
};
static const FrameForm frame_forms[FRAMES] = {
    { 12, 8, 1, 0 }, { 18, 8, 13, 0 }, { VER(10, 9), 8, VER(2, 3), 0 }, { 30, 8, 1, 0 }, { 30, 8, 1, 0 },
    { 9, 8, 22, 0 }, { 30, 5, 1, 0 }, { 21, 8, 1, 0 }, { 30, 4, 1, 0 }, { 7, 4, 0, 0 }, { 12, 5, 0, 0 },
    { VER(30, 28), 4, VER(1, 2), 1 }, { 18, 4, 7, 1 }, { VER(19, 17), 7, VER(2, 3), 0 },
    { VER(12, 11), 8, VER(2, 3), 0 }
};

/* The look's tiles, counted from where its ground begins less 32. */
static const u8 ground_tiles[4][4] = {
    { 0x23, 0x20, 0x21, 0x22 }, { 0x27, 0x24, 0x25, 0x26 }, { 0x2B, 0x28, 0x29, 0x2A }, { 0x2F, 0x2C, 0x2D, 0x2E }
};
static const u8 top_tiles[4] = { 0x32, 0x31, 0x32, 0x31 }, bottom_tiles[4] = { 0x3A, 0x39, 0x3A, 0x39 };
static const u8 left_tiles[2] = { 0x36, 0x34 }, right_tiles[2] = { 0x37, 0x35 };
enum { CORNER_TOP_LEFT = 0x30, CORNER_TOP_RIGHT = 0x33, CORNER_BOTTOM_LEFT = 0x38, CORNER_BOTTOM_RIGHT = 0x3B };

enum { FRAME_PALETTE = 2 };
static const Cell look_usual = { .tile = TILES_WINDOWS, .palette = FRAME_PALETTE, .priority = 1 };
static const Cell look_behind = { .tile = TILES_WINDOWS, .palette = FRAME_PALETTE };
/* The message window's tiles are among layer 1's own (BattleGfxQueueWindowTiles). */
static const Cell look_message = { .tile = TILES_ANIMATION + 128, .palette = FRAME_PALETTE, .priority = 1 };

Cell window_ground_cell(unsigned row, unsigned column)
{
    Cell cell = look_usual;

    cell.tile = (u16)(cell.tile + ground_tiles[row % 4][column % 4]);
    return cell;
}

enum { FRAME_MAP_ROWS = 12, PAGE_ROWS = 8 };
static Cell frame_map[FRAME_MAP_ROWS][FRAME_MAP_COLUMNS];               /* $8D13 */
static Cell ready_maps[READY_MAPS][PAGE_ROWS][FRAME_MAP_COLUMNS];       /* $9013, $9213, $9413 */

/*
 * @routine C1:5208 BattleGfxClearFrameMap
 * WHAT IT DOES: Empties the map that window frames are drawn in.
 */
static void BattleGfxClearFrameMap(void)
{
    for (unsigned row = 0; row < FRAME_MAP_ROWS; row++) {
        for (unsigned column = 0; column < FRAME_MAP_COLUMNS; column++) {
            frame_map[row][column] = (Cell){ .tile = TILE_EMPTY };
        }
    }
}

/*
 * @routine C1:53A4 BattleGfxDrawFrameWith
 * WHAT IT DOES: Draws a window frame of any size, its ground with it.
 * HOW: Rows first, each of four tiles that repeat: the top edge, the ground in four rows by turns, the bottom edge. The
 * two sides then go over them, two tiles by turns, and the four corners last.
 */
static void BattleGfxDrawFrameWith(u8 kind, Cell look, Cell (*map)[FRAME_MAP_COLUMNS])
{
    const FrameForm *form = &frame_forms[kind];
    u8 bottom = (u8)(form->row + form->height - 1);
    u8 right = (u8)(form->column + form->width - 1);

    BattleGfxFrameFillRow(&map[form->row][form->column], form->width, top_tiles, look);
    for (unsigned i = 0; i + 2 < form->height; i++) {
        BattleGfxFrameFillRow(&map[form->row + 1 + i][form->column], form->width, ground_tiles[i % 4], look);
    }
    BattleGfxFrameFillRow(&map[bottom][form->column], form->width, bottom_tiles, look);

    BattleGfxFrameDrawSide(&map[form->row][form->column], form->height, left_tiles, look);
    BattleGfxFrameDrawSide(&map[form->row][right], form->height, right_tiles, look);

    BattleGfxFramePutTile(&map[form->row][form->column], CORNER_TOP_LEFT, look);
    BattleGfxFramePutTile(&map[form->row][right], CORNER_TOP_RIGHT, look);
    BattleGfxFramePutTile(&map[bottom][form->column], CORNER_BOTTOM_LEFT, look);
    BattleGfxFramePutTile(&map[bottom][right], CORNER_BOTTOM_RIGHT, look);
}

/*
 * @routine C1:5389 BattleGfxDrawFrameHighTiles
 * WHAT IT DOES: Draws the frame of a message window, on layer 1's picture.
 */
void BattleGfxDrawFrameHighTiles(u8 kind, Cell (*map)[FRAME_MAP_COLUMNS])
{
    BattleGfxDrawFrameWith(kind, look_message, map);
}

/*
 * @routine C1:5394 BattleGfxDrawFrameBehind
 * WHAT IT DOES: Draws a window frame that other layers cover.
 */
static void BattleGfxDrawFrameBehind(u8 kind)
{
    BattleGfxDrawFrameWith(kind, look_behind, frame_map);
}

/*
 * @routine C1:539D BattleGfxDrawFrame
 * WHAT IT DOES: Draws a window frame.
 */
static void BattleGfxDrawFrame(u8 kind)
{
    BattleGfxDrawFrameWith(kind, look_usual, frame_map);
}

/*
 * @routine C1:5370 BattleGfxSendFrameMap
 * WHAT IT DOES: Puts the map with the window frames into one of its places in the layers' maps.
 */
static void BattleGfxSendFrameMap(TileMap *map, u8 column, u8 row)
{
    battle_map_put(map, column, (u8)(WINDOW_ROWS + row), FRAME_MAP_COLUMNS, PAGE_ROWS, frame_map[0]);
}

/* Keeps a copy of the map being drawn. */
static void keep_map(ReadyMap as)
{
    for (unsigned row = 0; row < PAGE_ROWS; row++) {
        for (unsigned column = 0; column < FRAME_MAP_COLUMNS; column++) {
            ready_maps[as][row][column] = frame_map[row][column];
        }
    }
}

/*
 * @routine C1:5242 BattleGfxKeepReadyMaps
 * WHAT IT DOES: Makes the three ready maps that the command window is swapped with.
 * HOW: Each is drawn over the one before: the two main frames cover what does not belong to it.
 */
static void BattleGfxKeepReadyMaps(void)
{
    keep_map(READY_MAP_USUAL);
    BattleGfxDrawFrame(FRAME_ENEMIES);
    BattleGfxDrawFrame(FRAME_PARTY);
    BattleGfxDrawFrame(FRAME_COMMANDS_CONTROL);
    keep_map(READY_MAP_CONTROL);
    BattleGfxDrawFrame(FRAME_ENEMIES);
    BattleGfxDrawFrame(FRAME_PARTY);
    BattleGfxDrawFrame(FRAME_COMMANDS_SHORT);
    keep_map(READY_MAP_SHORT);
}

/*
 * @routine C1:530A BattleGfxDrawReelRow
 * WHAT IT DOES: Draws one row of the background of the three reels.
 * HOW: Four tiles that follow each other, the same behind each reel; the reels are five cells apart.
 */
static void BattleGfxDrawReelRow(u8 row, u8 first_tile, bool upside_down)
{
    enum { REELS_AT = 9, REELS_APART = 5, REEL_WIDTH = 4 };

    for (unsigned reel = 0; reel < REELS; reel++) {
        for (unsigned i = 0; i < REEL_WIDTH; i++) {
            Cell cell = look_usual;

            cell.tile = (u16)(cell.tile + first_tile + i);
            cell.vflip = upside_down;
            frame_map[row][REELS_AT + reel * REELS_APART + i] = cell;
        }
    }
}

/*
 * @routine C1:5332 BattleGfxDrawReelFrames
 * WHAT IT DOES: Draws the background of the three reels, six rows. The last two are the first two upside down.
 */
static void BattleGfxDrawReelFrames(void)
{
    BattleGfxDrawReelRow(1, 0x68, false);
    BattleGfxDrawReelRow(2, 0x78, false);
    BattleGfxDrawReelRow(3, 0x6C, false);
    BattleGfxDrawReelRow(4, 0x7C, false);
    BattleGfxDrawReelRow(5, 0x78, true);
    BattleGfxDrawReelRow(6, 0x68, true);
}

/*
 * @routine C1:5299 BattleGfxDrawWindowFrames
 * WHAT IT DOES: Draws the frames of all windows at the start of a battle and puts them where the windows find them.
 * HOW: Draws in one map and puts it into the layers' maps each time another frame is in it, so the later ones hold the
 * earlier frames too where nothing covers them.
 */
void BattleGfxDrawWindowFrames(void)
{
    enum { SECOND_PAGE = 32 };          /* column: the map's right half */

    BattleGfxClearFrameMap();
    BattleGfxDrawFrame(FRAME_ENEMIES);
    BattleGfxDrawFrame(FRAME_PARTY);
    BattleGfxSendFrameMap(&battle_map_2, 0, 0);
    BattleGfxDrawFrame(FRAME_COMMANDS);
    BattleGfxKeepReadyMaps();
    BattleGfxSendFrameMap(&battle_map_2, 0, 10);
    BattleGfxDrawFrame(FRAME_REELS);
    BattleGfxDrawReelFrames();
    BattleGfxSendFrameMap(&battle_map_2, SECOND_PAGE, 16);
    BattleGfxDrawFrame(FRAME_LIST);
    BattleGfxSendFrameMap(&battle_map_2, 0, 24);
    BattleGfxDrawFrame(FRAME_MAGIC);
    BattleGfxDrawFrameBehind(FRAME_BESIDE_MAGIC);
    BattleGfxSendFrameMap(&battle_map_2, SECOND_PAGE, 0);
    BattleGfxDrawFrame(FRAME_HANDS);
    BattleGfxSendFrameMap(&battle_map_2, SECOND_PAGE, 8);
    BattleGfxDrawFrame(FRAME_COST);
    BattleGfxSendFrameMap(&battle_map_2, SECOND_PAGE, 24);
    BattleGfxClearFrameMap();
    BattleGfxDrawFrame(FRAME_SIDE_WORD);
    BattleGfxSendFrameMap(&battle_map_1, 0, 0);
    BattleGfxClearFrameMap();
    BattleGfxDrawFrame(FRAME_SWORDTECH);
    BattleGfxSendFrameMap(&battle_map_1, 0, 8);
}

/* Has one of the ready maps go to where the command window shows its frame, a row a frame. */
void window_ready_map_ask(ReadyMap map)
{
    enum { COMMAND_FRAME_ROW = WINDOW_ROWS + 10 };

    ready_map_send = (WindowSend){
        .cells = ready_maps[map][0], .map = &battle_map_2, .row = COMMAND_FRAME_ROW, .rows_left = WINDOW_SEND_ROWS
    };
}

/* The ready maps are empty until BattleGfxDrawWindowFrames has drawn them. */
void window_frames_start(void)
{
    BattleGfxClearFrameMap();
    for (unsigned map = 0; map < READY_MAPS; map++) {
        keep_map((ReadyMap)map);
    }
}
