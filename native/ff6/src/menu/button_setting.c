/* The Japanese version's screen where each button gets its job, and the clearing of kept hands. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

#if JP
/* The buttons that have a line, and the jobs there are, numbered from 1. */
enum { BUTTON_LINES = 7, JOBS = 6 };

/*
 * @routine_jp C3:4AF6 MenuButtonsLineFirst
 * @routine_jp C3:4B17 MenuButtonsDrawChosen
 * @routine_jp C3:4B22 MenuButtonsLineSecond
 * @routine_jp C3:4B44 MenuButtonsLineThird
 * @routine_jp C3:4B68 MenuButtonsDrawFourth
 * @routine_jp C3:4B8A MenuButtonsDrawFifth
 * @routine_jp C3:4BAE MenuButtonsDrawSixth
 * @routine_jp C3:4BD0 MenuButtonsDrawSeventh
 * WHAT IT DOES: Draws a button's line: the six jobs, and the one it has in white over them.
 */
void MenuButtonsLine(u8 line)
{
    unsigned jobs = PARTY_TEXT_BUTTONS_JOBS + JOBS * line;

    MenuTextList(&party_texts, jobs, JOBS, LETTERS_3_GREY);
    MenuTextHere(&party_texts, jobs + game.settings.button_layout[line] - 1, LETTERS_WHITE);
}

/*
 * @routine_jp C3:4BF2 MenuButtonsChange
 * @routine_jp C3:4C08 MenuButtonsChangeFirst
 * @routine_jp C3:4C44 MenuButtonsChangeSecond
 * @routine_jp C3:4C74 MenuButtonsChangeThird
 * @routine_jp C3:4CB0 MenuButtonsChangeFourth
 * @routine_jp C3:4CE0 MenuButtonsChangeFifth
 * @routine_jp C3:4D1C MenuButtonsChangeSixth
 * @routine_jp C3:4D4C MenuButtonsChangeSeventh
 * WHAT IT DOES: Changes the job of the button whose line the hand is on: right goes up to 6, left down to 1, and at the
 * end nothing happens.
 */
void MenuButtonsChange(void)
{
    u8 line = menu_hand.number;
    u8 *job = &game.settings.button_layout[line];

    if (buttons.repeating & BUTTON_RIGHT) {
        if (*job == JOBS) {
            return;
        }
        (*job)++;
    } else {
        if (*job == 1) {
            return;
        }
        (*job)--;
    }
    MenuButtonsLine(line);
}

void MenuButtonsTouch(MenuTouched at)
{
    enum { LETTER_DOTS = 8, DOTS_BEFORE = 4 };
    u8 line = menu_hand.number, job = 1;
    const PlacedText *jobs = &party_texts.texts[PARTY_TEXT_BUTTONS_JOBS + JOBS * line];

    while (job < JOBS && at.column >= jobs[job].x * LETTER_DOTS - DOTS_BEFORE) {
        job++;
    }
    if (game.settings.button_layout[line] != job) {
        MenuSoundHand();
        game.settings.button_layout[line] = job;
        MenuButtonsLine(line);
    }
}

/*
 * @routine_jp C3:4D7C MenuButtonsCheck
 * WHAT IT DOES: Tells if every one of the six jobs has a button, without which the screen may not be left.
 */
bool MenuButtonsCheck(void)
{
    for (u8 job = 1; job <= JOBS; job++) {
        unsigned line = 0;

        while (game.settings.button_layout[line] != job) {
            line++;
            if (line == BUTTON_LINES) {
                return false;
            }
        }
    }
    return true;
}
#endif

/*
 * @routine C3:48F7 MenuForgetHands
 * WHAT IT DOES: Forgets where the hand was left in every list of the menu.
 */
void MenuForgetHands(void)
{
    hands_kept = (HandsKept){ 0 };
}
