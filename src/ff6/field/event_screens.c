/* Event commands that leave the map for another screen: menus, scenes, the world's own shows, the end. */
#include "ff6.h"

/* What the menu program is asked for, at $0200. */
enum {
    MENU_NAME = 1,
    MENU_LOAD = 2,
    MENU_SHOP = 3,
    MENU_PARTY = 4,
    MENU_COLOSSEUM = 7,
    MENU_LAST_BATTLE = 8
};

enum { NO_SLOT = 0x07D9 };     /* an object that is never there */

/* Moves the script on and ends the event's turn. The accumulator is left with the
   script pointer's bank under its old high byte. */
static u16 end_turn(u16 acc, u8 length)
{
    EventPassCommand(length);
    return W(HI(acc), rd8(event_pointer + 2));
}

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

/*
 * @routine C0:B00F EventNameCharacter
 * WHAT IT DOES: Event command $98: opens the menu where a character is given a name.
 * HOW: The menu program is told where the character's 37 bytes are. The map is loaded
 * again afterwards ($84), with $E0 in $11FA for how.
 * WAITS: as the menu does.
 * Entry: acc goes to the character finder; the character in $EB.
 * Exit: the accumulator; the event stops for this frame.
 */
u16 EventNameCharacter(u16 acc)
{
    u16 character = EventCharacterOffset(acc);
    u16 left;

    wr16(menu_operand, (u16)(character + 0x1600));
    wr8(menu_request, MENU_NAME);
    left = FieldCallMenu();
    wr8(map_wanted, 1);
    wr8(map_open_flags, 0xE0);
    return end_turn(left, 2);
}

/*
 * @routine C0:B035 EventChooseParties
 * WHAT IT DOES: Event command $99: opens the menu where the parties are put together.
 * HOW: The object shown now is noted as the party's first, and the other three places are
 * emptied. The menu gets the number of parties and a word with one bit for each
 * character. Afterwards the list of objects and the party's leader are worked out anew.
 * WAITS: as the menu does.
 * Entry: the number of parties in $EB, the characters in $EC.
 * Exit: the accumulator; the event stops for this frame.
 */
u16 EventChooseParties(void)
{
    u16 left;

    wr16(party_objects, rd16(leader_object));
    wr16(party_objects + 2, NO_SLOT);
    wr16(party_objects + 4, NO_SLOT);
    wr16(party_objects + 6, NO_SLOT);
    wr8(menu_operand, rd8(event_parameters));
    wr16(menu_operand_second, rd16(event_parameters + 1));
    wr8(menu_request, MENU_PARTY);
    (void)FieldCallMenu();
    ObjectBuildOrder();
    left = FieldGatherParty();
    wr8(map_wanted, 1);
    wr8(map_open_flags, 0xC0);
    return end_turn(left, 4);
}

/*
 * @routine C0:B06D EventOpenShop
 * WHAT IT DOES: Event command $9B: opens a shop.
 * HOW: The menu gets the shop's number and which character is shown on the map.
 * WAITS: as the menu does.
 * Entry: the shop in $EB. Exit: the accumulator; the event stops for this frame.
 */
u16 EventOpenShop(void)
{
    u16 leader, left;

    wr8(menu_operand, rd8(event_parameters));
    leader = rd16(leader_object);
    wr8(menu_operand_second, rd8(object_picture_set + leader));
    wr8(menu_request, MENU_SHOP);
    left = FieldCallMenu();
    wr8(map_wanted, 1);
    return end_turn(left, 2);
}

/*
 * @routine C0:B08C EventEquipCharacter
 * WHAT IT DOES: Event command $9C: has the menu program see to a character's equipment,
 * with no screen shown.
 * HOW: Goes through the menu program's door for it, then adds up again what the party's
 * equipment does on the map.
 * WAITS: no.
 * Entry: the character in $EB. Exit: what the event loop hands back.
 */
u16 EventEquipCharacter(void)
{
    u16 left;

    wr8(menu_operand, rd8(event_parameters));
    FieldCallMenuExtra();
    left = FieldGatherWornEffects();
    return next_command(left, 2);
}

/*
 * @routine C0:B09C EventLastBattleOrder
 * WHAT IT DOES: Event command $9D: opens the menu where the order of the fighters in the
 * last battle is set.
 * HOW: Menu 8; the map is loaded again afterwards.
 * WAITS: as the menu does.
 * Entry: nothing. Exit: the accumulator; the event stops for this frame.
 */
u16 EventLastBattleOrder(void)
{
    u16 left;

    wr8(menu_request, MENU_LAST_BATTLE);
    left = FieldCallMenu();
    wr8(map_wanted, 1);
    wr8(map_open_flags, 0xE0);
    return end_turn(left, 1);
}

/*
 * @routine C0:B0B2 EventColosseumMenu
 * WHAT IT DOES: Event command $9A: opens the menu where something is staked at the colosseum.
 * HOW: The menu's answer is at $0205, $FF if nothing was chosen. Event flag $1EE (bit 6
 * of $1EBD) is set if something was, and cleared if not.
 * WAITS: as the menu does.
 * Entry: nothing. Exit: the accumulator; the event stops for this frame.
 */
u16 EventColosseumMenu(void)
{
    u16 left;
    u8 flags;

    wr8(menu_request, MENU_COLOSSEUM);
    left = FieldCallMenu();
    if (rd8(menu_answer) != 0xFF) {
        wr8(field_scratch_1, 0x40);
    } else {
        left = 0;
        wr8(field_scratch_1, 0);
    }
    flags = rd8(event_flags + 61) & 0xBF;
    wr8(event_flags + 61, flags | rd8(field_scratch_1));
    wr8(map_open_flags, 0xC0);
    wr8(map_wanted, 1);
    return end_turn(left, 1);
}

/* Event flag $2FF is the top bit of the byte a screen answered with. */
static void note_answer(u32 answer)
{
    u8 flags;

    wr8(field_scratch_1, rd8(answer) & 0x80);
    flags = rd8(event_roster_second + 1) & 0x7F;
    flags |= rd8(field_scratch_1);
    wr8(event_roster_second + 1, flags);
}

/*
 * @routine C0:B91B EventLoadMenu
 * WHAT IT DOES: Event command $AB: opens the menu where a saved game is chosen.
 * HOW: The random numbers start from a byte that cartridge RAM keeps and that moves on by
 * 13 each time, so that no two starts are alike. Event flag $2FF takes the top bit of the
 * menu's answer at $0205.
 * WAITS: as the menu does, and then for a vertical blank.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventLoadMenu(void)
{
    u16 left;
    u8 seed;

    wr8(menu_request, MENU_LOAD);
    (void)FieldCallMenu();
    seed = (u8)(rd8(saved_random_start) + 13);
    wr8(saved_random_start, seed);
    wr8(field_random_index, seed);
    wr8(danger_random_index, seed);
    wr8(formation_random_index, seed);
    wr8(danger_random_shift, seed);
    wr8(formation_random_shift, seed);
    wr8(formations_met_index, seed);
    note_answer(menu_answer);
    wr8(field_same_map, 0);
    left = FieldGatherWornEffects();
    FieldScreenOn();
    return next_command(left, 1);
}

/*
 * @routine C0:B95E EventStartLoadedGame
 * WHAT IT DOES: Event command $AC: puts the characters of a loaded game on the map.
 * HOW: One call, to the routine that sets the objects up from the character records.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventStartLoadedGame(void)
{
    u16 left = FieldRestorePartyObjects();

    return next_command(left, 1);
}

/* The direct page is put away and the screen and interrupts are off. */
static void leave_map(void)
{
    FieldSaveDirectPage();
    FieldScreenOff();
}

/* The direct page and the map's interrupt handlers are put back. */
static void come_back(void)
{
    FieldRestoreDirectPage();
    FieldScreenOff();
    FieldSetInterrupts();
}

/*
 * @routine C0:B966 EventCutsceneFirst
 * WHAT IT DOES: Event command $A9: runs the cutscene program from its first entry.
 * HOW: Event flag $2FF takes the top bit of what the program leaves at $0200.
 * WAITS: as the cutscene does, and then for a vertical blank.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventCutsceneFirst(u16 acc)
{
    leave_map();
    CutsceneDoorFirst();
    come_back();
    note_answer(menu_request);
    FieldScreenOn();
    return next_command(acc, 1);
}

/*
 * @routine C0:B992 EventCutsceneSecond
 * WHAT IT DOES: Event command $AA: runs the cutscene program from its second entry.
 * HOW: Event flag $2FF takes the top bit of what the program leaves at $0200.
 * WAITS: as the cutscene does, and then for a vertical blank.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventCutsceneSecond(u16 acc)
{
    leave_map();
    CutsceneDoorSecond();
    come_back();
    note_answer(menu_request);
    FieldScreenOn();
    return next_command(acc, 1);
}

/*
 * @routine C0:B9BE EventTheEnd
 * WHAT IT DOES: Event command $BB: goes to the program of bank E5 that ends the game.
 * HOW: Turns the screen and interrupts off and jumps; nothing comes back.
 * WAITS: for ever.
 * Entry: nothing. Exit: none.
 */
void EventTheEnd(void)
{
    FieldScreenOff();
    EndingTheEnd();
}

/*
 * @routine C0:B9C5 EventWorldSceneFirst
 * WHAT IT DOES: Event command $AE: runs the first of the two scenes the world program has
 * for the map's events.
 * HOW: Leaves the map, goes through the world program's door at EE:0012, comes back.
 * WAITS: as the scene does, and then for a vertical blank.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventWorldSceneFirst(void)
{
    leave_map();
    WorldDoorTunnelRide();
    come_back();
    FieldScreenOn();
    return next_command(0, 1);
}

/*
 * @routine C0:B9E7 EventWorldSceneSecond
 * WHAT IT DOES: Event command $BF: runs the second of the two scenes the world program has
 * for the map's events.
 * HOW: Leaves the map, goes through the world program's door at EE:0015, comes back.
 * WAITS: as the scene does, and then for a vertical blank.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventWorldSceneSecond(void)
{
    leave_map();
    WorldDoorFarFlight();
    come_back();
    FieldScreenOn();
    return next_command(0, 1);
}

/*
 * @routine C0:BA31 EventEndingScene
 * WHAT IT DOES: Event command $BA: shows one of the scenes the menu program holds for the ending.
 * HOW: The scene's number goes to $0201, and the menu program is entered at C3:0012.
 * WAITS: as the scene does, and then for a vertical blank.
 * Entry: acc, whose high byte goes on; the scene in $EB. Exit: what the event loop hands back.
 */
u16 EventEndingScene(u16 acc)
{
    wr8(menu_operand, rd8(event_parameters));
    leave_map();
    MenuDoorC51C();
    come_back();
    FieldScreenOn();
    return next_command(acc, 2);
}

/*
 * @routine C0:BA51 EventCutsceneThird
 * WHAT IT DOES: Event command $A8: runs the cutscene program from its third entry.
 * HOW: The screen and interrupts are left off afterwards.
 * WAITS: as the cutscene does.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventCutsceneThird(u16 acc)
{
    leave_map();
    CutsceneDoorThird();
    come_back();
    return next_command(acc, 1);
}

/*
 * @routine C0:BA69 EventCutsceneFourth
 * WHAT IT DOES: Event command $AD: runs the cutscene program from its fourth entry.
 * HOW: The screen and interrupts are left off afterwards.
 * WAITS: as the cutscene does.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventCutsceneFourth(u16 acc)
{
    leave_map();
    CutsceneDoorFourth();
    come_back();
    return next_command(acc, 1);
}
