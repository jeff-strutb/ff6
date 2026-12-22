/* The ride through the tunnel: the loop that runs it. */
#include "battle/battle.h"
#include "menu/menu.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/* The picture is the turned layer alone, about a middle of its own. */
static void show_tunnel(void)
{
    enum { CELL = 8, MIDDLE_X = 64, MIDDLE_Y = 60 };    /* the dot in the middle of the screen */

    picture.mode = 7;
    picture.main = SHOW_1;
    picture.sub = 0;
    picture.mode7.centre_x = (MIDDLE_X + TUNNEL_LEFT) * CELL;
    picture.mode7.centre_y = (MIDDLE_Y + TUNNEL_TOP) * CELL;
    picture.mode7.scroll_x = (s16)(picture.mode7.centre_x - SCREEN_WIDTH / 2);
    picture.mode7.scroll_y = (s16)(picture.mode7.centre_y - SCREEN_LINES / 2);
}

/*
 * @routine EE:04B1 WorldTunnelRideLoop
 * WHAT IT DOES: Runs the ride through the tunnel until it ends or a battle comes.
 * HOW: The tunnel is a picture drawn anew in each turn, which lasts four frames, and shown on a turning layer. A battle
 * begins with a mosaic; after it comes either the way out, for a defeat, or the ride set up again, which goes on
 * where it was. The ride is over when the course has ended and the picture is dark.
 */
Flow WorldTunnelRideLoop(void)
{
    enum { START, TURN, PASSES, BATTLE_COMES, BATTLE };
    enum { FRAMES_A_TURN = 4, BATTLE_FLAG_DEFEAT = 64 };
    struct { u16 frames_left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            show_tunnel();
            world_brightness_wanted = 15;
            world_brightness = 0;
            map_change.world_flags &= (u8)~WORLD_BATTLE;
            step->at = TURN;
            // fall through
        case TURN:
            MenuDoorButtonsRead();
            WorldTrenchStep();
            WorldTunnelDraw();
            if (map_change.world_flags & WORLD_BATTLE) {
                step->at = BATTLE_COMES;
                break;
            }
            if (world_leave != WORLD_STAYS && world_brightness == 0) {
                WorldTunnelRideLeave();
                return flow_done();
            }
            k->frames_left = FRAMES_A_TURN;
            step->at = PASSES;
            // fall through
        case PASSES:
            if (flow_wait_frames(&k->frames_left) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldBrightnessStep();
            step->at = TURN;
            break;
        case BATTLE_COMES:
            if (WorldTrenchBattleMosaic() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldScreenOff();
            step->at = BATTLE;
            // fall through
        case BATTLE:
            if (BattleDoorFight() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldScreenOff();
            if (bit_get(game.battle_flags, BATTLE_FLAG_DEFEAT)) {
                WorldLeaveAfterDefeat();
            } else {
                WorldEnterAgain();
            }
            return flow_done();
        }
    }
}
