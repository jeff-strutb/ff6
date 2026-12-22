/* The display script: what the battle program wants shown, one command after another. */
#include "ff6.h"

/* The script at $2D6E has commands of four bytes, the first the command's number; $0076
   points at the one being done. $0078 points at the record of 16 bytes at $2C6E that goes
   with the next action: who acts, and on whom. */
enum {
    COMMAND_SIZE = 4,
    ACTION_SIZE = 16,
    SCRIPT_END = 0xFF
};

static u8 command_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

static u8 action_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + i);
}

/*
 * @routine C1:9121 BattleGfxSceneAnimationStart
 * WHAT IT DOES: Prepares for an animation inside a scene: keeps the colours and the
 * enemies' looks, to be put back after it.
 * HOW: Resets the animation's settings first; clears the two bytes at $62D0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSceneAnimationStart(void)
{
    BattleGfxResetAnimationState();
    wr8(loose_effect_behind, 0);
    (void)BattleGfxKeepColours();
    (void)BattleGfxKeepEnemyLooks();
    wr8(one_striker, 0);
    wr8(blow_list_on, 0);
}

/*
 * @routine C1:9134 BattleGfxSceneAnimationEnd
 * WHAT IT DOES: Cleans up after an animation inside a scene.
 * HOW: Keeps the colours as they are now, puts the enemies' looks back and has the
 * animation's layers cleared.
 * WAITS: for the frames in which the cleared layers are sent.
 * Entry: nothing. Exit: a as the clearing leaves it.
 */
u16 BattleGfxSceneAnimationEnd(void)
{
    u16 a;

    (void)BattleGfxKeepColours();
    (void)BattleGfxRestoreEnemyLooks();
    a = BattleGfxEndAttackScreen();
    wr8(one_striker, 0);
    wr8(blow_list_on, 0);
    return a;
}

/*
 * @routine C1:9144 BattleGfxCommandAct
 * WHAT IT DOES: Display command 12: somebody begins a battle command; shows what goes
 * before the action itself.
 * HOW: The second byte is the battle command. Jump, $16, has an animation of its own, one
 * for a party member and another for an enemy. A party member then takes the pose that a
 * table has for the command.
 * WAITS: for the frames that the turn, and the animation of a jump, take.
 * Entry: $0076 and $0078 as for every command. Exit: nothing.
 */
void BattleGfxCommandAct(void)
{
    enum {
        COMMAND_JUMP = 0x16,
        MEMBERS = 4,
        MEMBER_JUMPS = 0x0F50,
        ENEMY_JUMPS = 0x1022
    };
    u16 a, pose;
    u8 actor, command;

    (void)BattleGfxBeginAttack();
    a = BattleGfxStepBack();
    actor = action_byte(1);
    command = command_byte(1);
    if (command == COMMAND_JUMP) {
        wr16(display_scratch_8, action_byte(1) < MEMBERS ? MEMBER_JUMPS : ENEMY_JUMPS);
        BattleGfxOpenAnimation(0);
        a = BattleGfxPlayAttack();
    }
    if (actor < MEMBERS) {
        pose = W(HI(a), command);
        if (pose != 0xFF) {
            wr8(member_act_pose + W(HI(a), actor << 5), rd8(command_poses + pose));
        }
    }
}

/*
 * @routine C1:91C9 BattleGfxCommandEnemyEffect
 * WHAT IT DOES: Display command 20: runs one of the enemies' moving effects.
 * HOW: The bank that has them does it all.
 * WAITS: as the effect does.
 * Entry: a's high byte goes on. Exit: nothing.
 */
void BattleGfxCommandEnemyEffect(u16 a)
{
    BattleGfxRunEnemyEffect(a);
}

/*
 * @routine C1:93DF BattleGfxCommandEmpty
 * WHAT IT DOES: Display commands 5 and 8: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandEmpty(void)
{
}

/*
 * @routine C1:950F BattleGfxRunDisplayScript
 * WHAT IT DOES: Does everything the display script asks for, from its first command to its
 * end.
 * HOW: Keeps the colours, then takes the commands one by one until one is $FF. After the
 * last it lets four full frames pass, except while the battle is being set up.
 * WAITS: for the frames each command takes, and four at the end.
 * Entry: nothing. Exit: a as the last frame leaves it, or $628C's value.
 */
u16 BattleGfxRunDisplayScript(void)
{
    u8 command, v;

    (void)BattleGfxKeepColours();
    wr16(display_command_pointer, PTR(display_script));
    wr16(display_action_pointer, PTR(display_actions));
    wr8(animation_tiles_kept, 0);
    wr8(action_not_counted, 0);
    wr8(battle_main_layers, 0x17);
    wr8(number_row, 0);
    wr8(one_striker, 0);
    wr8(blow_list_on, 0);
    for (;;) {
        wr16(member_blockers, 0);
        wr16(member_blockers + 2, 0);
        command = command_byte(0);
        if (command == SCRIPT_END) {
            break;
        }
        BattleGfxDoDisplayCommand(command);
        wr16(display_command_pointer, (u16)(rd16(display_command_pointer) + COMMAND_SIZE));
    }
    v = rd8(battle_opening);
    if (v != 0) {
        return v;
    }
    (void)BattleGfxFrameStepFull();
    (void)BattleGfxFrameStepFull();
    (void)BattleGfxFrameStepFull();
    return BattleGfxFrameStepFull();
}

/*
 * @routine C1:9566 BattleGfxDoDisplayCommand
 * WHAT IT DOES: Does one command of the display script.
 * HOW: Through a table of routines.
 * WAITS: as the command does.
 * Entry: a is the command's number. Exit: nothing.
 */
void BattleGfxDoDisplayCommand(u16 a)
{
    u16 index = W(HI(a), LO(a) << 1);

    BattleGfxDisplayCommandTable(index, index);
}

/*
 * @routine C1:956B BattleGfxNextAction
 * WHAT IT DOES: Goes on to the next action's record.
 * HOW: The records are 16 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxNextAction(void)
{
    wr16(display_action_pointer, (u16)(rd16(display_action_pointer) + ACTION_SIZE));
}

/*
 * @routine C1:9606 BattleGfxCommandNumbers
 * WHAT IT DOES: Display command 3: shows the numbers of damage and healing and stays until
 * they have gone.
 * HOW: Has the numbers drawn, then lets frames pass while any of the ten who may have a
 * number, or any of the four flags at $631A, is still at it.
 * WAITS: until the numbers have gone.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandNumbers(void)
{
    enum { BATTLERS = 10 };
    u16 a = BattleGfxShowNumbers();
    u8 busy;

    do {
        (void)BattleGfxFrameStep(a);
        busy = 0;
        for (u16 i = 0; i != BATTLERS; i++) {
            busy |= rd8(number_shown + i);
        }
        busy |= rd8(single_number_shown);
        busy |= rd8(single_number_shown + 1);
        busy |= rd8(single_number_shown + 2);
        busy |= rd8(single_number_shown + 3);
        a = busy;
    } while (busy != 0);
}

/*
 * @routine C1:968D BattleGfxCommandSkipAction
 * WHAT IT DOES: Display command 7: passes over an action without showing it.
 * HOW: Goes on to the next record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandSkipAction(void)
{
    BattleGfxNextAction();
}

/*
 * @routine C1:9691 BattleGfxCommandNone
 * WHAT IT DOES: Display commands 0 and 4: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandNone(void)
{
}
