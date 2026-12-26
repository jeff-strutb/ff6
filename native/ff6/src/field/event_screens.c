/*
 * event_screens.c: event commands that leave the map for another screen: menus,
 * scenes, the world's own shows, the end.
 */
#include "cutscene/cutscene.h"
#include "data/bonus_tables.h"
#include "data/field_events_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "menu/ending_figures.h"
#include "menu/ending_scenes.h"
#include "movie/movie.h"
#include "system/system.h"
#include "world/world.h"

/* The menus an event asks for: menu_request.which. */
enum {
    ASKED_MAIN = 0,
    ASKED_NAME = 1,
    ASKED_LOAD = 2,
    ASKED_SHOP = 3,
    ASKED_PARTIES = 4,
    ASKED_COLOSSEUM = 7,
    ASKED_LAST_BATTLE = 8
};

enum { FLAG_SCREEN_ANSWER = 0x2FF };    /* what the load menu or a cutscene said */

/* The map opens again after a menu, and the script goes on while it is still dark. */
enum { OPEN_AFTER_MENU = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK };

/*
 * @routine C0:B00F EventNameCharacter
 * WHAT IT DOES: Event command 0x98: opens the menu where a character is given a name.
 */
Flow EventNameCharacter(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        menu_request.operand = EventCharacterOffset(operand[0]);
        menu_request.which = ASKED_NAME;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    map_wanted = true;
    map_change.how = OPEN_AFTER_MENU | OPEN_KEEPS_SCROLL;
    *turn = EventPassCommand(2);
    return flow_done();
}

/*
 * @routine C0:B035 EventChooseParties
 * WHAT IT DOES: Event command 0x99: opens the menu where the parties are put together.
 * HOW: The leader is noted as the party's first, and its other three places are emptied. The menu gets the number of
 * parties and a set of characters. Afterwards the list of objects and the party's leader are worked out anew.
 */
Flow EventChooseParties(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        party_objects[0] = object_order[0];
        for (unsigned place = 1; place < PARTY_PLACES; place++) {
            party_objects[place] = OBJECT_NOBODY;
        }
        menu_request.operand = operand[0];
        menu_request.operand_second = script_word(operand + 1);
        menu_request.which = ASKED_PARTIES;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    ObjectBuildOrder();
    FieldGatherParty();
    map_wanted = true;
    map_change.how = OPEN_AFTER_MENU;
    *turn = EventPassCommand(4);
    return flow_done();
}

/*
 * @routine C0:B06D EventOpenShop
 * WHAT IT DOES: Event command 0x9B: opens a shop.
 * HOW: The menu gets the shop's number and the pictures of the leader, who is seen in it.
 */
Flow EventOpenShop(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        menu_request.operand = operand[0];
        menu_request.operand_second = leader_object()->pictures;
        menu_request.which = ASKED_SHOP;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    map_wanted = true;
    *turn = EventPassCommand(2);
    return flow_done();
}

/*
 * @routine C0:B08C EventEquipCharacter
 * WHAT IT DOES: Event command 0x9C: puts the best things on a character, with no screen shown, and works out anew what
 * the party wears.
 */
EventTurn EventEquipCharacter(const u8 *operand)
{
    menu_request.operand = operand[0];
    FieldCallMenuExtra();
    FieldGatherWornEffects();
    return EventNextCommand(2);
}

/*
 * @routine C0:B09C EventLastBattleOrder
 * WHAT IT DOES: Event command 0x9D: opens the menu where the order of the fighters in the last battle is set.
 */
Flow EventLastBattleOrder(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    (void)operand;
    if (step->at == START) {
        menu_request.which = ASKED_LAST_BATTLE;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    map_wanted = true;
    map_change.how = OPEN_AFTER_MENU | OPEN_KEEPS_SCROLL;
    *turn = EventPassCommand(1);
    return flow_done();
}

/* Somebody wants the Excalipoor for himself: when it is staked the fight is on a map of its own, and he has something
   to say there afterwards. */
static void fight_for_excalipoor(void)
{
    enum { MAP_OF_THE_FIGHT = 222 };

    game.map = MAP_OF_THE_FIGHT;
    game.map_flags = 0;
    game.arrival = (MapPlace){ 8, 8 };
    field_same_map = false;
    map_change.how = OPEN_AFTER_MENU | OPEN_KEEPS_SCROLL;
}

/*
 * @routine C0:B0B2 EventColosseumMenu
 * WHAT IT DOES: Event command 0x9A: opens the menu where something is staked at the colosseum, and notes in an event
 * flag whether something was.
 */
Flow EventColosseumMenu(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    enum { FLAG_BET_MADE = 0x1EE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    (void)operand;
    if (step->at == START) {
        menu_request.which = ASKED_COLOSSEUM;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    event_flag_set(FLAG_BET_MADE, colosseum.bet != NOTHING);
    map_change.how = OPEN_AFTER_MENU;
    if (bonus_there() && colosseum.bet == ITEM_EXCALIPOOR) {
        fight_for_excalipoor();
    }
    map_wanted = true;
    *turn = EventPassCommand(1);
    return flow_done();
}

/* A screen says yes with the top bit of its answer. */
static void note_answer(u8 answer)
{
    event_flag_set(FLAG_SCREEN_ANSWER, (answer & 0x80) != 0);
}

/* All the random numbers start from one number, which moves on each time and is kept beside the saved games. */
void event_random_numbers_start(void)
{
    enum { STEP = 13 };

    saved_random_start = (u8)(saved_random_start + STEP);
    saved_random_start_keep();
    game.field_random = saved_random_start;
    game.danger_random = saved_random_start;
    game.formation_random = saved_random_start;
    game.danger_random_added = saved_random_start;
    game.formation_random_added = saved_random_start;
    game.formations_met_at = saved_random_start;
}

/*
 * @routine C0:B91B EventLoadMenu
 * WHAT IT DOES: Event command 0xAB: opens the menu where a saved game is chosen, and notes in an event flag whether one
 * was. The random numbers start anew, so that no two starts are alike.
 */
Flow EventLoadMenu(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    (void)operand;
    if (step->at == START) {
        menu_request.which = ASKED_LOAD;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    event_random_numbers_start();
    note_answer(menu_request.answer);
    field_same_map = false;
    FieldGatherWornEffects();
    FieldScreenOn();
    *turn = EventNextCommand(1);
    return flow_done();
}

/*
 * @routine C0:B95E EventStartLoadedGame
 * WHAT IT DOES: Event command 0xAC: puts the characters of a loaded game on the map.
 */
EventTurn EventStartLoadedGame(const u8 *operand)
{
    (void)operand;
    FieldRestorePartyObjects();
    return EventNextCommand(1);
}

/* Shows another program's scene in place of the map. The screen is left off. */
static Flow show_scene(Flow (*scene)(void))
{
    enum { START, SCENE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        FieldScreenOff();
        step->at = SCENE;
    }
    if (scene() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    FieldScreenOff();
    return flow_done();
}

/* The title or the march: whether the player cut it short is noted in an event flag. */
static Flow show_scene_with_answer(Flow (*scene)(void), EventTurn *turn)
{
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(scene) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    note_answer(menu_request.which);
    FieldScreenOn();
    *turn = EventNextCommand(1);
    return flow_done();
}

/* THE END was shown, and the movie that belongs behind it was not yet. */
static bool ending_movie_due;

/* As the PlayStation version begins: its opening movie, which the A button skips, and the title. A title that begins
   again only for the other language (system/language.c) does so without the movie. */
static Flow movie_and_title(void)
{
    enum { MOVIE, TITLE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == MOVIE) {
        if (!cutscene_title_shows && movie_play(MOVIE_OPENING, true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = TITLE;
    }
    if (CutsceneDoorFirst() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C0:B966 EventCutsceneFirst
 * WHAT IT DOES: Event command 0xA9: shows the title, and the opening movie before it.
 */
Flow EventCutsceneFirst(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    ending_movie_due = false;
    return show_scene_with_answer(movie_and_title, turn);
}

/*
 * @routine C0:B992 EventCutsceneSecond
 * WHAT IT DOES: Event command 0xAA: shows the march through the snow.
 */
Flow EventCutsceneSecond(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    return show_scene_with_answer(CutsceneDoorSecond, turn);
}

/*
 * @routine C0:BA51 EventCutsceneThird
 * WHAT IT DOES: Event command 0xA8: shows the picture that shrinks away. The screen stays off afterwards.
 */
Flow EventCutsceneThird(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(CutsceneDoorThird) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    *turn = EventNextCommand(1);
    return flow_done();
}

/*
 * @routine C0:BA69 EventCutsceneFourth
 * WHAT IT DOES: Event command 0xAD: shows the body that breaks in two. The screen stays off afterwards.
 */
Flow EventCutsceneFourth(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(CutsceneDoorFourth) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    *turn = EventNextCommand(1);
    return flow_done();
}

/*
 * @routine C0:B9C5 EventWorldSceneFirst
 * WHAT IT DOES: Event command 0xAE: shows the ride through the trench.
 */
Flow EventWorldSceneFirst(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(WorldDoorTunnelRide) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    FieldScreenOn();
    *turn = EventNextCommand(1);
    return flow_done();
}

/*
 * @routine C0:B9E7 EventWorldSceneSecond
 * WHAT IT DOES: Event command 0xBF: shows the flight seen from afar.
 */
Flow EventWorldSceneSecond(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(WorldDoorFarFlight) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    FieldScreenOn();
    *turn = EventNextCommand(1);
    return flow_done();
}

/*
 * @routine C0:BA31 EventEndingScene
 * WHAT IT DOES: Event command 0xBA: shows one of the scenes that the menu program holds for the ending.
 */
Flow EventEndingScene(const u8 *operand, EventTurn *turn)
{
    enum { START, SCENE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        menu_request.operand = operand[0];
        step->at = SCENE;
    }
    if (show_scene(EndingSceneRun) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    FieldScreenOn();
    *turn = EventNextCommand(2);
    return flow_done();
}

/*
 * @routine C0:B9BE EventTheEnd
 * WHAT IT DOES: Event command 0xBB: goes to the program that ends the game. When its last picture is left, the script
 * goes on where it is asked whether to save the game.
 */
Flow EventTheEnd(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (show_scene(EndingTheEnd) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    FieldScreenOn();
    ending_movie_due = true;
    event_place = bonus_places[BONUS_AFTER_THE_END];
    *turn = EVENT_GOES_ON;
    return flow_done();
}

/* Event command 0x67, for the game that was won: opens the menu's screen of saved games alone. */
Flow EventSaveScreen(const u8 *operand, EventTurn *turn)
{
    enum { START, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    (void)operand;
    if (step->at == START) {
        menu_request.which = ASKED_MAIN;
        menu_request.operand = 0;
        menu_request.saves_only = true;
        step->at = MENU;
    }
    if (FieldCallMenu() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    map_wanted = true;
    map_change.how = OPEN_AFTER_MENU | OPEN_KEEPS_SCROLL;
    *turn = EventPassCommand(1);
    return flow_done();
}

/* The PlayStation version's movie of the ending. As there, no button skips it. */
static Flow ending_movie(void)
{
    (void)FLOW_ENTER_PLAIN();
    if (movie_play(MOVIE_ENDING, false) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* Event command 0x66: the game begins again, with the title. When it was won, the movie of the ending is shown first:
   the PlayStation version too has it after THE END and the question whether to save. */
Flow EventToTitle(const u8 *operand, EventTurn *turn)
{
    (void)operand;
    (void)FLOW_ENTER_PLAIN();
    if (ending_movie_due && show_scene(ending_movie) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    ending_movie_due = false;
    system_restart();
    *turn = EVENT_TURN_OVER;
    return flow_done();
}
