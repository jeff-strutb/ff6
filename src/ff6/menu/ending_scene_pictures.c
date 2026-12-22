/* The pictures and maps of the ending's cast scenes, and the part of a map that moves. */
#include "ff6.h"

/* Work RAM that packed blocks come out in. */
enum { UNPACKED = 0x7EC000 };

/* The bank of the packed pictures. */
enum { PICTURE_BANK = VER(0xC4, 0xCE) };

/* Sends a block to video memory as it is. */
static void send_block(u32 from, u16 bytes, u16 to)
{
    wr16(menu_scratch_address_1, PTR(from));
    wr8(menu_scratch_bank_1, BANK(from));
    wr16(menu_scratch_address_2, bytes);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
    EndingSendWords(to);
}

/* Copies a block of a scene's map to the first layer's map: `width` bytes by `rows`. */
static void place_map(u16 width, u16 rows, u16 from, u16 to)
{
    wr16(menu_scratch_byte_1, width);
    wr16(menu_scratch_byte_3, rows);
    EndingMapCopyBlock(from, to);
}

/* Starts the task for the part of the map that moves, with a list of map pieces in bank $C2. */
static void start_map_pieces(u32 list)
{
    u16 task = EndingMapPiecesStart();

    wr16(menu_task_animation + task, PTR(list));
    wr8(menu_task_animation_bank + task, BANK(list));
}

/*
 * @routine C3:ED7F EndingMapPiecesStrago
 * WHAT IT DOES: Starts the moving part of the map for Strago's scene.
 * HOW: The task and its list of pieces.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapPiecesStrago(void)
{
    start_map_pieces(VER(0xC28B72, 0xC28B62));
}

/*
 * @routine C3:ED94 EndingMapPiecesStillScene
 * WHAT IT DOES: Starts the moving part of the map in the scene that begins at rest.
 * HOW: The task and its list of pieces.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapPiecesStillScene(void)
{
    start_map_pieces(VER(0xC28B63, 0xC28B53));
}

/*
 * @routine C3:EDA9 EndingMapPiecesTitleScene
 * WHAT IT DOES: Starts the moving part of the map in the scene with the title.
 * HOW: The task and its list of pieces.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapPiecesTitleScene(void)
{
    start_map_pieces(VER(0xC28B45, 0xC28B35));
}

/*
 * @routine C3:EDBE EndingMapPiecesStart
 * WHAT IT DOES: Starts the task that changes a part of the first layer's map.
 * HOW: Clears the order for the other list at $99 and the number added to the map at $60; a task
 * in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingMapPiecesStart(void)
{
    wr8(menu_screen_value_1, 0);
    wr16(menu_portrait_slots, 0);
    return MenuTaskStart(1, at_EndingMapPiecesTask).x;
}

/*
 * @routine C3:EDCD EndingMapCopyBlock
 * WHAT IT DOES: Copies a block of a map from bank $7F into a map in bank $7E.
 * HOW: Rows of $40 bytes in both; the word at $60 is added to every cell.
 * WAITS: no.
 * Entry: X is the source, Y where the block goes; its width in bytes at $E0, its rows at $E2. Exit:
 * nothing.
 */
void EndingMapCopyBlock(u16 x, u16 y)
{
    enum { ROW_BYTES = 0x40 };
    u16 row;

    wr16(menu_scratch_address_1, x);
    wr8(menu_scratch_bank_1, 0x7F);
    wr16(menu_scratch_address_2, y);
    wr8(menu_scratch_bank_2, 0x7E);
    row = rd16(zero_word);
    do {
        u16 at = 0;

        do {
            u16 cell = rd16(rd24(menu_scratch_address_1) + at);

            cell = (u16)(cell + rd16(menu_portrait_slots));
            wr16(rd24(menu_scratch_address_2) + at, cell);
            at = (u16)(at + 2);
        } while (at != rd16(menu_scratch_byte_1));
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + ROW_BYTES));
        wr16(menu_scratch_address_2, (u16)(rd16(menu_scratch_address_2) + ROW_BYTES));
        row++;
    } while (row != rd16(menu_scratch_byte_3));
}

/*
 * @routine C3:EE04 EndingMapPiecesTask
 * WHAT IT DOES: Task: a part of the first layer's map that changes from picture to picture.
 * HOW: Jump table of three states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingMapPiecesTask(u16 a)
{
    return EndingMapPiecesStateTable(a);
}

/*
 * @routine C3:EE0E EndingMapPiecesBegin
 * WHAT IT DOES: First state: starts the list of pieces.
 * HOW: Next state; the first piece is copied a frame later.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMapPiecesBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    (void)MenuPicturesBegin(task);
    return true;
}

/*
 * @routine C3:EE18 EndingMapPiecesWatch
 * WHAT IT DOES: Second state: runs the list until the scene orders the other one.
 * HOW: The order is a value at $99.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMapPiecesWatch(void)
{
    if (rd8(menu_screen_value_1) != 0) {
        return EndingMapPiecesOther();
    }
    return EndingMapPiecesRun();
}

/*
 * @routine C3:EE1C EndingMapPiecesRun
 * WHAT IT DOES: Third state: moves the list on by a frame and copies the piece it is at.
 * HOW: The entry names four words in the list's bank: width in bytes, rows, source in bank $7F
 * and place in bank $7E. The task's slot is taken with 8 bits for a while, which is all it has.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMapPiecesRun(void)
{
    u8 task, entry;
    u16 at, from, to;

    (void)MenuPicturesStep();
    task = LO(rd16(menu_task_slot));
    entry = rd8(menu_task_animation_step + task);
    wr16(menu_scratch_address_1, rd16(rd24(menu_scratch_address_2) + entry));
    wr8(menu_scratch_bank_1, rd8(menu_task_animation_bank + task));
    at = rd16(zero_word);
    wr16(menu_scratch_byte_1, rd16(rd24(menu_scratch_address_1) + at));
    at = (u16)(at + 2);
    wr16(menu_scratch_byte_3, rd16(rd24(menu_scratch_address_1) + at));
    at = (u16)(at + 2);
    from = rd16(rd24(menu_scratch_address_1) + at);
    at = (u16)(at + 2);
    to = rd16(rd24(menu_scratch_address_1) + at);
    EndingMapCopyBlock(from, to);
    return true;
}

/*
 * @routine C3:EE59 EndingMapPiecesOther
 * WHAT IT DOES: Changes to the other list of pieces, as the scene ordered.
 * HOW: Clears the order, goes to the third state, which no longer looks for one, and runs it.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the third state.
 */
bool EndingMapPiecesOther(void)
{
    enum { OTHER_LIST = VER(0xC28B54, 0xC28B44) };
    u16 task;

    wr8(menu_screen_value_1, 0);
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_state + task);
    wr16(menu_task_animation + task, PTR(OTHER_LIST));
    wr8(menu_task_animation_bank + task, BANK(OTHER_LIST));
    (void)MenuPicturesBegin(task);
    return EndingMapPiecesRun();
}

/*
 * @routine C3:EE74 EndingSceneLetters
 * WHAT IT DOES: Unpacks the letters of the names and sends them to video memory for the sprites.
 * HOW: Tiles of 2 bits a dot, made wider on the way, to $7000.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneLetters(void)
{
    enum { PACKED = VER(0xBA00, 0xB500) };

    EndingUnpack(PICTURE_BANK, PACKED);
    wr16(menu_scratch_address_1, PTR(UNPACKED));
    wr8(menu_scratch_bank_1, BANK(UNPACKED));
    wr16(menu_scratch_address_2, 0x0900);
    EndingSendTilesWidened(0x7000);
}

/*
 * @routine C3:EE90 EndingSceneSharedPictures
 * WHAT IT DOES: Unpacks and sends the tiles and maps that all cast scenes share.
 * HOW: The block's first map goes twice into work RAM, to $7E:3849 for the first layer and to
 * $7E:4049; three pieces of tiles go to $3000, $4000 and $5000, and the map at $7F:0448 to
 * $1000. The maps of the scenes' own parts stay in bank $7F.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneSharedPictures(void)
{
    enum { PACKED = VER(0xC008, 0xBB08), FIRST_MAP = 0x7E3849, SECOND_MAP = 0x7E4049 };

    EndingUnpack(PICTURE_BANK, PACKED);
    wr16(menu_scratch_address_2, PTR(FIRST_MAP));
    wr8(menu_scratch_bank_2, BANK(FIRST_MAP));
    EndingSceneMapCopy();
    wr16(menu_scratch_address_2, PTR(SECOND_MAP));
    wr8(menu_scratch_bank_2, BANK(SECOND_MAP));
    EndingSceneMapCopy();
    send_block(UNPACKED, 0x1F60, 0x3000);
    send_block(0x7EDF60, 0x0B40, 0x4000);
    send_block(0x7EEAA0, 0x0E00, 0x5000);
    send_block(0x7F0448, 0x0780, 0x1000);
}

/*
 * @routine C3:EF10 EndingSceneMapCopy
 * WHAT IT DOES: Copies the unpacked map, 30 rows, to a map in work RAM.
 * HOW: Sets the source and the size for the common copy.
 * WAITS: no.
 * Entry: where it goes at $EB. Exit: nothing.
 */
void EndingSceneMapCopy(void)
{
    enum { MAP = 0x7EF8A0, MAP_BYTES = 0x0780 };

    wr16(menu_scratch_address_1, PTR(MAP));
    wr8(menu_scratch_bank_1, BANK(MAP));
    wr16(menu_scratch_address_3, MAP_BYTES);
    EndingCopyWords();
}

/*
 * @routine C3:EF21 EndingSceneMapsToSend
 * WHAT IT DOES: Sets the two maps that the vertical blank sends from now on.
 * HOW: The third layer's from $7E:7849 to $1800, $0800 bytes, and the first layer's from $7E:3849
 * to $0000, $1000 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneMapsToSend(void)
{
    enum { LETTERS_MAP = 0x7E7849, PICTURE_MAP = 0x7E3849 };

    wr16(menu_send_second_to, 0x1800);
    wr16(menu_send_second_from, PTR(LETTERS_MAP));
    wr8(menu_send_second_from + 2, BANK(LETTERS_MAP));
    wr16(menu_send_second_size, 0x0800);
    wr16(menu_send_first_to, 0x0000);
    wr16(menu_send_first_from, PTR(PICTURE_MAP));
    wr8(menu_send_first_from + 2, BANK(PICTURE_MAP));
    wr16(menu_send_first_size, 0x1000);
}

/*
 * @routine C3:EF48 EndingShadowPictures
 * WHAT IT DOES: Unpacks and sends the figures of Shadow's scene.
 * HOW: Tiles to $6000, where the sprites have theirs.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingShadowPictures(void)
{
    enum { PACKED = VER(0xF477, 0xEF77) };

    EndingUnpack(PICTURE_BANK, PACKED);
    send_block(UNPACKED, 0x0380, 0x6000);
}

/*
 * @routine C3:EF68 EndingCyanPictures
 * WHAT IT DOES: Puts the pictures of Cyan's scene in place.
 * HOW: The common figures, and 19 by 2 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingCyanPictures(void)
{
    EndingCommonFigures();
    place_map(0x26, 2, 0x03E0, 0x3BA1);
}

/*
 * @routine C3:EF7E EndingEdgarPictures
 * WHAT IT DOES: Puts the pictures of Edgar and Sabin's scene in place.
 * HOW: The second set of figures, to $6000.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingEdgarPictures(void)
{
    EndingSecondFiguresUnpack();
    EndingSendWords(0x6000);
}

/*
 * @routine C3:EF87 EndingSecondFiguresUnpack
 * WHAT IT DOES: Unpacks the second set of figures and makes them ready to be sent.
 * HOW: $0800 bytes, with nothing added to a word.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the pointer at $E7, the size at $EB, 0 at $ED.
 */
void EndingSecondFiguresUnpack(void)
{
    enum { PACKED = 0xD99D4B };

    EndingUnpack(BANK(PACKED), PTR(PACKED));
    wr16(menu_scratch_address_1, PTR(UNPACKED));
    wr8(menu_scratch_bank_1, BANK(UNPACKED));
    wr16(menu_scratch_address_2, 0x0800);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
}

/*
 * @routine C3:EFA2 EndingMogPictures
 * WHAT IT DOES: Puts the pictures of Mog's scene in place.
 * HOW: The common figures, and 7 by 8 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingMogPictures(void)
{
    EndingCommonFigures();
    place_map(0x0E, 8, 0x0020, 0x3A77);
}

/*
 * @routine C3:EFB8 EndingGogoPictures
 * WHAT IT DOES: Puts the pictures of Gogo's scene in place.
 * HOW: The common figures, and 14 by 9 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGogoPictures(void)
{
    EndingCommonFigures();
    place_map(0x1C, 9, 0x002E, 0x3A2D);
}

/*
 * @routine C3:EFCE EndingGauPictures
 * WHAT IT DOES: Puts the pictures of Gau's scene in place.
 * HOW: A few figures of its own, and 6 by 7 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGauPictures(void)
{
    EndingGauFigures();
    place_map(0x0C, 7, 0x004A, 0x3AB7);
}

/*
 * @routine C3:EFE4 EndingTerraPictures
 * WHAT IT DOES: Puts the pictures of Terra's scene in place.
 * HOW: The common figures, and 7 by 5 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingTerraPictures(void)
{
    EndingCommonFigures();
    place_map(0x0E, 5, 0x0220, 0x3B35);
}

/*
 * @routine C3:EFFA EndingLockePictures
 * WHAT IT DOES: Puts the picture of Locke and Celes' scene in place.
 * HOW: 12 by 6 cells of the scenes' map; there are no figures.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLockePictures(void)
{
    place_map(0x18, 6, 0x0274, 0x3B69);
}

/*
 * @routine C3:F00D EndingRelmPictures
 * WHAT IT DOES: Puts the pictures of Relm's scene in place.
 * HOW: The common figures, and 10 by 2 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingRelmPictures(void)
{
    EndingCommonFigures();
    place_map(0x14, 2, 0x0360, 0x3BF3);
}

/*
 * @routine C3:F023 EndingStragoPictures
 * WHAT IT DOES: Puts the picture of Strago's scene in place; two scenes with no cast member use it
 * too.
 * HOW: 14 by 6 cells of the scenes' map; there are no figures.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingStragoPictures(void)
{
    place_map(0x1C, 6, 0x0BC8, 0x3AD9);
}

/*
 * @routine C3:F036 EndingCommonFigures
 * WHAT IT DOES: Unpacks and sends the figures that most cast scenes take theirs from.
 * HOW: Tiles to $6000, where the sprites have theirs.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingCommonFigures(void)
{
    enum { PACKED = VER(0xF6FB, 0xF1FB) };

    EndingUnpack(PICTURE_BANK, PACKED);
    send_block(UNPACKED, 0x0DF0, 0x6000);
}

/*
 * @routine C3:F056 EndingGauFigures
 * WHAT IT DOES: Unpacks and sends the figures of Gau's scene.
 * HOW: Twelve tiles of 2 bits a dot, made wider on the way to $6000.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGauFigures(void)
{
    enum { PACKED = 0xD9A4E5 };

    EndingUnpack(BANK(PACKED), PTR(PACKED));
    wr16(menu_scratch_address_1, PTR(UNPACKED));
    wr8(menu_scratch_bank_1, BANK(UNPACKED));
    wr16(menu_scratch_address_2, 0x00C0);
    EndingSendTilesWidened(0x6000);
}

/*
 * @routine C3:F072 EndingUmaroPictures
 * WHAT IT DOES: Puts the pictures of Umaro's scene in place.
 * HOW: The common figures to $6000, the second set to $6800, and 5 by 5 cells of the scenes' map.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingUmaroPictures(void)
{
    EndingCommonFigures();
    EndingSecondFiguresUnpack();
    EndingSendWords(0x6800);
    place_map(0x0A, 5, 0x0056, 0x3B37);
}
