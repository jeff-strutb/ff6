/* types.h: the number types, and the two languages of the game. */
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

/* The language the game is in (system/language.h), which can change from one frame to the next: so neither of these is
   for an array's size, an enum or a table that is made once. */
extern bool language_japanese;
#define JP language_japanese
#define VER(english, japanese) (language_japanese ? (japanese) : (english))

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
