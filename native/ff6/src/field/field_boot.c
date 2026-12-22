/* The head of the program: the doors other parts of the game use, and power on. */
#include <string.h>

#include "data/field_frame_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "menu/menu.h"
#include "sound/sound.h"
#include "system/quick_save.h"

/*
 * @routine C0:0000 FieldDoorLeaderPicture
 * WHAT IT DOES: One pose of the party's leader, for the world map.
 */
void FieldDoorLeaderPicture(u8 pose, TileSet *tiles, u32 first_tile)
{
    ObjectSendOnePose(map_change.leader_pictures, pose, tiles, first_tile);
}

/*
 * @routine C0:0008 FieldDoorWorldEncounter
 * WHAT IT DOES: The world map's check for a random battle.
 */
bool FieldDoorWorldEncounter(void)
{
    return FieldWorldEncounter();
}

/*
 * @routine C0:000B FieldDoorStepEffects
 * WHAT IT DOES: What a step on the world map does to the party: poison takes hit points, a healing relic gives some.
 */
void FieldDoorStepEffects(void)
{
    FieldStepPoisonAndHeal();
}

/*
 * @routine C0:0015 FieldDoorTimers
 * WHAT IT DOES: The countdown of the four event timers, which run on in a battle and in a menu.
 */
void FieldDoorTimers(void)
{
    FieldTimersElsewhere();
}

/* What the main loop and the screen know of the game played before a reset. */
static void forget_the_frame(void)
{
    field_frame_count = 0;
    field_frame_count_2 = 0;
    object_frame_count = 0;
    field_same_map = false;
    field_menu_wanted = false;
    field_fade_stop();
    fade_brightness = 0;
    mosaic_left = 0;
    screen_tint = (ScreenTint){ 0 };
    field_shake = (Shake){ 0 };
    shake_objects = 0;
    field_lights_forget();
    message_window = (MessageWindow){ 0 };
    map_title_shown = false;
    memset(field_sprites, 0, sizeof field_sprites);
}

/* What the map, its objects and the event script were at. */
static void forget_the_map(void)
{
    memset(objects, 0, sizeof objects);
    memset(party_objects, 0, sizeof party_objects);
    memset(object_order, 0, sizeof object_order);
    object_order_length = 0;
    current_object = 0;
    touch_state = TOUCH_NONE;
    field_step_taken = false;
    party_level = 0;
    memset(map_layers, 0, sizeof map_layers);
    memset(scroll_speed, 0, sizeof scroll_speed);
    memset(pan_speed, 0, sizeof pan_speed);
    map_number = 0;
    map_name_wanted = false;
    map_name_clock = 0;
    arrival_facing = FACING_UP;
    arrival_facing_kept = false;
    arrival_level = 0;
    tile_event_started = false;

    event_depth = 0;
    memset(event_levels, 0, sizeof event_levels);
    event_waits_for = 0;
    battle_wanted = false;
    battle_enter_flags = 0;
    party_to_restore = 0;
    beam_on = false;
    beam_object = 0;
    portrait_number = 0;
    dialog_window_state = DIALOG_WINDOW_NONE;
    dialog_text_only = false;
    dialog_state = DIALOG_NONE;
}

/*
 * @routine C0:0525 FieldClearLowRam
 * WHAT IT DOES: Forgets the game that was played before a reset, but for what a saved game holds: that stays until a
 * new game or a load writes over it.
 */
static void FieldClearLowRam(void)
{
    forget_the_frame();
    forget_the_map();
    map_change = (MapChange){ 0 };
    menu_request = (MenuRequest){ 0 };
    battle_request = (BattleRequest){ 0 };
    colosseum = (Colosseum){ 0 };
    worn = (WornStats){ 0 };
    memset(game.timers, 0, sizeof game.timers);
    game.hours = 0;
    game.minutes = 0;
    game.seconds = 0;
    game.frames = 0;
    last_saved_place = 0;
}

/*
 * @routine C0:0019 FieldPowerOn
 * WHAT IT DOES: Starts the game: the sound program, the buttons and a new game's first values, then the field's main
 * loop. The opening event brings the title and the saved games. A quick save that is to be loaded comes in its place.
 */
Flow FieldPowerOn(void)
{
    enum { START, RUNS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        FieldClearLowRam();
        SoundStart();
        if (!quick_save_return()) {
            MenuDoorButtonsSetup();
            game.map = first_map->map;
            game.map_flags = first_map->flags;
            game.arrival = (MapPlace){ .x = first_map->x, .y = first_map->y };
            map_change.how = OPEN_STAYS_DARK;
            FieldNewGameInit();
            FieldStartMap();
        }
        step->at = RUNS;
    }
    return FieldMainLoop();
}
