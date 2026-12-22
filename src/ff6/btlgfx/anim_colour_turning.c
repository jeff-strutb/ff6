/* Battle animations: colours that go round in a row. */
#include "ff6.h"

/*
 * Two parameters: how the row lies in its palette, first colour above and number of
 * colours below, then the palette's number above and below it how many frames each step
 * lasts. A counter for each of the 16 palettes, at $6085, holds the frames that are left.
 * Both sets of colours turn: the shown one at $7E00 and the clean one at $7C00.
 */
static u8 script_byte(u16 i)
{
    return rd8(rd24(anim_script_at) + i);
}

/* Offset of the palette whose number is in the upper half of $28; left there too. */
static u16 palette_offset(void)
{
    u16 palette = (u16)((rd16(display_scratch_13) & 0xF0) << 1);

    wr16(display_scratch_13, palette);
    return palette;
}

/*
 * @routine C1:F165 BattleGfxTurnColoursDown
 * WHAT IT DOES: Moves a row of colours one place down; the first becomes the last.
 * HOW: The first is kept aside while each takes the next one's place. The count at $24
 * runs down to 0; a row of one colour would run round through all of 65,536 steps.
 * WAITS: no.
 * Entry: acc: high byte 0; the first colour at $22, how many at $24, the palette in the
 * upper half of $28. Exit: 0.
 */
u16 BattleGfxTurnColoursDown(u16 acc)
{
    u8 first = (u8)(rd8(display_scratch_10) << 1);
    u16 at;
    u16 kept_shown;
    u16 kept_clean;

    wr8(display_scratch_10, first);
    wr8(display_scratch_10 + 1, 0);
    at = W(HI(acc), rd8(display_scratch_10));
    wr8(display_scratch_11 + 1, 0);
    at += palette_offset();
    (void)dec16(display_scratch_11);
    kept_shown = rd16(battle_colours + at);
    kept_clean = rd16(battle_colours_kept + at);
    do {
        wr16(battle_colours + at, rd16(battle_colours + 2 + at));
        wr16(battle_colours_kept + at, rd16(battle_colours_kept + 2 + at));
        at += 2;
    } while (dec16(display_scratch_11) != 0);
    wr16(battle_colours_kept + at, kept_clean);
    wr16(battle_colours + at, kept_shown);
    return 0;
}

/*
 * @routine C1:F1A7 BattleGfxTurnColoursUp
 * WHAT IT DOES: Moves a row of colours one place up; the last becomes the first.
 * HOW: As the routine before, from the last colour down.
 * WAITS: no.
 * Entry: acc: high byte 0; the first colour at $22, how many at $24, the palette in the
 * upper half of $28. Exit: 0.
 */
u16 BattleGfxTurnColoursUp(u16 acc)
{
    u8 first = (u8)(rd8(display_scratch_10) << 1);
    u8 last;
    u16 at;
    u16 kept_shown;
    u16 kept_clean;

    wr8(display_scratch_10, first);
    wr8(display_scratch_10 + 1, 0);
    last = (u8)(dec8(display_scratch_11) << 1);
    last += rd8(display_scratch_10);
    at = W(HI(acc), last);
    wr8(display_scratch_11 + 1, 0);
    at += palette_offset();
    kept_shown = rd16(battle_colours + at);
    kept_clean = rd16(battle_colours_kept + at);
    do {
        wr16(battle_colours + at, rd16(last_sprite_palette_clean + 30 + at));
        wr16(battle_colours_kept + at, rd16(menu_jobs + 14 + at));
        at -= 2;
    } while (dec16(display_scratch_11) != 0);
    wr16(battle_colours_kept + at, kept_clean);
    wr16(battle_colours + at, kept_shown);
    return 0;
}

/*
 * @routine C1:F1ED BattleGfxAnimTurnCounter
 * WHAT IT DOES: Finds the counter that belongs to a turning row of colours.
 * HOW: The second parameter's upper half, the palette's number.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the counter's number.
 */
u16 BattleGfxAnimTurnCounter(u16 acc)
{
    return W(HI(acc), script_byte(1) >> 4);
}

/* Puts the parameters where the turning routines look. Returns the last byte read. */
static u8 load_row(void)
{
    u8 palette;

    wr8(display_scratch_10, script_byte(0) >> 4);
    wr8(display_scratch_11, script_byte(0) & 0x0F);
    palette = script_byte(1);
    wr8(display_scratch_13, palette);
    return palette;
}

/* Starts the counter again after a step. Returns the number of frames. */
static u8 start_counter(u16 counter)
{
    u8 frames = script_byte(1) & 0x0F;

    wr8(colour_turn_frames + counter, frames);
    return frames;
}

/* Counts the frame, steps over a parameter and gives back A and the slot. */
static struct r_a16_x16 end_turn(u16 acc, u16 counter)
{
    (void)dec8(colour_turn_frames + counter);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    return (struct r_a16_x16){ acc, rd16(animation_slot) };
}

/*
 * @routine C1:F1F8 BattleGfxAnimTurnColoursUp
 * WHAT IT DOES: Script command: turns a row of colours one place up when it is time to.
 * HOW: The palette's counter goes down by one each time; the step is taken when it has
 * reached 0, and the counter starts again.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the counter as it was found or set, and the slot.
 */
struct r_a16_x16 BattleGfxAnimTurnColoursUp(u16 acc)
{
    u16 counter = BattleGfxAnimTurnCounter(acc);
    u8 left = rd8(colour_turn_frames + counter);

    acc = W(HI(acc), left);
    if (left == 0) {
        acc = BattleGfxTurnColoursUp(W(HI(acc), load_row()));
        acc = W(HI(acc), start_counter(counter));
    }
    return end_turn(acc, counter);
}

/*
 * @routine C1:F230 BattleGfxAnimTurnColoursDown
 * WHAT IT DOES: Script command: turns a row of colours one place down when it is time to.
 * HOW: As the command before, the other way round.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the counter as it was found or set, and the slot.
 */
struct r_a16_x16 BattleGfxAnimTurnColoursDown(u16 acc)
{
    u16 counter = BattleGfxAnimTurnCounter(acc);
    u8 left = rd8(colour_turn_frames + counter);

    acc = W(HI(acc), left);
    if (left == 0) {
        acc = BattleGfxTurnColoursDown(W(HI(acc), load_row()));
        acc = W(HI(acc), start_counter(counter));
    }
    return end_turn(acc, counter);
}
