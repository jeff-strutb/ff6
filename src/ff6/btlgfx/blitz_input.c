/* Entering a Blitz: the buttons pressed, and which Blitz they make. */
#include "ff6.h"

/* Forgets the targets and lets the menu go on at the step kept in $7A83. */
static u8 forget_targets(void)
{
    u8 step;

    wr8(target_members, 0);
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
    step = rd8(step_after_targets);
    wr8(menu_steps, step);
    return step;
}

/* Whether the presses kept at $E9FE are those wanted at $EA1E, with "yes" at the end. */
static bool presses_match(void)
{
    enum { BUTTON_YES = 0x0080 };
    u16 at = 0;
    u16 pressed;

    do {
        wr16(battle_nmi_scratch_1, rd16(blitz_wanted + at));
        pressed = rd16(blitz_presses + at);
        if ((pressed & rd16(battle_nmi_scratch_1)) == 0) {
            return false;
        }
        at += 2;
    } while (at != rd16(battle_nmi_scratch_7));
    if ((rd16(enemies_coming + at) & BUTTON_YES) != 0) {
        return true;
    }
    return (rd16(blitz_presses + at) & BUTTON_YES) != 0;
}

/*
 * @routine C1:6F8D BattleGfxFindBlitz
 * WHAT IT DOES: Finds which Blitz the buttons pressed make.
 * HOW: Each of the eight has twelve bytes at C4:7A40: codes of what to press, and at 11 twice
 * how many. The codes are made into button masks at $EA1E. A press fits if it has any
 * button of the mask, so a slanting way takes also either of its straight ones. "Yes" may
 * come together with the last press or as the one after it.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into the first round's indexes; $E9FE, the presses.
 * Exit: a, the Blitz, 0 to 7, or $FF for none.
 */
u16 BattleGfxFindBlitz(u16 a)
{
    enum { BLITZES = 8, CODES_BYTES = 0x14, NO_BLITZ = 0xFF };
    u8 high = HI(a);
    u16 blitz, at, code;

    wr8(battle_nmi_scratch_6, 0);
    for (;;) {
        blitz = W(high, rd8(blitz_code_offsets + W(high, rd8(battle_nmi_scratch_6))));
        wr16(battle_nmi_scratch_7, W(high, rd8(blitz_codes + 11 + blitz) - 2));
        for (at = 0; at != CODES_BYTES; at += 2) {
            code = rd16(blitz_codes + blitz) & 0x00FF;
            wr16(blitz_wanted + at, rd16(blitz_button_masks + code * 2));
            blitz++;
        }
        if (presses_match()) {
            return rd8(battle_nmi_scratch_6);
        }
        high = 0;
        inc8(battle_nmi_scratch_6);
        if (rd8(battle_nmi_scratch_6) == BLITZES) {
            return NO_BLITZ;
        }
    }
}

/*
 * @routine C1:6FF5 BattleGfxStepEnterBlitz
 * WHAT IT DOES: The menu's step while a Blitz is being entered, once a frame: keeps the
 * presses until "yes" ends the entering or "no" gives it up.
 * HOW: What is pressed is kept when it differs from the frame before, one word each in a ring
 * of 16. After 64 frames with nothing new the first word is emptied, so that the entry can no
 * longer be right. With "yes" the Blitz goes into the command record, $FF when the presses
 * make none.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into an index; c, passes through. Exit: a, the last value
 * worked with; c, as the last compare or shift leaves it.
 */
struct r_a16_c BattleGfxStepEnterBlitz(u16 a, bool c)
{
    enum { TOP_BIT = 0x80, FRAMES_LEFT = 0x40 };
    u8 high = HI(a);
    u8 low;
    u16 pressed, before, at, y;

    if (rd8(menu_close_asked) != 0) {
        low = forget_targets();
        wr8(first_target_taken, 0);
        return (struct r_a16_c){ W(high, low), c };
    }

    if (rd16(battle_pad_bare) != 0) {
        pressed = rd16(battle_pad_bare);
        before = rd16(blitz_press_before);
        c = pressed >= before;
        if (pressed != before) {
            wr8(blitz_press_time, FRAMES_LEFT);
            at = W(high, (rd8(blitz_press_count) & 0x0F) << 1);
            c = false;
            inc8(blitz_press_count);
            pressed = rd16(battle_pad_bare);
            wr16(blitz_press_before, pressed);
            pressed |= rd16(blitz_presses + at);
            wr16(blitz_presses + at, pressed);
            high = 0;
        }
    } else {
        wr16(blitz_press_before, 0);
        wr8(blitz_pad_let_go, 1);
    }
    if (dec8(blitz_press_time) == 0) {
        high = 0;
        wr16(blitz_presses, 0);
    }

    low = rd8(battle_pad_pressed);
    if ((low & TOP_BIT) != 0) {
        struct r_y16_c record;

        inc8(sound_chosen_asked);
        a = BattleGfxFindBlitz(W(high, low));
        wr8(blitz_entered, LO(a));
        record = BattleGfxCommandRecord(a);
        y = record.y;
        wr8(command_records + 2 + y, rd8(blitz_entered));
        wr8(command_records + 3 + y, rd8(target_members));
        wr8(command_records + 4 + y, rd8(target_enemies));
        wr8(command_records + y, rd8(menu_member));
        low = forget_targets();
        inc8(menu_close_asked);
        inc8(command_records_filled);
        return (struct r_a16_c){ W(HI(a), low), record.c };
    }

    low = rd8(battle_pad_pressed + 1);
    if ((low & TOP_BIT) != 0) {
        inc8(sound_chosen_asked);
        low = forget_targets();
        wr8(first_target_taken, 0);
    }
    return (struct r_a16_c){ W(high, low), c };
}
