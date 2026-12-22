/* Where the party stands on the battlefield, and setting it out when a battle begins. */
#include "ff6.h"

enum {
    MEMBERS = 4,
    MEMBER_BYTES = 0x20,
    ALL_MEMBER_BYTES = MEMBERS * MEMBER_BYTES,
    NOBODY = 0xFF,
    MIRRORED = 0x40
};

/* If a member's place across the ground has changed, works out where on the screen that
   is. `ground_shown` holds the place `screen_x` was last worked out for. */
static u16 follow_ground_place(u16 a, u32 ground, u32 ground_shown, u32 line, u32 screen_x)
{
    u16 now = rd16(ground);
    struct r_a16_x16 r;

    if (now == rd16(ground_shown)) {
        return a;
    }
    wr16(ground_shown, now);
    wr16(battle_nmi_scratch_6, now);
    wr8(battle_nmi_scratch_1, rd8(line));
    r = BattleGfxGroundToScreen();
    wr16(screen_x, r.x);
    return r.a;
}

/*
 * @routine C1:3A23 BattleGfxPlaceParty
 * WHAT IT DOES: Turns each party member's place across the ground into a place on the
 * screen, if it has changed.
 * HOW: $61C9 in the member's 32 bytes is the place, $61CB the one last seen, $61B9 the
 * line he stands on, $61B7 the result.
 * WAITS: no.
 * Entry: A, only handed on. Exit: 0 if anybody was moved, else A as it came.
 */
u16 BattleGfxPlaceParty(u16 a)
{
    a = follow_ground_place(a, member_ground_x, member_ground_x_shown, member_y, member_x);
    a = follow_ground_place(a, member_1_ground_x, member_1_ground_x_shown, member_1_y, member_1_x);
    a = follow_ground_place(a, member_2_ground_x, VER(member_2_ground_x_shown, jp_member_2_ground_x_shown), member_2_y, member_2_x);
    a = follow_ground_place(a, member_3_ground_x, member_3_ground_x_shown, member_3_y, member_3_x);
    return a;
}

/*
 * @routine C1:3A84 BattleGfxGroundToScreen
 * WHAT IT DOES: Where on the screen a place on the ground is: the nearer the line is to
 * the bottom of the screen, the farther apart things stand.
 * HOW: The place is measured from $100, the middle. That way times the line plus 104,
 * over 256, is added to $78, the middle for a sprite. The multiplier takes only plain
 * numbers, so one to the left is turned over before and after.
 * WAITS: no.
 * Entry: $36 the place, 9 bits; $2C the line. Exit: A 0; X the place on the screen.
 */
struct r_a16_x16 BattleGfxGroundToScreen(void)
{
    enum { MIDDLE = 0x0100, LINES_ABOVE = 0x68, SCREEN_MIDDLE = 0x78 };
    u16 way;

    wr8(battle_nmi_scratch_1 + 1, 0);
    wr8(battle_nmi_scratch_1, (u8)(rd8(battle_nmi_scratch_1) + LINES_ABOVE));
    wr16(battle_nmi_scratch_2, (rd16(battle_nmi_scratch_6) & 0x01FF) - MIDDLE);
    way = rd16(battle_nmi_scratch_2);
    if ((way & 0x8000) != 0) {
        wr16(battle_nmi_scratch_2, (u16)~way);
        BattleGfxMultiplyWordByByte();
        way = (u16)~rd16(battle_nmi_scratch_3 + 1);
    } else {
        BattleGfxMultiplyWordByByte();
        way = rd16(battle_nmi_scratch_3 + 1);
    }
    return (struct r_a16_x16){ 0, (u16)(way + SCREEN_MIDDLE) };
}

/* The lines the four members stand on and the way they face, by the kind of formation.
   Battle background $2C has lines of its own. `high` goes into the indexes. */
static void set_party_lines(u8 high)
{
    enum { SPECIAL_BACKGROUND = 0x2C, SPECIAL_ROW = 4 };
    u8 kind = rd8(battle_background_shown) == SPECIAL_BACKGROUND ? SPECIAL_ROW : rd8(battle_formation_kind);
    u16 row = W(high, kind << 2);

    wr16(member_y, W(high, rd8(member_lines + row)));
    wr16(member_1_y, W(high, rd8(member_lines + 1 + row)));
    wr16(member_2_y, W(high, rd8(member_lines + 2 + row)));
    wr16(member_3_y, W(high, rd8(member_lines + 3 + row)));
    wr8(member_flips, rd8(formation_flips + row));
    wr8(member_1_flips, rd8(formation_flips + 1 + row));
    wr8(member_2_flips, rd8(formation_flips + 2 + row));
    wr8(member_3_flips, rd8(formation_flips + 3 + row));
}

#if !JP
/*
 * @routine C1:3ABB BattleGfxSetOutPartyLines
 * WHAT IT DOES: Puts the party members on their lines, facing the right way, then goes on
 * to the rest of setting out the party.
 * HOW: The tables at C2:CF03 and C2:E43E have a row for each of the four kinds of
 * formation, $201F, and one more for battle background $2C, which reads past the end of
 * the second table. The Japanese version does the same in the middle of
 * BattleGfxSetOutParty.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the indexes. Exit: $80.
 */
u16 BattleGfxSetOutPartyLines(u16 a)
{
    set_party_lines(HI(a));
    return BattleGfxSetOutParty();
}
#endif

/* One member's look: remembered at `look_shown`, its tiles unpacked to `tiles`. */
static u16 load_member_look(u16 a, u8 member, u32 look, u32 look_shown, u16 tiles)
{
    u8 number;

    wr8(display_scratch_1, member);
    number = rd8(look);
    wr8(look_shown, number);
    return BattleGfxLoadLook(W(HI(a), number), tiles);
}

/* A member's place across the ground. Whoever stands in the back row, which a flag that is
   not 0 says and which then becomes 1, stands a little farther from the enemy. */
static void set_ground_place(u32 ground, u32 ground_shown, u32 back_row, u32 place, u32 step)
{
    u16 x = rd16(place);

    wr16(ground, x);
    wr16(ground_shown, x + 1);
    if ((rd16(back_row) & 0x00FF) != 0) {
        wr8(back_row, 1);
        x = rd16(ground);
        x += rd16(step);
        wr16(ground, x);
    }
}

/*
 * @routine C1:3B08 BattleGfxSetOutParty
 * WHAT IT DOES: Sets out the party for a battle: looks, places, palettes and poses.
 * HOW: Each member has 32 bytes from $61B7 on. The kind of formation, $201F, picks the
 * places across from C2:CF17 and the back row's step from C2:CEE3. The remembered place
 * at $61CB is made one off, so that the first pass works out the screen place. In
 * formations $23E and $23F the first member stands on line $68. $6246 has a place and a
 * line for each member that take the tables' place where the first is not $FFFF. The
 * members get sprite palettes 4 to 7 and pose row 6, and the frame counter starts
 * again.
 * WAITS: no.
 * Entry: nothing. Exit: $80.
 */
u16 BattleGfxSetOutParty(void)
{
    enum {
        FORMATION_A = 0x023E,
        FORMATION_B = 0x023F,
        FORMATION_LINE = 0x0068,
        SPRITE_PRIORITY_3 = 0x30,
        FIRST_POSE_ROW = 6,
        NO_PLACE = 0xFFFF
    };
    u16 a, row, x;
    u8 kind;

    a = BattleGfxBuildSpriteBitTables();
    a = load_member_look(a, 0, party_display_records, member_look_shown, 0x0000);
    a = load_member_look(a, 1, party_display_records + 32, member_look_shown + 1, 0x2000);
    a = load_member_look(a, 2, party_display_records + 64, member_look_shown + 2, 0x4000);
    a = load_member_look(a, 3, party_display_records + 96, member_look_shown + 3, 0x6000);
    wr8(display_scratch_8, 0xD0);

    kind = rd8(battle_formation_kind);
    row = W(HI(a), kind << 2);
    wr8(member_facing_right, rd8(formation_sides + row));
    wr8(member_facing_right + 1, rd8(formation_sides + 1 + row));
    wr8(member_facing_right + 2, rd8(formation_sides + 2 + row));
    wr8(member_facing_right + 3, rd8(formation_sides + 3 + row));

    kind = rd8(battle_formation_kind);
    row = W(HI(a), kind << 3);
    set_ground_place(member_ground_x, member_ground_x_shown, member_row, member_ground_places + row, back_row_steps + row);
    set_ground_place(member_1_ground_x, member_1_ground_x_shown, party_display_records + 55, member_ground_places + 2 + row, back_row_steps + 2 + row);
    set_ground_place(member_2_ground_x, VER(member_2_ground_x_shown, jp_member_2_ground_x_shown), party_display_records + 87, member_ground_places + 4 + row, back_row_steps + 4 + row);
    set_ground_place(member_3_ground_x, member_3_ground_x_shown, party_display_records + 119, member_ground_places + 6 + row, back_row_steps + 6 + row);
    wr16(member_shift_y_b + 1, 0);
    wr16(member_1_shift_y_b + 1, 0);
    wr16(member_2_shift_y_b + 1, 0);
    wr16(member_3_shift_y_b + 1, 0);
#if JP
    set_party_lines(0);
#endif

    x = rd16(battle_formation);
    if (x == FORMATION_A || x == FORMATION_B) {
        wr16(member_y, FORMATION_LINE);
    }
    for (u16 member = 0; member != MEMBERS; member++) {
        u16 slot = member * MEMBER_BYTES;

        x = rd16(member_places_given + member * 4);
        if (x != NO_PLACE) {
            wr16(member_ground_x + slot, x + 0x0080);
            wr16(member_y + slot, rd16(member_places_given + 2 + member * 4));
        }
    }

    wr8(member_palette, 0x08);
    wr8(member_1_palette, 0x0A);
    wr8(member_2_palette, 0x0C);
    wr8(member_3_palette, 0x0E);
    wr8(member_priority, SPRITE_PRIORITY_3);
    wr8(member_1_priority, SPRITE_PRIORITY_3);
    wr8(member_2_priority, SPRITE_PRIORITY_3);
    wr8(member_3_priority, SPRITE_PRIORITY_3);
    wr8(member_usual_pose_row, FIRST_POSE_ROW);
    wr8(member_1_usual_pose_row, FIRST_POSE_ROW);
    wr8(member_2_usual_pose_row, FIRST_POSE_ROW);
    wr8(member_3_usual_pose_row, FIRST_POSE_ROW);
    x = rd16(zero_word); /* the zero word */
    wr16(member_asked_pose_row, x);
    wr16(member_1_asked_pose_row, x);
    wr16(member_2_asked_pose_row, x);
    wr16(member_3_asked_pose_row, x);
    wr8(battle_frame_count, 0);
    return BattleGfxStaggerSteps(0);
}

/*
 * @routine C1:3CA5 BattleGfxStaggerSteps
 * WHAT IT DOES: Starts the four members' step counters two apart, so that they do not
 * move in time with each other, and goes on to look for an empty place in the party.
 * HOW: $61C2 in each member's 32 bytes.
 * WAITS: no.
 * Entry: the first counter's value. Exit: $80.
 */
u16 BattleGfxStaggerSteps(u8 a)
{
    wr8(member_step_count, a);
    wr8(member_1_step_count, (u8)(a + 2));
    wr8(member_2_step_count, (u8)(a + 4));
    wr8(member_3_step_count, (u8)(a + 6));
    return BattleGfxFindEmptyPlace(0, 0, 0);
}

/*
 * @routine C1:3CBA BattleGfxFindEmptyPlace
 * WHAT IT DOES: Looks for the first of the party's four places that nobody has.
 * HOW: $2EAE is $FF for nobody. The loop's end is in BattleGfxFindEmptyPlaceNext, which
 * comes back here.
 * WAITS: no.
 * Entry: X the offset of the place looked at, 32 bytes each; Y its number; the high byte
 * of A, always 0, goes into the next offset. Exit: $80.
 */
u16 BattleGfxFindEmptyPlace(u16 a, u16 x, u16 y)
{
    u8 look = rd8(party_display_records + x);

    if (look == NOBODY) {
        return BattleGfxUseSparePalette(W(HI(a), look), y);
    }
    x = W(HI(a), LO(x) + MEMBER_BYTES);
    return BattleGfxFindEmptyPlaceNext(x, x, (u16)(y + 1), x == ALL_MEMBER_BYTES);
}

/*
 * @routine C1:3CCA BattleGfxFindEmptyPlaceNext
 * WHAT IT DOES: The end of the loop that looks for an empty place: goes round again, or
 * takes place 0 if all four are filled.
 * HOW: A branch back, or on.
 * WAITS: no.
 * Entry: A, X and Y for the next round; Z set after the last place. Exit: $80.
 */
u16 BattleGfxFindEmptyPlaceNext(u16 a, u16 x, u16 y, bool z)
{
    if (!z) {
        return BattleGfxFindEmptyPlace(a, x, y);
    }
    return BattleGfxUseSparePalette(0, 0);
}

/*
 * @routine C1:3CCE BattleGfxUseSparePalette
 * WHAT IT DOES: Notes the sprite palette of the party's empty place as free for other
 * things, and turns round the members who face the other way.
 * HOW: $64D4 gets the palette as attribute bits, from C2:E45E. While $64BA is set the 12
 * colours at C2:CFD4 go into that palette, both copies. Then a bit of $2F47 for each
 * member turns over his mirroring at $61BE and his side at $7B10.
 * WAITS: no.
 * Entry: Y the empty place, 0 to 3; the high byte of A, always 0, goes into the index.
 * Exit: $80.
 */
u16 BattleGfxUseSparePalette(u16 a, u16 y)
{
    enum { COLOUR_BYTES = 0x18 };
    u16 to, slot;
    u8 v;

    wr8(spare_sprite_palette, rd8(member_sprite_palettes + y));
    to = W(HI(a), LO(y) << 5);
    if (rd8(party_in_armour) != 0) {
        u16 from = 0;

        wr8(display_scratch_1, COLOUR_BYTES);
        do {
            v = rd8(spare_palette_colours + from);
            wr8(member_colours_plain + to, v);
            wr8(member_palettes + to, v);
            from++;
            to++;
        } while (dec8(display_scratch_1) != 0);
    }

    wr8(display_scratch_1, rd8(members_turned_round));
    slot = 0;
    for (u16 member = 0; member != MEMBERS; member++) {
        u8 turned = rd8(display_scratch_1);

        wr8(display_scratch_1, turned >> 1);
        if ((turned & 1) != 0) {
            wr8(member_facing_right + member, rd8(member_facing_right + member) ^ 1);
            wr8(member_flips + slot, rd8(member_flips + slot) ^ MIRRORED);
        }
        slot += MEMBER_BYTES;
    }
    return slot;
}

/*
 * @routine C1:3D20 BattleGfxRedoPartySetOut
 * WHAT IT DOES: Sets out the party again.
 * HOW: A call and nothing else.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into indexes. Exit: nothing.
 */
void BattleGfxRedoPartySetOut(u16 a)
{
#if JP
    (void)a;
    (void)BattleGfxSetOutParty();
#else
    (void)BattleGfxSetOutPartyLines(a);
#endif
}

/*
 * @routine C1:3D24 BattleGfxStartParty
 * WHAT IT DOES: Sets out the party when the battle display starts, and brings all four
 * members' colours and status pictures up to date at once.
 * HOW: The two routines for that do one member a call and are meant for the frame
 * interrupt, so they are called four times here with the frame counters at $98 and $0E
 * moved on by hand, the first beginning one back.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into indexes. Exit: nothing.
 */
void BattleGfxStartParty(u16 a)
{
#if JP
    (void)a;
    a = BattleGfxSetOutParty();
#else
    a = BattleGfxSetOutPartyLines(a);
#endif
    a = BattleGfxPlaceParty(a);
    dec8(battle_frame_count);
    for (u8 left = MEMBERS; left != 0; left--) {
        a = BattleGfxShowStatusColours(W(HI(a), left));
        a = BattleGfxShowStatusPicture(a);
        inc8(battle_frame_count);
        inc8(battle_clock);
    }
}
