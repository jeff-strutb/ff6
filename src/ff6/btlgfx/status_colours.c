/* The party members' colours as their status changes them. */
#include "ff6.h"

/* Each member has 32 bytes of plain colours at $81AD and 32 to be shown at $7F80, here
   from their second colour on; the first stays as it is. */
enum {
    SHOWN_COLOUR_1 = VER(member_palettes + 2, jp_member_palettes + 2),
    SHOWN_COLOUR_7 = VER(member_palettes + 14, jp_member_palettes + 14)
};

/* What is set in the shown status: $36 first byte, $37 second, $38 third, $39 fourth. */
enum {
    ZOMBIE = 0x02,
    POISON = 0x04,
    PETRIFY = 0x40,
    BERSERK = 0x10,
    SLOW = 0x04,
    HASTE = 0x08,
    STOP = 0x10,
    SHELL = 0x20,
    SAFE = 0x40,
    REFLECT = 0x80,
    FREEZE = 0x02
};

/* Entries of the colours at C2:E3BA that an outline glows in. */
enum { GLOW_REFLECT, GLOW_SAFE, GLOW_SHELL, GLOW_HASTE, GLOW_SLOW, GLOW_CHANGE, GLOW_STOP = 7 };

/* Eleven fixed colours in place of the second to the twelfth; the last byte copied. */
static u8 show_fixed_colours(u32 from, u16 member)
{
    u8 value = 0;

    for (u16 i = 0; i != 0x16; i++) {
        value = rd8(from + i);
        wr8(SHOWN_COLOUR_1 + (u16)(member + i), value);
    }
    return value;
}

/*
 * @routine C1:2DD0 BattleGfxShowStatusColours
 * WHAT IT DOES: Sets one party member's colours for this frame by his status, one member a
 * frame in turn.
 * HOW: Starts from the plain colours. While a change of his figure is under way, which
 * $61CD counts down by two, the outline glows in that colour and nothing else counts; at
 * 0 the next change may start. Petrify and freeze each have a set of fixed colours.
 * Poison, zombie and berserk change two skin colours, the first of them alone. Failing
 * those the outline glows for the first of reflect, safe, shell, stop, haste and slow.
 * WAITS: no.
 * Entry: a = high byte always 0. Exit: the last value used, not looked at.
 */
u16 BattleGfxShowStatusColours(u16 a)
{
    u16 member = W(HI(a), ((rd8(battle_frame_count) + 1) & 3) << 5);
    u8 left, status;

    for (u16 i = 0; i != 0x18; i++) {
        wr8(member_palettes + (u16)(member + i), rd8(member_colours_plain + (u16)(member + i)));
    }
    left = rd8(member_change_count + member);
    if (left != 0) {
        left -= 2;
        wr8(member_change_count + member, left);
        if (left == 0) {
            wr8(member_change_busy, 0);
        }
        return BattleGfxGlowForChange(W(HI(a), GLOW_CHANGE), member);
    }

    wr16(battle_nmi_scratch_6, rd16(party_display_records + 19 + member));
    wr16(battle_nmi_scratch_7, rd16(party_display_records + 21 + member));
    if ((rd8(battle_nmi_scratch_6) & PETRIFY) != 0) {
        return show_fixed_colours(petrify_colours, member);
    }
    if ((rd8(battle_nmi_scratch_7 + 1) & FREEZE) != 0) {
        (void)show_fixed_colours(freeze_colours, member);
    }
    if ((rd8(battle_nmi_scratch_6) & POISON) != 0) {
        return BattleGfxShowSkinColours(0, member);
    }
    if ((rd8(battle_nmi_scratch_6) & ZOMBIE) != 0) {
        return BattleGfxShowSkinColours(1, member);
    }
    if ((rd8(battle_nmi_scratch_6 + 1) & BERSERK) != 0) {
        return BattleGfxShowSkinColours(2, member);
    }
    status = rd8(battle_nmi_scratch_7);
    if ((status & REFLECT) != 0) {
        return BattleGfxGlowForStatus(GLOW_REFLECT, member);
    }
    if ((status & SAFE) != 0) {
        return BattleGfxGlowForStatus(GLOW_SAFE, member);
    }
    if ((rd8(battle_nmi_scratch_7) & SHELL) != 0) {
        return BattleGfxGlowForStatus(GLOW_SHELL, member);
    }
    if ((rd8(battle_nmi_scratch_7) & STOP) != 0) {
        return BattleGfxGlowForStatus(GLOW_STOP, member);
    }
    if ((rd8(battle_nmi_scratch_7) & HASTE) != 0) {
        return BattleGfxGlowForStatus(GLOW_HASTE, member);
    }
    if ((rd8(battle_nmi_scratch_7) & SLOW) != 0) {
        return BattleGfxGlowForStatus(GLOW_SLOW, member);
    }
    return 0;
}

/*
 * @routine C1:2EB2 BattleGfxGlowForChange
 * WHAT IT DOES: Makes a member's outline glow while his figure changes.
 * HOW: The countdown of the change is the clock of the glow, four times as fast. Runs on
 * into BattleGfxGlow.
 * WAITS: no.
 * Entry: a = which colour, y = the member's offset. Exit: 0.
 */
u16 BattleGfxGlowForChange(u16 a, u16 y)
{
    wr8(battle_nmi_scratch_1, (rd8(member_change_count + y) << 2) + 0x40);
    return BattleGfxGlow(a, y);
}

/*
 * @routine C1:2EC0 BattleGfxGlowForStatus
 * WHAT IT DOES: Makes a member's outline glow for a status.
 * HOW: The frame counter is the clock. Runs on into BattleGfxGlow.
 * WAITS: no.
 * Entry: a = which colour, y = the member's offset. Exit: 0.
 */
u16 BattleGfxGlowForStatus(u16 a, u16 y)
{
    wr8(battle_nmi_scratch_1, rd8(battle_clock));
    return BattleGfxGlow(a, y);
}

/*
 * @routine C1:2EC6 BattleGfxGlow
 * WHAT IT DOES: Sets the outline colour of a member to a hue that swells and fades.
 * HOW: The clock's bits 2 to 5 give the depth, 0 to 30, and bit 6 whether it goes up or
 * down. The two low bits, added in from C2:E3AA, set the four members apart, whose
 * turns come one a frame. Then the depth is taken off all three parts of the hue at
 * C2:E3BA, none below 0.
 * WAITS: no.
 * Entry: a = which colour, y = the member's offset, $2C = the clock. Exit: 0.
 */
u16 BattleGfxGlow(u16 a, u16 y)
{
    u8 clock = rd8(glow_member_step + W(HI(a), rd8(battle_nmi_scratch_1) & 3));
    u8 depth;

    clock += rd8(battle_nmi_scratch_1);
    wr8(battle_nmi_scratch_6, clock);
    depth = (clock & 0x3C) >> 1;
    wr8(battle_nmi_scratch_1, depth);
    if ((clock & 0x40) != 0) {
        wr8(battle_nmi_scratch_1, 0x1F - depth);
    }
    wr8(battle_nmi_scratch_1 + 1, 0);
    BattleGfxSpreadAmount();
    wr16(SHOWN_COLOUR_1 + y, BattleGfxDarkenColour(rd16(glow_colours + W(HI(a), LO(a) << 1))));
    return 0;
}

/*
 * @routine C1:2F0A BattleGfxShowSkinColours
 * WHAT IT DOES: Sets the two skin colours of a member for a status.
 * HOW: Pairs of colours at C2:E3AE: poison, zombie, berserk.
 * WAITS: no.
 * Entry: a = which pair, y = the member's offset. Exit: 0.
 */
u16 BattleGfxShowSkinColours(u16 a, u16 y)
{
    u16 pair = W(HI(a), LO(a) << 2);

    wr16(member_palettes + 12 + y, rd16(status_skin_colours + pair));
    wr16(SHOWN_COLOUR_7 + y, rd16(status_skin_colours + 2 + pair));
    return 0;
}
