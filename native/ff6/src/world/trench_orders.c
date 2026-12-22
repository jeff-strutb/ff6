/* The Serpent Trench: what the orders in its course do. */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/* Asks for a battle; the ride's loop goes to it. */
static void ask_battle(u16 formation, u8 flags)
{
    enum { BACKGROUND_TRENCH = 0x2C };

    battle_request.formation = formation;
    battle_request.background = BACKGROUND_TRENCH;
    battle_request.background_flags = 0;
    battle_request.flags = flags;
    map_change.world_flags |= WORLD_BATTLE;
}

/* One of a group's two formations, the second one time in four, by the count that is saved with the game. The song goes
   on through the battle. */
static void ask_battle_of(unsigned group)
{
    enum { SECOND_FROM = 0xC0, KEEPS_SONG = 0x08 };
    bool second = random_table[game.field_random] >= SECOND_FROM;

    game.field_random++;
    ask_battle(event_battle_groups[group].formation[second ? 1 : 0], KEEPS_SONG);
}

/*
 * @routine EE:31F6 WorldTrenchOrderNone
 * @routine EE:327A WorldTrenchOrderBattleFirst
 * @routine EE:32C8 WorldTrenchOrderBattleSecond
 * @routine EE:3316 WorldTrenchOrderBattleSet
 * @routine EE:3356 WorldTrenchOrderEnd
 * WHAT IT DOES: Does the present step's order: nothing, a battle against one of two groups by chance, the battle that
 * is always the same, or the end of the trench: the picture goes dark, and once it is the ride is over.
 * HOW: The course has no other orders.
 */
void WorldTrenchDoOrder(void)
{
    enum { ORDER_NONE = 0, ORDER_BATTLE_FIRST = 0xE0, ORDER_BATTLE_SECOND = 0xE1, ORDER_BATTLE_SET = 0xE2,
           ORDER_END = 0xFF };
    enum { GROUP_FIRST = 0x29, GROUP_SECOND = 0x90, GROUP_SET = 0x49 };

    switch (trench.order) {
    case ORDER_NONE:
        break;
    case ORDER_BATTLE_FIRST:
        ask_battle_of(GROUP_FIRST);
        break;
    case ORDER_BATTLE_SECOND:
        ask_battle_of(GROUP_SECOND);
        break;
    case ORDER_BATTLE_SET:
        ask_battle(event_battle_groups[GROUP_SET].formation[0], 0);
        break;
    case ORDER_END:
        trench.order = ORDER_NONE;
        world_brightness_wanted = 0;
        world_leave = WORLD_LEAVES;
        break;
    }
}
