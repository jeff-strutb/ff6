/* Choosing a saved game, to save to or to load, and the question that follows. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_FADE_OUT = 0x00,
    STEP_SAVE_OPEN = 0x13,
    STEP_SAVE_ASK = 0x15,
    STEP_LOAD_OPEN = 0x20,
    STEP_LOAD_ASK = 0x22,
    STEP_SAVED_FADE_OUT = 0x53,
    STEP_LEAVE = 0xFF
};

enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };

/*
 * @routine C3:2540 MenuStepSaveChoose
 * WHAT IT DOES: Step $14: the player picks one of the three saved games to save to. An empty one
 * is saved to at once; a full one is shown and asked about first. B leaves.
 * HOW: $66 is the number under the hand, from 1. The words at $91 tell which are in use. A full
 * one is read in, with the game being played set aside. Step $53 fades the screen out first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSaveChoose(void)
{
    wr8(menu_saved_place, (u8)(rd8(menu_hand_number) + 1));
    MenuSavedFiguresDraw();
    MenuSaveCursorMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, rd8(menu_step_save_left));
        wr8(menu_step, STEP_SAVED_FADE_OUT);
        return;
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    if (rd16(DP(menu_saved_first_sum, (u8)(rd8(menu_hand_number) << 1))) == 0) {
        wr8(last_saved_place, rd8(menu_saved_place));
        MenuSoundEquip();
        MenuSaveNow();
        wr8(menu_step_next, rd8(menu_screen_value_2));
    } else {
        u8 number;

        MenuSoundChosen();
        MenuSetGameAside();
        number = (u8)(rd8(menu_hand_number) + 1);
        wr8(menu_saved_place, number);
        MenuReadGame(number);
        MenuListParty();
        MenuKeepPartyOrder();
        wr8(menu_step_next, STEP_SAVE_ASK);
    }
    wr8(menu_step, STEP_SAVED_FADE_OUT);
}

/*
 * @routine C3:259D MenuStepSaveAsk
 * WHAT IT DOES: Steps $16 and $1F: "Erasing data. Okay?" Yes saves over the old game; no, or B,
 * goes back to the saved games.
 * HOW: Going back brings the game that was set aside back in, with its party, and notes the
 * number at $0224, where the hand is to stand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSaveAsk(void)
{
    MenuSaveAskCursorMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        if (!(rd8(menu_buttons_new) & BUTTON_A)) {
            return;
        }
        if (rd8(menu_hand_number) == 0) {
            wr8(last_saved_place, rd8(menu_saved_place));
            MenuSoundEquip();
            MenuSaveNow();
            wr8(menu_step_next, rd8(menu_screen_value_2));
            wr8(menu_step, STEP_FADE_OUT);
            return;
        }
        MenuSoundChosen();
    }
    MenuTakeGameBack();
    MenuListParty();
    MenuKeepPartyOrder();
    wr8(menu_step_next, STEP_SAVE_OPEN);
    wr8(menu_step, STEP_FADE_OUT);
    wr8(save_cursor_place, rd8(menu_saved_place));
}

/*
 * @routine C3:25DF MenuSaveNow
 * WHAT IT DOES: Saves the game to the number at $66.
 * HOW: Takes the game that was set aside back, finds its party again, counts the save at $1DC7
 * and writes it out. The US version comes in at the door that masks the number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveNow(void)
{
    MenuTakeGameBack();
    MenuListParty();
    MenuKeepPartyOrder();
    (void)inc16(times_saved);
#if JP
    MenuSaveGame(rd8(menu_saved_place));
#else
    MenuSaveGameMasked(rd8(menu_saved_place));
#endif
}

/*
 * @routine C3:29C2 MenuStepLoadChoose
 * WHAT IT DOES: Step $21: the player picks a new game or one of the three saved ones.
 * HOW: Row 0 is the new game: its play time is cleared, the answer at $0205 is 0 and the menu is
 * left. A saved one that is in use is read in, with its timers, and step $22 asks if it is the
 * right one. An empty one gives the wrong choice sound.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLoadChoose(void)
{
    u8 number;

    wr8(menu_saved_place, rd8(menu_hand_number));
    MenuSavedFiguresDraw();
    MenuLoadCursorMove();
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    number = rd8(menu_hand_number);
    if (number == 0) {
        MenuSoundChosen();
        MenuPlayTimeClear();
        wr8(save_cursor_place, 1);
        wr8(last_saved_place, 0);
        wr8(menu_answer, 0);
        wr8(menu_step_next, STEP_LEAVE);
        wr8(menu_step, STEP_SAVED_FADE_OUT);
        return;
    }
    wr8(menu_saved_place, number);
    if (rd16(DP(menu_saved_first_sum, (u8)((number - 1) << 1))) == 0) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSetGameAside();
    MenuSoundChosen();
    number = rd8(menu_saved_place);
    wr8(save_cursor_place, number);
    MenuReadGame(number);
    MenuListParty();
    MenuKeepPartyOrder();
    MenuTimersFromSave();
    wr8(menu_step_next, STEP_LOAD_ASK);
    wr8(menu_step, STEP_SAVED_FADE_OUT);
}

/*
 * @routine C3:2A21 MenuPlayTimeClear
 * WHAT IT DOES: Sets the play time to 0.
 * HOW: Hours, minutes, seconds and frames from $021B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlayTimeClear(void)
{
    wr16(play_time_hours, 0);
    wr16(play_time_seconds, 0);
}

/*
 * @routine C3:2A2A MenuStepLoadAsk
 * WHAT IT DOES: Step $23: "This data?" Yes goes on with the saved game that was read in; no, or
 * B, goes back to the choice.
 * HOW: Yes takes the play time from the save, notes its number at $021F and leaves the menu,
 * with the answer as it was before. No brings back what was set aside.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLoadAsk(void)
{
    MenuSaveAskCursorMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        if (!(rd8(menu_buttons_new) & BUTTON_A)) {
            return;
        }
        MenuSoundChosen();
        if (rd8(menu_hand_number) == 0) {
            wr16(play_time_hours, rd16(saved_play_time));
            wr8(play_time_seconds, rd8(saved_play_seconds));
            wr8(last_saved_place, rd8(menu_saved_place));
            wr8(menu_step_next, STEP_LEAVE);
            wr8(menu_step, STEP_FADE_OUT);
            return;
        }
    }
    MenuTakeGameBack();
    wr8(menu_step_next, STEP_LOAD_OPEN);
    wr8(menu_step, STEP_FADE_OUT);
}
