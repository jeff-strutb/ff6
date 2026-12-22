/* The two main loops of the world map: in the air or on a mount, and on foot. */
#include "ff6.h"

enum {
    IN_VBLANK = 0x80,
    SCREEN_OFF = 0x80,
    INTERRUPTS_ON = 0xB1, /* vertical blank, screen timer by line and dot, pads */
    FULL_LIGHT = 0x0F,
    LINES = 0xE0,
    SEA_FLOOR_MAP = 2,

    /* $11F6 */
    NO_SMALL_MAP = 0x01,
    BATTLE = 0x02,
    CHANGE_SCENE = 0x10,
    EVENT_AFTER_BATTLE = 0x20,
    PLACE_ANEW = 0x40,

    /* $E7 */
    SCRIPT_RUNS = 0x01,
    SCRIPT_TOP_BIT_ADDED = 0x40
};

/* Until the screen is in its vertical blank. */
static void wait_vblank(void)
{
    do {
        (void)rd8(RDNMI);
    } while (!(rd8(HVBJOY) & IN_VBLANK));
}

/* Until the vertical blank interrupt has raised $24. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) {
    }
    wr8(world_frames_passed, 0);
}

/* The brightness goes one step nearer to where it should be. */
static void step_light(void)
{
    u8 light = rd8(world_brightness);
    u8 goal = rd8(world_brightness_wanted);

    if (light > goal) {
        light--;
    } else if (light < goal) {
        light++;
    }
    wr8(world_brightness, light);
}

/* An event may have left a world script to run: its address goes from $11FD to $EA. Bank bit 7
   may be missing, which bit 6 of $E7 remembers. */
static void take_script(void)
{
    u8 low, middle, bank;

    low = rd8(map_change_event);
    wr8(world_script_pointer, low);
    middle = rd8(map_change_event + 1);
    wr8(world_script_pointer + 1, middle);
    bank = rd8(map_change_event + 2);
    wr8(world_script_pointer + 2, bank);
    if (low == 0 && middle == 0 && bank == 0) {
        return;
    }
    wr8(world_script_place, 0);
    wr8(world_script_place + 1, 0);
    if (bank & 0x80) {
        wr8(world_party_state, (u8)((rd8(world_party_state) | SCRIPT_RUNS) & ~SCRIPT_TOP_BIT_ADDED));
    } else {
        wr8(world_script_pointer + 2, bank | 0x80);
        set8(world_party_state, SCRIPT_RUNS | SCRIPT_TOP_BIT_ADDED);
    }
}

/* How many lines the ground takes: half the lean, whichever way it goes, on top of $85. */
static void set_ground_lines(void)
{
    u16 lean = rd16(world_lean);

    if (lean & 0x8000) {
        lean = (u16)~lean;
    }
    lean >>= 1;
    wr16(world_ground_lines, (u16)(lean + rd16(world_ground_lines_level)));
}

/* Picture, interrupts and table channels off. */
static void screen_off(void)
{
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/* Where the airship or the mount starts from. */
static void start_ride(void)
{
    u16 heading;

    wr16(world_unread_setting, 0x0020);
    heading = rd16(world_start_heading);
    if (heading & 0x8000) {
        wr16(world_heading, heading & 0x7FFF);
        wr16(world_start_heading, 0);
        wr16(world_height, rd16(world_start_height));
    } else {
        wr16(world_heading, 0);
    }
    wr16(world_scale, 0xA000);
    wr16(world_scale_copy, 0xA000);
    wr16(world_distance_first, 0x0000);
    wr16(world_distance_last, 0xFF00);
    wr16(world_brightness_wanted, FULL_LIGHT);
    wr16(world_brightness, 0);
    set_ground_lines();
    take_script();
}

static void set_ride_colour_math(void)
{
    wr8(CGADSUB, rd8(map_number_with_flags) == SEA_FLOOR_MAP ? 0x83 : 0x03);
}

/*
 * @routine EE:0018 WorldRideLoop
 * WHAT IT DOES: The world map while the party flies, rides, or drifts along the sea floor: sets
 * the view up and runs it frame by frame, until a battle, a landing or an event ends it.
 * HOW: Builds the table channels, the slope table, the sprites and the empty layers. Unless the
 * party comes straight back from a battle, sets heading, height, view and brightness, and takes
 * over a script an event has left. Then switches the interrupts on and, if $11F6 asks, plays the
 * change from one way of travelling to the other. Each frame: buttons, sky, horizon, movement,
 * the ground's tables, sprites, small map, the next strip of map. Bit 1 of $11F6 means a battle:
 * direct page aside, battle, then either the way out for bit 0 of $1DD1 or the world map set up
 * again, with the event at EE:B27B if one is due. Bits in $19 end the ride: $FF for an event,
 * bit 0 while the airship sinks, bit 2 when it is down. View number 4 at $20 is the sea floor,
 * whose map is smaller and has its own strip routine.
 * WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
 * Entry: the world's map and pictures loaded, $20 the kind of view. Exit: nothing.
 */
void WorldRideLoop(void)
{
    enum { VIEW_MOUNT = 2, VIEW_SEA_FLOOR = 4, LEAVE_FOR_EVENT = 0xFF, SINKS = 0x01, IS_DOWN = 0x04 };
    u16 flags;
    u8 leaving;

    WorldSetUpChannelsRide();
    WorldBuildSlopeTable();
    WorldClearColumnShifts();
    WorldSpritesInit();
    WorldSpriteSizesMapBoot();
    WorldClearSkyLayer();
    WorldSpritePicturesLoad();
    WorldPicturesClear();
    wr16(world_row_to_send, 0x8000);
    wr16(world_column_to_send, 0x8000);
    flags = rd16(world_flags);
    if (flags & PLACE_ANEW) {
        wr16(world_flags, flags & 0xFFBF);
        start_ride();
    } else if (!(flags & BATTLE)) {
        start_ride();
    }

    wr8(HTIMEL, 0xC8);
    wr8(INIDISP, SCREEN_OFF);
    wait_vblank();
    wr8(NMITIMEN, INTERRUPTS_ON);
    wait_frame();
    if (rd8(world_flags) & CHANGE_SCENE) {
        WorldAirshipClimb();
    }
    flags = rd8(world_flags) & (0xFF & ~BATTLE);
    wr8(world_flags, (u8)flags);
    if (!(flags & NO_SMALL_MAP)) {
        (void)WorldSmallMapShow();
    }
    wait_vblank();
    wr8(BGMODE, 2);
    wait_frame();

    for (;;) {
        wr8(BGMODE, 2);
        set_ride_colour_math();
        MenuDoorButtonsRead();
        wr8(BG2HOFS, rd8(world_backdrop_x));
        wr8(BG2HOFS, rd8(world_backdrop_x + 1));
        WorldSkyLeanColumns();
        WorldSkyLeanLines();
        wr16(VTIMEL, (u16)(LINES - rd16(world_ground_lines)));
        WorldFlightStep();

        if (rd16(world_flags) & BATTLE) {
            WorldFlightBattleFade();
            WorldKeepDirectPage();
            screen_off();
            BattleDoorFight();
            screen_off();
            if (rd8(battle_flags + 8) & 0x01) {
                WorldLeaveAfterDefeat();
                return;
            }
            if (rd8(world_flags) & EVENT_AFTER_BATTLE) {
                if (rd8(battle_flags + 9) & 0x01) {
                    wr8(map_change_event, rd8(world_script_flight_battle));
                    wr8(map_change_event + 1, rd8(world_script_flight_battle + 1));
                    wr8(map_change_event + 2, (u8)(rd8(world_script_flight_battle + 2) + 0x4A));
                }
                wr8(world_flags, (u8)((rd8(world_flags) & ~EVENT_AFTER_BATTLE) | PLACE_ANEW));
            }
            WorldEnterAgain();
            return;
        }

        set_ground_lines();
        WorldHorizonLeanSprites();
        WorldGroundPerspective();
        WorldPictureRoutinesRun();
        WorldPicturesDrawMap();
        if (!(rd16(world_flags) & NO_SMALL_MAP)) {
            WorldSmallMapMarks();
        }
        if (rd16(world_view_mode) == VIEW_SEA_FLOOR) {
            WorldGroundScrollSmall();
        } else {
            WorldGroundScrollLarge();
            WorldMoveSea();
        }

        if (rd8(world_leave_asked) == LEAVE_FOR_EVENT) {
            WorldFlightFadeOut();
            WorldRideLeave();
            return;
        }
        leaving = rd8(world_leave_asked);
        if (leaving != 0) {
            if (leaving & SINKS) {
                WorldAirshipSink();
            }
            if (rd8(world_leave_asked) & IS_DOWN) {
                set8(world_flags, 0x1C);
                if (rd8(world_view_mode) != VIEW_MOUNT) {
                    WorldAirshipDescend();
                }
                WorldRideLeave();
                return;
            }
        }
        wait_frame();
        step_light();
    }
}

/* The one of the party being played who stands foremost: his number at $5A. */
static void find_leader(void)
{
    enum { CHARACTERS = 16, IS_THERE = 0x40, PARTY = 0x07 };
    u16 who;

    wr8(world_scratch_1, 4);
    for (who = 0; who != CHARACTERS; who++) {
        u8 flags = rd8(character_flags + who);
        u8 place;

        if (!(flags & IS_THERE) || (flags & PARTY) != rd8(party_number)) {
            continue;
        }
        place = (rd8(character_flags + who) >> 3) & 3;
        if (place < rd8(world_scratch_1)) {
            wr8(world_scratch_1, place);
            wr16(world_scratch_2, who);
        }
    }
}

/*
 * @routine EE:0251 WorldWalkLoop
 * WHAT IT DOES: The world map while the party is on foot: sets the view up and runs it frame by
 * frame, until the menu, a battle, the airship, a way in or an event ends it.
 * HOW: Builds the table channels, clears sprites and layers, sets a view that does not turn and
 * takes over a script an event has left; the menu may have answered 2, which starts the script
 * at EE:B26C instead. The leader is the character of the party in play with the lowest place;
 * his picture and palette go to $11FB and $11FC. If nobody is found $5A keeps what it had. Then
 * the interrupts go on and each frame reads the buttons, moves the party, and looks at $E8:
 * bit 0 opens the menu unless bit 4 of $E9 forbids it, bit 6 goes on board the airship, bit 4
 * comes after a battle, with its two ways out in $1DD1 bits 0 and 7. Otherwise the ground,
 * sprites, small map and the next strip of map are done; $19 not 0 is the way out, by way of the
 * faster or the slower fade.
 * WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
 * Entry: the world's map and pictures loaded, $20 the kind of view. Exit: nothing.
 */
void WorldWalkLoop(void)
{
    enum {
        MENU_SENT_SCRIPT = 2, CHARACTER_BYTES = 0x25,
        ASKS_MENU = 0x01, AFTER_BATTLE = 0x10, GOES_ON_BOARD = 0x40, /* $E8 */
        MENU_FORBIDDEN = 0x10 /* $E9 */
    };
    u16 lean;
    u8 asked, outcome, leaving;

    WorldSetUpChannelsWalk();
    WorldSpritesHide();
    WorldSpriteSizesFlight();
    WorldClearSkyLayer();
    WorldSpritePicturesLoad();
    WorldPicturesClear();
    wr16(world_row_to_send, 0x8000);
    wr16(world_column_to_send, 0x8000);
    wr16(world_unread_setting, 0x0020);
    wr16(world_heading, 0);
    wr16(world_scale, 0x9000);
    wr16(world_scale_copy, 0x9000);
    wr16(world_distance_first, 0x8FFF);
    wr16(world_distance_last, 0xFFFF);
    wr16(world_brightness_wanted, FULL_LIGHT);
    wr16(world_brightness, 0);
    lean = rd16(world_lean);
    if (lean & 0x8000) {
        lean = (u16)-lean;
    }
    lean >>= 1;
    wr16(world_ground_lines, (u16)(lean + rd16(world_ground_lines_level)));

    take_script();
    if (rd8(menu_answer) == MENU_SENT_SCRIPT) {
        wr8(world_script_pointer, rd8(world_script_after_menu));
        wr8(world_script_pointer + 1, rd8(world_script_after_menu + 1));
        wr8(world_script_pointer + 2, (u8)(rd8(world_script_after_menu + 2) + 0xCA));
        wr8(world_script_place, 0);
        wr8(world_script_place + 1, 0);
        set8(world_party_state, SCRIPT_RUNS | SCRIPT_TOP_BIT_ADDED);
        wr8(menu_answer, 0);
    }

    find_leader();
    wr8(WRMPYA, rd8(world_scratch_2));
    wr8(WRMPYB, CHARACTER_BYTES);
    wr8(world_leader_pictures, rd8(character_sprite + rd16(RDMPYL)));
    wr8(world_leader_colors, rd8(saved_palettes + rd16(world_scratch_2)) >> 1);

    wr8(HTIMEL, 0xC8);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 0x90);
    wr8(VTIMEH, 0);
    wait_vblank();
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, INTERRUPTS_ON);
    wait_frame();
    if (rd8(world_flags) & CHANGE_SCENE) {
        WorldAirshipTouchDown();
    }
    if (!(rd8(world_flags) & NO_SMALL_MAP)) {
        (void)WorldSmallMapShow();
    }

    for (;;) {
        wr8(CGADSUB, rd8(world_view_mode) == 4 ? 0xA3 : 0x63);
        MenuDoorButtonsRead();
        WorldWalkFrame();

        if (!(rd8(world_scene_flags) & MENU_FORBIDDEN) && (rd8(world_request_flags) & ASKS_MENU)) {
            WorldWalkFadeOut();
            wr8(INIDISP, 0x8F);
            wr8(HDMAEN, 0);
            wr8(menu_request, 0);
            wr8(menu_operand, 0x80);
            wr8(NMITIMEN, 0);
            wr8(map_change_event, 0);
            wr8(map_change_event + 1, 0);
            wr8(map_change_event + 2, 0);
            wr8(world_party_place, rd8(world_party_place_x + 1));
            wr8(world_party_place + 1, rd8(world_party_place_y + 1));
            wr8(return_facing, rd8(world_party_facing));
            WorldFieldStateBack();
            MenuDoorOpen();
            WorldEnterAgain();
            return;
        }
        clear8(world_scene_flags, MENU_FORBIDDEN);

        if (rd8(world_request_flags) & GOES_ON_BOARD) {
            set8(world_flags, CHANGE_SCENE);
            WorldAirshipLiftOff();
            wr8(INIDISP, 0x8F);
            wr8(HDMAEN, 0);
            wr8(map_change_event, 0);
            wr8(map_change_event + 1, 0);
            wr8(map_change_event + 2, 0);
            wr8(world_party_place, rd8(world_party_place_x + 1));
            wr8(world_party_place + 1, rd8(world_party_place_y + 1));
            WorldFieldStateBack();
            WorldLoadAirship();
            return;
        }

        asked = rd8(world_request_flags);
        if (asked & AFTER_BATTLE) {
            outcome = rd8(battle_flags + 8);
            if (outcome & 0x01) {
                WorldLeaveAfterDefeat();
                return;
            }
            if (outcome & 0x80) {
                wr8(map_change_event, rd8(world_script_walk_battle));
                wr8(map_change_event + 1, rd8(world_script_walk_battle + 1));
                wr8(map_change_event + 2, (u8)(rd8(world_script_walk_battle + 2) + 0x4A));
            }
            WorldEnterAgain();
            return;
        }

        wr16(world_ground_lines, LINES);
        WorldGroundMatrixLevel();
        set16(world_scene_flags, 0x0004);
        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
        if (!(rd16(world_flags) & NO_SMALL_MAP)) {
            WorldSmallMapMarks();
        }
        WorldGroundScrollLarge();
        WorldMoveSea();

        leaving = rd8(world_leave_asked);
        if (leaving != 0) {
            if (leaving & 0x80) {
                WorldWalkFadeOutSlow();
            } else {
                WorldWalkFadeOut();
            }
            WorldWalkLeave();
            return;
        }
        wait_frame();
        step_light();
    }
}
