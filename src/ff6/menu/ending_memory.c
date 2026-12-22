/* The work RAM that the ending's ground tables overwrite: kept before them, put back after. */
#include "ff6.h"

enum { KEPT_BYTES = 0x054C };

/* Copies from the first byte up; the place counts from the zero word at $00. */
static void copy_kept_bytes(u32 to, u32 from)
{
    u16 i = rd16(zero_word);

    do {
        wr8(to + i, rd8(from + i));
        i++;
    } while (i != KEPT_BYTES);
}

/*
 * @routine D4:CF3B EndingMemoryKeep
 * WHAT IT DOES: Keeps the work RAM from $0600 to $0B4B while the ending uses it for the ground's tables.
 * HOW: Copies it byte by byte to $7F:4000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMemoryKeep(void)
{
    copy_kept_bytes(ending_memory_kept, ending_ground_cosine_first);
}

/*
 * @routine D4:CF4B EndingMemoryPutBack
 * WHAT IT DOES: Puts the work RAM from $0600 to $0B4B back once the ending is over.
 * HOW: Copies it byte by byte from $7F:4000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMemoryPutBack(void)
{
    copy_kept_bytes(ending_ground_cosine_first, ending_memory_kept);
}
