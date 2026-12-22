/* The numbers for damage and healing that come up over battlers. */
#include "ff6.h"

enum {
    MISS = 0x40,            /* of a number's high byte: the word for a miss instead */
    HEALING = 0x80,         /* it is shown in the other colour */
    SHOWN = 0x01,
    NUMBER_MASK = 0x3FFF,
    TILE_BYTES = 0x20
};

/* The number's four digits, thousands first, a byte each. */
static const u32 DIGITS[4] = { number_digit_tiles, number_digit_tiles + 1, number_digit_tiles + 2, (number_digit_tiles + 3) };

/* Takes a number apart and hands back the place of its first digit that is shown.
   $0014 gets half its width in dots, 4 for each digit. */
static u8 first_digit(void)
{
    u8 first = 0;

    wr16(display_scratch_3, 0x10);
    while (first < 3 && (rd16(DIGITS[first]) & 0x00FF) == 0) {
        first++;
        wr16(display_scratch_3, 0x10 - first * 4);
    }
    return first;
}

static u16 copy_digit(u8 digit, u32 bank, u16 to)
{
    u16 from = rd16(digit_tiles + digit * 2);

    wr16(display_scratch_2, TILE_BYTES / 2);
    do {
        wr16(bank + to, rd16(picture_ram + from));
        from += 2;
        to += 2;
    } while (dec16(display_scratch_2) != 0);
    return to;
}

/*
 * @routine C1:A484 BattleGfxClearNumberTiles
 * WHAT IT DOES: Empties the place where the numbers shown together are built.
 * HOW: 5 KB from $7F:E400 on. It also means to clear the numbers' states, but the data
 * bank is still $7F, so the zeros go to $7F:7B3F and the three tables after it, and the
 * real ones in bank $7E stay as they were.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearNumberTiles(void)
{
    for (u16 i = 0; i != 0x1400; i += 2) {
        wr16(layer3_frame_maps + i, 0);
    }
    for (u8 i = 0; i != 10; i += 2) {
        wr16(picture_ram + VER(31551, 31503) + i, 0);
        wr16(picture_ram + VER(31561, 31513) + i, 0);
        wr16(picture_ram + VER(31571, 31523) + i, 0);
        wr16(picture_ram + VER(31581, 31533) + i, 0);
    }
}

/* Asks the vertical blank for a piece of one of the four single numbers' tiles. */
static void send_number(u32 places_low, u32 places_high)
{
    u8 place = rd8(single_number_next) * 2;
    u8 high;

    wr8(tile_strip_vram, rd8(places_low + place));
    high = rd8(places_high + place);
    wr8(tile_strip_vram + 1, high);
    inc8(tile_strip_asked);
    (void)BattleGfxFrameStep(high);
}

static u8 command_byte(u8 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

/*
 * @routine C1:A4B0 BattleGfxShowSingleNumber
 * WHAT IT DOES: Shows one number over one battler, from the scene command's own data.
 * HOW: Four numbers can be on the screen at once, used in turn ($632E). If the battler
 * still has one, 8 frames go by first. The tiles of the four digits, or of the word for a
 * miss, are put together at $60B3 with nothing in front of the first digit, and are sent
 * by the vertical blank. Before that four empty tiles go to the address from C1:A5C8, the
 * row below in the sprites' tile sheet; the number itself goes to the one from C1:A5D0. If
 * byte 3 of the command is $FF the old number is taken away and no new one comes.
 * WAITS: yes, three frames, and 8 more when the battler has a number already.
 * Entry: the high byte of `kept` is 0; byte 1 of the command is the battler, bytes 2 and 3
 * the number. Exit: nothing.
 */
void BattleGfxShowSingleNumber(u16 kept)
{
    u16 slot;
    u8 flags;

    wr8(single_number_next, rd8(single_number_next) & 3);
    slot = W(HI(kept), rd8(single_number_next));
    wr8(single_number_shown + slot, 0);
    wr8(single_number_step + slot, 0);
    (void)BattleGfxFrameStep(slot);

    for (u8 i = 0; i != 4; i++) {
        if (rd8(single_number_shown + i) != 0) {
            u8 battler = command_byte(1);
            if (battler == rd8(single_number_target + i)) {
                (void)BattleGfxWaitFrames(8);
                break;
            }
        }
    }
    for (u8 i = 0; i != 4 * TILE_BYTES; i++) {
        wr8(single_number_tiles + i, 0);
    }
    send_number(number_blank_vram, number_blank_vram + 1);

    flags = command_byte(3);
    if (flags == 0xFF) {
        return;
    }
    wr8(display_scratch_8, flags);
    if (flags & MISS) {
        for (u8 i = 0; i != 2 * TILE_BYTES; i += 2) {
            wr16(single_number_tiles + 32 + i, rd16(miss_tiles + i));
        }
        wr8(display_scratch_3, 8);
    } else {
        u16 number = rd16(AT(0x7E, rd16(display_command_pointer)) + 2) & NUMBER_MASK;
        u16 to = PTR(single_number_tiles);

        wr8(number_zero_tile, 0);
        (void)BattleGfxNumberDigits(number);
        for (u8 i = first_digit(); i != 4; i++) {
            to = BattleGfxCopyDigitLow(LO(rd16(DIGITS[i])), to);
        }
    }

    wr8(single_number_next, rd8(single_number_next) & 3);
    slot = rd8(single_number_next);
    wr8(single_number_target + slot, command_byte(1));
    wr8(single_number_width + slot, rd8(display_scratch_3));
    wr8(single_number_unused + slot, 0);
    wr8(single_number_step + slot, 0);
    wr8(single_number_shown + slot, (rd8(display_scratch_8) & HEALING) | SHOWN);
    send_number(number_send_vram, number_send_vram + 1);
    inc8(single_number_next);
}

/*
 * @routine C1:A5D8 BattleGfxCopyDigitLow
 * WHAT IT DOES: Copies a digit's tile to where a single number is put together.
 * HOW: 32 bytes from the place in bank $7F that C1:A732 gives for the digit.
 * WAITS: no.
 * Entry: the digit, where in bank $7E it goes. Exit: the place after it.
 */
u16 BattleGfxCopyDigitLow(u8 digit, u16 to)
{
    return copy_digit(digit, zero_word, to);
}

/*
 * @routine C1:A5F7 BattleGfxShowNumbers
 * WHAT IT DOES: Shows the numbers of all battlers who were hit together.
 * HOW: Takes the next row ($7B3D) of the lists at $2BCE: ten words, party first, $FF in
 * the high byte for none. Each number's tiles are built at $7F:E400, at the places
 * C1:A746 gives, 128 bytes each, and all are sent to word address $2600 at once. A number
 * is switched on ($7B3F) only if its battler can be seen; $7B53 is half its width in
 * dots and $7B5D its age. The width of a miss stays 0.
 * WAITS: yes, frame by frame while the tiles go to video memory.
 * Entry: nothing. Exit: 0 in the high byte.
 */
u16 BattleGfxShowNumbers(void)
{
    enum { PARTY = 4, ROW_BYTES = 20 };
    u8 row;
    u16 at, result;

    BattleGfxClearNumberTiles();
    wr8(numbers_ready, 0);
    row = rd8(number_row);
    inc8(number_row);
    (void)BattleGfxStartMultiply(W(row, ROW_BYTES));
    at = rd8(RDMPYL);
    wr8(display_scratch_1, 10);
    wr8(display_scratch_4, 0);
    wr8(display_scratch_9, 0);
    do {
        u8 flags, battler;

        wr8(display_scratch_3, 0);
        flags = rd8(number_sets + 1 + at);
        wr8(display_scratch_8, flags);
        if (flags != 0xFF) {
            u8 seen;

            if (flags & MISS) {
                u16 to = rd16(number_places + rd8(display_scratch_9) * 2);
                for (u8 i = 0; i != 2 * TILE_BYTES; i += 2) {
                    wr16(picture_ram + 32 + to + i, rd16(miss_tiles + i));
                }
            } else {
                u16 number = rd16(number_sets + at) & NUMBER_MASK;
                u16 to;

                wr8(number_zero_tile, 0);
                (void)BattleGfxNumberDigits(number);
                to = rd16(number_places + rd8(display_scratch_9) * 2);
                for (u8 i = first_digit(); i != 4; i++) {
                    to = BattleGfxCopyDigitHigh(LO(rd16(DIGITS[i])), to);
                }
            }

            battler = rd8(display_scratch_9);
            if (battler >= PARTY) {
                seen = rd8(battler_enemy_bits + battler);
                seen &= rd8(enemies_in_battle);
                seen &= rd8(enemies_shown);
            } else {
                seen = rd8(number_bits + battler);
                seen &= rd8(members_in_battle);
                seen &= rd8(members_targetable_a);
                seen &= rd8(members_targetable_b);
            }
            if (seen != 0) {
                wr8(number_shown + battler, (rd8(display_scratch_8) & HEALING) | SHOWN);
            }
        }
        battler = rd8(display_scratch_9);
        wr8(number_half_width + battler, rd8(display_scratch_3));
        wr8(number_age + battler, 0);
        inc8(display_scratch_9);
        at += 2;
    } while (dec8(display_scratch_1) != 0);

    wr16(display_scratch_1, 0x0C00);
    result = BattleGfxSendInPieces(0x7F, PTR(layer3_frame_maps), 0x2600);
    inc8(numbers_ready);
    return result;
}

/*
 * @routine C1:A712 BattleGfxCopyDigitHigh
 * WHAT IT DOES: Copies a digit's tile to where the numbers shown together are built.
 * HOW: 32 bytes from the place in bank $7F that C1:A732 gives for the digit.
 * WAITS: no.
 * Entry: the digit, where in bank $7F it goes. Exit: the place after it.
 */
u16 BattleGfxCopyDigitHigh(u8 digit, u16 to)
{
    return copy_digit(digit, picture_ram, to);
}
