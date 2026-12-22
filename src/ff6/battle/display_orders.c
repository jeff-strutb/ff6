/* What the battle's logic hands the battle's picture: acts, damage numbers and calls. */
#include "ff6.h"

/* A display order is 4 bytes, put one after the other from $2D6E on. */
enum { ORDER_DAMAGE_ONE = 0x0B, ORDER_DAMAGE_ALL = 0x03, ORDER_SHOW = 0x14 };
enum { LAST_BATTLER = 18, NO_NUMBER = 0xFFFF };

/*
 * @routine C2:57C2 BattleActRecordFill
 * WHAT IT DOES: Fills in who acts on whom in the record of the act to be shown.
 * HOW: The record is at $A0. In its flags bit 7 says that a monster acts, bit 6 that
 * nobody of the party is a target, bit 4 that bit 4 of $B0 was clear (it is always
 * cleared here), and bit 1 that $3A70 and $3A8E are both set, for a blow among several.
 * $A1 is the user, $A2 and $A4 the targets. Bit 1 of $BA is set when the act goes from
 * one side to the other.
 * WAITS: no.
 * Entry: x the user. Exit: nothing.
 */
void BattleActRecordFill(u8 x)
{
    enum { BY_MONSTER = 0x80, NOT_AT_PARTY = 0x40, MARKED = 0x10, REPEATED = 0x02 };
    u8 user = (u8)(x >> 1);
    u8 monsters, party, flags, turn;

    wr8(act_record_flags, 0);
    wr8(act_record_actor, user);
    if (user >= 4) {
        wr8(act_record_flags, BY_MONSTER);
    }
    monsters = rd8(act_targets + 1);
    wr8(act_record_aimed + 1, monsters);
    wr8(act_record_hit + 1, monsters);
    party = rd8(act_targets);
    wr8(act_record_aimed, party);
    wr8(act_record_hit, party);
    if (party == 0) {
        set8(act_record_flags, NOT_AT_PARTY);
    }

    flags = rd8(act_record_flags);
    if (((flags & BY_MONSTER) != 0) != ((flags & NOT_AT_PARTY) != 0)) {
        set8(act_aim_bits, 0x02);
    }

    turn = rd8(battle_start_marks);
    wr8(battle_start_marks, (u8)(turn & ~MARKED));
    if (!(turn & MARKED)) {
        set8(act_record_flags, MARKED);
    }
    if (rd8(strikes_left) != 0 && rd8(jump_goes_on) != 0) {
        set8(act_record_flags, REPEATED);
        set8(act_aim_bits, 0x60);
    }
}

/* Puts the order waiting at $3A28 at the end of the list and hands back its last two bytes. */
static u16 add_order(void)
{
    u8 end = rd8(display_orders_end);
    u16 rest;

    wr16(display_script + end, rd16(display_order));
    rest = rd16(display_order + 2);
    wr16(display_script + 2 + end, rest);
    wr8(display_orders_end, (u8)(end + 4));
    return rest;
}

/*
 * @routine C2:629B BattleOrderAddKind
 * WHAT IT DOES: Puts a display order in the list, given its first byte.
 * HOW: The other three bytes are at $3A29 already.
 * WAITS: no.
 * Entry: a the order's first byte. Exit: nothing.
 */
void BattleOrderAddKind(u8 a)
{
    wr8(display_order, a);
    (void)BattleOrderAdd();
}

/* The same with a 16-bit accumulator: a is the order's first two bytes. */
void BattleOrderAddKind_a16(u16 a)
{
    wr16(display_order, a);
    BattleOrderAdd_a16();
}

/*
 * @routine C2:629E BattleOrderAdd
 * WHAT IT DOES: Puts the display order at $3A28 at the end of the list.
 * HOW: The list is at $2D6E and $3A72 is its length in bytes, which wraps at 256.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of a is the order's last byte. The low byte is as
 * the caller had it, and since it is not given here it comes back 0.
 */
u16 BattleOrderAdd(void)
{
    return W(HI(add_order()), 0);
}

/* The same with a 16-bit accumulator, which the caller keeps whole. */
void BattleOrderAdd_a16(void)
{
    (void)add_order();
}

/*
 * @routine C2:62BF BattleOrderAddWord
 * WHAT IT DOES: Puts a display order in the list, given its first two bytes.
 * HOW: Sets the accumulator to 16 bits for the call. The last two bytes are at $3A2A.
 * WAITS: no.
 * Entry: a the order's first two bytes. Exit: the same.
 */
u16 BattleOrderAddWord(u16 a)
{
    BattleOrderAddKind_a16(a);
    return a;
}

/*
 * @routine C2:62EF BattleDamageTakeAndShow
 * WHAT IT DOES: Lets every battler take the damage or healing that waits for him, and
 * orders the numbers to be shown.
 * HOW: The words at $33D0 are damage and those at $33E4 healing, $FFFF for none. Each
 * battler with either is worked through; damage done to the one in $3A82 comes off
 * $3A36, which stops at 0. Healing gets its top bit set; where there is no damage it is
 * shown in its place, else after it as a second set of numbers. A battler in the mask at
 * $3A5A shows a miss ($4000). Four numbers or fewer go as single orders, more as one
 * order. In the end all the words are $FFFF.
 * WAITS: no.
 * Entry: the user of the act, for the routine that takes the damage. Exit: nothing.
 */
void BattleDamageTakeAndShow(u8 user)
{
    enum { HEALS = 0x8000, MISSES = 0x4000, MANY = 5 };
    int battler;
    bool many;

    wr16(battle_scratch_2, 0);
    wr16(battle_scratch_3, 0);
    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        u16 damage = rd16(damage_waiting + battler);
        u16 healing = rd16(healing_waiting + battler);

        if (damage != healing || damage != NO_NUMBER) {
            clear16(targets_missed, rd16(battler_bit + battler));
            BattleApplyDamage(user, (u8)battler);
            if (battler == rd8(golem_shields)) {
                damage = rd16(damage_waiting + battler);
                if (damage != NO_NUMBER) {
                    u16 left = rd16(golem_hit_points);
                    damage = rd16(damage_waiting + battler);
                    wr16(golem_hit_points, left >= damage ? (u16)(left - damage) : 0);
                }
            }
            healing = rd16(healing_waiting + battler);
            if (healing != NO_NUMBER) {
                wr16(healing_waiting + battler, healing | HEALS);
                inc16(battle_scratch_3);
                if (rd16(damage_waiting + battler) == NO_NUMBER) {
                    dec16(battle_scratch_3);
                    wr16(damage_waiting + battler, rd16(healing_waiting + battler));
                    wr16(healing_waiting + battler, NO_NUMBER);
                }
            }
        }
        if (rd16(battler_bit + battler) & rd16(targets_missed)) {
            wr16(damage_waiting + battler, MISSES);
        }
        if (rd16(damage_waiting + battler) != NO_NUMBER) {
            inc16(battle_scratch_2);
        }
    }
    many = rd8(battle_scratch_2) >= MANY;
    many = BattleOrderFewNumbers(many);
    BattleOrderManyNumbers(many);

    if (rd16(battle_scratch_3) != 0) {
        u8 count = 0;
        for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
            u16 healing = rd16(healing_waiting + battler);
            wr16(damage_waiting + battler, healing);
            if (healing != NO_NUMBER) {
                count++;
            }
        }
        many = BattleOrderFewNumbers(count >= MANY);
        BattleOrderManyNumbers(many);
    }
    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        wr16(healing_waiting + battler, NO_NUMBER);
        wr16(damage_waiting + battler, NO_NUMBER);
    }
}

/*
 * @routine C2:6398 BattleOrderFewNumbers
 * WHAT IT DOES: Orders the damage numbers one by one, when there are few.
 * HOW: Order $0B with the battler's place, and the number behind it.
 * WAITS: no.
 * Entry: c set if there are five or more, which does nothing here. Exit: the same.
 */
bool BattleOrderFewNumbers(bool c)
{
    int battler;

    if (c) {
        return true;
    }
    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        u16 number = rd16(damage_waiting + battler);
        if (number != NO_NUMBER) {
            wr16(display_order + 2, number);
            BattleOrderAddKind_a16(W(battler >> 1, ORDER_DAMAGE_ONE));
        }
    }
    return false;
}

/*
 * @routine C2:63B4 BattleOrderManyNumbers
 * WHAT IT DOES: Orders all the damage numbers at once, when there are many.
 * HOW: Order 3, then the ten words from $33D0 are copied to the next set of 20 bytes at
 * $2BCE; $3A34 counts the sets.
 * WAITS: no.
 * Entry: c clear if there are four or fewer, which does nothing here. Exit: nothing.
 */
void BattleOrderManyNumbers(bool c)
{
    enum { SETS = 0x2BCE, SET_BYTES = 20 };
    u8 set;

    if (!c) {
        return;
    }
    BattleOrderAddKind(ORDER_DAMAGE_ALL);
    set = rd8(number_set_count);
    inc8(number_set_count);
    move_up(AT(0x7E, BattleMultiplyBytes(W(set, SET_BYTES)) + SETS), damage_waiting, SET_BYTES);
}

/*
 * @routine C2:63DB BattleActRecordAdd
 * WHAT IT DOES: Puts the act record at $A0 at the end of the records to be shown.
 * HOW: 16 bytes to $2C6E plus $3A32, which goes up by 16 and wraps at 256.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActRecordAdd(void)
{
    enum { RECORDS = 0x2C6E, RECORD_BYTES = 16 };
    u8 end = rd8(act_records_end);

    move_up(AT(0x7E, end + RECORDS), AT(0x7E, 0x00A0), RECORD_BYTES);
    wr8(act_records_end, (u8)(end + RECORD_BYTES));
}

/*
 * @routine C2:6400 BattleActRecordClear
 * WHAT IT DOES: Empties the act record.
 * HOW: The 16 bytes from $A0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActRecordClear(void)
{
    int i;

    for (i = 6; i >= 0; i -= 2) {
        wr16(act_record_flags + i, 0);
        wr16(act_record_covered + i, 0);
    }
}

/* Asks the display code for a service, unless it is service 2 while bit 7 of $B1 holds it back. */
static u16 display_service(u8 service)
{
    if (service == 2) {
        u8 held = rd8(battle_marks);
        if (held & 0x80) {
            return held;
        }
    }
    return BattleGfxRequest(service);
}

/*
 * @routine C2:6411 BattleDisplayCall
 * WHAT IT DOES: Has the display code of bank C1 do one of its services.
 * HOW: Goes through the door at C1:0000 with 16-bit index registers. Service 2 is left
 * out while bit 7 of $B1 is set.
 * WAITS: as the service does.
 * Entry: a the service. Exit: a what the service hands back.
 */
u16 BattleDisplayCall(u8 a)
{
    return display_service(a);
}

/* The same for a caller with 16-bit index registers. */
void BattleDisplayCall_x16(u8 a)
{
    (void)display_service(a);
}

/*
 * @routine C2:642D BattleActOrderShow
 * WHAT IT DOES: Orders display act $14 for the targets, with the act's number.
 * HOW: The targets from $B8 are the order's last two bytes, $B6 its second.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActOrderShow(void)
{
    wr16(display_order + 2, rd16(act_targets));
    (void)BattleOrderAddWord(W(rd8(act_shown_number), ORDER_SHOW));
}
