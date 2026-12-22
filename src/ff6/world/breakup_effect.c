/* World map effect: the airship shakes and sinks while pieces fly off it. */
#include "ff6.h"

/*
 * What the effect keeps in work RAM:
 *   $B650 picture turn, $B652 frames to the next turn
 *   $B654 place in the ROM bytes that serve as chance, $B656 frames to the next jolt
 *   $B658, $B659 the jolt across and down, -1 to 2
 *   $B65A height in 1/256 dots, $B65C the piece whose turn it is to be drawn first
 *   $B660 five pieces of eight bytes: picture, frames a picture stays, frames left,
 *         speed across (16 bits), place across (16 bits), place down
 */
enum {
    PIECE_SIZE = 8,
    PIECES_END = 5 * PIECE_SIZE,
    PIECE_FIRST_PICTURE = 0x5B,
    PIECE_LAST_PICTURE = 0x5E,
    EFFECT_BREAKUP_RUNNING = 0x11
};

/* Shows the next picture of a piece when it is time. Hands back the picture, 0 for no piece. */
static u8 piece_picture(u16 piece)
{
    u8 picture = rd8(world_picture_records + piece);
    u8 left;

    if (picture == 0) {
        return 0;
    }
    left = (u8)(rd8(world_picture_records + 2 + piece) - 1);
    if (left == 0) {
        picture = (u8)(rd8(world_picture_records + piece) + 1);
        if (picture > PIECE_LAST_PICTURE) {
            picture = 0;
        }
        wr8(world_picture_records + piece, picture);
        left = rd8(world_picture_records + 1 + piece);
    }
    wr8(world_picture_records + 2 + piece, left);
    return rd8(world_picture_records + piece);
}

/* A new piece leaves the airship: pace, speed across and height are taken from ROM bytes. */
static void piece_start(u16 piece)
{
    u16 chance = rd16(world_picture_work + 4);
    u8 pace;

    if (rd8(battle_program_start + chance) < 0x20) {
        return;
    }
    wr8(world_picture_records + piece, PIECE_FIRST_PICTURE);
    pace = (u8)((rd8(world_program_start + chance) & 3) + 1);
    wr8(world_picture_records + 1 + piece, pace);
    wr8(world_picture_records + 2 + piece, pace);

    chance = rd16(world_picture_work + 4);
    wr16(world_scratch_1, rd16(btlgfx_program_start + chance) & 0x01FF);
    wr16(world_picture_records + 3 + piece, (u16)(0x0100 - rd16(world_scratch_1)));
    wr16(world_picture_records + 5 + piece, 0x8400);
    wr8(world_picture_records + 7 + piece, rd8(world_picture_list + 52));
}

/*
 * @routine EE:51C1 WorldBreakupStart
 * WHAT IT DOES: Starts the effect of the shaking airship that loses pieces, and shows its first frame.
 * HOW: Copies the sprite palette at $7E:E1C0 over the one at $7E:E140, sets the effect's counters,
 * empties the first six places for pieces and changes the effect's number to that of the running one
 * ($11). The picture turn at $B650 is left as it is found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldBreakupStart(void)
{
    u16 i;

    for (i = 0; i != 0x20; i = (u16)(i + 2)) {
        wr16(world_sprite_colors + 64 + i, rd16(world_sprite_colors + 192 + i));
    }
    wr16(world_picture_work + 12, 0);
    wr8(world_picture_work + 2, 0x0A);
    wr8(world_picture_work + 8, 0);
    wr8(world_picture_work + 9, 0);
    wr8(world_picture_work + 4, 0);
    wr8(world_picture_work + 6, 0x02);
    wr8(world_picture_work + 11, 0x59);
    for (i = 0; i != 0x30; i = (u16)(i + PIECE_SIZE)) {
        wr8(world_picture_records + i, 0);
    }
    wr8(world_picture_routines, EFFECT_BREAKUP_RUNNING);
    WorldBreakupFrame();
}

/*
 * @routine EE:5211 WorldBreakupStep
 * WHAT IT DOES: The running effect's door in the table of effects.
 * HOW: Saves the flags and the data bank and runs on into the frame's work.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldBreakupStep(void)
{
    WorldBreakupFrame();
}

/*
 * @routine EE:5213 WorldBreakupFrame
 * WHAT IT DOES: One frame of the airship that shakes and sinks: moves it, moves the pieces that fly
 * off, and starts a new piece when there is room and chance has it.
 * HOW: Every third frame the height goes down by 1/8 dot and a new jolt of -1 to 2 dots each way is
 * read from the ROM at C5:0000, which serves as chance; the airship is sprite object 6 at 128 plus
 * the jolt across. Its two pictures change every eight frames. The five pieces go to objects 0 to 4,
 * and each frame another one is written first, so that they take turns at being in front. A piece
 * falls 3 dots a frame and goes through pictures $5B to $5E. The place tried for a new piece is two
 * behind the one now first; by an original slip a first piece of 1 gives place 4 as well, not 3, so
 * place 3 is never filled.
 * WAITS: no.
 * Entry: the effect's work RAM. Exit: nothing.
 */
void WorldBreakupFrame(void)
{
    u8 left = (u8)(rd8(world_picture_work + 6) - 1);
    u8 jolt;
    u16 piece;
    u16 object;
    u16 fresh;

    if (left == 0) {
        u16 chance;

        wr16(world_picture_work + 10, (u16)(rd16(world_picture_work + 10) + 0x0020));
        chance = rd16(world_picture_work + 4);
        wr16(world_picture_work + 4, (u16)(chance + 2));
        wr8(world_picture_work + 8, (u8)((rd8(sound_program_start + chance) & 3) - 1));
        wr8(world_picture_work + 9, (u8)((rd8(sound_program_start + 1 + chance) & 3) - 1));
        left = 3;
    }
    wr8(world_picture_work + 6, left);

    left = (u8)(rd8(world_picture_work + 2) - 1);
    if (left == 0) {
        dec8(world_picture_work);
        left = 8;
    }
    wr8(world_picture_work + 2, left);

    wr8(world_picture_list + 48, (u8)((rd8(world_picture_work) & 1) + 1));
    wr8(world_picture_list + 50, (u8)(rd8(world_picture_work + 8) + 0x80));
    jolt = rd8(world_picture_work + 9);
    wr8(world_picture_list + 52, (u8)(jolt + rd8(world_picture_work + 11)));

    piece = rd8(world_picture_work + 12);
    for (object = 0; object != PIECES_END; object = (u16)(object + 8)) {
        u8 down;
        u16 speed;
        u16 across;

        wr8(world_picture_list + object, piece_picture(piece));
        down = (u8)(rd8(world_picture_records + 7 + piece) + 3);
        wr8(world_picture_records + 7 + piece, down);
        wr8(world_picture_list + 4 + object, down);
        speed = rd16(world_picture_records + 3 + piece);
        across = (u16)(speed + rd16(world_picture_records + 5 + piece));
        wr16(world_picture_records + 5 + piece, across);
        wr8(world_picture_list + 2 + object, HI(across));

        piece = (u16)(piece + PIECE_SIZE);
        if (piece >= PIECES_END) {
            piece = 0;
        }
    }

    piece = (u16)(rd16(world_picture_work + 12) + PIECE_SIZE);
    if (piece >= PIECES_END) {
        piece = 0;
    }
    wr16(world_picture_work + 12, piece);

    fresh = piece >= 2 * PIECE_SIZE ? (u16)(piece - 2 * PIECE_SIZE) : 4 * PIECE_SIZE;
    if (rd8(world_picture_records + fresh) == 0) {
        piece_start(fresh);
    }
}
