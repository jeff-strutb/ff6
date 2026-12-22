/* What each battle command shows: which glow, which attack data, in what order. */
#include "ff6.h"

/* A command has a few bytes at the pointer $76: 1 for the command's kind, 2 for its
   number or item, 3 for a second number. Its result entry of 16 bytes stands at the
   pointer $78: flags, who acts, the targets' bits at 2, the struck ones' at 4. */
enum {
    IS_ENEMY = 0x80,
    ACTOR_GLOW = 0x0F6C,    /* starts of runs in the table of attack data */
    SWORD_SKILLS = 0x04A6,
    FIST_SKILLS = 0x0516
};

static u8 command_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + at);
}

static void set_command_byte(u16 at, u8 v)
{
    wr8(AT(0x7E, rd16(display_command_pointer)) + at, v);
}

static u8 result_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + at);
}

static u16 result_word(u16 at)
{
    return rd16(AT(0x7E, rd16(display_action_pointer)) + at);
}

static void set_result_word(u16 at, u16 v)
{
    wr16(AT(0x7E, rd16(display_action_pointer)) + at, v);
}

/* Whether any of the targets' ten bits in two bytes is set. */
static bool any_target(u16 at)
{
    u8 bits = result_byte(at);

    bits |= result_byte(at + 1);
    return bits != 0;
}

/*
 * @routine C1:B75D BattleGfxScriptCommand
 * WHAT IT DOES: Display command 6: shows a battle command, such as an attack, a spell or
 * an item.
 * HOW: Ends all animation threads, then jumps by the kind of command, unless its bit 7 is
 * set. Afterwards the pointer goes on to the next result entry.
 * WAITS: for the frames the command's animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptCommand(void)
{
    u16 a, index;
    u8 kind;

    a = BattleGfxClearAnimationThreads();
    wr8(extra_sounds_on, 0);
    kind = command_byte(1);
    if (!(kind & 0x80)) {
        index = W(HI(a), kind << 1);
        BattleGfxCommandScriptTable(index, index);
    }
    BattleGfxNextAction();
}

/*
 * @routine C1:B7C0 BattleGfxShowArmour
 * WHAT IT DOES: Shows command 29, the attacks of a magic armour.
 * HOW: Attacks from number $86 on show the armour's glow, are played like a spell, and then
 * count for the actor. Of those below, one that strikes nobody shows the glow alone, any
 * other is played like a spell.
 * WAITS: for the frames the animations take.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxShowArmour(u16 a)
{
    enum { ARMOUR_GLOW = 0x2A };

    if (command_byte(2) >= 0x86) {
        (void)BattleGfxPlayCommandOnActor(W(HI(a), ARMOUR_GLOW));
        a = BattleGfxShowMagic();
        (void)BattleGfxMarkActorDone(a);
        return;
    }
    if (!any_target(4)) {
        (void)BattleGfxPlayCommandOnActor(W(HI(a), ARMOUR_GLOW));
        return;
    }
    (void)BattleGfxShowMagic();
}

/*
 * @routine C1:B7E6 BattleGfxShowCommand34
 * WHAT IT DOES: Shows command 34: command animation $29 on the actor.
 * HOW: Raises $62A4 first, so that the members' counters at $61AE stay as they are.
 * WAITS: for the frames the animation takes.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxShowCommand34(u16 a)
{
    inc8(action_not_counted);
    (void)BattleGfxPlayCommandOnActor(W(HI(a), 0x29));
}

/*
 * @routine C1:B7EE BattleGfxShowRoulette
 * WHAT IT DOES: Shows command 33: the hand that picks a target by chance.
 * HOW: Starts it; the frame's sprite work does the rest.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxShowRoulette(u16 a)
{
    BattleGfxStartRoulette(a);
}

/*
 * @routine C1:B7F2 BattleGfxPlayAttackData
 * WHAT IT DOES: Plays one attack from its place in the table of attack data.
 * HOW: The actor steps out, the player is reset, the data is loaded, the attack is played
 * from start to end, and the player is reset again.
 * WAITS: for the frames the animation takes.
 * Entry: X the place, A's high byte is handed on. Exit: A's low byte is 1.
 */
u16 BattleGfxPlayAttackData(u16 a, u16 data)
{
    (void)BattleGfxReadyActor(a);
    BattleGfxResetAnimationState();
    wr16(display_scratch_8, data);
    BattleGfxOpenAnimation(0);
    a = BattleGfxPlayAttack();
    BattleGfxResetAnimationState();
    return W(HI(a), 1);
}

/*
 * @routine C1:B807 BattleGfxShowRow
 * WHAT IT DOES: Shows command 20: a member changes between the front and the back row.
 * HOW: Turns over the row's bit in his record and moves his figure two dots a frame for six
 * frames, in the pose of $61C0 = 4. The way he goes depends on the row, on him, and on the
 * side of the screen each member fights from ($201F). For an enemy one frame passes.
 * WAITS: seven frames.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxShowRow(u16 a)
{
    u16 record, way, step, x;
    u8 actor, row, frames, v;

    a = BattleGfxWhoActs(a);
    actor = rd8(display_scratch_1);
    if (actor & IS_ENEMY) {
        (void)BattleGfxFrameStep(W(HI(a), actor));
        return;
    }
    record = W(HI(a), actor << 5);
    v = rd8(battle_formation_kind) << 2;
    v += rd8(display_scratch_1);
    way = W(HI(a), v);
    row = rd8(member_row + record) ^ 1;
    wr8(member_row + record, row);
    if (row & 1) {
        wr8(display_scratch_1 + 1, 0);
        v = rd8(row_steps_back + way);
    } else {
        v = rd8(row_steps_front + way);
    }
    wr8(display_scratch_1, v);
    if (v & 0x80) {
        dec8(display_scratch_1 + 1);
    }
    wr8(member_asked_pose_row + record, 4);
    for (frames = 6; frames != 0; frames--) {
        step = rd16(display_scratch_1);
        (void)BattleGfxFrameStep(W(HI(a), frames));
        wr16(display_scratch_1, step);
        x = rd16(member_ground_x + record);
        x += rd16(display_scratch_1);
        wr16(member_ground_x + record, x);
        a = 0;
    }
    wr8(member_asked_pose_row + record, 0);
    (void)BattleGfxFrameStep(0);
}

/*
 * @routine C1:B87D BattleGfxStartAttackDataFar
 * WHAT IT DOES: Loads an attack's data and starts its animation, for bank C2.
 * HOW: Calls the routine that does it.
 * WAITS: for the frames loading takes.
 * Entry: $1E the data's place in the table. Exit: as C1:B881.
 */
u16 BattleGfxStartAttackDataFar(void)
{
    return BattleGfxStartAttackData();
}

/*
 * @routine C1:B881 BattleGfxStartAttackData
 * WHAT IT DOES: Loads an attack's data and starts its animation, without playing it on.
 * HOW: Clears $62C0, so that the entry's own target bits count.
 * WAITS: for the frames loading and the screen effect's start take.
 * Entry: $1E the data's place in the table. Exit: A as C1:AC68 leaves it.
 */
u16 BattleGfxStartAttackData(void)
{
    wr8(animation_on_actor, 0);
    (void)rd16(display_scratch_8);
    BattleGfxOpenAnimation(0);
    return BattleGfxStartAttack();
}

/*
 * @routine C1:B88D BattleGfxPlayCommandOnTargets
 * WHAT IT DOES: Plays one of the commands' own animations on the action's targets.
 * HOW: Its place in the attack data comes from the table at C2:B4BE.
 * WAITS: for the frames the animation takes.
 * Entry: A the animation's number. Exit: A is 0.
 */
u16 BattleGfxPlayCommandOnTargets(u16 number)
{
    u16 at = W(HI(number), LO(number) << 1);
    u16 struck = result_word(4);

    return BattleGfxPlayCommandData(rd16(command_attack_data + at), struck);
}

/*
 * @routine C1:B8A1 BattleGfxPlayCommandOnActor
 * WHAT IT DOES: Plays one of the commands' own animations, the kind shown on or by the
 * actor before the attack proper.
 * HOW: $62C0 says so to the player. While it plays, the entry's struck bits are the same
 * as its target bits. The place in the attack data comes from the table at C2:B4BE.
 * WAITS: for the frames the animation takes.
 * Entry: A the animation's number. Exit: A is 0.
 */
u16 BattleGfxPlayCommandOnActor(u16 number)
{
    u16 at, struck;

    inc8(animation_on_actor);
    at = W(HI(number), LO(number) << 1);
    struck = result_word(4);
    set_result_word(4, result_word(2));
    return BattleGfxPlayCommandData(rd16(command_attack_data + at), struck);
}

/*
 * @routine C1:B8BF BattleGfxPlayCommandData
 * WHAT IT DOES: Plays an animation from the attack data for a command, with the enemies'
 * state kept safe.
 * HOW: Notes how the enemies are shown, reads the targets, clears the actor's $61BB before
 * and after, and puts the entry's struck bits back.
 * WAITS: for the frames the animation takes.
 * Entry: X the data's place, and the struck bits to put back. Exit: A is 0.
 */
u16 BattleGfxPlayCommandData(u16 data, u16 struck)
{
    u16 a;

    a = BattleGfxKeepEnemyLooks();
    BattleGfxReadTargets();
    a = BattleGfxClearActorPose(a);
    (void)BattleGfxPlayAttackData(a, data);
    a = BattleGfxRestoreEnemyLooks();
    (void)BattleGfxClearActorPose(a);
    set_result_word(4, struck);
    wr8(animation_on_actor, 0);
    return 0;
}

/*
 * @routine C1:B8E2 BattleGfxShowLore
 * WHAT IT DOES: Shows command 12, a lore.
 * HOW: Unless the entry's flag $10 is set or an enemy acts (flag $80), the command's glow
 * comes first. If anybody is a target the lore is played like a spell.
 * WAITS: for the frames the animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowLore(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    if (!(result_byte(0) & 0x10) && !(result_byte(0) & 0x80)) {
        BattleGfxMotionAndHold(W(HI(a), 0x28));
    }
    if (BattleGfxAnyTargets().c) {
        (void)BattleGfxShowMagic();
    }
}

/*
 * @routine C1:B8FD BattleGfxShowSlot
 * WHAT IT DOES: Shows command 15, what the slot machine gave.
 * HOW: The glow at $0F6C comes first. Unless the entry's flag $80 is set, the attack is
 * played like a spell, the layers' maps are cleared and the member's action is counted.
 * WAITS: for the frames the animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowSlot(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    (void)BattleGfxPlayAttackData(a, ACTOR_GLOW);
    if (!(result_byte(0) & 0x80)) {
        (void)BattleGfxShowMagic();
        a = BattleGfxClearAnimationMaps();
        (void)BattleGfxMarkActorDone(a);
        (void)BattleGfxRestoreEnemyLooks();
    }
}

/*
 * @routine C1:B917 BattleGfxShowBlitz
 * WHAT IT DOES: Shows command 10, a blitz.
 * HOW: Command animation 4 first; then, if anybody is a target, the attack itself from the
 * run of attack data at $0516. The member's action is counted.
 * WAITS: for the frames the animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowBlitz(void)
{
    struct r_a16_c targets;
    u16 a = BattleGfxMakeFiguresReady();

    (void)BattleGfxPlayCommandOnActor(W(HI(a), 4));
    targets = BattleGfxAnyTargets();
    a = targets.a;
    if (targets.c) {
        wr16(display_scratch_8, FIST_SKILLS);
        BattleGfxOpenAnimation(W(HI(a), command_byte(2)));
        (void)BattleGfxPlayAttack();
        a = BattleGfxRestoreEnemyLooks();
    }
    a = BattleGfxMarkActorDone(a);
    (void)BattleGfxClearActorPose(a);
}

/*
 * @routine C1:B93E BattleGfxAnyTargets
 * WHAT IT DOES: Tells whether the action has any target in any of its sets.
 * HOW: All bits of the result entry's bytes 2 to 11 together.
 * WAITS: no.
 * Entry: nothing. Exit: the carry set if there is one; A those bits.
 */
struct r_a16_c BattleGfxAnyTargets(void)
{
    struct r_a16_c r;
    u16 at;
    u8 bits = 0;

    for (at = 2; at < 12; at++) {
        bits |= result_byte(at);
    }
    r.a = bits;
    r.c = bits != 0;
    return r;
}

/*
 * @routine C1:B952 BattleGfxShowCommand38
 * WHAT IT DOES: Shows command 38: command animation $0C or $0D on the actor.
 * HOW: The command's bytes 2 and 3 hold three numbers of four bits, which are put at $EBFB,
 * $EBFC and $EBFD for the animation; what is left in the command is the upper half of byte
 * 2, and $51 in byte 3. The first number being 15 picks $0D.
 * WAITS: for the frames the animation takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowCommand38(void)
{
    u16 a = BattleGfxMakeFiguresReady();
    u8 first;

    wr8(dice_faces, command_byte(2) & 0x0F);
    set_command_byte(2, command_byte(2) & 0xF0);
    wr8(dice_faces + 1, command_byte(3) >> 4);
    wr8(dice_faces + 2, command_byte(3) & 0x0F);
    set_command_byte(3, 0x51);
    first = rd8(dice_faces);
    (void)BattleGfxPlayCommandOnActor(W(HI(a), first == 0x0F ? 0x0D : 0x0C));
}

/*
 * @routine C1:B98A BattleGfxShowSwordSkill
 * WHAT IT DOES: Shows command 7, a sword skill.
 * HOW: Command animation 3 first, unless $60AE says that it is left out. If anybody is a
 * target the skill itself is played from the run of attack data at $04A6; a number with
 * bit 7 set has none.
 * WAITS: for the frames the animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowSwordSkill(void)
{
    u16 a = BattleGfxMakeFiguresReady();
    u8 left_out = rd8(animation_tiles_kept);
    struct r_a16_c hit;
    u8 skill;

    if (left_out == 0) {
        a = BattleGfxClearActorPose(W(HI(a), 0));
        BattleGfxMotionAndHold(W(HI(a), 3));
        hit = BattleGfxAnyTargets();
        if (!hit.c) {
            return;
        }
    } else {
        hit = BattleGfxAnyTargets();
        if (!hit.c) {
            return;
        }
        BattleGfxReadTargets();
    }
    a = BattleGfxReadyActor(hit.a);
    wr16(display_scratch_8, SWORD_SKILLS);
    skill = command_byte(2);
    if (skill & 0x80) {
        return;
    }
    BattleGfxOpenAnimation(W(HI(a), skill));
    (void)BattleGfxPlayAttack();
    (void)BattleGfxRestoreEnemyLooks();
}

/*
 * @routine C1:B9C2 BattleGfxShowThrow
 * WHAT IT DOES: Shows command 8, a thrown item.
 * HOW: The table at D1:0040 gives each item's looks. With bit 7 set the throw is changed
 * into a plain attack with that weapon; otherwise the lower half picks one of the command
 * animations from $14 on.
 * WAITS: for the frames the animation takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowThrow(void)
{
    u16 a = BattleGfxMakeFiguresReady();
    u8 item = command_byte(2) + 1;
    u8 looks = rd8(item_battle_looks + W(HI(a), item));

    if (looks & 0x80) {
        set_command_byte(2, 0);
        set_command_byte(3, item);
        (void)BattleGfxStrike();
        return;
    }
    BattleGfxMotionAndHold(W(HI(a), (looks & 0x0F) + 0x14));
}

/*
 * @routine C1:B9E5 BattleGfxShowSketch
 * WHAT IT DOES: Shows command 13, the sketching of an enemy.
 * HOW: Raises $ECBB, plays command animation $25 on the target and counts the member's
 * action.
 * WAITS: for the frames the animation takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowSketch(void)
{
    u16 a;

    inc8(extra_sounds_on);
    a = BattleGfxMakeFiguresReady();
    a = BattleGfxPlayCommandOnTargets(W(HI(a), 0x25));
    (void)BattleGfxMarkActorDone(a);
}

/*
 * @routine C1:B9F4 BattleGfxShowJump
 * WHAT IT DOES: Shows command 22, a jump: going up, or coming down with a weapon.
 * HOW: With the entry's flag $80 set it is animation 9, or 11 if nobody is struck. Without
 * it and with no target it is animation 10. Otherwise the member comes down with the first
 * of his two weapons that has flag $10; the upper half of the weapon's looks, from the
 * table at D1:0040, picks one of the animations from $2B on. Flag 2 is kept at $EC10.
 * WAITS: for the frames the animation takes.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxShowJump(u16 a)
{
    enum { JUMP_WEAPON = 0x10 };
    u16 hands;
    u8 flags, item, looks;

    flags = result_byte(0) & 2;
    wr8(jump_blows_to_come, flags);
    a = BattleGfxReadyActor(W(HI(a), flags));
    if (result_byte(0) & 0x80) {
        BattleGfxMotionAndHold(W(HI(a), any_target(4) ? 9 : 11));
        return;
    }
    if (!any_target(2)) {
        BattleGfxMotionAndHold(W(HI(a), 10));
        return;
    }
    hands = W(HI(a), rd8(member_hands_at + W(HI(a), result_byte(1))));
    if (rd8(right_hand_items + 1 + hands) & JUMP_WEAPON) {
        item = rd8(right_hand_items + hands) + 1;
    } else if (rd8(left_hand_items + 1 + hands) & JUMP_WEAPON) {
        item = rd8(left_hand_items + hands) + 1;
    } else {
        item = 0xFF;
    }
    looks = rd8(item_battle_looks + W(HI(a), item)) & 0x7F;
    BattleGfxMotionAndHold(W(HI(a), (looks >> 4) + 0x2B));
}
