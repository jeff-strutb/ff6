/* Walking on the world map: steps, what the ground allows, random battles, and the pad. */
#include "battle/battle.h"
#include "data/bonus_tables.h"
#include "field/field.h"
#include "input/pads.h"
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

u16 world_party_place_x, world_party_place_y;
WorldPartyState world_party_state;
WorldRequests world_requests;
u16 world_tile_properties;

/* The ground below. */
static void note_tile_below(void)
{
    u8 tile = world_map[world_place_y / WORLD_SQUARE][world_place_x / WORLD_SQUARE];

    world_tile_properties = world_tile_kinds[game.map][tile];
}

/* Whether the party stands on a square, and not between two. */
static bool party_on_square(void)
{
    return (world_party_place_x & 0xFF) == 0 && (world_party_place_y & 0xFF) == 0;
}

/* The bonus content: whoever has felled enough Cactrots meets the big one on a square in the desert. */
static bool big_cactus_comes(void)
{
    enum { COLUMN = 0x3F, ROW = 0xC0, BACKGROUND = 0x2F };

    if (game.map != WORLD_OF_RUIN || world_party_place_x >> 8 != COLUMN || world_party_place_y >> 8 != ROW
        || bit_get(game.espers, ESPER_CACTUAR) || game.cactuses != CACTUSES_WANTED) {
        return false;
    }
    battle_request = (BattleRequest){ .formation = FORMATION_BIG_CACTUS, .background = BACKGROUND };
    return true;
}

/* What stepping onto a square brings: events, entrances, a random battle. True when a battle comes. */
static bool arrive_on_tile(void)
{
    u16 ground;

    WorldFindEvent();
    WorldFindEntrance();
    if (world_requests.tile_done) {
        return false;
    }
    world_requests.tile_done = true;
    if (event_flag(FLAG_NO_RANDOM_BATTLES)) {
        return false;
    }
    ground = WorldTileNearParty(0, 0);
    if ((ground & GROUND_BATTLES) == 0) {
        return false;
    }
    map_change.ground_kind = ground >> GROUND_KIND_SHIFT & GROUND_KIND;
    return big_cactus_comes() || FieldDoorWorldEncounter();
}

/* From the battle's opening to its end; the world map is then loaded anew. */
static Flow meet_battle(void)
{
    enum { MEETS, OPENS, FIGHTS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case MEETS:
        map_change.script = NO_SCRIPT;
        map_change.script_is_worlds = false;
        game.world_place = (MapPlace){ (u8)(world_party_place_x >> 8), (u8)(world_party_place_y >> 8) };
        world_requests.battle_met = true;
        step->at = OPENS;
        // fall through
    case OPENS:
        if (WorldWalkBattleZoom() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        WorldScreenOff();
        game.return_facing = world_party_facing;
        game.returned_to_parent = false;
        step->at = FIGHTS;
        // fall through
    case FIGHTS:
        if (BattleDoorFight() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        WorldScreenOff();
        world_requests.menu = false;
        world_requests.board_airship = false;
        world_requests.battle_over = true;
        map_change.how = TRAVEL_ON_FOOT;
    }
    return flow_done();
}

/* Lets the pad move the party. A step that was taken works on the party's health too. */
static void walk_by_pad(void)
{
    enum { SOUND_HURT = 0xEC, COARSEST = 0x78 };

    WorldWalkPad();
    if (!world_party_state.step_taken) {
        return;
    }
    map_change.mosaic_speed = 0;
    FieldDoorStepEffects();
    if (map_change.mosaic_speed != 0) {
        world_mosaic_left = COARSEST;
        SoundSendDirect(SOUND_EFFECT, SOUND_HURT, SOUND_MIDDLE, 0);
    }
}

/* The party goes on by its speed, and the view follows. The places go round at the map's edge. */
static void move_party(void)
{
    world_party_place_x = (u16)(world_party_place_x + world_party_speed_x);
    world_party_place_y = (u16)(world_party_place_y + world_party_speed_y);
    world_party_state.moves = world_party_speed_x != 0 || world_party_speed_y != 0;
    ground_view_follow_party();
}

void ground_view_follow_party(void)
{
    enum { PARTS_A_DOT = 16 };          /* 256ths of a square in a dot */

    world_place_x = (u32)(world_party_place_x / PARTS_A_DOT) * WORLD_DOT;
    world_place_y = (u32)(world_party_place_y / PARTS_A_DOT) * WORLD_DOT;
}

/* Has the world map begin a script of its own. */
void ground_script_start(u32 script)
{
    world_script = script;
    world_party_state.script_runs = true;
    world_party_state.script_stays_here = true;
}

/*
 * @routine EE:1D0E WorldWalkFrame
 * WHAT IT DOES: One frame of walking on the world map. Between two squares the party just goes on. On a square it
 * looks for an event, an entrance or a random battle there, then lets a running script or the pad take the next step.
 * HOW: Events and entrances are looked for once after each step, and a battle only when neither was found and no event
 * flag keeps battles away. After a battle the routine ends at once. What a step does to the party's health is worked
 * out by the field; if it was harmed the blocks go coarse, with a sound.
 */
Flow WorldWalkFrame(void)
{
    enum { WALKS, FIGHTS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == WALKS) {
        note_tile_below();
        if (!party_on_square()) {
            WorldMosaicEase();
        } else {
            if (WorldTileNearParty(0, 0) & GROUND_HIDES) {
                world_party_state.half_hidden = true;
            }
            if (world_party_state.step_taken) {
                world_party_state.step_taken = false;
                if (!world_party_state.script_runs && arrive_on_tile()) {
                    step->at = FIGHTS;
                }
            }
        }
    }
    if (step->at == FIGHTS) {
        return meet_battle() == FLOW_WAITS ? FLOW_WAITS : flow_done();
    }

    if (party_on_square()) {
        if (world_party_state.script_runs) {
            WorldWalkScriptFrame();
        }
        if (!world_party_state.script_runs) {
            walk_by_pad();
        }
    }
    move_party();
    return flow_done();
}

/* Turns the party one way and, if the next square lets it, sets it going at `speed`. */
static void step_toward(WorldFacing facing, int across, int down)
{
    enum { SPEED = 16 };
    u16 ground;

    world_party_facing = facing;
    WorldFigurePose();
    ground = WorldTileNearParty(across, down);
    if (ground & GROUND_BARS_WALKING) {
        return;
    }
    if ((ground & GROUND_HIDES) == 0) {
        world_party_state.half_hidden = false;
    }
    world_party_state.step_taken = true;
    world_party_speed_x = (s16)(across * SPEED);
    world_party_speed_y = (s16)(down * SPEED);
    world_requests.tile_done = false;
    WorldCountStep();
}

/* The start button, when it was up in the frame before, shows or hides the small map. */
static void switch_small_map(void)
{
    if ((world_pad_before & BUTTON_START) || !(buttons.bare & BUTTON_START)) {
        return;
    }
    map_change.world_flags ^= WORLD_SMALL_MAP_HIDDEN;
    if (map_change.world_flags & WORLD_SMALL_MAP_HIDDEN) {
        WorldSmallMapHide();
        WorldSmallMapMarksHide();
    } else {
        WorldSmallMapShow();
    }
}

/* Whether the party stands where the airship does. */
bool world_airship_here(void)
{
    return world_walk_drawn && event_flag(FLAG_AIRSHIP_THERE) && world_party_place_x >> 8 == game.airship_place.x
        && world_party_place_y >> 8 == game.airship_place.y;
}

/* The A button on the airship's square boards it, or starts the script that stands for it. */
static void board_airship(void)
{
    if (!(buttons.pressed & BUTTON_A) || !world_airship_here()) {
        return;
    }
    if (event_flag(FLAG_AIRSHIP_HAS_SCRIPT)) {
        ground_script_start(world_ground_scripts->airship_tile);
    } else {
        world_requests.board_airship = true;
        map_change.world_flags |= WORLD_MAP_KEPT | WORLD_TILES_KEPT;
    }
}

/*
 * @routine EE:1EAD WorldWalkPad
 * WHAT IT DOES: What the pad does while the party stands on a square of the world map: take a step, open the menu,
 * show or hide the small map, board the airship.
 * HOW: Right, left, down and up are asked in that order and the first counts. The party always turns, but goes only if
 * the next square does not bar walking. The menu opens only when no step was begun and nothing was found on the
 * square. The airship is boarded with A on its own square, when an event flag says it is there; with a second flag a
 * script runs instead. In the frame that opens the menu it cannot be boarded.
 */
void WorldWalkPad(void)
{
    enum { WALKING_SPEED = 16 };

    world_party_speed_x = 0;
    world_party_speed_y = 0;

    if (buttons.bare & BUTTON_RIGHT) {
        step_toward(WORLD_RIGHT, 1, 0);
    } else if (buttons.bare & BUTTON_LEFT) {
        step_toward(WORLD_LEFT, -1, 0);
    } else if (buttons.bare & BUTTON_DOWN) {
        step_toward(WORLD_DOWN, 0, 1);
    } else if (buttons.bare & BUTTON_UP) {
        step_toward(WORLD_UP, 0, -1);
    }

    world_walk_speed = WALKING_SPEED;
    if (world_party_speed_x == 0 && world_party_speed_y == 0 && !world_found_on_tile && (buttons.pressed & BUTTON_X)) {
        world_requests.menu = true;
        map_change.world_flags |= WORLD_MAP_KEPT;
    }

    switch_small_map();
    world_pad_before = buttons.bare;

    if (!world_requests.menu) {
        board_airship();
    }
}

/*
 * @routine EE:20B3 WorldCountStep
 * WHAT IT DOES: Counts one step more, up to 9999999.
 */
void WorldCountStep(void)
{
    enum { MOST_STEPS = 9999999 };

    if (game.steps != MOST_STEPS) {
        game.steps++;
    }
}

/*
 * @routine EE:21D7 WorldTileNearParty
 * WHAT IT DOES: Tells what the ground is like at a distance from the party on the world map, which goes round at its
 * edges.
 */
u16 WorldTileNearParty(int across, int down)
{
    u8 column = (u8)((world_party_place_x >> 8) + across);
    u8 row = (u8)((world_party_place_y >> 8) + down);

    return world_tile_kinds[game.map][world_map[row][column]];
}
