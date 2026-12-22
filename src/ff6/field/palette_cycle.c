/* Colours that move by themselves on a map: water that flows, lamps that glow. */
#include "ff6.h"

/*
 * Two of them can run at once, 8 bytes each from $10E7:
 * +0 frames since the last step, +1 frames to a step, +2 step, +3 kind (high
 * four bits, 8 and up for none) and number of steps (low four), +4 where its
 * colours start in the palette, in bytes, +5 their length in bytes less 2,
 * +6 where its colours start in E6:F200.
 */
enum { CYCLE_SIZE = 8, CYCLES_END = 2 * CYCLE_SIZE };
enum { CYCLE_NOTHING, CYCLE_ROTATE, CYCLE_FRAMES, CYCLE_GLOW };

/*
 * @routine C0:8D17 MapPaletteCycleLoad
 * WHAT IT DOES: Sets up the two moving groups of colours that the map asks for.
 * HOW: The map's $053A, less one, picks 12 bytes at C0:9825, six for each group;
 * they go into its record in another order and the two counters start at 0. With
 * $053A at 0 nothing is set up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPaletteCycleLoad(void)
{
    u8 set = rd8(map_palette_cycle);
    u16 from, cycle;

    if (set == 0) {
        return;
    }
    wr8(WRMPYA, (u8)(set - 1));
    wr8(WRMPYB, 12);
    from = rd16(RDMPYL);
    cycle = rd16(zero_word);
    do {
        wr8(palette_cycle_kind + cycle, rd8(palette_cycle_table + from));
        wr8(palette_cycle_speed + cycle, rd8(palette_cycle_table + 1 + from));
        wr8(palette_cycle_start + cycle, rd8(palette_cycle_table + 2 + from));
        wr8(palette_cycle_length + cycle, rd8(palette_cycle_table + 3 + from));
        wr8(palette_cycle_source + cycle, rd8(palette_cycle_table + 4 + from));
        wr8(palette_cycle_source + 1 + cycle, rd8(palette_cycle_table + 5 + from));
        wr8(palette_cycle_frames + cycle, 0);
        wr8(palette_cycle_step + cycle, 0);
        from = (u16)(from + 6);
        cycle = (u8)(cycle + CYCLE_SIZE);
    } while (cycle != CYCLES_END);
}

/*
 * @routine C0:8D74 MapPaletteCycleStep
 * WHAT IT DOES: Each frame, moves the map's two groups of colours on.
 * HOW: By the group's kind: 0 only counts; 1 turns the colours round by one
 * place each time the count of steps is full; 2 copies the step's colours from
 * ROM; 3 darkens the colours by the step's share. Kinds 2 and 3 do it every
 * frame, whether the step changed or not.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the indexes. Exit: nothing.
 */
void MapPaletteCycleStep(u16 a)
{
    u16 acc = a;    /* its high byte goes through all the calls and into the index */
    u16 cycle;

    if (rd8(map_palette_cycle) == 0) {
        return;
    }
    cycle = rd16(zero_word);
    do {
        u8 kind = rd8(palette_cycle_kind + cycle);
        if (!(kind & 0x80)) {
            u16 entry = W(HI(acc), 0);
            acc = entry;
            switch (kind >> 4) {
            case CYCLE_NOTHING:
                acc = MapPaletteCycleCount(entry, cycle);
                break;
            case CYCLE_ROTATE:
                acc = MapPaletteCycleCount(entry, cycle);
                if (LO(acc) == 0) {
                    acc = MapPaletteRotate(acc, cycle);
                }
                break;
            case CYCLE_FRAMES:
                acc = MapPaletteCycleCount(entry, cycle);
                acc = MapPaletteCopyFrame(acc, cycle);
                break;
            case CYCLE_GLOW:
                acc = MapPaletteCycleCount(entry, cycle);
                acc = MapPaletteGlow(acc, cycle);
                break;
            default:
                break;
            }
        }
        cycle = W(HI(acc), cycle + CYCLE_SIZE);
    } while (LO(cycle) != CYCLES_END);
}

/*
 * @routine C0:8DC8 MapPaletteCycleCount
 * WHAT IT DOES: Counts a frame for one group of colours and tells when it has
 * been through all its steps.
 * HOW: The frame count goes back to 0 at the frames of a step and the step moves
 * on; the step goes back to 0 at the number of steps.
 * WAITS: no.
 * Entry: A's high byte is only handed back, Y the group's record.
 * Exit: 0 when the steps start over, else 1 with A's high byte as it was.
 */
u16 MapPaletteCycleCount(u16 a, u16 y)
{
    u8 frames = inc8(palette_cycle_frames + y);

    if (frames == rd8(palette_cycle_speed + y)) {
        u8 steps;

        wr8(palette_cycle_frames + y, 0);
        (void)inc8(palette_cycle_step + y);
        steps = rd8(palette_cycle_kind + y) & 0x0F;
        if (steps == rd8(palette_cycle_step + y)) {
            wr8(palette_cycle_step + y, 0);
            return 0;
        }
    }
    return W(HI(a), 1);
}

/* A colour channel, left where it lies in its byte, times the share set before. */
static u8 darkened(u8 channel)
{
    wr8(WRMPYB, channel);
    return rd8(RDMPYH);
}

/*
 * @routine C0:8E04 MapPaletteGlow
 * WHAT IT DOES: Darkens a group of colours by the present step's share, so that
 * over the steps they glow and dim.
 * HOW: C0:8DF2 has the shares, in 256ths: up from $70 to $F0 and down again.
 * Each channel of the untouched palette at $7E:7200 is multiplied by it, and the
 * colour put together at $7E:7400. $1E and $1F are scratch.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the indexes; Y the group's
 * record. Exit: 0.
 */
u16 MapPaletteGlow(u16 a, u16 y)
{
    u8 high = HI(a);
    u16 step = W(high, rd8(palette_cycle_step + y));
    u16 color, left;

    wr8(WRMPYA, rd8(palette_glow_shares + step));
    color = W(high, rd8(palette_cycle_start + y));
    left = W(high, rd8(palette_cycle_length + y) + 2);
    do {
        u8 channel;
        u16 green;

        channel = rd8(background_colours_kept + color) & 0x1F;
        wr8(field_scratch_3, darkened(channel) & 0x1F);
        channel = rd8(background_colours_kept + 1 + color) & 0x7C;
        wr8(field_scratch_3 + 1, darkened(channel) & 0x7C);
        channel = (u8)((rd16(background_colours_kept + color) & 0x03E0) >> 2);
        green = (u16)((darkened(channel) & 0xF8) << 2);
        wr16(background_colours + color, green | rd16(field_scratch_3));
        color = (u16)(color + 2);
        left = (u16)(left - 2);
    } while (left != 0);
    return 0;
}

/*
 * @routine C0:8E6B MapPaletteCopyFrame
 * WHAT IT DOES: Copies the present step's colours of a group from ROM.
 * HOW: The colours of the steps lie 32 bytes apart in E6:F200, from the group's
 * own start on; they go to $7E:7400 through the pointer at $2A.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the step; Y the group's
 * record. Exit: 0.
 */
u16 MapPaletteCopyFrame(u16 a, u16 y)
{
    u16 from, left;

    wr8(field_scratch_pointer, rd8(palette_cycle_start + y));
    wr8(field_scratch_pointer + 1, HI(PTR(background_colours)));
    wr8(field_scratch_pointer + 2, BANK(background_colours));
    from = W(HI(a), rd8(palette_cycle_step + y));
    from = (u16)(from << 5);
    from = (u16)(from + rd16(palette_cycle_source + y));
    left = (u16)(rd8(palette_cycle_length + y) + 2);
    do {
        u16 color = rd16(palette_cycle_colors + from);
        wr16(rd24(field_scratch_pointer), color);
        inc16(field_scratch_pointer);
        inc16(field_scratch_pointer);
        from = (u16)(from + 2);
        left = (u16)(left - 2);
    } while (left != 0);
    return 0;
}

/*
 * @routine C0:8EA9 MapPaletteRotate
 * WHAT IT DOES: Turns a group of colours round by one place.
 * HOW: The first colour at $7E:7400 is kept at $1E, the others move down by one,
 * and it goes in last; $20 is the last one's place.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the index; Y the group's
 * record. Exit: 0.
 */
u16 MapPaletteRotate(u16 a, u16 y)
{
    u8 start = rd8(palette_cycle_start + y);
    u16 color = W(HI(a), start);

    wr8(field_scratch_4, (u8)(start + rd8(palette_cycle_length + y)));
    wr8(field_scratch_4 + 1, 0);
    wr16(field_scratch_3, rd16(background_colours + color));
    do {
        wr16(background_colours + color, rd16(background_colours + 2 + color));
        color = (u16)(color + 2);
    } while (color != rd16(field_scratch_4));
    wr16(background_colours + color, rd16(field_scratch_3));
    return 0;
}
