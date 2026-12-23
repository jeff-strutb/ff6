/* script_reader.c: reading a monster's script: finding the next step, and the steps that make the monster act. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

/*
 * @routine C2:1A5F BattleScriptFetch
 * WHAT IT DOES: Takes up the step to be read.
 */
static void take_step(ScriptReading *reading)
{
    reading->step = script_steps[reading->at];
}

/*
 * @routine C2:1AAF BattleScriptStartPart
 * WHAT IT DOES: Begins reading a part of a script.
 */
static void start_part(ScriptReading *reading)
{
    reading->passing = reading->asks_only;
}

/*
 * @routine C2:1A7B BattleScriptEnd
 * WHAT IT DOES: Ends the script, so that it begins anew the next time.
 */
static void end_script(ScriptReading *reading)
{
    reading->part = NO_SCRIPT_PART;
    reading->over = true;
}

/*
 * @routine C2:1A74 BattleScriptPause
 * WHAT IT DOES: Stops the script here for this turn; the next one goes on after this step.
 */
static void pause_script(ScriptReading *reading)
{
    reading->resume = reading->at;
    reading->over = true;
}

/*
 * @routine C2:1A9B BattleScriptNextPart
 * @routine C2:1A43 BattleScriptSkipPart
 * WHAT IT DOES: Passes over the rest of a part and goes on with the next one, aiming as at the script's beginning.
 */
static void next_part(ScriptReading *reading)
{
    u8 order;

    reading->aim = reading->first_aim;
    do {
        order = script_steps[reading->at].order;
        reading->at++;
    } while (order < SCRIPT_PART_END);
    if (order == SCRIPT_END) {
        end_script(reading);
        return;
    }
    reading->part++;
    start_part(reading);
}

/*
 * @routine C2:1A80 BattleScriptPickOfThree
 * WHAT IT DOES: Picks one of three things by chance. False when the one picked says to do nothing.
 */
static bool pick_of_three(const u8 things[3], u8 *thing)
{
    *thing = things[BattleRandomBelow(3)];
    return *thing != SCRIPT_PICK_NOTHING;
}

/*
 * @routine C2:1DBF BattleCommandOfAttack
 * WHAT IT DOES: Finds the command that an attack belongs to.
 */
u8 BattleCommandOfAttack(u16 attack_number)
{
    if (attack_number >= FIRST_NEW_ATTACK) {
        return spell_of_attack(attack_number) != NOTHING ? COMMAND_MAGIC : COMMAND_SUMMON;
    }
    for (int n = ATTACK_COMMANDS - 1; n >= 0; n--) {
        if (attack_number >= attack_commands[n].first_attack) {
            return attack_commands[n].command;
        }
    }
    return COMMAND_MAGIC;
}

/*
 * @routine C2:1B28 BattleScriptQueueAttack
 * WHAT IT DOES: Puts a command that the monster gives in its line, aimed as the script has it by now. A muddled monster
 * aims at nobody yet, so that its targets are found by chance.
 */
static void queue_command(const ScriptReading *reading, u8 command, u16 what)
{
    act_targets = fighters[reading->battler].states & STATE_MUDDLE ? 0 : reading->aim;
    BattleActionWaitAndTargets(BattleRouletteOwnCommand((CommandChoice){ command, what }), reading->battler);
    BattleActByOccasion(reading->battler);
}

/*
 * @routine C2:1B25 BattleScriptAttack
 * WHAT IT DOES: The monster makes an attack.
 */
static void queue_attack(const ScriptReading *reading, u8 attack_number)
{
    queue_command(reading, BattleCommandOfAttack(attack_number), attack_number);
}

/*
 * @routine C2:1B78 BattleScriptQueueAct
 * WHAT IT DOES: Puts one of the script's own acts in line, with the three numbers of its step.
 */
static void queue_act(const ScriptReading *reading, BattleCommand command)
{
    action_to_queue = (CommandChoice){ (u8)command, reading->step.operand[0] };
    act_operands[0] = reading->step.operand[1];
    act_operands[1] = reading->step.operand[2];
    BattleActByOccasion(reading->battler);
}

/*
 * @routine C2:1B05 BattleScriptThrowOrUse
 * WHAT IT DOES: The monster uses or throws one of two things. The first of them comes two times in three.
 */
static void throw_or_use(const ScriptReading *reading)
{
    const u8 *operand = reading->step.operand;
    const u8 things[3] = { operand[1], operand[1], operand[2] };
    u8 thing;

    if (pick_of_three(things, &thing)) {
        queue_command(reading, operand[0] != 0 ? COMMAND_THROW : COMMAND_ITEM, thing);
    }
}

/*
 * @routine C2:1A91 BattleScriptQuestion
 * @routine C2:1B1C BattleScriptCommand
 * @routine C2:1B22 BattleScriptAttackOfThree
 * @routine C2:1B47 BattleScriptAim
 * @routine C2:1B57 BattleScriptMonsters
 * @routine C2:1B66 BattleScriptMessage
 * @routine C2:1B6A BattleScriptVarious
 * @routine C2:1B6E BattleScriptChangeBattle
 * @routine C2:1B72 BattleScriptVariable
 * @routine C2:1B76 BattleScriptVariableBit
 * @routine C2:1B8E BattleScriptScene
 * @routine C2:1BA0 BattleScriptAnimation
 * WHAT IT DOES: Carries out the step that was read.
 * HOW: A question answered with no passes over the rest of its part. An order for monsters to come or go that names
 * none means the monster itself.
 */
static void do_step(ScriptReading *reading)
{
    u8 pick;

    switch (reading->step.order) {
    case SCRIPT_ATTACK_OF_THREE:
        if (pick_of_three(reading->step.operand, &pick)) {
            queue_attack(reading, pick);
        }
        break;
    case SCRIPT_AIM:
        BattleScriptTargets(reading->step.operand[0], reading->battler, false);
        reading->aim = act_targets;
        break;
    case SCRIPT_CHANGE_BATTLE:
        queue_act(reading, COMMAND_NEW_FORMATION);
        break;
    case SCRIPT_MESSAGE:
        queue_act(reading, COMMAND_SHOW_MESSAGE);
        break;
    case SCRIPT_COMMAND:
        if (pick_of_three(reading->step.operand, &pick)) {
            queue_command(reading, pick, 0);
        }
        break;
    case SCRIPT_MONSTERS:
        if (reading->step.operand[2] == 0) {
            reading->step.operand[2] = monsters_of(battler_bit(reading->battler));
        }
        queue_act(reading, COMMAND_MONSTERS_COME_GO);
        break;
    case SCRIPT_THROW_OR_USE:
        throw_or_use(reading);
        break;
    case SCRIPT_SCENE:
        queue_act(reading, COMMAND_SCENE);
        break;
    case SCRIPT_VARIABLE:
        queue_act(reading, COMMAND_VARIABLE);
        break;
    case SCRIPT_VARIABLE_BIT:
        queue_act(reading, COMMAND_VARIABLE_BIT);
        break;
    case SCRIPT_ANIMATION:
        queue_act(reading, COMMAND_SHOW_ACT_ORDER);
        break;
    case SCRIPT_VARIOUS:
        queue_act(reading, COMMAND_VARIOUS);
        break;
    case SCRIPT_QUESTION:
        if (!BattleScriptAsk(reading)) {
            next_part(reading);
        }
        break;
    case SCRIPT_PAUSE:
        pause_script(reading);
        break;
    case SCRIPT_PART_END:
    case SCRIPT_END:
        end_script(reading);
        break;
    default:
        queue_attack(reading, reading->step.order);
        break;
    }
}

/*
 * @routine C2:1AB4 BattleScriptStep
 * WHAT IT DOES: Reads the next step of a script and carries it out.
 * HOW: When the first step that is no question is reached in the part where the script paused the last time, reading
 * goes on from behind that pause. Where only last lines are allowed, such a step ends the part instead.
 */
static void read_step(ScriptReading *reading)
{
    take_step(reading);
    if (reading->step.order < SCRIPT_QUESTION && reading->part == reading->resume_part) {
        reading->resume_part = NO_SCRIPT_PART;
        reading->at = reading->resume;
        take_step(reading);
    }
    reading->at++;
    if (reading->passing && reading->step.order < SCRIPT_QUESTION) {
        next_part(reading);
        return;
    }
    do_step(reading);
}

/*
 * @routine C2:1A2F BattleScriptRun
 * WHAT IT DOES: Reads a battler's script and puts in line what it says to do, up to its next pause or its end.
 */
void BattleScriptRun(u8 battler, ScriptPlace *place, bool asks_only)
{
    ScriptReading reading = {
        .battler = battler, .at = place->start, .resume = place->resume, .resume_part = place->resume_part,
        .asks_only = asks_only, .aim = act_targets, .first_aim = act_targets,
    };

    start_part(&reading);
    while (!reading.over) {
        read_step(&reading);
    }
    place->resume = reading.resume;
    place->resume_part = reading.part;
}
