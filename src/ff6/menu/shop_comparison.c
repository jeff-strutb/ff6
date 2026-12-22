/* The shop: whether a thing would be better than what each character wears. */
#include "ff6.h"

enum { GOODS = 8, CHARACTERS = 16, NOTHING = 0xFF, KIND_BITS = 0x07 };

/* Kinds of item: the low three bits of its record's first byte. */
enum { KIND_WEAPON = 1, KIND_ARMOUR = 2, KIND_SHIELD = 3, KIND_HELMET = 4, KIND_RELIC = 5 };

/* The answers kept at $7E:AA8D, sixteen for each of the goods. */
enum { ANSWERS_EACH = 0x10 };
enum { NO_SIGN = 0, WEARS_IT = 1, IS_BETTER = 2, IS_WORSE = 3, IS_THE_SAME = 4 };

/*
 * @routine C3:BCAE ShopSignFor
 * WHAT IT DOES: Tells which sign belongs beside a character for the chosen one of the goods.
 * HOW: If he cannot wear it there is none; else the answer is taken from the table at $7E:AA8D.
 * WAITS: for the part of a line outside the picture.
 * Entry: the character's place in the line at $E0, the choice at $4B. Exit: A is the sign, 0 for
 * none; Z set if it is 0.
 */
struct r_a8_z ShopSignFor(void)
{
    u16 row;
    u8 place, sign;

    if (!ShopMayWearInLine()) {
        return (struct r_a8_z){ NO_SIGN, true };
    }
    row = (u16)(rd8(menu_hand_number) << 4);
    place = rd8(menu_scratch_byte_1);
    sign = rd8(menu_work_list + W(HI(row), LO(row) + place));
    return (struct r_a8_z){ sign, sign == 0 };
}

/* Tells whether a character may wear the chosen one of the goods. */
static bool may_wear(u8 character)
{
    u16 choice, record, wearers, his_bit;

    MenuWearerBit(character);
    choice = rd8(menu_hand_number);
    MenuItemRecordOffset(rd8(menu_list_entries + choice));
    record = rd16(MPYL);
    wearers = rd16(item_data + 1 + record);
    his_bit = rd16(menu_scratch_address_1);
    return (wearers & his_bit) != 0;
}

/*
 * @routine C3:BCC9 ShopMayWearInLine
 * WHAT IT DOES: Tells whether a character in the line may wear the chosen one of the goods.
 * HOW: Clears $11D8, so that no relic's effect counts, makes the character's bit, and looks for it in
 * bytes 1 and 2 of the item's record.
 * WAITS: for the part of a line outside the picture.
 * Entry: the character's place in the line at $E0, the choice at $4B. Exit: true if he may.
 */
bool ShopMayWearInLine(void)
{
    u16 place;

    wr8(relic_effects_equipment, 0);
    place = rd8(menu_scratch_byte_1);
    return may_wear(rd8(menu_second_list + place));
}

/*
 * @routine C3:C19C ShopMayWear
 * WHAT IT DOES: Tells whether the character a figure stands for may wear the chosen one of the goods.
 * HOW: As ShopMayWearInLine, with the character from the figure's task.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the task's slot, the choice at $4B. Exit: true if he may.
 */
bool ShopMayWear(u16 x)
{
    wr8(relic_effects_equipment, 0);
    return may_wear(rd8(menu_task_own + x));
}

/* The offset of an item's record. */
static u16 record_of(u8 item)
{
    MenuItemRecordOffset(item);
    return rd16(MPYL);
}

static u8 kind_of(u8 item)
{
    u16 record = record_of(item);

    return rd8(item_data + record) & KIND_BITS;
}

/* What is worn against what is offered, whose strength is at $9E. */
static u8 compare_strength(u8 worn)
{
    u16 record;
    u8 strength, offered;

    if (worn == NOTHING) {
        return IS_BETTER;
    }
    record = record_of(worn);
    strength = rd8(item_data + 20 + record);
    offered = rd8(menu_screen_value_2);
    if (strength == offered) {
        return IS_THE_SAME;
    }
    return strength > offered ? IS_WORSE : IS_BETTER;
}

/* Tells whether one of a character's places for gear has the item at $9F. */
static bool has_there(u32 place)
{
    u8 worn = rd8(place);
    u8 offered = rd8(menu_step_save_left);

    return worn == offered;
}

/* A weapon is held against the one in the first hand if that is a weapon, else against the
   one in the second; if neither is one, against whatever the first hand has. */
static u8 judge_weapon(u16 who)
{
    u8 held;

    if (has_there(menu_send_second_from + 2 + who) || has_there(menu_wait_frames + who)) {
        return WEARS_IT;
    }
    held = rd8(menu_send_second_from + 2 + who);
    if (held == NOTHING || kind_of(held) != KIND_WEAPON) {
        held = rd8(menu_wait_frames + who);
        if (held == NOTHING) {
            return IS_BETTER;
        }
        if (kind_of(held) == KIND_WEAPON) {
            return compare_strength(rd8(menu_wait_frames + who));
        }
    }
    return compare_strength(rd8(menu_send_second_from + 2 + who));
}

/* A shield is held against the one in the second hand, else the one in the first; without one
   it is better. */
static u8 judge_shield(u16 who)
{
    if (has_there(menu_send_second_from + 2 + who) || has_there(menu_wait_frames + who)) {
        return WEARS_IT;
    }
    if (kind_of(rd8(menu_wait_frames + who)) == KIND_SHIELD) {
        return compare_strength(rd8(menu_wait_frames + who));
    }
    if (kind_of(rd8(menu_send_second_from + 2 + who)) == KIND_SHIELD) {
        return compare_strength(rd8(menu_send_second_from + 2 + who));
    }
    return IS_BETTER;
}

/* Armour and helmets have a place of their own. */
static u8 judge_place(u32 place)
{
    u8 worn = rd8(place);
    u8 offered = rd8(menu_step_save_left);

    return worn == offered ? WEARS_IT : compare_strength(worn);
}

/* Relics are not compared, only looked for. */
static u8 judge_relic(u16 who)
{
    if (has_there(menu_blank_count + who) || has_there(menu_frame_ready + who)) {
        return WEARS_IT;
    }
    return NO_SIGN;
}

static u8 judge(u8 kind, u16 who)
{
    switch (kind) {
    case KIND_WEAPON:
        return judge_weapon(who);
    case KIND_ARMOUR:
        return judge_place(menu_swap_wait + who);
    case KIND_SHIELD:
        return judge_shield(who);
    case KIND_HELMET:
        return judge_place(menu_wait_frames + 1 + who);
    default:
        return judge_relic(who);
    }
}

/* One answer for each character the roster has, without gaps for those it has not. */
static void judge_for_all(u8 kind)
{
    u16 at, roster, bit, who;

    for (at = 0; at != 2 * CHARACTERS; at = (u16)(at + 2)) {
        roster = rd16(event_roster_first);
        bit = rd16(character_bits + at);
        if (roster & bit) {
            who = rd16(character_record_addresses + at);
            wr8(WMDATA, judge(kind, who));
        }
    }
}

/*
 * @routine C3:BCFD ShopCompareGoods
 * WHAT IT DOES: Finds for each of the goods whether it would make each character stronger.
 * HOW: Writes a table at $7E:AA8D, sixteen bytes for each of the goods, through the work RAM port: 1 he
 * wears it, 2 it is better, 3 it is worse, 4 it is the same; for relics only 1 or 0, for all else
 * 0. Strength is byte $14 of the item's record. A place that is empty makes anything better. The
 * answers follow the line of characters at $7E:9E09, but here numbers from 14 on are
 * counted as well.
 * WAITS: for the parts of lines outside the picture.
 * Entry: the goods at $7E:9D89. Exit: nothing.
 */
void ShopCompareGoods(void)
{
    u16 n, i, record, row;
    u8 item, kind;

    ShopClearComparison();
    wr16(menu_scratch_word_2, PTR(menu_work_list));
    for (n = 0; n != GOODS; n++) {
        row = rd16(menu_scratch_word_2);
        wr16(WMADDL, row);
        item = rd8(menu_list_entries + n);
        wr8(menu_step_save_left, item);
        record = record_of(item);
        wr8(menu_screen_value_2, rd8(item_data + 20 + record));
        kind = rd8(item_data + record) & KIND_BITS;
        if (kind >= KIND_WEAPON && kind <= KIND_RELIC) {
            judge_for_all(kind);
        } else {
            for (i = 0; i != ANSWERS_EACH; i++) {
                wr8(WMDATA, NO_SIGN);
            }
        }
        row = rd16(menu_scratch_word_2);
        wr16(menu_scratch_word_2, (u16)(row + ANSWERS_EACH));
    }
}

/*
 * @routine C3:BF4F ShopClearComparison
 * WHAT IT DOES: Empties the table of signs.
 * HOW: 128 bytes at $7E:AA8D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopClearComparison(void)
{
    u16 at;

    for (at = 0; at != GOODS * ANSWERS_EACH; at = (u16)(at + 2)) {
        wr16(menu_work_list + at, 0);
    }
}
