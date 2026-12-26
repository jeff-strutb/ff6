/* map_open.c: opening a map: everything that is loaded, drawn and placed before it fades in. */
#include "data/field_events_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_watch.h"

u16 map_number;
bool map_wanted;
bool arrival_step_pending;
MapPlace leader_tile;
u8 object_frame_count;
u8 map_battle_count;
u16 map_step_count;
u8 dialog_window_first_row;

/* The map is not the one that was open before: its record, and all that is counted from its opening on. */
static void begin_new_map(void)
{
    game.map_flags = 0;
    map_number = game.map;
    MapLoadProperties();
    object_frame_count = 0;
    field_lamp.on = false;
    field_lamp.half_radius = 0;
    arrival_step_pending = true;
    FieldForgetOpenDoors();
    MapPlaceCamera();
    map_step_count = 0;
    map_battle_count = 0;
    ObjectRestorePlaces();
}

/* Everything up to the entrance script. */
static void load_map(void)
{
    enum {
        FLAG_MAP_REOPENED = 0x1B6,      /* the map is the one that was open before, as after a battle */
        FLAGS_OF_THE_MAP = 0x1F0        /* 16 that every new map clears */
    };

    FieldScreenOff();
    if (!field_same_map) {
        field_watchers_forget();
        begin_new_map();
    }
    ObjectBuildOrder();
    FieldPartyPlaceOnMap();
    if ((map_change.how & OPEN_KEEPS_SCROLL) == 0) {
        MapResetScroll();
    }
    map_layers[LAYER_1].middle = game.camera_place;
    MapLoadLayerSpeeds();
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        map_layers[layer].page = 0;
    }
    if (!event_running()) {
        FieldGatherParty();
    }

    map_wanted = false;
    field_step_taken = false;
    battle_wanted = false;
    fade_brightness = 0;
    touch_state = TOUCH_NONE;
    map_name_clock = 0;
    MapForgetRedrawing();
    dialog_window_state = DIALOG_WINDOW_NONE;
    object_order_stale = true;

    FieldTintLoadMapSetting();
    FieldSetScreen();
    MapLoadGraphics();
    MapLoadLayer3Graphics();
    MapLoadPalette();
    MapLoadLayouts();
    MapOpenEmptiedChests();
    FieldRedrawOpenDoors();
    MapUnpackTileProperties();
    MapPlaceLayers();
    map_rooms_begin();
    MapDrawAllLayers();
    DialogReset();
    ObjectResetForMap();
    MapLoadOverlay();
    FieldWindowLoad();
    FieldScreenTablesInit();
    FieldScreenSplitForText();
    FieldHideSprites();
    FieldLoadObjectPalettes();
    MapAnimationLoad();
    MapPaletteCycleLoad();
    FieldGatherWornEffects();
    FieldScrollUpdate();
    FieldTimerLoadDigits();
    event_flag_set(FLAG_MAP_REOPENED, true);
    if (!field_same_map) {
        event_flags_word_set(FLAGS_OF_THE_MAP, 0);
        ObjectLoadMapObjects();
        FieldPartyStandStill();
        event_flag_set(FLAG_MAP_REOPENED, false);
    }
    ObjectGiveSlotsAll();
    ObjectLoadSpecialGraphicsAll();
    FieldLoadPortrait();
    ObjectMarkPlacesAll();
}

/* Calls the map's entrance script, unless it is empty. */
static bool call_entrance_script(void)
{
    u32 script = map_entrance_scripts[game.map];
    Object *leader = leader_object();

    if (script == NO_SCRIPT) {
        return false;
    }
    event_flag_set(FLAG_ENTRANCE_RUNS, true);
    event_call_entrance(script);
    leader->movement_kept = leader->movement;
    return true;
}

/* One round of the field's work with the entrance script still running. */
static void entrance_frame(void)
{
    ObjectMoveSome();
    ObjectMoveAll();
    MapBuildLayer1Half();
    MapBuildLayer2Half();
    MapLayer3BuildHalfScreen();
    MapSendRedrawnLayers();
}

/* Whether the script stands at its end with nothing to go back to. */
static bool event_ends_idle(void)
{
    enum { SCRIPT_END = 0xFE };

    return event_script[event_place] == SCRIPT_END && event_depth != 0
        && event_levels[event_depth - 1].return_to == NO_SCRIPT;
}

/* Everything after the entrance script. */
static void show_map(void)
{
    enum { PICTURE_QUARTERS = 4 };

    if ((map_change.how & OPEN_STAYS_DARK) == 0) {
        FieldFadeIn();
    }
    FieldPartySetLevel();
    MapPlaceOverlaySprites();
    FieldPlayMapSong();
    map_change.how = 0;
    field_same_map = false;
    MapShowTitle();
    field_view_frame();

    for (unsigned n = 0; n < object_order_length; n++) {
        Object *object = &objects[object_order[n]];

        ObjectChoosePicture(object);
        object->pose_drawn = object->pose;
    }
    for (object_frame_count = 0;; object_frame_count++) {
        ObjectSendPictures();
        if (object_frame_count == PICTURE_QUARTERS - 1) {
            break;
        }
    }
}

/*
 * @routine C0:BEBC FieldOpenMap
 * WHAT IT DOES: Opens the map game.map: loads its record, tiles, tile properties, colours and sprites, places the party
 * and the map's objects, draws the screen, runs the map's entrance script and starts the music and the fade in.
 * HOW: With field_same_map set the map is the one that was open before (after a battle or the menu), so its record,
 * step count, positions and objects are kept. map_change.how says whether the entrance script runs, the fade in is left
 * to somebody else, and the scroll stays. The entrance script runs to its end at once, as many of its turns as it
 * takes, and only what it opens itself (a menu, a scene) lets frames pass. At the end every shown object takes its
 * standing pose, and all of the objects' pictures are put in.
 */
Flow FieldOpenMap(void)
{
    enum { LOADING, SCRIPT_RUNS, SCRIPT_ENDS, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == LOADING) {
        load_map();
        step->at = SHOWING;
        if ((map_change.how & OPEN_RUNS_SCRIPT) != 0 && call_entrance_script()) {
            step->at = SCRIPT_RUNS;
        }
    }
    while (step->at == SCRIPT_RUNS) {
        if (EventFrame() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (event_flag(FLAG_ENTRANCE_RUNS)) {
            entrance_frame();
        } else {
            step->at = event_ends_idle() ? SCRIPT_ENDS : SHOWING;
        }
    }
    if (step->at == SCRIPT_ENDS && EventFrame() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    show_map();
    return flow_done();
}
