/* touch_game.c: what the program that has the screen says of itself to the touch controls (touch_game.h). */
#include "btlgfx/btlgfx.h"
#include "field/field.h"
#include "field/field_frame.h"
#include "input/touch_game.h"
#include "menu/menu_core.h"
#include "system/system.h"
#include "world/world.h"
#include "world/world_ground.h"

TouchGame touch_game(void)
{
    const FrameWork *work = system_frame_work_now();

    if (work == NULL) {                 /* a cutscene, or one program makes way for another */
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    if (work->run == FieldVblank) {
        return FieldTouchGame();
    }
    if (work->run == WorldWalkVblank) {
        return WorldTouchGame();
    }
    if (work->run == WorldVehicleVblank) {
        return RideTouchGame();
    }
    if (work->run == MenuVblankInterrupt) {
        return MenuTouchGame();
    }
    if (work->run == BattleGfxFrameWork) {
        return BattleTouchGame();
    }
    return (TouchGame){ .layout = TOUCH_WATCH };        /* a scene of a kind of its own */
}
