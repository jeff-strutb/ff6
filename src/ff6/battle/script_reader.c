/* Reading a monster's script: finding the next step, and the steps that make the monster act. */
#include "ff6.h"

/*
 * The scripts lie at CF:8700. A byte below $F0 is an attack; $F0 to $FF are orders with a
 * few bytes after them, their lengths in the table at C2:1DAF. $FC asks a question, and
 * when the answer is no, everything up to the next $FE is passed over. $FF ends a script.
 *
 *   battle_scratch_2  place in the script          states_to_clear_1  the part of it to go on with, or $FF
 *   battle_scratch_3  place to go on from          (states_to_clear_1 + 1)  the part being read, $FF at the end
 *   states_to_clear_2  the monster                  states_held_1  not 0: ordinary steps are passed over
 *   states_to_set_1  whom the steps aim at        states_to_set_2  whom the monster aimed at to begin with
 *   script_step  the order, then its three bytes
 */
enum {
    FIRST_ORDER = 0xF0, ORDER_QUESTION = 0xFC, ORDER_PART_END = 0xFE, SCRIPT_END = 0xFF,
    /* commands that the orders are carried out as */
    ACT_CHANGE_BATTLE = 0x20, ACT_MESSAGE = 0x21, ACT_SCENE = 0x23, ACT_MONSTERS = 0x24,
    ACT_ANIMATION = 0x2B, ACT_VARIABLE = 0x2E, ACT_VARIABLE_BITS = 0x2F, ACT_VARIOUS = 0x30
};

/* The result of a step whose choice by chance was to do nothing: the script has already been read on. */
static struct r_a16_y8 read_on_already(struct r_a16_y8_drop choice)
{
    return (struct r_a16_y8){ choice.a, choice.y };
}

/*
 * @routine C2:1A2F BattleScriptRun
 * WHAT IT DOES: Reads a monster's script and puts in line what it says to do.
 * HOW: Those aimed at are noted as both the first and the present ones, the count of parts
 * starts at 0, and the reader takes over. Every step it meets goes on to the next one
 * itself, so a script is read by a chain of jumps that ends at its end or at a pause.
 * WAITS: no.
 * Entry: monster, its slot. Exit: y as the reader leaves it.
 */
u8 BattleScriptRun(u8 monster)
{
    u16 aimed = rd16(act_targets);
    u8 y;

    wr16(states_to_set_1, aimed);
    wr16(states_to_set_2, aimed);
    wr8(states_to_clear_1 + 1, 0);
    wr8(states_to_clear_2, monster);
    y = BattleScriptStartPart().y;
    BattleScriptReturn();
    return y;
}

/*
 * @routine C2:1A42 BattleScriptReturn
 * WHAT IT DOES: Nothing: the return that the script routines share.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleScriptReturn(void)
{
}

/*
 * @routine C2:1A43 BattleScriptSkipPart
 * WHAT IT DOES: Passes over a script up to the end of its part.
 * HOW: Attacks are one byte, orders as long as the table at C2:1DAF says, until $FE or $FF.
 * WAITS: no.
 * Entry: place in the scripts. Exit: a the byte that ended the part, x the place after it.
 */
struct r_a16_x16 BattleScriptSkipPart(u16 place)
{
    for (;;) {
        u8 order = rd8(monster_scripts + place);

        place++;
        if (order >= ORDER_PART_END) {
            BattleScriptReturn();
            return (struct r_a16_x16){ order, place };
        }
        if (order >= FIRST_ORDER) {
            u8 length = rd8(script_order_lengths + (order - FIRST_ORDER));

            place--;
            do {
                place++;
                length--;
            } while (length != 0);
        }
    }
}

/*
 * @routine C2:1A5F BattleScriptFetch
 * WHAT IT DOES: Brings the next four bytes of the script into work RAM.
 * HOW: From CF:8700 on, the later two first, to 3A2C to 3A2F.
 * WAITS: no.
 * Entry: nothing. Exit: a the first of them, x the place.
 */
struct r_a8_x16 BattleScriptFetch(void)
{
    u16 place = rd16(battle_scratch_2);
    u16 order;

    wr16(script_step + 2, rd16(monster_scripts + 2 + place));
    order = rd16(monster_scripts + place);
    wr16(script_step, order);
    return (struct r_a8_x16){ LO(order), place };
}

/*
 * @routine C2:1A74 BattleScriptPause
 * WHAT IT DOES: Stops the script here for this turn; the next turn goes on after this order ($FD).
 * HOW: Notes the place at F2 and returns without reading on.
 * WAITS: no.
 * Entry: nothing. Exit: the place.
 */
u16 BattleScriptPause(void)
{
    u16 place = rd16(battle_scratch_2);

    wr16(battle_scratch_3, place);
    return place;
}

/*
 * @routine C2:1A7B BattleScriptEnd
 * WHAT IT DOES: Ends the script ($FE after a part that was carried out, or $FF).
 * HOW: The part being read becomes $FF, and nothing more is read.
 * WAITS: no.
 * Entry: nothing. Exit: $FF.
 */
u8 BattleScriptEnd(void)
{
    wr8(states_to_clear_1 + 1, 0xFF);
    return 0xFF;
}

/*
 * @routine C2:1A80 BattleScriptPickOfThree
 * WHAT IT DOES: Picks one of the order's three bytes by chance.
 * HOW: A pick of $FE means doing nothing: the step's own return address is thrown away
 * and the script read on from here, so the step does not go on.
 * WAITS: no.
 * Entry: a, its high byte is kept; y, handed on. Exit: a the pick; drop true if it was nothing.
 */
struct r_a16_y8_drop BattleScriptPickOfThree(u16 a, u8 y)
{
    u16 chance = BattleRandomBelow(W(HI(a), 3));
    u8 pick = rd8(script_step + 1 + LO(chance));

    if (pick == ORDER_PART_END) {
        struct r_a16_y8 r = BattleScriptStep();

        return (struct r_a16_y8_drop){ r.a, r.y, true };
    }
    BattleScriptReturn();
    return (struct r_a16_y8_drop){ W(HI(chance), pick), y, false };
}

/*
 * @routine C2:1A91 BattleScriptQuestion
 * WHAT IT DOES: Asks one of the script's questions and reads on by its answer ($FC).
 * HOW: The question's number picks its routine from the table at C2:1D55. Yes goes on to
 * the next step; no passes over the rest of the part.
 * WAITS: no.
 * Entry: y, the monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptQuestion(u8 y)
{
    u8 question = rd8(script_step + 1);
    struct r_y8_c answer = BattleScriptQuestionTable((u8)(question << 1), y, (question & 0x80) != 0);

    if (answer.c) {
        return BattleScriptStep();
    }
    return BattleScriptNextPart(answer.y);
}

/*
 * @routine C2:1A9B BattleScriptNextPart
 * WHAT IT DOES: Goes on with the next part of a script.
 * HOW: The first targets are taken up again and the rest of the part is passed over. If
 * it ended with $FF the script is over; otherwise the count of parts goes up and reading
 * starts afresh.
 * WAITS: no.
 * Entry: y, handed back at the end of the script. Exit: as the end leaves them.
 */
struct r_a16_y8 BattleScriptNextPart(u8 y)
{
    struct r_a16_x16 end;

    wr16(states_to_set_1, rd16(states_to_set_2));
    end = BattleScriptSkipPart(rd16(battle_scratch_2));
    if (LO(end.a) == SCRIPT_END) {
        u8 ended = BattleScriptEnd();

        return (struct r_a16_y8){ W(HI(end.a), ended), y };
    }
    wr16(battle_scratch_2, end.x);
    inc8(states_to_clear_1 + 1);
    return BattleScriptStartPart();
}

/*
 * @routine C2:1AAF BattleScriptStartPart
 * WHAT IT DOES: Starts reading a part of a script.
 * HOW: F8 is set from 3A98: where that is not 0, only questions and the orders after them
 * are looked at, and every other step ends the part.
 * WAITS: no.
 * Entry: nothing. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptStartPart(void)
{
    wr8(states_held_1, rd8(script_asks_only));
    return BattleScriptStep();
}

/*
 * @routine C2:1AB4 BattleScriptStep
 * WHAT IT DOES: Reads the next step of a script and carries it out.
 * HOW: When an ordinary step is reached in the part where the last turn paused, reading
 * jumps to the place noted then. The place is moved past the step by its length, an attack
 * counting as one byte. While F8 is not 0 any step below $FC ends the part. An attack goes
 * on to be chosen, an order to its routine in the table at C2:1D8F.
 * WAITS: no.
 * Entry: nothing. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptStep(void)
{
    struct r_a8_x16 step = BattleScriptFetch();
    u8 order;
    u8 length;
    u8 monster;
    u8 index;
    u16 next;

    if (step.a < ORDER_QUESTION) {
        u8 part = rd8(states_to_clear_1 + 1);

        if (part == rd8(states_to_clear_1)) {
            wr8(states_to_clear_1, 0xFF);
            wr16(battle_scratch_2, rd16(battle_scratch_3));
            step = BattleScriptFetch();
        }
    }
    order = rd8(script_step);
    length = rd8(script_order_lengths + (order >= FIRST_ORDER ? order - FIRST_ORDER : 0x0F));
    next = (u16)(step.x + length);
    wr16(battle_scratch_2, next);

    if (rd8(states_held_1) != 0 && rd8(script_step) < ORDER_QUESTION) {
        return BattleScriptNextPart(LO(next));
    }
    monster = rd8(states_to_clear_2);
    order = rd8(script_step);
    if (order < FIRST_ORDER) {
        return BattleScriptAttack(order, monster);
    }
    index = (u8)((order & 0x0F) << 1);
    return BattleScriptCommandTable(index, index, monster);
}

/*
 * @routine C2:1B05 BattleScriptThrowOrUse
 * WHAT IT DOES: The monster uses or throws one of two things ($F6).
 * HOW: The first byte chooses between command 1 (Item) and 8 (Throw). The second is then
 * put over it, so that the choice by chance is among the second, the second again, and the
 * third.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptThrowOrUse(u8 monster)
{
    enum { COMMAND_ITEM = 1, COMMAND_THROW = 8 };
    u8 command = COMMAND_ITEM;
    struct r_a16_y8_drop thing;

    if (rd8(script_step + 1) != 0) {
        command = COMMAND_THROW;
    }
    wr8(script_step + 1, rd8(script_step + 2));
    thing = BattleScriptPickOfThree(W(command, 0), monster);
    if (thing.drop) {
        return read_on_already(thing);
    }
    return BattleScriptQueueAttack(W(LO(thing.a), HI(thing.a)), thing.y);
}

/*
 * @routine C2:1B1C BattleScriptCommand
 * WHAT IT DOES: The monster gives one of three commands ($F4).
 * HOW: A pick by chance, with nothing in the high byte.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptCommand(u8 monster)
{
    struct r_a16_y8_drop command = BattleScriptPickOfThree(0, monster);

    if (command.drop) {
        return read_on_already(command);
    }
    return BattleScriptQueueAttack(command.a, command.y);
}

/*
 * @routine C2:1B22 BattleScriptAttackOfThree
 * WHAT IT DOES: The monster makes one of three attacks ($F0).
 * HOW: A pick by chance.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptAttackOfThree(u8 monster)
{
    struct r_a16_y8_drop attack = BattleScriptPickOfThree(0, monster);

    if (attack.drop) {
        return read_on_already(attack);
    }
    return BattleScriptAttack(LO(attack.a), attack.y);
}

/*
 * @routine C2:1B25 BattleScriptAttack
 * WHAT IT DOES: The monster makes an attack.
 * HOW: The command that the attack belongs to is looked up; attack and command go on together.
 * WAITS: no.
 * Entry: attack; monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptAttack(u8 attack, u8 monster)
{
    return BattleScriptQueueAttack(BattleCommandOfAttack(attack).a, monster);
}

/*
 * @routine C2:1B28 BattleScriptQueueAttack
 * WHAT IT DOES: Puts a monster's attack in line and reads on.
 * HOW: The targets are the script's present ones, or none yet when the monster is muddled
 * (bit $2000 of 3EE4), so that they are chosen by chance. The routines at C2:03B9 and 03E4 put
 * the command in order and work the targets out.
 * WAITS: no.
 * Entry: a, the command and in its high byte the attack; monster. Exit: as
 * the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptQueueAttack(u16 a, u8 monster)
{
    enum { MUDDLED = 0x2000 };

    wr16(act_targets, rd16(states_to_set_1));
    if (rd16(fighter_states_1 + monster) & MUDDLED) {
        wr16(act_targets, 0);
    }
    a = BattleRouletteOwnCommand(a);
    BattleActionWaitAndTargets(a, monster);
    BattleActByOccasion_a16(monster);
    return BattleScriptStep();
}

/*
 * @routine C2:1B47 BattleScriptAim
 * WHAT IT DOES: Changes whom the script's next attacks aim at ($F1).
 * HOW: The order's byte names them as C2:1F25 reads it; those gone are left out.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptAim(u8 monster)
{
    (void)BattleScriptTargets(rd8(script_step + 1), monster, false);
    wr16(states_to_set_1, rd16(act_targets));
    return BattleScriptStep();
}

/*
 * @routine C2:1B57 BattleScriptMonsters
 * WHAT IT DOES: Has monsters come, go or change ($F5).
 * HOW: Without monsters named in the third byte it is the monster itself.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptMonsters(u8 monster)
{
    if (rd8(script_step + 3) == 0) {
        wr8(script_step + 3, rd8(battler_bit + 1 + monster));
    }
    return BattleScriptQueueAct(ACT_MONSTERS, monster);
}

/*
 * @routine C2:1B66 BattleScriptMessage
 * WHAT IT DOES: Shows a message ($F3).
 * HOW: Act $21.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptMessage(u8 monster)
{
    return BattleScriptQueueAct(ACT_MESSAGE, monster);
}

/*
 * @routine C2:1B6A BattleScriptVarious
 * WHAT IT DOES: Does one of the various things of act $30 ($FB).
 * HOW: Its kinds are in the table at C2:1F09.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptVarious(u8 monster)
{
    return BattleScriptQueueAct(ACT_VARIOUS, monster);
}

/*
 * @routine C2:1B6E BattleScriptChangeBattle
 * WHAT IT DOES: Goes over to another battle ($F2).
 * HOW: Act $20.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptChangeBattle(u8 monster)
{
    return BattleScriptQueueAct(ACT_CHANGE_BATTLE, monster);
}

/*
 * @routine C2:1B72 BattleScriptVariable
 * WHAT IT DOES: Sets, raises or lowers one of the script's variables ($F8).
 * HOW: Act $2E.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptVariable(u8 monster)
{
    return BattleScriptQueueAct(ACT_VARIABLE, monster);
}

/*
 * @routine C2:1B76 BattleScriptVariableBit
 * WHAT IT DOES: Turns over, sets or clears one bit of a variable ($F9).
 * HOW: Act $2F.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptVariableBit(u8 monster)
{
    return BattleScriptQueueAct(ACT_VARIABLE_BITS, monster);
}

/*
 * @routine C2:1B78 BattleScriptQueueAct
 * WHAT IT DOES: Puts one of the script's own acts in line and reads on.
 * HOW: The act and the order's first byte make the command, its other two take the place
 * of the targets.
 * WAITS: no.
 * Entry: act, its number; monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptQueueAct(u8 act, u8 monster)
{
    wr16(action_to_queue, W(rd8(script_step + 1), act));
    wr16(act_targets, rd16(script_step + 2));
    BattleActByOccasion_a16(monster);
    return BattleScriptStep();
}

/*
 * @routine C2:1B8E BattleScriptScene
 * WHAT IT DOES: Plays one of the battle's scenes ($F7).
 * HOW: Act $23 with the scene's number; the targets stay as they are.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptScene(u8 monster)
{
    wr8(action_to_queue, ACT_SCENE);
    wr8(action_to_queue + 1, rd8(script_step + 1));
    BattleActByOccasion(monster);
    return BattleScriptStep();
}

/*
 * @routine C2:1BA0 BattleScriptAnimation
 * WHAT IT DOES: Does act $2B with the order's three bytes ($FA).
 * HOW: The first is its kind, the other two take the place of the targets.
 * WAITS: no.
 * Entry: monster. Exit: as the end of the script leaves them.
 */
struct r_a16_y8 BattleScriptAnimation(u8 monster)
{
    wr16(action_to_queue, W(rd8(script_step + 1), ACT_ANIMATION));
    wr16(act_targets, rd16(script_step + 2));
    BattleActByOccasion_a16(monster);
    return BattleScriptStep();
}

/*
 * @routine C2:1DBF BattleCommandOfAttack
 * WHAT IT DOES: Finds the command that an attack number belongs to.
 * HOW: Eleven steps of attack numbers at C2:1DD8 are gone through from the highest; the
 * first one not above the attack gives the command at C2:1DE3. Below them all it is 2, Magic.
 * WAITS: no.
 * Entry: attack. Exit: the command, with the attack in the high byte; c false when it was below
 * every step.
 */
struct r_a16_c BattleCommandOfAttack(u8 attack)
{
    enum { STEPS = 11, COMMAND_MAGIC = 2 };
    int step;

    for (step = STEPS - 1; step >= 0; step--) {
        if (attack >= rd8(attack_command_steps + step)) {
            return (struct r_a16_c){ W(attack, rd8(attack_command_numbers + step)), true };
        }
    }
    return (struct r_a16_c){ W(attack, COMMAND_MAGIC), false };
}
