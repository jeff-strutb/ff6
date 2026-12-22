/* How the battle commands look: the motion of who acts and the animation that goes with it,
   one routine for each command. */
#include "ff6.h"

/*
 * Two records tell these routines what happened. The display command, four bytes at the
 * pointer in $76, says which battle command it was (its second byte) and with what (its
 * third and fourth). The act record, sixteen bytes at the pointer in $78, says who acts
 * on whom: byte 0 flags, byte 1 who acts, bytes 2 and 3 the members and the enemies
 * aimed at, 4 and 5 those that are hit.
 */
enum {
    ACT_NO_MOTION = 0x80,     /* act flags: the command's own motion is left out */
    ACT_NO_CALL = 0x40,       /* the same for command $25 */
    ACT_NO_CAST = 0x10        /* the same for the commands that end in magic */
};

/* Single animations, as offsets into the 14 byte records at D0:7FB2. */
enum {
    RECORD_READY = 0x0F6C,
    RECORD_TOOLS = 0x11F0,
    RECORD_STEAL_NOTHING = 0x1626
};

static u8 command_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

static u8 act_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + i);
}

/*
 * @routine C1:BA5C BattleGfxCommand24
 * WHAT IT DOES: Shows battle command $24. An act without a target is given to the party
 * member that is character 13.
 * HOW: If the act record aims at nobody, looks through the four members for the number
 * 13 at $2EC6, 32 bytes apart, and writes his place into the record as who acts; without
 * him nothing is shown. Then motion $36, unless the ready animation was all there was.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommand24(void)
{
    enum { CHARACTER_13 = 0x0D, MEMBERS_END = 0x80 };
    struct r_a16_c r;
    u8 member;
    u8 record;

    (void)BattleGfxMakeFiguresReady();
    r = BattleGfxAnyTargets();
    if (!r.c) {
        member = 0;
        record = 0;
        while (rd8(member_character + record) != CHARACTER_13) {
            member++;
            record += 0x20;
            if (record == MEMBERS_END) {
                return;
            }
        }
        wr8(AT(0x7E, rd16(display_action_pointer)) + 1, member);
    }
    r = BattleGfxHasTarget();
    if (r.c) {
        (void)BattleGfxPlayCommandOnActor(W(HI(r.a), 0x36));
    }
}

/*
 * @routine C1:BA8B BattleGfxCommand23
 * WHAT IT DOES: Shows battle command $23: motion $35, if there is a target.
 * HOW: The figures are made ready, then the motion is played.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommand23(void)
{
    struct r_a16_c r;

    (void)BattleGfxMakeFiguresReady();
    r = BattleGfxHasTarget();
    if (r.c) {
        BattleGfxMotionAndHold(W(HI(r.a), 0x35));
    }
}

/*
 * @routine C1:BA99 BattleGfxCommandPossess
 * WHAT IT DOES: Shows Possess: motion $34, if there is a target.
 * HOW: The motion routine that leaves the act record as it is.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandPossess(void)
{
    struct r_a16_c r = BattleGfxHasTarget();

    if (r.c) {
        (void)BattleGfxMarkActorDone(BattleGfxPlayCommandOnTargets(W(HI(r.a), 0x34)));
    }
}

/*
 * @routine C1:BAA7 BattleGfxCommandRunic
 * WHAT IT DOES: Shows Runic: motion 5, unless the act record says to leave it out.
 * HOW: Bit 7 of the record's flags leaves it out.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandRunic(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    if ((act_byte(0) & ACT_NO_MOTION) == 0) {
        BattleGfxMotionAndHold(W(HI(a), 0x05));
    }
}

/*
 * @routine C1:BAB4 BattleGfxCommand25
 * WHAT IT DOES: Shows battle command $25: motion $37, unless the act record says to leave
 * it out.
 * HOW: Here it is bit 6 of the record's flags that leaves it out.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommand25(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    if ((act_byte(0) & ACT_NO_CALL) == 0) {
        BattleGfxMotionAndHold(W(HI(a), 0x37));
    }
}

/*
 * @routine C1:BB07 BattleGfxCommand20
 * WHAT IT DOES: Shows battle command $20: motion $38.
 * HOW: The figures are made ready, then the motion is played.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommand20(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    BattleGfxMotionAndHold(W(HI(a), 0x38));
}

/*
 * @routine C1:BB0F BattleGfxCommandDance
 * WHAT IT DOES: Shows Dance: the battle background turns into the dance's own, then the
 * dance goes on like Rage.
 * HOW: Byte 3 of the display command is the new background, $FF for none. A background
 * that has a mark in the list at C2:E462 stays.
 * WAITS: for the frames the change and the motion take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandDance(void)
{
    enum { KEEP_BACKGROUND = 0xFF };
    u16 a = BattleGfxMakeFiguresReady();
    u16 shown = W(HI(a), rd8(battle_background_shown));
    u8 background;

    if (rd8(background_kept_by_dance + shown) == 0) {
        background = command_byte(3);
        if (background != KEEP_BACKGROUND) {
            (void)BattleGfxChangeBackground(background);
        }
    }
    BattleGfxCommandRage();
}

/*
 * @routine C1:BB28 BattleGfxCommandRage
 * WHAT IT DOES: Shows Rage, and the second half of Dance: motion 6, then the attack that
 * came of it.
 * HOW: Bits 4 and 7 of the act record's flags each leave the motion out. The attack is
 * shown as magic if there is a target. Raises $ECBB, which the animation commands for
 * sound ask for.
 * WAITS: for the frames the motion and the animation take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandRage(void)
{
    u16 a;

    (void)inc8(extra_sounds_on);
    a = BattleGfxMakeFiguresReady();
    if ((act_byte(0) & ACT_NO_CAST) == 0) {
        if ((act_byte(0) & ACT_NO_MOTION) == 0) {
            BattleGfxMotionAndHold(W(HI(a), 0x06));
        }
    }
    if (BattleGfxAnyTargets().c) {
        (void)BattleGfxShowMagic();
    }
}

/*
 * @routine C1:BB46 BattleGfxCommandShock
 * WHAT IT DOES: Shows Shock: motion 7, if there is a target.
 * HOW: The figures are made ready by the target check itself.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandShock(void)
{
    struct r_a16_c r = BattleGfxHasTarget();

    if (r.c) {
        BattleGfxMotionAndHold(W(HI(r.a), 0x07));
    }
}

/*
 * @routine C1:BB51 BattleGfxCommandControl
 * WHAT IT DOES: Shows Control: motion $39, if there is a target.
 * HOW: The motion routine that leaves the act record as it is.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandControl(void)
{
    struct r_a16_c r = BattleGfxHasTarget();

    if (r.c) {
        (void)BattleGfxMarkActorDone(BattleGfxPlayCommandOnTargets(W(HI(r.a), 0x39)));
    }
}

/*
 * @routine C1:BB5F BattleGfxCommandHealth
 * WHAT IT DOES: Shows Health: the ready animation, then motion $27, if there is a target.
 * HOW: Without a target the check has shown the ready animation already.
 * WAITS: for the frames the animation and the motion take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandHealth(void)
{
    u16 a;

    if (!BattleGfxHasTarget().c) {
        return;
    }
    a = BattleGfxMakeFiguresReady();
    a = BattleGfxPlayAttackData(a, RECORD_READY);
    BattleGfxMotionAndHold(W(HI(a), 0x27));
}

/*
 * @routine C1:BB73 BattleGfxCommandLeap
 * WHAT IT DOES: Shows Leap: motion $26, if there is a target.
 * HOW: The motion routine that leaves the act record as it is.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandLeap(void)
{
    struct r_a16_c r;

    (void)BattleGfxMakeFiguresReady();
    r = BattleGfxHasTarget();
    if (r.c) {
        (void)BattleGfxMarkActorDone(BattleGfxPlayCommandOnTargets(W(HI(r.a), 0x26)));
    }
}

/*
 * @routine C1:BB84 BattleGfxCommandSteal
 * WHAT IT DOES: Shows Steal: motion 2 at the target, or an animation of its own if there
 * is none.
 * HOW: Bit 7 of the act record's flags, or no target, picks the animation at offset
 * $1626 of the records.
 * WAITS: for the frames the motion or the animation takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandSteal(void)
{
    struct r_a16_c r;
    u16 a;

    (void)BattleGfxMakeFiguresReady();
    if ((act_byte(0) & ACT_NO_MOTION) == 0) {
        r = BattleGfxHasTarget();
        if (r.c) {
            (void)BattleGfxPlayCommandOnActor(W(HI(r.a), 0x02));
            (void)BattleGfxMakeFiguresReady();
            return;
        }
    }
    a = BattleGfxMakeFiguresReady();
    (void)BattleGfxPlayAttackData(a, RECORD_STEAL_NOTHING);
}

/*
 * @routine C1:BBA2 BattleGfxCommandCapture
 * WHAT IT DOES: Shows Capture: motion $0E to the target, the strike with the weapon, and
 * motion $0F back.
 * HOW: Counts up the member's mark at $61AE meanwhile, unless $62A4 forbids it: he stands
 * out of his row between the parts. It is 0 afterwards.
 * WAITS: for the frames the motions and the strike take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandCapture(void)
{
    struct r_a16_c r;
    u16 a;
    u16 member;

    (void)BattleGfxMakeFiguresReady();
    if ((act_byte(0) & ACT_NO_MOTION) != 0) {
        return;
    }
    r = BattleGfxHasTarget();
    if (!r.c) {
        return;
    }
    a = BattleGfxWhoActs(r.a);
    member = W(HI(a), rd8(display_scratch_1) & 3);
    if (rd8(action_not_counted) == 0) {
        (void)inc8(member_stepped_out + member);
    }
    (void)BattleGfxPlayCommandOnActor(W(HI(a), 0x0E));
    a = BattleGfxStrike();
    (void)BattleGfxPlayCommandOnActor(W(HI(a), 0x0F));
    if (rd8(action_not_counted) == 0) {
        wr8(member_stepped_out + member, 0);
    }
    (void)BattleGfxMakeFiguresReady();
}

/*
 * @routine C1:BBD9 BattleGfxCommandRevert
 * WHAT IT DOES: Shows Revert: motion 1.
 * HOW: The figures are made ready, then the motion is played.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandRevert(void)
{
    u16 a = BattleGfxMakeFiguresReady();

    BattleGfxMotionAndHold(W(HI(a), 0x01));
}

/*
 * @routine C1:BBDE BattleGfxMotionAndHold
 * WHAT IT DOES: Plays a motion and marks the member who acts as out of his row, so that he
 * is brought back later.
 * HOW: The motion routine that also copies bytes 2 and 3 of the act record over its bytes
 * 4 and 5, then the mark at $61AE.
 * WAITS: for the frames the motion takes.
 * Entry: the motion's number, the high byte 0. Exit: nothing.
 */
void BattleGfxMotionAndHold(u16 motion)
{
    (void)BattleGfxMarkActorDone(BattleGfxPlayCommandOnActor(motion));
}

/*
 * @routine C1:BBE4 BattleGfxCommandMorph
 * WHAT IT DOES: Shows Morph: motion 0.
 * HOW: The figures are made ready, then the motion is played.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandMorph(void)
{
    (void)BattleGfxMakeFiguresReady();
    BattleGfxMotionAndHold(0);
}

/*
 * @routine C1:BBEA BattleGfxCommandGpRain
 * WHAT IT DOES: Shows GP Rain: motion $24, if there is a target.
 * HOW: The figures are made ready by the target check itself.
 * WAITS: for the frames the motion takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandGpRain(void)
{
    struct r_a16_c r = BattleGfxHasTarget();

    if (r.c) {
        BattleGfxMotionAndHold(W(HI(r.a), 0x24));
    }
}

/*
 * @routine C1:BBF4 BattleGfxHasTarget
 * WHAT IT DOES: Says whether the command has anything to show at a target. If it has none,
 * who acts still gets ready before nothing happens.
 * HOW: Bytes 2 to 11 of the act record are all 0 when there is no target. Then the
 * figures are made ready and the ready animation is played, unless bit 7 of the flags
 * leaves it out; with that bit the answer is yes all the same.
 * WAITS: for the frames of the ready animation if it is played.
 * Entry: nothing. Exit: carry set if the command's motion is to be shown.
 */
struct r_a16_c BattleGfxHasTarget(void)
{
    struct r_a16_c r = BattleGfxAnyTargets();
    u8 flags;

    if (r.c) {
        return r;
    }
    r.a = BattleGfxMakeFiguresReady();
    flags = act_byte(0);
    r.a = W(HI(r.a), flags);
    if ((flags & ACT_NO_MOTION) != 0) {
        r.c = true;
        return r;
    }
    r.a = BattleGfxPlayAttackData(r.a, RECORD_READY);
    (void)BattleGfxMarkActorDone(r.a);
    r.a = BattleGfxRestoreEnemyLooks();
    r.c = false;
    return r;
}

/*
 * @routine C1:BC10 BattleGfxCommandTools
 * WHAT IT DOES: Shows Tools: the animation of the tool that was used, if there is a target.
 * HOW: Byte 2 of the display command is the tool, counted from the first; their
 * animations start at offset $11F0 of the records.
 * WAITS: for the frames the animation takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandTools(void)
{
    u16 a;

    (void)BattleGfxMakeFiguresReady();
    if (!BattleGfxHasTarget().c) {
        return;
    }
    a = BattleGfxMakeFiguresReady();
    wr16(display_scratch_8, RECORD_TOOLS);
    BattleGfxOpenAnimation(W(HI(a), command_byte(2)));
    (void)BattleGfxPlayAttack();
    a = BattleGfxRestoreEnemyLooks();
    (void)BattleGfxMarkActorDone(a);
}

/*
 * @routine C1:BC32 BattleGfxMakeFiguresReady
 * WHAT IT DOES: Gets the figures ready for an act: the enemies' attributes put aside, who
 * is aimed at noted, and who acts turned towards them.
 * HOW: Four steps, each a routine of its own.
 * WAITS: for a few frames if an enemy flashes before it acts.
 * Entry: nothing. Exit: A as the last step leaves it, its high byte 0.
 */
u16 BattleGfxMakeFiguresReady(void)
{
    u16 a = BattleGfxKeepEnemyLooks();

    BattleGfxReadTargets();
    a = BattleGfxClearActorPose(a);
    return BattleGfxReadyActor(a);
}

/*
 * @routine C1:BC3E BattleGfxCommandItem
 * WHAT IT DOES: Shows Item: the ready animation, then the item's own if there is a target.
 * HOW: Byte 2 of the display command is the item. The words at D1:0000 are the offsets
 * of the animation records for items $E0 on, $FF $FF for none; an item below $E0 takes
 * the entry $E0 itself.
 * WAITS: for the frames the animations take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandItem(void)
{
    enum { FIRST_USED_ITEM = 0xE0, NO_ANIMATION = 0xFFFF };
    u16 a = BattleGfxMakeFiguresReady();
    u8 flags = act_byte(0);
    struct r_a16_c r;
    u16 entry;
    u16 record;
    u8 item;

    if ((flags & ACT_NO_MOTION) == 0) {
        a = BattleGfxPlayAttackData(W(HI(a), flags), RECORD_READY);
        (void)BattleGfxMarkActorDone(a);
    }
    r = BattleGfxAnyTargets();
    if (r.c) {
        item = command_byte(2);
        item = item >= FIRST_USED_ITEM ? (u8)(item - FIRST_USED_ITEM) : FIRST_USED_ITEM;
        entry = (u16)(W(HI(r.a), item) << 1);
        record = rd16(item_animations + entry);
        if (record != NO_ANIMATION) {
            BattleGfxResetAnimationState();
            wr16(display_scratch_8, record);
            BattleGfxOpenAnimation(0);
            (void)BattleGfxPlayAttack();
        }
    }
    (void)BattleGfxRestoreEnemyLooks();
}

/*
 * @routine C1:BC85 BattleGfxCommandUnseen
 * WHAT IT DOES: The battle commands with nothing of their own to show: Mimic, Defend, $1E
 * and $1F.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCommandUnseen(void)
{
}
