/* palette_cycle.c: colours that move by themselves on a map: water that flows, lamps that glow. */
#include "field/field_map.h"

/* How far each of the map's two groups of colours is. */
typedef struct CycleClock { u8 frames, step; } CycleClock;
static CycleClock cycle_clocks[CYCLES_AT_ONCE];     /* $10E7, $10E9 */

/*
 * @routine C0:8D17 MapPaletteCycleLoad
 * WHAT IT DOES: Starts the two moving groups of colours that the map asks for.
 */
void MapPaletteCycleLoad(void)
{
    for (unsigned n = 0; n < CYCLES_AT_ONCE; n++) {
        cycle_clocks[n] = (CycleClock){ 0, 0 };
    }
}

/*
 * @routine C0:8DC8 MapPaletteCycleCount
 * WHAT IT DOES: Counts a frame for one group of colours and tells when it has been through all its steps.
 */
static bool count_frame(const PaletteCycle *cycle, CycleClock *clock)
{
    clock->frames++;
    if (clock->frames != cycle->step_frames) {
        return false;
    }
    clock->frames = 0;
    clock->step++;
    if (clock->step != cycle->steps) {
        return false;
    }
    clock->step = 0;
    return true;
}

/* One part of a colour, the lowest of whose bits is `low`, brought down to `share` 256ths. */
static u16 darkened(u16 colour, unsigned low, u8 share)
{
    unsigned part = colour >> low & 0x1F;

    return (u16)(part * share / 256 << low);
}

/*
 * @routine C0:8E04 MapPaletteGlow
 * WHAT IT DOES: Darkens a group of colours by the present step's share, so that over the steps they glow and dim.
 */
static void glow(const PaletteCycle *cycle, u8 step)
{
    u8 share = palette_glow_shares[step];

    for (unsigned n = cycle->first; n < cycle->first + cycle->count; n++) {
        u16 kept = field_colours_kept[n];

        field_colours[n] = darkened(kept, 0, share) | darkened(kept, 5, share) | darkened(kept, 10, share);
    }
}

/*
 * @routine C0:8E6B MapPaletteCopyFrame
 * WHAT IT DOES: Shows the present step's own colours of a group.
 */
static void show_frame(const PaletteCycle *cycle, u8 step)
{
    const u16 *from = palette_cycle_colours + step * COLOURS_TO_A_STEP + cycle->frames_from;

    for (unsigned n = 0; n < cycle->count; n++) {
        field_colours[cycle->first + n] = from[n];
    }
}

/*
 * @routine C0:8EA9 MapPaletteRotate
 * WHAT IT DOES: Turns a group of colours round by one place: the first goes to the end, the others move down.
 */
static void rotate(const PaletteCycle *cycle)
{
    unsigned last = cycle->first + cycle->count - 1u;
    u16 first = field_colours[cycle->first];

    for (unsigned n = cycle->first; n < last; n++) {
        field_colours[n] = field_colours[n + 1];
    }
    field_colours[last] = first;
}

/*
 * @routine C0:8D74 MapPaletteCycleStep
 * WHAT IT DOES: Each frame, moves the map's two groups of colours on.
 * HOW: Colours turn round by one place each time their steps are over; the other kinds are set anew every frame,
 * whether the step changed or not.
 */
void MapPaletteCycleStep(void)
{
    if (map_properties.palette_cycle == 0) {
        return;
    }
    for (unsigned n = 0; n < CYCLES_AT_ONCE; n++) {
        const PaletteCycle *cycle = &palette_cycles[map_properties.palette_cycle - 1][n];
        CycleClock *clock = &cycle_clocks[n];

        switch ((PaletteCycleKind)cycle->kind) {
        case CYCLE_COUNTS:
            count_frame(cycle, clock);
            break;
        case CYCLE_ROTATES:
            if (count_frame(cycle, clock)) {
                rotate(cycle);
            }
            break;
        case CYCLE_SHOWS_FRAMES:
            count_frame(cycle, clock);
            show_frame(cycle, clock->step);
            break;
        case CYCLE_GLOWS:
            count_frame(cycle, clock);
            glow(cycle, clock->step);
            break;
        case CYCLE_NONE:
            break;
        }
    }
}
