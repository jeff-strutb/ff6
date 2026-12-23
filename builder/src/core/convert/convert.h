/* convert.h: makes the game's data, game.dat, from the player's own two cartridges.
 *
 * The same work as native/ff6/tools/convert.py, part by part and in the same order, for people who have no Python:
 * what comes out is the same file byte for byte, which build.sh holds the two to. The parts are in convert_*.c, the
 * places in the cartridge are written there and nowhere else. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define CARTRIDGE_BYTES 0x300000

typedef void ConvertProgress(void *context, double done);

/* game.dat, with the game in English and in Japanese, from the US version's cartridge and the Japanese one's, both
 * without a copier's header. The data is the caller's to free. NULL when it cannot be made, with the reason in
 * `error`. */
uint8_t *convert_cartridges(const uint8_t *english, const uint8_t *japanese, size_t *size, ConvertProgress *progress,
                            void *context, char *error, size_t error_size);

#endif
