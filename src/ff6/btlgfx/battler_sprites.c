/* Putting the party and the enemies into the sprite list, 16 and 32 dot sprites at a time. */
#include "ff6.h"

enum {
    MIRRORED = 0x40,      /* sprite attribute, and the same bit in a pose's number */
    FLIPS = 0xC0,
    OTHER_POSES = 0x30,   /* poses from here on are the ones from 0 on, mirrored */
    HIDDEN_LINE = 0x97,   /* first line of the menu's part of the screen */
    TOP_EDGE = 0xE0       /* sprites from this line on come in from above */
};

/* A signed byte from a layout added to the 16-bit place at `at`: the low byte goes to
   `to`, bit 8 of the sum is handed back. */
static u8 place_part(u32 to, u8 offset, u32 at)
{
    bool carry = false;
    u8 low = rd8(at);
    u8 high;

    wr8(to, add8(offset, low, &carry));
    high = rd8(at + 1);
    return add8(high, (offset & 0x80) != 0 ? 1 : 0, &carry) & 1;
}

/* The line worked out at $3E, or the hidden one if it lies in the menu's part of the
   screen or off it. `beyond` is bit 8 of the place. */
static u8 line_or_hidden(u8 beyond)
{
    u8 line = rd8(battle_nmi_scratch_10);

    if (beyond != 0) {
        return line >= TOP_EDGE ? line : HIDDEN_LINE;
    }
    return line < HIDDEN_LINE ? line : HIDDEN_LINE;
}

/* Adds a sprite's two high bits, from one of the ready made tables, to the packed ones. */
static void add_high_bits(u16 sprite, u32 table)
{
    u8 group = rd8(sprite_high_group + sprite);
    u8 bits = rd8(sprite_high_bits + group);

    bits |= rd8(table + sprite);
    wr8(sprite_high_bits + group, bits);
}

/*
 * @routine C1:33A0 BattleGfxPutMemberExtra
 * WHAT IT DOES: Draws the one extra 16 dot sprite that can go with a party member, if
 * he has one now.
 * HOW: $61CF in the member's 32 bytes is its number, 0 for none. The four bytes at
 * C2:E3DA are its place against the member, its tile and its attributes; poses $14 and
 * $44 use a second set of seven. A mirrored member moves it across by the words at
 * C2:E3CA. It gets the next place in the sprite list, $71.
 * WAITS: no.
 * Entry: the member in bits 0 and 1 of A; the high byte, always 0, goes into the
 * indexes. Exit: A as it came, its high byte 0 if something was drawn.
 */
u16 BattleGfxPutMemberExtra(u16 a)
{
    enum { SECOND_SET = 7 * 4 };
    u16 member = W(HI(a), a & 3);
    u16 slot, sprite, place, layout;
    u8 v, part;
    bool carry = false;

    wr8(battle_nmi_scratch_12, 0);
    slot = W(HI(a), rd8(member_record_offset + member));
    if (rd8(member_status_sign + slot) == 0) {
        return a;
    }
    wr8(battle_nmi_scratch_8, 0);
    if (rd8(member_pose + slot) >= OTHER_POSES) {
        wr8(battle_nmi_scratch_8, MIRRORED);
    }
    v = rd8(member_pose + slot);
    wr8(battle_nmi_scratch_9, v == 0x14 || v == 0x44 ? SECOND_SET : 0);

    wr8(battle_nmi_scratch_4, 0);
    v = rd8(member_flips + slot) & FLIPS;
    v ^= rd8(battle_nmi_scratch_8);
    v |= rd8(member_priority + slot);
    wr8(battle_nmi_scratch_12 + 1, v);
    if ((v & MIRRORED) != 0) {
        wr8(battle_nmi_scratch_4, rd8(member_status_sign + slot));
    }
    BattleGfxFloatOffset(a, slot);

    sprite = (u16)(W(HI(a), rd8(battle_sprite_next)) << 2);
    place = rd16(member_x + slot);
    place += rd16(member_leap_x + slot);
    place += rd16(member_shift_x_b + slot);
    wr16(battle_nmi_scratch_6, place);
    /* Down: one carry runs through all three sums. */
    place = rd16(member_y + slot);
    place = add16(place, rd16(member_leap_y + slot), &carry);
    place = add16(place, rd16(member_shift_y_b + slot), &carry);
    place = add16(place, rd16(battle_nmi_scratch_7), &carry);
    wr16(battle_nmi_scratch_7, place);
    place = rd16(extra_sprite_mirror_shift + (rd16(battle_nmi_scratch_4) & 0x00FF) * 2);
    place += rd16(battle_nmi_scratch_6);
    wr16(battle_nmi_scratch_6, place);

    v = (u8)((rd8(member_status_sign + slot) - 1) << 2);
    layout = (u8)(v + rd8(battle_nmi_scratch_9));
    part = rd8(extra_sprite_layouts + layout);
    if (place_part(sprite_table + sprite, part, battle_nmi_scratch_6) != 0) {
        wr16(battle_nmi_scratch_9, layout);
        add_high_bits(sprite, sprite_high_left);
    }
    part = rd8(extra_sprite_layouts + 1 + layout);
    v = place_part(battle_nmi_scratch_10, part, battle_nmi_scratch_7);
    wr8(sprite_table + 1 + sprite, line_or_hidden(v));
    place = rd16(extra_sprite_layouts + 2 + layout);
    place |= rd16(battle_nmi_scratch_12);
    wr16(sprite_table + 2 + sprite, place);
    inc8(battle_sprite_next);
    return LO(a);
}

/*
 * @routine C1:34A2 BattleGfxFloatOffset
 * WHAT IT DOES: How far above his place a party member is drawn: a member with the
 * float status bobs 5 to 8 dots up.
 * HOW: Bit 7 of the fourth status byte is float; the eight heights at C2:E3A2 go by
 * his step counter $61C2. Not while $61D1 is set or a pose is forced on him ($61C1).
 * While $64BA is set everybody is 12 dots up instead.
 * WAITS: no.
 * Entry: X the member's offset, 32 bytes each; the high byte of A, always 0, goes into
 * the index. Exit: the signed offset at $38.
 */
void BattleGfxFloatOffset(u16 a, u16 x)
{
    enum { FLOATS = 0x80 };
    u16 step;

    wr8(battle_nmi_scratch_7, 0);
    wr8(battle_nmi_scratch_7 + 1, 0);
    if (rd8(party_in_armour) != 0) {
        wr16(battle_nmi_scratch_7, 0xFFF4);
        return;
    }
    if ((rd8(party_display_records + 22 + x) & FLOATS) == 0 || rd8(member_float_held + x) != 0 || rd8(member_forced_pose + x) != 0) {
        return;
    }
    step = W(HI(a), (rd8(member_step_count + x) & 0x38) >> 3);
    wr8(battle_nmi_scratch_7 + 1, 0xFF);
    wr8(battle_nmi_scratch_7, rd8(float_heights + step));
}

/* Whether a member is seen running: the party is trying to get away and nothing keeps
   this member from it. $36 holds the member's bit. */
static bool runs_away(u16 member, u16 slot)
{
    enum { RUNNING_SCENE = 0x21 };
    u8 kept;

    if (rd8(running_forbidden) != 0) {
        return false;
    }
    if (rd8(battle_background_shown) != RUNNING_SCENE && rd8(party_runs) == 0) {
        return false;
    }
    if (rd8(member_blockers + member) != 0 || rd8(member_has_acted + member) != 0) {
        return false;
    }
    kept = rd8(members_turned_round);
    kept &= rd8(battle_nmi_scratch_6);
    return kept == 0
        && (rd8(party_display_records + 19 + slot) & 0xC2) == 0  /* wound, petrify, zombie */
        && (rd8(party_display_records + 20 + slot) & 0x80) == 0  /* sleep */
        && (rd8(party_display_records + 21 + slot) & 0x10) == 0  /* stop */
        && (rd8(party_display_records + 22 + slot) & 0x08) == 0; /* morph */
}

/* The pose a member takes now: the forced one, or a step of the row of four he is in. */
static u8 pick_pose(u16 a, u16 member, u16 slot)
{
    enum { RUN_ROW = 3 * 4 };
    u8 pose, row, step;

    if (runs_away(member, slot)) {
        wr8(battle_nmi_scratch_6, RUN_ROW);
        step = rd8(member_step_count + slot);
    } else {
        pose = rd8(member_forced_pose + slot);
        if (pose != 0) {
            return pose;
        }
        row = rd8(member_asked_pose_row + slot);
        if (row == 0) {
            row = rd8(member_usual_pose_row + slot);
        }
        wr8(battle_nmi_scratch_6, (u8)(row << 2));
        if (rd8(member_fast_steps + slot) != 0) {
            step = rd8(member_step_count + slot);
        } else {
            step = rd8(member_step_count + slot) >> 1;
        }
    }
    wr8(battle_nmi_scratch_7, step >> 2);
    if (rd8(party_in_armour) != 0 && rd8(battle_held) != 0) {
        wr8(battle_nmi_scratch_7, rd8(battle_nmi_scratch_7) >> 1);
    }
    step = rd8(battle_nmi_scratch_7) & 3;
    step = (u8)(step + rd8(battle_nmi_scratch_6));
    pose = rd8(member_pose_rows + W(HI(a), step));
    wr8(battle_nmi_scratch_6, pose);
    if ((pose & 0x1F) == 7) {
        dec16(battle_nmi_scratch_13);
    }
    return rd8(battle_nmi_scratch_6);
}

/*
 * @routine C1:34D8 BattleGfxPutMemberSprites
 * WHAT IT DOES: Draws a party member: picks the pose he is in now and puts its two 16 dot
 * sprites into the sprite list.
 * HOW: Each member has 32 bytes from $61B7 on. The pose is $61C1 if that is set, else one
 * of four steps from the row $61C0, or $61BF if that is 0, in the table at C2:C6A9; $61C2
 * counts the steps, at double speed while $61D0 is set. Row 3 is running away. Poses from
 * $30 on are the ones from 0 on mirrored, and pose 0, lying down, has its sprites side by
 * side instead of one above the other. The layouts at C2:CEA3 are two times four bytes
 * for each of four mirrorings and both kinds. Poses 7 and $27 stand a dot
 * higher. $7B69 is set for the image status: the member is drawn a second time 8 dots
 * behind or before himself without his step going on. Sprites in the menu's part of the
 * screen are moved to line $97.
 * WAITS: no.
 * Entry: the member in bits 0 and 1 of A; the high byte, always 0, goes into the
 * indexes; $71 the next place in the sprite list. Exit: A's low byte, the high one 0.
 */
u16 BattleGfxPutMemberSprites(u16 a)
{
    enum { LYING_LAYOUT = 8 };
    u16 member = W(HI(a), a & 3);
    u16 slot, sprite, place, layout;
    u8 v, part;
    bool carry = false;

    wr8(battle_nmi_scratch_6, rd8(number_bits + member));
    wr8(battle_nmi_scratch_11, rd8(member_sprite_tile + member));
    slot = W(HI(a), rd8(member_record_offset + member));
    if (rd8(image_pass) != 0) {
        dec8(member_step_count + slot);
    }
    wr8(battle_nmi_scratch_13, 0);
    wr8(battle_nmi_scratch_13 + 1, 0);
    v = rd8(member_palette + slot);
    v |= rd8(member_priority + slot);
    wr8(battle_nmi_scratch_12, v);

    v = pick_pose(a, member, slot);
    wr8(member_pose + slot, v);
    wr8(battle_nmi_scratch_6, v);
    wr8(battle_nmi_scratch_7, 0);
    if (v >= OTHER_POSES) {
        wr8(battle_nmi_scratch_6, v - OTHER_POSES);
        wr8(battle_nmi_scratch_7, MIRRORED);
    }
    wr8(battle_nmi_scratch_8, 0);
    if (rd8(battle_nmi_scratch_6) == 0) {
        wr8(battle_nmi_scratch_8, LYING_LAYOUT);
    }
    v = rd8(member_flips + slot) & FLIPS;
    v ^= rd8(battle_nmi_scratch_7);
    v |= rd8(battle_nmi_scratch_12);
    wr8(battle_nmi_scratch_12, v);
    v = (v & FLIPS) >> 2;
    v |= rd8(battle_nmi_scratch_8);
    wr8(battle_nmi_scratch_8, v);
    wr8(member_drawn_layout, v);

    wr8(battle_nmi_scratch_6, 0);
    wr8(battle_nmi_scratch_6 + 1, 0);
    if (rd8(image_pass) != 0) {
        wr16(battle_nmi_scratch_6, (rd8(battle_nmi_scratch_12) & MIRRORED) != 0 ? 0xFFF8 : 0x0008);
    }
    BattleGfxFloatOffset(a, slot);
    inc8(member_step_count + slot);

    sprite = (u16)(W(HI(a), rd8(battle_sprite_next)) << 2);
    place = rd16(member_x + slot);
    place += rd16(member_shift_x_b + slot);
    place += rd16(member_leap_x + slot);
    place += rd16(battle_nmi_scratch_6);
    wr16(battle_nmi_scratch_6, place);
    /* Down: one carry runs through all four sums. */
    place = rd16(member_y + slot);
    place = add16(place, rd16(member_leap_y + slot), &carry);
    place = add16(place, rd16(member_shift_y_b + slot), &carry);
    place = add16(place, rd16(battle_nmi_scratch_7), &carry);
    place = add16(place, rd16(battle_nmi_scratch_13), &carry);
    wr16(battle_nmi_scratch_7, place);

    layout = rd8(battle_nmi_scratch_8);
    wr8(battle_nmi_scratch_11 + 1, 2);
    do {
        part = rd8(member_layouts + layout);
        if (place_part(sprite_table + sprite, part, battle_nmi_scratch_6) != 0) {
            wr16(battle_nmi_scratch_9, layout);
            add_high_bits(sprite, sprite_high_left);
        }
        sprite++;
        layout++;
        part = rd8(member_layouts + layout);
        v = place_part(battle_nmi_scratch_10, part, battle_nmi_scratch_7);
        wr8(sprite_table + sprite, line_or_hidden(v));
        sprite++;
        layout++;
        part = rd8(member_layouts + layout);
        wr8(sprite_table + sprite, (u8)(part + rd8(battle_nmi_scratch_11)));
        sprite++;
        layout++;
        part = rd8(member_layouts + layout);
        wr8(sprite_table + sprite, part | rd8(battle_nmi_scratch_12));
        sprite++;
        layout++;
        inc8(battle_sprite_next);
    } while (dec8(battle_nmi_scratch_11 + 1) != 0);
    return LO(a);
}

/*
 * @routine C1:3932 BattleGfxPutEnemySprites
 * WHAT IT DOES: Puts the 32 dot sprites an enemy is made of into the sprite list.
 * HOW: $88B9 is how many the enemy $88D2 has. Of the ready made lists, one for each
 * mirroring, bits 0 and 1 of $80F3 against $617E pick one, through the pointers at
 * C2:C464, which hold the mirroring's attribute bits too. Every sprite is four bytes:
 * place across and down against the enemy, tile, attributes. The sprite's high bits come
 * from $A37F, large, or $A57F, large and past the left edge. A count of 0 would run 256
 * times. Sprites in the menu's part of the screen are moved to line $97.
 * WAITS: no.
 * Entry: $88D2 the enemy, 0 to 5; $60 the next place in the sprite list; the high byte
 * of A, always 0, goes into the indexes. Exit: 0.
 */
u16 BattleGfxPutEnemySprites(u16 a)
{
    u8 enemy = rd8(enemy_drawn);
    u16 index = W(HI(a), enemy << 1);
    u16 choice, attributes, list, sprite, v;
    u8 bits, part;

    wr16(battle_nmi_scratch_2, index);
    wr8(battle_nmi_scratch_1, rd8(enemy_sprite_count + W(HI(a), enemy)));
    bits = rd8(enemy_sprite_flags + index);
    bits |= rd8(enemy_layer + index);
    bits &= rd8(enemy_sprite_flags_mask + index);
    wr8(battle_nmi_scratch_9 + 1, bits);
    wr8(battle_nmi_scratch_9, 0);
    wr8(battle_nmi_scratch_7, BANK(enemy_sprite_layouts));
    bits = rd8(enemy_facing + index);
    bits ^= rd8(enemy_mirror_now + index);
    choice = W(HI(a), (bits & 3) << 2);
    attributes = rd16(battle_nmi_scratch_9);
    attributes ^= rd16(enemy_mirror_lists + choice);
    wr16(battle_nmi_scratch_9, attributes);
    wr16(battle_nmi_scratch_6, rd16(enemy_mirror_lists + 2 + choice));
    index = rd16(battle_nmi_scratch_2);
    list = rd16(rd24(battle_nmi_scratch_6) + index);
    wr16(battle_nmi_scratch_7, rd16(enemy_left_x + index));
    wr16(battle_nmi_scratch_8, rd16(enemy_top_y + index));

    sprite = (u16)((rd16(enemy_sprite_next) & 0x00FF) << 2);
    do {
        part = rd8(AT(0x7E, list));
        if (place_part(sprite_table + sprite, part, battle_nmi_scratch_7) == 0) {
            wr16(battle_nmi_scratch_13, list);
            add_high_bits(sprite, sprite_high_large);
        } else {
            wr16(battle_nmi_scratch_13, list);
            add_high_bits(sprite, sprite_high_large_left);
        }
        list++;
        sprite++;
        part = rd8(AT(0x7E, list));
        bits = place_part(battle_nmi_scratch_10, part, battle_nmi_scratch_8);
        wr8(sprite_table + sprite, line_or_hidden(bits));
        list++;
        sprite++;
        v = rd16(AT(0x7E, list));
        v |= rd16(battle_nmi_scratch_9);
        wr16(sprite_table + sprite, v);
        list += 2;
        sprite += 2;
        inc8(enemy_sprite_next);
    } while (dec8(battle_nmi_scratch_1) != 0);
    return 0;
}
