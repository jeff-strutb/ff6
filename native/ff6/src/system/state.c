/* state.c: the game's state as a whole: for the engine, and for a file (state.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "nshvc/nshvc.h"
#include "system/state.h"

/* More than all tile sets, maps and values by line together. Only what is used of it takes memory. */
enum { ROOM_BYTES = 32 << 20, ALIGNMENT = 16, ROOM_POINTERS = 1024 };

static u8 *room;                        /* this run's, also when a quick save is loaded */
static size_t room_used;
static void *room_pointers[ROOM_POINTERS];      /* the variables that point into it */
static u32 room_pointer_count;
STATE_LINK(room_pointers);

/* ---- where the groups lie ---- */

/* Each has two stretches: the variables that begin as zeros, and those that begin with values. */
typedef struct Stretch { u8 *begin, *end; } Stretch;
enum { STRETCHES = 2 };

#if STATE_BY_ORDER
/* The build links the groups one after the other, with these between them (CMakeLists.txt). */
extern u8 state_mark_0_zeros[], state_mark_1_zeros[], state_mark_2_zeros[], state_mark_3_zeros[];
extern u8 state_mark_0_values[], state_mark_1_values[], state_mark_2_values[], state_mark_3_values[];
static const Stretch stretches[STATE_GROUPS][STRETCHES] = {
    { { state_mark_0_zeros, state_mark_1_zeros }, { state_mark_0_values, state_mark_1_values } },
    { { state_mark_1_zeros, state_mark_2_zeros }, { state_mark_1_values, state_mark_2_values } },
    { { state_mark_2_zeros, state_mark_3_zeros }, { state_mark_2_values, state_mark_3_values } }
};
#else
/* The linker knows where the sections of state_section.h begin and end. */
#ifdef __APPLE__
#define SECTION_BEGIN(name) __asm("section$start$__DATA$" name)
#define SECTION_END(name) __asm("section$end$__DATA$" name)
#else
/* Weak: a group without a variable of one kind has no such section, and then both are 0, which is a stretch of nothing. */
#define SECTION_BEGIN(name) __asm("__start_" name) __attribute__((weak, visibility("hidden")))
#define SECTION_END(name) __asm("__stop_" name) __attribute__((weak, visibility("hidden")))
#endif
#define SECTION(variable, name) extern u8 variable##_begin[] SECTION_BEGIN(name), variable##_end[] SECTION_END(name)
SECTION(game_zeros, "ff6_zeros");
SECTION(game_values, "ff6_values");
SECTION(run_zeros, "ff6_run_zeros");
SECTION(run_values, "ff6_run_values");
SECTION(sound_zeros, "ff6_snd_zeros");
SECTION(sound_values, "ff6_snd_values");
static const Stretch stretches[STATE_GROUPS][STRETCHES] = {
    { { game_zeros_begin, game_zeros_end }, { game_values_begin, game_values_end } },
    { { run_zeros_begin, run_zeros_end }, { run_values_begin, run_values_end } },
    { { sound_zeros_begin, sound_zeros_end }, { sound_values_begin, sound_values_end } }
};
#endif

#ifdef __APPLE__
extern const StateLinks links_begin[] __asm("section$start$__DATA$ff6_link");
extern const StateLinks links_end[] __asm("section$end$__DATA$ff6_link");
#else
extern const StateLinks links_begin[] __asm("__start_ff6_link") __attribute__((visibility("hidden")));
extern const StateLinks links_end[] __asm("__stop_ff6_link") __attribute__((visibility("hidden")));
#endif

static size_t stretch_bytes(const Stretch *stretch)
{
    return (size_t)(stretch->end - stretch->begin);
}

size_t state_group_size(StateGroup group)
{
    return stretch_bytes(&stretches[group][0]) + stretch_bytes(&stretches[group][1]);
}

/* ---- for the engine ---- */

static void keep_group(StateGroup group, const char *zeros, const char *values)
{
    const char *const names[STRETCHES] = { zeros, values };

    for (unsigned i = 0; i < STRETCHES; i++) {
        if (stretch_bytes(&stretches[group][i]) != 0) {
            nshvc_ahead_keep(stretches[group][i].begin, stretch_bytes(&stretches[group][i]), names[i]);
        }
    }
}

void state_start(void)
{
    room = malloc(ROOM_BYTES);
    if (room == NULL) {
        fprintf(stderr, "state: no memory\n");
        abort();
    }
    if (STATE_RUNS_AHEAD) {
        keep_group(STATE_OF_GAME, "variables that begin as zeros", "variables that begin with values");
        keep_group(STATE_OF_RUN, "the run's variables that begin as zeros", "the run's variables that begin with values");
    }
}

/* What an update run ahead makes is forgotten with it, and its room is given out again: so it is cleared here. */
void state_room(void *pointer, size_t bytes)
{
    void *made = room + room_used;

    bytes = (bytes + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT;
    if (bytes > ROOM_BYTES - room_used || room_pointer_count == ROOM_POINTERS) {
        fprintf(stderr, "state: ROOM_BYTES or ROOM_POINTERS is too small\n");
        abort();
    }
    room_used += bytes;
    room_pointers[room_pointer_count++] = pointer;
    memset(made, 0, bytes);
    memcpy(pointer, &made, sizeof made);
}

/* The engine takes note only when the size is another than before. */
void state_update_ends(void)
{
    if (STATE_RUNS_AHEAD && room_used != 0) {
        nshvc_ahead_keep(room, room_used, "tiles, maps and lines");
    }
}

/* ---- pointers in a file ---- */

/* There a pointer is one of these with a place in its lower bits, or 0. The program lies as a whole wherever the system
   puts it, so its places count from the first of the game's variables, before it or behind. */
enum { KIND_AT = 62, PROGRAM_MOST = 1 << 28 };          /* bytes to either side: more than any build has */
static const u64 IN_ROOM = (u64)1 << KIND_AT, IN_DATA = (u64)2 << KIND_AT, IN_PROGRAM = (u64)3 << KIND_AT;
static const u64 PLACE = ((u64)1 << KIND_AT) - 1;

typedef bool TurnLink(u64 *word, size_t room_bytes);

static uintptr_t program_middle(void)
{
    return (uintptr_t)stretches[STATE_OF_GAME][0].begin;
}

static bool pack_link(u64 *word, size_t room_bytes)
{
    uintptr_t at = (uintptr_t)*word, from = at - program_middle() + PROGRAM_MOST;
    u32 in_data;

    if (at == 0) {
        return true;
    }
    if (at - (uintptr_t)room <= room_bytes) {
        *word = IN_ROOM | (at - (uintptr_t)room);
    } else if (data_holds((const u8 *)at, &in_data)) {
        *word = IN_DATA | in_data;
    } else if (from < 2 * (uintptr_t)PROGRAM_MOST) {
        *word = IN_PROGRAM | from;
    } else {
        return false;
    }
    return true;
}

static bool unpack_link(u64 *word, size_t room_bytes)
{
    u64 kind = *word & ~PLACE, place = *word & PLACE;

    if (*word == 0) {
        return true;
    }
    if (kind == IN_ROOM && place <= room_bytes) {
        *word = (uintptr_t)room + place;
    } else if (kind == IN_DATA && place <= data_size()) {
        *word = (uintptr_t)data_at((u32)place);
    } else if (kind == IN_PROGRAM && place < 2 * (u64)PROGRAM_MOST) {
        *word = program_middle() + (uintptr_t)place - PROGRAM_MOST;
    } else {
        return false;
    }
    return true;
}

/* Where a group's copy has a variable; NULL: it is not of the group. */
static u8 *place_in_copy(StateGroup group, u8 *copy, const void *variable)
{
    uintptr_t at = (uintptr_t)variable;

    for (unsigned i = 0; i < STRETCHES; i++) {
        const Stretch *stretch = &stretches[group][i];

        if (at >= (uintptr_t)stretch->begin && at < (uintptr_t)stretch->end) {
            return copy + (at - (uintptr_t)stretch->begin);
        }
        copy += stretch_bytes(stretch);
    }
    return NULL;
}

static bool turn_at(u8 *place, TurnLink *turn, size_t room_bytes)
{
    u64 word;

    memcpy(&word, place, sizeof word);
    if (!turn(&word, room_bytes)) {
        return false;
    }
    memcpy(place, &word, sizeof word);
    return true;
}

/* Every pointer that is named in the group. The places between the entries, where a build has any, are 0. */
static bool turn_named(StateGroup group, u8 *copy, TurnLink *turn, size_t room_bytes)
{
    for (const StateLinks *links = links_begin; links < links_end; links++) {
        u8 *first = links->first != NULL ? place_in_copy(group, copy, links->first) : NULL;

        for (u32 i = 0; first != NULL && i < links->times * links->count; i++) {
            u8 *place = first + (size_t)(i / links->count) * links->apart + i % links->count * sizeof(void *);

            if (!turn_at(place, turn, room_bytes)) {
                fprintf(stderr, "state: a pointer leads nowhere (entry %td, %u)\n", links - links_begin, i);
                return false;
            }
        }
    }
    return true;
}

/* Those that state_room has set. */
static bool turn_room_pointers(u8 *copy, void *const *variables, u32 count, TurnLink *turn, size_t room_bytes)
{
    for (u32 i = 0; i < count; i++) {
        u8 *place = place_in_copy(STATE_OF_GAME, copy, variables[i]);

        if (place == NULL || !turn_at(place, turn, room_bytes)) {
            fprintf(stderr, "state: a pointer of state_room's leads nowhere (%u)\n", i);
            return false;
        }
    }
    return true;
}

/* ---- copies ---- */

void state_group_read(StateGroup group, u8 *copy)
{
    for (unsigned i = 0; i < STRETCHES; i++) {
        memcpy(copy, stretches[group][i].begin, stretch_bytes(&stretches[group][i]));
        copy += stretch_bytes(&stretches[group][i]);
    }
}

void state_group_write(StateGroup group, const u8 *copy)
{
    for (unsigned i = 0; i < STRETCHES; i++) {
        memcpy(stretches[group][i].begin, copy, stretch_bytes(&stretches[group][i]));
        copy += stretch_bytes(&stretches[group][i]);
    }
}

bool state_group_pack(StateGroup group, u8 *copy)
{
    return turn_named(group, copy, pack_link, 0);
}

bool state_group_unpack(StateGroup group, u8 *copy)
{
    return turn_named(group, copy, unpack_link, 0);
}

/* The variables, and behind them what is used of the room. */
size_t state_copy_size(void)
{
    return state_group_size(STATE_OF_GAME) + room_used;
}

bool state_copy(u8 *copy)
{
    state_group_read(STATE_OF_GAME, copy);
    memcpy(copy + state_group_size(STATE_OF_GAME), room, room_used);
    return turn_room_pointers(copy, room_pointers, room_pointer_count, pack_link, room_used)
        && turn_named(STATE_OF_GAME, copy, pack_link, room_used);
}

bool state_take(u8 *copy, size_t bytes)
{
    size_t variables = state_group_size(STATE_OF_GAME), room_bytes = bytes - variables;
    u8 *own_room = room;
    void *const *pointers = (void *const *)(const void *)place_in_copy(STATE_OF_GAME, copy, room_pointers);
    u32 count;

    if (bytes < variables || room_bytes > ROOM_BYTES) {
        return false;
    }
    memcpy(&count, place_in_copy(STATE_OF_GAME, copy, &room_pointer_count), sizeof count);
    if (count > ROOM_POINTERS || !turn_named(STATE_OF_GAME, copy, unpack_link, room_bytes)
        || !turn_room_pointers(copy, pointers, count, unpack_link, room_bytes)) {
        return false;
    }
    state_group_write(STATE_OF_GAME, copy);
    room = own_room;
    memcpy(room, copy + variables, room_bytes);
    return true;
}
