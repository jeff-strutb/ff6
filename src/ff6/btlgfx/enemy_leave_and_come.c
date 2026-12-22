/* The ways in which enemies leave the battle and others come into it: short scripts of
   effects, run by the display commands 18, 19 and 20. */
#include "ff6.h"

enum {
    SCRIPT_END = 0xFF,          /* script codes: done, every enemy may be shown */
    SCRIPT_END_KEEP = 0xFE,     /* done, the mask of those shown is left alone */
    ACTION_ATTACK = 0xC0,       /* display record: an attack of the enemies */
    ALL_MEMBERS = 0x0F
};

/* A byte of the display command that is being carried out. */
static u8 command_byte(u16 n)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + n);
}

/*
 * @routine C2:E63D BattleGfxRunEnemyEffect
 * WHAT IT DOES: Runs one of the effects an enemy shows between attacks, or plays a sound.
 * HOW: The command's second byte is the effect's number, the third the enemies it is on.
 * Number 9 is a sound only: the third byte is its place, the fourth its number. The
 * others are scripts listed at C2:E5D3.
 * WAITS: as the script's animations do.
 * Entry: only the high byte of `kept` counts, 0; $0076 the command. Exit: nothing.
 */
void BattleGfxRunEnemyEffect(u16 kept)
{
    enum { PLAY_SOUND = 9 };
    u8 effect;

    wr8(enemies_coming, command_byte(2));
    effect = command_byte(1);
    if (effect == PLAY_SOUND) {
        wr8(display_scratch_1, command_byte(2));
        BattleGfxAskSoundFar(command_byte(3));
        return;
    }
    wr16(scene_script_pointer, rd16(enemy_effect_scripts + (u16)(W(HI(kept), effect) << 1)));
    BattleGfxRunEnemyScript(0);
}

/*
 * @routine C2:E668 BattleGfxEnemiesLeaveAndCome
 * WHAT IT DOES: Lets enemies leave the battle and others come, in one of 18 ways.
 * HOW: The command's second byte is the way. Way $0D flickers between the two sets, way
 * $11 simply loads the formation's pictures and draws it anew. The rest are scripts:
 * from the list at C2:E4EB if anybody leaves, else from the one at C2:E50F.
 * WAITS: for the picture to reach line 160, then as the way asks.
 * Entry: only the high byte of `kept` counts, 0; $0076 the command. Exit: nothing.
 */
void BattleGfxEnemiesLeaveAndCome(u16 kept)
{
    enum { FLICKER = 0x0D, AT_ONCE = 0x11 };
    u8 way;
    u16 entry;

    BattleGfxWaitLine160();
    way = command_byte(1);
    if (way == FLICKER) {
        BattleGfxSortLeavingAndComing();
        BattleGfxFlickerEnemies(kept);
        return;
    }
    if (way == AT_ONCE) {
        BattleGfxSortLeavingAndComing();
        BattleGfxReloadFormation();
        wr8(enemies_not_hidden, 0xFF);
        wr8(enemies_in_battle, rd8(enemies_left));
        return;
    }
    BattleGfxSortLeavingAndComing();
    entry = (u16)(W(HI(kept), way) << 1);
    if ((rd16(enemies_leaving) & 0x00FF) != 0) {
        wr16(scene_script_pointer, rd16(enemies_leave_scripts + entry));
    } else {
        wr16(scene_script_pointer, rd16(enemies_come_scripts + entry));
    }
    BattleGfxRunEnemyScript(0);
}

/*
 * @routine C2:E6B1 BattleGfxRunEnemyScript
 * WHAT IT DOES: Carries out a script of enemies leaving or coming.
 * HOW: Each code is a number in the table at C2:E6D7; a code's routine steps over its own
 * parameters. $FF ends the script and lets every enemy be shown, $FE ends it without
 * that. Then those the battle program still has are the ones on the screen.
 * WAITS: as the animations do.
 * Entry: only the high byte of `kept` counts, 0; $008F the script, in bank C2. Exit: nothing.
 */
void BattleGfxRunEnemyScript(u16 kept)
{
    u8 code;

    wr8(scene_script_pointer + 2, 0xC2);
    while ((code = rd8(rd24(scene_script_pointer))) != SCRIPT_END && code != SCRIPT_END_KEEP) {
        kept = W(HI(kept), code << 1);
        kept = BattleGfxEnemyScriptTable(kept, kept);
        wr16(scene_script_pointer, (u16)(rd16(scene_script_pointer) + 1));
    }
    if (code == SCRIPT_END) {
        wr8(enemies_not_hidden, 0xFF);
    }
    wr8(enemies_in_battle, rd8(enemies_left));
}

/*
 * @routine C2:E6E3 BattleGfxLowestBit
 * WHAT IT DOES: The number of the lowest bit that is set.
 * HOW: Shifts until one falls out. The count starts from the word at $0000, always 0.
 * WAITS: no.
 * Entry: the bits in the low byte. Exit: 0 to 7, and 0 if there is none.
 */
u16 BattleGfxLowestBit(u16 bits)
{
    u16 number = rd16(zero_word);
    u8 left = LO(bits);

    do {
        bool set = (left & 1) != 0;

        left >>= 1;
        if (set) {
            return W(HI(bits), number & 7);
        }
        number++;
    } while (number != 8);
    return 0;
}

/* The two bytes after a script's code: where the attack's record is. */
static void take_record(void)
{
    (void)BattleGfxClearSceneAction();
    wr16(display_scratch_8, rd16(rd24(scene_script_pointer) + 1));
    inc16(scene_script_pointer);
    inc16(scene_script_pointer);
}

/* An attack animation of the named enemies on themselves. */
static u16 animate_enemies(u32 enemies_at)
{
    u8 enemies;

    take_record();
    wr8(display_actions + 1, (u8)(LO(BattleGfxLowestBit(rd8(enemies_at))) + 4));
    enemies = rd8(enemies_at);
    wr8(display_actions + 3, enemies);
    wr8(display_actions + 5, enemies);
    wr8(aimed_enemies, enemies);
    wr8(aimed_members, 0);
    wr8(display_actions + 2, 0);
    wr8(display_actions + 4, 0);
    wr8(display_actions, ACTION_ATTACK);
    return BattleGfxStartAttackDataFar();
}

/*
 * @routine C2:E6F4 BattleGfxScriptAnimateLeaving
 * WHAT IT DOES: Script code 3: an animation on the enemies who leave.
 * HOW: Makes a display record by which the first of them attacks them all, and starts the
 * animation whose record the script's next two bytes point out.
 * WAITS: for the frames of the animation.
 * Entry: nothing. Exit: as C1:B87D.
 */
u16 BattleGfxScriptAnimateLeaving(void)
{
    return animate_enemies(enemies_leaving);
}

/*
 * @routine C2:E733 BattleGfxScriptAnimateComing
 * WHAT IT DOES: Script code 4: an animation on the enemies who come.
 * HOW: As C2:E6F4, with the other set.
 * WAITS: for the frames of the animation.
 * Entry: nothing. Exit: as C1:B87D.
 */
u16 BattleGfxScriptAnimateComing(void)
{
    return animate_enemies(enemies_coming);
}

/*
 * @routine C2:E772 BattleGfxScriptAnimateParty
 * WHAT IT DOES: Script code 5: an animation on the whole party.
 * HOW: The display record has the first member act on all four.
 * WAITS: for the frames of the animation.
 * Entry: nothing. Exit: as C1:B87D.
 */
u16 BattleGfxScriptAnimateParty(void)
{
    take_record();
    wr8(display_actions + 1, 0);
    wr8(display_actions + 2, ALL_MEMBERS);
    wr8(display_actions + 4, ALL_MEMBERS);
    wr8(aimed_members, ALL_MEMBERS);
    wr8(aimed_enemies, 0);
    wr8(display_actions + 3, 0);
    wr8(display_actions + 5, 0);
    wr8(display_actions, 0);
    return BattleGfxStartAttackDataFar();
}

/*
 * @routine C2:E7A7 BattleGfxScriptStartThread
 * WHAT IT DOES: Script code 2: starts one animation thread on the first enemy who leaves.
 * HOW: The script's next two bytes are the thread's script in bank C2. The thread's place
 * is the enemy's number times 128.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: as C1:B1BD.
 */
u16 BattleGfxScriptStartThread(u16 kept)
{
    u8 leaving = rd8(enemies_leaving);
    u16 enemy;
    u8 figure;

    wr8(display_actions + 3, leaving);
    wr8(display_actions + 5, leaving);
    wr8(aimed_enemies, leaving);
    wr8(aimed_members, 0);
    wr8(display_actions + 2, 0);
    wr8(display_actions + 4, 0);
    enemy = BattleGfxLowestBit(W(HI(kept), leaving));
    figure = (u8)(LO(enemy) + 4);
    wr8(display_scratch_1, figure);
    wr8(display_actions + 1, figure | 0x80);
    wr8(animation_target, figure | 0x80);
    wr8(display_actions, ACTION_ATTACK);
    wr16(display_scratch_10, 0x0101);
    inc16(scene_script_pointer);
    wr16(display_scratch_11, rd16(rd24(scene_script_pointer)));
    inc16(scene_script_pointer);
    set8(display_scratch_1, 0x80);
    wr8(display_scratch_12, 0xC2);
    return BattleGfxStartScriptThreadFar((u16)(enemy << 7));
}

/*
 * @routine C2:E7FC BattleGfxScriptClearThreads
 * WHAT IT DOES: Script code 0: clears all that animations have left behind.
 * HOW: Far call to C1:FF56.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: as C1:FF56.
 */
u16 BattleGfxScriptClearThreads(void)
{
    return BattleGfxSceneReadyFar();
}

/*
 * @routine C2:E801 BattleGfxScriptPlayThreads
 * WHAT IT DOES: Script code 1: runs the started threads until they end.
 * HOW: Far call to C1:FF64.
 * WAITS: for the frames of the animation.
 * Entry: nothing. Exit: as C1:FF64.
 */
u16 BattleGfxScriptPlayThreads(void)
{
    return BattleGfxScenePlayFar();
}

/*
 * @routine C2:E806 BattleGfxSortLeavingAndComing
 * WHAT IT DOES: Works out who stands before and after enemies leave and come.
 * HOW: $E9FA gets those there now, $E9FB who leaves, $E9FC who comes, $E9FD those there
 * at the end. If nobody leaves, only those who are not there yet count as coming; they
 * join the formation at once, hidden by the mask at $6191.
 * WAITS: no.
 * Entry: $0076 the command, leaving in its third byte, coming in the fourth. Exit: nothing.
 */
void BattleGfxSortLeavingAndComing(void)
{
    u8 leaving, after, coming;

    wr8(enemies_before_change, rd8(enemies_in_battle));
    leaving = command_byte(2);
    wr8(enemies_leaving, leaving);
    wr8(display_scratch_1, leaving ^ 0xFF);
    wr8(enemies_coming, command_byte(3));
    after = rd8(enemies_in_battle);
    after &= rd8(display_scratch_1);
    after |= rd8(enemies_coming);
    wr8(enemies_after_change, after);
    if (rd8(enemies_leaving) != 0) {
        return;
    }
    wr8(display_scratch_1, rd8(enemies_before_change) ^ 0xFF);
    coming = rd8(enemies_coming);
    coming &= rd8(display_scratch_1);
    wr8(enemies_coming, coming);
    wr8(enemies_not_hidden, coming ^ 0xFF);
    after = rd8(enemies_after_change);
    wr8(enemies_in_battle, after);
    wr8(enemies_shown, after);
}

/*
 * @routine C2:E88E BattleGfxFlickerEnemies
 * WHAT IT DOES: Changes one set of enemies into another by flickering between them.
 * HOW: 32 times the old set is shown, then the new one, for the frames that the lists at
 * C2:E84C and C2:E86C say: the old set's times grow shorter and the new one's longer.
 * WAITS: for all those frames.
 * Entry: only the high byte of `kept` counts, 0; the sets at $E9FA and $E9FC. Exit: nothing.
 */
void BattleGfxFlickerEnemies(u16 kept)
{
    enum { TURNS = 32 };

    wr8(enemy_flicker_turn, 0);
    wr8(enemies_not_hidden, 0xFF);
    do {
        wr8(enemies_in_battle, rd8(enemies_before_change));
        kept = W(HI(kept), rd8(enemy_flicker_turn));
        kept = BattleGfxWaitFramesFar(W(HI(kept), rd8(flicker_waits_old + kept)));
        wr8(enemies_in_battle, rd8(enemies_coming));
        kept = W(HI(kept), rd8(enemy_flicker_turn));
        kept = BattleGfxWaitFramesFar(W(HI(kept), rd8(flicker_waits_new + kept)));
        inc8(enemy_flicker_turn);
    } while (rd8(enemy_flicker_turn) != TURNS);
    wr8(enemies_not_hidden, 0xFF);
    wr8(enemies_in_battle, rd8(enemies_left));
}
