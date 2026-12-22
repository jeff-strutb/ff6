/* Drawing the cutscene tasks' pictures: lists of pictures over time, and pictures made of sprites. */
#include "ff6.h"

/*
 * A list entry is the address of a picture and a byte with the frames it stays. In place of
 * the frames, HOLD keeps the picture for good and AGAIN starts the list over.
 */
enum { HOLD = 0xFE, AGAIN = 0xFF, ENTRY_FRAMES = 2, ENTRY_BYTES = 3 };

/* Marks a task has at $3A01. */
enum { TASK_WITH_LAYER = 0x01, TASK_MIRRORED = 0x02 };

/*
 * @routine F0:755F CutscenePicturesBegin
 * WHAT IT DOES: Starts a task's list of pictures from its first one.
 * HOW: The list's address goes to $EB, the first entry's frames to the task's counter at $3B01.
 * WAITS: no.
 * Entry: X is the task's slot, with the list set at $3500. Exit: nothing.
 */
void CutscenePicturesBegin(u16 x)
{
    wr8(cutscene_task_list_place + x, 0);
    wr16(cutscene_target, rd16(cutscene_task_list + x));
    wr8(task_list_frames + x, rd8(AT(0x7E, rd16(cutscene_target)) + ENTRY_FRAMES));
}

/*
 * @routine F0:758D CutsceneTaskDraw
 * WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
 * HOW: The two halves, one after the other. Come to with a 16-bit A it does the same, for the first half
 * leaves A 8 bits wide.
 * WAITS: no.
 * Entry: the task at $1D. Exit: nothing.
 */
void CutsceneTaskDraw(void)
{
    CutscenePictureDraw(CutscenePicturesStep());
}

void CutsceneTaskDraw_a16(void)
{
    CutscenePictureDraw(CutscenePicturesStep());
}

/* Moves the list at $EB on by a frame for a task; hands back its slot. */
static u16 step_list(u16 task)
{
    for (;;) {
        u8 frames = rd8(task_list_frames + task);

        if (frames == HOLD) {
            break;
        }
        if (frames == AGAIN) {
            wr8(cutscene_task_list_place + task, 0);
        } else if (rd8(task_list_frames + task) != 0) {
            (void)dec8(task_list_frames + task);
            break;
        } else {
            wr8(cutscene_task_list_place + task, (u8)(rd8(cutscene_task_list_place + task) + ENTRY_BYTES));
        }
        task = CutscenePicturesFrames(LO(task));
    }
    return task;
}

/*
 * @routine F0:7593 CutscenePicturesStep
 * WHAT IT DOES: Moves a task's list of pictures on by a frame.
 * HOW: The counter at $3B01 is the frames left. $FE holds the picture for good, $FF is the end of the
 * list and starts it again, 0 takes the next entry, three bytes on; anything else counts down.
 * WAITS: no.
 * Entry: the task at $1D. Exit: X is the task's slot; the list's address at $EB.
 */
u8 CutscenePicturesStep(void)
{
    u16 task = rd16(cutscene_task_now);

    wr16(cutscene_target, rd16(cutscene_task_list + task));
    return LO(step_list(task));
}

/*
 * @routine F0:75CA CutscenePicturesFrames
 * WHAT IT DOES: Loads a task's frame counter from the entry its list is at.
 * HOW: The entry's third byte goes to $3B01.
 * WAITS: no.
 * Entry: X is the task's slot, the list's address at $EB. Exit: X again, its high byte 0.
 */
u16 CutscenePicturesFrames(u8 x)
{
    u8 at = (u8)(rd8(cutscene_task_list_place + x) + ENTRY_FRAMES);

    wr8(task_list_frames + x, rd8(AT(0x7E, rd16(cutscene_target)) + at));
    return x;
}

/* Puts a word into the sprite list. */
static void put_sprite_word(u16 word)
{
    wr16(AT(0x7E, rd16(cutscene_sprite_next)), word);
    (void)inc16(cutscene_sprite_next);
    (void)inc16(cutscene_sprite_next);
}

/* Adds the sprites of the picture at place `entry` of the list at $EB to the frame's sprite list. */
static void draw_picture(u16 task, u8 entry)
{
    u16 at;
    u8 pieces;

    wr16(cutscene_source, rd16(AT(0x7E, rd16(cutscene_target)) + entry));
    at = rd16(zero_word);
    if (rd8(cutscene_sprites_left) == 0) {
        return;
    }
    pieces = rd8(AT(0x7E, rd16(cutscene_source)) + at);
    wr8(cutscene_pieces_left, pieces);
    if (pieces == 0) {
        return;
    }
    at = (u16)(at + 1);
    do {
        u8 piece_x = rd8(AT(0x7E, rd16(cutscene_source)) + at);

        wr8(cutscene_scratch_1, piece_x);
        if ((piece_x & 0x80) != 0) {
            u8 bits = rd8(cutscene_size_bits + rd8(cutscene_sprite_bits_turn));

            bits = (u8)(bits + rd8(cutscene_sprite_bits));
            wr8(cutscene_sprite_bits, bits);
            wr8(AT(0x7E, rd16(cutscene_sprite_bits_next)), bits);
            task = rd16(cutscene_task_now);
        } else {
            u8 bits = rd8(cutscene_sprite_bits);

            wr8(AT(0x7E, rd16(cutscene_sprite_bits_next)), bits);
        }
        clear8(cutscene_scratch_1, 0x80);
        if ((rd8(cutscene_task_state + 1 + task) & TASK_WITH_LAYER) != 0) {
            u16 place;

            wr8(cutscene_scratch_1 + 1, 0);
            place = rd16(cutscene_scratch_1);
            wr16(cutscene_scratch_1, (u16)(place - rd16(cutscene_layer1_scroll_x)));
        }
        at = CutscenePiecePlace(task, at);
        if ((dec8(cutscene_sprite_bits_turn) & 0x80) != 0) {
            wr8(cutscene_sprite_bits_turn, 3);
            wr8(cutscene_sprite_bits, 0);
            (void)inc16(cutscene_sprite_bits_next);
        }
        put_sprite_word(rd16(cutscene_scratch_1));
        put_sprite_word(rd16(cutscene_scratch_2));
        if (dec8(cutscene_sprites_left) == 0) {
            return;
        }
    } while (dec8(cutscene_pieces_left) != 0);
}

/*
 * @routine F0:75DA CutscenePictureDraw
 * WHAT IT DOES: Adds the sprites of a task's present picture to the frame's sprite list.
 * HOW: A picture is a byte with the number of its pieces and four bytes for each: x, whose top bit
 * means a large sprite, y, tile and attributes. The size bit comes from the four bytes at F0:768B,
 * counted down at $23, and gathers at $24 with those of its group. If bit 0 of the task's mark at $3A01 is
 * set, the first layer's scroll is taken off x. Ends early when no sprite is free. Come to with a
 * 16-bit A it reads the place in the list as a word, of which only the low byte counts.
 * WAITS: no.
 * Entry: X is the task's slot, the list's address at $EB. Exit: nothing.
 */
void CutscenePictureDraw(u8 x)
{
    draw_picture(x, rd8(cutscene_task_list_place + x));
}

void CutscenePictureDraw_a16(u8 x)
{
    draw_picture(x, LO(rd16(cutscene_task_list_place + x)));
}

/*
 * @routine F0:765D CutscenePiecePlace
 * WHAT IT DOES: Works out one sprite of a picture: its place on the screen, tile and attributes.
 * HOW: Adds the task's place in whole dots ($3301, $3401) to the piece's. Bit 1 of the mark at $3A01 sets
 * the sideways turn of the piece, whose place stays as it is. The byte at $3C00 is added to
 * the attributes, for another palette.
 * WAITS: no.
 * Entry: X is the task's slot, Y the piece's place in the picture at $E7, its x at $E0. Exit: the next
 * piece's place; the sprite at $E0 to $E3.
 */
u16 CutscenePiecePlace(u16 x, u16 y)
{
    enum { TURNED = 0x40 };
    u8 value = rd8(cutscene_scratch_1);

    wr8(cutscene_scratch_1, (u8)(value + rd8(cutscene_task_x + 1 + x)));
    y = (u16)(y + 1);
    value = rd8(AT(0x7E, rd16(cutscene_source)) + y);
    wr8(cutscene_scratch_1 + 1, (u8)(value + rd8(cutscene_task_y + 1 + x)));
    y = (u16)(y + 1);
    wr8(cutscene_scratch_2, rd8(AT(0x7E, rd16(cutscene_source)) + y));
    y = (u16)(y + 1);
    if ((rd8(cutscene_task_state + 1 + x) & TASK_MIRRORED) != 0) {
        value = rd8(AT(0x7E, rd16(cutscene_source)) + y) | TURNED;
    } else {
        value = rd8(AT(0x7E, rd16(cutscene_source)) + y);
    }
    wr8(cutscene_scratch_3, (u8)(value + rd8(cutscene_task_look + x)));
    return (u16)(y + 1);
}

/*
 * @routine F0:768B CutsceneSizeBitsAsCode
 * WHAT IT DOES: Nothing in the game: these are the four bytes $80 $20 $08 $02 that CutscenePictureDraw
 * reads as size bits. Read as code, the first two are a jump.
 * HOW: The jump leads to the dead routine at F0:76AD.
 * WAITS: no.
 * Entry: as CutscenePicturesStepOld. Exit: nothing.
 */
void CutsceneSizeBitsAsCode(u8 a, u16 x)
{
    CutscenePicturesStepOld(a, x);
}

/*
 * @routine F0:768F CutsceneSpritesHideRest
 * WHAT IT DOES: Hides the sprites that no task used this frame.
 * HOW: From the end of the list down, as many as are left at $21, to x 1, y $E0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSpritesHideRest(void)
{
    enum { LAST_SPRITE = 0x01FC, HIDDEN_PLACE = 0xE001 };
    u16 left = rd16(cutscene_sprites_left);
    u16 at = LAST_SPRITE;

    while (left != 0) {
        wr16(cutscene_sprites + at, HIDDEN_PLACE);
        at = (u16)(at - 4);
        left--;
    }
}

/*
 * @routine F0:76A4 CutscenePicturesStepOldDoor
 * WHAT IT DOES: A second copy of CutscenePicturesStep, which nothing calls.
 * HOW: Loads the task's slot and its list's address and runs on into the copy's second part.
 * WAITS: no.
 * Entry: the task at $1D. Exit: nothing.
 */
void CutscenePicturesStepOldDoor(void)
{
    u16 task = rd16(cutscene_task_now);

    (void)rd16(zero_word);
    CutscenePicturesStepOld_a16(rd16(cutscene_task_list + task), task);
}

/*
 * @routine F0:76AD CutscenePicturesStepOld
 * WHAT IT DOES: The second part of the unused copy: moves a task's list of pictures on by a frame.
 * HOW: Stores the list's address at $EB and steps the list. Come to with an 8-bit A it stores the
 * address's low byte alone; with a 16-bit A all of it, which is what the code before it does.
 * WAITS: no.
 * Entry: A is the list's address, X the task's slot. Exit: nothing.
 */
void CutscenePicturesStepOld(u8 a, u16 x)
{
    wr8(cutscene_target, a);
    (void)step_list(x);
}

void CutscenePicturesStepOld_a16(u16 a, u16 x)
{
    wr16(cutscene_target, a);
    (void)step_list(x);
}

/*
 * @routine F0:76DB CutscenePictureTask
 * WHAT IT DOES: The plain task of something that moves and shows its pictures: the title's sprite texts,
 * the march's snowflakes, the flashes along the crack.
 * HOW: Goes to the part for the task's state.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true to go on, false when it is over.
 */
bool CutscenePictureTask(u16 a)
{
    return CutscenePictureStateTable(a);
}

/*
 * @routine F0:76E3 CutscenePictureTaskBegin
 * WHAT IT DOES: The task's first call: starts its pictures, then does the first frame.
 * HOW: Counts the state up and runs on into the next part.
 * WAITS: no.
 * Entry: the task at $1D. Exit: as CutscenePictureTaskRun.
 */
bool CutscenePictureTaskBegin(void)
{
    u16 task = rd16(cutscene_task_now);

    (void)inc8(cutscene_task_state + task);
    CutscenePicturesBegin(task);
    return CutscenePictureTaskRun();
}

/*
 * @routine F0:76EB CutscenePictureTaskRun
 * WHAT IT DOES: Moves the task by its speed and draws it, until all such tasks are told to end.
 * HOW: Places ($3300, $3400) and speeds ($3700, $3800) are in parts of 256 of a dot. Bit 6 of $33 is
 * the sign to end.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true to go on, false when the task is over.
 */
bool CutscenePictureTaskRun(void)
{
    enum { PICTURES_END = 0x40 };
    u16 task;
    u16 place;

    if ((rd8(cutscene_task_signals) & PICTURES_END) != 0) {
        return false;
    }
    task = rd16(cutscene_task_now);
    place = rd16(cutscene_task_x + task);
    wr16(cutscene_task_x + task, (u16)(place + rd16(cutscene_task_speed_x + task)));
    place = rd16(cutscene_task_y + task);
    wr16(cutscene_task_y + task, (u16)(place + rd16(cutscene_task_speed_y + task)));
    CutsceneTaskDraw();
    return true;
}
