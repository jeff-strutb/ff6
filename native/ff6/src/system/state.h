/*
 * state.h: the game's state, kept as one: for run-ahead, and for the quick save.
 *
 * The picture shows the game some updates ahead of itself (system.h), after which all that those updates changed is put
 * back. So the engine has to be told of everything they can change, and that is told here, whole:
 *
 *  - Every variable of the game, wherever it is declared. The build has them all lie together, so that a new one is kept
 *    with no word said about it.
 *  - What is made while the game runs, which is made with state_room and nothing else: tiles, maps, values by line.
 *
 * The quick save (system/quick_save.h) is the same memory in a file, so that the game goes on from the very frame. Two
 * things follow from that:
 *
 *  - What belongs to this run of the program and not to the game that is played lies apart: the keys and fingers that are
 *    held, the settings, the window. A step ahead is put back with it, and a quick save leaves it alone.
 *  - A pointer means nothing in the next run. Each one in the game's state is named below its variable, and goes into the
 *    file as a place in the program, in the game's data or in state_room's memory:
 *
 *        const u8 *dialog_script;
 *        STATE_LINK(dialog_script);              a pointer, or an array of them
 *        STATE_LINKS(tasks, run);                the same in each element of an array
 *
 *    The records of flow.h hold none, nor does a union. tools/check_state.py finds those that are forgotten.
 *
 * Which file is of which group is said in CMakeLists.txt, by its name. There is a third group, the sound program and its
 * synthesizer, which run on the audio thread: a quick save has them too (sound/sound_state.c), and run-ahead has nothing
 * to do with them. What is in no group is no state: the pause screen, what drawing the picture needs for itself, and the
 * game's data, which never changes. A routine of the game that runs in update() keeps nothing in those files.
 */
#ifndef FF6_STATE_H
#define FF6_STATE_H

#include "system/types.h"

/* The numbers are STATE_GROUP's (state_section.h, CMakeLists.txt). */
typedef enum StateGroup { STATE_OF_GAME = 0, STATE_OF_RUN = 1, STATE_OF_SOUND = 2, STATE_GROUPS } StateGroup;

/* STATE_RUNS_AHEAD is 1 where the picture is shown ahead of the game, and 0 where the game never runs ahead.
   CMakeLists.txt says which. */

void state_start(void);                 /* once, before anything of the game */
/* So many zeros, there until the program ends; the pointer at `pointer`, a variable of the game's state, is set to them. */
void state_room(void *pointer, size_t bytes);
void state_update_ends(void);           /* at the end of each real update: what was made in it is kept from now on */

/* ---- for the quick save ---- */

/* The game's state as a file has it, `copy` being on an 8 byte boundary. Both are false when a pointer leads nowhere, and
   then state_take has changed nothing. It works in the copy. */
size_t state_copy_size(void);
bool state_copy(u8 *copy);
bool state_take(u8 *copy, size_t bytes);

/* The same for a group without anything of state_room's: the sound. The routines are called where nothing of it runs. */
size_t state_group_size(StateGroup group);
void state_group_read(StateGroup group, u8 *copy);              /* as it lies in memory, and back */
void state_group_write(StateGroup group, const u8 *copy);
bool state_group_pack(StateGroup group, u8 *copy);              /* its pointers for a file, and back */
bool state_group_unpack(StateGroup group, u8 *copy);

/* ---- pointers ---- */

typedef struct StateLinks {
    void *first;
    u32 count;                          /* of pointers in an element */
    u32 times, apart;                   /* the elements, and the bytes from one to the next */
    u32 end;                            /* fills it up to 32 bytes, so that they lie one behind the other */
    u64 rest;
} StateLinks;
_Static_assert(sizeof(StateLinks) == 32, "no room between two of them");

#ifdef __APPLE__
#define STATE_LINK_SECTION section("__DATA,ff6_link")
#else
#define STATE_LINK_SECTION section("ff6_link")
#endif
/* A linker that leaves out what nobody names must not leave out these. */
#define STATE_LINK_STAYS used
#if defined(__has_attribute) && defined(__ELF__)
#if __has_attribute(retain)
#undef STATE_LINK_STAYS
#define STATE_LINK_STAYS used, retain
#endif
#endif

#define STATE_LINK_NAME_OF(line) state_links_##line
#define STATE_LINK_NAME(line) STATE_LINK_NAME_OF(line)
#define STATE_LINK_ENTRY(...) \
    static const StateLinks STATE_LINK_NAME(__LINE__) \
        __attribute__((STATE_LINK_SECTION, STATE_LINK_STAYS, aligned(32))) = { __VA_ARGS__ }
#define STATE_LINK(variable) \
    STATE_LINK_ENTRY(.first = &(variable), .count = sizeof(variable) / sizeof(void *), .times = 1)
#define STATE_LINKS(array, member) \
    STATE_LINK_ENTRY(.first = &(array)[0].member, .count = sizeof((array)[0].member) / sizeof(void *), \
                     .times = COUNT(array), .apart = sizeof((array)[0]))

#endif
