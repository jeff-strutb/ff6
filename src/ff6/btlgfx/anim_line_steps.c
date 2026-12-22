/* Battle animations: going along a straight line between two places, dot by dot. */
#include "ff6.h"

/*
 * The slot has the line's two lengths, across at $74DC and down at $74DD, and its two
 * directions at $74DA and $74DB, below 0 for left and up. A step goes one dot along the
 * longer of the two. Along the shorter it goes one dot each time its length, added up at
 * $74D6, comes to the longer one.
 */

/* Takes the steps at $26 and moves `place` by what the shorter length makes of them. */
static u16 go_shorter_way(u16 place, u32 shorter, u32 longer, u16 dot)
{
    u16 sum, whole;

    if (rd8(shorter) == 0) {
        return place;
    }
    do {
        sum = rd16(display_scratch_13);
        sum += rd16(shorter);
        whole = rd16(longer);
        if (sum >= whole) {
            sum -= rd16(longer);
            place += dot;
        }
        wr16(display_scratch_13, sum);
    } while (dec16(display_scratch_12) != 0);
    return place;
}

/*
 * @routine C1:E055 BattleGfxAnimLineLeft
 * WHAT IT DOES: Goes left on a line that is higher than it is wide.
 * HOW: For each step $22 is added to the sum at $28; whenever that comes to $24 or more, $24
 * is taken off and the place goes back by one. No steps at $26 would count as 65536.
 * WAITS: no.
 * Entry: the place across; $22, the width; $24, the height; $26, the steps; $28, the sum so
 * far. Exit: the new place; $28, the sum; $26 is 0 unless the width was.
 */
u16 BattleGfxAnimLineLeft(u16 across)
{
    return go_shorter_way(across, display_scratch_10, display_scratch_11, 0xFFFF);
}

/*
 * @routine C1:E072 BattleGfxAnimLineRight
 * WHAT IT DOES: Goes right on a line that is higher than it is wide.
 * HOW: As C1:E055, the other way.
 * WAITS: no.
 * Entry: as for C1:E055. Exit: the same.
 */
u16 BattleGfxAnimLineRight(u16 across)
{
    return go_shorter_way(across, display_scratch_10, display_scratch_11, 1);
}

/*
 * @routine C1:E08F BattleGfxAnimLineUp
 * WHAT IT DOES: Goes up on a line that is at least as wide as it is high.
 * HOW: As C1:E055, with width and height changed about.
 * WAITS: no.
 * Entry: the place down; $22, the width; $24, the height; $26, the steps; $28, the sum so
 * far. Exit: the new place; $28, the sum; $26 is 0 unless the height was.
 */
u16 BattleGfxAnimLineUp(u16 down)
{
    return go_shorter_way(down, display_scratch_11, display_scratch_10, 0xFFFF);
}

/*
 * @routine C1:E0AC BattleGfxAnimLineDown
 * WHAT IT DOES: Goes down on a line that is at least as wide as it is high.
 * HOW: As C1:E08F, the other way.
 * WAITS: no.
 * Entry: as for C1:E08F. Exit: the same.
 */
u16 BattleGfxAnimLineDown(u16 down)
{
    return go_shorter_way(down, display_scratch_11, display_scratch_10, 1);
}

/* Puts the line's lengths in place, as words. Says whether it is at least as wide as high. */
static bool load_line(u16 slot)
{
    u8 width;

    wr8(display_scratch_10, rd8(slot_distance + slot));
    wr8(display_scratch_11, rd8(slot_distance + 1 + slot));
    wr8(display_scratch_10 + 1, 0);
    wr8(display_scratch_11 + 1, 0);
    wr8(display_scratch_13 + 1, 0);
    width = rd8(display_scratch_10);
    return width >= rd8(display_scratch_11);
}

/* Moves a place by the steps at $26. */
static void go_longer_way(u32 place, bool ahead)
{
    u16 at = rd16(place);
    u16 steps = rd16(display_scratch_12);

    wr16(place, ahead ? at + steps : at - steps);
}

static bool below_zero(u8 direction)
{
    return (direction & 0x80) != 0;
}

/*
 * @routine C1:DF11 BattleGfxAnimLineBack
 * WHAT IT DOES: Takes a place some steps back along the slot's line, away from the target.
 * HOW: Goes against both of the line's directions, first along its longer side. The sum for
 * the shorter side is kept at $74D6 from frame to frame.
 * WAITS: no.
 * Entry: the slot; $10 and $12, the place; $26, the steps. Exit: $10 and $12, the new place.
 */
void BattleGfxAnimLineBack(u16 slot)
{
    u16 place;
    bool turned;

    if (load_line(slot)) {
        place = rd16(display_scratch_2);
        go_longer_way(display_scratch_1, below_zero(rd8(slot_distance_gone + 1 + slot)));
        turned = below_zero(rd8(slot_direction + slot));
        wr8(display_scratch_13, rd8(slot_line_remainder + slot));
        place = turned ? BattleGfxAnimLineDown(place) : BattleGfxAnimLineUp(place);
        wr8(slot_line_remainder + slot, rd8(display_scratch_13));
        wr16(display_scratch_2, place);
    } else {
        place = rd16(display_scratch_1);
        go_longer_way(display_scratch_2, below_zero(rd8(slot_direction + slot)));
        turned = below_zero(rd8(slot_distance_gone + 1 + slot));
        wr8(display_scratch_13, rd8(slot_line_remainder + slot));
        place = turned ? BattleGfxAnimLineRight(place) : BattleGfxAnimLineLeft(place);
        wr8(slot_line_remainder + slot, rd8(display_scratch_13));
        wr16(display_scratch_1, place);
    }
}

/*
 * @routine C1:DFB3 BattleGfxAnimLineAhead
 * WHAT IT DOES: Takes a place some steps on along the slot's line, toward the target.
 * HOW: As C1:DF11, with both directions.
 * WAITS: no.
 * Entry: the slot; $10 and $12, the place; $26, the steps. Exit: $10 and $12, the new place.
 */
void BattleGfxAnimLineAhead(u16 slot)
{
    u16 place;
    bool turned;

    if (load_line(slot)) {
        place = rd16(display_scratch_2);
        go_longer_way(display_scratch_1, !below_zero(rd8(slot_distance_gone + 1 + slot)));
        turned = below_zero(rd8(slot_direction + slot));
        wr8(display_scratch_13, rd8(slot_line_remainder + slot));
        place = turned ? BattleGfxAnimLineUp(place) : BattleGfxAnimLineDown(place);
        wr8(slot_line_remainder + slot, rd8(display_scratch_13));
        wr16(display_scratch_2, place);
    } else {
        place = rd16(display_scratch_1);
        go_longer_way(display_scratch_2, !below_zero(rd8(slot_direction + slot)));
        turned = below_zero(rd8(slot_distance_gone + 1 + slot));
        wr8(display_scratch_13, rd8(slot_line_remainder + slot));
        place = turned ? BattleGfxAnimLineLeft(place) : BattleGfxAnimLineRight(place);
        wr8(slot_line_remainder + slot, rd8(display_scratch_13));
        wr16(display_scratch_1, place);
    }
}
