/* command_fight.c: the start of the commands that strike: Fight, Capture, Steal, SwdTech, Blitz, Jump, Possess, and
   Umaro's ways. A start sets out `attack` and hands it to BattleCarryOutAttack. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u8 last_stand_used;
u8 blow_command;
bool jump_goes_on;

enum { CHARACTER_UMARO = 13 };

/*
 * @routine C2:151E BattleCommandIdle
 * WHAT IT DOES: The start of the commands that do nothing.
 */
void BattleCommandIdle(u8 battler)
{
    (void)battler;
}

/*
 * @routine C2:1714 BattleFightAsMagic
 * WHAT IT DOES: Carries an attack out as a spell, in place of a Fight.
 */
static void BattleFightAsMagic(u8 battler, u8 number)
{
    act_shown_number = number;
    act_shown_kind = COMMAND_MAGIC;
    BattleCommandSpell(battler);
}

/*
 * @routine C2:17C7 BattleBothHandsPower
 * WHAT IT DOES: Sets out an attack with the power of both hands together, 255 at most.
 */
static void BattleBothHandsPower(u8 battler)
{
    int power = weapon_power[battler][0] + weapon_power[battler][1];

    BattleLoadBareCommand(0);
    attack.power = (u8)(power < 255 ? power : 255);
    attack.level = fighters[battler].level;
    attack.stat = fighters[battler].strength;
}

/*
 * @routine C2:1591 BattleCommandSteal
 * WHAT IT DOES: Starts Steal.
 */
void BattleCommandSteal(u8 battler)
{
    BattleLoadBareCommand(0);
    attack.effect = EFFECT_STEAL;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:159D BattleCommandBlitz
 * WHAT IT DOES: Starts Blitz. When the buttons were wrong it is the first Blitz that hits nobody, and a message says
 * so.
 */
void BattleCommandBlitz(u8 battler)
{
    enum { FIRST_BLITZ = 0x5D, WRONG_BUTTONS = 0x80, MESSAGE_WRONG_BUTTONS = 0x43 };
    u16 blitz = act_shown_number;

    if (blitz & WRONG_BUTTONS) {
        act_switches.hits_nobody = true;
        act_message = MESSAGE_WRONG_BUTTONS;
        blitz = FIRST_BLITZ;
    } else {
        announce_kind = ANNOUNCE_BLITZ;
    }
    act_shown_number = blitz - FIRST_BLITZ;
    BattleLoadWithCommand(blitz);
    BattleTakeAttackerStrength(battler);
    BattleCarryOutAttack(battler);
}

/* Whether a member's Fight can become his desperate attack. */
static bool may_make_last_stand(u8 battler)
{
    enum { STEPS_BEFORE = 768 };
    const Fighter *fighter = &fighters[battler];

    return battler < MEMBERS && clock_steps >= STEPS_BEFORE && (fighter->states & STATE_NEAR_DEATH)
        && !(fighter->states & (STATE_IMAGE | STATE_MUDDLE | STATE_ZOMBIE | STATE_VANISH))
        && monsters_of(act_targets) != 0;
}

/*
 * @routine C2:15C8 BattleCommandFight
 * WHAT IT DOES: Starts Fight, and once in a while turns it into a desperate last attack.
 * HOW: That takes a member near death, in his right mind and to be seen, a battle that has gone on for a while, and a
 * chance of one in sixteen; and each has it once in a battle. Every character up to Mog has his own, and Gogo the one
 * behind. A guest has none.
 */
void BattleCommandFight(u8 battler)
{
    enum { FIRST_DESPERATE_ATTACK = 0xF0 };
    u8 who;

    if (!may_make_last_stand(battler) || (BattleRandomByte() & 15) != 0 || (last_stand_used & 1 << battler)) {
        BattleCommandCapture(battler);
        return;
    }
    last_stand_used |= (u8)(1 << battler);
    who = battlers[battler].character;
    if (who == CHARACTER_GOGO) {
        who = CHARACTER_MOG + 1;
    } else if (who > CHARACTER_MOG) {
        BattleCommandCapture(battler);
        return;
    }
    actor_steps_out = false;
    BattleFightAsMagic(battler, FIRST_DESPERATE_ATTACK + who);
}

/*
 * @routine C2:161B BattleStrikeWithWeapons
 * WHAT IT DOES: Starts an attack with the weapons in the hands: a strike with each, or four with each for one who has
 * the relic for it.
 */
static void BattleStrikeWithWeapons(u8 battler)
{
    strikes_left = fighters[battler].fight_relics & RELIC_FOUR_STRIKES ? 7 : 1;
    BattleTargetsStanding();
    BattleKeepOrTakeTargets();
    act_switches.is_blow = true;
    blow_command = act_shown_kind;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:167E BattleUmaroCharge
 * WHAT IT DOES: Umaro charges with his whole body: both hands' power in one blow that ignores defence.
 */
static void BattleUmaroCharge(u8 battler)
{
    BattleBothHandsPower(battler);
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
    act_switches.is_blow = true;
    act_shown_kind = SHOWN_CHARGE;
    BattleCarryOutAttack(battler);
}

/* Whom he throws: one of the others who stand, by chance, but a sleeper or one out of his mind before anybody else;
   the one in the last place when there are more of those. NOBODY when there is nobody. */
static u8 friend_to_throw(u8 umaro)
{
    BattlerSet choice = members_of(battlers_able) ^ battler_bit(umaro);

    for (int member = MEMBERS - 1; member >= 0; member--) {
        BattlerSet bit = battler_bit((u8)member);

        if (!(choice & bit)) {
            continue;
        }
        if (fighters[member].states & STATE_HIDDEN) {
            choice ^= bit;
        } else if (fighters[member].states & (STATE_SLEEP | STATE_MUDDLE)) {
            choice = bit;
        }
    }
    return BattleSlotOfBit(BattlePickOneBit(choice));
}

/*
 * @routine C2:1692 BattleUmaroThrow
 * WHAT IT DOES: Umaro throws a friend at the monsters, who wakes up and gets his mind back by it. With nobody to throw
 * he charges.
 * HOW: The blow counts as the friend's. Its power is that of all their hands, 255 at most. Mog always hits hard.
 */
static void BattleUmaroThrow(u8 battler)
{
    u8 thrown;
    int power;

    BattleBothHandsPower(battler);
    thrown = friend_to_throw(battler);
    if (thrown == NOBODY) {
        BattleUmaroCharge(battler);
        return;
    }
    if (battlers[thrown].character == CHARACTER_MOG) {
        act_switches.hits_hard = true;
    }
    power = attack.power + weapon_power[thrown][0] + weapon_power[thrown][1];
    attack.power = (u8)(power < 255 ? power : 255);
    act_shown_kind = SHOWN_THROW_FRIEND;
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
    act_switches.is_blow = true;
    act_aim_rules |= AIM_RULE_NOT_SELF;
    fighters[thrown].states_to_clear |= fighters[thrown].states & (STATE_SLEEP | STATE_MUDDLE);
    BattleCarryOutAttack(thrown);
}

/*
 * @routine C2:170D BattleUmaroStorm
 * WHAT IT DOES: Umaro raises a storm.
 */
static void BattleUmaroStorm(u8 battler)
{
    enum { ATTACK_STORM = 0x54 };

    targets_as_aimed = false;
    BattleFightAsMagic(battler, ATTACK_STORM);
}

static bool wears_relic(u8 battler, u16 relic)
{
    return relics_worn[battler][0] == relic || relics_worn[battler][1] == relic;
}

/*
 * @routine C2:163B BattleUmaroChoose
 * WHAT IT DOES: Chooses how Umaro attacks this time. One relic lets him throw a friend, if another member stands, and
 * another lets him raise a storm; each has its own row of chances.
 */
static void BattleUmaroChoose(u8 battler)
{
    enum { RELIC_STORM = 0xC5, RELIC_THROW = 0xC6 };
    enum { WAY_THROW, WAY_STORM, WAY_CHARGE, WAY_WEAPONS };
    bool can_throw = wears_relic(battler, RELIC_THROW) && members_of(battlers_able) != battler_bit(battler);
    bool can_storm = wears_relic(battler, RELIC_STORM);
    u8 more = (u8)(can_throw << WAY_THROW | can_storm << WAY_STORM);

    switch (BattlePickByWeights(1 << WAY_CHARGE | 1 << WAY_WEAPONS | more, PICK_UMARO + more)) {
    case WAY_THROW:
        BattleUmaroThrow(battler);
        break;
    case WAY_STORM:
        BattleUmaroStorm(battler);
        break;
    case WAY_CHARGE:
        BattleUmaroCharge(battler);
        break;
    case WAY_WEAPONS:
        BattleStrikeWithWeapons(battler);
        break;
    }
}

/*
 * @routine C2:1610 BattleCommandCapture
 * WHAT IT DOES: Starts Capture, and any Fight that stays a plain one. Umaro has his own ways.
 */
void BattleCommandCapture(u8 battler)
{
    if (battler < MEMBERS && battlers[battler].character == CHARACTER_UMARO) {
        BattleUmaroChoose(battler);
    } else {
        BattleStrikeWithWeapons(battler);
    }
}

/*
 * @routine C2:17E5 BattleCommandPossess
 * WHAT IT DOES: Starts Possess.
 */
void BattleCommandPossess(u8 battler)
{
    BattleLoadWithCommand(0);
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    attack.effect = EFFECT_TAKE_ALONG;
    BattleCarryOutAttack(battler);
}

/* Items 0x1D to 0x24, and the two new ones. */
static bool is_spear(u16 item)
{
    enum { FIRST_SPEAR = 0x1D, LAST_SPEAR = 0x24 };

    return (item >= FIRST_SPEAR && item <= LAST_SPEAR) || item == ITEM_LONGINUS || item == ITEM_GUNGNIR;
}

/*
 * @routine C2:17F6 BattleCommandJump
 * @routine C2:1512 BattleJumpSpearCheck
 * WHAT IT DOES: Starts the landing of a Jump: a blow with one hand's weapon that cannot miss and is half as strong
 * again, or twice as strong with a spear in either hand. A relic adds more blows: one always, a second one time in
 * four, a third one time in sixteen.
 * HOW: The hand is the only one that has power, or either by chance.
 */
void BattleCommandJump(u8 battler)
{
    bool other_hand = false;

    BattleLoadWithCommand(0);
    if (weapon_power[battler][1] != 0) {
        other_hand = weapon_power[battler][0] == 0 || BattleTossCoin();
    }
    BattleLoadWeapon(battler, other_hand);
    attack.flags_3 = ATTACK_NEVER_MISSES;
    act_switches.back_row_weakens = false;
    strength_steps_of_act = is_spear(weapon_held[battler][0]) || is_spear(weapon_held[battler][1]) ? 2 : 1;
    if (fighters[battler].damage_relics & RELIC_JUMPS_AGAIN) {
        u8 chance = BattleRandomByte();

        jump_goes_on = true;
        strikes_left += chance < 0x10 ? 3 : chance < 0x40 ? 2 : 1;
    }
    fighters[battler].states &= ~STATE_HIDDEN;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:1847 BattleCommandSwordTech
 * WHAT IT DOES: Starts SwdTech. The second technique works in two steps: first he only takes a stance, which does
 * nothing, and the blow comes when he is attacked, without his stepping forward.
 */
void BattleCommandSwordTech(u8 battler)
{
    enum { FIRST_TECHNIQUE = 0x55, RETORT = 1 };
    u16 technique = act_shown_number - FIRST_TECHNIQUE;

    act_shown_number = technique;
    BattleLoadWithCommand(FIRST_TECHNIQUE + technique);
    BattleTakeAttackerStrength(battler);
    if (technique == RETORT) {
        battler_act_marks[battler] ^= ACT_MARK_RETORT;
        if (battler_act_marks[battler] & ACT_MARK_RETORT) {
            act_shown_number = SHOWN_SECOND;
            attack.power = 0;
            attack.flags_3 |= ATTACK_NEVER_MISSES;
            attack.flags_1 &= (u8)~ATTACK_PHYSICAL;
            BattleCarryOutAttack(battler);
            return;
        }
        actor_steps_out = false;
    }
    announce_kind = ANNOUNCE_SWORDTECH;
    BattleCarryOutAttack(battler);
}
