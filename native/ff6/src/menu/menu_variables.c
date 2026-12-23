/* menu_variables.c: what the menus share, before anything is on the screen. */
#include "menu/menu_core.h"
#include "system/state.h"

MenuStep menu_step;
MenuStep menu_step_next;
u16 menu_wait_frames;
u8 menu_blank_count;
bool menu_show_first;
MenuShows menu_shows;
u8 menu_hands_shown;
u8 menu_chosen_number;
u8 menu_main_choice;
u8 menu_row_kept;
u8 menu_member_row_kept;
u8 menu_number_kept;
u8 menu_saved_place;
MenuStep menu_step_after_status;
MenuStep menu_step_saved;
MenuStep menu_step_save_left;
u8 menu_next_operand;
MenuMember menu_party[MENU_MEMBERS];
Character *menu_member;
STATE_LINKS(menu_party, character);
STATE_LINK(menu_member);

/*
 * @routine D4:CA00 MenuPartyListClear
 * WHAT IT DOES: Empties the menu's list of the party, before it is filled again.
 */
void MenuPartyListClear(void)
{
    for (unsigned place = 0; place < MENU_MEMBERS; place++) {
        menu_party[place] = (MenuMember){ .character = NULL, .number = NOTHING };
    }
}

/*
 * @routine D4:CDF3 MenuVariablesClear
 * WHAT IT DOES: Gives what the menus and the ending share the values it starts with.
 */
void MenuVariablesClear(void)
{
    enum { NOT_SEEN = 0xFF };

    picture.mode7.a = 0;
    picture.mode7.b = 0;
    picture.mode7.c = 0;
    picture.mode7.d = 0;
    picture.mode7.centre_x = 0;
    picture.mode7.centre_y = 0;
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        picture.layer[layer].mosaic = 0;
    }
    picture_lines_off_all();

    buttons.held = 0;
    buttons.pressed = 0;
    buttons.before = 0;
    buttons.repeating = 0;
    menu_step = STEP_FADE_OUT;
    menu_main_choice = 0;
    menu_chosen_number = 0;
    menu_saved_place = 0;
    menu_hands_shown = 0;
    menu_show_first = false;
    menu_shows = (MenuShows){ .hand = true };
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        menu_portrait_tasks[member] = NULL;
        menu_all_hands[member].y = NOT_SEEN;
    }
    menu_sound_forget();
    menu_pen.width = 12;
}
