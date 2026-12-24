/* attack_effects.c: what an attack's special effect does before it strikes: once, whoever it is aimed at. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"

BattlerSet targets_drawn[4];

/* The attack reaches nobody. */
static void no_targets(void)
{
    act_record.at.hit = 0;
}

/* Its damage is this, whatever chance and the target's defence would make of it. */
static void fixed_damage(u16 damage)
{
    damage_varies = false;
    attack.strength = damage;
}

/* What it has been aimed at is drawn, or found, anew. */
static void aim_at(u8 attacker, BattlerSet targets)
{
    act_targets = targets;
    BattleActRecordFill(attacker);
}

/*
 * @routine C2:3E8B BattleAttackMaySteal
 * WHAT IT DOES: Half the time the blow of this weapon also steals, and a plain Fight becomes Capture.
 */
static void BattleAttackMaySteal(void)
{
    if (BattleTossCoin()) {
        return;
    }
    attack.effect = EFFECT_STEAL;
    if (act_shown_kind == COMMAND_FIGHT) {
        act_shown_kind = COMMAND_CAPTURE;
    }
}

/*
 * @routine C2:3EA0 BattleAttackBySteps
 * WHAT IT DOES: Makes the damage the number of steps the party has walked, divided by the attack's power; 65535 at
 * most.
 */
static void BattleAttackBySteps(void)
{
    u32 damage = attack.power != 0 ? game.steps / attack.power : 0xFFFF;

    fixed_damage(damage > 0xFFFF ? 0xFFFF : (u16)damage);
}

/*
 * @routine C2:3F24 BattleSpendMpForBlow
 * WHAT IT DOES: Spends magic points, the price and 0 to 7 more, to make the blow a hard one. Nothing happens if it is
 * no blow, has no target, or the attacker has too few.
 */
static void BattleSpendMpForBlow(u8 attacker, u8 least)
{
    u8 price;

    if (!act_switches.is_blow || target_count == 0) {
        return;
    }
    price = least + (BattleRandomByte() & 7);
    if (fighters[attacker].mp < price) {
        return;
    }
    fighters[attacker].mp -= price;
    act_switches.hits_hard = true;
}

/*
 * @routine C2:3F22 BattleAttackMpBlow
 * WHAT IT DOES: Spends 12 to 19 magic points to make the blow a hard one.
 */
static void BattleAttackMpBlow(u8 attacker)
{
    BattleSpendMpForBlow(attacker, 12);
}

/*
 * @routine C2:3F50 BattleAttackDearMpBlow
 * WHAT IT DOES: Spends 28 to 35 magic points to make the blow a hard one.
 */
static void BattleAttackDearMpBlow(u8 attacker)
{
    BattleSpendMpForBlow(attacker, 28);
}

/* A weapon breaks: that hand strikes no more, and a member's menu shows it empty. */
static void break_weapon(u8 battler)
{
    enum { BREAKABLE = 0x17, MESSAGE_BROKEN = 0x44 };
    int hand = strikes_left % 2 == 0 ? 1 : 0;
    BattleItem *held;

    weapon_power[battler][hand] = 0;
    if (battler >= MEMBERS) {
        return;
    }
    held = &hand_items[hand][battler];
    hands_changed[battler] = true;
    if (held->item == BREAKABLE) {
        held->item = NOTHING;
        held->flags = 0xFF;
        held->count = 0;
        act_message = MESSAGE_BROKEN;
    }
}

/*
 * @routine C2:3ECA BattleAttackMpBlowMayBreak
 * WHAT IT DOES: A weapon that spends magic points for a harder blow and may break doing it.
 * HOW: A number from 0 to the last digit of the attacker's hit points is drawn, and 0 breaks it, but never out of his
 * turn or while his menu is asked for. Which hand it is goes by the strikes that are left. The blow comes either way.
 */
static void BattleAttackMpBlowMayBreak(u8 attacker)
{
    if (!battle_marks.out_of_turn && !(fighter_marks[attacker] & MARK_MENU_ASKED)
        && BattleRandomBelow(fighters[attacker].hp % 10 + 1) == 0) {
        break_weapon(attacker);
    }
    BattleAttackMpBlow(attacker);
}

/*
 * @routine C2:3F54 BattleAttackOwnHp
 * WHAT IT DOES: Makes the damage the attacker's hit points, whatever the target's defence.
 */
static void BattleAttackOwnHp(u8 attacker)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    fixed_damage(fighters[attacker].hp);
}

/*
 * @routine C2:3F65 BattleAttackOwnHpAsLimit
 * WHAT IT DOES: Gives the golem as many hit points as the attacker has. While any are left it takes plain blows for the
 * party.
 */
static void BattleAttackOwnHpAsLimit(u8 attacker)
{
    golem_hit_points = fighters[attacker].hp;
}

/*
 * @routine C2:3F73 BattleAttackDrain
 * WHAT IT DOES: What the blow takes from the target goes to the attacker; the undead turn it round.
 */
static void BattleAttackDrain(void)
{
    attack.flags_1 |= ATTACK_TURNED_BY_UNDEAD;
    attack.flags_3 |= ATTACK_DRAINS;
}

/*
 * @routine C2:3F6E BattleAttackDrainMp
 * WHAT IT DOES: The blow draws magic points from the target to the attacker.
 */
static void BattleAttackDrainMp(void)
{
    attack.flags_2 |= ATTACK_ON_MP;
    BattleAttackDrain();
}

/*
 * @routine C2:3F7E BattleAttackHeals
 * WHAT IT DOES: The blow heals instead of hurting, whatever the target's defence.
 */
static void BattleAttackHeals(void)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
    attack.flags_3 |= ATTACK_HEALS;
}

/*
 * @routine C2:3F89 BattleAttackAddLostHp
 * WHAT IT DOES: Adds the hit points the attacker has lost to the damage, whatever the target's defence.
 */
static void BattleAttackAddLostHp(u8 attacker)
{
    u32 damage = attack.strength + (u32)(fighters[attacker].hp_most - fighters[attacker].hp);

    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
    attack.strength = damage > 0xFFFF ? 0xFFFF : (u16)damage;
}

/*
 * @routine C2:3FB0 BattleQueueFollowingAttack
 * WHAT IT DOES: Makes another attack follow this one, as one strike more.
 */
static void BattleQueueFollowingAttack(u16 number)
{
    attack_waiting = number;
    strikes_left++;
}

/*
 * @routine C2:3F9F BattleAttackMayRaiseWind
 * WHAT IT DOES: Half the time the weapon raises a storm in place of its blow.
 */
static void BattleAttackMayRaiseWind(void)
{
    enum { ATTACK_WIND = 0x65 };

    if (BattleRandomByte() < 0x80) {
        attack.power = 0;
        BattleQueueFollowingAttack(ATTACK_WIND);
    }
}

/*
 * @routine C2:3FAD BattleAttackCallAnyEsper
 * WHAT IT DOES: Calls an esper chosen by chance, as the next attack.
 */
static void BattleAttackCallAnyEsper(void)
{
    BattleQueueFollowingAttack(BattleActOfEsper(BattleRandomEsper()));
}

/*
 * @routine C2:3FFC BattleAttackSacrifice
 * WHAT IT DOES: The attacker gives his life in the attack: its strength is his hit points, and he is himself among the
 * targets.
 * HOW: It is shown twice, once on himself and once on the targets.
 */
static void BattleAttackSacrifice(u8 attacker)
{
    BattlerSet targets = act_record.at.hit;

    strength_steps = 0;
    actor_steps_out = true;
    aim_at(attacker, battler_bit(attacker));
    BattleActRecordAdd();
    aim_at(attacker, targets);
    act_record.at.hit = targets | battler_bit(attacker);
    fixed_damage(fighters[attacker].hp);
    BattleShowAttack();
}

/*
 * @routine C2:4039 BattleAttackStrokes
 * WHAT IT DOES: Sets how many strokes an attack has that strikes several times. BattleBounceAttack does the rest, as if
 * the attacker had thrown it back.
 */
static void BattleAttackStrokes(u8 attacker, u8 strokes)
{
    strokes_left = (s8)(strokes - 1);
    act_record.at.bounced = battler_bit(attacker);
}

/*
 * @routine C2:402C BattleAttackOneToFourStrokes
 * WHAT IT DOES: The attack strikes one to four times, each time at a target drawn anew.
 */
static void BattleAttackOneToFourStrokes(u8 attacker)
{
    enum { SHOWN_AS = 0x7D };

    act_shown_number = SHOWN_AS;
    BattleAttackStrokes(attacker, (BattleRandomByte() & 3) + 1);
}

/*
 * @routine C2:4037 BattleAttackEightStrokes
 * WHAT IT DOES: The attack strikes eight times, each time at a target drawn anew.
 */
static void BattleAttackEightStrokes(u8 attacker)
{
    BattleAttackStrokes(attacker, 8);
}

/*
 * @routine C2:4044 BattleAttackPierce
 * WHAT IT DOES: The target's defence does not count, but nothing that goes for a blow holds for it: it is never a hard
 * one.
 */
static void BattleAttackPierce(void)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
    act_switches.is_blow = false;
}

/*
 * @routine C2:404E BattleAttackEscape
 * WHAT IT DOES: Takes the party out of the battle, or, where that is barred, says so.
 */
static void BattleAttackEscape(void)
{
    enum { MESSAGE_CANNOT_ESCAPE = 0x0A };

    if (!battle_marks.no_escape) {
        battle_end_way = END_FLED;
        return;
    }
    act_message = MESSAGE_CANNOT_ESCAPE;
    no_targets();
}

/*
 * @routine C2:4061 BattleAttackPickFallenMember
 * WHAT IT DOES: Aims the attack at the first member who is a zombie, stone or fallen. If there is none it keeps its
 * target while two members or more stand, else it has none.
 */
static void BattleAttackPickFallenMember(u8 attacker)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if ((fighter_marks[member] & MARK_HERE) && !(battlers_off_ground & battler_bit(member))
            && !BattleStatusNoneOf(member, STATE_ZOMBIE | STATE_PETRIFY | STATE_WOUND)) {
            aim_at(attacker, battler_bit(member));
            return;
        }
    }
    if (members_able_count < 2) {
        no_targets();
    }
}

/*
 * @routine C2:4095 BattleAttackMayFizzle
 * WHAT IT DOES: The attack reaches nobody in 106 of 256 cases.
 */
static void BattleAttackMayFizzle(void)
{
    if (BattleRandomByte() >= 150) {
        no_targets();
    }
}

/*
 * @routine C2:40BB BattleAttackShowAsCommand22
 * WHAT IT DOES: Used by a member, the attack is shown as slow damage is, without a step forward.
 */
static void BattleAttackShowAsCommand22(u8 attacker)
{
    if (attacker < MEMBERS) {
        act_shown_kind = COMMAND_SLOW_DAMAGE;
        act_record.at.actor_stays = true;
    }
}

/*
 * @routine C2:40C8 BattleAttackWhereEscapeBarred
 * WHAT IT DOES: In battles that cannot be left the attack does nothing but say so.
 */
static void BattleAttackWhereEscapeBarred(void)
{
    enum { MESSAGE_NO_USE = 0x09 };

    if (battle_marks.no_escape) {
        no_targets();
        attack.effect = EFFECT_NONE;
        act_message = MESSAGE_NO_USE;
    }
}

/*
 * @routine C2:40DA BattleAttackSwitchOffElement
 * WHAT IT DOES: Switches one element off for the rest of the battle, by chance, and says which. With all of them off it
 * reaches nobody.
 */
static void BattleAttackSwitchOffElement(void)
{
    enum { MESSAGES_FOR_ELEMENTS = 0x37 };
    u8 element = (u8)BattlePickOneBit((u8)~elements_switched_off);

    if (element == 0) {
        no_targets();
        return;
    }
    elements_switched_off |= element;
    act_message = MESSAGES_FOR_ELEMENTS + BattleHighestBit(element);
}

/*
 * @routine C2:40F1 BattleAttackFourBlows
 * WHAT IT DOES: The attacker strikes four times, each time at somebody by chance.
 */
static void BattleAttackFourBlows(void)
{
    strikes_left = 3;
    act_aim_rules |= AIM_RULE_AFRESH;
    attack.effect = EFFECT_NONE;
}

/*
 * @routine C2:40FE BattleAttackThousand
 * WHAT IT DOES: Makes the damage 1000 for every target, whatever its defence. With Cactuar's many needles it is 9999,
 * with the poor sword that Gilgamesh may draw 1.
 */
static void BattleAttackThousand(void)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    fixed_damage(act_shown_number == ATTACK_MORE_NEEDLES ? 9999 : act_shown_number == ATTACK_EXCALIPOOR ? 1 : 1000);
}

/*
 * @routine C2:410F BattleAttackLevelOfOne
 * WHAT IT DOES: Makes the damage the level of one of the targets, by chance, times the attack's power, divided by the
 * number of targets.
 */
static void BattleAttackLevelOfOne(void)
{
    BattlerSet aimed = act_record.at.aimed;
    u8 chosen = BattleSlotOfBit(BattlePickOneBit(aimed));

    if (chosen != NOBODY) {
        fixed_damage(BattleDivide(fighters[chosen].level * attack.power, BattleCountBits(aimed), NULL));
    }
}

/*
 * @routine C2:4136 BattleAttackOnHp
 * WHAT IT DOES: The attack works on hit points and not on magic points.
 */
static void BattleAttackOnHp(void)
{
    attack.flags_2 &= (u8)~ATTACK_ON_MP;
}

/*
 * @routine C2:413C BattleAttackDrawFour
 * WHAT IT DOES: Draws one of the targets four times; the same one can come up again. BattleHitStatePerDraw gives a
 * state for each.
 */
static void BattleAttackDrawFour(void)
{
    for (size_t draw = 0; draw < COUNT(targets_drawn); draw++) {
        targets_drawn[draw] = BattlePickOneBit(act_record.at.hit);
    }
}

/*
 * @routine C2:414D BattleAttackDropTargets
 * WHAT IT DOES: Leaves out each target half the time.
 */
static void BattleAttackDropTargets(void)
{
    u8 members = BattleRandomByte() & ALL_MEMBERS;
    u8 monsters = BattleRandomByte() & monsters_of(ALL_MONSTERS);

    act_record.at.hit &= (BattlerSet)~battlers_from(members, monsters);
}

/*
 * @routine C2:4158 BattleAttackDice
 * WHAT IT DOES: Throws two dice, or three, and makes the damage out of the numbers: their product times twice the
 * attacker's level.
 * HOW: Two dice come from the halves of one random byte. A weapon with a hit rate of 3 or more throws a third, which
 * goes by the clock of the game's time. If all three are alike the damage counts as often as they show, up to 65535.
 * The dice go to the display, which counts them from 0; for the third 15 means there is none.
 */
static void BattleAttackDice(void)
{
    enum { SIDES = 6, NO_THIRD = 0x0F, SHOWN_DICE = 0x26 };
    u8 roll = BattleRandomByte();
    u8 first = (roll & 0x0F) % SIDES;
    u8 second = (roll >> 4) % SIDES;
    u8 third = NO_THIRD;
    u32 damage = (u32)(first + 1) * (second + 1);

    if (attack.hit_rate >= 3) {
        third = game.frames % SIDES;
        damage *= third + 1;
    }
    damage *= (u8)(attack.level * 2);
    if (first == second && second == third) {
        damage *= third + 1;
    }
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    fixed_damage(damage > 0xFFFF ? 0xFFFF : (u16)damage);

    act_shown_number = third;
    act_shown_detail = second << 4 | first;
    if (act_shown_kind == COMMAND_FIGHT) {
        act_shown_kind = SHOWN_DICE;
    }
}

/*
 * @routine C2:41E6 BattleAttackLostHp
 * WHAT IT DOES: Makes the damage the hit points the attacker has lost.
 */
static void BattleAttackLostHp(u8 attacker)
{
    fixed_damage(fighters[attacker].hp_most - fighters[attacker].hp);
}

/*
 * @routine C2:41F6 BattleAttackPassHelpless
 * WHAT IT DOES: Leaves out targets who could not take part: stone, asleep, frozen, stopped or hidden ones. The
 * attacker's turn ends with this act.
 */
static void BattleAttackPassHelpless(void)
{
    const States helpless = STATE_PETRIFY | STATE_SLEEP | STATE_STOP | STATE_FREEZE | STATE_HIDDEN;

    turn_ends_early = true;
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        if (!BattleStatusNoneOf(battler, helpless)) {
            act_record.at.aimed &= (BattlerSet)~battler_bit(battler);
            act_record.at.hit &= (BattlerSet)~battler_bit(battler);
        }
    }
}

/*
 * @routine C2:421B BattleAttackHpThenMp
 * WHAT IT DOES: An attack in two parts, one on hit points and one on magic points.
 * HOW: Each strike turns the one into the other. The one on hit points asks for a further strike and has a quarter of
 * the power; the one on magic points shows nothing of its own.
 */
static void BattleAttackHpThenMp(void)
{
    attack.flags_2 ^= ATTACK_ON_MP;
    if (attack.flags_2 & ATTACK_ON_MP) {
        act_shown_kind = SHOWN_NOTHING;
        return;
    }
    strikes_left++;
    attack.power /= 4;
}

/*
 * @routine C2:4234 BattleAttackGiveSelfForOthers
 * WHAT IT DOES: The attacker gives himself up for the others: he leaves the field without hit points or magic points
 * and is not among the targets.
 */
static void BattleAttackGiveSelfForOthers(u8 attacker)
{
    act_record.at.aimed &= (BattlerSet)~battler_bit(attacker);
    act_record.at.hit &= (BattlerSet)~battler_bit(attacker);
    battlers_going |= battler_bit(attacker);
    BattleTakeOutOfFight(attacker, attacker, false);
    fighters[attacker].hp = 0;
    fighters[attacker].mp = 0;
}

/*
 * @routine C2:424B BattleAttackAimAtSeized
 * WHAT IT DOES: Aims the attack at the member the attacker has seized, and it cannot miss. If he holds nobody it
 * reaches nobody.
 */
static void BattleAttackAimAtSeized(u8 attacker)
{
    u8 seized = fighters[attacker].ties.seized;

    attack.flags_3 |= ATTACK_NEVER_MISSES;
    if (seized == NOBODY) {
        no_targets();
    } else {
        aim_at(attacker, battler_bit(seized));
    }
}

/*
 * @routine C2:4263 BattleAttackShareOwnHp
 * WHAT IT DOES: Gives the others the attacker's hit points, shared among them. He is not a target himself.
 */
static void BattleAttackShareOwnHp(u8 attacker)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    act_record.at.hit &= (BattlerSet)~battler_bit(attacker);
    fixed_damage(BattleDivide(fighters[attacker].hp, BattleCountBits(act_record.at.hit), NULL));
}

/*
 * @routine C2:4285 BattleAttackHalfDamage
 * WHAT IT DOES: Halves the damage.
 */
static void BattleAttackHalfDamage(void)
{
    attack.strength /= 2;
}

/*
 * @routine C2:4280 BattleAttackQuarterDamage
 * WHAT IT DOES: Quarters the damage.
 */
static void BattleAttackQuarterDamage(void)
{
    attack.strength /= 4;
}

/*
 * @routine C2:428B BattleAttackOneNotProtected
 * WHAT IT DOES: Aims the attack at one of its targets by chance, if possible not at an enemy who is protected.
 */
static void BattleAttackOneNotProtected(u8 attacker)
{
    BattlerSet open = act_record.at.aimed;

    actor_steps_out = true;
    for (u8 enemy = MEMBERS; enemy < BATTLERS; enemy++) {
        if (fighters[enemy].traits & TRAIT_PROTECTED) {
            open &= (BattlerSet)~battler_bit(enemy);
        }
    }
    if (open == 0) {
        open = act_record.at.aimed;
    }
    aim_at(attacker, BattlePickOneBit(open));
}

/*
 * @routine C2:42B7 BattleAttackOnlyReflecting
 * WHAT IT DOES: Leaves out every target without Reflect.
 */
static void BattleAttackOnlyReflecting(void)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        if (BattleStatusNoneOf(battler, STATE_REFLECT)) {
            act_record.at.hit &= (BattlerSet)~battler_bit(battler);
        }
    }
}

/*
 * @routine C2:42CA BattleAttackQuick
 * WHAT IT DOES: Gives the attacker two turns of his own while everybody else stands still. If somebody has that already
 * it misses him.
 */
static void BattleAttackQuick(u8 attacker)
{
    if (quick_turns < 0) {
        quick_battler = attacker;
        quick_turns = 2;
    } else {
        targets_missed |= battler_bit(attacker);
    }
}

/*
 * @routine C2:3E7D BattleAttackEffect
 * WHAT IT DOES: Carries out what of the attack's special effect comes before the blow. Many have nothing here.
 */
void BattleAttackEffect(u8 attacker)
{
    switch (attack.effect) {
    case EFFECT_MAY_STEAL: BattleAttackMaySteal(); break;
    case EFFECT_BY_HEALTH: BattleAttackPierce(); break;
    case EFFECT_DRAIN: BattleAttackDrain(); break;
    case EFFECT_DRAIN_MP: BattleAttackDrainMp(); break;
    case EFFECT_MP_BLOW: BattleAttackMpBlow(attacker); break;
    case EFFECT_DICE: BattleAttackDice(); break;
    case EFFECT_ADD_LOST_HP: BattleAttackAddLostHp(attacker); break;
    case EFFECT_MAY_RAISE_WIND: BattleAttackMayRaiseWind(); break;
    case EFFECT_HEALS: BattleAttackHeals(); break;
    case EFFECT_MP_BLOW_MAY_BREAK: BattleAttackMpBlowMayBreak(attacker); break;
    case EFFECT_DEAR_MP_BLOW: BattleAttackDearMpBlow(attacker); break;
    case EFFECT_GOLEM: BattleAttackOwnHpAsLimit(attacker); break;
    case EFFECT_PASS_HELPLESS: BattleAttackPassHelpless(); break;
    case EFFECT_SHARE_OWN_HP: BattleAttackShareOwnHp(attacker); break;
    case EFFECT_GIVE_SELF_FOR_OTHERS: BattleAttackGiveSelfForOthers(attacker); break;
    case EFFECT_ESCAPE:
    case EFFECT_ESCAPE_BY_ITEM: BattleAttackEscape(); break;
    case EFFECT_SACRIFICE: BattleAttackSacrifice(attacker); break;
    case EFFECT_THOUSAND: BattleAttackThousand(); break;
    case EFFECT_OWN_HP: BattleAttackOwnHp(attacker); break;
    case EFFECT_ONLY_REFLECTING: BattleAttackOnlyReflecting(); break;
    case EFFECT_LAST_DIGIT_OF_MONEY: BattleEffectLastDigitOfMoney(attacker); break;
    case EFFECT_BY_STEPS: BattleAttackBySteps(); break;
    case EFFECT_SEND_AWAY: BattleAttackShowAsCommand22(attacker); break;
    case EFFECT_STATE_PER_DRAW: BattleAttackDrawFour(); break;
    case EFFECT_DROP_TARGETS: BattleAttackDropTargets(); break;
    case EFFECT_LEVEL_OF_ONE: BattleAttackLevelOfOne(); break;
    case EFFECT_EIGHT_STROKES: BattleAttackEightStrokes(attacker); break;
    case EFFECT_ONE_NOT_PROTECTED: BattleAttackOneNotProtected(attacker); break;
    case EFFECT_SWITCH_OFF_ELEMENT: BattleAttackSwitchOffElement(); break;
    case EFFECT_FOUR_BLOWS: BattleAttackFourBlows(); break;
    case EFFECT_PICK_FALLEN_MEMBER: BattleAttackPickFallenMember(attacker); break;
    case EFFECT_HP_THEN_MP: BattleAttackHpThenMp(); break;
    case EFFECT_LOST_HP: BattleAttackLostHp(attacker); break;
    case EFFECT_HALF_DAMAGE: BattleAttackHalfDamage(); break;
    case EFFECT_QUARTER_DAMAGE: BattleAttackQuarterDamage(); break;
    case EFFECT_QUICK: BattleAttackQuick(attacker); break;
    case EFFECT_AIM_AT_SEIZED: BattleAttackAimAtSeized(attacker); break;
    case EFFECT_CALL_ANY_ESPER: BattleAttackCallAnyEsper(); break;
    case EFFECT_ONE_TO_FOUR_STROKES: BattleAttackOneToFourStrokes(attacker); break;
    case EFFECT_SMOKE: BattleAttackWhereEscapeBarred(); break;
    case EFFECT_FILL_BOTH: BattleAttackOnHp(); break;
    case EFFECT_TAKE_ALONG: BattleAttackMayFizzle(); break;
    case EFFECT_THROW_MONEY: BattleEffectThrowMoney(attacker); break;
    default: break;
    }
}
