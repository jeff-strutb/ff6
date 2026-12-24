/* Random battles, on the world map and on the field's maps. */
#include "data/bonus_tables.h"
#include "data/field_frame_tables.h"
#include "data/world_rides_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/* How the battle asked for is to go on with the music; the formations met before have all four bits. */
enum { BATTLE_KEEPS_SONG = 0x08, BATTLE_MET_BEFORE = 0x0F };

/*
 * A step adds the place's rate to the danger, which the party's relics bend; a random number under the danger's whole
 * part means a battle, and the danger begins again at nothing. A rate of 0 is no danger at all.
 */
static bool danger_strikes(const u16 (*rates)[ENCOUNTER_RATES], u8 rate_class)
{
    enum { MOST_DANGER = 0xFF00 };
    u16 rate = rates[worn.party_effects & 3][rate_class];
    unsigned danger;

    if (rate == 0) {
        return false;
    }
    danger = (unsigned)game.encounter_danger + rate;
    game.encounter_danger = danger > 0xFFFF ? MOST_DANGER : (u16)danger;
    if (FieldRandomDanger() >= game.encounter_danger >> 8) {
        return false;
    }
    game.encounter_danger = 0;
    return true;
}

/* A group is four formations, met 5, 5, 5 and 1 times in 16. */
static u16 pick_formation(u8 group)
{
    enum { COMMON = 5 * 16 };

    return encounter_groups[group][FieldRandomFormation() / COMMON];
}

enum { OLD_EIGHTS = sizeof game.formations_met, NEW_EIGHTS = sizeof game.new_formations_met };

/* Eight formations, a bit for each that the party has met. The bonus content's come behind the original's. */
static u8 eight_met(unsigned eight)
{
    return eight < OLD_EIGHTS ? game.formations_met[eight] : game.new_formations_met[eight - OLD_EIGHTS];
}

/* Any formation the party has met before: the next eight formations that have one, then a random one of them or the
   next one that was met. False if none has been met. */
static bool pick_met_formation(u16 *formation)
{
    const unsigned eights = bonus_there() ? OLD_EIGHTS + NEW_EIGHTS : OLD_EIGHTS;
    unsigned tried = 0, bit, first;
    u8 met;

    do {
        if (tried++ == eights) {
            return false;
        }
        game.formations_met_at = (u8)((game.formations_met_at + 1) % eights);
        met = eight_met(game.formations_met_at);
    } while (met == 0);
    bit = FieldRandomFormation() % 8;
    while (!(met >> bit & 1)) {
        bit = (bit + 1) % 8;
    }
    first = game.formations_met_at < OLD_EIGHTS ? 0 : FIRST_NEW_BATTLE - OLD_EIGHTS * 8;
    *formation = (u16)(first + game.formations_met_at * 8 + bit);
    return true;
}

/*
 * @routine C0:C176 FieldWorldEncounter
 * WHAT IT DOES: Decides, for a step on the world map, whether a random battle comes, and if so which formation and
 * before which background.
 * HOW: World and ground choose the background, which is set whether or not a battle comes. World, square of 32 by 32
 * tiles and the ground's class choose a group of formations and a rate. In one group any formation met before can come
 * back; as long as none has been met, no battle comes there.
 */
bool FieldWorldEncounter(void)
{
    const WorldGround *ground = &world_grounds[map_change.ground_kind % WORLD_GROUND_KINDS];
    const EncounterSquare *square =
        &world_encounter_squares[game.map][game.world_place.y / 32][game.world_place.x / 32];
    u8 group = square->groups[ground->group_class];
    u8 rate_class = square->rates[ground->rate_class];

    battle_request.background = ground->backgrounds[game.map];
    battle_request.background_flags = 0;
    if (rate_class == RATE_SAFE || !danger_strikes(world_encounter_rates, rate_class)) {
        return false;
    }
    if (group == ANY_FORMATION_MET) {
        if (!pick_met_formation(&battle_request.formation)) {
            return false;
        }
        battle_request.flags = BATTLE_MET_BEFORE;
    } else {
        battle_request.formation = pick_formation(group);
        battle_request.flags = event_flag(FLAG_BATTLE_KEEPS_SONG) ? BATTLE_KEEPS_SONG : 0;
    }
    return true;
}

/* The leader has ended a step on a map with battles, and nothing else is going on. */
static bool step_counts(void)
{
    return !map_wanted && !tile_event_started && !event_flag(FLAG_NO_RANDOM_BATTLES) && !event_running()
        && map_properties.battles && object_on_whole_tile(leader_object()) && field_step_taken;
}

/*
 * @routine C0:C32D FieldStepEncounter
 * WHAT IT DOES: Counts a finished step on a field map and decides whether a random battle comes. If one does, it
 * chooses the formation and starts the event script that opens the battle, with the leader standing still for it.
 * HOW: By the same danger as on the world map.
 */
void FieldStepEncounter(void)
{
    const MapEncounter *here = &map_encounters[map_number];
    Object *leader = leader_object();

    if (!step_counts()) {
        return;
    }
    field_step_taken = false;
    map_step_count++;
    if (!danger_strikes(map_encounter_rates, here->rate)) {
        return;
    }

    battle_request.formation = pick_formation(here->group);
    battle_request.background = map_properties.battle_background;
    battle_request.background_flags = 0;
    battle_request.flags = event_flag(FLAG_BATTLE_KEEPS_SONG) ? BATTLE_KEEPS_SONG : 0;
    game.camera_place = map_layers[LAYER_1].middle;
    game.arrival = leader_tile;
    map_battle_count++;

    leader->speed_x = 0;
    leader->speed_y = 0;
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        scroll_speed[layer] = (LayerSpeed){ 0, 0 };
    }
    event_start(SCRIPT_RANDOM_BATTLE);
    leader->movement_kept = leader->movement;
    leader->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
    map_change.how = OPEN_RUNS_SCRIPT;
}

/* The next number of the table in a mixed order, and an amount more, which changes each time the table has been gone
   through. */
static u8 next_random(u8 *place, u8 *added, u8 stride)
{
    (*place)++;
    if (*place == 0) {
        *added = (u8)(*added + stride);
    }
    return (u8)(random_table[*place] + *added);
}

/*
 * @routine C0:C479 FieldRandomDanger
 * WHAT IT DOES: The random number that decides whether a battle comes.
 * HOW: Its place is part of a saved game, so the same save meets the same battles.
 */
u8 FieldRandomDanger(void)
{
    return next_random(&game.danger_random, &game.danger_random_added, 0x11);
}

/*
 * @routine C0:C496 FieldRandomFormation
 * WHAT IT DOES: The random number that decides which formation is met, with a place of its own.
 */
u8 FieldRandomFormation(void)
{
    return next_random(&game.formation_random, &game.formation_random_added, 0x17);
}
