/* frame_services.c: the end of a frame, and the pad for the battle's menus. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "menu/menu.h"

Buttons battle_pad_pressed;
static Buttons pad_before;              /* $6266: the bare buttons of the frame before */
static bool frame_awaited;              /* $47: the main program waits for the frame's work */

/*
 * @routine C1:1A24 BattleGfxWaitFrame
 * WHAT IT DOES: Waits until the frame's work has been done once. While the battle is paused none is, and the wait goes
 * on.
 */
Flow BattleGfxWaitFrame(void)
{
    enum { START, WAITING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        frame_awaited = true;
        step->at = WAITING;
    }
    return frame_awaited ? flow_wait() : flow_done();
}

void frame_has_passed(void)
{
    frame_awaited = false;
}

/*
 * @routine C1:1B85 BattleGfxReadPad
 * WHAT IT DOES: Reads the pad for the battle's menus, once a frame: that of the player who steers the member whose
 * menu is open.
 * HOW: battle_pad_pressed has A, B, X, Y, L, R, Select and Start only in the frame in which they go down, and the four
 * directions as they are. What a finger does counts on top of it.
 */
void BattleGfxReadPad(void)
{
    enum { DIRECTIONS = BUTTON_RIGHT | BUTTON_LEFT | BUTTON_DOWN | BUTTON_UP };

    MenuDoorButtonsMember(open_menu_member % MEMBERS);
    battle_pad_pressed = (Buttons)((buttons.bare & DIRECTIONS) | (buttons.bare & ~pad_before & ~DIRECTIONS));
    pad_before = buttons.bare;
    BattleTouchRead();
}

void frame_services_start(void)
{
    battle_pad_pressed = 0;
    pad_before = 0;
    battle_touch_start();
    frame_awaited = false;
}
