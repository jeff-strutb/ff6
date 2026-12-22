/* Reading the pads: the player's own button layout, new presses, and buttons that repeat. */
#include "ff6.h"

enum { SETTING_OWN_LAYOUT = 0x40, SETTING_TWO_PLAYERS = 0x80 };
enum { DIRECTIONS = 0x0F00, ALL_BUTTONS = 0xFFF0 };
enum { A_FIRST_WAIT = 0x20 };

/*
 * @routine C3:A424 MenuPadsSetup
 * WHAT IT DOES: Sets how soon and how fast held buttons repeat, and takes in the button layout.
 * HOW: Any button repeats after 8 frames, then every 3; A alone has its own count, 32 frames
 * first. Bit 6 of $1D54 says that the player has a layout of his own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsSetup(void)
{
    wr8(buttons_first_wait_from, 8);
    wr8(buttons_repeat_wait_from, 3);
    wr8(button_a_repeat_wait, 3);
    wr8(button_a_first_wait, A_FIRST_WAIT);
    if (rd8(config_other) & SETTING_OWN_LAYOUT) {
        MenuPadsOwnLayout();
    } else {
        MenuPadsUsualLayout();
    }
}

/*
 * @routine C3:A445 MenuPadsReadMember
 * WHAT IT DOES: Reads the pad of the player who steers a party member, for the battle.
 * HOW: With the setting for two players, the members whose bit is set in $1D4F are the second
 * pad's. Then new presses, repeats, and the slower repeat of A.
 * WAITS: no.
 * Entry: the member at $0201. Exit: the buttons at $04 to $0D.
 */
void MenuPadsReadMember(void)
{
    u32 pad = JOY1L;

    if (rd8(config_other) & SETTING_TWO_PLAYERS) {
        u16 member = rd8(menu_operand);
        u8 seconds = rd8(second_pad_members);

        if (seconds & rd8(party_member_bits + member)) {
            pad = JOY2L;
        }
    }
    MenuPadsTranslate(rd16(pad));
    MenuPadsRepeat();
    MenuPadsRepeatA();
    MenuPadsRestore();
}

/*
 * @routine C3:A46E MenuPadsRead
 * WHAT IT DOES: Reads the first pad for the menu, with repeats.
 * HOW: New presses, then repeats.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons at $04 to $0D.
 */
void MenuPadsRead(void)
{
    MenuPadsTranslate(rd16(JOY1L));
    MenuPadsRepeat();
    MenuPadsRestore();
}

/*
 * @routine C3:A47A MenuPadsReadPlain
 * WHAT IT DOES: Reads the first pad without repeats, for the field.
 * HOW: New presses only.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons at $04 to $09 and $0C.
 */
void MenuPadsReadPlain(void)
{
    MenuPadsTranslate(rd16(JOY1L));
    MenuPadsRestore();
}

/*
 * @routine C3:A483 MenuPadsTranslate
 * WHAT IT DOES: Turns a pad's buttons into what the player's layout has them do, and finds which
 * are new.
 * HOW: The scratch places it needs are put aside at $0213. The buttons of the last frame, without
 * the pad's mark bits, stay at $E0 for the repeats. New is what is held now and was not then.
 * $04 gets the bare buttons of both pads.
 * WAITS: no.
 * Entry: X is the pad's buttons. Exit: $06 the buttons held, $08 the new ones, $0C those held for
 * the next time.
 */
void MenuPadsTranslate(u16 x)
{
    u16 before, held, first;

    wr16(pads_scratch_kept, rd16(menu_scratch_byte_1));
    wr16(pads_scratch_kept + 2, rd16(menu_scratch_address_1));
    wr16(pads_scratch_kept + 4, rd16(menu_scratch_bank_1));
    wr16(pads_scratch_kept + 6, rd16(menu_scratch_address_2));
    wr16(menu_scratch_address_2, x);
    wr16(menu_scratch_byte_1, rd16(menu_buttons_before) & ALL_BUTTONS);
    MenuPadsLayout();
    before = rd16(menu_buttons_before);
    held = rd16(menu_buttons_held);
    wr16(menu_buttons_new, (u16)(~before & held));
    wr16(menu_buttons_before, rd16(menu_buttons_held));
    first = rd16(JOY1L);
    wr16(pads_bare_buttons, first | rd16(JOY2L));
}

/*
 * @routine C3:A4BD MenuPadsRepeat
 * WHAT IT DOES: Makes held buttons come again and again.
 * HOW: As long as the same buttons are held, $0227 counts the first wait down and then $0228 the
 * time between repeats; when it is over, $0A gets all buttons held. In all other frames $0A gets
 * the new ones. Any change starts both counts again.
 * WAITS: no.
 * Entry: the buttons at $06 and $08, those of the last frame at $E0. Exit: $0A.
 */
void MenuPadsRepeat(void)
{
    u16 held = rd16(menu_buttons_held) & ALL_BUTTONS;

    if (held == rd16(menu_scratch_byte_1)) {
        bool first_wait = rd8(buttons_first_wait) != 0 && dec8(buttons_first_wait) != 0;

        if (!first_wait && dec8(buttons_repeat_wait) == 0) {
            wr8(buttons_repeat_wait, rd8(buttons_repeat_wait_from));
            wr16(menu_buttons_repeating, rd16(menu_buttons_held));
            return;
        }
    } else {
        wr8(buttons_first_wait, rd8(buttons_first_wait_from));
        wr8(buttons_repeat_wait, rd8(buttons_repeat_wait_from));
    }
    wr16(menu_buttons_repeating, rd16(menu_buttons_new));
}

/*
 * @routine C3:A4F6 MenuPadsRepeatA
 * WHAT IT DOES: Gives A its own slower repeat, and lets X, L and R come only once.
 * HOW: While A is held $0225 counts 32 frames and $0226 the time between repeats; when that is over
 * A is added to $0A, whose low byte then stays as the common repeat made it. In all other frames
 * the low byte of $0A is that of the new buttons.
 * WAITS: no.
 * Entry: the buttons at $06 and $08. Exit: $0A.
 */
void MenuPadsRepeatA(void)
{
    enum { BUTTON_A = 0x80 };

    if (rd8(menu_buttons_held) & BUTTON_A) {
        bool first_wait = rd8(button_a_first_wait) != 0 && dec8(button_a_first_wait) != 0;

        if (!first_wait && dec8(button_a_repeat_wait) == 0) {
            wr8(button_a_repeat_wait, rd8(buttons_repeat_wait_from));
            set8(menu_buttons_repeating, BUTTON_A);
            return;
        }
    } else {
        wr8(button_a_first_wait, A_FIRST_WAIT);
        wr8(button_a_repeat_wait, rd8(buttons_repeat_wait_from));
    }
    wr8(menu_buttons_repeating, rd8(menu_buttons_new));
}

/*
 * @routine C3:A527 MenuPadsRestore
 * WHAT IT DOES: Puts back the scratch places that reading the pads used.
 * HOW: Four words from $0213 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsRestore(void)
{
    wr16(menu_scratch_byte_1, rd16(pads_scratch_kept));
    wr16(menu_scratch_address_1, rd16(pads_scratch_kept + 2));
    wr16(menu_scratch_bank_1, rd16(pads_scratch_kept + 4));
    wr16(menu_scratch_address_2, rd16(pads_scratch_kept + 6));
}

/*
 * @routine C3:A541 MenuPadsLayout
 * WHAT IT DOES: Builds the buttons as the layout has them from the pad's own.
 * HOW: The directions go over as they are. Then pair after pair, A and B, X and Y, L and R, Start
 * and Select: each pair has one byte of the layout, the first button in its high four bits.
 * WAITS: no.
 * Entry: the pad's buttons at $EB. Exit: the layout's at $06.
 */
void MenuPadsLayout(void)
{
    static const u16 pairs[4][2] = {
        { 0x0080, 0x8000 },     /* A, B */
        { 0x0040, 0x4000 },     /* X, Y */
        { 0x0020, 0x0010 },     /* L, R */
        { 0x1000, 0x2000 },     /* Start, Select */
    };
    u16 pair = 0;
    int i;

    wr16(menu_buttons_held, rd16(menu_scratch_address_2) & DIRECTIONS);
    for (i = 0; i < 4; i++) {
        wr16(menu_scratch_address_1, pairs[i][0]);
        wr16(menu_scratch_bank_1, pairs[i][1]);
        pair = i == 0 ? rd16(zero_word) : (u16)(pair + 1);
        MenuPadsLayoutPair(pair);
    }
}

/*
 * @routine C3:A581 MenuPadsLayoutPair
 * WHAT IT DOES: Adds what two buttons do, if they are held.
 * HOW: The four bits for each in the layout pick a word from the eight at C3:A5B4: Start, A, B, X,
 * Y, L, R, Select.
 * WAITS: no.
 * Entry: Y is the pair's number; the buttons' own bits at $E7 and $E9, the pad at $EB. Exit: bits
 * added at $06.
 */
void MenuPadsLayoutPair(u16 y)
{
    u16 pad = rd16(menu_scratch_address_2);
    u16 entry;

    if (pad & rd16(menu_scratch_address_1)) {
        entry = (rd8(button_layout + y) & 0xF0) >> 3;
        set16(menu_buttons_held, rd16(button_works + entry));
    }
    pad = rd16(menu_scratch_address_2);
    if (pad & rd16(menu_scratch_bank_1)) {
        entry = (u16)((rd8(button_layout + y) & 0x0F) << 1);
        set16(menu_buttons_held, rd16(button_works + entry));
    }
}

/*
 * @routine C3:A5C4 MenuPadsOwnLayout
 * WHAT IT DOES: Takes the player's own button layout.
 * HOW: Four bytes from the saved settings at $1D50.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsOwnLayout(void)
{
    wr16(button_layout, rd16(config_button_layout));
    wr16(button_layout + 2, rd16(config_button_layout + 2));
}

/*
 * @routine C3:A5D1 MenuPadsUsualLayout
 * WHAT IT DOES: Takes the usual button layout, in which every button does its own work.
 * HOW: The bytes $12, $34, $56 and $06. The last gives Select the number 6, that of R.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsUsualLayout(void)
{
    wr16(button_layout, 0x3412);
    wr16(button_layout + 2, 0x0656);
}
