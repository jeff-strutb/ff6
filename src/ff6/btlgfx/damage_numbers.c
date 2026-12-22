/* The damage numbers that jump up over the figures. */
#include "ff6.h"

/* Ten numbers at once at $7B3F, one for each figure, and four more at $631A for hits that
   follow one another. Each has a kind (bit 7 for healing, 0 for none), a step from 0 to
   $40 and a drift to centre it. */
enum {
    LAST_STEP = 0x40,
    SHOWN = 0x7F,
    HEALING = 0x80,
    DAMAGE_COLOURS = 0x38,  /* attributes: priority 3 and the colours */
    HEALING_COLOURS = 0x3A,
    PARTY = 4,
    BELOW_FIELD = 0x97,
    OFF_SCREEN = 0xE0
};

/* Sets the ninth bit of a sprite's place across in the list's high table. */
static void set_ninth_bit(u32 which_byte, u32 which_bit)
{
    u8 at = rd8(which_byte);
    u8 bits = rd8(sprite_high_bits + at);

    bits |= rd8(which_bit);
    wr8(sprite_high_bits + at, bits);
}

/* Takes the number's own width from the place across and its height in the jump, which
   is at $3C, from the place down. */
static void move_number(u32 drift_at)
{
    u16 across;
    u8 drift, down;

    wr8(battle_nmi_scratch_11 + 1, 0);
    drift = rd8(drift_at);
    wr8(battle_nmi_scratch_11, drift);
    if ((drift & 0x80) != 0) {
        dec8(battle_nmi_scratch_11 + 1);
    }
    across = rd16(battle_nmi_scratch_6);
    wr16(battle_nmi_scratch_6, across - rd16(battle_nmi_scratch_11));
    down = rd8(battle_nmi_scratch_7);
    wr8(battle_nmi_scratch_7, down - rd8(battle_nmi_scratch_9));
}

/* Places the number's two sprites side by side. */
static void place_across(u16 sprite)
{
    wr8(sprite_table + sprite, rd8(battle_nmi_scratch_6));
    if ((rd8(battle_nmi_scratch_6 + 1) & 1) != 0) {
        set_ninth_bit(sprite_high_group + sprite, sprite_high_left + sprite);
    }
    wr16(battle_nmi_scratch_6, rd16(battle_nmi_scratch_6) + 16);
    wr8(sprite_table + 4 + sprite, rd8(battle_nmi_scratch_6));
    if ((rd8(battle_nmi_scratch_6 + 1) & 1) != 0) {
        set_ninth_bit(sprite_high_group + 4 + sprite, sprite_high_left + 4 + sprite);
    }
}

/*
 * @routine C1:2B27 BattleGfxDrawNumber
 * WHAT IT DOES: Draws the damage number over one figure and moves it on by a step.
 * HOW: First the numbers of hits in a row, by BattleGfxDrawRowNumbers. $7B3E says that
 * there are any others. C2:CF93 has the height for each of the 64 steps: one high jump,
 * a low one, and rest. After the last step, or when the figure is gone, the number is
 * dropped. Its picture is two sprites of 16 by 16.
 * WAITS: no.
 * Entry: a = the figure: an enemy's number, or a party member with bit 7.
 * Exit: A's low byte unchanged.
 */
u16 BattleGfxDrawNumber(u16 a)
{
    u16 index, sprite;
    u8 step = 0, colours, tile;
    bool drop;

    a = BattleGfxDrawRowNumbers(a);
    wr8(battle_nmi_scratch_8, LO(a));
    if (rd8(numbers_ready) == 0) {
        return a;
    }
    drop = BattleGfxFindNumberPlace(a);
    if (!drop) {
        index = W(HI(a), rd8(battle_nmi_scratch_8));
        drop = (rd8(number_shown + index) & SHOWN) == 0;
        if (!drop) {
            step = rd8(number_step + index);
            drop = step == LAST_STEP;
        }
    }
    if (drop) {
        index = W(HI(a), rd8(battle_nmi_scratch_8));
        wr8(number_shown + index, 0);
        wr8(number_step + index, 0);
        return a;
    }

    wr8(battle_nmi_scratch_9, rd8(number_jump + W(HI(a), step)));
    inc8(number_step + index);
    move_number(number_half_width + index);
    sprite = rd8(battle_sprite_next) * 4;
    index = rd8(battle_nmi_scratch_8);
    colours = (rd8(number_shown + index) & HEALING) != 0 ? HEALING_COLOURS : DAMAGE_COLOURS;
    wr8(sprite_table + 3 + sprite, colours);
    wr8(sprite_table + 7 + sprite, colours);
    place_across(sprite);
    step = rd8(battle_nmi_scratch_7);
    wr8(sprite_table + 1 + sprite, step);
    wr8(sprite_table + 5 + sprite, step);
    tile = rd8(number_tiles + index);
    wr8(sprite_table + 2 + sprite, tile);
    wr8(sprite_table + 6 + sprite, tile + 2);
    inc8(battle_sprite_next);
    inc8(battle_sprite_next);
    return LO(a);
}

/*
 * @routine C1:2BF9 BattleGfxFindNumberPlace
 * WHAT IT DOES: Finds where a figure's damage number starts from: the figure's middle and
 * lower edge.
 * HOW: Turns the figure at $3A into 0 to 3 for the party or 4 to 9 for the enemies, and
 * takes the places from the tables of either. $2C gets the way the figure faces.
 * WAITS: no.
 * Entry: a = high byte always 0, $3A = the figure, a party member's with bit 7.
 * Exit: true if the figure is not there; $36 across, $38 down, $3A changed.
 */
bool BattleGfxFindNumberPlace(u16 a)
{
    struct r_a8_x16 bit;
    u8 figure = rd8(battle_nmi_scratch_8);
    u16 at;
    u8 facing;

    if ((figure & 0x80) != 0) {
        figure &= 3;
        wr8(battle_nmi_scratch_8, figure);
        bit = BattleGfxBitOfNumber(W(HI(a), figure));
        bit.a &= rd8(members_in_battle);
        bit.a &= rd8(members_targetable_a);
        if (bit.a == 0) {
            return true;
        }
        wr8(battle_nmi_scratch_1, rd8(member_facing_right + bit.x));
        at = W(HI(a), LO(bit.x) << 1);
        wr8(battle_nmi_scratch_7, rd8(member_feet_y + at));
        wr8(battle_nmi_scratch_6 + 1, rd8(member_middle_x + 1 + at));
        wr8(battle_nmi_scratch_6, rd8(member_middle_x + at));
        return false;
    }

    bit = BattleGfxBitOfNumber(W(HI(a), rd8(battle_nmi_scratch_8)));
    bit.a &= rd8(enemies_in_battle);
    bit.a &= rd8(enemies_shown);
    if (bit.a == 0) {
        wr8(battle_nmi_scratch_8, rd8(battle_nmi_scratch_8) + PARTY);
        return true;
    }
    at = W(HI(a), LO(bit.x) << 1);
    wr8(battle_nmi_scratch_7, rd8(enemy_feet_y + at));
    wr8(battle_nmi_scratch_6, rd8(enemy_middle_x + at));
    wr8(battle_nmi_scratch_6 + 1, rd8(enemy_middle_x + 1 + at));
    facing = rd8(enemy_facing + at);
    facing ^= rd8(enemy_mirror_now + at);
    wr8(battle_nmi_scratch_1, (facing & 1) ^ 1);
    wr8(battle_nmi_scratch_8, rd8(battle_nmi_scratch_8) + PARTY);
    return false;
}

/* Whether one of the four numbers is shown over the figure at $3A. */
static bool is_over_figure(u16 number)
{
    u8 target;

    if ((rd8(single_number_shown + number) & SHOWN) == 0) {
        return false;
    }
    target = rd8(single_number_target + number);
    return target == rd8(battle_nmi_scratch_8);
}

/*
 * @routine C1:2C64 BattleGfxDrawRowNumbers
 * WHAT IT DOES: Draws the numbers of hits in a row over one figure, up to four at once at
 * different heights of their jump.
 * HOW: Goes through the four at $631A and draws those for this figure. The place is
 * worked out afresh for each, as drawing one changes it. If the figure is gone, its
 * numbers are dropped.
 * WAITS: no.
 * Entry: a = the figure, a party member's with bit 7. Exit: the same, also at $6141.
 */
u16 BattleGfxDrawRowNumbers(u16 a)
{
    wr8(numbered_figure, LO(a));
    wr8(battle_nmi_scratch_8, LO(a));
    if (BattleGfxFindNumberPlace(a)) {
        for (u16 number = 0; number != 4; number++) {
            if (is_over_figure(number)) {
                wr8(single_number_shown + number, 0);
                wr8(single_number_step + number, 0);
            }
        }
        return rd8(numbered_figure);
    }
    for (u16 number = 0; number != 4; number++) {
        if (is_over_figure(number)) {
            u8 figure = rd8(battle_nmi_scratch_8);
            u8 tag;

            wr16(battle_nmi_scratch_9, number);
            tag = rd8(numbered_figure);
            wr8(battle_nmi_scratch_8, tag);
            (void)BattleGfxFindNumberPlace(tag);
            (void)BattleGfxDrawRowNumber(0, rd16(battle_nmi_scratch_9));
            wr8(battle_nmi_scratch_8, figure);
        }
    }
    return rd8(numbered_figure);
}

/*
 * @routine C1:2CBF BattleGfxDrawRowNumber
 * WHAT IT DOES: Draws one number of a row of hits and moves it on by a step.
 * HOW: As BattleGfxDrawNumber, with three differences: an enemy's number is masked with
 * the attributes the enemy itself may have, a number that has sunk to the windows is
 * taken off the screen, and the tiles are others.
 * WAITS: no.
 * Entry: a = high byte always 0, x = which of the four, the place from
 * BattleGfxFindNumberPlace. Exit: A's low byte unchanged.
 */
u16 BattleGfxDrawRowNumber(u16 a, u16 x)
{
    u8 step = rd8(single_number_step + x);
    u8 figure, colours, line, tile;
    u16 sprite;

    if (step == LAST_STEP) {
        wr8(single_number_shown + x, 0);
        wr8(single_number_step + x, 0);
        return a;
    }
    wr8(battle_nmi_scratch_9, rd8(number_jump + W(HI(a), step)));
    inc8(single_number_step + x);
    move_number(single_number_width + x);
    figure = rd8(battle_nmi_scratch_8);
    if (figure >= PARTY) {
        wr8(battle_nmi_scratch_8, rd8(enemy_sprite_flags_mask + LO((figure - PARTY) << 1)));
    } else {
        wr8(battle_nmi_scratch_8, 0xFF);
    }
    sprite = rd8(battle_sprite_next) * 4;
    colours = (rd8(single_number_shown + x) & HEALING) != 0 ? HEALING_COLOURS : DAMAGE_COLOURS;
    colours &= rd8(battle_nmi_scratch_8);
    wr8(sprite_table + 3 + sprite, colours);
    wr8(sprite_table + 7 + sprite, colours);
    place_across(sprite);
    line = rd8(battle_nmi_scratch_7);
    if (line >= BELOW_FIELD) {
        line = OFF_SCREEN;
    }
    wr8(sprite_table + 1 + sprite, line);
    wr8(sprite_table + 5 + sprite, line);
    tile = rd8(row_number_tiles + x);
    wr8(sprite_table + 2 + sprite, tile);
    wr8(sprite_table + 6 + sprite, tile + 2);
    inc8(battle_sprite_next);
    inc8(battle_sprite_next);
    return LO(a);
}
