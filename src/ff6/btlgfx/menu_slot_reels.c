/* The battle's Slot command: three reels, stopped one after the other by A. */
#include "ff6.h"

/*
 * Each reel ($7B8C to $7B8E) is 16 symbols of 16 lines and turns by four lines a frame. A sets
 * the asked flag of the next reel ($7B92 to $7B94); the reel stops at a whole symbol and sets
 * its stopped flag ($7B8F to $7B91). The outcome is steered: when the reels run, a random byte
 * is taken ($6179), and each symbol has bits in it that must be clear for the reels to agree.
 * If they are, the second and third reel may slip on by up to four symbols to match the first;
 * if not, the third one never stops on a match.
 */
enum {
    MENU_SLOTS_CLOSING = 7,
    MENU_SLOTS_LEFT = 0x34,
    ANY_SYMBOL = 0xFF,
    NO_MATCH = 0x80,
    SLIPS = 4,
    TURN = 4,
    WINDOW_LINE = 0x4C
};

/* The symbol of a reel, whose tables hold it in every second byte. */
static u8 reel_symbol(u32 reel, u16 a)
{
    return rd8(reel + W(HI(a), LO(a) >> 4 << 1));
}

/*
 * @routine C1:7EE4 BattleGfxFirstReelSymbol
 * WHAT IT DOES: The symbol the first reel shows.
 * HOW: The reel's place divided by 16 leads into its table of 16 symbols, two bytes each.
 * WAITS: no.
 * Entry: A the reel's place; its high byte goes into the index. Exit: the symbol, carry clear.
 */
struct r_a8_c BattleGfxFirstReelSymbol(u16 a)
{
    return (struct r_a8_c){reel_symbol(slot_reels, a), false};
}

/*
 * @routine C1:7EEF BattleGfxSecondReelSymbol
 * WHAT IT DOES: The symbol the second reel shows.
 * HOW: As the first, with its own table.
 * WAITS: no.
 * Entry: A the reel's place; its high byte goes into the index. Exit: the symbol.
 */
u8 BattleGfxSecondReelSymbol(u16 a)
{
    return reel_symbol(slot_reel_second, a);
}

/*
 * @routine C1:7EFA BattleGfxThirdReelSymbol
 * WHAT IT DOES: The symbol the third reel shows.
 * HOW: As the first, with its own table.
 * WAITS: no.
 * Entry: A the reel's place; its high byte goes into the index. Exit: the symbol.
 */
u8 BattleGfxThirdReelSymbol(u16 a)
{
    return reel_symbol(slot_reel_third, a);
}

/* A for the first time: draws the luck. Bit 2 of $2F49 sees to it that symbol 0 has none. */
static void ask_first_reel(u16 a)
{
    u8 luck;

    if (rd8(battle_options) & 4) {
        luck = BattleGfxRandom(a) | 0x3C;
    } else {
        luck = BattleGfxRandom(a);
    }
    wr8(slot_luck, luck);
    inc8(slot_reel_asked);
}

/* The second reel is to stop: on the first one's symbol with luck, anywhere without. */
static void ask_second_reel(u16 a)
{
    u8 symbol = BattleGfxFirstReelSymbol(W(HI(a), rd8(slot_reel_place))).a;
    u8 luck;

    wr8(slot_wanted_second, symbol);
    wr8(battle_nmi_scratch_6, rd8(slot_luck_masks + W(HI(a), symbol)));
    luck = rd8(slot_luck);
    luck &= rd8(battle_nmi_scratch_6);
    if (luck == 0) {
        wr8(slot_slips_left, SLIPS);
    } else {
        wr8(slot_wanted_second, ANY_SYMBOL);
    }
    inc8(slot_reel_asked + 1);
}

/* The third reel is to stop: anywhere when the first two differ, else by luck on their symbol
   or on any but theirs. */
static void ask_third_reel(u16 a)
{
    u8 wanted = ANY_SYMBOL;
    u8 second;

    wr8(battle_nmi_scratch_7, BattleGfxFirstReelSymbol(W(HI(a), rd8(slot_reel_place))).a);
    second = BattleGfxSecondReelSymbol(W(HI(a), rd8(slot_reel_place + 1)));
    wr8(battle_nmi_scratch_8, second);
    if (second == rd8(battle_nmi_scratch_7)) {
        u8 luck;

        wr8(battle_nmi_scratch_6, rd8(slot_luck_masks + W(HI(a), rd8(battle_nmi_scratch_7))));
        luck = rd8(slot_luck);
        luck &= rd8(battle_nmi_scratch_6);
        if (luck == 0) {
            wr8(slot_slips_left, SLIPS);
            wanted = rd8(battle_nmi_scratch_8);
        } else {
            wanted = rd8(battle_nmi_scratch_8) | NO_MATCH;
        }
    }
    wr8(slot_wanted_third, wanted);
    inc8(slot_reel_asked + 2);
}

/* All three stand: files what they show as the command's outcome. */
static struct r_a16_c take_outcome(u16 a)
{
    struct r_y16_c record;
    u16 outcome;
    u8 third;
    u8 member;

    wr8(battle_nmi_scratch_6, BattleGfxFirstReelSymbol(W(HI(a), rd8(slot_reel_place))).a);
    wr8(battle_nmi_scratch_6 + 1, BattleGfxSecondReelSymbol(W(HI(a), rd8(slot_reel_place + 1))));
    third = BattleGfxThirdReelSymbol(W(HI(a), rd8(slot_reel_place + 2)));
    wr8(battle_nmi_scratch_7, third);
    outcome = BattleGfxSlotOutcome(W(HI(a), third));
    record = BattleGfxCommandRecord(outcome);
    wr8(command_records + 2 + record.y, LO(outcome));
    member = rd8(menu_member);
    wr8(command_records + record.y, member);
    inc8(command_records_filled);
    inc8(menu_close_asked);
    return (struct r_a16_c){W(HI(outcome), member), record.c};
}

/* Four lines of the first reel; hands back the carry. */
static bool turn_first_reel(bool c)
{
    if (rd8(slot_reel_stopped) == 0) {
        u8 place = rd8(slot_reel_place);

        c = place >= TURN;
        wr8(slot_reel_place, (u8)(place - TURN));
        if (rd8(slot_reel_asked) != 0 && (rd8(slot_reel_place) & 0x0F) == 0) {
            inc8(slot_reel_stopped);
        }
    }
    return c;
}

/* The same for the second, which slips on while it has slips left and shows the wrong symbol. */
static bool turn_second_reel(u16 a, bool c)
{
    u8 place;
    u8 wanted;

    if (rd8(slot_reel_stopped + 1) != 0) {
        return c;
    }
    place = rd8(slot_reel_place + 1);
    c = place >= TURN;
    wr8(slot_reel_place + 1, (u8)(place - TURN));
    if (rd8(slot_reel_asked + 1) == 0 || (rd8(slot_reel_place + 1) & 0x0F) != 0) {
        return c;
    }
    wanted = rd8(slot_wanted_second);
    c = wanted == ANY_SYMBOL;
    if (wanted != ANY_SYMBOL) {
        u8 symbol = BattleGfxSecondReelSymbol(W(HI(a), rd8(slot_reel_place + 1)));

        wanted = rd8(slot_wanted_second);
        c = symbol >= wanted;
        if (symbol != wanted && rd8(slot_slips_left) != 0) {
            dec8(slot_slips_left);
            return c;
        }
    }
    inc8(slot_reel_stopped + 1);
    return c;
}

/* The third, which may also have a symbol it must not stop on. Hands back the last value of A too. */
static struct r_a16_c turn_third_reel(u16 a, bool c)
{
    u8 value = rd8(slot_reel_stopped + 2);
    u8 place;

    if (value != 0) {
        return (struct r_a16_c){W(HI(a), value), c};
    }
    place = rd8(slot_reel_place + 2);
    c = place >= TURN;
    wr8(slot_reel_place + 2, (u8)(place - TURN));
    value = rd8(slot_reel_asked + 2);
    if (value == 0) {
        return (struct r_a16_c){W(HI(a), 0), c};
    }
    value = rd8(slot_reel_place + 2) & 0x0F;
    if (value != 0) {
        return (struct r_a16_c){W(HI(a), value), c};
    }
    value = rd8(slot_wanted_third);
    if (value == ANY_SYMBOL) {
        c = true;
    } else if (value & NO_MATCH) {
        u8 symbol;

        wr8(battle_nmi_scratch_6, BattleGfxThirdReelSymbol(W(HI(a), rd8(slot_reel_place + 2))));
        value = rd8(slot_wanted_third) & 0x7F;
        symbol = rd8(battle_nmi_scratch_6);
        c = value >= symbol;
        if (value == symbol) {
            return (struct r_a16_c){W(HI(a), value), c};
        }
    } else {
        u8 wanted;

        value = BattleGfxThirdReelSymbol(W(HI(a), rd8(slot_reel_place + 2)));
        wanted = rd8(slot_wanted_third);
        c = value >= wanted;
        if (value != wanted) {
            value = rd8(slot_slips_left);
            if (value != 0) {
                dec8(slot_slips_left);
                return (struct r_a16_c){W(HI(a), value), c};
            }
        }
    }
    inc8(slot_reel_stopped + 2);
    return (struct r_a16_c){W(HI(a), value), c};
}

/*
 * @routine C1:7F05 BattleGfxSlotReels
 * WHAT IT DOES: One frame of the Slot command: A stops the next reel or takes the outcome, B
 * leaves as long as no reel has been stopped, and the reels turn.
 * HOW: See the head of this file. A reel can only be asked to stop once the one before it
 * stands. The three places go, with an offset, into the scroll table of the reels' window, four
 * entries to a reel.
 * WAITS: no.
 * Entry: the high byte of A goes into indexes; the carry is handed back if nothing changes it.
 * Exit: A the last value worked with, the carry of the last compare or subtraction.
 */
struct r_a16_c BattleGfxSlotReels(u16 a, bool c)
{
    u8 line;

    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        wr8(menu_steps, MENU_SLOTS_CLOSING);
        return (struct r_a16_c){W(HI(a), MENU_SLOTS_CLOSING), c};
    }
    if (rd8(battle_pad_repeating) & 0x80) {
        inc8(sound_chosen_asked);
        if (rd8(slot_reel_asked) == 0) {
            ask_first_reel(a);
        } else if (rd8(slot_reel_asked + 1) == 0) {
            if (rd8(slot_reel_stopped) != 0) {
                ask_second_reel(a);
            }
        } else if (rd8(slot_reel_asked + 2) == 0) {
            if (rd8(slot_reel_stopped + 1) != 0) {
                ask_third_reel(a);
            }
        } else if (rd8(slot_reel_stopped + 2) != 0) {
            return take_outcome(a);
        }
    }
    if (rd8(battle_pad_new + 1) & 0x80) {
        u8 asked = rd8(slot_reel_asked);

        asked |= rd8(slot_reel_asked + 1);
        asked |= rd8(slot_reel_asked + 2);
        if (asked == 0) {
            /* A was not pressed either, or the first flag would be set: the carry is the caller's */
            inc8(sound_chosen_asked);
            BattleGfxStepShutSlots();
            return (struct r_a16_c){W(HI(a), MENU_SLOTS_LEFT), c};
        }
    }

    line = (u8)(rd8(slot_reel_place) + WINDOW_LINE);
    wr8(column_scroll_table + 80, line);
    wr8(column_scroll_table + 82, line);
#if JP
    wr8(jp_column_scroll_table + 84, line);
    wr8(jp_column_scroll_table + 86, line);
#else
    wr8(column_scroll_table + VER(84, 132), line);
    wr8(column_scroll_table + VER(86, 134), line);
#endif
    line = (u8)(rd8(slot_reel_place + 1) + WINDOW_LINE);
#if JP
    wr8(jp_column_scroll_table + 90, line);
#else
    wr8(column_scroll_table + VER(90, 138), line);
#endif
    wr8(column_scroll_table + 92, line);
    wr8(column_scroll_table + 94, line);
    wr8(column_scroll_table + 96, line);
    c = false;
    line = add8(rd8(slot_reel_place + 2), WINDOW_LINE, &c);
    wr8(column_scroll_table + 100, line);
    wr8(column_scroll_table + 102, line);
    wr8(column_scroll_table + 104, line);
    wr8(column_scroll_table + 106, line);

    c = turn_first_reel(c);
    c = turn_second_reel(a, c);
    return turn_third_reel(a, c);
}
