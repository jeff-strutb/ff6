/* Battle animation scripts: reading on, jumping and waiting. */
#include "ff6.h"

/*
 * An animation runs in slots of 16 bytes; $7AF6 is the offset of the one at work. The
 * three bytes at $5B point into its script. A byte below $80 is a picture to show, one
 * from $80 on a command. The loop that reads the script steps over one more byte after
 * each command, so a command leaves the pointer on its own last byte.
 */

/* Goes on where entry number `entry` of the list of addresses at `list` says. */
static void jump_by_list(u16 list, u16 entry)
{
    u16 skip = (u16)(entry << 1);

    wr16(display_scratch_10, skip);
    wr16(anim_script_at, (u16)(list + skip));
    wr16(anim_script_at, (u16)(rd16(rd24(anim_script_at)) - 1));
}

/*
 * @routine C1:CB45 BattleGfxAnimSkipUnlessFlagged
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's
 * flag at $6F88 is set.
 * HOW: Far call to the routine in the next bank; the parameter is the stretch's length.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimSkipUnlessFlagged(u16 acc)
{
    return BattleGfxSkipIfAsDrawn(acc);
}

/*
 * @routine C1:CFC3 BattleGfxAnimSkipOne
 * WHAT IT DOES: Steps the script over one byte, the parameter a command has used.
 * HOW: Adds one to the low 16 bits of the pointer at $5B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; A is left alone.
 */
void BattleGfxAnimSkipOne(void)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
}

/*
 * @routine C1:D0DD BattleGfxAnimWaitForColumn
 * WHAT IT DOES: Script command: holds the script until the picture of slot $50 stands
 * over the column this slot started from.
 * HOW: Columns are counted in eights of a pixel. The start column at $6F7E and its
 * mirror image both count as reached; the other slot's place is taken eight to the
 * left, but not in a formation of kind 2. While it is not there, or is off the screen,
 * the script goes back three bytes, to the picture before this command, which is so
 * shown once more.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: acc: high byte 0. Exit: what was compared last.
 */
u16 BattleGfxAnimWaitForColumn(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 column = rd8(slot_start_x + slot) >> 3;
    u8 mirrored = (u8)(0 - rd8(slot_start_x + slot)) >> 3;
    bool kind_two;
    u8 left_by;
    u8 high;
    u8 seen;

    wr8(display_scratch_1, column);
    wr8(display_scratch_2, mirrored);
    kind_two = (rd8(battle_formation_kind) & 3) == 2;
    left_by = kind_two ? 0 : 8;
    high = kind_two ? 0 : HI(acc);
    wr8(display_scratch_3, left_by);

    seen = rd8(slot_80_x + 1) & 1;
    if (seen == 0) {
        seen = (u8)(rd8(slot_80_x) - left_by) >> 3;
        if (seen == column || seen == mirrored) {
            return W(high, seen);
        }
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) - 3));
    return W(high, seen);
}

/*
 * @routine C1:D33B BattleGfxAnimJumpByFacing
 * WHAT IT DOES: Script command: jumps to one of two places, by which way the animation
 * faces.
 * HOW: Two addresses follow the command: the first is for $6F87 at 0, the second for
 * anything else.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimJumpByFacing(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 entry = rd8(slot_facing + slot) != 0 ? W(HI(acc), 1) : 0;

    jump_by_list((u16)(rd16(anim_script_at) + 1), entry);
    return 0;
}

/*
 * @routine C1:D402 BattleGfxAnimFormationKind
 * WHAT IT DOES: Tells what kind of formation the slot's owner is in, 0 to 2.
 * HOW: It is the battle's own kind at $201F, but for kind 3, where the party stands on
 * two sides: there the third and fourth members count as kind 1, everybody else,
 * enemies too, as kind 2.
 * WAITS: no.
 * Entry: nothing. Exit: the kind.
 */
u8 BattleGfxAnimFormationKind(void)
{
    enum { TWO_SIDES = 3, ENEMY = 0x80 };
    u16 slot = rd16(animation_slot);
    u8 kind = rd8(battle_formation_kind) & 3;
    u8 owner;

    if (kind != TWO_SIDES) {
        return kind;
    }
    owner = rd8(slot_owner + slot);
    if ((owner & ENEMY) != 0 || owner < 2) {
        return 2;
    }
    return 1;
}

/*
 * @routine C1:D420 BattleGfxAnimJumpByFormation
 * WHAT IT DOES: Script command: jumps to one of three places, by the formation the
 * slot's owner is in.
 * HOW: Three addresses follow the command, for kinds 0, 1 and 2.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimJumpByFormation(u16 acc)
{
    u8 kind = BattleGfxAnimFormationKind();

    jump_by_list((u16)(rd16(anim_script_at) + 1), W(HI(acc), kind));
    return 0;
}

/*
 * @routine C1:D9D4 BattleGfxAnimRunCommand
 * WHAT IT DOES: Carries out one script command, a byte from $80 on.
 * HOW: The low seven bits pick the routine from a table; the script is moved on to the
 * byte after the command first.
 * WAITS: as the command does.
 * Entry: acc: the command, high byte 0; slot: the slot at work, kept in $7AF6.
 * Exit: A and X as the command leaves them, X being the slot again.
 */
struct r_a16_x16 BattleGfxAnimRunCommand(u16 acc, u16 slot)
{
    u16 index = W(HI(acc), (acc & 0x7F) << 1);

    wr16(animation_slot, slot);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    return BattleGfxAnimCommandTable(index, index);
}

/*
 * @routine C1:DB20 BattleGfxAnimJump
 * WHAT IT DOES: Script command: goes on at the address that follows it.
 * HOW: The pointer is set one byte short, for the loop's own step.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJump(void)
{
    u16 slot = rd16(animation_slot);

    wr16(anim_script_at, (u16)(rd16(rd24(anim_script_at)) - 1));
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:DB2E BattleGfxAnimJumpBySide
 * WHAT IT DOES: Script command: jumps to one of two places by the flag at $64BA.
 * HOW: Two addresses follow: the first is for 0, the second for anything else.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJumpBySide(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 entry = rd8(party_in_armour) != 0;

    jump_by_list(rd16(anim_script_at), W(HI(acc), entry));
    return (struct r_a16_x16){ 0, slot };
}

/*
 * @routine C1:DB4D BattleGfxAnimWaitForLine
 * WHAT IT DOES: Script command: waits until the screen is drawn down to a line, so that
 * what the script does next shows below it.
 * HOW: The parameter is the line. The counter is latched and read, low byte only, until
 * it is there. The US version first waits for the vertical blank to be over and then
 * for the end of a horizontal one.
 * WAITS: for the end of the vertical blank and of one horizontal blank (US), then for
 * the line.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimWaitForLine(void)
{
    enum { IN_VBLANK = 0x80, IN_HBLANK = 0x40 };
    u8 line;

#if !JP
    while ((rd8(HVBJOY) & IN_VBLANK) != 0) {
    }
    while ((rd8(HVBJOY) & IN_HBLANK) == 0) {
    }
    while ((rd8(HVBJOY) & IN_HBLANK) != 0) {
    }
#endif
    do {
        (void)rd8(STAT78); /* the next read of the counter is its low byte */
        (void)rd8(SLHV);
        line = rd8(OPVCT);
    } while (line < rd8(rd24(anim_script_at)));
    return rd16(animation_slot);
}

/*
 * @routine C1:DB77 BattleGfxAnimJumpByOwner
 * WHAT IT DOES: Script command: jumps by who the slot belongs to.
 * HOW: Five addresses follow: one for each party member and one for the enemies.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJumpByOwner(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u16 left = BattleGfxAnimJumpByBattler(W(HI(acc), owner), (owner & 0x80) != 0);

    return (struct r_a16_x16){ left, slot };
}

/*
 * @routine C1:DB7F BattleGfxAnimJumpByTarget
 * WHAT IT DOES: Script command: jumps by whom the slot is aimed at.
 * HOW: Five addresses follow: one for each party member and one for the enemies.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimJumpByTarget(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u16 left = BattleGfxAnimJumpByBattler(W(HI(acc), target), (target & 0x80) != 0);

    return (struct r_a16_x16){ left, slot };
}

/*
 * @routine C1:DB85 BattleGfxAnimJumpByBattler
 * WHAT IT DOES: Goes on where the script's list says for one battler.
 * HOW: Entries 0 to 3 are the party's, entry 4 is for every enemy.
 * WAITS: no.
 * Entry: battler: its number, high byte 0; enemy: whether that has its top bit set.
 * Exit: 0.
 */
u16 BattleGfxAnimJumpByBattler(u16 battler, bool enemy)
{
    u8 entry = enemy ? 4 : battler & 3;

    jump_by_list(rd16(anim_script_at), W(HI(battler), entry));
    return 0;
}
