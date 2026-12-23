/* convert.h: makes the game's data, game.dat, from the player's own cartridges.
 *
 * The same work as native/ff6/tools/convert.py, part by part and in the same order, for people who have no Python:
 * what comes out is the same file byte for byte, which build.sh holds the two to. The parts are in convert_*.c, the
 * places in the cartridge are written there and nowhere else. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define CARTRIDGE_BYTES 0x300000
#define ADVANCE_BYTES 0x800000

typedef void ConvertProgress(void *context, double done);

/* The US version's cartridge and the Japanese one's, both without a copier's header; and those of the Game Boy Advance
 * version, which the bonus content is from: both of them, or NULL twice for the game without it. */
typedef struct Cartridges {
    const uint8_t *english, *japanese, *english_advance, *japanese_advance;
} Cartridges;

/* game.dat, with the game in English and in Japanese. The data is the caller's to free. NULL when it cannot be made,
 * with the reason in `error`. */
uint8_t *convert_cartridges(const Cartridges *cartridges, size_t *size, ConvertProgress *progress, void *context,
                            char *error, size_t error_size);

#endif
