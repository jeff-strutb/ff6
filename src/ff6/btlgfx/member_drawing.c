/* Drawing one party member: figure, number, reflection, trail and the second picture of Image. */
#include "ff6.h"

enum {
    NOBODY = 0xFF,
    MEMBER_HIDDEN = 0x20,  /* fourth status byte */
    MEMBER_IMAGE = 0x04,   /* second status byte */
    BELOW_FIELD = 0x97,
    OFF_SCREEN = 0xE0
};

/* The member's figure upside down below himself: 24 lines down, the flip and the place
   among the layers changed for the moment. */
static u16 draw_reflection(u16 a)
{
    u16 member = W(HI(a), rd8(battle_nmi_scratch_6) & 3);
    u16 record = W(HI(a), rd8(member_record_offset + member));
    u16 down = rd16(member_y + record);
    u16 attributes;

    wr16(member_y + record, down + 24);
    attributes = rd16(member_priority + record);
    wr8(member_priority + record, (rd8(member_priority + record) & 0xCF) | 0xA0);
    (void)BattleGfxPutMemberSprites(rd8(battle_nmi_scratch_6));
    wr16(member_priority + record, attributes);
    wr16(member_y + record, down);
    return 0;
}

/*
 * @routine C1:297C BattleGfxDrawMember
 * WHAT IT DOES: Draws one party member with his damage number, the sign over his head,
 * his figure, reflection, trail and shadow; or in magitek armour.
 * HOW: Nothing is drawn for a member who is not there or whose status hides him. $64BA
 * says that the party rides in magitek armour, which has a drawing of its own and
 * neither sign nor trail. $619C has a bit for each member who is reflected. While
 * $62BD is set only the number is drawn, and its value is handed back in place of the
 * member's, so that the caller may take it for the member whose turn Image has.
 * WAITS: no.
 * Entry: a = the member, with bit 7. Exit: the same.
 */
u16 BattleGfxDrawMember(u16 a)
{
    u16 member = W(HI(a), LO(a) & 3);
    u16 record;
    u8 there, held, who;

    wr8(battle_nmi_scratch_1, rd8(number_bits + member));
    there = rd8(members_in_battle);
    there &= rd8(members_targetable_a);
    there &= rd8(battle_nmi_scratch_1);
    if (there == 0) {
        return a;
    }
    record = W(HI(a), rd8(member_record_offset + member));
    if (rd8(party_display_records + record) == NOBODY) {
        return a;
    }
    if ((rd8(party_display_records + 18 + record) & MEMBER_HIDDEN) != 0) {
        return a;
    }

    a = BattleGfxDrawNumber(a);
    wr8(battle_nmi_scratch_6, LO(a));
    held = rd8(figure_transfers_off);
    if (held != 0) {
        return W(HI(a), held);
    }
    who = rd8(battle_nmi_scratch_6);
    a = W(HI(a), who);
    if (rd8(party_in_armour) != 0) {
        a = BattleGfxPutMemberSprites(a);
        BattleGfxPickMemberPiece(a);
        a = BattleGfxDrawArmour(a);
        return W(HI(a), who);
    }

    a = BattleGfxPutMemberExtra(a);
    a = BattleGfxPutMemberSprites(a);
    who = LO(a);
    wr8(battle_nmi_scratch_6, who & 3);
    there = BattleGfxBitOfNumber(W(HI(a), who & 3)).a;
    there &= rd8(members_reflected);
    if (there != 0) {
        a = draw_reflection(a);
    }
    a = W(HI(a), who);
    BattleGfxPickMemberPiece(a);
    a = BattleGfxDrawTrail(a);
    return BattleGfxDrawMemberFoot(a);
}

/*
 * @routine C1:2A24 BattleGfxPickMemberPiece
 * WHAT IT DOES: Notes where in bank $7F the extra piece of a member's figure comes from,
 * which depends on the way he faces.
 * HOW: Bit 4 of $E9DA is the flip of the figure drawn last; it picks the first or the
 * second four entries at C2:BF43. The address goes to $E9D2, for the routine that
 * copies the piece.
 * WAITS: no.
 * Entry: a = the member. Exit: A unchanged.
 */
void BattleGfxPickMemberPiece(u16 a)
{
    u16 to = W(HI(a), (LO(a) & 3) << 1);
    u16 from;

    wr8(battle_nmi_scratch_6, rd8(member_drawn_layout) >> 1 & 0x08);
    from = W(HI(a), LO(to) + rd8(battle_nmi_scratch_6));
    wr8(countdown_tiles_from + to, rd8(countdown_places + from));
    wr8(countdown_tiles_from + 1 + to, rd8(countdown_places + 1 + from));
}

/* Copies the entries of two sprites. */
static void copy_two_sprites(u32 to, u32 from)
{
    for (u16 i = 0; i != 8; i += 2) {
        wr16(to + i, rd16(from + i));
    }
}

/*
 * @routine C1:2A47 BattleGfxDrawTrail
 * WHAT IT DOES: Draws the images a moving member leaves behind him.
 * HOW: Eight past places of his figure, two sprites each, are kept at $62D6, the newest
 * first. Every so many frames, by the mask at $62D5, they move on by one and the
 * two sprites just drawn go in front. Each frame shows four of the eight, the odd ones
 * and the even ones in turn.
 * WAITS: no.
 * Entry: a = the member; $62D3 = the one with the trail, $62D4 not 0 while it is on.
 * Exit: A's low byte unchanged.
 */
u16 BattleGfxDrawTrail(u16 a)
{
    u16 sprite, first;

    if ((LO(a) & 3) != rd8(trail_member)) {
        return a;
    }
    if (rd8(trail_on) == 0) {
        return a;
    }
    first = rd8(battle_clock);
    if ((first & rd8(trail_frame_mask)) == 0) {
        for (u16 image = 0x38; image != 0; image -= 8) {
            copy_two_sprites(trail_sprites + image, menu_kind + 2 + image);
        }
        sprite = (u16)(LO(rd16(battle_sprite_next)) - 2) << 2;
        copy_two_sprites(trail_sprites, sprite_table + sprite);
    }

    sprite = LO(rd16(battle_sprite_next)) * 4;
    first = (rd16(battle_clock) & 1) != 0 ? 8 : 0;
    copy_two_sprites(sprite_table + sprite, trail_sprites + first);
    copy_two_sprites(sprite_table + 8 + sprite, trail_sprites + 16 + first);
    copy_two_sprites(sprite_table + 16 + sprite, trail_sprites + 32 + first);
    copy_two_sprites(sprite_table + 24 + sprite, trail_sprites + 48 + first);
    wr8(battle_sprite_next, rd8(battle_sprite_next) + 8);
    return LO(a);
}

/*
 * @routine C1:2D8F BattleGfxDrawImage
 * WHAT IT DOES: Draws the second picture of a member who has the Image status.
 * HOW: $7B68 names the one member looked at this frame. $7B69 tells the drawing of the
 * figure that this is the second one, which it puts eight dots to the side.
 * WAITS: no.
 * Entry: a = low byte to keep. Exit: A's low byte unchanged.
 */
u16 BattleGfxDrawImage(u16 a)
{
    u16 member = W(HI(a), rd8(image_turn));
    u16 record, left;
    u8 there;

    wr8(battle_nmi_scratch_1, rd8(number_bits + member));
    there = rd8(members_in_battle);
    there &= rd8(members_targetable_a);
    there &= rd8(battle_nmi_scratch_1);
    if (there == 0) {
        return a;
    }
    record = W(HI(a), rd8(member_record_offset + member));
    if (rd8(party_display_records + record) == NOBODY) {
        return a;
    }
    if ((rd8(party_display_records + 18 + record) & MEMBER_HIDDEN) != 0) {
        return a;
    }
    if ((rd8(party_display_records + 20 + record) & MEMBER_IMAGE) == 0) {
        return a;
    }
    wr8(image_pass, 1);
    left = BattleGfxPutMemberSprites(W(HI(a), rd8(image_turn)));
    wr8(image_pass, 0);
    return W(HI(left), LO(a));
}

/* Sets the ninth bit of a sprite's place across in the list's high table. */
static void set_ninth_bit(u16 sprite)
{
    u8 at = rd8(sprite_high_group + sprite);
    u8 bits = rd8(sprite_high_bits + at);

    bits |= rd8(sprite_high_left + sprite);
    wr8(sprite_high_bits + at, bits);
}

/*
 * @routine C1:3172 BattleGfxDrawMemberFoot
 * WHAT IT DOES: Draws one more sprite sixteen lines below a member's upper edge and
 * behind him: the same tile for everybody, by its place most likely his shadow.
 * HOW: Tile $2C with the member's own flip and place among the layers. The step of 16
 * is added first and its carry, there only when the member is just above the screen, goes
 * into the next sum. The offset at $61D2, which the figure in armour adds, is left out.
 * Below line $97 it is held at $97, under the windows.
 * WAITS: no.
 * Entry: a = the member. Exit: A's low byte unchanged.
 */
u16 BattleGfxDrawMemberFoot(u16 a)
{
    u16 record = W(HI(a), rd8(member_record_offset + W(HI(a), LO(a) & 3)));
    u16 sprite, across, down;
    bool carry = false;
    u8 line;

    wr8(battle_nmi_scratch_12, 0);
    wr8(battle_nmi_scratch_12 + 1, rd8(member_priority + record));
    sprite = (u16)(W(HI(a), rd8(battle_sprite_next)) << 2);
    across = rd16(member_x + record);
    across += rd16(member_leap_x + record);
    across += rd16(member_shift_x_b + record);
    wr16(battle_nmi_scratch_6, across);
    down = add16(rd16(member_y + record), 16, &carry);
    down = add16(down, rd16(member_leap_y + record), &carry);
    wr16(battle_nmi_scratch_7, down);
    wr16(battle_nmi_scratch_12, rd16(battle_nmi_scratch_12) | 0x0C2C);

    wr8(sprite_table + sprite, rd8(battle_nmi_scratch_6));
    if ((rd8(battle_nmi_scratch_6 + 1) & 1) != 0) {
        set_ninth_bit(sprite);
    }
    if ((rd8(battle_nmi_scratch_7 + 1) & 1) != 0) {
        line = rd8(battle_nmi_scratch_7);
        if (line < OFF_SCREEN) {
            line = BELOW_FIELD;
        }
    } else {
        line = rd8(battle_nmi_scratch_7);
        if (line >= BELOW_FIELD) {
            line = BELOW_FIELD;
        }
    }
    wr8(sprite_table + 1 + sprite, line);
    wr16(sprite_table + 2 + sprite, rd16(battle_nmi_scratch_12));
    inc8(battle_sprite_next);
    return LO(a);
}
