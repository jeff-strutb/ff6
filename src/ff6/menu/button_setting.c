/* The Japanese version's screen where each button gets its job, and the clearing of kept hands. */
#include "ff6.h"

#if JP
enum { TEXT_WAITS = 0x24, NIBBLE = 0x0F, JOBS = 6 };

/* The texts of one line: all six names pale, then the chosen one in white on top. */
static bool draw_line(u16 names, u32 name_list, u16 job_offset)
{
    wr8(menu_text_attribute, TEXT_WAITS);
    (void)MenuTextListTall(names, 2 * JOBS);
    wr16(menu_scratch_address_1, rd16(name_list + job_offset));
    return MenuButtonsDrawChosen(false);
}

/* The setting in the high half of a byte, as an offset in a list of words. */
static u16 high_offset(u32 setting)
{
    return (u16)((rd8(setting) & 0xF0) >> 3);
}

/* The same for the low half. */
static u16 low_offset(u32 setting)
{
    return (u16)((rd8(setting) & NIBBLE) << 1);
}

/* Moves the job at $E0 one on or one back, 1 to 6. False at the ends, where nothing moves. */
static bool step_job(void)
{
    enum { PAD_RIGHT = 0x01 };

    if (rd8(menu_buttons_repeating + 1) & PAD_RIGHT) {
        if (rd8(menu_scratch_byte_1) == JOBS) {
            return false;
        }
        (void)inc8(menu_scratch_byte_1);
    } else {
        if (rd8(menu_scratch_byte_1) == 1) {
            return false;
        }
        (void)dec8(menu_scratch_byte_1);
    }
    return true;
}

/* Changes the job in the high half of a setting. */
static bool change_high(u32 setting)
{
    u8 other;

    wr8(menu_scratch_byte_1, rd8(setting) >> 4);
    if (!step_job()) {
        return false;
    }
    wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) << 4));
    other = rd8(setting) & NIBBLE;
    wr8(setting, other | rd8(menu_scratch_byte_1));
    return true;
}

/* Changes the job in the low half of a setting. */
static bool change_low(u32 setting)
{
    u8 other;

    wr8(menu_scratch_byte_1, rd8(setting) & NIBBLE);
    if (!step_job()) {
        return false;
    }
    other = rd8(setting) & 0xF0;
    wr8(setting, other | rd8(menu_scratch_byte_1));
    return true;
}

/*
 * @routine_jp C3:4B68 MenuButtonsDrawFourth
 * WHAT IT DOES: Draws the fourth line of the button screen: the six jobs, the chosen one white.
 * HOW: The low half of $1D51 chooses the text from the list for this line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsDrawFourth(void)
{
    (void)draw_line(0x5063, button_4_texts, low_offset(config_button_layout + 1));
}

/*
 * @routine_jp C3:4B8A MenuButtonsDrawFifth
 * WHAT IT DOES: Draws the fifth line of the button screen.
 * HOW: The high half of $1D52 chooses the text.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsDrawFifth(void)
{
    (void)draw_line(0x506F, button_5_texts, high_offset(config_button_layout + 2));
}

/*
 * @routine_jp C3:4BAE MenuButtonsDrawSixth
 * WHAT IT DOES: Draws the sixth line of the button screen.
 * HOW: The low half of $1D52 chooses the text.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsDrawSixth(void)
{
    (void)draw_line(0x507B, button_6_texts, low_offset(config_button_layout + 2));
}

/*
 * @routine_jp C3:4BD0 MenuButtonsDrawSeventh
 * WHAT IT DOES: Draws the seventh line of the button screen.
 * HOW: The low half of $1D53 chooses the text.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the last text leaves it.
 */
bool MenuButtonsDrawSeventh(void)
{
    return draw_line(0x5087, button_7_texts, low_offset(config_button_layout + 3));
}

/*
 * @routine_jp C3:4BF2 MenuButtonsChange
 * WHAT IT DOES: Changes the job of the button whose line the hand is on.
 * HOW: A jump table over the seven lines.
 * WAITS: no.
 * Entry: the hand's line at $4B; the pad's left or right at $0B. Exit: nothing.
 */
void MenuButtonsChange(void)
{
    MenuButtonsChangeTable((u8)(rd8(menu_hand_number) << 1));
}

/*
 * @routine_jp C3:4C08 MenuButtonsChangeFirst
 * WHAT IT DOES: Changes the first line's job by one and draws the line again.
 * HOW: The high half of $1D50; right goes up to 6, left down to 1, and at the end nothing happens.
 * WAITS: no.
 * Entry: right in bit 0 of $0B, else it is left. Exit: nothing.
 */
void MenuButtonsChangeFirst(void)
{
    if (change_high(config_button_layout)) {
        MenuButtonsLineFirst();
    }
}

/*
 * @routine_jp C3:4C44 MenuButtonsChangeSecond
 * WHAT IT DOES: Changes the second line's job by one and draws the line again.
 * HOW: The low half of $1D50.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeSecond(void)
{
    if (change_low(config_button_layout)) {
        MenuButtonsLineSecond();
    }
}

/*
 * @routine_jp C3:4C74 MenuButtonsChangeThird
 * WHAT IT DOES: Changes the third line's job by one and draws the line again.
 * HOW: The high half of $1D51.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeThird(void)
{
    if (change_high(config_button_layout + 1)) {
        MenuButtonsLineThird();
    }
}

/*
 * @routine_jp C3:4CB0 MenuButtonsChangeFourth
 * WHAT IT DOES: Changes the fourth line's job by one and draws the line again.
 * HOW: The low half of $1D51.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeFourth(void)
{
    if (change_low(config_button_layout + 1)) {
        MenuButtonsDrawFourth();
    }
}

/*
 * @routine_jp C3:4CE0 MenuButtonsChangeFifth
 * WHAT IT DOES: Changes the fifth line's job by one and draws the line again.
 * HOW: The high half of $1D52.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeFifth(void)
{
    if (change_high(config_button_layout + 2)) {
        MenuButtonsDrawFifth();
    }
}

/*
 * @routine_jp C3:4D1C MenuButtonsChangeSixth
 * WHAT IT DOES: Changes the sixth line's job by one and draws the line again.
 * HOW: The low half of $1D52.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeSixth(void)
{
    if (change_low(config_button_layout + 2)) {
        MenuButtonsDrawSixth();
    }
}

/*
 * @routine_jp C3:4D4C MenuButtonsChangeSeventh
 * WHAT IT DOES: Changes the seventh line's job by one and draws the line again.
 * HOW: The low half of $1D53.
 * WAITS: no.
 * Entry: as MenuButtonsChangeFirst. Exit: nothing.
 */
void MenuButtonsChangeSeventh(void)
{
    if (change_low(config_button_layout + 3)) {
        (void)MenuButtonsDrawSeventh();
    }
}

/* One setting byte taken apart: the low half first, then the high one. */
static void take_apart(u32 setting, u32 low, u32 high)
{
    wr8(low, rd8(setting) & NIBBLE);
    wr8(high, rd8(setting) >> 4);
}

/*
 * @routine_jp C3:4D7C MenuButtonsCheck
 * WHAT IT DOES: Tells if every one of the six jobs has a button, without which the screen may
 * not be left.
 * HOW: Lays the seven settings out from $7E:9D89, one to a byte, and looks for 1 to 6 in turn.
 * WAITS: no.
 * Entry: nothing. Exit: A 0 with zero set if all are there, else 7 with zero clear.
 */
struct r_a8_z MenuButtonsCheck(void)
{
    enum { BUTTONS = 7 };
    u16 job, button;

    take_apart(config_button_layout, menu_list_entries, menu_counted_list);
    take_apart(config_button_layout + 1, menu_counted_list + 1, menu_counted_list + 2);
    take_apart(config_button_layout + 2, menu_counted_list + 3, menu_counted_list + 4);
    wr8(menu_counted_list + 5, rd8(config_button_layout + 3) & NIBBLE);
    wr8(menu_scratch_byte_1, 1);
    job = rd16(zero_word);
    do {
        button = rd16(zero_word);
        for (;;) {
            u8 has = rd8(menu_list_entries + button);

            if (has == rd8(menu_scratch_byte_1)) {
                break;
            }
            button++;
            if (button == BUTTONS) {
                return (struct r_a8_z){ BUTTONS, false };
            }
        }
        (void)inc8(menu_scratch_byte_1);
        job++;
    } while (job != JOBS);
    return (struct r_a8_z){ 0, true };
}
#endif

/*
 * @routine C3:48F7 MenuForgetHands
 * WHAT IT DOES: Forgets where the hand was left in every menu list.
 * HOW: Clears 31 bytes from $022B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuForgetHands(void)
{
    enum { KEPT_PLACES = 0x1F };
    u16 i;

    for (i = 0; i < KEPT_PLACES; i++) {
        wr8(menu_main_hand_place + i, 0);
    }
}
