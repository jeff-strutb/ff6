/* pads.c: the game's two pads, from what the players do (controls.h). */
#include "input/controls.h"
#include "input/pads.h"

/* The pad's button for each action. The pause screen's is not the game's. */
static const Buttons action_buttons[ACTIONS] = {
    [ACTION_UP] = BUTTON_UP, [ACTION_DOWN] = BUTTON_DOWN, [ACTION_LEFT] = BUTTON_LEFT, [ACTION_RIGHT] = BUTTON_RIGHT,
    [ACTION_CONFIRM] = BUTTON_A, [ACTION_CANCEL] = BUTTON_B, [ACTION_MENU] = BUTTON_X, [ACTION_PARTY] = BUTTON_Y,
    [ACTION_PREVIOUS] = BUTTON_L, [ACTION_NEXT] = BUTTON_R, [ACTION_MAP] = BUTTON_START
};

PadButtons buttons;
static Buttons held[PLAYERS];

/* A pad's cross cannot be pressed both ways at once, and the game counts on it. */
static Buttons one_way(Buttons both)
{
    if ((both & (BUTTON_LEFT | BUTTON_RIGHT)) == (BUTTON_LEFT | BUTTON_RIGHT)) {
        both &= (Buttons)~(BUTTON_LEFT | BUTTON_RIGHT);
    }
    if ((both & (BUTTON_UP | BUTTON_DOWN)) == (BUTTON_UP | BUTTON_DOWN)) {
        both &= (Buttons)~(BUTTON_UP | BUTTON_DOWN);
    }
    return both;
}

void pads_read(void)
{
    for (unsigned pad = 0; pad < PLAYERS; pad++) {
        u16 actions = controls_held(pad);

        held[pad] = 0;
        for (unsigned action = 0; action < ACTIONS; action++) {
            if (actions >> action & 1) {
                held[pad] |= action_buttons[action];
            }
        }
        held[pad] = one_way(held[pad]);
    }
}

Buttons pad_held(unsigned pad)
{
    return held[pad];
}

Buttons action_button(unsigned action)
{
    return action_buttons[action];
}
