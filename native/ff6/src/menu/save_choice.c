/* Choosing a saved game, to save to or to load, and the question that follows. */
#include "menu/ending_scenes.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

/* The answers to the question. */
enum { YES };

/* The party as the game now in `game` has it. */
static void find_party(void)
{
    MenuListParty();
    MenuKeepPartyOrder();
}

/*
 * @routine C3:25DF MenuSaveNow
 * WHAT IT DOES: Saves the game to the chosen place. The game that was set aside comes back first.
 */
static void MenuSaveNow(void)
{
    last_saved_place = menu_saved_place;
    MenuSoundEquip();
    MenuTakeGameBack();
    find_party();
    game.times_saved++;
    MenuSaveGame(menu_saved_place);
    menu_step_next = menu_step_saved;
}

/*
 * @routine C3:2540 MenuStepSaveChoose
 * WHAT IT DOES: The step in which the player picks one of the three saved games to save to. An empty one is saved to
 * at once; a full one is shown and asked about first, with the game being played set aside. B leaves.
 */
void MenuStepSaveChoose(void)
{
    MenuSaveCursorMove();
    menu_saved_place = (u8)(menu_hand.number + 1);
    MenuSavedFiguresDraw();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = menu_step_save_left;
        menu_step = STEP_SAVED_FADE_OUT;
        return;
    }
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    if (saved_game(menu_saved_place) == NULL) {
        MenuSaveNow();
    } else {
        MenuSoundChosen();
        MenuSetGameAside();
        MenuReadGame(menu_saved_place);
        find_party();
        menu_step_next = STEP_SAVE_ASK_OPEN;
    }
    menu_step = STEP_SAVED_FADE_OUT;
}

/*
 * @routine C3:259D MenuStepSaveAsk
 * WHAT IT DOES: The step that asks whether the old saved game may go. Yes saves over it; no, or B, goes back to the
 * saved games, with the hand where it was, and brings the game that was set aside back.
 */
void MenuStepSaveAsk(void)
{
    MenuSaveAskCursorMove();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else if (!(buttons.pressed & BUTTON_A)) {
        return;
    } else if (menu_hand.number == YES) {
        MenuSaveNow();
        menu_step = STEP_FADE_OUT;
        return;
    } else {
        MenuSoundChosen();
    }
    MenuTakeGameBack();
    find_party();
    menu_step_next = STEP_SAVE_OPEN;
    menu_step = STEP_FADE_OUT;
    save_cursor_place = menu_saved_place;
}

/* A new game: the clock begins at 0 and nothing was saved yet. */
static void begin_new_game(void)
{
    MenuSoundChosen();
    MenuPlayTimeClear();
    save_cursor_place = 1;
    last_saved_place = 0;
    menu_request.answer = 0;
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_SAVED_FADE_OUT;
}

/*
 * @routine C3:29C2 MenuStepLoadChoose
 * WHAT IT DOES: The step in which the player picks a new game or one of the three saved ones. A saved one is read in
 * and asked about; an empty one is refused.
 */
void MenuStepLoadChoose(void)
{
    MenuLoadCursorMove();
    menu_saved_place = menu_hand.number;
    MenuSavedFiguresDraw();
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    if (menu_saved_place == 0) {
        begin_new_game();
        return;
    }
    if (saved_game(menu_saved_place) == NULL) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSetGameAside();
    MenuSoundChosen();
    save_cursor_place = menu_saved_place;
    MenuReadGame(menu_saved_place);
    find_party();
    menu_step_next = STEP_LOAD_ASK_OPEN;
    menu_step = STEP_SAVED_FADE_OUT;
}

/*
 * @routine C3:2A21 MenuPlayTimeClear
 * WHAT IT DOES: Sets the play time to 0.
 */
void MenuPlayTimeClear(void)
{
    game.hours = 0;
    game.minutes = 0;
    game.seconds = 0;
    game.frames = 0;
}

/*
 * @routine C3:2A2A MenuStepLoadAsk
 * WHAT IT DOES: The step that asks whether this is the right saved game. Yes goes on with it, and with its clock
 * and timers; no, or B, goes back to the choice.
 */
void MenuStepLoadAsk(void)
{
    MenuSaveAskCursorMove();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        if (!(buttons.pressed & BUTTON_A)) {
            return;
        }
        MenuSoundChosen();
        if (menu_hand.number == YES) {
            menu_clock_from_save(menu_saved_place);
            MenuTimersFromSave(menu_saved_place);
            last_saved_place = menu_saved_place;
            menu_step_next = STEP_LEAVE;
            menu_step = STEP_FADE_OUT;
            return;
        }
    }
    MenuTakeGameBack();
    menu_step_next = STEP_LOAD_OPEN;
    menu_step = STEP_FADE_OUT;
}
