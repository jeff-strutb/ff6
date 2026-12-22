/* Event commands that ask for a battle, and the one that goes back to the saved game. */
#include "ff6.h"

/* Move the script on, but leave it until the next pass. */
static u16 end_pass(u16 a, u8 length)
{
    EventPassCommand(length);
    return W(HI(a), rd8(event_pointer + 2));
}

/*
 * @routine C0:A4F9 EventBattleAsSet
 * WHAT IT DOES: Event command $4E: asks for a battle whose formation is already set.
 * HOW: Counts the request at $56 up and clears the options at $078A.
 * WAITS: no.
 * Entry: nothing of its own. Exit: the script is left until the next pass.
 */
void EventBattleAsSet(void)
{
    inc8(battle_wanted);
    wr8(battle_enter_flags, 0);
    EventPassCommand(1);
}

/*
 * @routine C0:A503 EventColosseumBattle
 * WHAT IT DOES: Event command $AF: asks for a battle with formation 574 or 575 on background 28.
 * HOW: $0201 chooses: not zero gives 574 and sets bit 3 of $1ED7, zero gives 575 and
 * clears it. Bit 4 of $1ED7 goes to the battle as bit 3 of $11E4.
 * WAITS: no.
 * Entry: the choice in $0201. Exit: the script is left until the next pass.
 */
u16 EventColosseumBattle(void)
{
    enum { FORMATION_CHOSEN = 0x23E, FORMATION_OTHER = 0x23F, BACKGROUND = 0x1C };
    u16 formation;

    if (rd8(menu_operand) == 0) {
        formation = FORMATION_OTHER;
        clear8(event_flags + 87, 0x08);
    } else {
        formation = FORMATION_CHOSEN;
        set8(event_flags + 87, 0x08);
    }
    wr16(battle_formation, formation);
    wr16(battle_background, BACKGROUND);
    wr8(map_open_flags, 0xC0);
    wr8(battle_request_flags, (rd8(event_flags + 87) & 0x10) >> 1);
    wr8(battle_wanted, 1);
    wr8(battle_enter_flags, 0xC0);
    return end_pass(0, 1);
}

/*
 * @routine C0:A54E EventTreasureBattle
 * WHAT IT DOES: Event command $8E: asks for the battle that a treasure chest holds.
 * HOW: The formation group is the one left in $0789 when the chest was opened, the
 * background the map's own. The camera's and the party's tiles are saved to come back to.
 * WAITS: no.
 * Entry: the group in $0789. Exit: the script is left until the next pass.
 */
u16 EventTreasureBattle(u16 a_in)
{
    enum { MAP_BACKGROUND = 0x3F };
    u16 a;

    wr8(event_parameters, rd8(treasure_battle_group));
    wr8(event_parameters + 1, MAP_BACKGROUND);
    a = EventPrepareBattle(a_in);
    wr16(camera_start_x, rd16(camera_tile_x));
    wr16(arrival_tile_x, rd16(leader_tile_x));
    wr8(map_open_flags, 0xC0);
    return end_pass(a, 1);
}

/*
 * @routine C0:A578 EventBattle
 * WHAT IT DOES: Event command $4D: asks for a battle and comes back to the place as it is.
 * HOW: Sets the formation and background, saves the camera's and the party's tiles, and
 * marks the return with $E0.
 * WAITS: no.
 * Entry: the formation group, then background and options, after the command. Exit: the
 * script is left until the next pass.
 */
u16 EventBattle(u16 a_in)
{
    u16 a = EventPrepareBattle(a_in);

    wr16(camera_start_x, rd16(camera_tile_x));
    wr16(arrival_tile_x, rd16(leader_tile_x));
    wr8(map_open_flags, 0xE0);
    return end_pass(a, 3);
}

/*
 * @routine C0:A591 EventBattleReturnToCameraGoal
 * WHAT IT DOES: Event command $4C: asks for a battle and comes back centred.
 * HOW: As command $4D, but both the camera and the party come back to the tile in
 * $0557, and the return is marked with $C0.
 * WAITS: no.
 * Entry: the formation group, then background and options, after the command. Exit: the
 * script is left until the next pass.
 */
u16 EventBattleReturnToCameraGoal(u16 a_in)
{
    u16 a = EventPrepareBattle(a_in);
    u16 tile = rd16(pan_target_x);

    wr16(camera_start_x, tile);
    wr16(arrival_tile_x, tile);
    wr8(map_open_flags, 0xC0);
    return end_pass(a, 3);
}

/*
 * @routine C0:A5A7 EventPrepareBattle
 * WHAT IT DOES: Sets the formation, the background and the options for a battle the script asks for.
 * HOW: A group at CF:5000 has two formations; a random number takes the first three
 * times in four. Background 63 means the map's own. The top two bits go to $078A, and
 * bit 4 of $1ED7 to the battle as bit 3 of $11E4.
 * WAITS: no.
 * Entry: the group in $EB, background and options in $EC. Exit: 1.
 */
u16 EventPrepareBattle(u16 a_in)
{
    enum { MAP_BACKGROUND = 0x3F };
    u16 formation = (u16)(W(HI(a_in), rd8(event_parameters)) << 2);
    u8 background;

    if (FieldRandomFormation(0) >= 0xC0) {
        formation += 2;
    }
    wr16(battle_formation, rd16(event_battle_groups + formation));
    wr8(battle_enter_flags, rd8(event_parameters + 1) & 0xC0);
    background = rd8(event_parameters + 1) & 0x3F;
    if (background == MAP_BACKGROUND) {
        background = rd8(map_battle_background) & 0x7F;
    }
    wr8(battle_background, background);
    wr8(battle_background + 1, 0);
    wr8(battle_request_flags, (rd8(event_flags + 87) & 0x10) >> 1);
    wr8(battle_wanted, 1);
    return 1;
}

/*
 * @routine C0:A5F3 EventReloadSavedGame
 * WHAT IT DOES: Event command $4F: asks for the last saved game to be brought back.
 * HOW: Sets the flag $11F1, which the field's main loop looks at.
 * WAITS: no.
 * Entry: nothing of its own. Exit: the script is left until the next pass.
 */
void EventReloadSavedGame(void)
{
    wr8(reload_wanted, 1);
    EventPassCommand(1);
}
