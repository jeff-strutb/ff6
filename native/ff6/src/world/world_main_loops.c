/* The two main loops of the world map: in the air or on a mount, and on foot. */
#include "battle/battle.h"
#include "data/bonus_tables.h"
#include "menu/menu.h"
#include "system/game.h"
#include "system/quick_save.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

/* An event, or the world map itself before a battle, may have left a world script to run. */
static void take_script(void)
{
    world_script = map_change.script;
    if (map_change.script != NO_SCRIPT) {
        world_party_state.script_runs = true;
        world_party_state.script_stays_here = map_change.script_is_worlds;
    }
}

static void leave_script(u32 script, bool is_worlds)
{
    map_change.script = script;
    map_change.script_is_worlds = is_worlds;
}

/* The ground takes half the lean more than its level lines, whichever way it goes. In a wide picture the horizon goes
   on rising past the side of the screen, and there is ground for that, but no more than OVER_MOST lines. */
static void set_ground_lines(void)
{
    enum { OVER_MOST = 10 };
    int lean = world_view.lean < 0 ? -world_view.lean : world_view.lean;
    int over = view.margin > 0 ? (lean * (view.margin + 8) + SCREEN_WIDTH - 1) / SCREEN_WIDTH : 0;

    world_view.ground.lines = (u16)(world_view.ground_lines_level + lean / 2);
    world_view.ground.lines_over = (u16)(over < OVER_MOST ? over : OVER_MOST);
}

static void lights_go_up(void)
{
    world_brightness_wanted = WORLD_FULL_LIGHT;
    world_brightness = 0;
}

static bool small_map_wanted(void)
{
    return !(map_change.world_flags & WORLD_SMALL_MAP_HIDDEN);
}

/* ---- in the air, on a mount and along the sea floor ---- */

/* Where the airship or the mount starts from. */
static void start_ride(void)
{
    if (map_change.has_heading) {
        world_heading_set(map_change.heading);
        world_flight.height = map_change.height;
        map_change.has_heading = false;
    } else {
        world_heading_set(0);
    }
    world_view.ground.scale = 0xA000;
    world_view.ground.distance_first = 0;
    world_view.ground.distance_last = 0xFF00;
    lights_go_up();
    set_ground_lines();
    take_script();
}

/* After a battle the flight goes on where it was, unless the view is asked for anew. */
static void set_up_ride(void)
{
    WorldSpritesInit();
    WorldSpriteSizesMap();
    WorldClearSkyLayer();
    WorldPicturesClear();
    if ((map_change.world_flags & WORLD_VIEW_ANEW) || !(map_change.world_flags & WORLD_BATTLE)) {
        map_change.world_flags &= (u8)~WORLD_VIEW_ANEW;
        start_ride();
    }
    picture.off = true;
}

/* The sky and the horizon for this frame. On the sea floor the other screen's colours are taken away, not added. */
static void show_sky(void)
{
    picture.mode = 2;
    picture.math_subtract = game.map == WORLD_SEA_FLOOR;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    WorldSkyLeanColumns();
    WorldSkyLeanLines();
    WorldGroundFromLine(world_ground_first_line());
}

/* Ground, sprites and small map for the next frame. */
static void draw_ride(void)
{
    set_ground_lines();
    WorldHorizonLeanSprites();
    WorldGroundPerspective();
    WorldPictureRoutinesRun();
    WorldPicturesDrawMap();
    if (small_map_wanted()) {
        WorldSmallMapMarks();
    }
    if (world_view_mode == VIEW_SEA_FLOOR) {
        WorldGroundScrollSmall();
    } else {
        WorldGroundScrollLarge();
        WorldMoveSea();
    }
}

/* What a battle met in the air leads to: the end, or the world map again, with a script if its flags ask for one. */
static void after_flight_battle(void)
{
    WorldScreenOff();
    if (bit_get(game.battle_flags, BATTLE_FLAG_LOST)) {
        WorldLeaveAfterDefeat();
        return;
    }
    if (map_change.world_flags & WORLD_EVENT_AFTER_BATTLE) {
        if (bit_get(game.battle_flags, BATTLE_FLAG_SKY_ENEMY)) {
            leave_script(world_flight_scripts->flight_battle, true);
        }
        map_change.world_flags &= (u8)~WORLD_EVENT_AFTER_BATTLE;
        map_change.world_flags |= WORLD_VIEW_ANEW;
    }
    WorldEnterAgain();
}

/*
 * @routine EE:0018 WorldRideLoop
 * WHAT IT DOES: The world map while the party flies, rides, or drifts along the sea floor: sets the view up and runs
 * it frame by frame, until a battle, a landing or a script ends it.
 * HOW: Each frame: buttons, sky, horizon, movement, ground, sprites, small map, the next strip of the map. When the
 * airship sinks to land the frames go on until it is down; then, with a chocobo or without, the change to walking is
 * noted, and the map and its tiles are kept for it.
 */
Flow WorldRideLoop(void)
{
    enum { START, BLACK, SEEN_FIRST, CLIMBS, READY, SEEN, FRAME, MOVES, BATTLE_FADE, BATTLE, FADES, DESCENDS, LEAVES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case START:
            set_up_ride();
            step->at = BLACK;
            return flow_wait();
        case BLACK:
            step->at = SEEN_FIRST;
            return flow_wait();
        case SEEN_FIRST:
            step->at = map_change.world_flags & WORLD_CHANGE_SHOWN ? CLIMBS : READY;
            break;
        case CLIMBS:
            if (WorldAirshipClimb() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = READY;
            break;
        case READY:
            map_change.world_flags &= (u8)~WORLD_BATTLE;
            if (small_map_wanted()) {
                WorldSmallMapShow();
            }
            step->at = FRAME;
            return flow_wait();

        case SEEN:
            WorldBrightnessStep();
            step->at = FRAME;
            break;
        case FRAME:
            MenuDoorButtonsRead();
            show_sky();
            step->at = MOVES;
            break;
        case MOVES:
            if (WorldFlightStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (map_change.world_flags & WORLD_BATTLE) {
                step->at = BATTLE_FADE;
                break;
            }
            draw_ride();
            if (world_leave == WORLD_LEAVES_BY_SCRIPT) {
                step->at = FADES;
                break;
            }
            if (world_leave == WORLD_LANDS) {
                WorldAirshipSink();
            }
            if (world_leave == WORLD_LANDED) {
                map_change.world_flags |= WORLD_MAP_KEPT | WORLD_TILES_KEPT | WORLD_CHANGE_SHOWN;
                step->at = world_view_mode == VIEW_CHOCOBO ? LEAVES : DESCENDS;
                break;
            }
            step->at = SEEN;
            quick_place = QUICK_ON_WORLD;
            return flow_wait();

        case BATTLE_FADE:
            if (WorldFlightBattleFade() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldScreenOff();
            step->at = BATTLE;
            break;
        case BATTLE:
            if (BattleDoorFight() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            after_flight_battle();
            return flow_done();

        case FADES:
            if (WorldFlightFadeOut() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = LEAVES;
            break;
        case DESCENDS:
            if (WorldAirshipDescend() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = LEAVES;
            break;
        case LEAVES:
            if (WorldRideLeave() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            return flow_done();
        }
    }
}

/* ---- on foot ---- */

/* Pictures and colours of the leader: the one of the party being played who stands foremost. */
static void choose_leader(void)
{
    int leader = -1;

    for (int who = 0; who < CHARACTERS; who++) {
        const CharacterPlace *place = &game.places[who];

        if (place->present && place->party == game.party && (leader < 0 || place->slot < game.places[leader].slot)) {
            leader = who;
        }
    }
    if (leader >= 0) {
        map_change.leader_pictures = game.characters[leader].sprite;
        map_change.leader_colours = game.character_palettes[leader];
    }
}

static void set_up_walk(void)
{
    enum { MENU_WANTS_SCRIPT = 2 };

    WorldSpritesHide();
    WorldSpriteSizesFlight();
    WorldClearSkyLayer();
    WorldPicturesClear();
    world_heading_set(0);
    world_view.ground.scale = 0x9000;
    world_view.ground.distance_first = 0x8FFF;
    world_view.ground.distance_last = 0xFFFF;
    lights_go_up();
    set_ground_lines();

    take_script();
    if (menu_request.answer == MENU_WANTS_SCRIPT) {
        ground_script_start(world_flight_scripts->after_menu);
        menu_request.answer = 0;
    }
    choose_leader();
    picture.off = true;
}

/* The party's square is where the world map goes on when it comes back to it. No script waits there. */
static void keep_place(void)
{
    leave_script(NO_SCRIPT, false);
    game.world_place = (MapPlace){ (u8)(world_party_place_x / 256), (u8)(world_party_place_y / 256) };
}

static void ask_for_menu(void)
{
    enum { MAIN_MENU = 0, ON_WORLD_MAP = 0x80 };

    WorldScreenOff();
    menu_request.which = MAIN_MENU;
    menu_request.operand = ON_WORLD_MAP;
    menu_request.saves_only = false;
    keep_place();
    game.return_facing = world_party_facing;
    game.returned_to_parent = false;
}

static void after_walk_battle(void)
{
    enum { MAP_CACTUSES = 431 };

    if (bit_get(game.battle_flags, BATTLE_FLAG_LOST)) {
        WorldLeaveAfterDefeat();
        return;
    }
    if (bit_get(game.battle_flags, BATTLE_FLAG_WALK_SCRIPT)) {
        leave_script(world_flight_scripts->walk_battle, true);
    }
    if (battle_request.formation == FORMATION_BIG_CACTUS && game.cactuses == CACTUS_FELLED) {
        world_leave_for(MAP_CACTUSES, (MapPlace){ 8, 8 });
        WorldWalkLeave();
        return;
    }
    WorldEnterAgain();
}

/* The bonus content: a sea monster stops the ship on its way, on one square or the other as it goes there or back. */
static bool ship_is_stopped(void)
{
    enum { FLAG_ON_THE_SHIP = 0x0CD, BONUS_FLAG_MONSTER_CAME = 0x64, BONUS_FLAG_SHIP_GOES_BACK = 0x65, MAP_SHIP = 228 };
    static const MapPlace there = { 0x71, 0x50 }, back = { 0x7C, 0x4C };
    MapPlace ship = { (u8)(world_party_place_x >> 8), (u8)(world_party_place_y >> 8) };
    bool goes_back = ship.x == back.x && ship.y == back.y;

    if (!bonus_there() || !event_flag(FLAG_ON_THE_SHIP) || bonus_flag(BONUS_FLAG_MONSTER_CAME)
        || !(goes_back || (ship.x == there.x && ship.y == there.y))) {
        return false;
    }
    bonus_flag_set(BONUS_FLAG_SHIP_GOES_BACK, goes_back);
    world_leave_for(MAP_SHIP, (MapPlace){ 14, 16 });
    return true;
}

static void draw_walk(void)
{
    world_view.ground.lines = SCREEN_LINES;
    WorldGroundMatrixLevel();
    world_walk_drawn = true;
    WorldPictureRoutinesRun();
    WorldPicturesDrawCut();
    if (small_map_wanted()) {
        WorldSmallMapMarks();
    }
    WorldGroundScrollLarge();
    WorldMoveSea();
}

/*
 * @routine EE:0251 WorldWalkLoop
 * WHAT IT DOES: The world map while the party is on foot: sets the view up and runs it frame by frame, until the
 * menu, a battle, the airship, a way in or a script ends it.
 * HOW: The menu may have answered that a script is to run. Each frame reads the buttons and moves the party. Then
 * what was asked for is looked at in this order: the menu, unless the party has just found a way in or an event on
 * its square; going on board the airship; what comes after a battle. Otherwise ground, sprites, small map and the
 * next strip of the map are done, and the way out is taken if there is one: a script's fades slower.
 */
Flow WorldWalkLoop(void)
{
    enum {
        START, BLACK, SEEN_FIRST, TOUCHES_DOWN, READY, SEEN, FRAME, MOVES, MENU_FADE, MENU, BOARDS, FADES, STANDS,
        FADES_SLOWLY
    };
    enum { FRAMES_IT_STANDS = 120 };
    struct { u8 stands_for; } *k;       /* frames: a ship that is stopped */
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            set_up_walk();
            step->at = BLACK;
            return flow_wait();
        case BLACK:
            step->at = SEEN_FIRST;
            return flow_wait();
        case SEEN_FIRST:
            step->at = map_change.world_flags & WORLD_CHANGE_SHOWN ? TOUCHES_DOWN : READY;
            break;
        case TOUCHES_DOWN:
            if (WorldAirshipTouchDown() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = READY;
            break;
        case READY:
            if (small_map_wanted()) {
                WorldSmallMapShow();
            }
            step->at = FRAME;
            break;

        case SEEN:
            WorldBrightnessStep();
            step->at = FRAME;
            break;
        case FRAME:
            picture.math_subtract = false;
            picture.math_half = true;
            picture.math_layers = SHOW_1 | SHOW_2 | SHOW_BACKDROP;
            MenuDoorButtonsRead();
            step->at = MOVES;
            break;
        case MOVES:
            if (WorldWalkFrame() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (world_requests.menu && !world_found_on_tile) {
                step->at = MENU_FADE;
                break;
            }
            world_found_on_tile = false;
            if (world_requests.board_airship) {
                map_change.world_flags |= WORLD_CHANGE_SHOWN;
                step->at = BOARDS;
                break;
            }
            if (world_requests.battle_over) {
                after_walk_battle();
                return flow_done();
            }
            draw_walk();
            if (world_leave != WORLD_STAYS) {
                step->at = world_leave == WORLD_LEAVES_BY_SCRIPT ? FADES_SLOWLY : FADES;
                break;
            }
            if (ship_is_stopped()) {
                k->stands_for = FRAMES_IT_STANDS;
                step->at = STANDS;
                break;
            }
            step->at = SEEN;
            quick_place = QUICK_ON_WORLD;
            return flow_wait();

        case MENU_FADE:
            if (WorldWalkFadeOut() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            ask_for_menu();
            step->at = MENU;
            break;
        case MENU:
            if (MenuDoorOpen() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldEnterAgain();
            return flow_done();

        case BOARDS:
            if (WorldAirshipLiftOff() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldScreenOff();
            keep_place();
            world_next = WORLD_NEXT_AIRSHIP;
            return flow_done();

        case FADES:
            if (WorldWalkFadeOut() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldWalkLeave();
            return flow_done();
        case STANDS:
            if (k->stands_for == 0) {
                step->at = FADES_SLOWLY;
                break;
            }
            k->stands_for--;
            draw_walk();
            return flow_wait();
        case FADES_SLOWLY:
            if (WorldWalkFadeOutSlow() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldWalkLeave();
            return flow_done();
        }
    }
}
