/* event_battle_commands.c: event commands that ask for a battle, and the one that goes back to the saved game. */
#include "data/world_rides_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

bool battle_wanted;
u8 battle_enter_flags;

enum { KEEPS_SONG = 0x08 };             /* battle_request.flags */

static void request_battle(u16 formation, u8 background, u8 enter_flags)
{
    battle_request.formation = formation;
    battle_request.background = background;
    battle_request.background_flags = 0;
    battle_request.flags = event_flag(FLAG_BATTLE_KEEPS_SONG) ? KEEPS_SONG : 0;
    battle_enter_flags = enter_flags;
    battle_wanted = true;
}

/*
 * @routine C0:A4F9 EventBattleAsSet
 * WHAT IT DOES: Event command 0x4E: asks for a battle whose formation is already set.
 */
EventTurn EventBattleAsSet(const u8 *operand)
{
    (void)operand;
    battle_wanted = true;
    battle_enter_flags = 0;
    return EventPassCommand(1);
}

/*
 * @routine C0:A503 EventColosseumBattle
 * WHAT IT DOES: Event command 0xAF: asks for the fight in the colosseum: against Shadow when the bet brings him, as the
 * menu said, and an event flag notes it; else against the bet's monster.
 */
EventTurn EventColosseumBattle(const u8 *operand)
{
    enum { FORMATION_SHADOW = 0x23E, FORMATION_RIVAL = 0x23F, BACKGROUND = 0x1C };
    enum { FLAG_FIGHTS_SHADOW = 0x2BB };
    bool shadow = menu_request.operand != 0;

    (void)operand;
    event_flag_set(FLAG_FIGHTS_SHADOW, shadow);
    request_battle(shadow ? FORMATION_SHADOW : FORMATION_RIVAL, BACKGROUND,
                   BATTLE_WITHOUT_SOUND | BATTLE_WITHOUT_MOSAIC);
    map_change.how = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK;
    return EventPassCommand(1);
}

enum { MAP_BACKGROUND = 0x3F, BACKGROUND_BITS = 0x3F };     /* the operand's number for the map's own, and its bits */

/* The background in the operand that has the way the battle begins above it. */
static u8 script_background(u8 background_and_ways)
{
    u8 background = background_and_ways & BACKGROUND_BITS;

    return background == MAP_BACKGROUND ? map_properties.battle_background & 0x7F : background;
}

/*
 * @routine C0:A5A7 EventPrepareBattle
 * WHAT IT DOES: Asks for a battle by a script's words: a group of two formations, and the background with the way the
 * battle begins above it.
 * HOW: The first formation is taken three times in four.
 */
static void EventPrepareBattle(u8 group, u8 background_and_ways)
{
    enum { SECOND_FORMATION = 0xC0 };
    unsigned which = FieldRandomFormation() >= SECOND_FORMATION ? 1 : 0;

    request_battle(event_battle_groups[group].formation[which], script_background(background_and_ways),
                   background_and_ways & (BATTLE_WITHOUT_SOUND | BATTLE_WITHOUT_MOSAIC));
}

/* After the battle the map opens again with the picture and the party as they are now. */
static void return_to_same_place(void)
{
    game.camera_place = map_layers[LAYER_1].middle;
    game.arrival = leader_tile;
}

/*
 * @routine C0:A54E EventTreasureBattle
 * WHAT IT DOES: Event command 0x8E: asks for the battle that the chest just opened holds, on the map's own background.
 */
EventTurn EventTreasureBattle(const u8 *operand)
{
    (void)operand;
    EventPrepareBattle(treasure_battle_group, MAP_BACKGROUND);
    return_to_same_place();
    map_change.how = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK;
    return EventPassCommand(1);
}

/*
 * @routine C0:A578 EventBattle
 * WHAT IT DOES: Event command 0x4D: asks for a battle and comes back to the place as it is, its scroll included.
 */
EventTurn EventBattle(const u8 *operand)
{
    EventPrepareBattle(operand[0], operand[1]);
    return_to_same_place();
    map_change.how = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK | OPEN_KEEPS_SCROLL;
    return EventPassCommand(3);
}

/*
 * Event command 0x69 of the bonus content: like EventBattle, for the fights that follow each other in the Soul Shrine.
 * The first operand says whether the last is the formation itself or a pair of them, of which the second is taken one
 * time in four.
 */
EventTurn EventShrineBattle(const u8 *operand)
{
    enum { PAIR = 1, SECOND_FORMATION = 0xC0 };
    static const u16 pairs[][2] = {
        { 0x025, 0x244 }, { 0x050, 0x249 }, { 0x06E, 0x247 }, { 0x07E, 0x282 }, { 0x097, 0x26F }, { 0x1A1, 0x259 },
        { 0x0C2, 0x276 }, { 0x0D4, 0x24E }, { 0x283, 0x0DD }, { 0x0EB, 0x277 }, { 0x0FA, 0x271 }, { 0x108, 0x257 },
        { 0x281, 0x118 }, { 0x128, 0x263 }, { 0x13B, 0x274 }, { 0x146, 0x283 }, { 0x149, 0x24B }, { 0x160, 0x265 },
        { 0x0AB, 0x259 }, { 0x16D, 0x266 }, { 0x284, 0x163 }, { 0x1B8, 0x273 }, { 0x281, 0x1C1 }, { 0x1CB, 0x26E },
        { 0x190, 0x27D }, { 0x282, 0x1AE }, { 0x220, 0x27C }, { 0x171, 0x284 }, { 0x1C4, 0x275 }, { 0x1D1, 0x263 },
        { 0x1D0, 0x256 }, { 0x1E4, 0x27E }
    };
    u16 formation = script_word(operand + 2);

    if (operand[0] == PAIR) {
        formation = pairs[formation % COUNT(pairs)][FieldRandomFormation() >= SECOND_FORMATION ? 1 : 0];
    }
    request_battle(formation, script_background(operand[1]),
                   operand[1] & (BATTLE_WITHOUT_SOUND | BATTLE_WITHOUT_MOSAIC));
    return_to_same_place();
    map_change.how = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK | OPEN_KEEPS_SCROLL;
    return EventPassCommand(5);
}

/*
 * @routine C0:A591 EventBattleReturnToCameraGoal
 * WHAT IT DOES: Event command 0x4C: asks for a battle and comes back with picture and party at the tile that the camera
 * was going to.
 */
EventTurn EventBattleReturnToCameraGoal(const u8 *operand)
{
    MapPlace goal = { pan_target_x, pan_target_y };

    EventPrepareBattle(operand[0], operand[1]);
    game.camera_place = goal;
    game.arrival = goal;
    map_change.how = OPEN_RUNS_SCRIPT | OPEN_STAYS_DARK;
    return EventPassCommand(3);
}

/*
 * @routine C0:A5F3 EventReloadSavedGame
 * WHAT IT DOES: Event command 0x4F: asks for the last saved game to be brought back, which the field's main loop does.
 */
EventTurn EventReloadSavedGame(const u8 *operand)
{
    (void)operand;
    map_change.reload_wanted = true;
    return EventPassCommand(1);
}
