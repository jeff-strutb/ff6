/*
 * What an attack's special effect does to each target it hits.
 *
 * BattleHitEffect calls one of these routines for every target. Some need the
 * attacker too, and find it on the stack, where BattleHitEffect pushed it.
 */
#include "ff6.h"

enum {
    FIRST_ENEMY = 8,        /* battlers below this are party members */
    NONE = 0xFF
};

/*
 * @routine C2:387E BattleHitEffect
 * WHAT IT DOES: Carries out the attack's special effect on one target.
 * HOW: $11A9, twice the effect's number, picks the routine from the table at C2:3DCD. The attacker
 * is pushed first, and those routines that need him read him off the stack.
 * WAITS: no.
 * Entry: x the attacker, y the target, c goes on to the effect. Exit: nothing.
 */
void BattleHitEffect(u8 x, u8 y, bool c)
{
    u8 effect = rd8(attack_effect);

    BattleHitEffectTable(effect, y, c, x);
    BattleHitNoEffect();
}

/*
 * @routine C2:388C BattleHitNoEffect
 * WHAT IT DOES: Nothing: the entry for attacks without an effect on their targets.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitNoEffect(void)
{
}

/*
 * @routine C2:388D BattleHitCleave
 * WHAT IT DOES: May kill the target outright, with the animation $EE of a body cut in two.
 * HOW: BattleKillOutright with the carry set, so the undead have no worse a chance.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitCleave(u8 y)
{
    BattleKillOutright(0xEE, y, true);
}

/*
 * @routine C2:3890 BattleKillOutright
 * WHAT IT DOES: One time in four, and if the target's stamina does not save it, kills the target at once.
 * HOW: Not for those protected from it (bit 2 of $3AA1). With c clear the undead are hit every time. The
 * US version does nothing while a jump has further blows to come. The target leaves the
 * attack's targets and is marked to be wounded; the animation is queued. An enemy
 * killed by animation $EE is also marked to be hidden.
 * WAITS: no.
 * Entry: a the animation, y the target, c clear if the undead cannot escape. Exit: nothing.
 */
void BattleKillOutright(u8 a, u8 y, bool c)
{
    enum { CUT_IN_TWO = 0xEE };
    u8 low, high;

    if (rd8(fighter_marks_2 + y) & 0x04) {
        BattleHitNoEffect();
        return;
    }
    if (c || !(rd8(battler_nature + y) & 0x80)) {
        if (BattleRandomByte() >= 0x40 || BattleRollStamina(y)) {
            BattleHitNoEffect();
            return;
        }
    }
#if !JP
    if (rd8(strikes_left) != 0 && rd8(act_shown_kind) == 0x16) {
        BattleHitNoEffect();
        return;
    }
#endif
    low = rd8(battler_bit + y);
    set8(act_record_hit, low);
    clear8(targets_spare, low);
    high = rd8(battler_bit + 1 + y);
    set8(act_record_hit + 1, high);
    clear8(targets_spare + 1, high);
    set8(act_record_flags, 0x10);
    BattleStatusGive(0x80, y);
    wr8(empty_act_shown, 0);
    wr8(attack_power, 0);
    wr8(act_shown_kind, 0x02);
    wr8(act_shown_number, a);
    if (a == CUT_IN_TWO && y >= FIRST_ENEMY) {
        set8(states_set_marked_2 + 1 + y, 0x20);
    }
    (void)BattleShowAttack();
    BattleActRecordAdd();
}

/*
 * @routine C2:38F2 BattleHitManEater
 * WHAT IT DOES: Doubles the damage to human targets.
 * HOW: Bit 4 of $3C95 marks a human; the count of halves at $BC goes up by two.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitManEater(u8 y)
{
    if (rd8(battler_nature + y) & 0x10) {
        inc8(strength_steps);
        inc8(strength_steps);
    }
    BattleHitReturn();
}

/*
 * @routine C2:38FD BattleHitReturn
 * WHAT IT DOES: Nothing: the way out for the two effects beside it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitReturn(void)
{
}

/*
 * @routine C2:38FE BattleHitSniper
 * WHAT IT DOES: Half the time the blow is stronger by a half; against a floating target it is then
 * much stronger still, with another animation.
 * HOW: One more at $BC, and three more if the target floats (top bit of $3EF9) and the command is a
 * plain fight. The entry shown for the attack is rewritten as command 8, throwing the weapon.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitSniper(u8 y)
{
    if (!BattleTossCoin()) {
        BattleHitReturn();
        return;
    }
    inc8(strength_steps);
    if (!(rd8(fighter_states_2 + 1 + y) & 0x80)) {
        BattleHitReturn();
        return;
    }
    if (rd8(act_shown_kind) != 0x00) {
        BattleHitReturn();
        return;
    }
    inc8(strength_steps);
    inc8(strength_steps);
    inc8(strength_steps);
    wr8(act_shown_kind, 0x08);
    wr8(act_shown_number, (u8)(rd8(act_shown_detail) - 1));
    BattleShowAttackInstead();
}

/*
 * @routine C2:3922 BattleHitSameLevel
 * WHAT IT DOES: Eight times the damage if the attacker and the target have the same level.
 * HOW: Fourteen more halves at $BC: $0D and the carry, which the equal compare has set.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitSameLevel(u8 y, u8 attacker)
{
    u8 level = rd8(fighter_level + attacker);

    if (level == rd8(fighter_level + y)) {
        wr8(strength_steps, (u8)(rd8(strength_steps) + 14));
    }
}

/*
 * @routine C2:3934 BattleHitMakeJump
 * WHAT IT DOES: Makes the target jump at once: command $16, with no attack and no target chosen.
 * HOW: A new place in the list of waiting actions is put in front of the target's own: $32CC is the head
 * and $3184 the next one of each. Bit 0 of $3204 is set too.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitMakeJump(u8 y)
{
    u8 old_head, place, entry;

    BattlePutRightLater(0x01, y);
    old_head = rd8(turn_queue + y);
    place = BattleEntryNew();
    wr8(turn_queue + y, place);
    entry = (u8)(place << 1);
    if (old_head != NONE) {
        wr8(action_next + place, old_head);
    }
    wr8(action_mp_cost + entry, 0);
    wr16(action_targets + entry, 0);
    wr16(action_command + entry, 0x0016);
}

/*
 * @routine C2:395E BattleHitSendAwayKept
 * WHAT IT DOES: Sends the target out of the battle and marks it at $3A8A.
 * HOW: The low byte of its bit only, so the mark is for party members.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitSendAwayKept(u8 y)
{
    set8(members_swallowed, rd8(battler_bit + y));
    BattleHitSendAway(y);
}

/*
 * @routine C2:3966 BattleHitSendAwayForGood
 * WHAT IT DOES: Sends the target out of the battle and marks it at $3A88.
 * HOW: The low byte of its bit only, so the mark is for party members.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitSendAwayForGood(u8 y)
{
    set8(members_lost_for_good, rd8(battler_bit + y));
    BattleHitSendAway(y);
}

/*
 * @routine C2:396C BattleHitSendAway
 * WHAT IT DOES: Sends the target out of the battle.
 * HOW: Adds its bit to those to be taken off the field at $2F4C and to those escaped at $3A39.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitSendAway(u8 y)
{
    u16 bit = rd16(battler_bit + y);

    set16(battlers_going, bit);
    set16(members_gone, bit);
}

/*
 * @routine C2:3978 BattleHitHalveLevel
 * WHAT IT DOES: Halves the target's level, rounding up.
 * HOW: Adds one and shifts, so level 255 becomes 0.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitHalveLevel(u8 y)
{
    u8 level;

    inc8(fighter_level + y);
    level = rd8(fighter_level + y);
    wr8(fighter_level + y, level >> 1);
}

/*
 * @routine C2:3980 BattleHitChangeRow
 * WHAT IT DOES: Sends the target to the other row.
 * HOW: Turns bit 5 of $3AA1 over.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitChangeRow(u8 y)
{
    wr8(fighter_marks_2 + y, rd8(fighter_marks_2 + y) ^ 0x20);
}

/*
 * @routine C2:3989 BattleHitNewWeakness
 * WHAT IT DOES: Gives the target one weak element by chance, and one it absorbs. All but the weak
 * one do nothing to it.
 * HOW: The weak element goes to $3BE0, the others to $3BCD, and one of the others to $3BCC.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitNewWeakness(u8 y)
{
    u16 weak = BattlePickOneBit(0x00FF);
    u8 others = LO(weak) ^ 0xFF;

    wr8(elements_doubled + y, LO(weak));
    wr8(elements_without_effect + y, others);
    wr8(elements_absorbed + y, LO(BattlePickOneBit(W(HI(weak), others))));
}

/*
 * @routine C2:3A3C BattleHitTurnIntoItem
 * WHAT IT DOES: Tries to change an enemy into an item for the attacker.
 * HOW: The low five bits of $3C94 choose a group of four items at C4:7F40, and two coins one of the
 * four. The entry shown for the attack is rewritten to name the item, and the attack is
 * shown after it. The top three bits choose the chance from the table at C2:3DC5. A changed enemy
 * is marked to die, and the item waits at $32F4 for its new owner.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitTurnIntoItem(u8 y, u8 attacker)
{
    u8 kind, group, item, roll;

    if (y < FIRST_ENEMY) {
        BattleHitMissNear(y);
        return;
    }
    kind = rd8(change_item_kind + y);
    group = kind & 0x1F;
    group = (u8)(group << 1 | (BattleTossCoin() ? 1 : 0));
    group = (u8)(group << 1 | (BattleTossCoin() ? 1 : 0));
    wr8(message_values, rd8(change_to_items + group));
    wr8(display_order, 0x02);
    wr8(display_order + 1, 0x1D);
    BattleRewriteShown();
    (void)BattleShowAttack();
    roll = BattleRandomByte();
    if (roll >= rd8(change_to_item_chances + (kind >> 5))) {
        BattleHitMissNear(y);
        return;
    }
    item = rd8(message_values);
    wr8(battler_item_held + attacker, item);
    set8(items_to_hand_back, rd8(battler_bit + attacker));
    BattleStatusGive(0x80, y);
}

/*
 * @routine C2:3A8A BattleHitMissNear
 * WHAT IT DOES: The attack misses this target.
 * HOW: A stepping stone to BattleHitMiss, which is too far for a branch.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitMissNear(u8 y)
{
    BattleHitMiss(y);
}

/*
 * @routine C2:3A8D BattleHitAddWeakness
 * WHAT IT DOES: Makes the target weak to one more element, and says which.
 * HOW: One is picked among those it is not weak to and which have not been switched off for the whole
 * battle at $3EC8; if there are none it misses. The element is taken out of those it halves, absorbs
 * and is immune to. The messages for the eight elements are $0B and on.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitAddWeakness(u8 y)
{
    u8 weak = rd8(elements_doubled + y);
    u8 open = (u8)~(weak | rd8(elements_switched_off));
    u8 element, others;

    if (open == 0) {
#if JP
        BattleHitMiss(y);
#else
        BattleHitMissNear(y);
#endif
        return;
    }
    element = LO(BattlePickOneBit(open));
    wr8(act_message, (u8)(BattleHighestBit(element) + 0x0B));
    set8(elements_doubled + y, element);
    others = (u8)~element;
    wr8(elements_halved + y, rd8(elements_halved + y) & others);
    wr16(elements_absorbed + y, rd16(elements_absorbed + y) & W(others, others));
}

/*
 * @routine C2:3AC5 BattleHitControl
 * WHAT IT DOES: Puts an enemy under the attacker's control, if it can be done and the level contest allows.
 * HOW: Not with members, with enemies protected from it (top bit of $3C80), with those who are
 * already controlled, or in one of the states tested; those misses give message 4. The two of
 * them are tied together at $32B8 and $32B9, and the member's menu is filled with the enemy's
 * attacks. The US version has a flag of its own for the member at $3E4D; both set bit 4 of $3EF9.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitControl(u8 y, u8 attacker)
{
    enum { MESSAGE_CANNOT = 0x04 };
    u8 relics;

    if (y < FIRST_ENEMY || (rd8(monster_traits + y) & 0x80) || !BattleStatusNoneOf(y, 0x2900, 0xB0D2)
        || !(rd8(controlled_by + y) & 0x80)) {
        wr8(act_message, MESSAGE_CANNOT);
        BattleHitMiss(y);
        return;
    }
    relics = rd8(damage_relics + 1 + attacker);
    if (BattleLevelContest(attacker, y, (relics & 0x08) != 0)) {
        BattleHitMiss(y);
        return;
    }
    wr8(control_whom + attacker, y);
    wr8(controlled_by + y, attacker);
    set8(battlers_turned_round + 1, rd8(battler_bit + 1 + y));
#if !JP
    set8(battler_lasting_marks + attacker, 0x01);
#endif
    set8(fighter_states_2 + 1 + attacker, 0x10);
    set8(fighter_marks_2 + y, 0x40);
    BattleMenuForControlled(attacker, y);
}

/*
 * @routine C2:3B1B BattleHitMiss
 * WHAT IT DOES: Turns the hit on this target into a miss.
 * HOW: Marks it at $3A48, which stops the damage, adds it to those missed at $3A5A and takes it off
 * the attack's targets.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitMiss(u8 y)
{
    u16 bit = rd16(battler_bit + y);

    wr16(target_missed, bit);
    set16(targets_missed, bit);
    clear16(act_record_hit, bit);
}

/*
 * @routine C2:3B29 BattleHitSketch
 * WHAT IT DOES: Sketches an enemy: one of its two attacks for this is used at once.
 * HOW: Not with members, nor with enemies protected from it (bit 5 of $3C80), which give message $1F.
 * If the level contest allows it, $3417 names the enemy whose strength the attack will have, the entry
 * shown is rewritten with its number, and the attack goes to $3400. The first of the two at
 * CF:4300 comes up one time in four.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitSketch(u8 y, u8 attacker)
{
    enum { MESSAGE_CANNOT = 0x1F };
    u8 relics;
    u16 pick;
    bool second;

    if (y < FIRST_ENEMY) {
        BattleHitMiss(y);
        return;
    }
    if (rd8(monster_traits + y) & 0x20) {
        wr8(act_message, MESSAGE_CANNOT);
        BattleHitMiss(y);
        return;
    }
    relics = rd8(damage_relics + 1 + attacker);
    if (BattleLevelContest(attacker, y, (relics & 0x04) != 0)) {
        BattleHitMiss(y);
        return;
    }
    wr8(attack_lender, y);
    wr8(act_shown_detail, (u8)(y - FIRST_ENEMY) >> 1);
    BattleShowAttackInstead();
    second = BattleRandomByte() >= 0x40;
    pick = (u16)(rd16(monster_number_by_slot + y) << 1 | (second ? 1 : 0));
    wr8(attack_waiting, LO(rd16(sketch_attacks + pick)));
}

/*
 * @routine C2:3B6B BattleHitNotFloating
 * WHAT IT DOES: Misses targets that float.
 * HOW: The top bit of $3EF9.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitNotFloating(u8 y)
{
    if (rd8(fighter_states_2 + 1 + y) & 0x80) {
        BattleHitMiss(y);
    }
}

/*
 * @routine C2:3B71 BattleHitLeap
 * WHAT IT DOES: The attacker leaps after the enemies, which ends the battle for the party.
 * HOW: Only where bit 3 of $2F49 allows it and with two members or more on their feet; otherwise it
 * misses with message 5. The attacker is marked to be hidden, and $3A6E is the way the battle ends.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitLeap(u8 y, u8 attacker)
{
    enum { MESSAGE_CANNOT = 0x05, END_BY_LEAP = 0x04 };

    if ((rd8(battle_options) & 0x08) || rd8(members_able_count) < 2) {
        wr8(act_message, MESSAGE_CANNOT);
        BattleHitMiss(y);
        return;
    }
    set8(states_set_marked_2 + 1 + attacker, 0x20);
    wr8(battle_end_way, END_BY_LEAP);
}

/*
 * @routine C2:3B98 BattleHitTakeAlong
 * WHAT IT DOES: The attacker, a party member, leaves the battle for good and takes the target with him.
 * HOW: Both are marked to be hidden and to die, and each is noted as the other's attacker.
 * WAITS: no.
 * Entry: y the target, c goes into the notes, the attacker from the stack. Exit: nothing.
 */
void BattleHitTakeAlong(u8 y, bool c, u8 attacker)
{
    u8 bit = rd8(battler_bit + attacker);

    set8(battlers_going, bit);
    set8(members_lost_for_good, bit);
    BattleTakeOutOfFight(attacker, y, c);
    BattleTakeOutOfFight(y, y, c);
    BattleRememberAttacker(y, attacker);
}

/*
 * @routine C2:3BB0 BattleHitStatePerDraw
 * WHAT IT DOES: Gives the target one state by chance for each time it was drawn as a target.
 * HOW: The four draws are at $3A5C. The states the attack would have set together are forgotten first.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitStatePerDraw(u8 y)
{
    u16 bit;
    int draw;

    (void)BattleForgetMarkedStates(y);
    bit = rd16(battler_bit + y);
    for (draw = 6; draw >= 0; draw -= 2) {
        if (rd16(targets_drawn + (u32)draw) & bit) {
            BattleGiveOneState(y);
        }
    }
}

/*
 * @routine C2:3BCB BattleHitOneState
 * WHAT IT DOES: Gives the target just one of the attack's states, by chance.
 * HOW: Forgets the states the attack would have set together, then falls into the choice.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitOneState(u8 y)
{
    (void)BattleForgetMarkedStates(y);
    BattleGiveOneState(y);
}

/*
 * @routine C2:3BD0 BattleGiveOneState
 * WHAT IT DOES: Marks one of the attack's states, by chance, to be set on the target.
 * HOW: The states are two words at $11AA. Their bits are counted, and a number below the sum of both
 * says which word is drawn from, so that every state is as likely as the others.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleGiveOneState(u8 y)
{
    u8 in_first, in_second, roll;
    bool from_second;
    u16 state;

    in_first = BattleCountBits_a16(rd16(attack_states));
    wr8(battle_scratch_1, in_first);
    in_second = BattleCountBits_a16(rd16(hand_attack));
    roll = LO(BattleRandomBelow((u8)(in_second + rd8(battle_scratch_1))));
    from_second = roll >= rd8(battle_scratch_1);
    state = rd16(attack_states);
    if (from_second) {
        state = rd16(hand_attack);
    }
    state = BattlePickOneBit(state);
    if (from_second) {
        set16(states_set_marked_2 + y, state);
    } else {
        BattleStatusGive_a16(state, y);
    }
}

/*
 * @routine C2:3C04 BattleHitExchangeStates
 * WHAT IT DOES: The attacker and the target exchange their states.
 * HOW: What both have stays. Of the rest, what one has is set on the other at $3DD4 or $3DE8 and taken
 * off himself at $3DFC or $3E10; it all comes into force when the states are next settled.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitExchangeStates(u8 y, u8 attacker)
{
    u16 mine, theirs, gives;

    mine = rd16(fighter_states_1 + attacker);
    theirs = rd16(fighter_states_1 + y);
    wr16(battle_scratch_1, (u16)~(mine & theirs));
    gives = rd16(fighter_states_1 + attacker);
    gives &= rd16(battle_scratch_1);
    wr16(states_set_marked_1 + y, gives);
    wr16(states_clear_marked_1 + attacker, gives);
    gives = rd16(fighter_states_1 + y);
    gives &= rd16(battle_scratch_1);
    wr16(states_set_marked_1 + attacker, gives);
    wr16(states_clear_marked_1 + y, gives);

    mine = rd16(fighter_states_2 + attacker);
    theirs = rd16(fighter_states_2 + y);
    wr16(battle_scratch_1, (u16)~(mine & theirs));
    gives = rd16(fighter_states_2 + attacker);
    gives &= rd16(battle_scratch_1);
    wr16(states_set_marked_2 + y, gives);
    wr16(states_clear_marked_2 + attacker, gives);
    gives = rd16(fighter_states_2 + y);
    gives &= rd16(battle_scratch_1);
    wr16(states_set_marked_2 + attacker, gives);
    wr16(states_clear_marked_2 + y, gives);
}

/*
 * @routine C2:3C4C BattleHitNotOnSelf
 * WHAT IT DOES: When the attacker is his own target, sets the target aside from those the attack is
 * shown on.
 * HOW: Takes the low byte of his bit off $A4.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitNotOnSelf(u8 y, u8 attacker)
{
    wr8(battle_scratch_1, attacker);
    if (y == rd8(battle_scratch_1)) {
        clear8(act_record_hit, rd8(battler_bit + attacker));
    }
    BattleHitReturnTwo();
}

/*
 * @routine C2:3C5A BattleHitReturnTwo
 * WHAT IT DOES: Nothing: the way out for two effects beside it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitReturnTwo(void)
{
}

/*
 * @routine C2:3C5B BattleHitScan
 * WHAT IT DOES: Shows what there is to know about the target.
 * HOW: Queues command $27 for the target, which prints it. Enemies protected from it (bit 4 of $3C80)
 * give message $2C instead.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitScan(u8 y)
{
    enum { COMMAND_TELL = 0x27, MESSAGE_CANNOT = 0x2C };

    if (rd8(monster_traits + y) & 0x10) {
        wr8(act_message, MESSAGE_CANNOT);
        return;
    }
    (void)BattleActNow(COMMAND_TELL, y);
}

/*
 * @routine C2:3C6E BattleHitUnlessProtected
 * WHAT IT DOES: Misses targets that have bit 2 of $3C80.
 * HOW: Tests it and falls into the miss.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitUnlessProtected(u8 y)
{
    if (!(rd8(monster_traits + y) & 0x04)) {
        BattleHitReturnTwo();
        return;
    }
    BattleHitMissNearTwo(y);
}

/*
 * @routine C2:3C75 BattleHitMissNearTwo
 * WHAT IT DOES: The attack misses this target.
 * HOW: A stepping stone to BattleHitMiss.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitMissNearTwo(u8 y)
{
    BattleHitMiss(y);
}

/*
 * @routine C2:3C78 BattleHitDoom
 * WHAT IT DOES: The target will fall apart when it next moves.
 * HOW: Misses those protected from death (bit 2 of $3AA1). Clears bit 2 of $3205, which
 * BattleDoomedAttackerDies looks at, and gives message $13.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitDoom(u8 y)
{
    enum { MESSAGE_DOOM = 0x13 };

    if (rd8(fighter_marks_2 + y) & 0x04) {
        BattleHitMissNearTwo(y);
        return;
    }
    wr8(act_message, MESSAGE_DOOM);
    clear8(battler_turn_bits + y, 0x04);
    BattleHitClearMark();
}

/*
 * @routine C2:3C8C BattleHitClearMark
 * WHAT IT DOES: Sets the mark at $341A to zero.
 * HOW: One store.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitClearMark(void)
{
    wr8(answers_allowed, 0);
}

/*
 * @routine C2:3C90 BattleHitNothing
 * WHAT IT DOES: Nothing: an effect that was emptied.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitNothing(void)
{
}

/*
 * @routine C2:3C91 BattleHitCharm
 * WHAT IT DOES: The attacker charms the target, if he has not charmed anybody else.
 * HOW: $3394 has the one charmed by a battler and $3395 the one a battler is charmed by.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitCharm(u8 y, u8 attacker)
{
    if (!(rd8(charmed_one + attacker) & 0x80)) {
        BattleHitMissNearTwo(y);
        return;
    }
    wr8(charmed_one + attacker, y);
    wr8(charmed_by + y, attacker);
}

/*
 * @routine C2:3CA2 BattleHitRest
 * WHAT IT DOES: Gives a sleeping target all its HP and MP back. Misses those who are awake.
 * HOW: The top bit of $3EE5 is sleep.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitRest(u8 y)
{
    if (!(rd8(fighter_states_1 + 1 + y) & 0x80)) {
        BattleHitMissNearTwo(y);
        return;
    }
    wr16(fighter_hp + y, rd16(fighter_hp_most + y));
    BattleHitFillMp(y);
}

/*
 * @routine C2:3CAF BattleHitFillMp
 * WHAT IT DOES: Gives the target all its MP back.
 * HOW: Copies the greatest MP at $3C30 to the MP at $3C08.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitFillMp(u8 y)
{
    wr16(fighter_mp + y, rd16(fighter_mp_most + y));
}

/*
 * @routine C2:3CB8 BattleHitGiveSelfUp
 * WHAT IT DOES: The attacker gives himself up and leaves the field, and the target has all its MP back.
 * HOW: The attacker is marked to be hidden and to die and has no HP and MP left.
 * WAITS: no.
 * Entry: y the target, c goes into the note of the attacker, the attacker from the stack. Exit: nothing.
 */
void BattleHitGiveSelfUp(u8 y, bool c, u8 attacker)
{
    BattleTakeOutOfFight(attacker, y, c);
    set16(battlers_going, rd16(battler_bit + attacker));
    wr16(fighter_hp + attacker, 0);
    wr16(fighter_mp + attacker, 0);
    BattleHitFillMp(y);
}

/*
 * @routine C2:3CCE BattleHitSeize
 * WHAT IT DOES: An enemy seizes a party member, who can do nothing until he is let go.
 * HOW: Misses if the attacker holds somebody already or the target is an enemy. $3358 has the one a
 * battler holds and $3359 the one who holds him; the top bit of $3DAC marks the holder. The member
 * is taken off $3403, loses the top bit of $3AA0, and has bit 6 of $3204 set.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitSeize(u8 y, u8 attacker)
{
    if (!(rd8(seized_one + attacker) & 0x80) || y >= FIRST_ENEMY) {
        BattleHitMissNearTwo(y);
        return;
    }
    wr8(seized_one + attacker, y);
    wr8(seized_by + y, attacker);
    set8(script_own_variable + attacker, 0x80);
    clear8(members_in_reach, rd8(battler_bit + y));
    clear8(fighter_marks + y, 0x80);
    BattlePutRightLater(0x40, y);
}

/*
 * @routine C2:3CFD BattleHitLetGo
 * WHAT IT DOES: The attacker lets go of the member he has seized.
 * HOW: Undoes the marks of BattleHitSeize.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitLetGo(u8 y, u8 attacker)
{
    clear8(script_own_variable + attacker, 0x80);
    wr8(seized_one + attacker, NONE);
    wr8(seized_by + y, NONE);
    set8(members_in_reach, rd8(battler_bit + y));
}

/*
 * @routine C2:3D17 BattleHitFillBoth
 * WHAT IT DOES: Gives the target all its MP back and marks it at $3204, as things that change HP do.
 * HOW: Bit 7 of $3204, then BattleHitFillMp.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitFillBoth(u8 y)
{
    BattlePutRightLater(0x80, y);
    BattleHitFillMp(y);
}

/*
 * @routine C2:3D1E BattleHitZombieWhenDead
 * WHAT IT DOES: From now on the target becomes a zombie when it would be wounded.
 * HOW: Sets bit 1 of $3E4D, which the settling of states looks at.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitZombieWhenDead(u8 y)
{
    set8(battler_lasting_marks + y, 0x02);
}

/*
 * @routine C2:3D27 BattleHitHideInTarget
 * WHAT IT DOES: The attacker, an enemy, goes into the target and vanishes from the field.
 * HOW: $33F8 has the attacker, $33F9 the target; the enemy's bit goes to those to be taken off at $2F4D.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitHideInTarget(u8 y, u8 attacker)
{
    wr8(monster_gone_inside, attacker);
    wr8(member_entered, y);
    set8(battlers_going + 1, rd8(battler_bit + 1 + attacker));
}

/*
 * @routine C2:3D37 BattleHitBindProtector
 * WHAT IT DOES: Binds the target to the attacker, whom it then protects.
 * HOW: $336C has the protector of a battler, $336D the one a battler protects.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitBindProtector(u8 y, u8 attacker)
{
    wr8(protected_by + attacker, y);
    wr8(protected_one + y, attacker);
}

/*
 * @routine C2:3D43 BattleHitDeathBlow
 * WHAT IT DOES: May kill the target outright, the undead every time; undead members have their HP filled.
 * HOW: BattleKillOutright with animation $7E and the carry clear, then BattleHitUndeadTurn.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitDeathBlow(u8 y)
{
    BattleKillOutright(0x7E, y, false);
    BattleHitUndeadTurn(y);
}

/*
 * @routine C2:3D49 BattleHitUndeadTurn
 * WHAT IT DOES: What death does to the undead: a member is healed, an enemy goes off and comes back.
 * HOW: Bit 7 of $3C95 is undead. A member's mark to be wounded is taken off and his HP filled. An enemy
 * is marked to be hidden, and command $24 is queued to bring it on again, with its bit as target.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitUndeadTurn(u8 y)
{
    enum { COMMAND_COME_BACK = 0x24, BY_NOBODY = 0x0A };

    if (!(rd8(battler_nature + y) & 0x80)) {
        return;
    }
    if (y < FIRST_ENEMY) {
        clear8(states_set_marked_1 + y, 0x80);
        wr16(fighter_hp + y, rd16(fighter_hp_most + y));
        return;
    }
    set8(states_set_marked_2 + 1 + y, 0x20);
    wr16(act_targets, W(rd8(battler_bit + 1 + y), 0));
    (void)BattleActNow(COMMAND_COME_BACK, BY_NOBODY);
}

/*
 * @routine C2:3D7C BattleHitSetFlagSix
 * WHAT IT DOES: Sets bit 6 of the target's flags at $3E4D.
 * HOW: Reads, sets, writes.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitSetFlagSix(u8 y)
{
    set8(battler_lasting_marks + y, 0x40);
}

/*
 * @routine C2:3D85 BattleHitStatesMayFail
 * WHAT IT DOES: The damage is certain but the attack's states are not: they take only with the attack's
 * chance.
 * HOW: A number of 0 to 255 at or above the chance at $11A8 takes the attack's states out of those to be set.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitStatesMayFail(u8 y)
{
    u8 roll = BattleRandomByte();
    u16 others;

    if (roll < rd8(attack_hit_rate)) {
        return;
    }
    others = (u16)~rd16(attack_states);
    wr16(states_set_marked_1 + y, others & rd16(states_set_marked_1 + y));
    others = (u16)~rd16(hand_attack);
    wr16(states_set_marked_2 + y, others & rd16(states_set_marked_2 + y));
}

/*
 * @routine C2:3DA8 BattleHitMarkTarget
 * WHAT IT DOES: The attacker takes the target as his mark for later attacks.
 * HOW: Keeps the target's place at $32F5.
 * WAITS: no.
 * Entry: y the target, the attacker from the stack. Exit: nothing.
 */
void BattleHitMarkTarget(u8 y, u8 attacker)
{
    wr8(marked_target + attacker, y);
}

/*
 * @routine C2:3DB0 BattleHitLeaveOneHp
 * WHAT IT DOES: Leaves the target with one HP.
 * HOW: Writes 1 to $3BF4.
 * WAITS: no.
 * Entry: y the target. Exit: nothing.
 */
void BattleHitLeaveOneHp(u8 y)
{
    wr16(fighter_hp + y, 1);
}

/*
 * @routine C2:3DB8 BattleHitRandomDamage
 * WHAT IT DOES: Makes the damage 256 times a number from 1 to 8.
 * HOW: The number is the high byte of $11B0, the low byte is zero.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHitRandomDamage(void)
{
    wr8(attack_strength + 1, (u8)((BattleRandomByte() & 0x07) + 1));
    wr8(attack_strength, 0);
}
