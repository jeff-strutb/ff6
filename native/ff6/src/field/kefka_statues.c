/* kefka_statues.c: Kefka pushes the three Statues out of line, and the player has to push too. */
#include "field/field_frame.h"
#include "field/kefka_statues.h"
#include "data/btlgfx_party_tables.h"

bool KefkaPushes(u16 to_the_left)
{
    enum { NOT_PUSHED = 0x1E7, FRAMES_OF_PUSHING = 40, FRAMES_OF_NOTHING = 240 };
    static u8 pushed, waited;
    bool pushes = (buttons.held & (BUTTON_DOWN | (to_the_left ? BUTTON_LEFT : BUTTON_RIGHT))) != 0;

    pushed = pushes ? pushed + 1 : 0;
    waited = pushes ? 0 : waited + 1;
    if (pushed < FRAMES_OF_PUSHING && waited < FRAMES_OF_NOTHING) {
        return false;
    }
    event_flag_set(NOT_PUSHED, pushed < FRAMES_OF_PUSHING);
    pushed = 0;
    waited = 0;
    return true;
}
