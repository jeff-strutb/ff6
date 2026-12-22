/* The magitek armour under a party member. */
#include "ff6.h"

enum {
    BELOW_FIELD = 0x97,
    OFF_SCREEN = 0xE0
};

/* Which step of the walk is on, 0 to 3: it changes every four frames, every eight while
   $E9EF is set. */
static u16 step_entry(u16 a, u16 member)
{
    u8 entry = rd8(armour_walk + member) << 2;

    return W(HI(a), entry + rd8(battle_nmi_scratch_6));
}

/*
 * @routine C1:31EC BattleGfxAskArmourTiles
 * WHAT IT DOES: Asks the frame interrupt for the tiles of the armour of one member, in
 * the turn of four frames.
 * HOW: The way of moving at $64CC and the step of the walk pick one of five pictures at
 * C2:CF5F. Four pieces are asked for, $80 bytes apart in pairs that are $200 apart,
 * with their four places in video memory from C2:CF37.
 * WAITS: no.
 * Entry: a = the member. Exit: 0, or the member whose turn it is if it is another.
 */
u16 BattleGfxAskArmourTiles(u16 a)
{
    u8 turn, step;
    u16 member, picture, from, to;

    wr8(battle_nmi_scratch_6, LO(a) & 3);
    turn = rd8(battle_clock) & 3;
    if (turn != rd8(battle_nmi_scratch_6)) {
        return W(HI(a), turn);
    }
    member = W(HI(a), turn);
    if (rd8(battle_held) != 0) {
        step = rd8(battle_clock) >> 3;
    } else {
        step = rd8(battle_clock) >> 2;
    }
    wr8(battle_nmi_scratch_6, step & 3);
    picture = W(HI(a), rd8(armour_steps + step_entry(a, member)) << 2);
    from = rd16(armour_pictures + picture);
    wr16(picture_parts_from, from);
    wr16(picture_parts_from + 4, from + 0x080);
    wr16(picture_parts_from + 2, from + 0x200);
    wr16(picture_parts_from + 6, from + 0x280);
    to = (rd16(battle_clock) & 3) << 3;
    wr16(picture_parts_vram, rd16(armour_tiles_vram + to));
    wr16(picture_parts_vram + 2, rd16(armour_tiles_vram + 2 + to));
    wr16(picture_parts_vram + 4, rd16(armour_tiles_vram + 4 + to));
    wr16(picture_parts_vram + 6, rd16(armour_tiles_vram + 6 + to));
    inc8(picture_parts_asked);
    return 0;
}

/*
 * @routine C1:3268 BattleGfxStepArmour
 * WHAT IT DOES: Works out whether the rider sits a dot lower at this step of the armour's
 * walk.
 * HOW: In the member's turn of four frames alone: every picture but the first moves him
 * down by one.
 * WAITS: no.
 * Entry: a = high byte always 0, $32 = the member. Exit: 0 or 1 at $64D0 for him.
 */
void BattleGfxStepArmour(u16 a)
{
    u8 turn = rd8(battle_clock) & 3;
    u16 member = W(HI(a), turn);

    if (turn != rd8(battle_nmi_scratch_4)) {
        return;
    }
    wr8(battle_nmi_scratch_6, rd8(battle_clock) >> 2);
    if (rd8(battle_held) != 0) {
        wr8(battle_nmi_scratch_6, rd8(battle_nmi_scratch_6) >> 1);
    }
    wr8(battle_nmi_scratch_6, rd8(battle_nmi_scratch_6) & 3);
    wr8(armour_dip + member, rd8(armour_steps + step_entry(a, member)) != 0 ? 1 : 0);
}

/* A sprite's line, held at the edge of the windows when it lies below or outside. */
static u8 visible_line(u16 down)
{
    u8 line = LO(down);

    if ((HI(down) & 1) != 0) {
        return line >= OFF_SCREEN ? line : BELOW_FIELD;
    }
    return line < BELOW_FIELD ? line : BELOW_FIELD;
}

/* Moves one of the sprites drawn last down with the armour's step. */
static void lower_sprite(u32 line)
{
    u8 at = rd8(line);

    wr8(line, at + rd8(battle_nmi_scratch_9));
}

/*
 * @routine C1:329C BattleGfxDrawArmour
 * WHAT IT DOES: Draws the magitek armour behind the member whose figure was drawn last.
 * HOW: The two sprites of the rider go down by a dot at some steps. The armour is one
 * sprite of the large size: beside the ninth bit across, its size bit is set in the
 * list's high table. Its place, nine dots left and four up from the member's, its tile
 * and attributes are at C2:CF83, four bytes a member; the flips and the place among the
 * layers are the member's own, turned round for poses from $30 on. Goes on to ask for
 * its tiles.
 * WAITS: no.
 * Entry: a = the member. Exit: as BattleGfxAskArmourTiles.
 */
u16 BattleGfxDrawArmour(u16 a)
{
    u16 member = W(HI(a), LO(a) & 3);
    u16 record, sprite, part, across, down;
    u8 flips, at, bits;

    wr8(battle_nmi_scratch_4, LO(member));
    BattleGfxStepArmour(member);
    wr8(battle_nmi_scratch_9, rd8(armour_dip + member));
    record = W(HI(a), rd8(member_record_offset + member));
    wr8(battle_nmi_scratch_8, 0);
    if (rd8(member_pose + record) >= 0x30) {
        wr8(battle_nmi_scratch_8, 0x40);
    }
    flips = rd8(member_flips + record) & 0xC0;
    flips ^= rd8(battle_nmi_scratch_8);
    flips |= rd8(member_priority + record);
    flips &= 0xF1;
    flips |= rd8(spare_sprite_palette);
    wr8(battle_nmi_scratch_12 + 1, flips);
    wr8(battle_nmi_scratch_12, 0);

    sprite = (u16)(W(HI(a), rd8(battle_sprite_next) - 2) << 2);
    lower_sprite(sprite_table + 1 + sprite);
    lower_sprite(sprite_table + 5 + sprite);

    sprite = rd8(battle_sprite_next) * 4;
    across = rd16(member_x + record);
    across += rd16(member_leap_x + record);
    across += rd16(member_shift_x_b + record);
    wr16(battle_nmi_scratch_6, across);
    down = rd16(member_y + record);
    down += rd16(member_leap_y + record);
    down += rd16(member_shift_y_b + record);
    wr16(battle_nmi_scratch_7, down);

    part = LO(rd8(battle_nmi_scratch_4) << 2);
    across = (s8)rd8(armour_sprites + part);
    across += rd16(battle_nmi_scratch_6);
    wr8(sprite_table + sprite, LO(across));
    wr16(battle_nmi_scratch_9, part);
    at = rd8(sprite_high_group + sprite);
    bits = rd8(sprite_high_bits + at);
    if ((HI(across) & 1) != 0) {
        bits |= rd8(sprite_high_large_left + sprite);
    } else {
        bits |= rd8(sprite_high_large + sprite);
    }
    wr8(sprite_high_bits + at, bits);

    down = (s8)rd8(armour_sprites + 1 + part);
    down += rd16(battle_nmi_scratch_7);
    wr8(battle_nmi_scratch_10, LO(down));
    wr8(sprite_table + 1 + sprite, visible_line(down));
    part = rd16(armour_sprites + 2 + part);
    wr16(sprite_table + 2 + sprite, part | rd16(battle_nmi_scratch_12));
    inc8(battle_sprite_next);
    return BattleGfxAskArmourTiles(LO(a));
}
