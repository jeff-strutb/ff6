/* save_memory.c: whether there are saved games at all, and the values a game starts with before one is loaded. */
#include "menu/menu_core.h"
#include "menu/menu_shops.h"

u8 save_cursor_place;

/*
 * @routine C3:7023 MenuCheckSaveMemory
 * @routine C3:704B MenuClearSaveMemory
 * WHAT IT DOES: Says whether a game was ever saved; if not, what is kept beside the saved games begins at 0.
 */
bool MenuCheckSaveMemory(void)
{
    if (saved_games_any()) {
        return true;
    }
    saved_random_start = 0;
    saved_last_place = 0;
    return false;
}

/*
 * @routine C3:7068 MenuForgetCursors
 * WHAT IT DOES: Puts the hand's places that the menu remembers back to the beginning: the first line everywhere, but
 * the second among the kinds of skill.
 */
void MenuForgetCursors(void)
{
    hands_kept = (HandsKept){ .main = { 0, 0 } };
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        hands_kept.skills[member].row = 1;
    }
}

/*
 * @routine C3:709B MenuStartingValues
 * WHAT IT DOES: Gives settings, gold, steps, play time and the count of saves the values that a new game begins with.
 */
void MenuStartingValues(void)
{
    enum { WHITE = 0x7FFF, MIDDLE_SPEED = 2 };

    MenuForgetCursors();
    game.settings = (Settings){
        .battle_speed = MIDDLE_SPEED, .wait_mode = true, .message_speed = MIDDLE_SPEED,
        .button_layout = { 1, 2, 3, 4, 5, 6, 6 },
        .text_colour = WHITE
    };
    MenuWindowColoursFromRom();
    game.times_saved = 0;
    game.money = 0;
    game.steps = 0;
    MenuPlayTimeClear();
}
