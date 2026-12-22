/* pads.c: the pads from the devices. The keyboard and the first controller are pad 1, the second controller is pad 2. */
#include "input/pads.h"

enum { KEY_RETURN = 0x0D, KEY_SHIFT = 0x10, KEY_LEFT = 0x25, KEY_UP = 0x26, KEY_RIGHT = 0x27, KEY_DOWN = 0x28 };

static const struct { u8 key; u16 control; Buttons button; } sources[] = {
    { 'Z', NSHVC_CTL_SOUTH, BUTTON_B },
    { 'X', NSHVC_CTL_EAST, BUTTON_A },
    { 'A', NSHVC_CTL_WEST, BUTTON_Y },
    { 'S', NSHVC_CTL_NORTH, BUTTON_X },
    { 'Q', NSHVC_CTL_LB, BUTTON_L },
    { 'W', NSHVC_CTL_RB, BUTTON_R },
    { KEY_SHIFT, NSHVC_CTL_BACK, BUTTON_SELECT },
    { KEY_RETURN, NSHVC_CTL_MENU, BUTTON_START },
    { KEY_UP, NSHVC_CTL_UP, BUTTON_UP },
    { KEY_DOWN, NSHVC_CTL_DOWN, BUTTON_DOWN },
    { KEY_LEFT, NSHVC_CTL_LEFT, BUTTON_LEFT },
    { KEY_RIGHT, NSHVC_CTL_RIGHT, BUTTON_RIGHT }
};

#define STICK_ON 0.5f           /* the left stick counts as a direction from half way over */

PadButtons buttons;
static Buttons held[2];

static Buttons controller_buttons(const nshvc_input *input, int c)
{
    Buttons on = 0;

    for (size_t i = 0; i < COUNT(sources); i++) {
        if (input->controller[c].buttons & sources[i].control) {
            on |= sources[i].button;
        }
    }
    if (input->controller[c].lx <= -STICK_ON) {
        on |= BUTTON_LEFT;
    } else if (input->controller[c].lx >= STICK_ON) {
        on |= BUTTON_RIGHT;
    }
    if (input->controller[c].ly <= -STICK_ON) {
        on |= BUTTON_UP;
    } else if (input->controller[c].ly >= STICK_ON) {
        on |= BUTTON_DOWN;
    }
    return on;
}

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

void pads_read(const nshvc_input *input)
{
    unsigned pad = 0;

    held[0] = 0;
    held[1] = 0;
    for (size_t i = 0; i < COUNT(sources); i++) {
        if (NSHVC_KEY_HELD(input, sources[i].key)) {
            held[0] |= sources[i].button;
        }
    }
    for (int c = 0; c < 8 && pad < 2; c++) {
        if (input->controller[c].on) {
            held[pad++] |= controller_buttons(input, c);
        }
    }
    held[0] = one_way(held[0]);
    held[1] = one_way(held[1]);
}

Buttons pad_held(unsigned pad)
{
    return held[pad];
}
