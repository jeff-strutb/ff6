/* Battle animations: the line from who acts to whom he aims at. */
#include "ff6.h"

enum { IS_ENEMY = 0x80, FIRST_ENEMY = 4 };

/* Puts the middle and the lower edge of a battler's figure in two places. */
static void load_stand(u8 high, u8 battler, u32 across, u32 down, u8 lower)
{
    u16 index;
    u8 feet;

    if ((battler & IS_ENEMY) != 0) {
        index = W(high, ((battler & 0x7F) - FIRST_ENEMY) << 1);
        wr8(across, rd8(enemy_middle_x + index));
        feet = rd8(enemy_feet_y + index);
    } else {
        index = W(high, (battler & 3) << 1);
        wr8(across, rd8(member_middle_x + index));
        feet = rd8(member_feet_y + index);
    }
    wr8(down, feet + lower);
}

/*
 * @routine C1:E20F BattleGfxAnimLineBetweenBattlers
 * WHAT IT DOES: Sets the ends of a line from the slot's owner to its target, as they stand.
 * HOW: Middle and lower edge of each, from the enemies' or the party's tables; the far end is
 * four dots lower.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: $614C and $614D, the near end; $614E and $614F, the far one.
 */
void BattleGfxAnimLineBetweenBattlers(u16 acc)
{
    u16 slot = rd16(animation_slot);

    load_stand(HI(acc), rd8(slot_owner + slot), line_start, line_start + 1, 0);
    load_stand(HI(acc), rd8(slot_target + slot), line_end, line_end + 1, 4);
}

/*
 * @routine C1:E26D BattleGfxAnimSetLineByPlaces
 * WHAT IT DOES: Script command: sets the slot's line from the place at its owner to the place
 * on its target.
 * HOW: The two places were found when the slot was started. When $64BA is not 0 the far end
 * is 24 dots higher.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:E29C.
 */
struct r_a16_x16 BattleGfxAnimSetLineByPlaces(void)
{
    u16 slot = rd16(animation_slot);
    u8 down;

    wr8(line_start, rd8(slot_start_x + slot));
    wr8(line_start + 1, rd8(slot_start_y + slot));
    wr8(line_end, rd8(slot_end_x + slot));
    if (rd8(party_in_armour) != 0) {
        down = rd8(slot_end_y + slot);
        down -= 0x18;
    } else {
        down = rd8(slot_end_y + slot);
    }
    wr8(line_end + 1, down);
    return BattleGfxAnimKeepLine();
}

/*
 * @routine C1:E299 BattleGfxAnimSetLineByBattlers
 * WHAT IT DOES: Script command: sets the slot's line from where its owner stands to where its
 * target does.
 * HOW: The ends come from C1:E20F, the rest is C1:E29C.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: as C1:E29C.
 */
struct r_a16_x16 BattleGfxAnimSetLineByBattlers(u16 acc)
{
    BattleGfxAnimLineBetweenBattlers(acc);
    return BattleGfxAnimKeepLine();
}

/*
 * @routine C1:E29C BattleGfxAnimKeepLine
 * WHAT IT DOES: Works out a line's directions and lengths and gives them to the slot.
 * HOW: C2:DCC8 finds both. The longer of the two lengths is the number of steps, all of them
 * at $74D9 and those left at $74D7. The commands that use this have no parameter, so the
 * script is set back by one.
 * WAITS: no.
 * Entry: the ends at $614C to $614F. Exit: the number of steps and the slot.
 */
struct r_a16_x16 BattleGfxAnimKeepLine(void)
{
    u16 slot;
    u8 width, steps;

    (void)BattleGfxMeasureWay();
    slot = rd16(animation_slot);
    wr16(anim_script_at, rd16(anim_script_at) - 1);
    wr16(slot_distance_gone + 1 + slot, rd16(line_directions));
    wr16(slot_distance + slot, rd16(line_lengths));
    width = rd8(line_lengths);
    steps = width < rd8(line_lengths + 1) ? rd8(line_lengths + 1) : rd8(line_lengths);
    wr8(slot_distance_across + slot, steps);
    wr8(slot_distance_gone + slot, steps);
    wr8(slot_line_remainder + slot, 0);
    wr8(slot_orbit_angle + slot, 0);
    return (struct r_a16_x16){ steps, slot };
}
