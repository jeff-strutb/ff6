/* The ride through the tunnel: the loop that runs it. */
#include "ff6.h"

/* Picture, interrupts and table channels off. */
static void screen_off(void)
{
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine EE:04B1 WorldTunnelRideLoop
 * WHAT IT DOES: Runs the ride through the tunnel from start to end, with the battles on the way.
 * HOW: The tunnel is a picture drawn anew by the program for each frame and shown on a turning
 * layer. Sprites are cleared, the screen timer is set, only the first layer is shown, and the
 * interrupts go on. Each turn reads the buttons, takes a step of the ride and draws the tunnel.
 * Bit 1 of $11F6 means a battle: a mosaic, direct page aside, the battle, then either the way
 * out for bit 0 of $1DD1 or the ride set up again, which goes on where it was. $19 not 0 is the
 * end, once the picture is dark.
 * WAITS: for the vertical blank before the picture is switched on; each turn until four frames
 * have been counted at $FA.
 * Entry: the tunnel's pictures loaded. Exit: nothing.
 */
void WorldTunnelRideLoop(void)
{
    enum { BATTLE = 0x02, FRAMES_A_TURN = 4 };
    u8 light, goal;

    WorldSpritesHide();
    WorldSpriteSizesMap();
    wr8(world_brightness_wanted, 0x0F);
    wr8(world_brightness, 0);
    wr8(world_frames_passed, 0);
    clear8(world_flags, BATTLE);
    wr8(VTIMEL, 0xD0);
    wr8(VTIMEH, 0);
    wr8(HTIMEL, 0x40);
    wr8(HTIMEH, 0);
    (void)rd8(TIMEUP);
    wr8(TM, 0x01);
    wr8(TS, 0);
    do {
        (void)rd8(RDNMI);
    } while (!(rd8(HVBJOY) & 0x80));
    wr8(INIDISP, 0);
    wr8(NMITIMEN, 0xB1);

    for (;;) {
        MenuDoorButtonsRead();
        WorldTrenchStep();
        WorldTunnelDraw();
        if (rd8(world_flags) & BATTLE) {
            WorldTrenchBattleMosaic();
            WorldKeepDirectPage();
            screen_off();
            BattleDoorFight();
            screen_off();
            if (rd8(battle_flags + 8) & 0x01) {
                WorldLeaveAfterDefeat();
                return;
            }
            WorldTunnelRideSetUp();
            return;
        }
        if (rd8(world_leave_asked) != 0 && rd8(world_brightness) == 0) {
            WorldTunnelRideLeave();
            return;
        }
        while (rd8(world_vblank_word_1) < FRAMES_A_TURN) {
        }
        light = rd8(world_brightness);
        goal = rd8(world_brightness_wanted);
        if (light > goal) {
            light--;
        } else if (light < goal) {
            light++;
        }
        wr8(world_brightness, light);
    }
}
