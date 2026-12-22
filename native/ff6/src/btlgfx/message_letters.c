/*
 * message_letters.c: letters of battle messages, drawn dot by dot into a picture of one line of text, 256 dots wide and
 * 16 high, which then goes to the letters of layer 3.
 */
#include "btlgfx/btlgfx_targets.h"
#include "data/field_events_tables.h"

#include <string.h>

enum { PICTURE_ROWS_OF_DOTS = 16, PICTURE_COLUMNS_OF_DOTS = 256 };
static Tile message_picture[MESSAGE_TILES];     /* $E33F: two for each column, the upper one first */

static u8 *picture_dot(u16 column, u16 row)
{
    return &message_picture[column / 8 * 2 + row / 8].dots[row % 8][column % 8];
}

/*
 * @routine C1:5DB8 BattleGfxMessageClearPicture
 * WHAT IT DOES: Wipes the picture of a line of message text.
 */
void BattleGfxMessageClearPicture(void)
{
    memset(message_picture, 0, sizeof message_picture);
}

void BattleGfxMessageRollUp(void)
{
    for (u16 column = 0; column < PICTURE_COLUMNS_OF_DOTS; column++) {
        for (u16 row = 0; row < PICTURE_ROWS_OF_DOTS - 1; row++) {
            *picture_dot(column, row) = *picture_dot(column, row + 1);
        }
        *picture_dot(column, PICTURE_ROWS_OF_DOTS - 1) = 0;
    }
}

/* The letter at the pen, with a shadow at its lower right. Both go over what is there without wiping it. */
static void draw_letter(const DialogLetter *letter)
{
    enum { FIRST_ROW = 4, SHADOW = 1, BRIGHT = 3 };

    for (u8 row = 0; row < DIALOG_LETTER_ROWS; row++) {
        for (u8 column = 0; column < DIALOG_LETTER_COLUMNS; column++) {
            u16 across = message_text.width + column;

            if (letter->dots[row][column] == 0) {
                continue;
            }
            if (across < PICTURE_COLUMNS_OF_DOTS) {
                *picture_dot(across, FIRST_ROW + row) |= BRIGHT;
            }
            if (across + 1 < PICTURE_COLUMNS_OF_DOTS) {
                *picture_dot(across + 1, FIRST_ROW + row + 1) |= SHADOW;
            }
        }
    }
}

/*
 * @routine C1:610E BattleGfxMessagePutLetter
 * @routine C1:6111 BattleGfxMessageFindLetter
 * @routine C1:611F BattleGfxMessageDrawLetter
 * @routine_jp C1:60E1 BattleGfxMessageKanji
 * WHAT IT DOES: Draws a letter of the dialogue font into the message's picture at the pen, moves the pen on by its
 * width, and shows it, unless the message is to appear all at once.
 */
Flow BattleGfxMessagePutLetter(u16 letter)
{
    enum { DRAWING, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DRAWING:
        draw_letter(&dialog_font[letter]);
        message_text.width = (u8)(message_text.width + letter_widths[letter]);
        if (message_text.at_once) {
            break;
        }
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:6398 BattleGfxMessageSendPicture
 * @routine C1:5DFF BattleGfxMessageShow
 * WHAT IT DOES: Shows the message as it stands: sends its picture to the letters of layer 3, a frame's work.
 */
Flow BattleGfxMessageSendPicture(void)
{
    return BattleGfxSendLetters(message_text.first_tile, message_picture, MESSAGE_TILES);
}
