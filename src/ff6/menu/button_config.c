/* The Japanese version's screen where the player says which button does what. */
#include "ff6.h"

#if JP

enum { BUTTON_START = 0x10, RIGHT = 0x01, LEFT = 0x02 };
/* A line of this screen: its six choices, two bytes of address for each. */
enum { CHOICE_COLOUR = 0x24, CHOICES_BYTES = 12 };

/*
 * @routine_jp C3:47AB MenuStepButtons
 * WHAT IT DOES: Step $4A of the menu loop: left and right change the button of the line under
 * the hand. Start puts the layout in force and goes back to the settings, but only when every
 * one of the six buttons has some work; if not, it buzzes.
 * HOW: The check looks for the numbers 1 to 6 among the seven lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepButtons(void)
{
    enum { STEP_FADE_OUT = 0x00, STEP_CONFIG_OPEN = 0x0D };

    MenuAskLayer3();
    MenuButtonsHandMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_START) {
        struct r_a8_z missing = MenuButtonsCheck();

        wr8(menu_scratch_byte_1, missing.a);
        if (!missing.z) {
            MenuSoundWrong();
            MenuFlickerStart();
            return;
        }
        MenuSoundChosen();
        MenuPadsOwnLayout();
        wr8(menu_step_next, STEP_CONFIG_OPEN);
        wr8(menu_step, STEP_FADE_OUT);
        return;
    }
    if ((rd8(menu_buttons_repeating + 1) & RIGHT) || (rd8(menu_buttons_repeating + 1) & LEFT)) {
        MenuButtonsChange();
    }
}

/*
 * @routine_jp C3:4A2C MenuButtonsDraw
 * WHAT IT DOES: Draws the button screen: two windows, the heading and names of the lines, and
 * the seven lines of choices.
 * HOW: Clears the maps, draws and sends the frames, writes the texts and sends both text maps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsDraw(void)
{
    enum { NAME_COLOUR = 0x2C };

    (void)MenuWindowHere(0x4A7C);
    (void)MenuWindowHere(0x4A80);
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuClearLayer3();
    MenuClearLayer3Second();
    wr8(menu_text_attribute, NAME_COLOUR);
    (void)MenuTextListTall(0x5021, 16);
    wr8(menu_text_attribute, NAME_COLOUR);
    (void)MenuTextList(0x5031, 14);
    MenuButtonsLineFirst();
    MenuButtonsLineSecond();
    MenuButtonsLineThird();
    MenuButtonsDrawFourth();
    MenuButtonsDrawFifth();
    MenuButtonsDrawSixth();
    (void)MenuButtonsDrawSeventh();
    MenuSendLayer1();
    MenuSendLayer3();
}

/*
 * @routine_jp C3:4A84 MenuButtonsLineSpacing
 * WHAT IT DOES: Sets up the line by line effect that spreads the text lines of this screen.
 * HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:4AA3; the
 * channel's bit is added to those the vertical blank switches on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsLineSpacing(void)
{
    enum { TWO_BYTES_ONE_PLACE = 0x02, TO_BG3VOFS = 0x12, CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWO_BYTES_ONE_PLACE);
    wr8(BBAD5, TO_BG3VOFS);
    wr16(A1T5L, 0x4AA3);
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}

/* The choices of one line, all in the palette of those not chosen. */
static void draw_choices(u16 list)
{
    wr8(menu_text_attribute, CHOICE_COLOUR);
    (void)MenuTextListTall(list, CHOICES_BYTES);
}

/*
 * @routine_jp C3:4AF6 MenuButtonsLineFirst
 * WHAT IT DOES: Draws the first line of buttons, with the chosen one lit.
 * HOW: All six choices, then the text for the number in the upper half of $1D50 over them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsLineFirst(void)
{
    u8 index;

    draw_choices(0x503F);
    index = (rd8(config_button_layout) & 0xF0) >> 3;
    wr16(menu_scratch_address_1, rd16(button_1_texts + index));
    (void)MenuButtonsDrawChosen(false);
}

/*
 * @routine_jp C3:4B17 MenuButtonsDrawChosen
 * WHAT IT DOES: Draws the chosen button of a line in white.
 * HOW: Gives the text pointer its bank and goes on into the text writer.
 * WAITS: no.
 * Entry: the text's address at $E7; carry. Exit: carry as the text writer leaves it.
 */
bool MenuButtonsDrawChosen(bool c)
{
    enum { WHITE = 0x20 };

    wr8(menu_scratch_bank_1, 0xC3);
    wr8(menu_text_attribute, WHITE);
    return MenuTextTall(c).c;
}

/*
 * @routine_jp C3:4B22 MenuButtonsLineSecond
 * WHAT IT DOES: Draws the second line of buttons, with the chosen one lit.
 * HOW: As the first, with the lower half of $1D50.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsLineSecond(void)
{
    u8 index;

    draw_choices(0x504B);
    index = (u8)((rd8(config_button_layout) & 0x0F) << 1);
    wr16(menu_scratch_address_1, rd16(button_2_texts + index));
    (void)MenuButtonsDrawChosen(false);
}

/*
 * @routine_jp C3:4B44 MenuButtonsLineThird
 * WHAT IT DOES: Draws the third line of buttons, with the chosen one lit.
 * HOW: As the first, with the upper half of $1D51.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsLineThird(void)
{
    u8 index;

    draw_choices(0x5057);
    index = (rd8(config_button_layout + 1) & 0xF0) >> 3;
    wr16(menu_scratch_address_1, rd16(button_3_texts + index));
    (void)MenuButtonsDrawChosen(false);
}

#endif
