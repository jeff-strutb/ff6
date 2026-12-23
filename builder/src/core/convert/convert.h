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
#define PATCHED_BYTES 0x400000

typedef void ConvertProgress(void *context, double done);

/* game.dat, with the game in English and in Japanese, from the US version's cartridge and the Japanese one's, both
 * without a copier's header. `patched` is what bonus_cartridge gave, or NULL for the game without the bonus content.
 * The data is the caller's to free. NULL when it cannot be made, with the reason in `error`. */
uint8_t *convert_cartridges(const uint8_t *english, const uint8_t *japanese, const uint8_t *patched, size_t *size,
                            ConvertProgress *progress, void *context, char *error, size_t error_size);

/* The US cartridge with the bonus content of the Game Boy Advance version in it, from the patch that brings it there
 * (FFVI SNES Advance 1.8.2, Regular): the patch itself or the zip it comes in. PATCHED_BYTES bytes, the caller's to
 * free. NULL when the file is not that. */
uint8_t *bonus_cartridge(const uint8_t *english, const uint8_t *file, size_t size);

#endif
