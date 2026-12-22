/* Acts waiting to be carried out: taking them from the menus and putting them into lines. */
#include "ff6.h"

enum {
    MAGIC = 0x02,
    LORE = 0x0C,
    X_MAGIC = 0x17,
    SUMMON = 0x19,
    NONE = 0xFF
};

/*
 * @routine C2:4D1F BattleCommandsFromMenus
 * WHAT IT DOES: Takes over every command the player has chosen since the last time.
 * HOW: The menus leave them in a ring of four places of eight bytes at menu_commands: who, the
 * command, what of it, and at whom. menu_commands_place is the place to read next, $FF says that it is
 * free. The character no longer waits for a command, and the command goes into his line. A
 * double spell brings its second one, three bytes further on, and has two entries made.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleCommandsFromMenus(void)
{
    for (;;) {
        u8 place = rd8(menu_commands_place);
        u8 who = rd8(menu_commands + place), slot, what, command;
        u16 act;

        if (who & 0x80) {
            return;
        }
        slot = (u8)(who << 1);
        BattleQueueGetReady(slot);
        BattleFlagsKeep(0x7B, slot);
        wr8(menu_commands + place, NONE);
        wr8(menu_commands_place, (u8)(place + 8) & 0x18);

        BattleCommandTargets(place);
        what = rd8(menu_commands + 2 + place);
        command = rd8(menu_commands + 1 + place);
        act = BattleCommandToAttack(W(what, command), slot);
        BattleCommandKeep(act, slot);
        (void)BattleActTurn(slot);

        if (rd8(menu_commands + 1 + place) == X_MAGIC) {
            place = (u8)(place + 3);
            BattleCommandTargets(place);
            what = rd8(menu_commands + 2 + place);
            BattleCommandKeep(W(what, X_MAGIC), slot);
            (void)BattleActTurn(slot);
        }
    }
}

/*
 * @routine C2:4D6D BattleCommandTargets
 * WHAT IT DOES: Takes over at whom a chosen command is aimed.
 * HOW: The word goes from the menus' ring to act_targets.
 * WAITS: no.
 * Entry: the place in the ring. Exit: nothing.
 */
void BattleCommandTargets(u8 place)
{
    wr16(act_targets, rd16(menu_commands + 3 + place));
}

/*
 * @routine C2:4D77 BattleCommandKeep
 * WHAT IT DOES: Sets the act that is about to go into a line.
 * HOW: action_to_queue is the command, (action_to_queue + 1) what of it. Somebody zombied or muddled gets no targets,
 * so that they are picked for him when the time comes.
 * WAITS: no.
 * Entry: the command, with what of it in the high byte; the battler's slot. Exit: nothing.
 */
void BattleCommandKeep(u16 act, u8 slot)
{
    enum { NO_WILL = 0x2002 };

    wr16(action_to_queue, act);
    if (rd16(fighter_states_1 + slot) & NO_WILL) {
        wr16(act_targets, 0);
    }
}

/* What the slot reels gave: a number that stands for an attack, or for an attack by lot. */
static u8 slots_attack(u8 reels)
{
    u8 attack = rd8(slots_attacks + reels);

    if (reels < 2) {
        u8 targets = rd8(slots_targets + reels);

        wr8(DP(act_targets, reels), targets);
        targets = rd8(act_targets);
        targets ^= rd8(party_as_enemies);
        wr8(act_targets, targets);
    }
    if (attack == NONE) {
        attack = BattleRandomEsper();
    }
    return attack;
}

/*
 * @routine C2:4D89 BattleCommandToAttack
 * WHAT IT DOES: Turns what was chosen in a menu into the attack that comes of it: which esper,
 * which dance step, which rage's act, which Blitz, what the slot reels gave.
 * HOW: A double spell counts as a spell. A summoning without an esper named takes the one at
 * member_esper and notes that the character has used it. Item and tool numbers are noted at
 * battler_item_held. Dance and rage begin with their first step. A Blitz that is not known becomes $FF.
 * Five commands (table at C2:4E3C) add the number of their first attack (C2:4E41), held at $EE
 * when that passes 255. Commands with a bit in the table at C2:4E46 have no targets yet.
 * WAITS: no.
 * Entry: the command, with what of it in the high byte; the character's slot. Exit: the same
 * pair as the act needs it.
 */
u16 BattleCommandToAttack(u16 chosen, u8 slot)
{
    enum { ITEM = 0x01, THROW = 0x08, BLITZ = 0x0A, SLOT = 0x0F, RAGE = 0x10, DANCE = 0x13 };
    u8 command = LO(chosen), what = HI(chosen);
    struct r_a8_x8 flag;
    u8 no_targets;
    int i;

    if (command == X_MAGIC) {
        command = MAGIC;
    }
    if (command == SUMMON) {
        u8 who;

        if (what == NONE) {
            what = rd8(member_esper + slot);
        }
        who = rd8(battler_bit + slot);
        set8(summons_used, who);
    }
    if (command == ITEM || command == THROW) {
        wr8(battler_item_held + slot, what);
    }
    if (command == SLOT) {
        what = slots_attack(what);
    }
    if (command == DANCE) {
        wr8(dance_chosen + slot, what);
        wr8(dance_picked, what);
        what = BattleDanceStepAtRandom(slot).a;
    }
    if (command == RAGE) {
        wr8(rage_monster + slot, what);
        what = BattleRageAttackAtRandom(slot);
    }
    if (command == BLITZ && !(what & 0x80)) {
        u8 blitz = BattleBitOfNumber(what);

        if (!(blitz & rd8(blitzes_known))) {
            what = NONE;
        }
    }
    for (i = 4; i >= 0; i--) {
        if (command == rd8(numbered_commands + i)) {
            int attack = what + rd8(numbered_command_first + i);

            what = attack > 0xFF ? 0xEE : (u8)attack;
        }
    }
    flag = BattleBitInTable(command, false);
    no_targets = flag.a & rd8(command_without_targets + flag.x);
    if (no_targets != 0) {
        wr8(act_targets, 0);
        wr8(act_targets + 1, 0);
    }
    return W(what, command);
}

/*
 * @routine C2:4E54 BattleEntryNew
 * WHAT IT DOES: Finds a free place among the 128 for waiting acts.
 * HOW: action_next holds each place's follower in its line; the top bit says that the place is
 * free. The last free one is taken and made its own follower, which is how a line ends. With none
 * free place 0 is taken from whoever has it.
 * WAITS: no.
 * Entry: nothing. Exit: the place.
 */
u8 BattleEntryNew(void)
{
    int place = 0x7F;

    while (place >= 0 && !(rd8(action_next + place) & 0x80)) {
        place--;
    }
    if (place < 0) {
        place = 0;
    }
    wr8(action_next + place, (u8)place);
    return (u8)place;
}

/*
 * @routine C2:4E66 BattleQueueGetReady
 * WHAT IT DOES: Puts a battler into the line of those who make ready: the wait before the act.
 * HOW: The ring at ready_list with ready_list_end as its end; then bit 0 of the battler's flags at
 * fighter_marks_2 goes off.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleQueueGetReady(u8 slot)
{
    u8 end = rd8(ready_list_end);

    wr8(ready_list + end, slot);
    inc8(ready_list_end);
    BattleStateFlagsKeep(0xFE, slot);
}

/*
 * @routine C2:4E77 BattleQueueTurn
 * WHAT IT DOES: Puts a battler into the line of those whose turn has come.
 * HOW: The ring at turn_list with turn_list_end as its end.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleQueueTurn(u8 slot)
{
    u8 end = rd8(turn_list_end);

    wr8(turn_list + end, slot);
    inc8(turn_list_end);
}

/*
 * @routine C2:4E84 BattleQueueAnswer
 * WHAT IT DOES: Puts a battler into the line of those who answer an act.
 * HOW: The ring at counter_list with counter_list_end as its end.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleQueueAnswer(u8 slot)
{
    u8 end = rd8(counter_list_end);

    wr8(counter_list + end, slot);
    inc8(counter_list_end);
}

/*
 * @routine C2:4E91 BattleActNow
 * WHAT IT DOES: Has the battle itself do something before anybody's next turn: a scene, a
 * message, a change of who is there.
 * HOW: A new entry at the end of the line at forced_action, which begins with it if it was empty.
 * WAITS: no.
 * Entry: the command; what of it, or whose it is. Exit: the high byte of A, that of the
 * targets.
 */
u16 BattleActNow(u8 command, u8 what)
{
    u8 place, first;

    wr8(action_to_queue, command);
    wr8(action_to_queue + 1, what);
    place = BattleEntryNew();
    first = rd8(forced_action);
    if (first == NONE) {
        wr8(forced_action, place);
        first = place;
    }
    return BattleEntryAppend(first, what, place, 0);
}

/*
 * @routine C2:4EAD BattleActByOccasion
 * WHAT IT DOES: Puts an act that a monster's script asks for where it belongs: among its answers
 * when the script is answering, otherwise among its turns.
 * HOW: Bit 0 of battle_marks says which. With a 16-bit A the byte after it is read too, to no
 * effect.
 * WAITS: no.
 * Entry: the battler's slot; the act at action_to_queue. Exit: nothing.
 */
void BattleActByOccasion(u8 slot)
{
    if (rd8(battle_marks) & 0x01) {
        (void)BattleActAnswer(slot);
    } else {
        (void)BattleActTurn(slot);
    }
}

void BattleActByOccasion_a16(u8 slot)
{
    if (rd16(battle_marks) & 0x0001) {
        (void)BattleActAnswer(slot);
    } else {
        (void)BattleActTurn(slot);
    }
}

/*
 * @routine C2:4EB2 BattleActAnswer
 * WHAT IT DOES: Puts an act at the end of a battler's line of answers.
 * HOW: The line begins at counter_queue. If it was empty the battler joins those who answer.
 * WAITS: no.
 * Entry: the battler's slot; the act at action_to_queue. Exit: the high byte of A, that of the
 * targets.
 */
u16 BattleActAnswer(u8 slot)
{
    u8 place = BattleEntryNew();
    u8 first = rd8(counter_queue + slot);

    if (first == NONE) {
        BattleQueueAnswer(slot);
        wr8(counter_queue + slot, place);
        first = place;
    }
    return BattleEntryAppend(first, slot, place, 0);
}

/*
 * @routine C2:4ECB BattleActTurn
 * WHAT IT DOES: Puts an act at the end of a battler's line of turns.
 * HOW: The line begins at turn_queue.
 * WAITS: no.
 * Entry: the battler's slot; the act at action_to_queue. Exit: the high byte of A, that of the
 * targets.
 */
u16 BattleActTurn(u8 slot)
{
    u8 place = BattleEntryNew();
    u8 first = rd8(turn_queue + slot);

    if (first == NONE) {
        wr8(turn_queue + slot, place);
        first = place;
    }
    return BattleEntryAppend(first, slot, place, 0);
}

/*
 * @routine C2:4EDF BattleEntryAppend
 * WHAT IT DOES: Hangs a new entry on the end of a line of acts and fills it in.
 * HOW: Follows action_next to the entry that is its own follower and makes the new one its
 * follower. The entry gets its cost in magic points (action_mp_cost), the command and what of it
 * (action_command) and the targets (action_targets), each two bytes an entry.
 * WAITS: no.
 * Entry: the line's first entry; the battler's slot; the new entry; the Y that the
 * original's jumpers had saved, unused. Exit: the targets in A.
 */
u16 BattleEntryAppend(u8 first, u8 slot, u8 place, u8 kept)
{
    u8 last = first, index;
    u16 targets;

    (void)kept;
    for (;;) {
        u8 follower;

        if (last == rd8(action_next + last)) {
            break;
        }
        follower = rd8(action_next + last);
        if (follower & 0x80) {
            break;
        }
        last = follower;
    }
    wr8(action_next + last, place);
    index = (u8)(place << 1);
    wr8(action_mp_cost + index, BattleActCost(slot));
    wr16(action_command + index, rd16(action_to_queue));
    targets = rd16(act_targets);
    wr16(action_targets + index, targets);
    return targets;
}

/*
 * @routine C2:4F08 BattleActCost
 * WHAT IT DOES: What the act about to go into a line costs in magic points.
 * HOW: Only for spells, double spells, lores and summonings, and not when bit $40 of battle_marks,
 * which is used up, says it is free. A character pays what the spell costs in his own list, where
 * relics have changed it (four bytes a spell, found through spell_place); a spell not in the list
 * is free. A monster pays what the spell's data says, 14 bytes a spell.
 * WAITS: no.
 * Entry: the battler's slot. Exit: the cost.
 */
u8 BattleActCost(u8 slot)
{
    u8 flags, command, spell, place, cost;
    u16 entry;

    flags = rd8(battle_marks);
    wr8(battle_marks, flags & 0xBF);
    if (flags & 0x40) {
        return 0;
    }
    command = rd8(action_to_queue);
    if (command != SUMMON && command != LORE && command != MAGIC && command != X_MAGIC) {
        return 0;
    }
    spell = rd8(action_to_queue + 1);
    if (slot < 8) {
        place = rd8(spell_place + spell);
        if (place == NONE) {
            return 0;
        }
        entry = (u16)(place * 4 + rd16(member_spell_list + slot));
        cost = rd8(battle_work_ram + 3 + entry);
    } else {
        entry = BattleMultiplyBytes(W(spell, 0x0E));
        cost = rd8(attack_cost + entry);
    }
    return cost;
}
