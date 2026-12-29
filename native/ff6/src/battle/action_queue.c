/* action_queue.c: a battler's line of acts: taking them out, filling it, and how long each act is waited for. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_pupil.h"

WaitingAct waiting_acts[WAITING_ACTS];
u8 turn_queue[BATTLERS];
u8 counter_queue[BATTLERS];
CommandChoice action_to_queue;
u8 act_wait[BATTLERS];

/*
 * @routine C2:0301 BattleQueueDropFirst
 * @routine C2:4C54 BattleAnswerDropFirst
 * WHAT IT DOES: Takes the first act out of a battler's line, if there is one.
 */
void BattleQueueDropFirst(u8 *queue)
{
    u8 first = *queue;

    if (first == NO_ACT) {
        return;
    }
    *queue = waiting_acts[first].next == first ? NO_ACT : waiting_acts[first].next;
    waiting_acts[first].next = NO_ACT;
}

/*
 * @routine C2:03E4 BattleActionWaitAndTargets
 * WHAT IT DOES: Gets an act ready to be put in line: the battler waits longer the slower the command, and if no targets
 * are chosen yet they are found.
 * HOW: The waits of all his acts add up. Acts that no player's command gives have neither wait nor targets.
 */
void BattleActionWaitAndTargets(CommandChoice act, u8 battler)
{
    int wait;

    action_to_queue = act;
    if (act.command >= COMMANDS_OF_PLAYERS) {
        return;
    }
    wait = act_wait[battler] + command_waits[act.command];
    act_wait[battler] = wait > ACT_WAIT_MOST ? ACT_WAIT_MOST : (u8)wait;
    BattleLoadCommand(act.command, act.what);
    act_aim_rules &= (u8)~AIM_RULE_NO_OTHERS;
    if (act_targets == 0) {
        targets_spare = 0;
        BattleTargetsSettle(battler);
    }
}

/* Gives each act already in a battler's line its wait and its targets. */
static void prepare_line(u8 battler)
{
    u8 place = turn_queue[battler];

    for (;;) {
        WaitingAct *act = &waiting_acts[place];

        act_targets = act->targets;
        BattleActionWaitAndTargets(act->act, battler);
        act->targets = act_targets;
        if (act->next == place) {
            return;
        }
        place = act->next;
    }
}

/*
 * @routine C2:03B9 BattleRouletteOwnCommand
 * WHAT IT DOES: Gives the lore Roulette a command of its own in place of Lore.
 */
CommandChoice BattleRouletteOwnCommand(CommandChoice act)
{
    enum { ATTACK_ROULETTE = 0x8C };

    if (act.command == COMMAND_LORE && act.what == ATTACK_ROULETTE) {
        act.command = COMMAND_LORE_WITH_REQUEST;
    }
    return act;
}

/*
 * @routine C2:03DE BattleActionAdd
 * WHAT IT DOES: Settles an act's wait and targets and puts it at the end of the battler's line.
 */
static void add_act(BattleCommand command, u16 what, u8 battler)
{
    BattleActionWaitAndTargets((CommandChoice){ (u8)command, what }, battler);
    BattleActTurn(battler);
}

/* A member with no will of his own gives a command by chance. X-Magic is two acts: a first spell, and the one drawn. */
static void act_at_random(u8 member)
{
    CommandChoice choice = BattleCommandAtRandom(member);

    if (choice.command == COMMAND_X_MAGIC) {
        u16 spell;

        BattleSpellAtRandom(member, &spell);
        add_act(COMMAND_MAGIC, spell, member);
        act_targets = 0;
    }
    choice = BattleRouletteOwnCommand(choice);
    add_act((BattleCommand)choice.command, choice.what, member);
}

/*
 * @routine C2:031C BattleGaugeFullChooseAction
 * @routine C2:03C6 BattleMagitekAtRandom
 * @routine C2:03CE BattleRageAct
 * @routine C2:03D7 BattleDanceAct
 * WHAT IT DOES: What happens when a battler's gauge is full: his line of acts is put in order, or filled if it is
 * empty.
 * HOW: A monster is to act by its script when its turn comes. A member with a script runs it now. A member who dances,
 * rages or rides Magitek armour gets such an attack by chance, and one with no will of his own any command.
 */
void BattleGaugeFullChooseAction(u8 battler)
{
    act_targets = 0;
    if (act_wait[battler] == ACT_WAIT_NONE) {
        act_wait[battler] = 0;
    }
    BattleDefendEnd(battler);
    battler_act_marks[battler] &= (u8)~(ACT_MARK_RETORT | ACT_MARK_RUNIC);

    if (battler >= MEMBERS) {
        if (turn_queue[battler] == NO_ACT) {
            action_to_queue = (CommandChoice){ COMMAND_SCRIPT, 0 };
            BattleActTurn(battler);
        } else {
            prepare_line(battler);
        }
        return;
    }

    members_changed &= (u8)~members_of(battler_bit(battler));
    if (BattleIsPupil(battler)) {
        BattlePupilCures(battler);
    } else if (goes_by_script(battler)) {
        BattleMonsterScriptRun(battler);
    } else if (turn_queue[battler] != NO_ACT) {
        prepare_line(battler);
    } else if (fighters[battler].states & STATE_DANCE) {
        add_act(COMMAND_DANCE, BattleDanceStepAtRandom(battler), battler);
    } else if (fighters[battler].states & STATE_RAGE) {
        add_act(COMMAND_RAGE, BattleRageAttackAtRandom(battler), battler);
    } else if (fighters[battler].states & STATE_MAGITEK) {
        add_act(COMMAND_MAGITEK, BattleBeamAtRandom(), battler);
    } else if (BattleIsJudgment() && !(fighters[battler].states & (STATE_BERSERK | STATE_MUDDLE | STATE_ZOMBIE))) {
        BattleHeroActs(battler);
    } else {
        act_at_random(battler);
    }
}
