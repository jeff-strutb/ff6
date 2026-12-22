/* The spell list of the skills screen: its order, its lines, what a spell costs and who knows it. */
#include "ff6.h"

enum { TEXT_USABLE = 0x20, TEXT_PALE = 0x24, TEXT_REFUSED = 0x28, TEXT_LEARNING = 0x2C };
enum { BLANK = 0xFF, NO_SPELL = 0xFF, KNOWN = 0xFF, PER_CENT = 0xCD, DOTS = 0xC7 };
enum { SPELLS = 54, GOGO = 0x0C, OUTSIDE_PICTURE = 0x40 };
enum { SPELL_X_ZONE = 0x12, SPELL_IMP = 0x23, SPELL_WARP = 0x2A };

/* Sets the attribute of the line's spell, which also says whether it can be cast here. */
static void mark_spell(u8 attribute)
{
    u16 entry = rd8(menu_scratch_entry);

    wr8(menu_text_attribute, attribute);
    wr8(menu_second_list + entry, attribute);
}

/* The last two digits of the number just taken apart. */
static void put_two_digits(void)
{
    wr8(WMDATA, rd8(menu_digits + 1));
    wr8(WMDATA, rd8(menu_digits + 2));
}

/*
 * @routine C3:4F1C MenuMagicList
 * WHAT IT DOES: Lists the spells in the order the player has chosen for the three kinds of magic.
 * HOW: Fills the list at $7E:9D89 with $FF, then takes from C3:4F49 the four bytes of the order
 * in the low three bits of $1D54: the first spell of each kind, ended by $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicList(void)
{
    enum { ENTRIES = VER(0x36, 0x3C) };
    u16 i, order, end = 0;
    u8 first;

    wr16(WMADDL, PTR(menu_list_entries));
    for (i = 0; i < ENTRIES; i++) {
        wr8(WMDATA, NO_SPELL);
    }
    order = (u16)((rd8(config_other) & 7) << 2);
    for (;;) {
        first = rd8(magic_orders + order);
        if (first == 0xFF) {
            break;
        }
        end = MenuMagicListKind(first, end);
        order++;
    }
}

/*
 * @routine C3:4F61 MenuMagicListKind
 * WHAT IT DOES: Puts the spells of one kind into the list.
 * HOW: Attack magic is 24 spells from 0, healing magic 9 from 45, the rest 21 from 24. The
 * Japanese version, with three spells to a line, leaves a line free behind each.
 * WAITS: no.
 * Entry: A is the first spell, Y where the kind begins in the list. Exit: Y is where the next one
 * begins.
 */
u16 MenuMagicListKind(u8 a, u16 y)
{
    enum { ATTACK = 0, HEALING = 45 };

    if (a == ATTACK) {
        wr16(menu_scratch_byte_1, 24);
    } else if (a == HEALING) {
        wr16(menu_scratch_byte_1, 9);
    } else {
        wr16(menu_scratch_byte_1, 21);
    }
    do {
        wr8(menu_list_entries + y, a);
        a++;
        y++;
    } while (dec8(menu_scratch_byte_1) != 0);
#if JP
    y = (u16)(y + 3);
#endif
    return y;
}

/*
 * @routine C3:4F87 MenuMagicLines
 * WHAT IT DOES: Writes the lines of the spell list that are on the screen.
 * HOW: Eight lines, Japanese nine; each is two rows of the map, which goes round after 32.
 * WAITS: for the part of a line outside the picture.
 * Entry: the first row at $4A. Exit: nothing.
 */
void MenuMagicLines(void)
{
    int left;

    MenuListFirstRow();
    for (left = VER(8, 9); left != 0; left--) {
        MenuMagicLine();
        wr8(menu_scratch_row, (rd8(menu_scratch_row) + 2) & 0x1F);
    }
}

/*
 * @routine C3:4F9E MenuMagicLine
 * WHAT IT DOES: Writes one line of the spell list: two spells, Japanese three.
 * HOW: The names' table is set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuMagicLine(void)
{
    MenuSpellNames();
#if JP
    MenuMagicEntry(0x03);
    (void)inc8(menu_scratch_entry);
    MenuSpellNames();
#endif
    MenuMagicEntry(VER(0x03, 0x0C));
    (void)inc8(menu_scratch_entry);
    MenuSpellNames();
    MenuMagicEntry(VER(0x10, 0x15));
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:4FB5 MenuSpellNames
 * WHAT IT DOES: Chooses the table of spell names for the name writer.
 * HOW: Letters to a name at $EB, the table's pointer at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSpellNames(void)
{
    wr16(menu_scratch_address_2, VER(7, 5));
    wr16(menu_scratch_address_3, VER(0xF567, 0x7400));
    wr8(menu_scratch_word_1, VER(0xE6, 0xED));
}

/* An entry without a spell: it goes out of the list and its place is blanked. */
static void write_no_spell(bool c)
{
    u16 entry = rd8(menu_scratch_entry);
    int left;

    wr8(menu_list_entries + entry, NO_SPELL);
    MenuSpellRefused();
    wr16(WMADDL, 0x9E8B);
    for (left = VER(11, 8); left != 0; left--) {
        wr8(WMDATA, BLANK);
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}

/* An entry of the list with what the spell costs; only spells known in full. */
static void write_with_cost(void)
{
    u8 spell, progress;
    bool c;

    (void)MenuSpellUsable(MenuListEntry());
    spell = MenuListEntry();
    if (spell == NO_SPELL) {
        write_no_spell(true);
        return;
    }
    progress = MenuSpellProgress(spell);
    if (progress != KNOWN) {
        write_no_spell(false);
        return;
    }
    MenuBuildName(MenuListEntry());
    wr16(WMADDL, VER(0x9E92, 0x9E90));
    wr8(WMDATA, BLANK);
    c = MenuNumberByte(MenuAttackCost(MenuListEntry()).a);
    put_two_digits();
#if !JP
    wr8(WMDATA, BLANK);
#endif
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}

/* An entry of the list with how far the spell is learned; blanks once it is known. */
static void write_with_progress(void)
{
    u8 spell, progress;
    bool c;
    int left;

    spell = MenuListEntry();
    if (spell == NO_SPELL) {
        write_no_spell(true);
        return;
    }
    if (MenuSpellProgress(spell) == 0) {
        write_no_spell(true);
        return;
    }
    MenuBuildName(MenuListEntry());
    wr16(WMADDL, VER(0x9E92, 0x9E90));
    progress = MenuSpellProgress(MenuListEntry());
    if (progress != KNOWN) {
        MenuSpellRefused();
        wr8(menu_text_attribute, TEXT_LEARNING);
#if !JP
        wr8(WMDATA, DOTS);
#endif
        c = MenuNumberByte(progress);
        put_two_digits();
        wr8(WMDATA, PER_CENT);
    } else {
        wr8(menu_text_attribute, TEXT_PALE);
        c = MenuSpellUsable(MenuListEntry());
        for (left = VER(4, 3); left != 0; left--) {
            wr8(WMDATA, BLANK);
        }
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}

/*
 * @routine C3:4FC4 MenuMagicEntry
 * WHAT IT DOES: Writes one spell of the list with its cost, or with how far it is learned.
 * HOW: The player switches between the two with a button, which turns $9E over. With the cost
 * only learned spells are shown, white if they can be cast now; with the progress, all that are
 * begun. An entry not shown is taken out of the list and blanked.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuMagicEntry(u16 x)
{
    u8 row = rd8(menu_scratch_row);

#if !JP
    row++;
#endif
    wr16(menu_built_text, MenuMapPlace(row, x));
    if (rd8(menu_screen_value_2) != 0) {
        write_with_cost();
    } else {
        write_with_progress();
    }
}

/*
 * @routine C3:50A2 MenuSpellProgress
 * WHAT IT DOES: Tells how far the member on view has learned a spell.
 * HOW: Character 12, who learns nothing himself, knows what the others in the party know.
 * WAITS: no.
 * Entry: A is the spell; the member at $28. Exit: A is the progress, $FF for known.
 */
u8 MenuSpellProgress(u8 a)
{
    u16 record;
    u8 who;

    wr8(menu_scratch_byte_1, a);
    record = MenuMemberRecord();
    who = rd8(zero_word + record);
    if (who == GOGO) {
        return MenuPartyKnowsSpell();
    }
    return MenuCharacterSpell(who, who >= GOGO);
}

/*
 * @routine C3:50AE MenuCharacterSpell
 * WHAT IT DOES: Tells how far a character has learned a spell.
 * HOW: 54 bytes to a character from $1A6E. The sum takes the carry of the compare before it, so
 * for a character past 12 it would look one spell further on; those have no such table.
 * WAITS: no.
 * Entry: A is the character, the spell at $E0, carry. Exit: A is the progress, $FF for known.
 */
u8 MenuCharacterSpell(u8 a, bool c)
{
    u16 spell;

    wr8(WRMPYA, a);
    wr8(WRMPYB, SPELLS);
    spell = rd8(menu_scratch_byte_1);
    spell = add16(spell, rd16(RDMPYL), &c);
    return rd8(spells_known + spell);
}

/*
 * @routine C3:50C5 MenuPartyKnowsSpell
 * WHAT IT DOES: Tells if somebody else in the party knows a spell in full.
 * HOW: Asks for each of the four members but the one on view, skipping empty places and
 * characters from 12 on.
 * WAITS: no.
 * Entry: the spell at $E0, the member on view at $28. Exit: A $FF for yes, 0 for no.
 */
u8 MenuPartyKnowsSpell(void)
{
    enum { MEMBERS = 4 };

    wr8(menu_scratch_byte_2, 0);
    do {
        u8 member = rd8(menu_scratch_byte_2);

        if (member != rd8(menu_chosen_number)) {
            u16 record = rd16(DP(menu_member_records, (u8)(member << 1)));

            if (record != 0) {
                u8 who = rd8(zero_word + record);

                if (who < GOGO && MenuCharacterSpell(who, false) == KNOWN) {
                    return KNOWN;
                }
            }
        }
        (void)inc8(menu_scratch_byte_2);
    } while (rd8(menu_scratch_byte_2) != MEMBERS);
    return 0;
}

/*
 * @routine C3:50EC MenuListEntry
 * WHAT IT DOES: Reads the entry of the list that is being written.
 * HOW: The list at $7E:9D89, the number at $E5.
 * WAITS: no.
 * Entry: nothing. Exit: A is the entry.
 */
u8 MenuListEntry(void)
{
    u16 entry = rd8(menu_scratch_entry);

    return rd8(menu_list_entries + entry);
}

/*
 * @routine C3:50F5 MenuAttackRecord
 * WHAT IT DOES: Finds an attack's record among those of 14 bytes each.
 * HOW: Leaves the product in the picture chip's multiplier, which is free between lines only.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the attack. Exit: the offset can be read at $2134.
 */
void MenuAttackRecord(u8 a)
{
    enum { RECORD = 14 };

    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    wr8(M7A, a);
    wr8(M7A, 0);
    wr8(M7B, RECORD);
    wr8(M7B, RECORD);
}

/*
 * @routine C3:510D MenuAttackCost
 * WHAT IT DOES: Tells how many magic points an attack costs the member on view.
 * HOW: Byte 5 of the record. Lore $99 costs one point for each half hour of play instead. The
 * relics' bits at $11D7 change it: bit 6 makes it 1, bit 5 halves it, rounded up.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the attack. Exit: A and X are the cost.
 */
struct r_a8_x16 MenuAttackCost(u8 a)
{
    enum { BY_PLAY_TIME = 0x99, COSTS_ONE = 0x40, COSTS_HALF = 0x20 };
    u16 record;
    u8 cost;

    MenuAttackRecord(a);
    record = rd16(MPYL);
    wr8(menu_scratch_byte_1, rd8(attack_cost + record));
    if (a == BY_PLAY_TIME) {
        wr8(menu_scratch_byte_1, (u8)(rd8(play_time_hours) << 1));
        if (rd8(play_time_minutes) >= 30) {
            (void)inc8(menu_scratch_byte_1);
        }
    }
    if (rd8(relic_effects_magic) & COSTS_ONE) {
        cost = 1;
    } else if (rd8(relic_effects_magic) & COSTS_HALF) {
        cost = (u8)(rd8(menu_scratch_byte_1) + 1) >> 1;
    } else {
        cost = rd8(menu_scratch_byte_1);
    }
    return (struct r_a8_x16){ cost, cost };
}

/*
 * @routine C3:514D MenuSpellUsable
 * WHAT IT DOES: Finds out if a spell can be cast from the menu now, and marks the entry so.
 * HOW: Bit 0 of byte 3 of its record must be set; X-Zone and Warp also need their bits in $0201,
 * which the game sets where one may leave. A member who is an imp can cast Imp only. Last, the
 * cost must not be above his magic points at $0D of the record.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the spell; the entry at $E5, the member at $28. Exit: carry as the last compare
 * leaves it, which says nothing about the spell; the attribute at $29 and in the list $7E:9E09.
 */
bool MenuSpellUsable(u8 a)
{
    enum { X_ZONE_ALLOWED = 0x01, WARP_ALLOWED = 0x02, IN_MENU = 0x01, IS_IMP = 0x20 };
    u16 record, cost, points;

    if (a == SPELL_WARP || a == SPELL_X_ZONE) {
        wr8(menu_scratch_byte_4, a);
        if (!(rd8(menu_operand) & (a == SPELL_WARP ? WARP_ALLOWED : X_ZONE_ALLOWED))) {
            MenuSpellRefused();
            return true;
        }
        a = rd8(menu_scratch_byte_4);
    }
    MenuAttackRecord(a);
    record = rd16(MPYL);
    if (!(rd8(attack_menu_flags + record) & IN_MENU)) {
        MenuSpellRefused();
        return a >= SPELL_X_ZONE;
    }
    wr16(menu_scratch_byte_3, MenuAttackCost(MenuListEntry()).x);
    record = MenuMemberRecord();
    if (rd8(menu_send_first_to + record) & IS_IMP) {
        u8 spell = MenuListEntry();

        if (spell != SPELL_IMP) {
            MenuSpellRefused();
            return spell > SPELL_IMP;
        }
    }
    wr16(menu_scratch_byte_1, rd16(menu_buttons_before + 1 + record));
    cost = rd16(menu_scratch_byte_3);
    points = rd16(menu_scratch_byte_1);
    if (cost > points) {
        MenuSpellRefused();
        return true;
    }
    mark_spell(TEXT_USABLE);
    return cost == points;
}

/*
 * @routine C3:51B9 MenuSpellRefused
 * WHAT IT DOES: Marks the entry of the spell list as one that cannot be cast now.
 * HOW: Its attribute, at $29 for the text and in the list at $7E:9E09.
 * WAITS: no.
 * Entry: the entry at $E5. Exit: nothing.
 */
void MenuSpellRefused(void)
{
    mark_spell(TEXT_REFUSED);
}

/*
 * @routine C3:51C6 MenuMagicCostNow
 * WHAT IT DOES: Writes beside the heading what the spell under the hand costs.
 * HOW: A text of two digits put together at $7E:9E89.
 * WAITS: for the part of a line outside the picture.
 * Entry: the hand's choice at $4B. Exit: nothing.
 */
void MenuMagicCostNow(void)
{
    u16 choice;
    u8 spell;
    bool c;

    wr8(menu_text_attribute, TEXT_USABLE);
    wr16(menu_built_text, VER(0x81BF, 0x80D3));
    wr16(WMADDL, 0x9E8B);
    choice = rd8(menu_hand_number);
    spell = rd8(menu_list_entries + choice);
    c = MenuNumberByte(MenuAttackCost(spell).a);
    put_two_digits();
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}
