/*
 * pads.h: the two pads, a player's each, as his controls have them (input/controls.h). This is what
 * the pads hold, and below it what they mean by the player's own layout, which the
 * menu's button routines work out (menu/button_layout.c).
 */
#ifndef FF6_PADS_H
#define FF6_PADS_H

#include "system/types.h"

/* A set of buttons. The numbers are also the ones the game's data uses (recorded input, layouts). */
typedef u16 Buttons;
enum {
    BUTTON_R = 0x0010, BUTTON_L = 0x0020, BUTTON_X = 0x0040, BUTTON_A = 0x0080,
    BUTTON_RIGHT = 0x0100, BUTTON_LEFT = 0x0200, BUTTON_DOWN = 0x0400, BUTTON_UP = 0x0800,
    BUTTON_START = 0x1000, BUTTON_SELECT = 0x2000, BUTTON_Y = 0x4000, BUTTON_B = 0x8000,
    BUTTONS_DIRECTIONS = 0x0F00, BUTTONS_ALL = 0xFFF0
};

void pads_read(void);                           /* once an update of the game, by the loop */
Buttons pad_held(unsigned pad);                 /* pad 0 or 1: what is held in this frame */
/* The same in two parts. The player's button layout is for the buttons of a pad or a keyboard; what the touch controls
   hold is the work itself ("the menu", not "the button at the top") and stays as it is. */
Buttons pad_buttons(unsigned pad);
Buttons pad_touched(unsigned pad);
Buttons action_button(unsigned action);         /* the pad's button for an Action; 0 for the pause screen's */

/* The buttons as last read by MenuDoorButtonsRead and its like, for the field, the world map, the battle and the menu. */
typedef struct PadButtons {
    Buttons held;                       /* $06: held, by the player's layout */
    Buttons pressed;                    /* $08: held now and not at the reading before */
    Buttons repeating;                  /* $0A: pressed, and again and again while held; the field's reading leaves it alone */
    Buttons before;                     /* $0C: held at the reading before */
    Buttons bare;                       /* $04: held on either pad, before the layout */
} PadButtons;
extern PadButtons buttons;

#endif
