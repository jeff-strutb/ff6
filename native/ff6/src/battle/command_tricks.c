/* command_tricks.c: the start of the commands that change who does what: Sketch, Control, Rage, Leap, Morph, Row and
   others. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u16 rage_monster[BATTLERS];
u16 last_rage;
u16 attack_waiting;
u8 attack_lender;

/*
 * @routine C2:1554 BattleStartAttackBySpell
 * WHAT IT DOES: Starts the attack at act_shown_number as the command it belongs to.
 */
void BattleStartAttackBySpell(u8 battler)
{
    act_shown_kind = BattleCommandOfAttack(act_shown_number);
    BattleCommandTable(act_shown_kind, battler);
}

/*
 * @routine C2:151F BattleCommandSketch
 * WHAT IT DOES: Starts Sketch, and if that worked, the attack that was drawn.
 * HOW: The drawn attack goes out as the monster's, with its strength or magic but the sketcher's level. The sketcher
 * takes on the monster's special attack with it, and keeps it. It is an attack from its beginning: one that asks for a
 * further strike gets it.
 */
void BattleCommandSketch(u8 battler)
{
    enum { NO_MONSTER_DRAWN = 0xFF };
    u8 model;

    BattleLoadBareCommand(0);
    act_shown_detail = NO_MONSTER_DRAWN;
    attack.effect = EFFECT_SKETCH;
    BattleCarryOutAttack(battler);
    model = attack_lender;
    if (model == NOBODY) {
        return;
    }
    attack_lender = battler;
    special_attack_picture[battler] = special_attack_picture[model];
    special_attack[battler] = special_attack[model];
    targets_as_aimed = false;
    act_shown_number = attack_waiting;
    attack_waiting = NOTHING;
    act_switches.name_shown = false;
    strikes_left = 0;
    BattleStartAttackBySpell(model);
}

/*
 * @routine C2:1560 BattleCommandRage
 * WHAT IT DOES: Starts Rage: the member fights like the monster whose rage he has. For the length of the attack he has
 * the monster's own guards against death and poison.
 * HOW: One who has chosen none mimics a rage, and it is the last one there was.
 */
void BattleCommandRage(u8 battler)
{
    if (rage_monster[battler] == NO_RAGE) {
        rage_monster[battler] = last_rage;
    }
    if (rage_monster[battler] == NO_RAGE) {
        BattleStartAttackBySpell(battler);
        return;
    }
    last_rage = rage_monster[battler];
    fighters[battler].states |= STATE_RAGE;
    BattleRageTakeMonster(battler);
    BattleSetDeathAndPoisonGuards(battler);
    BattleStartAttackBySpell(battler);
    BattleSetPairedGuards(battler);
}

/*
 * @routine C2:1907 BattleCommandCoinToss
 * WHAT IT DOES: Starts GP Rain. How hard it hits goes by the money thrown, which is dealt out among the targets;
 * nothing else weakens it. A monster's is announced by the command's name.
 */
void BattleCommandCoinToss(u8 battler)
{
    BattleLoadBareCommand(0);
    attack.power++;
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE | ATTACK_NOT_SHARED;
    damage_varies = false;
    if (battler >= MEMBERS) {
        announce_kind = ANNOUNCE_COMMAND;
    }
    attack.effect = EFFECT_THROW_MONEY;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:192E BattleShowNothingHappens
 * WHAT IT DOES: Shows that a battler's command comes to nothing: his pose ends.
 */
static void BattleShowNothingHappens(u8 battler)
{
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_POSE_ENDS, .what = battler });
}

/*
 * @routine C2:1937 BattleChangeShape
 * WHAT IT DOES: Changes Terra's shape, or changes it back.
 */
static void BattleChangeShape(u8 battler, bool morphs)
{
    BattleLoadBareCommand(0);
    attack.states = STATE_MORPH;
    if (!morphs) {
        attack.flags_3 |= ATTACK_CLEARS_STATES;
    }
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:1927 BattleCommandRevert
 * WHAT IT DOES: Starts Revert. For one who is not in the other shape nothing happens.
 */
void BattleCommandRevert(u8 battler)
{
    if (fighters[battler].states & STATE_MORPH) {
        BattleChangeShape(battler, false);
    } else {
        BattleShowNothingHappens(battler);
    }
}

/*
 * @routine C2:1936 BattleCommandMorph
 * WHAT IT DOES: Starts Morph.
 */
void BattleCommandMorph(u8 battler)
{
    BattleChangeShape(battler, true);
}

/*
 * @routine C2:194C BattleCommandRow
 * WHAT IT DOES: Starts Row: he changes between the front and the back row.
 */
void BattleCommandRow(u8 battler)
{
    fighter_marks[battler] ^= MARK_BACK_ROW;
    BattleLoadBareCommand(0);
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:195B BattleCommandRunic
 * WHAT IT DOES: Starts Runic: he stands ready to catch the next spell.
 */
void BattleCommandRunic(u8 battler)
{
    battler_act_marks[battler] |= ACT_MARK_RUNIC;
    BattleLoadBareCommand(0);
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:196A BattleCommandDefend
 * WHAT IT DOES: Starts Defend.
 */
void BattleCommandDefend(u8 battler)
{
    fighter_marks[battler] |= MARK_DEFENDS;
    BattleLoadBareCommand(0);
    BattleStrikeSelf(battler);
}

/*
 * @routine C2:1976 BattleCommandControl
 * WHAT IT DOES: Starts Control: he tries to take control of a monster. While he has one, the monster carries out the
 * attack that he chose for it.
 */
void BattleCommandControl(u8 battler)
{
    if (fighters[battler].states & STATE_CONTROLS) {
        BattleShowNothingHappens(battler);
        BattleStartAttackBySpell(fighters[battler].ties.controls);
        return;
    }
    BattleLoadBareCommand(0);
    attack.effect = EFFECT_CONTROL;
    attack.flags_1 &= (u8)~ATTACK_PHYSICAL;
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    BattleCarryOutAttack(battler);
}

/*
 * @routine C2:199D BattleCommandLeap
 * WHAT IT DOES: Starts Leap, at one monster.
 */
void BattleCommandLeap(u8 battler)
{
    BattleLoadBareCommand(0);
    attack.effect = EFFECT_LEAP;
    attack.flags_1 &= (u8)~ATTACK_PHYSICAL;
    act_aim = AIM_OTHER_SIDE;
    BattleCarryOutAttack(battler);
}
