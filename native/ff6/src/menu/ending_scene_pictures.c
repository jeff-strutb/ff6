/*
 * ending_scene_pictures.c: the pictures and maps of the ending's cast scenes,
 * and the part of a map that moves.
 */
#include <string.h>

#include "menu/ending_scenes.h"

enum { SCREEN = 32 };                   /* cells of a map's row on the screen */

TileSet ending_scene_tiles = TILES(16, 0x270);
bool ending_map_pieces_other;

/* Puts one of the scenes' own parts, which lies at `from_x` and `from_y` among them, into layer 1. */
static void place_part(u32 from_x, u32 from_y, u32 width, u32 height, u32 x, u32 y)
{
    TileMap *map = &menu_maps[LAYER_1];

    for (u32 row = 0; row < height; row++) {
        memcpy(map_at(map, x, y + row), &ending_part_cells[from_y + row][from_x], width * sizeof(Cell));
    }
    map_changed(map, y, height);
}

/* The part that moves, as it stands at a moment. */
static void place_piece(unsigned piece)
{
    enum { X = 8, Y = 10 };
    TileMap *map = &menu_maps[LAYER_1];

    for (u32 row = 0; row < ENDING_PIECE_HEIGHT; row++) {
        memcpy(map_at(map, X, Y + row), ending_pieces[piece][row], sizeof ending_pieces[piece][row]);
    }
    map_changed(map, Y, ENDING_PIECE_HEIGHT);
}

/*
 * @routine C3:EE04 EndingMapPiecesTask
 * @routine C3:EE0E EndingMapPiecesBegin
 * @routine C3:EE18 EndingMapPiecesWatch
 * @routine C3:EE1C EndingMapPiecesRun
 * @routine C3:EE59 EndingMapPiecesOther
 * WHAT IT DOES: Task: a part of the first layer's map that changes from picture to picture, from a frame after it
 * starts. When the scene sets ending_map_pieces_other, it goes over to the other list, for good.
 */
static bool EndingMapPiecesTask(MenuTask *task)
{
    enum { BEGINS, WATCHES, RESTS };

    if (task->state == BEGINS) {
        task->state = WATCHES;
        MenuPicturesBegin(task);
        return true;
    }
    if (task->state == WATCHES && ending_map_pieces_other) {
        ending_map_pieces_other = false;
        task->state = RESTS;
        task->list = PIECES_OTHER;
        MenuPicturesBegin(task);
    }
    MenuPicturesStep(task);
    place_piece(ending_map_lists.frames[ending_map_lists.lists[task->list] + task->frame].picture);
    return true;
}

/*
 * @routine C3:EDBE EndingMapPiecesStart
 * WHAT IT DOES: Starts that task.
 */
static void EndingMapPiecesStart(u16 list)
{
    MenuTask *task = MenuTaskStart(TASKS_HANDS, EndingMapPiecesTask);

    task->pictures = &ending_map_lists;
    task->list = list;
    ending_map_pieces_other = false;
}

/*
 * @routine C3:ED7F EndingMapPiecesStrago
 * WHAT IT DOES: Starts the moving part of the map for Strago's scene.
 */
void EndingMapPiecesStrago(void)
{
    EndingMapPiecesStart(PIECES_STRAGO);
}

/*
 * @routine C3:ED94 EndingMapPiecesStillScene
 * WHAT IT DOES: Starts the moving part of the map in the scene that begins at rest.
 */
void EndingMapPiecesStillScene(void)
{
    EndingMapPiecesStart(PIECES_STILL_SCENE);
}

/*
 * @routine C3:EDA9 EndingMapPiecesTitleScene
 * WHAT IT DOES: Starts the moving part of the map in the scene with the title.
 */
void EndingMapPiecesTitleScene(void)
{
    EndingMapPiecesStart(PIECES_TITLE_SCENE);
}

/*
 * @routine C3:EE74 EndingSceneLetters
 * WHAT IT DOES: Puts the letters of the names among the sprites.
 */
void EndingSceneLetters(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_LETTERS, ending_letter_art, ENDING_NAME_TILES);
}

/* Rows of a whole screen's cells into a map, from its top. */
static void place_screen(TileMap *map, u32 x, const Cell cells[][SCREEN])
{
    for (u32 row = 0; row < ENDING_FLAT_ROWS; row++) {
        memcpy(map_at(map, x, row), cells[row], SCREEN * sizeof(Cell));
    }
    map_changed(map, 0, ENDING_FLAT_ROWS);
}

/* What lies behind is the light on the table. It falls aslant: the same cell is in every row one column further left. So
   it goes on beside the screen, up to where it is darkest. */
static Cell cell_of_light(int row, int column)
{
    enum { LAST_ROW = ENDING_FLAT_ROWS - 1, LAST_COLUMN = SCREEN - 1 };
    int slant = row + column;

    if (column < 0) {
        return ending_behind_cells[slant < 0 ? 0 : slant][0];
    }
    return ending_behind_cells[LAST_ROW][slant - LAST_ROW > LAST_COLUMN ? LAST_COLUMN : slant - LAST_ROW];
}

/*
 * @routine C3:EE90 EndingSceneSharedPictures
 * @routine C3:EF10 EndingSceneMapCopy
 * WHAT IT DOES: Puts up the tiles and maps that all cast scenes share: layer 1 has its picture twice side by side, and
 * layer 2 what lies behind it, which goes on at both sides.
 */
void EndingSceneSharedPictures(void)
{
    enum { SECOND_RUN = 0x100, THIRD_RUN = 0x200, BEFORE_THIRD = ENDING_FLAT_FIRST + ENDING_FLAT_SECOND };

    place_screen(&menu_maps[LAYER_1], 0, ending_flat_cells);
    place_screen(&menu_maps[LAYER_1], SCREEN, ending_flat_cells);
    place_screen(&menu_maps[LAYER_2], 0, ending_behind_cells);
    for (int row = 0; row < ENDING_FLAT_ROWS; row++) {
        for (int beside = 0; beside < SCREEN / 2; beside++) {
            map_put(&menu_maps[LAYER_2], (u32)(SCREEN + beside), (u32)row, cell_of_light(row, SCREEN + beside));
            map_put(&menu_maps[LAYER_2], (u32)(2 * SCREEN - 1 - beside), (u32)row, cell_of_light(row, -1 - beside));
        }
    }

    tiles_clear(&ending_scene_tiles, 0, ending_scene_tiles.count);
    tiles_write(&ending_scene_tiles, 0, ending_flat_art, ENDING_FLAT_FIRST);
    tiles_write(&ending_scene_tiles, SECOND_RUN, &ending_flat_art[ENDING_FLAT_FIRST], ENDING_FLAT_SECOND);
    tiles_write(&ending_scene_tiles, THIRD_RUN, &ending_flat_art[BEFORE_THIRD], ENDING_FLAT_TILES - BEFORE_THIRD);
}

/*
 * @routine C3:EF48 EndingShadowPictures
 * WHAT IT DOES: Puts up the figures of Shadow's scene.
 */
void EndingShadowPictures(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_FIGURES, ending_shadow_figures, SHADOW_FIGURE_TILES);
}

/*
 * @routine C3:EF68 EndingCyanPictures
 * WHAT IT DOES: Puts up the pictures of Cyan's scene.
 */
void EndingCyanPictures(void)
{
    EndingCommonFigures();
    place_part(0, 15, 19, 2, 12, 13);
}

/*
 * @routine C3:EF7E EndingEdgarPictures
 * WHAT IT DOES: Puts up the pictures of Edgar and Sabin's scene: the second set of figures, in the first one's place.
 */
void EndingEdgarPictures(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_FIGURES, ending_second_figures, SECOND_FIGURE_TILES);
}

/*
 * @routine C3:EFA2 EndingMogPictures
 * WHAT IT DOES: Puts up the pictures of Mog's scene.
 */
void EndingMogPictures(void)
{
    EndingCommonFigures();
    place_part(0, 0, 7, 8, 23, 8);
}

/*
 * @routine C3:EFB8 EndingGogoPictures
 * WHAT IT DOES: Puts up the pictures of Gogo's scene.
 */
void EndingGogoPictures(void)
{
    EndingCommonFigures();
    place_part(7, 0, 14, 9, 18, 7);
}

/*
 * @routine C3:EFCE EndingGauPictures
 * @routine C3:F056 EndingGauFigures
 * WHAT IT DOES: Puts up the pictures of Gau's scene, with a few figures of its own.
 */
void EndingGauPictures(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_FIGURES, ending_gau_figures, GAU_FIGURE_TILES);
    place_part(21, 0, 6, 7, 23, 9);
}

/*
 * @routine C3:EFE4 EndingTerraPictures
 * WHAT IT DOES: Puts up the pictures of Terra's scene.
 */
void EndingTerraPictures(void)
{
    EndingCommonFigures();
    place_part(0, 8, 7, 5, 22, 11);
}

/*
 * @routine C3:EFFA EndingLockePictures
 * WHAT IT DOES: Puts up the picture of Locke and Celes' scene; there are no figures.
 */
void EndingLockePictures(void)
{
    place_part(10, 9, 12, 6, 16, 12);
}

/*
 * @routine C3:F00D EndingRelmPictures
 * WHAT IT DOES: Puts up the pictures of Relm's scene.
 */
void EndingRelmPictures(void)
{
    EndingCommonFigures();
    place_part(0, 13, 10, 2, 21, 14);
}

/*
 * @routine C3:F023 EndingStragoPictures
 * WHAT IT DOES: Puts up the picture of Strago's scene, the part that moves as it stands at rest; two scenes with no
 * cast member use it too. There are no figures.
 */
void EndingStragoPictures(void)
{
    place_piece(0);
}

/*
 * @routine C3:F036 EndingCommonFigures
 * WHAT IT DOES: Puts up the figures that most cast scenes take theirs from.
 */
void EndingCommonFigures(void)
{
    tiles_write(&menu_sprites, ENDING_SPRITES_FIGURES, ending_common_figures, COMMON_FIGURE_TILES);
}

/*
 * @routine C3:F072 EndingUmaroPictures
 * WHAT IT DOES: Puts up the pictures of Umaro's scene, with both sets of figures.
 */
void EndingUmaroPictures(void)
{
    EndingCommonFigures();
    tiles_write(&menu_sprites, ENDING_SPRITES_SECOND, ending_second_figures, SECOND_FIGURE_TILES);
    place_part(27, 0, 5, 5, 23, 11);
}
