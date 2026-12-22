/* state.c: the game's state told to the engine (state.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "system/state.h"

/* More than all tile sets, maps and values by line together. Only what is used of it takes memory. */
enum { ROOM_BYTES = 32 << 20, ALIGNMENT = 16 };

static u8 *room;
static size_t room_used;

#if STATE_IS_KEPT
/* Where the two sections of state_section.h begin and end, as the linker has them. */
#ifdef __APPLE__
extern u8 zeros_begin[] __asm("section$start$__DATA$ff6_zeros"), zeros_end[] __asm("section$end$__DATA$ff6_zeros");
extern u8 values_begin[] __asm("section$start$__DATA$ff6_values"), values_end[] __asm("section$end$__DATA$ff6_values");
#else
extern u8 zeros_begin[] __asm("__start_ff6_zeros"), zeros_end[] __asm("__stop_ff6_zeros");
extern u8 values_begin[] __asm("__start_ff6_values"), values_end[] __asm("__stop_ff6_values");
#endif

static void keep_variables(void)
{
    nshvc_ahead_keep(zeros_begin, (size_t)(zeros_end - zeros_begin), "variables that begin as zeros");
    nshvc_ahead_keep(values_begin, (size_t)(values_end - values_begin), "variables that begin with values");
}
#else
static void keep_variables(void)
{
}
#endif

void state_start(void)
{
    room = malloc(ROOM_BYTES);
    if (room == NULL) {
        fprintf(stderr, "state: no memory\n");
        abort();
    }
    keep_variables();
}

/* What an update run ahead makes is forgotten with it, and its room is given out again: so it is cleared here. */
void *state_room(size_t bytes)
{
    u8 *made = room + room_used;

    bytes = (bytes + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT;
    if (bytes > ROOM_BYTES - room_used) {
        fprintf(stderr, "state: ROOM_BYTES is too small\n");
        abort();
    }
    room_used += bytes;
    return memset(made, 0, bytes);
}

/* The engine takes note only when the size is another than before. */
void state_update_ends(void)
{
    if (STATE_IS_KEPT && room_used != 0) {
        nshvc_ahead_keep(room, room_used, "tiles, maps and lines");
    }
}
