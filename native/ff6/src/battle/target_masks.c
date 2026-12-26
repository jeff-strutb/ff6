/* target_masks.c: whom an act really hits: the sides, who can be aimed at, and the pick of one out of many. */
#include "battle/battle_rules.h"
#include "battle/kefkas_side.h"

BattlerSet targets_spare;
u8 members_in_reach;
u8 enemies_on_left, enemies_on_right;

/*
 * @routine C2:5864 BattleStatusNoneOf
 * WHAT IT DOES: Tells whether a battler has none of the states the caller names.
 */
bool BattleStatusNoneOf(u8 battler, States states)
{
    return !(fighters[battler].states & states);
}

/*
 * @routine C2:5917 BattleTargetsInReach
 * WHAT IT DOES: Leaves only the targets that can be aimed at.
 */
void BattleTargetsInReach(void)
{
    act_targets &= battlers_from(members_in_reach, monsters_in_reach) & battlers_here & battlers_in_play;
    if (BattleKefkaUnseen()) {
        act_targets &= ALL_MONSTERS | (ALL_MEMBERS & ~party_as_enemies);
    }
    if (leave_out_off_ground) {
        act_targets &= (BattlerSet)~battlers_off_ground;
    }
}

/*
 * @routine C2:58FA BattleTargetsAllowed
 * WHAT IT DOES: Takes out the targets this act may not have. Once, when that was asked for, everything goes through.
 */
static void BattleTargetsAllowed(u8 attacker)
{
    if (aim_at_anyone_once) {
        aim_at_anyone_once = false;
        return;
    }
    BattleTargetsInReach();
    if (act_aim_rules & AIM_RULE_NOT_PARTY) {
        act_targets &= ALL_MONSTERS;
    }
    if (act_aim_rules & AIM_RULE_NOT_SELF) {
        act_targets &= (BattlerSet)~battler_bit(attacker);
    }
}

/*
 * @routine C2:5A4D BattleTargetsStanding
 * WHAT IT DOES: Takes the fallen, the hidden and the absent out of the targets.
 * HOW: A monster is out if it is dead, stone or a zombie, a party member only if dead.
 */
void BattleTargetsStanding(void)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        States down = battler < MEMBERS ? STATE_WOUND : STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE;

        if (!(fighter_marks[battler] & MARK_HERE) || !BattleStatusNoneOf(battler, down | STATE_HIDDEN)) {
            act_targets &= (BattlerSet)~battler_bit(battler);
        }
    }
}

/*
 * @routine C2:5937 BattleTargetsBySide
 * WHAT IT DOES: Aims at a whole side, or at both, as the attacker's state has it.
 * HOW: It begins with his own side. Being charmed, being a member who fights for the monsters, an act meant for the
 * other side and muddle each turn it over. A spell that was thrown back goes to the other side whatever else holds for
 * the one who throws it. An act for everybody and a zombie's are for both sides. Members who fight for the monsters
 * count as monsters.
 */
static void BattleTargetsBySide(u8 attacker)
{
    bool at_monsters = attacker >= MEMBERS;
    bool at_both = false;

    if (act_aim_rules & AIM_RULE_BOUNCED) {
        at_monsters = !at_monsters;
    } else {
        const Fighter *fighter = &fighters[attacker];

        at_both = (act_aim & (AIM_ALL | AIM_SIDE)) == AIM_ALL || (fighter->states & STATE_ZOMBIE);
        at_monsters ^= fighter->ties.charmed_by != NOBODY;
        at_monsters ^= (party_as_enemies & battler_bit(attacker)) != 0;
        at_monsters ^= (act_aim & AIM_OTHER_SIDE) != 0;
        at_monsters ^= (fighter->states & STATE_MUDDLE) != 0;
    }

    act_targets = 0;
    if (at_both || at_monsters) {
        act_targets |= ALL_MONSTERS | party_as_enemies;
    }
    if (at_both || !at_monsters) {
        act_targets |= ALL_MEMBERS & ~party_as_enemies;
    }
}

/* Of a side that stands in two halves, takes one out of the targets. An attacker who stands in one of the halves keeps
   to that; one from outside, whose targets are in both, picks a half by chance. */
static void keep_one_half(BattlerSet half, BattlerSet other_half, bool stands_there, u8 attacker)
{
    BattlerSet out;

    if (stands_there) {
        out = half & battler_bit(attacker) ? other_half : half;
    } else {
        if (!(act_targets & half) || !(act_targets & other_half)) {
            return;
        }
        out = BattleTossCoin() ? half : other_half;
    }
    act_targets &= (BattlerSet)~out;
}

/*
 * @routine C2:59AC BattleTargetsByFormation
 * WHAT IT DOES: Cuts the targets down to those that can be reached together.
 * HOW: A spell thrown back that came from the other side goes half of the time to the one who cast it, the actor of the
 * last act to be shown, if he is among the targets and who throws it is not muddled. Any other act that does not go for
 * both sides hits only one half of the monsters when the party stands between them, and only one of the party's pairs
 * when the monsters do. If both sides are still hit, one is dropped by chance.
 */
static void BattleTargetsByFormation(u8 attacker)
{
    enum { FRONT_PAIR = 0x003, BACK_PAIR = 0x00C };

    if (act_aim_rules & AIM_RULE_BOUNCED) {
        if ((act_aim_rules & AIM_RULE_CROSSES) && BattleStatusNoneOf(attacker, STATE_MUDDLE) && !BattleTossCoin()) {
            const ActRecord *last = &act_records[(act_record_count + ACT_RECORDS - 1) % ACT_RECORDS];

            if (act_targets & battler_bit(last->at.actor)) {
                act_targets = battler_bit(last->at.actor);
            }
        }
        return;
    }
    if (!(act_aim & AIM_ALL)) {
        if (sides_stand == STAND_PARTY_BETWEEN) {
            keep_one_half(battlers_from(0, enemies_on_left), battlers_from(0, enemies_on_right), attacker >= MEMBERS,
                          attacker);
        }
        if (sides_stand == STAND_MONSTERS_BETWEEN) {
            keep_one_half(FRONT_PAIR, BACK_PAIR, attacker < MEMBERS, attacker);
        }
    }
    if ((act_aim & (AIM_ALL | AIM_SIDE)) != AIM_ALL && members_of(act_targets) != 0 && monsters_of(act_targets) != 0) {
        act_targets &= BattleTossCoin() ? ALL_MEMBERS : ALL_MONSTERS;
    }
}

/*
 * @routine C2:587E BattleTargetsSettle
 * WHAT IT DOES: Turns the targets asked for into the ones an act will hit.
 * HOW: An act on oneself hits its user. Otherwise those who cannot be aimed at or are down are taken out; if nobody is
 * left, or the rules ask for it, a side is aimed at afresh by the user's state, and the formation may cut it down. The
 * rules may name others to fall back on when that leaves nobody. Unless the act takes several, one target is drawn; for
 * one that takes one or a side it is drawn half of the time.
 */
void BattleTargetsSettle(u8 attacker)
{
    bool afresh = (act_aim_rules & AIM_RULE_AFRESH) != 0;

    if (act_aim == AIM_SELF) {
        act_targets = battler_bit(attacker);
        return;
    }
    BattleTargetsAllowed(attacker);
    if (!afresh) {
        if (!(act_aim_rules & AIM_RULE_FALLEN)) {
            BattleTargetsStanding();
        }
        if (act_targets != 0) {
            if (!(act_aim & (AIM_ALL | AIM_SIDE | AIM_ONE_OR_SIDE))) {
                act_targets = BattlePickOneBit(act_targets);
            }
            return;
        }
        afresh = !(act_aim_rules & AIM_RULE_NO_OTHERS);
    }
    if (afresh) {
        BattleTargetsBySide(attacker);
        BattleTargetsAllowed(attacker);
        if (!(act_aim_rules & AIM_RULE_FALLEN)) {
            BattleTargetsStanding();
        }
    }
    BattleTargetsByFormation(attacker);

    if ((act_aim_rules & AIM_RULE_SPARE) && act_targets == 0) {
        act_targets = targets_spare;
    }
    if (act_aim & (AIM_ALL | AIM_SIDE)) {
        return;
    }
    if ((act_aim & AIM_ONE_OR_SIDE) && BattleTossCoin()) {
        return;
    }
    act_targets = BattlePickOneBit(act_targets);
}
