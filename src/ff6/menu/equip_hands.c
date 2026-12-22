/* What the two hands may hold together, and how the screen marks the hands. */
#include "ff6.h"

enum { NOTHING_WORN = 0xFF, KIND_SHIELD = 3 };
/* What the relics allow, at $11D8. */
enum { ONE_WEAPON_BOTH_HANDS = 0x08, TWO_WEAPONS = 0x10 };
enum { LOOK_PLAIN = 0x2C, LOOK_OTHER = 0x24 };

/* Whether a weapon can be held in both hands: bit 6 of byte $13 of its record. */
static bool fits_both_hands(u8 item)
{
    u16 record;

    MenuItemRecordOffset(item);
    record = rd16(MPYL);
    return (rd8(item_data + 19 + record) & 0x40) != 0;
}

/* Writes a text of this bank. The Japanese writer takes a carry too, which only an empty text
   would hand on, and none is empty. */
static void write_text(u16 text)
{
#if JP
    MenuFrameTilesOrText(text, false);
#else
    MenuTextHere(text);
#endif
}

/*
 * @routine C3:9975 MenuEquipHandNames
 * WHAT IT DOES: Writes the names of the two hand slots, and shows by the colour of the empty hand's
 * name that it helps to hold the weapon of the other.
 * HOW: Only with the relic for holding a weapon in both hands, and only if one hand is empty;
 * else both names are plain.
 * WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
 * Entry: the member's place in the party at $28, the relics' effects at $11D8. Exit: nothing.
 */
void MenuEquipHandNames(void)
{
    u16 record;

    if (!(rd8(relic_effects_equipment) & ONE_WEAPON_BOTH_HANDS)) {
        MenuEquipHandNamesPlain();
        return;
    }
    record = MenuTakeUpChosenMember().y;
    if (rd8(menu_send_second_from + 2 + record) == NOTHING_WORN) {
        MenuEquipHandNamesFirstEmpty(record);
    } else if (rd8(menu_wait_frames + record) == NOTHING_WORN) {
        MenuEquipHandNamesSecondEmpty(record);
    } else {
        MenuEquipHandNamesPlain();
    }
}

/*
 * @routine C3:998F MenuEquipHandNamesPlain
 * WHAT IT DOES: Writes the names of both hand slots in the plain colour.
 * HOW: Sets the text's look and writes one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipHandNamesPlain(void)
{
    wr8(menu_text_attribute, LOOK_PLAIN);
    MenuTextFirstHand();
    MenuTextSecondHand();
}

/*
 * @routine C3:9998 MenuTextFirstHand
 * WHAT IT DOES: Writes the name of the first hand's slot, "R-hand".
 * HOW: A text of this bank, with the look at $29.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuTextFirstHand(void)
{
    write_text(VER(0xA2BA, 0xAAC8));
}

/*
 * @routine C3:999F MenuTextSecondHand
 * WHAT IT DOES: Writes the name of the second hand's slot, "L-hand".
 * HOW: A text of this bank, with the look at $29.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuTextSecondHand(void)
{
    write_text(VER(0xA2C3, 0xAACE));
}

/*
 * @routine C3:99A6 MenuEquipHandNamesFirstEmpty
 * WHAT IT DOES: The first hand is empty: writes its name in the other colour if the second holds a
 * weapon fit for both hands.
 * HOW: Looks the weapon up; if there is none or it is not fit, both names are plain.
 * WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
 * Entry: Y is the member's record. Exit: nothing.
 */
void MenuEquipHandNamesFirstEmpty(u16 y)
{
    u8 second = rd8(menu_wait_frames + y);

    if (second == NOTHING_WORN || !fits_both_hands(second)) {
        MenuEquipHandNamesPlain();
        return;
    }
    wr8(menu_text_attribute, LOOK_OTHER);
    MenuTextFirstHand();
    wr8(menu_text_attribute, LOOK_PLAIN);
    MenuTextSecondHand();
}

/*
 * @routine C3:99CA MenuEquipHandNamesSecondEmpty
 * WHAT IT DOES: The second hand is empty: writes its name in the other colour if the first holds a
 * weapon fit for both hands.
 * HOW: Looks the weapon up; if it is not fit, both names are plain.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: Y is the member's record; its first hand is not empty. Exit: nothing.
 */
void MenuEquipHandNamesSecondEmpty(u16 y)
{
    if (!fits_both_hands(rd8(menu_send_second_from + 2 + y))) {
        MenuEquipHandNamesPlain();
        return;
    }
    wr8(menu_text_attribute, LOOK_PLAIN);
    MenuTextFirstHand();
    wr8(menu_text_attribute, LOOK_OTHER);
    MenuTextSecondHand();
}

/*
 * @routine C3:99E8 MenuEquipNoteHands
 * WHAT IT DOES: Notes for the attack figure how the member uses his hands.
 * HOW: $CD becomes 1 with the relic for two weapons, else 0. $A1 becomes 1 if one weapon is held
 * in both hands: the relic for it, one hand empty, and a weapon in the other that is fit; else 0.
 * WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
 * Entry: Y is the member's record, the relics' effects at $11D8. Exit: nothing; the original's
 * carry is clear when $A1 is 1, which nobody uses.
 */
void MenuEquipNoteHands(u16 y)
{
    u8 held;

    wr8(menu_two_weapons, 0);
    if (rd8(relic_effects_equipment) & TWO_WEAPONS) {
        (void)inc8(menu_two_weapons);
    }
    wr8(menu_one_weapon_both_hands, 0);
    if (!(rd8(relic_effects_equipment) & ONE_WEAPON_BOTH_HANDS)) {
        return;
    }
    if (rd8(menu_send_second_from + 2 + y) == NOTHING_WORN) {
        held = rd8(menu_wait_frames + y);
        if (held == NOTHING_WORN) {
            return;
        }
    } else if (rd8(menu_wait_frames + y) == NOTHING_WORN) {
        held = rd8(menu_send_second_from + 2 + y);
    } else {
        return;
    }
    if (fits_both_hands(held)) {
        wr8(menu_one_weapon_both_hands, 1);
    }
}

/*
 * @routine C3:9A42 MenuEquipMayTakeChosen
 * WHAT IT DOES: Tells whether the item under the hand may go in the chosen slot.
 * HOW: Finds the slot and asks with the number of the choice at $4B.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the slot's number at $5F. Exit: Y is the slot's address less $1F, carry set if it may.
 */
struct r_y16_c MenuEquipMayTakeChosen(void)
{
    u16 slot = MenuEquipSlotPlace();
    bool may = MenuEquipMayTake(rd8(menu_hand_number), slot);

    return (struct r_y16_c){ slot, may };
}

/*
 * @routine C3:9A4A MenuEquipSlotPlace
 * WHAT IT DOES: Finds the chosen slot in the member's record.
 * HOW: The record's address plus the slot's number at $5F, added to the low byte alone.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: Y, to which $1F is still to be added.
 */
u16 MenuEquipSlotPlace(void)
{
    u16 record = MenuTakeUpChosenMember().y;

    return W(HI(record), LO(record) + rd8(menu_row_kept));
}

/*
 * @routine C3:9A56 MenuEquipMayTake
 * WHAT IT DOES: Tells whether an item of the list may go in the chosen slot, by what the other hand
 * holds.
 * HOW: For head and body always. For a hand: if the other is empty, yes. If the other holds a
 * weapon and the relic for two weapons is worn, yes. Else the two must not be of the same kind,
 * two weapons or two shields.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: A is the item's number in the list, its high byte 0; Y the slot's address less $1F; the
 * slot's number at $5F. Exit: true if it may.
 */
bool MenuEquipMayTake(u16 a, u16 y)
{
    u16 place = W(HI(a), rd8(menu_counted_list + a));
    u16 record;
    u8 slot, other, its_kind;

    MenuItemRecordOffset(rd8(bag_items + place));
    record = rd16(MPYL);
    wr8(menu_scratch_word_3 + 1, rd8(item_data + record) & 0x07);
    slot = rd8(menu_row_kept);
    if (slot >= 2) {
        return true;
    }
    other = rd8((slot == 1 ? (menu_send_second_from + 1) : menu_wait_frames) + y);
    if (other == NOTHING_WORN) {
        return true;
    }
    MenuItemRecordOffset(other);
    record = rd16(MPYL);
    if ((rd8(item_data + record) & 0x07) != KIND_SHIELD && (rd8(relic_effects_equipment) & TWO_WEAPONS)) {
        return true;
    }
    its_kind = rd8(item_data + record) & 0x07;
    return its_kind != rd8(menu_scratch_word_3 + 1);
}
