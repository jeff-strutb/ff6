/* The menu's variables before anything is on the screen. */
#include "ff6.h"

/*
 * @routine D4:CA00 MenuPartyListClear
 * WHAT IT DOES: Empties the menu's list of the party, before it is filled again.
 * HOW: The four place bytes at $75 become 0, the four addresses of members' records at $6D take the zero word
 * at $00, and the four character numbers at $69 become $FF, which means nobody.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPartyListClear(void)
{
    enum { NOBODY = 0xFF };
    u16 zero;

    wr8(menu_party_flags, 0);
    wr8(menu_party_flags + 1, 0);
    wr8(menu_party_flags + 2, 0);
    wr8(menu_party_flags + 3, 0);
    zero = rd16(zero_word);
    wr16(menu_member_records, zero);
    wr16(menu_member_records + 2, zero);
    wr16(menu_member_records + 4, zero);
    wr16(menu_member_records + 6, zero);
    wr8(menu_party_members, NOBODY);
    wr8(menu_party_members + 1, NOBODY);
    wr8(menu_party_members + 2, NOBODY);
    wr8(menu_party_members + 3, NOBODY);
}

/*
 * @routine D4:CDF3 MenuVariablesClear
 * WHAT IT DOES: Gives the menu's variables the values they start with.
 * HOW: Nearly all become 0: the mode 7 matrix at $BB to $C1 and its centre at $B7, the buttons, the line by
 * line channels at $43, the step of the menu loop, the portraits' slots. The hands beside the four party
 * members go to line $FF, below the picture. Of the two maps sent at each vertical blank, the first is the
 * $1000 bytes at $7E:7849 for layer 3's map at $4000 in video memory; the second has $1000 bytes for $0000,
 * and only the bank of its source is set here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuVariablesClear(void)
{
    enum {
        HAND_BELOW_PICTURE = 0xFF,
        MAP_BYTES = 0x1000,
        LAYER3_MAP = 0x4000,
        LAYER3_MAP_SOURCE = 0x7E7849
    };

    wr16(ground_matrix_a, 0);
    wr16(ground_matrix_b, 0);
    wr16(ground_matrix_c, 0);
    wr16(ground_matrix_d, 0);
    wr16(ending_ground_centre_x, 0);
    wr16(ending_ground_centre_y, 0);
    wr16(menu_buttons_held, 0);
    wr16(menu_buttons_new, 0);
    wr16(menu_buttons_before, 0);
    wr16(menu_buttons_repeating, 0);
    wr16(menu_page_slide_moved, 0);
    wr16(menu_task_routine, 0);

    wr8(menu_table_channels, 0);
    wr8(menu_step, 0);
    wr8(menu_main_choice, 0);
    wr8(menu_shared_flag_2, 0);
    wr8(menu_mosaic, 0);
    wr8(menu_chosen_number, 0);
    wr8(menu_text_attribute, 0);
    wr8(menu_portrait_slots, 0);
    wr8(menu_portrait_slots + 1, 0);
    wr8(menu_portrait_slots + 2, 0);
    wr8(menu_portrait_slots + 3, 0);
    wr8(menu_hands_shown, 0);
    wr8(menu_saved_place, 0);
    wr8(menu_sound_this_frame, 0);

    wr8(menu_all_hands_places + 1, HAND_BELOW_PICTURE);
    wr8(menu_all_hands_places + 3, HAND_BELOW_PICTURE);
    wr8(menu_all_hands_places + 5, HAND_BELOW_PICTURE);
    wr8(menu_all_hands_places + 7, HAND_BELOW_PICTURE);
    wr8(menu_mode_flags, 0x05);

    wr16(menu_send_second_to, 0);
    wr16(menu_send_first_to, LAYER3_MAP);
    wr16(menu_send_first_from, PTR(LAYER3_MAP_SOURCE));
    wr8(menu_send_first_from + 2, BANK(LAYER3_MAP_SOURCE));
    wr8(menu_send_second_from + 2, 0x7E);
    wr16(menu_send_first_size, MAP_BYTES);
    wr16(menu_send_second_size, MAP_BYTES);
    wr8(menu_letter_width, 0x0C);
}
