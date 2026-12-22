/* The battle menu's lists on screen, one frame of each: spells, the esper above them, lores,
   rages, dances, Magitek attacks, things to throw and tools. */
#include "ff6.h"

/*
 * Each list keeps a member's place in three arrays, one byte a member: the row at the top of the
 * window, the row in it, and the column. The frame goes the same way for all: move the cursor
 * ($0036 to $003C, C1:80D8), scroll if it left the window, take the entry with A, leave with B, and
 * else show the hand ($88E3 to $88E5) and the mark that says how far the list is scrolled.
 */
enum {
    BUTTON_A = 0x80,
    BUTTON_B = 0x80,
    BARRED = 0x80,
    NOTHING = 0xFF,
    TARGET_ONE_SIDE_ONLY = 0x02,
    TARGET_ENEMIES = 0x40,
    COMMAND_MAGIC = 0x02,
    COMMAND_TWO_SPELLS = 0x17,
    COMMAND_SUMMON = 0x19,
    LAST_COLUMN = 1
};

/* The hand's column, given by its place, and row, from the member's array at `rows`. */
static struct r_a16_c show_hand(u32 columns, u16 column, u32 rows, u16 member, u8 high, bool c)
{
    u16 row;
    u8 hand_y;

    wr8(menu_hand_x, rd8(columns + column));
    row = W(high, rd8(rows + member));
    hand_y = rd8(list_hand_rows + row);
    wr8(menu_hand_y, hand_y);
    inc8(hand_cursors);
    return (struct r_a16_c){W(high, hand_y), c};
}

/* The mark beside the list: its height is the top row times `step`, in 1/256 lines. */
static struct r_a16_c show_scroll_mark(u32 tops, u16 member, u8 last_top, u16 step)
{
    u8 top;

    wr8(battle_nmi_scratch_6, last_top);
    wr16(battle_nmi_scratch_2, step);
    top = rd8(tops + member);
    return BattleGfxPlaceListBar(top, top == 0);
}

/* The menu is asked to close: the list's closing state. */
static struct r_a16_c close_list(u8 state, u16 a, bool c)
{
    wr8(menu_steps, state);
    return (struct r_a16_c){W(HI(a), state), c};
}

/* The moved cursor goes back into the member's arrays. */
static void keep_cursor(u32 columns, u32 rows, u16 member)
{
    wr8(columns + member, rd8(battle_nmi_scratch_6));
    wr8(rows + member, rd8(battle_nmi_scratch_6 + 1));
}

/*
 * @routine C1:8142 BattleGfxSpellList
 * WHAT IT DOES: One frame of the spell list, for one spell or for two in a turn.
 * HOW: Up from the first row leads to the esper, if the member has one that may be called and
 * this is not the list for two spells. The entry's bit 7 at $2093 bars a spell. A spell that is
 * aimed at the party goes through one more menu state before the target cursor. $6178 is what
 * the spell costs, for the number on screen.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxSpellList(u16 a, bool c)
{
    enum { CLOSING = 0x14, LAST_TOP = VER(0x17, 0x0E) };
    u16 member;
    struct r_a16_x16_c spell;
    struct r_a16_c mark;
    bool keep = true;
    u16 column;
    u8 scroll;

    wr8(scroll_mark_shown, 0);
    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
    wr8(battle_nmi_scratch_6, rd8(spell_list_column + member));
    wr8(battle_nmi_scratch_6 + 1, rd8(spell_list_row + member));
    wr8(battle_nmi_scratch_7, rd8(spell_list_top + member));
    wr8(battle_nmi_scratch_7 + 1, VER(1, 2));
    (void)BattleGfxMoveListCursor(c);
    scroll = rd8(battle_nmi_scratch_9);
    if (scroll & 0x80) {
        u8 top = rd8(spell_list_top + member);

        if (top != 0) {
            top--;
            wr8(spell_list_top + member, top);
            inc8(sound_hand_moves_asked);
            a = BattleGfxScrollSpellsUp(W(HI(a), top));
        } else {
            inc8(sound_hand_moves_asked);
            if (rd8(two_targets_wanted) == 0) {
                struct r_a16_x16_c esper = BattleGfxEsperBarred(W(HI(a), 0));

                if (!esper.c) {
                    return BattleGfxOpenEsper();
                }
                a = esper.a;
            }
        }
    } else if (scroll != 0) {
        u8 top = rd8(spell_list_top + member);

        if (top == LAST_TOP) {
            keep = false;
        } else {
            top++;
            wr8(spell_list_top + member, top);
            inc8(sound_hand_moves_asked);
            a = BattleGfxScrollSpellsDown(W(HI(a), top));
        }
    }
    if (keep) {
        keep_cursor(spell_list_column, spell_list_row, member);
    }

    if (rd8(battle_pad_repeating) & BUTTON_A) {
        spell = BattleGfxPlaceOfSpell(a);
        a = spell.a;
        if (rd8(VER(spell_entries + 1, jp_spell_entries + 1) + spell.x) & BARRED) {
            inc8(sound_refused_asked);
        } else {
            struct r_y16_c record;
            u8 command;
            u8 flags;

            inc8(sound_chosen_asked);
            record = BattleGfxCommandRecord(a);
            command = rd8(two_targets_wanted) != 0 ? COMMAND_TWO_SPELLS : COMMAND_MAGIC;
            wr8(command_records + 1 + record.y, command);
            spell = BattleGfxPlaceOfSpell(W(HI(a), command));
            wr8(chosen_action, rd8(VER(spell_entries, jp_spell_entries) + spell.x));
            wr8(target_list_behind, 1);
            flags = rd8(spell_entries + VER(2, -214) + spell.x);
            wr8(targeting_flags, flags);
            if ((flags & TARGET_ENEMIES) == 0) {
                c = BattleGfxStepOpenTargetNames(W(HI(spell.a), 0));
                return (struct r_a16_c){W(HI(spell.a), 0), c};
            }
            return BattleGfxOpenTargets(W(HI(spell.a), TARGET_ENEMIES), spell.c);
        }
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseSpells();
    }
    spell = BattleGfxPlaceOfSpell(a);
    wr8(cost_shown, rd8(spell_entries + VER(3, -213) + spell.x));
    mark = show_scroll_mark(spell_list_top, member, LAST_TOP, VER(0x0190, 0x0292));
    column = W(HI(mark.a), rd8(spell_list_column + member));
    return show_hand(spell_hand_columns, column, spell_list_row, member, HI(mark.a), mark.c);
}

/*
 * @routine C1:82B0 BattleGfxEsperWindow
 * WHAT IT DOES: One frame of the esper's own row above the spell list.
 * HOW: Down or right leads back to the spells, right to the first column. A files the Summon
 * command with the esper and goes to the target cursor.
 * WAITS: no.
 * Entry: the carry is handed back if nothing is done; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxEsperWindow(u16 a, bool c)
{
    enum { CLOSING = 0x15, PAD_DOWN = 4, PAD_RIGHT = 1, HAND_X = 0x38, HAND_Y = 0xA8 };
    u8 pad;

    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    pad = rd8(battle_pad_repeating + 1) & (PAD_DOWN | PAD_RIGHT);
    if (pad != 0) {
        inc8(sound_hand_moves_asked);
        if (pad & PAD_RIGHT) {
            wr8(spell_list_column + rd16(menu_member), 0);
        }
        c = BattleGfxStepCloseEsper(a);
        return (struct r_a16_c){W(HI(a), 0), c};
    }
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_a16_x16_c esper = BattleGfxEsperBarred(a);

        a = esper.a;
        c = esper.c;
        if (!esper.c) {
            struct r_y16_c record;
            u8 flags;

            inc8(sound_chosen_asked);
            record = BattleGfxCommandRecord(a);
            wr8(command_records + 1 + record.y, COMMAND_SUMMON);
            wr8(chosen_action, rd8(member_spell_lists + esper.x));
            flags = rd8(member_spell_lists + 2 + esper.x);
            wr8(targeting_flags, flags);
            return BattleGfxOpenTargets(W(HI(a), flags), record.c);
        }
        inc8(sound_refused_asked);
    }
    wr8(menu_hand_x, HAND_X);
    wr8(menu_hand_y, HAND_Y);
    inc8(hand_cursors);
    return (struct r_a16_c){W(HI(a), HAND_Y), c};
}

/*
 * @routine C1:8305 BattleGfxLoreList
 * WHAT IT DOES: One frame of the Lore list.
 * HOW: One column in the US version, two in the Japanese one. Choosing makes the cursor's sound,
 * not the one of a choice as in the other lists. $6178 is what the lore costs. The scroll mark
 * takes 8 for the last top row, which is right only for the Japanese list; the US one goes to 20.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxLoreList(u16 a, bool c)
{
    enum { CLOSING = 0x1A, LAST_TOP = VER(0x14, 0x08), MARK_LAST_TOP = 0x08 };
    u16 member;
    struct r_a16_x16_c lore;
    struct r_a16_c mark;
    bool keep = true;
    u16 column;
    u8 scroll;

    wr8(hand_cursors, 0);
    wr8(scroll_mark_shown, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
#if JP
    wr8(battle_nmi_scratch_6, rd8(lore_list_column + member));
#else
    wr8(battle_nmi_scratch_6, 0);
#endif
    wr8(battle_nmi_scratch_6 + 1, rd8(lore_list_row + member));
    wr8(battle_nmi_scratch_7, rd8(lore_list_top + member));
    wr8(battle_nmi_scratch_7 + 1, VER(0, LAST_COLUMN));
    (void)BattleGfxMoveListCursor(c);
    scroll = rd8(battle_nmi_scratch_9);
    if (scroll != 0) {
        bool up = (scroll & 0x80) != 0;
        u8 top = rd8(lore_list_top + member);

        if (top == (up ? 0 : LAST_TOP)) {
            keep = false;
        } else {
            top = (u8)(up ? top - 1 : top + 1);
            wr8(lore_list_top + member, top);
            inc8(sound_hand_moves_asked);
            a = up ? BattleGfxScrollLoresUp(W(HI(a), top)) : BattleGfxScrollLoresDown(W(HI(a), top));
        }
    }
    if (keep) {
        keep_cursor(lore_list_column, lore_list_row, member);
    }

    if (rd8(battle_pad_repeating) & BUTTON_A) {
        lore = BattleGfxPlaceOfLore(a);
        a = lore.a;
        if (rd8(lore_entries + 1 + lore.x) & BARRED) {
            inc8(sound_refused_asked);
        } else {
            u8 flags;

            inc8(sound_hand_moves_asked);
            wr8(chosen_action, rd8(lore_entries + lore.x));
            flags = rd8(lore_entries + 2 + lore.x);
            wr8(targeting_flags, flags);
            return BattleGfxOpenTargets(W(HI(a), flags), lore.c);
        }
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseLore();
    }
    lore = BattleGfxPlaceOfLore(a);
    wr8(cost_shown, rd8(lore_entries + 3 + lore.x));
    mark = show_scroll_mark(lore_list_top, member, MARK_LAST_TOP, VER(0x01CD, 0x0480));
#if JP
    column = W(HI(mark.a), rd8(lore_list_column + member));
#else
    mark.a = 0;
    column = 0;
#endif
    return show_hand(lore_hand_columns, column, lore_list_row, member, HI(mark.a), mark.c);
}

/*
 * @routine C1:84C3 BattleGfxRageList
 * WHAT IT DOES: One frame of the Rage list.
 * HOW: Two columns, 128 rows. An entry of $FF is empty and refused. The rage is aimed at the one
 * who acts.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxRageList(u16 a, bool c)
{
    enum { CLOSING = 0x1D, LAST_TOP = 0x7C };
    u16 member;
    struct r_a16_c mark;
    bool keep = true;
    u16 column;
    u8 scroll;

    wr8(hand_cursors, 0);
    wr8(scroll_mark_shown, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
    wr8(battle_nmi_scratch_6, rd8(rage_list_column + member));
    wr8(battle_nmi_scratch_6 + 1, rd8(rage_list_row + member));
    wr8(battle_nmi_scratch_7, rd8(rage_list_top + member));
    wr8(battle_nmi_scratch_7 + 1, LAST_COLUMN);
    (void)BattleGfxMoveListCursor(c);
    scroll = rd8(battle_nmi_scratch_9);
    if (scroll != 0) {
        bool up = (scroll & 0x80) != 0;
        u8 top = rd8(rage_list_top + member);

        if (top == (up ? 0 : LAST_TOP)) {
            keep = false;
        } else {
            top = (u8)(up ? top - 1 : top + 1);
            wr8(rage_list_top + member, top);
            inc8(sound_hand_moves_asked);
            a = up ? BattleGfxScrollRagesUp(W(HI(a), top)) : BattleGfxScrollRagesDown(W(HI(a), top));
        }
    }
    if (keep) {
        keep_cursor(rage_list_column, rage_list_row, member);
    }

    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseRage();
    }
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_a16_x16 rage = BattleGfxPlaceOfRage(a);

        if (rd8(rage_list + rage.x) != NOTHING) {
            inc8(sound_chosen_asked);
            wr8(chosen_action, rd8(rage_list + rage.x));
            wr8(targeting_flags, TARGET_ONE_SIDE_ONLY);
            return BattleGfxOpenTargets(W(HI(rage.a), TARGET_ONE_SIDE_ONLY), false);
        }
        inc8(sound_refused_asked);
    }
    mark = show_scroll_mark(rage_list_top, member, LAST_TOP, 0x004B);
    column = W(HI(mark.a), rd8(rage_list_column + member));
    return show_hand(rage_hand_columns, column, rage_list_row, member, HI(mark.a), mark.c);
}

/*
 * @routine C1:85B1 BattleGfxDanceList
 * WHAT IT DOES: One frame of the Dance list.
 * HOW: Closes if the menu is asked to, else goes on into C1:85C2 for the member whose menu it is.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A is passed on.
 * Exit: A and the carry as C1:85C2.
 */
struct r_a16_c BattleGfxDanceList(u16 a, bool c)
{
    enum { CLOSING = 0x20 };

    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    return BattleGfxDanceListFrame(a, rd16(menu_member), c);
}

/*
 * @routine C1:85C2 BattleGfxDanceListFrame
 * WHAT IT DOES: Moves the cursor of the Dance list, takes a dance or leaves.
 * HOW: Two columns, four rows, no scrolling: a move out of the window is dropped. Bit 7 of an
 * entry marks a dance not learned. The dance is aimed at the one who acts.
 * WAITS: no.
 * Entry: Y the member; the high byte of A goes into indexes. Exit: A the last value
 * stored, or as the window that opens leaves it.
 */
struct r_a16_c BattleGfxDanceListFrame(u16 a, u16 member, bool c)
{
    u16 column;

    wr8(battle_nmi_scratch_6, rd8(dance_list_column + member));
    wr8(battle_nmi_scratch_6 + 1, rd8(dance_list_row + member));
    wr8(battle_nmi_scratch_7, 0);
    wr8(battle_nmi_scratch_7 + 1, LAST_COLUMN);
    c = BattleGfxMoveListCursor(c);
    if (rd8(battle_nmi_scratch_9) == 0) {
        keep_cursor(dance_list_column, dance_list_row, member);
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseDance();
    }
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_x16_c place = BattleGfxPlaceOfDance(a);
        u8 dance = rd8(dance_list + place.x);

        c = place.c;
        if ((dance & BARRED) == 0) {
            inc8(sound_chosen_asked);
            wr8(chosen_action, dance);
            wr8(targeting_flags, TARGET_ONE_SIDE_ONLY);
            return BattleGfxOpenTargets(W(HI(a), TARGET_ONE_SIDE_ONLY), c);
        }
        inc8(sound_refused_asked);
    }
    column = W(HI(a), rd8(dance_list_column + member));
    return show_hand(VER(item_menu_columns, rage_hand_columns), column, dance_list_row, member, HI(a), c);
}

/*
 * @routine C1:8622 BattleGfxMagitekList
 * WHAT IT DOES: One frame of the list of Magitek attacks.
 * HOW: Two columns, four rows, no scrolling. The byte at $2EAE of the member's 32 says who it is:
 * character 0 has the full list at C1:9109, everybody else the short one at C1:9111, where bit 7
 * marks a gap. The targeting comes from C1:9101.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxMagitekList(u16 a, bool c)
{
    enum { CLOSING = 0x29 };
    u16 member;
    u16 column;

    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
    wr8(battle_nmi_scratch_6, rd8(magitek_list_column + member));
    wr8(battle_nmi_scratch_6 + 1, rd8(magitek_list_row + member));
    wr8(battle_nmi_scratch_7, 0);
    wr8(battle_nmi_scratch_7 + 1, LAST_COLUMN);
    c = BattleGfxMoveListCursor(c);
    if (rd8(battle_nmi_scratch_9) == 0) {
        keep_cursor(magitek_list_column, magitek_list_row, member);
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseMagitek();
    }
    wr16(battle_nmi_scratch_6, member);
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        u16 place = BattleGfxPlaceOfMagitek(a);
        u8 number = rd8(menu_member);
        u8 attack;

        if (rd8(party_display_records + W(HI(a), number << 5)) == 0) {
            attack = rd8(magitek_attacks_full + place);
        } else {
            attack = rd8(magitek_attacks_short + place);
        }
        c = (number & 8) != 0; /* out of the shift by five; members are 0 to 3 */
        if ((attack & BARRED) == 0) {
            u8 flags;

            inc8(sound_chosen_asked);
            wr8(chosen_action, attack);
            member = rd16(battle_nmi_scratch_6);
            flags = rd8(magitek_targeting + place);
            wr8(targeting_flags, flags);
            return BattleGfxOpenTargets(W(HI(a), flags), c);
        }
        inc8(sound_refused_asked);
    }
    member = rd16(battle_nmi_scratch_6);
    column = W(HI(a), rd8(magitek_list_column + member));
    return show_hand(rage_hand_columns, column, magitek_list_row, member, HI(a), c);
}

/*
 * @routine C1:86B2 BattleGfxThrowList
 * WHAT IT DOES: One frame of the list of things to throw.
 * HOW: One column in the US version, two in the Japanese one, 255 and 256
 * places. An entry of $FF is empty and refused, with the choice's sound asked for as well.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxThrowList(u16 a, bool c)
{
    enum { CLOSING = 0x2C, LAST_TOP = VER(0xFB, 0x7C) };
    u16 member;
    struct r_a16_c mark;
    bool keep = true;
    u16 column;
    u8 scroll;

    wr8(hand_cursors, 0);
    wr8(scroll_mark_shown, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
#if JP
    wr8(battle_nmi_scratch_6, rd8(throw_list_column + member));
#else
    wr8(battle_nmi_scratch_6, 0);
    a = 0;
#endif
    wr8(battle_nmi_scratch_6 + 1, rd8(throw_list_row + member));
    wr8(battle_nmi_scratch_7, rd8(throw_list_top + member));
    wr8(battle_nmi_scratch_7 + 1, VER(0, LAST_COLUMN));
    (void)BattleGfxMoveListCursor(c);
    scroll = rd8(battle_nmi_scratch_9);
    if (scroll != 0) {
        bool up = (scroll & 0x80) != 0;
        u8 top = rd8(throw_list_top + member);

        if (top == (up ? 0 : LAST_TOP)) {
            keep = false;
        } else {
            top = (u8)(up ? top - 1 : top + 1);
            wr8(throw_list_top + member, top);
            inc8(sound_hand_moves_asked);
            a = up ? BattleGfxScrollThrowUp(W(HI(a), top)) : BattleGfxScrollThrowDown(W(HI(a), top));
        }
    }
    if (keep) {
        keep_cursor(throw_list_column, throw_list_row, member);
    }

    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_a16_x16 place;
        u8 thing;

        inc8(sound_chosen_asked);
        place = BattleGfxPlaceOfThrow(a);
        thing = rd8(picked_items + place.x);
        if (thing != NOTHING) {
            u8 flags;

            wr8(chosen_action, thing);
            flags = rd8(picked_items + 2 + place.x);
            wr8(targeting_flags, flags);
            return BattleGfxOpenTargets(W(HI(place.a), flags), false);
        }
        inc8(sound_refused_asked);
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseThrow();
    }
    mark = show_scroll_mark(throw_list_top, member, LAST_TOP, VER(0x0025, 0x004B));
#if JP
    column = W(HI(mark.a), rd8(throw_list_column + member));
#else
    mark.a = 0;
    column = 0;
#endif
    return show_hand(item_menu_columns, column, throw_list_row, member, HI(mark.a), mark.c);
}

/*
 * @routine C1:879A BattleGfxToolList
 * WHAT IT DOES: One frame of the list of tools.
 * HOW: Two columns, four rows, which hold all eight tools. The code to scroll is there, but the
 * top row is 0 and it does nothing then, in either direction. No scroll mark is drawn. An entry of
 * $FF is empty and refused, with the choice's sound asked for as well.
 * WAITS: no.
 * Entry: the carry is handed back if the menu closes; the high byte of A goes into indexes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxToolList(u16 a, bool c)
{
    enum { CLOSING = 0x2F };
    u16 member;
    bool keep = true;
    u16 column;
    u8 scroll;

    wr8(hand_cursors, 0);
    wr8(scroll_mark_shown, 0);
    if (rd8(menu_close_asked) != 0) {
        return close_list(CLOSING, a, c);
    }
    member = rd16(menu_member);
    wr8(battle_nmi_scratch_6, rd8(tool_list_column + member));
    wr8(battle_nmi_scratch_6 + 1, rd8(tool_list_row + member));
    wr8(battle_nmi_scratch_7, rd8(tools_list_top + member));
    wr8(battle_nmi_scratch_7 + 1, LAST_COLUMN);
    c = BattleGfxMoveListCursor(c);
    scroll = rd8(battle_nmi_scratch_9);
    if (scroll != 0) {
        bool up = (scroll & 0x80) != 0;
        u8 top = rd8(tools_list_top + member);

        if (top == 0) {
            keep = false;
        } else {
            struct r_a16_c scrolled;

            top = (u8)(up ? top - 1 : top + 1);
            wr8(tools_list_top + member, top);
            inc8(sound_hand_moves_asked);
            scrolled = up ? BattleGfxShortListUp(W(HI(a), top)) : BattleGfxShortListDown(W(HI(a), top));
            a = scrolled.a;
            c = scrolled.c;
        }
    }
    if (keep) {
        keep_cursor(tool_list_column, tool_list_row, member);
    }

    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_a16_x16 place;

        inc8(sound_chosen_asked);
        place = BattleGfxPlaceOfTool(a);
        a = place.a;
        if (rd8(picked_items + place.x) != NOTHING) {
            u8 flags;

            wr8(chosen_action, rd8(picked_items + place.x));
            flags = rd8(picked_items + 2 + place.x);
            wr8(targeting_flags, flags);
            return BattleGfxOpenTargets(W(HI(a), flags), false);
        }
        c = true;
        inc8(sound_refused_asked);
    }
    if (rd8(battle_pad_new + 1) & BUTTON_B) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseTools();
    }
    column = W(HI(a), rd8(tool_list_column + member));
    return show_hand(tools_hand_columns, column, tool_list_row, member, HI(a), c);
}
