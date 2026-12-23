/* button_layout.c: reading the pads: the player's own button layout, new presses, and buttons that repeat. */
#include "menu/menu_core.h"

/* The pad's buttons that the player may give other work: in the order of the settings' layout. Start keeps its own. */
enum { LAYOUT_BUTTONS = 7 };
static const Buttons layout_buttons[LAYOUT_BUTTONS] = {
    BUTTON_A, BUTTON_B, BUTTON_X, BUTTON_Y, BUTTON_L, BUTTON_R, BUTTON_SELECT
};
/* What a button can do, by the settings' number for it. */
static const Buttons works[] = {
    BUTTON_START, BUTTON_A, BUTTON_B, BUTTON_X, BUTTON_Y, BUTTON_L, BUTTON_R, BUTTON_SELECT
};
static u8 layout[LAYOUT_BUTTONS];       /* the layout in use: a number of `works` for each */

/* Frames until a held button comes again: at first, and then each time. A has a longer first wait of its own. */
enum { FIRST_WAIT = 8, REPEAT_WAIT = 3, A_FIRST_WAIT = 32 };
static u8 first_wait, repeat_wait, a_first_wait, a_repeat_wait;

/*
 * @routine C3:A5C4 MenuPadsOwnLayout
 * WHAT IT DOES: Takes the player's own button layout.
 */
void MenuPadsOwnLayout(void)
{
    for (unsigned i = 0; i < LAYOUT_BUTTONS; i++) {
        layout[i] = game.settings.button_layout[i];
    }
}

/*
 * @routine C3:A5D1 MenuPadsUsualLayout
 * WHAT IT DOES: Takes the usual button layout, in which every button does its own work, and Select that of R.
 */
void MenuPadsUsualLayout(void)
{
    static const u8 usual[LAYOUT_BUTTONS] = { 1, 2, 3, 4, 5, 6, 6 };

    for (unsigned i = 0; i < LAYOUT_BUTTONS; i++) {
        layout[i] = usual[i];
    }
}

Buttons MenuPadsWork(Buttons button)
{
    for (unsigned i = 0; i < LAYOUT_BUTTONS; i++) {
        if (button == layout_buttons[i] && game.settings.own_buttons) {
            return works[game.settings.button_layout[i]];
        }
    }
    return button;
}

/*
 * @routine C3:A424 MenuPadsSetup
 * WHAT IT DOES: Sets the waits of held buttons to their beginning, and takes in the button layout.
 */
void MenuPadsSetup(void)
{
    a_repeat_wait = REPEAT_WAIT;
    a_first_wait = A_FIRST_WAIT;
    if (game.settings.own_buttons) {
        MenuPadsOwnLayout();
    } else {
        MenuPadsUsualLayout();
    }
}

/*
 * @routine C3:A541 MenuPadsLayout
 * @routine C3:A581 MenuPadsLayoutPair
 * WHAT IT DOES: Gives the buttons as the layout has them from the pad's own.
 */
static Buttons MenuPadsLayout(Buttons pad)
{
    Buttons held = pad & (BUTTONS_DIRECTIONS | BUTTON_START);

    for (unsigned i = 0; i < LAYOUT_BUTTONS; i++) {
        if (pad & layout_buttons[i]) {
            held |= works[layout[i]];
        }
    }
    return held;
}

/*
 * @routine C3:A483 MenuPadsTranslate
 * WHAT IT DOES: Turns a pad's buttons into what the player's layout has them do, and finds which are new. Gives back
 * what was held at the reading before. The touch controls are named by their work already.
 */
static Buttons MenuPadsTranslate(unsigned pad)
{
    Buttons before = buttons.before;

    buttons.held = MenuPadsLayout(pad_buttons(pad)) | pad_touched(pad);
    buttons.pressed = buttons.held & (Buttons)~before;
    buttons.before = buttons.held;
    buttons.bare = pad_held(0) | pad_held(1);
    return before;
}

/* A button that stays held: true each time it comes again. */
static bool comes_again(u8 *first, u8 *repeat)
{
    if (*first != 0) {
        (*first)--;
        if (*first != 0) {
            return false;
        }
    }
    (*repeat)--;
    if (*repeat != 0) {
        return false;
    }
    *repeat = REPEAT_WAIT;
    return true;
}

/*
 * @routine C3:A4BD MenuPadsRepeat
 * WHAT IT DOES: Makes held buttons come again and again, all together, as long as none is added or let go.
 */
static void MenuPadsRepeat(Buttons before)
{
    buttons.repeating = buttons.pressed;
    if (buttons.held != before) {
        first_wait = FIRST_WAIT;
        repeat_wait = REPEAT_WAIT;
    } else if (comes_again(&first_wait, &repeat_wait)) {
        buttons.repeating = buttons.held;
    }
}

/*
 * @routine C3:A4F6 MenuPadsRepeatA
 * WHAT IT DOES: Gives A its own slower repeat, and lets X, L and R come only once.
 */
static void MenuPadsRepeatA(void)
{
    enum { COME_ONCE = BUTTON_A | BUTTON_X | BUTTON_L | BUTTON_R };

    buttons.repeating = (buttons.repeating & (Buttons)~COME_ONCE) | (buttons.pressed & COME_ONCE);
    if (!(buttons.held & BUTTON_A)) {
        a_first_wait = A_FIRST_WAIT;
        a_repeat_wait = REPEAT_WAIT;
    } else if (comes_again(&a_first_wait, &a_repeat_wait)) {
        buttons.repeating |= BUTTON_A;
    }
}

/*
 * @routine C3:A445 MenuPadsReadMember
 * WHAT IT DOES: Reads the pad of the player who steers a party member, for the battle.
 */
void MenuPadsReadMember(u8 member)
{
    bool second = game.settings.two_pads && (game.settings.second_pad_members & 1 << member);

    MenuPadsRepeat(MenuPadsTranslate(second ? 1 : 0));
    MenuPadsRepeatA();
}

/*
 * @routine C3:A46E MenuPadsRead
 * WHAT IT DOES: Reads the first pad for the menu, with repeats.
 */
void MenuPadsRead(void)
{
    MenuPadsRepeat(MenuPadsTranslate(0));
}

/*
 * @routine C3:A47A MenuPadsReadPlain
 * WHAT IT DOES: Reads the first pad without repeats, for the field.
 */
void MenuPadsReadPlain(void)
{
    MenuPadsTranslate(0);
}
