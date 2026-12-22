/* A member's figures beside his equipment: as they are, and as they would be with something else on. */
#include "ff6.h"

enum { TEXT_SAME = 0x20, TEXT_WORSE = 0x24, TEXT_BETTER = 0x28 };

/*
 * @routine C3:9110 MenuGearSumsUp
 * WHAT IT DOES: Has the battle program add up a member's figures with all he wears.
 * HOW: His number is at $69; the sums go to $11A0 and on.
 * WAITS: no.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuGearSumsUp(void)
{
    u16 place = rd8(menu_chosen_number);

    BattleDoorEquipmentStats(rd8(DP(menu_party_members, place)));
}

/* Three digits of one figure. */
static void draw_figure(u32 figure, u16 cell)
{
    (void)MenuNumberByte(rd8(figure));
    (void)MenuDigitsThree(cell);
}

/*
 * @routine C3:913E MenuGearFiguresDraw
 * WHAT IT DOES: Writes a member's nine figures as they are.
 * HOW: The sums are copied to $7E:3000, to be compared with later ones. Battle power is the only one of
 * more than a byte: both hands together.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28, the colour at $29. Exit: nothing.
 */
void MenuGearFiguresDraw(void)
{
    MenuGearSumsUp();
    MenuEquipNoteHands(MenuTakeUpChosenMember().y);
    MenuGearFiguresKeep();
    MenuGearStatesUpdate();
    draw_figure(menu_figures_kept + 6, 0x7CB7);
    draw_figure(menu_figures_kept + 4, 0x7D37);
    draw_figure(menu_figures_kept + 2, 0x7DB7);
    draw_figure(menu_figures_kept, 0x7E37);
    MenuGearPowerKept();
    wr16(menu_scratch_word_2, rd16(menu_scratch_word_1));
    MenuNumberWord();
    MenuDigitsLastThreeOfFive(0x7EB7);
    draw_figure(menu_figures_kept + 26, 0x7F37);
    draw_figure(menu_figures_kept + 8, 0x7FB7);
    draw_figure(menu_figures_kept + 27, 0x8037);
    draw_figure(menu_figures_kept + 10, 0x80B7);
}

/*
 * @routine C3:91C4 MenuGearStatesUpdate
 * WHAT IT DOES: Brings a member's lasting states into line with what he wears.
 * HOW: States that his things keep off are taken away. If they give the state of bit 0, or he had it,
 * the second byte of states becomes bits 0 and 7 together, or 0.
 * WAITS: no.
 * Entry: his place in the party at $28, the sums at $7E:3000. Exit: nothing.
 */
void MenuGearStatesUpdate(void)
{
    u16 record = MenuTakeUpChosenMember().y;
    u8 given;

    MenuGearStatesTakeOff(rd8(menu_figures_kept + 50), record);
    if ((rd8(menu_figures_kept + 52) & 1) == 0 && (rd8(menu_send_first_to + 1 + record) & 1) == 0) {
        return;
    }
    given = rd8(menu_figures_kept + 52) & 1;
    wr8(menu_scratch_byte_1, given);
    wr8(menu_send_first_to + 1 + record, (u8)(given << 7) | rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:91EC MenuGearStatesTakeOff
 * WHAT IT DOES: Takes the states off a member that his things keep away.
 * HOW: Of the first byte only bits 0, 2 and 5: darkness, poison and the imp.
 * WAITS: no.
 * Entry: A holds the states kept away, Y the member's record. Exit: nothing.
 */
void MenuGearStatesTakeOff(u8 a, u16 y)
{
    u8 states;

    wr8(menu_scratch_byte_2, (u8)~(a & 0x25));
    states = rd8(menu_send_first_to + y);
    wr8(menu_send_first_to + y, states & rd8(menu_scratch_byte_2));
}

/*
 * @routine C3:91FB MenuGearStatesPutOn
 * WHAT IT DOES: Lets a member float if his things make him.
 * HOW: Bit 0 of what they give becomes bit 7 of his second byte of states.
 * WAITS: no.
 * Entry: A holds the states given, Y the member's record. Exit: nothing.
 */
void MenuGearStatesPutOn(u8 a, u16 y)
{
    wr8(menu_send_first_to + 1 + y, (u8)((a & 1) << 7) | rd8(menu_send_first_to + 1 + y));
}

/*
 * @routine C3:9207 MenuGearFiguresKeep
 * WHAT IT DOES: Keeps a member's present sums for comparing.
 * HOW: 64 bytes from $11A0 to $7E:3000, and the two marks for how the hands are used.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearFiguresKeep(void)
{
    enum { SUMS_BYTES = 0x40 };
    u16 at = rd16(zero_word);

    do {
        wr16(menu_figures_kept + at, rd16(worn_magic_power + at));
        at = (u16)(at + 2);
    } while (at != SUMS_BYTES);
    wr8(menu_one_weapon_kept, rd8(menu_one_weapon_both_hands));
    wr8(menu_two_weapons_kept, rd8(menu_two_weapons));
}

/* Three digits of a figure as it would be, in the colour of its comparison. */
static bool draw_figure_compared(u32 figure, u16 cell, u32 colour)
{
    (void)MenuNumberByte(rd8(figure));
    wr8(menu_text_attribute, rd8(colour));
    return MenuDigitsThree(cell);
}

/*
 * @routine C3:9233 MenuGearFiguresCompare
 * WHAT IT DOES: Shows what a member's nine figures would be with the thing under the hand on, each in a
 * colour for better, worse or the same. Wipes them if there is nothing to choose or he may not wear it.
 * HOW: The thing goes into its place in his record, the sums are made, and at the end the old thing,
 * kept at $64, comes back. On the relic screen the places begin four bytes further on. The place in
 * the record is an 8-bit sum: it would not carry over a page, which no record needs.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member at $28, the place to fill at $5F, the row of the list at $4B; the list of places in
 * the bag at $7E:9D8A, its length before it. Exit: carry as the last one leaves it.
 */
bool MenuGearFiguresCompare(void)
{
    enum { EQUIPMENT = 2, RELICS_BEHIND = 4 };
    u16 worn_at;
    u8 low, bag_place;
    bool c;

    if (rd8(menu_list_entries) == 0 || !MenuEquipMayTakeChosen().c) {
        return MenuNewFiguresWipe();
    }
    worn_at = MenuTakeUpChosenMember().y;
    if (rd8(menu_main_choice) != EQUIPMENT) {
        worn_at = (u16)(worn_at + RELICS_BEHIND);
    }
    low = (u8)(LO(worn_at) + rd8(menu_row_kept));
    worn_at = W(HI(worn_at), low);
    bag_place = rd8(menu_counted_list + rd8(menu_hand_number));
    wr8(menu_number_kept, rd8(menu_send_second_from + 2 + worn_at));
    wr8(menu_send_second_from + 2 + worn_at, rd8(bag_items + bag_place));

    MenuGearSumsUp();
    MenuEquipNoteHands(MenuTakeUpChosenMember().y);
    MenuGearFiguresColours();
    (void)draw_figure_compared(worn_vigor, 0x7CBF, menu_figure_colours);
    (void)draw_figure_compared(worn_speed, 0x7D3F, menu_figure_colours + 1);
    (void)draw_figure_compared(worn_stamina, 0x7DBF, menu_figure_colours + 2);
    (void)draw_figure_compared(worn_magic_power, 0x7E3F, menu_figure_colours + 3);
    MenuGearPowerNew();
    MenuNumberWord();
    wr8(menu_text_attribute, rd8(menu_figure_colours + 8));
    MenuDigitsLastThreeOfFive(0x7EBF);
    (void)draw_figure_compared(worn_defence, 0x7F3F, menu_figure_colours + 4);
    (void)draw_figure_compared(worn_evasion, 0x7FBF, menu_figure_colours + 5);
    (void)draw_figure_compared(worn_magic_defence, 0x803F, menu_figure_colours + 6);
    c = draw_figure_compared(worn_magic_evasion, 0x80BF, menu_figure_colours + 7);

    wr8(menu_send_second_from + 2 + worn_at, rd8(menu_number_kept));
    return c;
}

/* The colour for a figure that was `before` and would be `after`. */
static u8 colour_of_change(u16 after, u16 before)
{
    if (after == before) {
        return TEXT_SAME;
    }
    return after < before ? TEXT_WORSE : TEXT_BETTER;
}

/*
 * @routine C3:9320 MenuGearFiguresColours
 * WHAT IT DOES: Finds the colour for each of the nine figures: better, worse or the same.
 * HOW: Eight are bytes among the sums, by a list of their places; the ninth is battle power, both hands
 * together. The colours go to $7E:3040.
 * WAITS: no.
 * Entry: the new sums at $11A0, the old ones at $7E:3000. Exit: the new battle power at $F3.
 */
void MenuGearFiguresColours(void)
{
    enum { BYTE_FIGURES = 8 };
    u16 figure, power;

    for (figure = 0; figure != BYTE_FIGURES; figure++) {
        u8 at = rd8(menu_figure_places + figure);
        u8 after = rd8(worn_magic_power + at);
        u8 before = rd8(menu_figures_kept + at);

        wr8(menu_figure_colours + figure, colour_of_change(after, before));
    }
    MenuGearPowerNew();
    MenuGearPowerKept();
    power = rd16(menu_scratch_word_2);
    wr8(menu_figure_colours + 8, colour_of_change(power, rd16(menu_scratch_word_1)));
}

/*
 * Battle power of both hands together. With one weapon in both hands it counts for each of them;
 * without, and without the gift of two weapons, the second hand counts only if the first is empty.
 */
static void add_hands(u32 one_in_both, u32 two_weapons, u32 first, u32 second, u32 sum, u32 sum_high)
{
    u16 power;

    if (rd8(one_in_both) != 0) {
        u8 held = rd8(first);

        if (held != 0) {
            wr8(second, held);
        } else {
            wr8(first, rd8(second));
        }
    } else if (rd8(two_weapons) == 0) {
        if (rd8(first) != 0) {
            wr8(second, 0);
        }
    }
    power = rd8(first);
    power = (u16)(power + rd8(second));
    wr8(sum, LO(power));
    wr8(sum_high, HI(power));
}

/*
 * @routine C3:9371 MenuGearPowerNew
 * WHAT IT DOES: Works out battle power from the sums at $11A0.
 * HOW: $A1 says that one weapon is held in both hands, $CD that two may be used. The hands' own bytes
 * are changed to what counts.
 * WAITS: no.
 * Entry: the sums at $11A0. Exit: battle power at $F3.
 */
void MenuGearPowerNew(void)
{
    add_hands(menu_one_weapon_both_hands, menu_two_weapons, power_first_hand, power_second_hand, menu_scratch_word_2, menu_scratch_word_2 + 1);
}

/*
 * @routine C3:93AB MenuGearPowerKept
 * WHAT IT DOES: Works out battle power from the sums kept at $7E:3000.
 * HOW: As for the new ones, with the marks kept at $A0 and $CE.
 * WAITS: no.
 * Entry: the sums at $7E:3000. Exit: battle power at $F1.
 */
void MenuGearPowerKept(void)
{
    add_hands(menu_one_weapon_kept, menu_two_weapons_kept, menu_figures_kept + 12, menu_figures_kept + 13, menu_scratch_word_1, menu_scratch_word_1 + 1);
}
