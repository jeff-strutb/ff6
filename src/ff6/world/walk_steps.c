/* Walking on the world map: steps, what the ground allows, random battles, and the pad. */
#include "ff6.h"

/* Bits of a tile's word in the table at EE:9B14. */
enum {
    TILE_BARS_WALKING = 0x0010,
    TILE_OVERGROWN = 0x0020,
    TILE_HAS_BATTLES = 0x0040
};

/* Bits of $E7, the state of walking and of scripts. */
enum {
    SCRIPT_RUNS = 0x01,
    STEP_TAKEN = 0x02,
    PARTY_MOVES = 0x08,
    IN_OVERGROWN = 0x10,
    WALKS_FREELY = 0x80
};

/* Bits of $E8, what the world map is asked for. */
enum {
    MENU_ASKED = 0x01,
    TILE_DONE = 0x08,
    BATTLE_OVER = 0x10,
    BATTLE_MET = 0x20,
    VEHICLE_ASKED = 0x40
};

/* Asks the sound program for sound effect number `number`. */
static void play_sound(u8 number)
{
    wr8(APUIO2, 0x80);
    wr8(APUIO1, number);
    wr8(APUIO0, 0x18);
}

static void screen_and_interrupts_off(void)
{
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/* Takes down the tile below and the place, for the event program to look at. The tile's word is
   always looked up in the first world's half of the table here. */
static void note_tile_below(void)
{
    u16 row, place, tile;

    row = (u16)(rd16(world_place_y) << 4) & 0xFF00;
    wr16(world_scratch_1, row);
    place = (u16)((rd16(world_place_x) >> 4) + row);
    tile = rd8(world_map + place);
    wr16(world_tile_number, tile);
    wr16(world_tile_properties, rd16(world_tile_kinds + tile * 2u));
    wr16(world_tile_x, rd16(world_place_x));
    wr16(world_tile_y, rd16(world_place_y));
}

/* What stepping onto a tile brings: events, entrances, a random battle. True when a battle was
   fought. */
static bool arrive_on_tile(void)
{
    u8 asked;
    u16 tile;

    WorldFindEvent();
    WorldFindEntrance();
    asked = rd8(world_request_flags);
    if ((asked & TILE_DONE) != 0) {
        return false;
    }
    wr8(world_request_flags, asked | TILE_DONE);
    if ((rd8(event_flags + 57) & 0x20) != 0) {
        return false;
    }
    tile = WorldTileNearParty(0, 0);
    if ((tile & TILE_HAS_BATTLES) == 0) {
        return false;
    }
    wr8(world_ground_kind, HI(tile));
    WorldKeepDirectPage();
    if (FieldDoorWorldEncounter() == 0) {
        WorldDirectPageBack();
        return false;
    }

    WorldDirectPageBack();
    wr8(map_change_event, 0);
    wr8(map_change_event + 1, 0);
    wr8(map_change_event + 2, 0);
    wr8(world_party_place, rd8(world_direct_page_kept + 224));
    wr8(world_party_place + 1, rd8(world_direct_page_kept + 226));
    set8(world_request_flags, BATTLE_MET);
    WorldWalkBattleZoom();
    WorldFieldStateBack();
    screen_and_interrupts_off();
    wr8(return_facing, rd8(world_party_facing));
    BattleDoorFight();
    screen_and_interrupts_off();
    wr8(world_request_flags, (rd8(world_request_flags) & 0xBE) | BATTLE_OVER);
    wr8(world_transport, 0);
    return true;
}

/* Lets the pad move the party. A step that was taken works on the party's health too. */
static void walk_by_pad(void)
{
    enum { SOUND_HURT = 0xEC, COARSEST = 0x78 };

    WorldWalkPad();
    if ((rd8(world_party_state) & STEP_TAKEN) == 0) {
        return;
    }
    wr8(mosaic_speed, 0);
    FieldDoorStepEffects();
    if (rd8(mosaic_speed) != 0) {
        wr8(world_mosaic_left, COARSEST);
        play_sound(SOUND_HURT);
    }
}

/* The party goes on by its speed, in 16ths of a pixel, and the map's place and scroll follow. */
static void move_party(void)
{
    u16 speed;

    speed = rd16(world_party_speed_x);
    wr16(world_party_place_x, (u16)(rd16(world_party_place_x) + speed));
    speed = rd16(world_party_speed_y);
    wr16(world_party_place_y, (u16)(rd16(world_party_place_y) + speed));

    if (rd16(world_party_speed_x) != 0 || rd16(world_party_speed_y) != 0) {
        set16(world_party_state, PARTY_MOVES);
    } else {
        clear16(world_party_state, PARTY_MOVES);
    }

    speed = rd16(world_party_speed_x);
    wr16(world_gone_x, (u16)(rd16(world_gone_x) + (u16)(speed << 4)));
    speed = rd16(world_party_speed_y);
    wr16(world_gone_y, (u16)(rd16(world_gone_y) + (u16)(speed << 4)));
    wr16(world_place_x, rd16(world_party_place_x) >> 4 & 0x0FFF);
    wr16(world_place_y, rd16(world_party_place_y) >> 4 & 0x0FFF);
}

/*
 * @routine EE:1D0E WorldWalkFrame
 * WHAT IT DOES: One frame of walking on the world map. Between two tiles the party just goes on.
 * On a tile it looks for an event, an entrance or a random battle there, then lets a running
 * script or the pad take the next step.
 * HOW: The places at $DF and $E1 have the tile in the high byte; a low byte that is not 0 means
 * the party is between tiles. Events and entrances are looked for once after each step (bit 1 of
 * $E7), and a battle only when neither was found and bit 5 of $1EB9 is off. The tile word's high
 * byte tells the battle check what ground it is. The direct page is put aside at $0A00 around that
 * check, and the party's place is taken from that copy. After a battle the routine ends at once,
 * with bit 4 of $E8 set for the main loop. What a step does to the party's health is worked out
 * by the field program; if it was harmed the pixels go coarse, with a sound.
 * WAITS: only when a battle comes: its opening waits for frames, and the battle is fought.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkFrame(void)
{
    note_tile_below();

    if (rd8(world_party_place_x) != 0 || rd8(world_party_place_y) != 0) {
        WorldMosaicEase();
    } else {
        if ((WorldTileNearParty(0, 0) & TILE_OVERGROWN) != 0) {
            set16(world_party_state, IN_OVERGROWN);
        }
        if ((rd8(world_party_state) & STEP_TAKEN) != 0) {
            clear8(world_party_state, STEP_TAKEN);
            if ((rd8(world_party_state) & SCRIPT_RUNS) == 0 && arrive_on_tile()) {
                return;
            }
        }

        if ((rd8(world_party_state) & SCRIPT_RUNS) != 0) {
            WorldWalkScriptFrame();
        }
        if ((rd8(world_party_state) & SCRIPT_RUNS) == 0) {
            walk_by_pad();
        }
    }
    move_party();
}

/* Turns the party one way and, if the next tile lets it, sets it going. `speed_place` is $E3 for
   across or $E5 for down. */
static void step_toward(u8 facing, u8 tiles_across, u8 tiles_down, u32 speed_place)
{
    enum { SPEED = 16 };
    bool backwards = tiles_across == 0xFF || tiles_down == 0xFF;

    wr8(world_party_facing, facing);
    WorldFigurePose();
    if ((rd16(world_party_state) & WALKS_FREELY) == 0) {
        u16 tile = WorldTileNearParty(tiles_across, tiles_down);

        if ((tile & TILE_BARS_WALKING) != 0) {
            return;
        }
        if ((tile & TILE_OVERGROWN) == 0) {
            clear16(world_party_state, IN_OVERGROWN);
        }
        set16(world_party_state, STEP_TAKEN);
    }
    wr16(speed_place, (u16)(backwards ? 0 - SPEED : SPEED));
    clear16(world_request_flags, TILE_DONE);
    WorldCountStep();
}

/* The start button, when it was up in the frame before, shows or hides the small map. */
static void switch_small_map(void)
{
    enum { MAP_HIDDEN = 0x0001 };
    u16 state;

    if ((rd8(world_pad_before + 1) & 0x10) != 0 || (rd8(world_pad_held + 1) & 0x10) == 0) {
        return;
    }
    state = rd16(world_flags);
    if ((state & MAP_HIDDEN) == 0) {
        wr16(world_flags, state | MAP_HIDDEN);
        WorldSmallMapHide();
        WorldSmallMapMarksHide();
    } else {
        wr16(world_flags, state & 0xFFFE);
        (void)WorldSmallMapShow();
    }
}

/* The A button on the airship's tile boards it, or starts the script that stands for it. */
static void board_airship(void)
{
    enum { EVENT_BANK = 0xCA };
    u8 party, airship;

    if ((rd8(world_scene_flags) & 0x04) == 0 || (rd8(event_flags + 55) & 0x02) == 0 || (rd8(world_buttons_new) & 0x80) == 0) {
        return;
    }
    party = rd8(world_party_place_x + 1);
    airship = rd8(world_airship_place);
    if (party != airship) {
        return;
    }
    party = rd8(world_party_place_y + 1);
    airship = rd8(world_airship_place + 1);
    if (party != airship) {
        return;
    }

    if ((rd8(event_flags + 55) & 0x04) == 0) {
        set8(world_request_flags, VEHICLE_ASKED);
        set8(world_flags, 0x0C);
    } else {
        wr8(world_script_pointer, rd8(airship_tile_script));
        wr8(world_script_pointer + 1, rd8(airship_tile_script + 1));
        wr8(world_script_pointer + 2, (u8)(rd8(airship_tile_script + 2) + EVENT_BANK));
        wr8(world_script_place, 0);
        wr8(world_script_place + 1, 0);
        set8(world_party_state, 0x40 | SCRIPT_RUNS);
    }
}

/*
 * @routine EE:1EAD WorldWalkPad
 * WHAT IT DOES: What the pad does while the party stands on a tile of the world map: take a step,
 * open the menu, show or hide the small map, board the airship.
 * HOW: Right, left, down and up are asked in that order and the first counts. The party always
 * turns, but goes only if the next tile does not bar walking; leaving overgrown ground for open
 * ground clears bit 4 of $E7. The menu opens only when no step was begun and nothing found on the
 * tile. The airship is boarded with A on its own tile, when event bit 1 of $1EB7 says it is there;
 * with bit 2 a script runs instead. In the Japanese version that is also looked at in the frame
 * that opens the menu, so both can be asked for at once; the US version leaves it then.
 * WAITS: no.
 * Entry: buttons held at $04, newly pressed at $08. Exit: the speeds at $E3 and $E5.
 */
void WorldWalkPad(void)
{
    u16 pad;

    wr16(world_party_speed_x, 0);
    wr16(world_party_speed_y, 0);
    (void)rd16(world_pad_held);
    clear16(world_party_state, WALKS_FREELY);

    pad = rd16(world_pad_held);
    if ((pad & 0x0100) != 0) {
        step_toward(1, 1, 0, world_party_speed_x);
    } else if ((pad & 0x0200) != 0) {
        step_toward(3, 0xFF, 0, world_party_speed_x);
    } else if ((pad & 0x0400) != 0) {
        step_toward(2, 0, 1, world_party_speed_y);
    } else if ((pad & 0x0800) != 0) {
        step_toward(0, 0, 0xFF, world_party_speed_y);
    }

    wr8(world_walk_speed, 0x10);
    if (rd16(world_party_speed_y) == 0 && rd16(world_party_speed_x) == 0 && (rd8(world_scene_flags) & 0x10) == 0
        && (rd8(world_buttons_new) & 0x40) != 0) {
        set8(world_request_flags, MENU_ASKED);
        set8(world_flags, 0x04);
    }

    switch_small_map();
    wr16(world_pad_before, rd16(world_pad_held));

#if !JP
    if ((rd8(world_request_flags) & MENU_ASKED) != 0) {
        return;
    }
#endif
    board_airship();
}

/*
 * @routine EE:20B3 WorldCountStep
 * WHAT IT DOES: Counts one step more, up to 9999999.
 * HOW: A 24-bit number at $1866.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldCountStep(void)
{
    enum { MOST_STEPS = 9999999 };
    u32 steps = rd16(party_steps);

    steps |= (u32)rd8(party_steps + 2) << 16;
    if (steps != MOST_STEPS) {
        steps++;
        wr16(party_steps, (u16)steps);
        wr8(party_steps + 2, (u8)(steps >> 16));
    }
}

/*
 * @routine EE:21D7 WorldTileNearParty
 * WHAT IT DOES: Tells what kind of tile lies at a distance from the party on the world map.
 * HOW: The place wraps at 256 tiles both ways. The tile's number leads into a table of one word a
 * tile, with 256 words for each world.
 * WAITS: no.
 * Entry: tiles across and down from the party, $FF for one back. Exit: the tile's bits: $10 bars
 * walking, $20 overgrown ground, $40 random battles, the high byte the kind of battle ground.
 */
u16 WorldTileNearParty(u8 across, u8 down)
{
    u16 world_words = (u16)((rd16(map_number_with_flags) & 0x00FF) << 9);
    u16 column, place, tile;

    wr16(world_scratch_7, world_words);
    column = (u16)(across + rd16(world_party_place_x + 1)) & 0x00FF;
    wr16(world_scratch_1, column);
    place = (u16)((u16)(down + rd16(world_party_place_y + 1)) << 8);
    place = (u16)(place + column);
    tile = rd8(world_map + place);
    return rd16(world_tile_kinds + (u16)(tile * 2 + world_words));
}
