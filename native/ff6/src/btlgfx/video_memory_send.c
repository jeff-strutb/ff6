/* video_memory_send.c: the battle's tiles and maps, and changing them, at once or a piece in each frame. */
#include "btlgfx/btlgfx_party.h"

enum { SPRITES_OWN_TILES = 512 };       /* those of the sprites that battle_tiles has too */

static TileSet battle_tiles = TILES(16, BATTLE_TILES);          /* layers 1 and 2 */
static TileSet battle_letters = TILES(4, BATTLE_LETTERS);       /* layer 3 */
TileSet battle_sprite_tiles = TILES(16, 4 * SPRITES_OWN_TILES);

TileMap battle_map_1 = MAP(64, 64);
TileMap battle_map_2 = SCENE_MAP(64, 64, GROUND_PALETTES);
TileMap battle_map_3 = MAP(64, 64);

TileSet battle_plane_tiles = TILES(256, 256);
TileMap battle_plane_map = MAP(128, 128);

/* What of the battle's tiles from `first` on the sprites show too. */
static void sprite_tiles_follow(u16 first, u16 count)
{
    enum { END = TILES_SPRITES + SPRITES_OWN_TILES };
    u16 from = first < TILES_SPRITES ? TILES_SPRITES : first;
    u16 end = first + count > END ? END : (u16)(first + count);

    if (from < end) {
        tiles_write(&battle_sprite_tiles, from - TILES_SPRITES, tile_at(&battle_tiles, from), end - from);
    }
}

/*
 * @routine C1:1A2B BattleGfxSendToVideo
 * WHAT IT DOES: Puts tiles among those of layers 1 and 2 and of the sprites, at once.
 */
void battle_tiles_write(u16 first, const Tile *tiles, u16 count)
{
    tiles_write(&battle_tiles, first, tiles, count);
    sprite_tiles_follow(first, count);
}

/*
 * @routine C1:1946 BattleGfxClearVideoMemory
 * WHAT IT DOES: Clears some of them.
 */
void battle_tiles_clear(u16 first, u16 count)
{
    tiles_clear(&battle_tiles, first, count);
    sprite_tiles_follow(first, count);
}

void battle_letters_write(u16 first, const Tile *tiles, u16 count)
{
    tiles_write(&battle_letters, first, tiles, count);
}

void battle_letters_clear(u16 first, u16 count)
{
    tiles_clear(&battle_letters, first, count);
}

/* One cell. The picture's rows of layers 1 and 3 repeat after 32 columns. */
static void put_cell(TileMap *map, u8 column, u8 row, Cell cell)
{
    map_put(map, column, row, cell);
    if (map != &battle_map_2 && row < WINDOW_ROWS) {
        map_put(map, column ^ SCREEN_COLUMNS, row, cell);
    }
}

/*
 * @routine C1:1A51 BattleGfxSendHalfRows
 * WHAT IT DOES: Puts a block of cells into a map, row by row.
 */
void battle_map_put(TileMap *map, u8 column, u8 row, u8 width, u8 height, const Cell *cells)
{
    for (u8 down = 0; down < height; down++) {
        for (u8 across = 0; across < width; across++) {
            put_cell(map, column + across, row + down, *cells++);
        }
    }
}

/*
 * @routine C1:192F BattleGfxFillMap
 * WHAT IT DOES: Fills a block of a map with one cell.
 */
void battle_map_fill(TileMap *map, u8 column, u8 row, u8 width, u8 height, Cell cell)
{
    for (u8 down = 0; down < height; down++) {
        for (u8 across = 0; across < width; across++) {
            put_cell(map, column + across, row + down, cell);
        }
    }
}

/*
 * @routine C1:17A5 BattleGfxFillMapTile1EE
 * @routine C1:1916 BattleGfxFillMapTile0EE
 * @routine C1:191F BattleGfxFillMapTile2EE
 * WHAT IT DOES: Empties a block of a map.
 */
void battle_map_empty(TileMap *map, u8 column, u8 row, u8 width, u8 height)
{
    battle_map_fill(map, column, row, width, height,
                    (Cell){ .tile = map == &battle_map_3 ? EMPTY_LETTER : TILE_EMPTY });
}

/* What has been written is seen for a frame before the next piece follows. */
enum { NEXT_PIECE, PIECE_SHOWN };

/*
 * @routine C1:198D BattleGfxSendInPieces
 * @routine C1:1989 BattleGfxSendInPiecesFar
 * @routine C1:196F BattleGfxSendWaitingPiece
 * WHAT IT DOES: Changes many tiles while the battle goes on, 32 in a frame.
 */
Flow BattleGfxSendTiles(u16 first, const Tile *tiles, u16 count)
{
    enum { PIECE = 32 };
    struct { u16 done; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        if (step->at == NEXT_PIECE) {
            u16 left = count - k->done;

            if (left == 0) {
                return flow_done();
            }
            left = left < PIECE ? left : PIECE;
            battle_tiles_write(first + k->done, tiles + k->done, left);
            k->done += left;
            step->at = PIECE_SHOWN;
        }
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = NEXT_PIECE;
    }
}

/* The same with letters, 64 in a frame. */
Flow BattleGfxSendLetters(u16 first, const Tile *tiles, u16 count)
{
    enum { PIECE = 64 };
    struct { u16 done; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        if (step->at == NEXT_PIECE) {
            u16 left = count - k->done;

            if (left == 0) {
                return flow_done();
            }
            left = left < PIECE ? left : PIECE;
            battle_letters_write(first + k->done, tiles + k->done, left);
            k->done += left;
            step->at = PIECE_SHOWN;
        }
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = NEXT_PIECE;
    }
}

/* The same with a block of cells, as many whole rows in a frame as 512 cells are. */
Flow BattleGfxSendCells(TileMap *map, u8 column, u8 row, u8 width, u8 height, const Cell *cells)
{
    enum { PIECE = 512 };
    struct { u8 rows_done; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        if (step->at == NEXT_PIECE) {
            u16 left = height - k->rows_done;
            u16 most = PIECE / width;

            if (left == 0) {
                return flow_done();
            }
            left = left < most ? left : most;
            battle_map_put(map, column, row + k->rows_done, width, (u8)left, cells + k->rows_done * width);
            k->rows_done += (u8)left;
            step->at = PIECE_SHOWN;
        }
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = NEXT_PIECE;
    }
}

/* The tiles and maps as a battle finds them: empty, and shown by the layers and the sprites. */
void video_memory_start(void)
{
    enum { SMALL_DOTS = 16, LARGE_DOTS = 32 };

    battle_tiles_clear(0, BATTLE_TILES);
    battle_letters_clear(0, BATTLE_LETTERS);
    tiles_clear(&battle_sprite_tiles, 0, battle_sprite_tiles.count);
    battle_map_empty(&battle_map_1, 0, PICTURE_ROWS, 64, 64);
    battle_map_empty(&battle_map_2, 0, PICTURE_ROWS, 64, 64);
    battle_map_empty(&battle_map_3, 0, PICTURE_ROWS, 64, 64);
    tiles_clear(&battle_plane_tiles, 0, battle_plane_tiles.count);
    map_fill(&battle_plane_map, 0, 0, battle_plane_map.width, battle_plane_map.height, (Cell){ 0 });

    picture.layer[LAYER_1].tiles = &battle_tiles;
    picture.layer[LAYER_1].map = &battle_map_1;
    picture.layer[LAYER_2].tiles = &battle_tiles;
    picture.layer[LAYER_2].map = &battle_map_2;
    picture.layer[LAYER_3].tiles = &battle_letters;
    picture.layer[LAYER_3].map = &battle_map_3;
    picture.mode7.tiles = &battle_plane_tiles;
    picture.mode7.map = &battle_plane_map;
    picture.sprite_tiles = &battle_sprite_tiles;
    picture.sprite_small = SMALL_DOTS;
    picture.sprite_large = LARGE_DOTS;
}
