/* system_commands.c: what the battle does of itself or for a monster's script: messages and scenes, monsters who come
   and go, poison and its like, states that run out. */
#include "battle/battle_commands.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

bool monsters_keep_points;

/*
 * @routine C2:4F57 BattleCommandScene
 * WHAT IT DOES: Plays a scene in the middle of the battle.
 */
void BattleCommandScene(u8 battler)
{
    (void)battler;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_SCENE, .what = act_shown_number });
}

/*
 * @routine C2:4F5F BattleCommandAimedSpell
 * WHAT IT DOES: Casts a spell on one battler for the battle itself, such as the doom that falls when a count runs out.
 * It costs nothing, always hits and is not thrown back. Doom is dropped when no monster stands.
 * HOW: The act has the battler for its number, and the spell for its first operand. AIMED_AT_PARTY is for all the
 * members at once, who cast it on themselves.
 */
void BattleCommandAimedSpell(u8 battler)
{
    enum { ATTACK_DOOM = 0x0D };
    u8 spell = act_operands[0];
    bool party = act_shown_number == AIMED_AT_PARTY;

    battler = party ? 0 : act_shown_number;
    act_shown_number = spell;
    if (spell == ATTACK_DOOM) {
        battler_requests[battler] |= REQUEST_CONDEMNED_ENDS;
        if (foes_able_count == 0) {
            return;
        }
    }
    act_shown_kind = COMMAND_MAGIC;
    BattleLoadCommand(COMMAND_MAGIC, spell);
    BattleTakeAttackerStrength(battler);
    actor_steps_out = false;
    attack.flags_2 = ATTACK_NOT_REFLECTED;
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    attack.mp_cost = 0;
    if (party) {
        BattleStrikeParty(battler);
    } else {
        BattleStrikeSelf(battler);
    }
}

/* Monsters who come and go in one act, as sets of monsters. */
typedef struct Movers { u8 going, coming; } Movers;

/*
 * @routine C2:4FCE BattleMonsterHides
 * WHAT IT DOES: A monster is hidden: neither hit nor seen.
 */
static void BattleMonsterHides(u8 battler, Movers *movers)
{
    u8 bit = monsters_of(battler_bit(battler));

    battlers_in_play &= (BattlerSet)~battler_bit(battler);
    monsters_left &= (u8)~bit;
    movers->going |= bit;
    fighters[battler].states |= STATE_HIDDEN;
}

/*
 * @routine C2:4FCB BattleMonsterLeaves
 * WHAT IT DOES: A monster leaves the battle.
 */
static void BattleMonsterLeaves(u8 battler, Movers *movers)
{
    battlers_going |= battler_bit(battler);
    BattleMonsterHides(battler, movers);
}

/*
 * @routine C2:4FC2 BattleMonsterGoesBattleStays
 * WHAT IT DOES: A monster goes, and the battle is not over even if it was the last.
 */
static void BattleMonsterGoesBattleStays(u8 battler, Movers *movers)
{
    end_held_off = true;
    BattleMonsterHides(battler, movers);
}

/*
 * @routine C2:4FFF BattleMonsterFalls
 * WHAT IT DOES: A monster goes and counts as killed.
 */
static void BattleMonsterFalls(u8 battler, Movers *movers)
{
    BattleMonsterHides(battler, movers);
    fighters[battler].states |= STATE_WOUND;
}

/*
 * @routine C2:4FEC BattleMonsterComes
 * WHAT IT DOES: A monster comes into the battle, which can end again.
 */
static void BattleMonsterComes(u8 battler, Movers *movers)
{
    u8 bit = monsters_of(battler_bit(battler));

    monsters_fallen &= (u8)~bit;
    monsters_left |= bit;
    movers->coming |= bit;
    battlers_coming |= battler_bit(battler);
    battlers_in_play |= battler_bit(battler);
    end_held_off = false;
}

/*
 * @routine C2:4FE0 BattleMonsterComesWhole
 * WHAT IT DOES: A monster comes with all its hit points.
 */
static void BattleMonsterComesWhole(u8 battler, Movers *movers)
{
    fighters[battler].hp = fighters[battler].hp_most;
    BattleMonsterComes(battler, movers);
}

/*
 * @routine C2:4F97 BattleCommandMonstersComeGo
 * WHAT IT DOES: Monsters come or go as a script asks. Those that are not in this formation are left out.
 * HOW: The first operand says what becomes of them, the second which they are, and the act's number how it looks.
 */
void BattleCommandMonstersComeGo(u8 battler)
{
    enum { COME_WHOLE, LEAVE, COME, HIDE, GO_BATTLE_STAYS, FALL };
    u8 wanted = act_operands[1] & formation_monsters;
    Movers movers = { 0, 0 };

    (void)battler;
    for (int place = MONSTERS - 1; place >= 0; place--) {
        u8 monster = (u8)(MEMBERS + place);

        if (!(wanted & 1 << place)) {
            continue;
        }
        switch (act_operands[0]) {
        case COME_WHOLE: BattleMonsterComesWhole(monster, &movers); break;
        case LEAVE: BattleMonsterLeaves(monster, &movers); break;
        case COME: BattleMonsterComes(monster, &movers); break;
        case HIDE: BattleMonsterHides(monster, &movers); break;
        case GO_BATTLE_STAYS: BattleMonsterGoesBattleStays(monster, &movers); break;
        case FALL: BattleMonsterFalls(monster, &movers); break;
        }
    }
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_COMING_GOING, .what = act_shown_number, .number = movers.going,
                                   .detail = movers.coming });
}

/* What a bite of poison and its like is as strong as: by the most hit points and the stamina. */
static u8 slow_power(u8 battler)
{
    int power = BattleScaleBy256th(fighters[battler].hp_most, fighters[battler].stamina) / 4 + 2;

    return (u8)(power < 255 ? power : 255);
}

/*
 * @routine C2:500B BattleCommandSlowDamage
 * WHAT IT DOES: Poison, seizure and the like take a little of a battler's hit points; regeneration gives a little. Each
 * bite of poison is stronger than the one before, up to a point. Dropped when no monster stands, or when time stands
 * still for him.
 */
void BattleCommandSlowDamage(u8 battler)
{
    enum { SLOW_HEALS = 0x02, SLOW_POISON = 0x04, POISON_STRONGEST = 14 };
    u8 *poison_strength = &battlers[battler].poison_strength;

    fighter_marks[battler] &= (u16)~MARK_AILMENT_QUEUED;
    if (foes_able_count == 0 || (fighter_marks[battler] & MARK_STOPPED)) {
        return;
    }
    BattleLoadBareCommand(0);
    act_switches.raised_past_defence = true;
    act_switches.finds_the_vanished = true;
    act_shown_kind = SHOWN_NOTHING;
    attack.flags_1 = ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED | ATTACK_TURNED_BY_UNDEAD;
    attack.flags_3 &= (u8)~ATTACK_HEALS;
    if (act_shown_number & SLOW_HEALS) {
        attack.flags_3 |= ATTACK_HEALS;
    }
    if (act_shown_number & SLOW_POISON) {
        strength_steps_of_act = *poison_strength;
        *poison_strength = *poison_strength + 2 < POISON_STRONGEST ? *poison_strength + 2 : POISON_STRONGEST;
        attack.element = ELEMENT_POISON;
    }
    attack.power = slow_power(battler);
    BattleStrikeSelf(battler);
}

/* The monsters' places, as they are before new ones are set up. */
static void monsters_clear(void)
{
    for (int battler = MEMBERS; battler < BATTLERS; battler++) {
        fighter_marks[battler] = 0;
        battler_act_marks[battler] = 0;
        fighters[battler].window_as_controller = false;
        fighters[battler].rises_as_zombie = false;
        fighters[battler].always_loses_hp = false;
        battlers[battler].monster_number = NO_MONSTER;
        battler_requests[battler] = REQUEST_GAUGE_SPEED | REQUEST_COMMANDS | REQUEST_CONDEMNED_ENDS
            | REQUEST_CONDEMNED_BEGINS | REQUEST_SPELL_LIST;
        battler_turn_marks[battler] = (TurnMarks){ .relics_to_answer = true };
    }
}

/*
 * @routine C2:5072 BattleCommandNewFormation
 * WHAT IT DOES: Other monsters take the place of those there, set up as at the start of a battle.
 * HOW: The operands are the number of the formation, and whether the new monsters begin with all their points or go on
 * with those of the ones before.
 */
void BattleCommandNewFormation(u8 battler)
{
    enum { BEGIN_WHOLE = 0x80 };

    (void)battler;
    battle_request.formation = (u16)(act_operands[0] | (act_operands[1] & (u8)~BEGIN_WHOLE) << 8);
    monsters_keep_points = !(act_operands[1] & BEGIN_WHOLE);
    BattleLoadFormation();
    monsters_clear();
    BattleLoadFormationMonsters();
    BattleSettleStates();
    BattleAfflictionsSettle();
    BattleSettleAll();
    BattleCountStanding();
    BattleSetAllPairedGuards();
    BattleChooseFormation();
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_NEW_FORMATION, .what = act_shown_number,
                                   .detail = monsters_of(battlers_able) });
}

/*
 * @routine C2:50CD BattleCommandShowTwo
 * WHAT IT DOES: Shows a message.
 */
void BattleCommandShowTwo(u8 battler)
{
    (void)battler;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_MESSAGE, .what = act_shown_number });
}

/*
 * @routine C2:50D1 BattleCommandShowMessage
 * WHAT IT DOES: Shows the text of a monster's script.
 */
void BattleCommandShowMessage(u8 battler)
{
    (void)battler;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_TEXT, .text = act_shown_number });
}

/*
 * @routine C2:50DD BattleCommandScan
 * WHAT IT DOES: Shows what Scan found out, one line after the other: level, hit points, magic points if there can be
 * any, and each element that the target is weak against. One that it also absorbs, ignores or halves is not named.
 * HOW: The act has the target for its number.
 */
Flow BattleCommandScan(void)
{
    enum { MESSAGE_WEAK_AGAINST = 0x15, MESSAGE_HP = 0x30, MESSAGE_MP = 0x31, MESSAGE_LEVEL = 0x34, ELEMENTS = 8 };
    enum { LEVEL, SHOWING_LEVEL, HP, SHOWING_HP, MP, SHOWING_MP, ELEMENT, SHOWING_ELEMENT };
    struct { u8 target, element; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const Fighter *fighter;

    if (step->at == LEVEL) {
        k->target = act_shown_number;
    }
    fighter = &fighters[k->target];

    switch (step->at) {
    case LEVEL:
        message_values[0] = fighter->level;
        step->at = SHOWING_LEVEL;
        // fall through
    case SHOWING_LEVEL:
        if (BattleShowOneOrder((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_LEVEL }) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = HP;
        // fall through
    case HP:
        message_values[0] = fighter->hp;
        message_values[1] = fighter->hp_most;
        step->at = SHOWING_HP;
        // fall through
    case SHOWING_HP:
        if (BattleShowOneOrder((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_HP }) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MP;
        // fall through
    case MP:
        message_values[0] = fighter->mp;
        message_values[1] = battlers[k->target].mp_most;
        step->at = SHOWING_MP;
        // fall through
    case SHOWING_MP:
        if (battlers[k->target].mp_most != 0
            && BattleShowOneOrder((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_MP }) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ELEMENT;
        // fall through
    case ELEMENT:
        k->element = 0;
        step->at = SHOWING_ELEMENT;
        // fall through
    case SHOWING_ELEMENT:
        for (; k->element < ELEMENTS; k->element++) {
            u8 weak = fighter->weak & (u8)~(fighter->halves | fighter->absorbs | fighter->immune);

            if ((weak & 1 << k->element)
                && BattleShowOneOrder((DisplayOrder){ .kind = SHOW_MESSAGE,
                                                      .what = MESSAGE_WEAK_AGAINST + k->element }) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        }
    }
    return flow_done();
}

/*
 * @routine C2:5161 BattleCommandStatusRunsOut
 * WHAT IT DOES: States whose time is up end: stop, reflect, freezing and sleep.
 * HOW: The act has the battler for its number, and its first operand says which end. One who sleeps still is shown
 * waking up.
 */
void BattleCommandStatusRunsOut(u8 battler)
{
    enum { ENDS_STOP = 0x01, ENDS_REFLECT = 0x02, ENDS_FREEZE = 0x04, ENDS_SLEEP = 0x08, ATTACK_WAKES = 0x78 };
    u8 ends = act_operands[0];

    battler = command_given.what;
    BattleLoadBareCommand(0);
    act_shown_kind = SHOWN_NOTHING;
    actor_steps_out = false;
    if (ends & ENDS_STOP) {
        attack.states |= STATE_STOP;
    }
    if (ends & ENDS_REFLECT) {
        attack.states |= STATE_REFLECT;
    }
    if (ends & ENDS_FREEZE) {
        attack.states |= STATE_FREEZE;
    }
    if ((ends & ENDS_SLEEP) && (fighters[battler].states & STATE_SLEEP)) {
        attack.states |= STATE_SLEEP;
        act_shown_kind = COMMAND_MAGIC;
        act_shown_number = ATTACK_WAKES;
    }
    attack.flags_3 |= ATTACK_CLEARS_STATES;
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:51A8 BattleCommandShowBattler
 * WHAT IT DOES: Ends a battler's pose, when his waiting act is broken off. The act has him for its number.
 */
void BattleCommandShowBattler(u8 battler)
{
    (void)battler;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_POSE_ENDS, .what = command_given.what });
}

/*
 * @routine C2:51B2 BattleCommandDrainHeld
 * WHAT IT DOES: A battler that holds another draws hit points from him, always as strongly, and more than he can still
 * take up himself.
 */
void BattleCommandDrainHeld(u8 battler)
{
    enum { DRAIN_LEVEL = 16, DRAIN_POWER = 16 };

    fighter_marks[battler] &= (u16)~MARK_AILMENT_QUEUED;
    BattleLoadBareCommand(0);
    attack.stat = 0;
    attack.level = DRAIN_LEVEL;
    attack.power = DRAIN_POWER;
    attack.flags_1 = ATTACK_IGNORES_DEFENCE | ATTACK_TURNED_BY_UNDEAD;
    attack.flags_2 = ATTACK_NOT_REFLECTED;
    attack.flags_3 |= ATTACK_DRAINS;
    aim_at_anyone_once = true;
    act_switches.drains_past_full = true;
    act_shown_kind = SHOWN_NOTHING;
    BattleCarryOutAttack(battler);
}
