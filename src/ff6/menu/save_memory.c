/* The cartridge RAM's mark, and the values that a game starts with before one is loaded. */
#include "ff6.h"

/* The word that says that the game has written the cartridge RAM. */
enum { SAVE_MARK = 0xE41B };

/*
 * @routine C3:7023 MenuCheckSaveMemory
 * WHAT IT DOES: Says whether the cartridge RAM carries the game's mark, and clears it if not.
 * HOW: The mark stands four times at $30:7FF8; one good one is enough.
 * WAITS: no.
 * Entry: nothing. Exit: carry set if the mark is there.
 */
bool MenuCheckSaveMemory(void)
{
    if (rd16(save_memory_mark) == SAVE_MARK || rd16(save_memory_mark + 2) == SAVE_MARK
        || rd16(save_memory_mark + 4) == SAVE_MARK || rd16(save_memory_mark + 6) == SAVE_MARK) {
        return true;
    }
    MenuClearSaveMemory();
    return false;
}

/*
 * @routine C3:704B MenuClearSaveMemory
 * WHAT IT DOES: Clears all 8 KB of the cartridge RAM.
 * HOW: Word by word from $30:6000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearSaveMemory(void)
{
    enum { SAVE_BYTES = 0x2000 };
    u16 at;

    for (at = 0; at != SAVE_BYTES; at = (u16)(at + 2)) {
        wr16(saved_games + at, 0);
    }
}

/*
 * @routine C3:7068 MenuForgetCursors
 * WHAT IT DOES: Puts the cursor places that the menu remembers back to the beginning.
 * HOW: Clears $022B to $0249; then the second byte of the four words from $0236 on, the row
 * for each party member, becomes 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuForgetCursors(void)
{
    enum { BYTES = 0x1F };
    u16 at;

    for (at = 0; at != BYTES; at++) {
        wr8(menu_main_hand_place + at, 0);
    }
    wr8(menu_member_hand_place + 1, 1);
    wr8(menu_member_hand_place + 3, 1);
    wr8(menu_member_hand_place + 5, 1);
    wr8(menu_member_hand_place + 7, 1);
}

/*
 * @routine C3:7083 MenuMarkSaveMemory
 * WHAT IT DOES: Marks the cartridge RAM as written by the game.
 * HOW: The word $E41B four times at $30:7FF8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMarkSaveMemory(void)
{
    wr16(save_memory_mark, SAVE_MARK);
    wr16(save_memory_mark + 2, SAVE_MARK);
    wr16(save_memory_mark + 4, SAVE_MARK);
    wr16(save_memory_mark + 6, SAVE_MARK);
}

/*
 * @routine C3:709B MenuStartingValues
 * WHAT IT DOES: Gives settings, gold, steps, play time and the count of saves the values that a
 * new game begins with.
 * HOW: Text is white, the buttons at $1D50 are laid out 1 2 3 4 5 6 0 6 (one half byte each),
 * settings byte $1D4D is $2A, gold and steps are 0, and the window colours come from ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartingValues(void)
{
    enum { WHITE = 0x7FFF, USUAL_SETTINGS = 0x2A };

    MenuForgetCursors();
    wr16(text_colour_chosen, WHITE);
    wr8(config_button_layout, 0x12);
    wr8(config_button_layout + 1, 0x34);
    wr8(config_button_layout + 2, 0x56);
    wr8(config_button_layout + 3, 0x06);
    wr8(config_battle, USUAL_SETTINGS);
    wr16(times_saved, 0);
    wr8(config_other, 0);
    wr8(config_display, 0);
    wr8(second_pad_members, 0);
    wr16(saved_play_time, 0);
    wr8(saved_play_seconds, 0);
    wr16(party_money, 0);
    wr8(party_money + 2, 0);
    wr16(party_steps, 0);
    wr8(party_steps + 2, 0);
    wr16(play_time_hours, 0);
    wr16(play_time_seconds, 0);
    MenuWindowColoursFromRom();
}
