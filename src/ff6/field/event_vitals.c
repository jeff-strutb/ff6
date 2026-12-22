/* Event commands for a character's condition: status, hit points and magic points. */
#include "ff6.h"

enum {
    CHARACTERS_END = 0x250,     /* sixteen characters of 37 bytes; past them, no such character */
    CHANGE_IS_LOSS = 0x80,
    CHANGE_AMOUNT = 0x7F,
    CHANGE_TO_FULL = 0x7F,
    MOST_HIT_POINTS = 9999,
    MOST_MAGIC_POINTS = 999
};

/*
 * @routine C0:AE2D EventClearStatus
 * WHAT IT DOES: Event command $88: takes status ailments off a character.
 * HOW: The status word is masked with the operand, whose clear bits are the ones to go.
 * WAITS: no.
 * Entry: acc goes to the character finder; the character in $EB, the mask in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventClearStatus(u16 acc)
{
    u16 character = EventCharacterOffset(acc);

    if (character < CHARACTERS_END) {
        u16 status = rd16(character_status + character);

        wr16(character_status + character, status & rd16(event_parameters + 1));
        acc = 0;
    }
    return EventNextCommand(W(HI(acc), 4));
}

/*
 * @routine C0:AE47 EventSetStatus
 * WHAT IT DOES: Event command $89: gives a character status ailments.
 * HOW: The operand's bits are set in the status word.
 * WAITS: no.
 * Entry: acc goes to the character finder; the character in $EB, the bits in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventSetStatus(u16 acc)
{
    u16 character = EventCharacterOffset(acc);

    if (character < CHARACTERS_END) {
        u16 status = rd16(character_status + character);

        wr16(character_status + character, status | rd16(event_parameters + 1));
        acc = 0;
    }
    return EventNextCommand(W(HI(acc), 4));
}

/*
 * @routine C0:AE61 EventToggleStatus
 * WHAT IT DOES: Event command $8A: turns a character's status ailments on or off.
 * HOW: The operand's bits are turned over in the status word.
 * WAITS: no.
 * Entry: acc goes to the character finder; the character in $EB, the bits in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventToggleStatus(u16 acc)
{
    u16 character = EventCharacterOffset(acc);

    if (character < CHARACTERS_END) {
        u16 status = rd16(character_status + character);

        wr16(character_status + character, status ^ rd16(event_parameters + 1));
        acc = 0;
    }
    return EventNextCommand(W(HI(acc), 4));
}

/* The points and what is to be added to them, but no more than the most there can be. */
static u16 raised(u32 points, u32 amount)
{
    u16 sum = rd16(points);

    sum += rd16(amount);
    if (sum >= rd16(field_scratch_3)) {
        sum = rd16(field_scratch_3);
    }
    return sum;
}

/*
 * @routine C0:AE7B EventChangeHitPoints
 * WHAT IT DOES: Event command $8B: gives a character hit points or takes some.
 * HOW: The operand's low seven bits pick an amount from a table of powers of two, 1 to
 * 128; $7F fills them up. The top bit makes it a loss, which never kills: at least 1
 * is left, unless there were none to begin with.
 * WAITS: no.
 * Entry: acc goes to the character finder; the character in $EB, the change in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventChangeHitPoints(u16 acc)
{
    u16 character = EventCharacterOffset(acc);
    u32 points = character_hp + character;
    u16 finder;
    u8 change;

    if (character >= CHARACTERS_END) {
        return EventNextCommand(W(HI(acc), 3));
    }
    finder = FieldFindMostHitPoints(character);
    change = rd8(event_parameters + 1) & CHANGE_AMOUNT;
    if (change == CHANGE_TO_FULL) {
        wr16(points, rd16(field_scratch_3));
    } else {
        u32 amount = event_hp_amounts + W(HI(finder), change << 1);

        if (!(rd8(event_parameters + 1) & CHANGE_IS_LOSS)) {
            wr16(points, raised(points, amount));
        } else {
            u16 left = rd16(points);

            if (left != 0) {
                left -= rd16(amount);
                if ((s16)left <= 0) {
                    left = 1;
                }
            }
            wr16(points, left);
        }
    }
    return EventNextCommand(3);
}

/* Half, a quarter or an eighth more, as the two top bits of the maximum say. */
static void add_equipment_bonus(u8 bonus)
{
    u16 most;

    switch (bonus) {
    case 0x00:
        break;
    case 0x40:
        most = rd16(field_scratch_3);
        wr16(field_scratch_3, (u16)(most + rd16(field_scratch_5)));
        break;
    case 0x80:
        most = rd16(field_scratch_3);
        wr16(field_scratch_3, (u16)(most + rd16(field_scratch_4)));
        break;
    default:
        most = rd16(field_scratch_3);
        wr16(field_scratch_3, (u16)(most + rd16(field_scratch_6)));
        break;
    }
}

/* The maximum itself, and its half, quarter and eighth beside it. */
static void split_maximum(u16 most)
{
    wr16(field_scratch_3, most);
    wr16(field_scratch_4, most >> 1);
    wr16(field_scratch_5, most >> 2);
    wr16(field_scratch_6, most >> 3);
}

/*
 * @routine C0:AEE8 FieldFindMostHitPoints
 * WHAT IT DOES: Works out a character's most hit points with what the equipment adds.
 * HOW: The top two bits of the maximum word are the bonus: 1 a quarter, 2 a half, 3 an
 * eighth. The answer, 9999 at the most, is left in $1E.
 * WAITS: no.
 * Entry: character, the offset of its 37 bytes. Exit: always 0.
 */
u16 FieldFindMostHitPoints(u16 character)
{
    split_maximum(rd16(character_hp_most + character) & 0x3FFF);
    add_equipment_bonus(rd8(character_hp_most + 1 + character) & 0xC0);
    if (rd16(field_scratch_3) > MOST_HIT_POINTS) {
        wr16(field_scratch_3, MOST_HIT_POINTS);
    }
    return 0;
}

/*
 * @routine C0:AF3E EventChangeMagicPoints
 * WHAT IT DOES: Event command $8C: gives a character magic points or takes some.
 * HOW: As the command for hit points, but may leave none, and the table of amounts holds
 * nothing but zeroes: only $7F, which fills them up, does anything. With the bonus of an
 * eighth the finder hands back a high byte that is not zero, and the amount is then read
 * from that many times 256 bytes past the table (an original bug).
 * WAITS: no.
 * Entry: acc goes to the character finder; the character in $EB, the change in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventChangeMagicPoints(u16 acc)
{
    u16 character = EventCharacterOffset(acc);
    u32 points = character_mp + character;
    u16 finder;
    u8 change;

    if (character >= CHARACTERS_END) {
        return EventNextCommand(W(HI(acc), 3));
    }
    finder = FieldFindMostMagicPoints(character);
    change = rd8(event_parameters + 1) & CHANGE_AMOUNT;
    if (change == CHANGE_TO_FULL) {
        wr16(points, rd16(field_scratch_3));
    } else {
        u32 amount = event_mp_amounts + W(HI(finder), change << 1);

        if (!(rd8(event_parameters + 1) & CHANGE_IS_LOSS)) {
            wr16(points, raised(points, amount));
        } else {
            u16 left = rd16(points);

            left -= rd16(amount);
            if ((s16)left < 0) {
                left = 0;
            }
            wr16(points, left);
        }
    }
    return EventNextCommand(3);
}

/*
 * @routine C0:AFA3 FieldFindMostMagicPoints
 * WHAT IT DOES: Works out a character's most magic points with what the equipment adds.
 * HOW: As for hit points, with 999 as the most there can be. The path for the bonus of an
 * eighth forgets to clear the accumulator, so it hands back the sum it worked out.
 * WAITS: no.
 * Entry: character, the offset of its 37 bytes.
 * Exit: 0, or with the bonus of an eighth the sum before its cap; the answer is in $1E.
 */
u16 FieldFindMostMagicPoints(u16 character)
{
    u16 leftover = 0;
    u8 bonus;

    split_maximum(rd16(character_mp_most + character) & 0x3FFF);
    bonus = rd8(character_mp_most + 1 + character) & 0xC0;
    add_equipment_bonus(bonus);
    if (bonus == 0xC0) {
        leftover = rd16(field_scratch_3);
    }
    if (rd16(field_scratch_3) > MOST_MAGIC_POINTS) {
        wr16(field_scratch_3, MOST_MAGIC_POINTS);
    }
    return leftover;
}
