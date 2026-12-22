/*
 * Putting states in force. Attacks only mark what they would set and clear;
 * after the attack it is all settled for every battler at once.
 *
 * The states of a battler are two words, at $3EE4 and $3EF8. While they are
 * worked out: $F8 and $FA the states as they are, $FC and $FE those to set,
 * $F4 and $F6 those to clear, the first word and the second of each.
 */
#include "ff6.h"

enum {
    LAST_BATTLER = 0x12,
    /* first word */
    ZOMBIE = 0x0002,
    VANISH = 0x0010,
    STONE = 0x0040,
    WOUND = 0x0080,
    CONDEMNED = 0x0100,
    NEAR_DEATH = 0x0200,
    /* second word */
    FREEZE = 0x0200
};

enum change { SET_FIRST, SET_SECOND, CLEAR_FIRST, CLEAR_SECOND };

/* Calls the routine for each state in `states`, from bit 15 down. */
static void run_changes(enum change which, u16 states, u8 battler)
{
    int row;

    wr16(battle_scratch_2, states);
    for (row = 0x1E; row >= 0; row -= 2) {
        u16 left = rd16(battle_scratch_2);

        wr16(battle_scratch_2, (u16)(left << 1));
        if (!(left & 0x8000)) {
            continue;
        }
        switch (which) {
        case SET_FIRST:
            (void)BattleStatusSetFirstTable((u16)row, (u8)row, battler);
            break;
        case SET_SECOND:
            BattleStatusSetSecondTable((u16)row, battler);
            break;
        case CLEAR_FIRST:
            (void)BattleStatusClearFirstTable((u16)row, (u8)row, battler);
            break;
        case CLEAR_SECOND:
            (void)BattleStatusClearSecondTable((u16)row, (u8)row, battler);
            break;
        }
    }
}

/*
 * @routine C2:4391 BattleSettleStates
 * WHAT IT DOES: Puts all marked states in force, for every battler who is there.
 * HOW: For each, the changes are worked out, and each state set or cleared runs its own routine from four
 * tables: set and clear, first word and second. States a battler cannot have changed are left
 * out. Then the new states are stored and the marks wiped.
 * WAITS: no.
 * Entry: nothing. Exit: a what the last battler left there, y is $FE.
 */
struct r_a16_y8 BattleSettleStates(void)
{
    u16 last = 0;
    int battler;

    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        u8 y = (u8)battler;
        u16 flags = rd16(fighter_marks + y);
        u16 states;

        last = flags >> 1;
        if (!(flags & 0x0001)) {
            continue;
        }
        BattleGatherStates(y);
        states = rd16(states_to_set_1);
        if (states != 0) {
            run_changes(SET_FIRST, states, y);
        }
        states = rd16(states_to_set_2);
        if (states != 0) {
            run_changes(SET_SECOND, states, y);
        }
        states = rd16(states_to_clear_1);
        states &= rd16(open_states_1 + y);
        wr16(states_to_clear_1, states);
        if (states != 0) {
            run_changes(CLEAR_FIRST, states, y);
        }
        states = rd16(states_to_clear_2);
        states &= rd16(open_states_2 + y);
        wr16(states_to_clear_2, states);
        if (states != 0) {
            run_changes(CLEAR_SECOND, states, y);
        }
        BattleSumStates();
        BattleStoreStates(y);
        last = BattleForgetMarkedStates(y);
    }
    return (struct r_a16_y8){ last, 0xFE };
}

/*
 * @routine C2:4406 BattleMarkStatesOfAttack
 * WHAT IT DOES: Marks on a target the states the attack sets, clears or turns over.
 * HOW: BattleStatesOfAttack works them out. Unless the top bit of $B3 is set, Vanish is not cleared. An
 * attack that drains and has the wound or the zombie state kills the undead for certain. The marks
 * are added to those at $3DD4, $3DE8, $3DFC and $3E10. If the attack does nothing but
 * set states (bit 0 of $11A7) and the target can have none of them, it misses.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleMarkStatesOfAttack(u8 y)
{
    u16 bits;

    wr16(states_held_1, rd16(fighter_states_1 + y));
    wr16(states_held_2, rd16(fighter_states_2 + y));
    BattleStatesOfAttack();
    if (!(rd8(act_switches_2) & 0x80)) {
        clear8(states_to_clear_1, VANISH);
    }
    if ((rd8(battler_nature + y) & 0x80) && (rd8(attack_flags_1) & 0x08) && (rd8(attack_flags_3) & 0x04)
        && (rd8(attack_states) & (WOUND | ZOMBIE))) {
        set8(states_to_set_1, WOUND);
    }
    BattleStatusGive_a16(rd16(states_to_set_1), y);
    bits = rd16(states_to_set_2);
    wr16(states_set_marked_2 + y, bits | rd16(states_set_marked_2 + y));
    bits = rd16(states_to_clear_1);
    wr16(states_clear_marked_1 + y, bits | rd16(states_clear_marked_1 + y));
    bits = rd16(states_to_clear_2);
    wr16(states_clear_marked_2 + y, bits | rd16(states_clear_marked_2 + y));

    if (!(rd16(attack_flags_4) & 0x0001)) {
        return;
    }
    bits = rd16(states_to_set_1);
    bits |= rd16(states_to_clear_1);
    if (bits & rd16(open_states_1 + y)) {
        return;
    }
    bits = rd16(states_to_set_2);
    bits |= rd16(states_to_clear_2);
    if (bits & rd16(open_states_2 + y)) {
        return;
    }
    bits = rd16(battler_bit + y);
    wr16(target_missed, bits);
    set16(targets_missed, bits);
}

/*
 * @routine C2:447F BattleSumStates
 * WHAT IT DOES: Works out what a battler's states will be: those he has and those to set, less those to
 * clear.
 * HOW: Leaves the two words at $FC and $FE.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleSumStates(void)
{
    set16(states_to_set_1, rd16(states_held_1));
    clear16(states_to_set_1, rd16(states_to_clear_1));
    set16(states_to_set_2, rd16(states_held_2));
    clear16(states_to_set_2, rd16(states_to_clear_2));
}

/*
 * @routine C2:4490 BattleStatesOfAttack
 * WHAT IT DOES: Works out which states an attack sets and which it clears on a target.
 * HOW: Bits 2 and 3 of $11A4 say how it treats its states at $11AA: sets, clears or turns over. Besides,
 * magic makes the vanished seen again and fire thaws the frozen, unless the attack sets that state itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStatesOfAttack(void)
{
    u8 way = (rd8(attack_flags_3) & 0x0C) >> 1;

    wr16(states_to_set_1, 0);
    wr16(states_to_set_2, 0);
    wr16(states_to_clear_1, 0);
    wr16(states_to_clear_2, 0);
    BattleStatesOfAttackTable(way);
    if (!(rd16(attack_flags_1) & 0x0001) && (rd16(states_held_1) & VANISH) && !(rd16(attack_states) & VANISH)) {
        set16(states_to_clear_1, VANISH);
    }
    if ((rd16(attack_element) & 0x0001) && (rd16(states_held_2) & FREEZE) && !(rd16(hand_attack) & FREEZE)) {
        set16(states_to_clear_2, FREEZE);
    }
}

/*
 * @routine C2:44D7 BattleAttackSetsStates
 * WHAT IT DOES: The attack sets the states it has that the target has not.
 * HOW: $FC and $FE from $11AA and $11AC, less $F8 and $FA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackSetsStates(void)
{
    wr16(states_to_set_1, rd16(attack_states));
    clear16(states_to_set_1, rd16(states_held_1));
    wr16(states_to_set_2, rd16(hand_attack));
    clear16(states_to_set_2, rd16(states_held_2));
}

/*
 * @routine C2:44EA BattleAttackClearsStates
 * WHAT IT DOES: The attack clears the states it has that the target has too.
 * HOW: $F4 and $F6 from what $11AA and $11AC share with $F8 and $FA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackClearsStates(void)
{
    u16 states = rd16(attack_states);

    states &= rd16(states_held_1);
    wr16(states_to_clear_1, states);
    states = rd16(hand_attack);
    states &= rd16(states_held_2);
    wr16(states_to_clear_2, states);
}

/*
 * @routine C2:44F9 BattleAttackTurnsStates
 * WHAT IT DOES: The attack turns its states over: those the target has are cleared, the others set.
 * HOW: Does the two routines before it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackTurnsStates(void)
{
    BattleAttackSetsStates();
    BattleAttackClearsStates();
}

/*
 * @routine C2:44FF BattleForgetMarkedStates
 * WHAT IT DOES: Wipes the states marked to be set or cleared on a battler.
 * HOW: Four words, $3DD4, $3DE8, $3DFC and $3E10.
 * WAITS: no.
 * Entry: y the battler. Exit: 0.
 */
u16 BattleForgetMarkedStates(u8 y)
{
    wr16(states_set_marked_1 + y, 0);
    wr16(states_set_marked_2 + y, 0);
    wr16(states_clear_marked_1 + y, 0);
    wr16(states_clear_marked_2 + y, 0);
    return 0;
}

/*
 * @routine C2:450D BattleGatherStates
 * WHAT IT DOES: Gathers a battler's states and the marked changes, and adds those that follow from his HP.
 * HOW: Only states he can have (the masks at $331C and $3330) are set. Near death is set at an eighth of the
 * greatest HP or less and cleared above. Stone goes through its routine again every time. One who becomes
 * a zombie instead of dying (bit 1 of $3E4D) has the wound changed to that, and loses the state condemned.
 * If somebody attacked him (top bit of $32E0) the states to come are kept at $3E60 and $3E74 for the
 * scripts that answer attacks.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleGatherStates(u8 y)
{
    u16 states, eighth;
    bool weak;

    wr16(states_to_clear_1, rd16(states_clear_marked_1 + y));
    wr16(states_to_clear_2, rd16(states_clear_marked_2 + y));
    states = rd16(states_set_marked_1 + y);
    states &= rd16(open_states_1 + y);
    wr16(states_to_set_1, states);
    states = rd16(states_set_marked_2 + y);
    states &= rd16(open_states_2 + y);
    wr16(states_to_set_2, states);
    states = rd16(fighter_states_1 + y);
    wr16(states_held_1, states);
    set16(states_to_set_1, states & STONE);
    wr16(states_held_2, rd16(fighter_states_2 + y));

    eighth = rd16(fighter_hp_most + y) >> 3;
    weak = eighth >= rd16(fighter_hp + y);
    if (rd16(states_held_1) & NEAR_DEATH) {
        if (!weak) {
            set16(states_to_clear_1, NEAR_DEATH);
        }
    } else if (weak) {
        set16(states_to_set_1, NEAR_DEATH);
    }

    /* the word one below $FC, whose top bit is the wound */
    if (rd16(states_held_2 + 1) & 0x8000) {
        states = rd16(battler_lasting_marks + y) & ZOMBIE;
        if (states != 0) {
            states |= rd16(states_to_set_1);
            wr16(states_to_set_1, states & 0xFF7F);
            set16(states_to_clear_1, CONDEMNED);
        }
    }

    if (rd16(turn_queue + 19 + y) & 0x8000) {
        u16 set_first = rd16(states_to_set_1);
        u16 set_second = rd16(states_to_set_2);

        BattleSumStates();
        wr16(states_answered_1 + y, rd16(states_to_set_1));
        wr16(states_answered_2 + y, rd16(states_to_set_2));
        wr16(states_to_set_2, set_second);
        wr16(states_to_set_1, set_first);
    }
}

/*
 * @routine C2:4585 BattleStoreStates
 * WHAT IT DOES: Stores a battler's new states.
 * HOW: A zombie has none of the states $B205 of the first word beside it.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleStoreStates(u8 y)
{
    u16 states = rd16(states_to_set_1);

    if (states & ZOMBIE) {
        states &= 0x4DFA;
    }
    wr16(fighter_states_1 + y, states);
    wr16(fighter_states_2 + y, rd16(states_to_set_2));
}

/*
 * @routine C2:4598 BattleMeetOpposites
 * WHAT IT DOES: Marks states to be cleared, as far as the battler has them or is about to have them.
 * HOW: Those among $F8 and $FC go to $F4.
 * WAITS: no.
 * Entry: the states. Exit: nothing.
 */
void BattleMeetOpposites(u16 opposites)
{
    u16 has = rd16(states_held_1);

    has |= rd16(states_to_set_1);
    set16(states_to_clear_1, has & opposites);
}

/*
 * @routine C2:45A3 BattleZombieBegins
 * WHAT IT DOES: What goes with becoming a zombie: the wound goes away, and the battler counts as changed.
 * HOW: Clears the wound, adds the battler to $3A56 as the wounded are, and marks him at $3A4A.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleZombieBegins(u8 y)
{
    BattleMeetOpposites(WOUND);
    BattleNoteFallen(y);
    BattleMarkChangedMember(y);
}

/*
 * @routine C2:45AE BattleZombieEnds
 * WHAT IT DOES: What goes with ceasing to be a zombie.
 * HOW: Does C2:469C, which puts an enemy back among the living, and marks the battler at $3A4A.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleZombieEnds(u8 y)
{
    BattleMonsterStandsAgain(y);
    BattleMarkChangedMember(y);
}

/*
 * @routine C2:45B3 BattleMuddleBegins
 * WHAT IT DOES: What goes with becoming muddled: the battler is shown facing his own side.
 * HOW: Adds his bit to those at $2F53 and marks him at $3A4A.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleMuddleBegins(u8 y)
{
    set16(battlers_turned_round, rd16(battler_bit + y));
    BattleMarkChangedMember(y);
}

/*
 * @routine C2:45BB BattleMuddleEnds
 * WHAT IT DOES: What goes with coming to one's senses: the battler faces the other side again.
 * HOW: Takes his bit off $2F53 and marks him at $3A4A.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleMuddleEnds(u8 y)
{
    clear16(battlers_turned_round, rd16(battler_bit + y));
    BattleMarkChangedMember(y);
}

/*
 * @routine C2:45C1 BattleMarkChangedMember
 * WHAT IT DOES: Marks a member at $3A4A as one whose way of choosing commands has changed.
 * HOW: Only the low byte of his bit, so nothing is marked for an enemy.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleMarkChangedMember(u8 y)
{
    set16(members_changed, rd8(battler_bit + y));
}
