/* The message window's state: cleared for a new map, a message chosen, and its frame by frame round. */
#include "ff6.h"

enum { MESSAGE_BANK = 0xCD, NEW_CHARACTER = 0x80 };
/* What $D3 says about the key that the text waits for. */
enum { KEY_NONE = 0, KEY_PRESS = 1 };

/* The place on the screen of the answer that is chosen. */
static u16 answer_place(void)
{
    u8 answer = rd8(dialog_answer);

    return rd16(choice_cells + (u8)(answer << 1));
}

/* Lets the player go through the answers; one step to each press. */
static void choose_answer(void)
{
    u8 answer;

    wr16(dialog_send_cell, answer_place());
    if (!(rd8(pad_high) & 0x0F)) {
        wr8(answer_key_held, 0);
    } else {
        if (rd8(answer_key_held) != 0) {
            return;
        }
        if (rd8(pad_high) & 0x0A) { /* up or left */
            answer = (u8)(rd8(dialog_answer) - 1);
            if (!(answer & 0x80)) {
                wr8(dialog_answer, answer);
                wr8(answer_key_held, 1);
            }
        } else if (rd8(pad_high) & 0x05) { /* down or right */
            answer = (u8)(rd8(dialog_answer) + 1);
            if (answer != rd8(choice_count)) {
                wr8(dialog_answer, answer);
                wr8(answer_key_held, 1);
            }
        }
    }
    FieldChoiceMakeCursor();
    wr16(choice_cursor_cell, answer_place());
    inc8(choice_cursor_ready);
}

/*
 * @routine C0:7F64 DialogReset
 * WHAT IT DOES: Puts the message window's state to its start for a new map.
 * HOW: Clears the waits, the answers and the text place (CD:0000), sets the right edge to
 * $E0, clears $80 bytes of letters at $7E:9003 through the work RAM port, then prepares
 * the letters' place in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void DialogReset(void)
{
    u16 zero;
    int left;

    wr8(dialog_state, 0);
    wr8(dialog_send_ready, 0);
    wr8(dialog_clear_step, 0);
    wr8(dialog_key_wait, 0);
    wr8(dialog_script, 0);
    wr8(dialog_script + 1, 0);
    wr8(dialog_script + 2, MESSAGE_BANK);
    wr8(answer_key_held, 0);
    wr8(dialog_answer, 0);
    wr8(choice_count, 0);
    wr8(choice_cursor_ready, 0);
    wr8(dialog_message, 0);
    wr8(dialog_message + 1, 0);
    wr8(dialog_expand_at, NEW_CHARACTER);
    zero = rd16(zero_word);
    wr16(dialog_cell, zero);
    wr16(dialog_send_cell, zero);
    wr16(dialog_pause, zero);
    wr16(dialog_wait_limit, zero);
    wr16(dialog_unused_word, 0x0700);
    wr8(dialog_pen, 4);
    wr8(dialog_word_width, 0);
    wr8(dialog_right_edge, 0xE0);
    wr16(WMADDL, 0x9003);
    wr8(WMADDH, 0x7E);
    for (left = 0x80; left != 0; left--) {
        wr8(WMDATA, 0);
    }
    FieldDialogClearStrip();
    FieldDialogClearVram();
}

/*
 * @routine C0:7FBF DialogOpenMessage
 * WHAT IT DOES: Finds the text of the message whose number is at $D0 and starts it.
 * HOW: A table of words at CC:E602 has each message's offset. The word before it, at
 * CC:E600, is the first message that lies in bank CE; those under it are in CD. The text
 * place goes to $C9, and $0568 is set to 1 to have the window's round begin.
 * WAITS: no.
 * Entry: nothing. Exit: A is 1.
 */
u16 DialogOpenMessage(void)
{
    u16 number;

    wr8(dialog_script + 2, MESSAGE_BANK);
    number = rd16(dialog_message);
    wr16(dialog_script, rd16(message_offsets + (u16)(number << 1)));
    number = rd16(dialog_message);
    if (number >= rd16(message_second_bank_first)) {
        inc8(dialog_script + 2);
    }
    wr8(dialog_state, 1);
    return 1;
}

/*
 * @routine C0:814C DialogUpdate
 * WHAT IT DOES: The message window's part of each frame: the text's colour, the map name's
 * time, the text's waits, the choice of an answer, and the next letter.
 * HOW: The text colour from $1D55 goes into both copies of the colours. When the
 * map name's count at $0567 runs out its window is closed. With a text under way ($0568),
 * a plain wait at $0569 holds everything. A wait at $056B with its top bit set runs down
 * to $8000 and then drops the wait for a key. While $D3 is set the text waits for the A
 * button: first until it is up, then until it is down; with two or more answers the
 * direction buttons move the hand meanwhile. When none of that holds the next letter is
 * drawn, or, if the top bit of $0568 says that the text is over, that is noted at $BA.
 * WAITS: no; every wait is a count or a look at the buttons, once a frame.
 * Entry: nothing. Exit: A; after a letter in the US version it is 0 here, and only the
 * high byte, which is 0 in the original too, matters to anybody.
 */
u16 DialogUpdate(void)
{
    u8 state, value;
    u16 wait, colour;

    colour = rd16(zero_word);
    wr16(background_colours_kept + 4, colour);
    wr16(background_colours + 4, colour);
    colour = rd16(text_colour_chosen);
    wr16(background_colours_kept + 2, colour);
    wr16(background_colours + 2, colour);
    wr16(background_colours_kept + 6, colour);
    wr16(background_colours + 6, colour);

    value = rd8(map_name_clock);
    if (value != 0 && dec8(map_name_clock) == 0) {
        (void)MapNameCloseWindow(value);
    }

    state = rd8(dialog_state);
    if (state == 0) {
        return 0;
    }
    wait = rd16(dialog_pause);
    if (wait != 0) {
        wr16(dialog_pause, (u16)(wait - 1));
        return state;
    }
    wait = rd16(dialog_wait_limit);
    if (wait != 0) {
        wait &= 0x7FFF;
        if (wait == rd16(zero_word)) {
            wr8(dialog_wait_limit + 1, 0);
            wr8(dialog_key_wait, KEY_NONE);
            wr8(choice_count, 0);
        } else {
            wait = rd16(dialog_wait_limit);
            wr16(dialog_wait_limit, (u16)(wait - 1));
        }
    }

    if (rd8(dialog_key_wait) != KEY_NONE) {
        if (rd8(choice_count) >= 2) {
            choose_answer();
        }
        if (rd8(dialog_key_wait) != KEY_PRESS) {
            value = rd8(pad_pressed_low);
            if (!(value & 0x80)) {
                dec8(dialog_key_wait);
            }
        } else {
            value = rd8(pad_pressed_low);
            if (value & 0x80) {
                dec8(dialog_key_wait);
                wr8(choice_count, 0);
                wr8(dialog_wait_limit + 1, 0);
            }
        }
        return value;
    }

    value = rd8(dialog_clear_step);
    if (value != 0) {
        dec8(dialog_clear_step);
        return value;
    }
    state = rd8(dialog_state);
    if (!(state & 0x80)) {
#if JP
        return FieldDialogStep(state);
#else
        FieldDialogWrapAndStep(state);
        return 0;
#endif
    }
    wr8(dialog_window_state, state);
    wr8(dialog_state, 0);
    return state;
}
