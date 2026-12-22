/* Putting the field program's variables and the world map's direct page aside, and back. */
#include "ff6.h"

enum {
    FIELD_STATE = 0x7E0520, /* what the field program keeps from $0520 to $0BFF */
    FIELD_STATE_KEPT = 0x7EF120,
    FIELD_STATE_BYTES = 0x06E0,
    PAGE_BYTES = 0x0100
};

/*
 * @routine EE:908C WorldKeepFieldState
 * WHAT IT DOES: Puts the field program's variables aside, so that the world map can use their
 * place.
 * HOW: Copies the $06E0 bytes from $0520 on to $7E:F120 with one block move.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldKeepFieldState(void)
{
    move_up(FIELD_STATE_KEPT, FIELD_STATE, FIELD_STATE_BYTES);
}

/*
 * @routine EE:909F WorldFieldStateBack
 * WHAT IT DOES: Brings back the field program's variables when the world map is left.
 * HOW: Copies the $06E0 bytes at $7E:F120 to $0520 and on with one block move. The world map's
 * direct page copy at $0A00 is overwritten by it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldFieldStateBack(void)
{
    move_up(FIELD_STATE, FIELD_STATE_KEPT, FIELD_STATE_BYTES);
}

/*
 * @routine EE:90B2 WorldKeepDirectPage
 * WHAT IT DOES: Puts the world map's direct page aside before a battle, which uses the same page.
 * HOW: Copies $0000 to $00FF to $0A00, a word at a time, in rows of 16 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldKeepDirectPage(void)
{
    u16 at;

    for (at = 0; at != PAGE_BYTES; at += 2) {
        wr16(world_direct_page_kept + at, rd16(world_direct_page + at));
    }
}

/*
 * @routine EE:90FC WorldDirectPageBack
 * WHAT IT DOES: Brings back the world map's direct page after a battle, so that the map goes on
 * where it was.
 * HOW: Copies $0A00 to $0AFF to $0000, a word at a time, in rows of 16 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldDirectPageBack(void)
{
    u16 at;

    for (at = 0; at != PAGE_BYTES; at += 2) {
        wr16(world_direct_page + at, rd16(world_direct_page_kept + at));
    }
}
