/* The settings' screen that says which controller each party member obeys. */
#include "ff6.h"

enum { BUTTON_B = 0x80, BUTTON_START = 0x10, RIGHT = 0x01, LEFT = 0x02 };
enum {
    STEP_FADE_OUT = 0x00,
    STEP_FADE_IN = 0x01,
    STEP_CONFIG_OPEN = 0x0D,
    STEP_BUTTONS = 0x4A,
    STEP_PADS = 0x4C
};
/* A pad's name when it is the member's, and when it is not. */
enum { CHOSEN = 0x20, OTHER = 0x24 };
enum { NOBODY = 0x80 };
/* A bit of $1D4F for each member, set for the second pad. */
enum { PAD_FIRST = 0x01, PAD_SECOND = 0x02, PAD_THIRD = 0x04, PAD_FOURTH = 0x08 };

/*
 * @routine C3:46AD MenuStepPadsOpen
 * WHAT IT DOES: Steps $49 to $4B of the menu loop. US: opens the screen with each member's
 * controller. Japanese, at step $49 alone: opens the screen where the buttons get their work.
 * HOW: Screen off, everything drawn, the line by line effect, the hand laid out, placed and
 * started, then the fade in with the screen's own step after it.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepPadsOpen(void)
{
    MenuScreenOff();
#if JP
    MenuButtonsDraw();
    MenuButtonsLineSpacing();
    MenuButtonsHandLayout();
    MenuButtonsHandPlace();
#else
    MenuPadsDraw();
    MenuPadsMaskOn();
    MenuPadHandLayout();
    MenuPadHandPlace();
#endif
    (void)MenuHandTaskStart();
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, VER(STEP_PADS, STEP_BUTTONS));
    MenuScreenOn();
}

#if JP
/*
 * @routine_jp C3:47E2 MenuStepPadsOpenOwn
 * WHAT IT DOES: Step $4B of the menu loop: opens the screen with each member's controller.
 * HOW: As the US version's step $49.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepPadsOpenOwn(void)
{
    MenuScreenOff();
    MenuPadsDraw();
    MenuPadsMaskOn();
    MenuPadHandLayout();
    MenuPadHandPlace();
    (void)MenuHandTaskStart();
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, STEP_PADS);
    MenuScreenOn();
}
#endif

/*
 * @routine C3:46CA MenuStepPads
 * WHAT IT DOES: Step $4C of the menu loop: left and right give the member under the hand the
 * first or the second controller, B or Start goes back to the settings.
 * HOW: The text map is described for the vertical blank first, then the hand moves.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepPads(void)
{
    MenuAskLayer3();
    MenuPadHandMove();
    if ((rd8(menu_buttons_new + 1) & BUTTON_START) || (rd8(menu_buttons_new + 1) & BUTTON_B)) {
        MenuSoundHandAlways();
        wr8(menu_step_next, STEP_CONFIG_OPEN);
        wr8(menu_step, STEP_FADE_OUT);
        return;
    }
    if ((rd8(menu_buttons_repeating + 1) & RIGHT) || (rd8(menu_buttons_repeating + 1) & LEFT)) {
        MenuPadsChange();
    }
}

/*
 * @routine C3:46F5 MenuPadsDraw
 * WHAT IT DOES: Draws the controller screen: its window, the heading and the four members.
 * HOW: The frames and the text map are sent at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsDraw(void)
{
    enum { HEADING_COLOUR = 0x30 };
    bool c = MenuWindowHere(VER(0x48F3, 0x4A28)).c;

    MenuSendLayer2();
    wr8(menu_text_attribute, HEADING_COLOUR);
    (void)MenuTextHere(VER(0x4AFB, 0x4FBA));
    c = MenuPadsLineFirst(c);
    c = MenuPadsLineSecond(c);
    c = MenuPadsLineThird(c);
    (void)MenuPadsLineFourth(c);
    MenuSendLayer3();
}

/*
 * @routine C3:4717 MenuPadsChange
 * WHAT IT DOES: Left or right was pressed: changes the controller of the member under the hand.
 * HOW: Nothing for an empty place; else the hand's sound and a jump table of the four members.
 * WAITS: no.
 * Entry: the member at $4B. Exit: nothing.
 */
void MenuPadsChange(void)
{
    if (rd8(DP(menu_party_members, rd8(menu_hand_number))) & NOBODY) {
        return;
    }
    MenuSoundHand();
    MenuPadsChangeTable((u8)(rd8(menu_hand_number) << 1));
}

/* Right gives a member the second pad, left the first. The first reading of all four
   members' bits is lost in the original too. */
static void choose_pad(u8 member_bit)
{
    u8 pads;

    (void)rd8(second_pad_members);
    if (rd8(menu_buttons_repeating + 1) & RIGHT) {
        pads = rd8(second_pad_members) | member_bit;
    } else {
        pads = (u8)(rd8(second_pad_members) & ~member_bit);
    }
    wr8(second_pad_members, pads);
}

/*
 * @routine C3:4732 MenuPadsChangeFirst
 * WHAT IT DOES: Gives the first member the other controller and draws his line again.
 * HOW: Bit 0 of $1D4F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsChangeFirst(void)
{
    choose_pad(PAD_FIRST);
    (void)MenuPadsLineFirst(false);
}

/*
 * @routine C3:4751 MenuPadsChangeSecond
 * WHAT IT DOES: Gives the second member the other controller and draws his line again.
 * HOW: Bit 1 of $1D4F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsChangeSecond(void)
{
    choose_pad(PAD_SECOND);
    (void)MenuPadsLineSecond(false);
}

/*
 * @routine C3:4772 MenuPadsChangeThird
 * WHAT IT DOES: Gives the third member the other controller and draws his line again.
 * HOW: Bit 2 of $1D4F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsChangeThird(void)
{
    choose_pad(PAD_THIRD);
    (void)MenuPadsLineThird(false);
}

/*
 * @routine C3:4793 MenuPadsChangeFourth
 * WHAT IT DOES: Gives the fourth member the other controller and draws his line again.
 * HOW: Bit 3 of $1D4F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsChangeFourth(void)
{
    choose_pad(PAD_FOURTH);
    (void)MenuPadsLineFourth(false);
}

/* A member's name in white. Hands back the carry, which the rest of his line leaves alone. */
static bool draw_name(u32 record, u16 at, bool c)
{
    wr16(menu_member_record, rd16(record));
    wr8(menu_text_attribute, CHOSEN);
    return MenuNameDraw(at, c).c;
}

/* A pad's name in a palette. */
static void draw_pad(u8 attribute, u16 text)
{
    wr8(menu_text_attribute, attribute);
    (void)MenuTextHere(text);
}

/*
 * @routine C3:47B4 MenuPadsLineFirst
 * WHAT IT DOES: Draws the first member's name and the two controllers, his own in white.
 * HOW: Nothing for an empty place. Bit 0 of $1D4F is set for the second controller.
 * WAITS: no.
 * Entry: carry. Exit: carry as the name leaves it, as it was with nobody there.
 */
bool MenuPadsLineFirst(bool c)
{
    u8 member = rd8(menu_party_members);

    if (member & NOBODY) {
        MenuPadsFirstEnd();
        return c;
    }
    c = draw_name(menu_member_records, 0x7BCF, c);
    if (rd8(second_pad_members) & PAD_FIRST) {
        MenuPadsFirstTextOne(OTHER);
        MenuPadsFirstTextTwo(CHOSEN);
    } else {
        MenuPadsFirstTextOne(CHOSEN);
        MenuPadsFirstTextTwo(OTHER);
    }
    return c;
}

/*
 * @routine C3:47DF MenuPadsFirstTextOne
 * WHAT IT DOES: Writes the first controller's name in the first member's line.
 * HOW: The text at C3:4B08.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsFirstTextOne(u8 attribute)
{
    draw_pad(attribute, VER(0x4B08, 0x4FC9));
}

/*
 * @routine C3:47E8 MenuPadsFirstTextTwo
 * WHAT IT DOES: Writes the second controller's name in the first member's line.
 * HOW: The text at C3:4B11.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsFirstTextTwo(u8 attribute)
{
    draw_pad(attribute, VER(0x4B11, 0x4FD4));
    MenuPadsFirstEnd();
}

/*
 * @routine C3:47F0 MenuPadsFirstEnd
 * WHAT IT DOES: Nothing: the shared return of the first member's line.
 * HOW: A return alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsFirstEnd(void)
{
}

/*
 * @routine C3:47F1 MenuPadsLineSecond
 * WHAT IT DOES: Draws the second member's name and the two controllers, his own in white.
 * HOW: As the first, with bit 1 of $1D4F.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuPadsLineSecond(bool c)
{
    u8 member = rd8(menu_party_members + 1);

    if (member & NOBODY) {
        MenuPadsSecondEnd();
        return c;
    }
    c = draw_name(menu_member_records + 2, 0x7C4F, c);
    if (rd8(second_pad_members) & PAD_SECOND) {
        MenuPadsSecondTextOne(OTHER);
        MenuPadsSecondTextTwo(CHOSEN);
    } else {
        MenuPadsSecondTextOne(CHOSEN);
        MenuPadsSecondTextTwo(OTHER);
    }
    return c;
}

/*
 * @routine C3:481C MenuPadsSecondTextOne
 * WHAT IT DOES: Writes the first controller's name in the second member's line.
 * HOW: The text at C3:4B1A.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsSecondTextOne(u8 attribute)
{
    draw_pad(attribute, VER(0x4B1A, 0x4FDF));
}

/*
 * @routine C3:4825 MenuPadsSecondTextTwo
 * WHAT IT DOES: Writes the second controller's name in the second member's line.
 * HOW: The text at C3:4B23.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsSecondTextTwo(u8 attribute)
{
    draw_pad(attribute, VER(0x4B23, 0x4FEA));
    MenuPadsSecondEnd();
}

/*
 * @routine C3:482D MenuPadsSecondEnd
 * WHAT IT DOES: Nothing: the shared return of the second member's line.
 * HOW: A return alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsSecondEnd(void)
{
}

/*
 * @routine C3:482E MenuPadsLineThird
 * WHAT IT DOES: Draws the third member's name and the two controllers, his own in white.
 * HOW: As the first, with bit 2 of $1D4F.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuPadsLineThird(bool c)
{
    u8 member = rd8(menu_party_members + 2);

    if (member & NOBODY) {
        MenuPadsThirdEnd();
        return c;
    }
    c = draw_name(menu_member_records + 4, 0x7CCF, c);
    if (rd8(second_pad_members) & PAD_THIRD) {
        MenuPadsThirdTextOne(OTHER);
        MenuPadsThirdTextTwo(CHOSEN);
    } else {
        MenuPadsThirdTextOne(CHOSEN);
        MenuPadsThirdTextTwo(OTHER);
    }
    return c;
}

/*
 * @routine C3:4859 MenuPadsThirdTextOne
 * WHAT IT DOES: Writes the first controller's name in the third member's line.
 * HOW: The text at C3:4B2C.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsThirdTextOne(u8 attribute)
{
    draw_pad(attribute, VER(0x4B2C, 0x4FF5));
}

/*
 * @routine C3:4862 MenuPadsThirdTextTwo
 * WHAT IT DOES: Writes the second controller's name in the third member's line.
 * HOW: The text at C3:4B35.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsThirdTextTwo(u8 attribute)
{
    draw_pad(attribute, VER(0x4B35, 0x5000));
    MenuPadsThirdEnd();
}

/*
 * @routine C3:486A MenuPadsThirdEnd
 * WHAT IT DOES: Nothing: the shared return of the third member's line.
 * HOW: A return alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsThirdEnd(void)
{
}

/*
 * @routine C3:486B MenuPadsLineFourth
 * WHAT IT DOES: Draws the fourth member's name and the two controllers, his own in white.
 * HOW: As the first, with bit 3 of $1D4F.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuPadsLineFourth(bool c)
{
    u8 member = rd8(menu_party_members + 3);

    if (member & NOBODY) {
        MenuPadsFourthEnd();
        return c;
    }
    c = draw_name(menu_member_records + 6, 0x7D4F, c);
    if (rd8(second_pad_members) & PAD_FOURTH) {
        MenuPadsFourthTextOne(OTHER);
        MenuPadsFourthTextTwo(CHOSEN);
    } else {
        MenuPadsFourthTextOne(CHOSEN);
        MenuPadsFourthTextTwo(OTHER);
    }
    return c;
}

/*
 * @routine C3:4896 MenuPadsFourthTextOne
 * WHAT IT DOES: Writes the first controller's name in the fourth member's line.
 * HOW: The text at C3:4B3E.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsFourthTextOne(u8 attribute)
{
    draw_pad(attribute, VER(0x4B3E, 0x500B));
}

/*
 * @routine C3:489F MenuPadsFourthTextTwo
 * WHAT IT DOES: Writes the second controller's name in the fourth member's line.
 * HOW: The text at C3:4B47.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuPadsFourthTextTwo(u8 attribute)
{
    draw_pad(attribute, VER(0x4B47, 0x5016));
    MenuPadsFourthEnd();
}

/*
 * @routine C3:48A7 MenuPadsFourthEnd
 * WHAT IT DOES: Nothing: the shared return of the fourth member's line.
 * HOW: A return alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsFourthEnd(void)
{
}

/*
 * @routine C3:48A8 MenuPadsMaskOn
 * WHAT IT DOES: Sets up the line by line effect that opens and closes the second mask window
 * down the controller screen.
 * HOW: Transfer channel 5 writes the left and right edge of the second mask window from the
 * table at C3:48C7; the channel's bit is added to those the vertical blank switches on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadsMaskOn(void)
{
    enum { TWO_PLACES = 0x01, TO_WH2 = 0x28, CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWO_PLACES);
    wr8(BBAD5, TO_WH2);
    wr16(A1T5L, VER(0x48C7, 0x49FC));
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}
