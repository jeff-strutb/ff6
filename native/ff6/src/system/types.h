/* types.h: the number types, and the two versions of the game. */
#ifndef FF6_TYPES_H
#define FF6_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;

/* JP 1 builds Final Fantasy VI (Japan), 0 Final Fantasy III (USA, Rev 1). */
#ifndef JP
#define JP 0
#endif
#if JP
#define VER(us, jp) (jp)
#else
#define VER(us, jp) (us)
#endif

#define COUNT(array) (sizeof(array) / sizeof((array)[0]))

/* bit n of a set kept as bytes, lowest bit first */
static inline bool bit_get(const u8 *set, unsigned n) { return (set[n >> 3] >> (n & 7)) & 1; }
static inline void bit_put(u8 *set, unsigned n, bool on)
{
    if (on) {
        set[n >> 3] |= (u8)(1u << (n & 7));
    } else {
        set[n >> 3] &= (u8)~(1u << (n & 7));
    }
}

#endif
