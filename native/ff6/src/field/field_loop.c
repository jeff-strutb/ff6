/* The field's main loop, the frame work under it, and the trip to the world map. */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_watch.h"
#include "field/kefka_factory.h"
#include "field/story_choice.h"
#include "menu/menu.h"
#include "system/quick_save.h"
#include "world/world.h"

u8 field_frame_count_2;
bool field_same_map;
bool field_menu_wanted;
bool field_frame_shown;

/*
 * @routine C0:007F FieldStartMap
 * WHAT IT DOES: Has the main loop begin its next turn by bringing in a map.
 */
void FieldStartMap(void)
{
    field_fade_stop();
    map_wanted = true;
}

/* A map has been asked for, and the screen is dark. */
static bool map_is_due(void)
{
    return map_wanted && !field_fading();
}

/* The part of a turn before the event script's. */
static void begin_turn(void)
{
    const Object *leader = leader_object();

    FieldShakeFrame();
    MapPaletteCycleStep();
    leader_tile = (MapPlace){ .x = (u8)(object_dots_x(leader) >> 4), .y = (u8)(object_dots_y(leader) >> 4) };
    FieldTimerStartEvent();
    FieldTileTriggerStartEvent();
    field_watchers_look();
    factory_belt_turn();
    FieldTimersCount();
}

/* The part of a turn after it: movement, the map's layers, what is drawn for the next frame. */
static void end_turn(void)
{
    DialogUpdate();
    FieldWindowOpenClose();
    ObjectMoveSome();
    MapScrollLayers();
    ObjectMoveAll();
    MapBuildLayer1Half();
    MapBuildLayer2Half();
    MapLayer3BuildHalfScreen();
    MapBuildNewStrips();
    field_view_frame();
    SpriteBuildAll();                   /* begins with an empty list, which the two others below add to */
    MapDrawOverlaySprites();
    FieldCheckPartySwitch();
    ObjectStartTouchEvent();
    FieldLampFrame();
    FieldBeamFrame();
    FieldSearchlightFrame();
    FieldTimerDraw();
    FieldCheckMenuButton();
}

/*
 * @routine C0:0085 FieldMainLoop
 * @routine C0:0179 FieldNextTurn
 * @routine C0:0564 FieldWaitVblank
 * WHAT IT DOES: The field's main loop. A turn brings in a new map if one is wanted, then for one frame runs the event
 * script, ways out, random battles, the menu, the objects, the scrolling and the special effects.
 * HOW: A map is brought in once the screen has faded out; the first three are the worlds, which another program runs.
 * Whenever a part of the turn asked for another map, a battle or the last saved game, the turn begins again.
 */
Flow FieldMainLoop(void)
{
    enum { TURN, WORLD, NEW_MAP, FRAME, EVENTS, RELOAD, BATTLE, MENU };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case TURN:
            if (map_is_due()) {
                step->at = game.map < FIRST_FIELD_MAP ? WORLD : NEW_MAP;
                break;
            }
            step->at = FRAME;
            quick_place = QUICK_ON_MAP;
            return flow_wait();
        case WORLD:
            if (FieldRunWorldMap() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            FieldStartMap();
            step->at = TURN;
            break;
        case NEW_MAP:
            if (FieldOpenMap() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            FieldScreenOn();
            step->at = FRAME;
            quick_place = QUICK_ON_MAP;
            return flow_wait();
        case FRAME:
            begin_turn();
            step->at = EVENTS;
            break;
        case EVENTS:
            if (EventFrame() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = TURN;
            if (map_is_due()) {
                break;
            }
            MapCheckExits();
            if (map_is_due()) {
                break;
            }
            FieldStepEncounter();
            if (map_change.reload_wanted) {
                map_change.reload_wanted = false;
                event_place = NO_SCRIPT;
                event_depth = 0;
                if (field_defeat_script_start()) {
                    break;
                }
                step->at = RELOAD;
            } else if (battle_wanted) {
                battle_wanted = false;
                step->at = BATTLE;
            } else {
                end_turn();
                step->at = MENU;
            }
            break;
        case RELOAD:
            if (FieldReloadKeepExperience() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            FieldRestorePartyObjects();
            FieldStartMap();
            step->at = TURN;
            break;
        case BATTLE:
            if (FieldEnterBattle() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            FieldStartMap();
            step->at = TURN;
            break;
        case MENU:
            if (FieldMenuAndLoop() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = TURN;
            break;
        }
    }
}

/* Whether a strip that the scrolling has brought in is built; if so it goes into the shown map now. */
static bool take_strip(StripState *strip)
{
    if (*strip != STRIP_BUILT) {
        return false;
    }
    *strip = STRIP_NONE;
    return true;
}

/* Layer 1's column goes first. With a column of layer 2 the rows of both wait for the next frame. Of layer 3 the column
   goes, or else the row. */
static void send_strips(void)
{
    if (take_strip(&map_layers[LAYER_1].column)) {
        MapLayer1SendColumn();
    }
    if (take_strip(&map_layers[LAYER_2].column)) {
        MapLayer2SendColumn();
    } else {
        if (take_strip(&map_layers[LAYER_1].row)) {
            MapLayer1SendRow();
        }
        if (take_strip(&map_layers[LAYER_2].row)) {
            MapLayer2SendRow();
        }
    }
    if (take_strip(&map_layers[LAYER_3].column)) {
        MapLayer3SendColumn();
    } else if (take_strip(&map_layers[LAYER_3].row)) {
        MapLayer3SendRow();
    }
}

/*
 * @routine C0:0182 FieldVblank
 * @routine C0:0262 FieldTimerInterrupt
 * @routine C0:056D FieldReadPads
 * @routine C0:0FBF FieldSendSprites
 * @routine C0:1001 FieldSendColours
 * WHAT IT DOES: The field's frame work: puts what the main program made in the last frame on the screen, moves on
 * fades, tints and moving tiles, gives every line of the screen its settings, reads the buttons and counts the frame.
 * HOW: The moving tiles of the map and those of layer 3 take turns.
 */
void FieldVblank(void)
{
    if (field_frame_shown) {
        if (field_frame_count % 2 != 0) {
            MapLayer3AnimationSend();
        } else {
            MapTileAnimationSend();
        }
    }
    field_frame_shown = true;

    FieldFadeFrame();
    memcpy(picture.colours, field_colours, sizeof picture.colours);
    memcpy(picture.sprites, field_sprites, sizeof picture.sprites);
    MapSendRedrawnLayers();
    send_strips();
    ObjectSendPictures();
    infusion_frame();
    factory_place_hook();
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        picture.layer[layer].map = &map_layer_maps[layer][map_layers[layer].page];
    }

    FieldColourFadeFrame();
    FieldMosaicFlash();
    FieldScrollUpdate();
    FieldLayerLines();
    FieldColourLines();
    FieldShapeShowCopy();
    FieldLightWindows();

    MenuDoorButtonsRead();
    MenuDoorPlayTime();
    field_frame_count_2++;
    field_frame_count++;
}

/*
 * @routine C0:0397 FieldRunWorldMap
 * WHAT IT DOES: Leaves the field for the world map, and picks up the field's place again when the world map ends.
 * HOW: If no event is running, forgets the event that was to go on after the world. The world map says which field map
 * comes, how the party stands there and whether its name is shown. It may also have left an event to run; without one
 * the event script rests.
 */
Flow FieldRunWorldMap(void)
{
    enum { START, IN_WORLD };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const Object *leader = leader_object();

    switch (step->at) {
    case START:
        menu_request.answer = 0;
        FieldScreenOff();
        if (!event_running()) {
            map_change.script = NO_SCRIPT;
        }
        ObjectSaveCharacterFlags();
        ObjectSavePalettes();
        ObjectSavePlaces();
        game.leader_object = object_number(leader);
        map_change.leader_pictures = leader->pictures;
        map_change.leader_colours = game.character_palettes[game.leader_object];
        step->at = IN_WORLD;
        // fall through
    case IN_WORLD:
        if (WorldDoorRun() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        FieldScreenOff();
        ObjectLoadCharacterFlags();
        ObjectRestoreMaps();
        game.arrival = game.camera_place;
        arrival_facing = (Facing)((game.map_flags & ENTER_FACING) >> ENTER_FACING_SHIFT);
        arrival_facing_kept = false;
        map_name_wanted = (game.map_flags & ENTER_NAME_SHOWN) != 0;
        event_place = map_change.script;
        if (!event_running()) {
            event_depth = 0;
            map_change.how = OPEN_RUNS_SCRIPT;
        }
    }
    return flow_done();
}
