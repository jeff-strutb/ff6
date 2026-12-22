/* Battle animations: moving a figure itself step by step. */
#include "ff6.h"

/*
 * Steps are written as for a slot's pictures: a direction in the top three bits, the
 * distance less one in the low five. Here a party member or an enemy moves, and with him
 * the place the slot starts from ($6F7E, $6F80) or, when its target is the one that moves,
 * the place it is bound for, four bytes on. $64DC holds that 0 or 4.
 *
 * A member is moved by two of the shifts in his record of 32 bytes, $61D4 across and $61C7
 * down; an enemy by his place, $80C3 across and $80CF down, two bytes for each.
 */
enum { ENEMY = 0x80, FIRST_ENEMY = 4, DIRECTION = 0xE0, DISTANCE = 0x1F };

static u8 script_byte(void)
{
    return rd8(rd24(anim_script_at));
}

/* Changes a word in memory by the distance at $10. */
static void add_distance(u32 place)
{
    u16 value = rd16(place);

    wr16(place, (u16)(value + rd16(display_scratch_1)));
}

static void take_distance(u32 place)
{
    u16 value = rd16(place);

    wr16(place, (u16)(value - rd16(display_scratch_1)));
}

/* Takes the script's step apart. Returns the distance. */
static u8 load_step(void)
{
    u8 step = script_byte();
    u8 distance = (step & DISTANCE) + 1;

    wr8(display_scratch_2, step);
    wr8(display_scratch_1, distance);
    wr8(display_scratch_1 + 1, 0);
    return distance;
}

/* Which of the slot's two places goes along: an offset to add to $6F7E. */
static u16 slot_end(void)
{
    u16 slot = rd16(animation_slot);

    return (u16)(slot + rd16(step_end_offset));
}

/*
 * @routine C1:F489 BattleGfxAnimStepTarget
 * WHAT IT DOES: Script command: moves the figure the slot is aimed at a step.
 * HOW: The place the slot is bound for goes along.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepTarget(u16 acc)
{
    u16 slot;
    u8 target;

    (void)load_step();
    wr8(step_end_offset, 4);
    wr8(step_end_offset + 1, 0);
    slot = rd16(animation_slot);
    target = rd8(slot_target + slot);
    return BattleGfxAnimBattlerTakesStep(W(HI(acc), target), slot, (target & ENEMY) != 0);
}

/*
 * @routine C1:F4A4 BattleGfxAnimStepOwner
 * WHAT IT DOES: Script command: moves the figure the slot belongs to a step.
 * HOW: Takes the parameter apart into $12 and $10 and runs on.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepOwner(u16 acc)
{
    return BattleGfxAnimOwnerTakesStep(W(HI(acc), load_step()));
}

/*
 * @routine C1:F4AF BattleGfxAnimOwnerTakesStep
 * WHAT IT DOES: Moves the figure the slot belongs to by the step at $12.
 * HOW: The place the slot starts from goes along.
 * WAITS: no.
 * Entry: acc: high byte 0; the direction at $12, the distance at $10. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimOwnerTakesStep(u16 acc)
{
    u16 slot;
    u8 owner;

    wr8(step_end_offset, 0);
    wr8(step_end_offset + 1, 0);
    slot = rd16(animation_slot);
    owner = rd8(slot_owner + slot);
    return BattleGfxAnimBattlerTakesStep(W(HI(acc), owner), slot, (owner & ENEMY) != 0);
}

/*
 * @routine C1:F4BB BattleGfxAnimBattlerTakesStep
 * WHAT IT DOES: Moves a member or an enemy by the step at $12.
 * HOW: The direction picks one of eight routines out of four tables: for members and for
 * enemies, each for the slot's pictures as drawn and mirrored.
 * WAITS: no.
 * Entry: figure: his number, high byte 0; slot: the slot; enemy: whether the number has
 * its top bit set. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimBattlerTakesStep(u16 figure, u16 slot, bool enemy)
{
    u8 high = HI(figure);
    u16 record;
    u16 index;
    u16 acc;
    u8 mirrored;

    if (!enemy) {
        record = W(high, LO(figure) << 5);
    } else {
        record = W(high, ((LO(figure) & 0x7F) - FIRST_ENEMY) << 1);
    }
    mirrored = rd8(slot_facing + slot);
    index = W(high, (rd8(display_scratch_2) & DIRECTION) >> 4);
    if (!enemy) {
        acc = mirrored != 0 ? BattleGfxAnimMemberMirrorTable(index, record) : BattleGfxAnimMemberStepTable(index, record);
    } else {
        acc = mirrored != 0 ? BattleGfxAnimEnemyMirrorTable(index, record) : BattleGfxAnimEnemyStepTable(index, record);
    }
    return (struct r_a16_x16){ acc, rd16(animation_slot) };
}

/*
 * @routine C1:F554 BattleGfxAnimEnemyDownLeft
 * WHAT IT DOES: Moves an enemy down and to the left.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyDownLeft(u16 enemy)
{
    take_distance(enemy_left_x + enemy);
    add_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndDownLeft();
}

/*
 * @routine C1:F568 BattleGfxAnimEndDownLeft
 * WHAT IT DOES: Moves the slot's starting place or goal down and to the left.
 * HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndDownLeft(void)
{
    u16 end = slot_end();

    take_distance(slot_start_x + end);
    add_distance(slot_start_y + end);
    return 0;
}

/*
 * @routine C1:F586 BattleGfxAnimEnemyDown
 * WHAT IT DOES: Moves an enemy down.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyDown(u16 enemy)
{
    add_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndDown();
}

/*
 * @routine C1:F591 BattleGfxAnimEndDown
 * WHAT IT DOES: Moves the slot's starting place or goal down.
 * HOW: Changes the word at $6F80, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndDown(void)
{
    add_distance(slot_start_y + slot_end());
    return 0;
}

/*
 * @routine C1:F5A6 BattleGfxAnimEnemyDownRight
 * WHAT IT DOES: Moves an enemy down and to the right.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyDownRight(u16 enemy)
{
    add_distance(enemy_left_x + enemy);
    add_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndDownRight();
}

/*
 * @routine C1:F5BA BattleGfxAnimEndDownRight
 * WHAT IT DOES: Moves the slot's starting place or goal down and to the right.
 * HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndDownRight(void)
{
    u16 end = slot_end();

    add_distance(slot_start_x + end);
    add_distance(slot_start_y + end);
    return 0;
}

/*
 * @routine C1:F5D8 BattleGfxAnimEnemyLeft
 * WHAT IT DOES: Moves an enemy to the left.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyLeft(u16 enemy)
{
    take_distance(enemy_left_x + enemy);
    return BattleGfxAnimEndLeft();
}

/*
 * @routine C1:F5E3 BattleGfxAnimEndLeft
 * WHAT IT DOES: Moves the slot's starting place or goal to the left.
 * HOW: Changes the word at $6F7E, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndLeft(void)
{
    take_distance(slot_start_x + slot_end());
    return 0;
}

/*
 * @routine C1:F5F8 BattleGfxAnimEnemyRight
 * WHAT IT DOES: Moves an enemy to the right.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyRight(u16 enemy)
{
    add_distance(enemy_left_x + enemy);
    return BattleGfxAnimEndRight();
}

/*
 * @routine C1:F603 BattleGfxAnimEndRight
 * WHAT IT DOES: Moves the slot's starting place or goal to the right.
 * HOW: Changes the word at $6F7E, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndRight(void)
{
    add_distance(slot_start_x + slot_end());
    return 0;
}

/*
 * @routine C1:F618 BattleGfxAnimEnemyUpLeft
 * WHAT IT DOES: Moves an enemy up and to the left.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyUpLeft(u16 enemy)
{
    take_distance(enemy_left_x + enemy);
    take_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndUpLeft();
}

/*
 * @routine C1:F62C BattleGfxAnimEndUpLeft
 * WHAT IT DOES: Moves the slot's starting place or goal up and to the left.
 * HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndUpLeft(void)
{
    u16 end = slot_end();

    take_distance(slot_start_x + end);
    take_distance(slot_start_y + end);
    return 0;
}

/*
 * @routine C1:F64A BattleGfxAnimEnemyUp
 * WHAT IT DOES: Moves an enemy up.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyUp(u16 enemy)
{
    take_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndUp();
}

/*
 * @routine C1:F655 BattleGfxAnimEndUp
 * WHAT IT DOES: Moves the slot's starting place or goal up.
 * HOW: Changes the word at $6F80, or four bytes on, by the word at $10.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndUp(void)
{
    take_distance(slot_start_y + slot_end());
    return 0;
}

/*
 * @routine C1:F66A BattleGfxAnimEnemyUpRight
 * WHAT IT DOES: Moves an enemy up and to the right.
 * HOW: Changes his place by the word at $10 and runs on to the slot's.
 * WAITS: no.
 * Entry: enemy: twice his number; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimEnemyUpRight(u16 enemy)
{
    add_distance(enemy_left_x + enemy);
    take_distance(enemy_top_y + enemy);
    return BattleGfxAnimEndUpRight();
}

/*
 * @routine C1:F67E BattleGfxAnimEndUpRight
 * WHAT IT DOES: Should move the slot's starting place or goal up and to the right, but
 * moves it down and to the right.
 * HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10. An
 * original bug: the second is added where the figure's own place is lessened, so the
 * slot's place parts from the figure by twice the distance.
 * WAITS: no.
 * Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
 */
u16 BattleGfxAnimEndUpRight(void)
{
    u16 end = slot_end();

    add_distance(slot_start_x + end);
    add_distance(slot_start_y + end);
    return 0;
}

/*
 * @routine C1:F69C BattleGfxAnimMemberDownLeft
 * WHAT IT DOES: Moves a party member down and to the left.
 * HOW: Changes his shifts by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberDownLeft(u16 record)
{
    take_distance(member_shift_x_b + record);
    add_distance(member_leap_y + record);
    return BattleGfxAnimEndDownLeft();
}

/*
 * @routine C1:F6B3 BattleGfxAnimMemberDown
 * WHAT IT DOES: Moves a party member down.
 * HOW: Changes his shift by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberDown(u16 record)
{
    add_distance(member_leap_y + record);
    return BattleGfxAnimEndDown();
}

/*
 * @routine C1:F6C1 BattleGfxAnimMemberDownRight
 * WHAT IT DOES: Moves a party member down and to the right.
 * HOW: Changes his shifts by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberDownRight(u16 record)
{
    add_distance(member_shift_x_b + record);
    add_distance(member_leap_y + record);
    return BattleGfxAnimEndDownRight();
}

/*
 * @routine C1:F6D8 BattleGfxAnimMemberLeft
 * WHAT IT DOES: Moves a party member to the left.
 * HOW: Changes his shift by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberLeft(u16 record)
{
    take_distance(member_shift_x_b + record);
    return BattleGfxAnimEndLeft();
}

/*
 * @routine C1:F6E6 BattleGfxAnimMemberRight
 * WHAT IT DOES: Moves a party member to the right.
 * HOW: Changes his shift by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberRight(u16 record)
{
    add_distance(member_shift_x_b + record);
    return BattleGfxAnimEndRight();
}

/*
 * @routine C1:F6F4 BattleGfxAnimMemberUpLeft
 * WHAT IT DOES: Moves a party member up and to the left.
 * HOW: Changes his shifts by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberUpLeft(u16 record)
{
    take_distance(member_shift_x_b + record);
    take_distance(member_leap_y + record);
    return BattleGfxAnimEndUpLeft();
}

/*
 * @routine C1:F70B BattleGfxAnimMemberUp
 * WHAT IT DOES: Moves a party member up.
 * HOW: Changes his shift by the word at $10, then the slot's place.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberUp(u16 record)
{
    take_distance(member_leap_y + record);
    return BattleGfxAnimEndUp();
}

/*
 * @routine C1:F719 BattleGfxAnimMemberUpRight
 * WHAT IT DOES: Moves a party member up and to the right.
 * HOW: Changes his shifts by the word at $10, then the slot's place, which goes down
 * instead of up.
 * WAITS: no.
 * Entry: record: offset of his record; the distance at $10. Exit: 0.
 */
u16 BattleGfxAnimMemberUpRight(u16 record)
{
    add_distance(member_shift_x_b + record);
    take_distance(member_leap_y + record);
    return BattleGfxAnimEndUpRight();
}

/* Puts a step in place that is not in the script. */
static void set_step(u8 direction, u16 distance)
{
    wr16(display_scratch_1, distance);
    wr8(display_scratch_2, direction);
}

/* The step of the hop whose number is the parameter. Returns its direction. */
static u8 load_hop(u8 high)
{
    u16 hop = W(high, script_byte());
    u8 direction;

    wr8(display_scratch_1, rd8(hop_distances + hop));
    wr8(display_scratch_1 + 1, 0);
    direction = rd8(hop_directions + hop);
    wr8(display_scratch_2, direction);
    return direction;
}

/*
 * @routine C1:F730 BattleGfxAnimHopForward
 * WHAT IT DOES: Script command: one of the eight steps of the hop by which a party member
 * comes forward for his action.
 * HOW: Only for a member whose count at $61AE is 1. Each step goes 3 to the left and, by
 * two tables of eight, up 3, 3, 2, 1, 0 and down 2, 3, 4. A slot whose number has any of
 * bits 4 to 6 moves only its own pictures; the figure's first slot moves him as well. In
 * magitek armour there is no hop, only 1 to the left each time.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
 */
struct r_a16_x16 BattleGfxAnimHopForward(u16 acc)
{
    enum { TO_THE_LEFT = 0x60, NOT_FIRST_SLOT = 0x70 };
    u16 slot = rd16(animation_slot);
    u8 high = HI(acc);
    u8 owner = rd8(slot_owner + slot);
    u8 count;
    u8 direction;

    if ((owner & ENEMY) != 0) {
        return (struct r_a16_x16){ W(high, owner), slot };
    }
    count = rd8(member_stepped_out + W(high, owner));
    if (count != 1) {
        return (struct r_a16_x16){ W(high, count), rd16(animation_slot) };
    }

    if ((rd8(animation_slot) & NOT_FIRST_SLOT) != 0) {
        if (rd8(party_in_armour) != 0) {
            set_step(TO_THE_LEFT, 1);
            return BattleGfxAnimTakeStep(W(high, TO_THE_LEFT));
        }
        direction = load_hop(high);
        acc = BattleGfxAnimTakeStep(W(high, direction)).a;
        set_step(TO_THE_LEFT, 3);
        return BattleGfxAnimTakeStep(W(HI(acc), TO_THE_LEFT));
    }

    if (rd8(party_in_armour) != 0) {
        set_step(TO_THE_LEFT, 1);
        acc = BattleGfxAnimOwnerTakesStep(W(high, TO_THE_LEFT)).a;
        return BattleGfxAnimTakeStep(acc);
    }
    direction = load_hop(high);
    acc = BattleGfxAnimOwnerTakesStep(W(high, direction)).a;
    acc = BattleGfxAnimTakeStep(acc).a;
    set_step(TO_THE_LEFT, 3);
    acc = BattleGfxAnimOwnerTakesStep(W(HI(acc), TO_THE_LEFT)).a;
    return BattleGfxAnimTakeStep(acc);
}
