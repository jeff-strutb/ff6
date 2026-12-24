/* From the field into the menu program and back. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_watch.h"
#include "input/pads.h"
#include "input/touch.h"
#include "menu/menu.h"

static bool saves_wanted;               /* the menu is to open on the saved games and lead back from there */

/* Who leads the party, which way he faces and on which floor he stands, for when the field comes back. */
void FieldNoteLeader(void)
{
    const Object *leader = leader_object();

    game.leader_object = object_number(leader);
    game.return_facing = leader->facing;
    game.returned_to_parent = false;
    arrival_level = party_level;
}

/*
 * @routine C0:C5D4 FieldCheckMenuButton
 * WHAT IT DOES: Starts the fade out to the menu when the player presses the menu button and the menu may be opened.
 * On a save point the touch controls have a button for the saved games alone.
 * HOW: It may when no menu, battle, new map, fade or event is on its way, the leader stands squarely on a tile, and no
 * event has forbidden it.
 */
void FieldCheckMenuButton(void)
{
    const Object *leader = leader_object();
    bool saves = touch_wants_saves() && event_flag(FLAG_SAVING_ALLOWED);

    if (field_menu_wanted || !(saves || (buttons.held & BUTTON_X)) || battle_wanted || map_wanted || field_fading()
        || touch_state != TOUCH_NONE || event_running()) {
        return;
    }
    if (leader->direction != DIRECTION_NONE || !object_on_whole_tile(leader) || field_menu_script_start()
        || event_flag(FLAG_NO_MENU)) {
        return;
    }
    field_menu_wanted = true;
    saves_wanted = saves;
    FieldFadeOut();
}

/* The menu's answer asks for an event: the leader stands still for it. */
static void start_answers_event(u32 script)
{
    Object *leader = leader_object();

    event_start(script);
    leader->movement_kept = leader->movement;
    leader->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
    field_same_map = false;
}

/*
 * @routine C0:C62B FieldMenuAndLoop
 * WHAT IT DOES: Once the fade out is over, opens the main menu if it is wanted. After it the map is opened again; two
 * of the menu's answers start an event there, and then it is opened as a new one.
 * HOW: The menu is told whether the game may be saved here and what else the map does not allow.
 */
Flow FieldMenuAndLoop(void)
{
    enum { CLOSED, OPEN };
    enum { MAIN_MENU = 0, SAVING_ALLOWED = 0x80 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CLOSED:
        if (field_fading() || !field_menu_wanted) {
            break;
        }
        field_menu_wanted = false;
        menu_request.which = MAIN_MENU;
        menu_request.operand = map_properties.menu_limits | (event_flag(FLAG_SAVING_ALLOWED) ? SAVING_ALLOWED : 0);
        menu_request.saves_only = saves_wanted;
        step->at = OPEN;
        // fall through
    case OPEN:
        if (FieldCallMenu() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (menu_request.answer == 2) {
            start_answers_event(SCRIPT_MENU_ANSWER_2);
        } else if (menu_request.answer == 3) {
            start_answers_event(SCRIPT_MENU_ANSWER_3);
        }
        FieldStartMap();
    }
    return flow_done();
}

/*
 * @routine C0:C6B3 FieldCallMenuExtra
 * WHAT IT DOES: Has the menu program put the best a character can wear on him, for an event. The picture stays.
 */
void FieldCallMenuExtra(void)
{
    ObjectSaveCharacterFlags();
    MenuDoorEquipMember();
    ObjectLoadCharacterFlags();
}

/*
 * @routine C0:C6CA FieldCallMenu
 * WHAT IT DOES: Leaves the field for the menu program, in whichever of its forms is asked for, and makes the field
 * ready to be shown again: the same map, with its entrance script.
 */
Flow FieldCallMenu(void)
{
    enum { START, IN_MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        FieldScreenOff();
        ObjectSaveCharacterFlags();
        ObjectSavePalettes();
        ObjectSavePlaces();
        game.camera_place = map_layers[LAYER_1].middle;
        game.arrival = leader_tile;
        FieldNoteLeader();
        step->at = IN_MENU;
        // fall through
    case IN_MENU:
        if (MenuDoorOpen() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        FieldScreenOff();
        ObjectLoadCharacterFlags();
        ObjectRestoreMaps();
        field_same_map = true;
        map_change.how = OPEN_RUNS_SCRIPT;
        fade_brightness = 0;
    }
    return flow_done();
}
