/* convert_main.c: the builder's converter by itself, for build.sh to compare with convert.py:
 * convert US-ROM JAPANESE-ROM OUT.dat [US-GBA-ROM JAPANESE-GBA-ROM] */
#include <stdio.h>
#include <stdlib.h>

#include "convert/convert.h"

static int read_rom(const char *path, uint8_t *rom, size_t size)
{
    FILE *file = fopen(path, "rb");
    int whole = file != NULL && fread(rom, 1, size, file) == size;

    if (file != NULL) {
        fclose(file);
    }
    return whole;
}

int main(int argc, char **argv)
{
    static uint8_t english[CARTRIDGE_BYTES], japanese[CARTRIDGE_BYTES];
    static uint8_t english_advance[ADVANCE_BYTES], japanese_advance[ADVANCE_BYTES];
    Cartridges cartridges = { .english = english, .japanese = japanese };
    char why[256] = "";
    uint8_t *data;
    size_t size = 0;
    FILE *file;
    int whole = (argc == 4 || argc == 6) && read_rom(argv[1], english, CARTRIDGE_BYTES)
        && read_rom(argv[2], japanese, CARTRIDGE_BYTES);

    if (whole && argc == 6) {
        whole = read_rom(argv[4], english_advance, ADVANCE_BYTES) && read_rom(argv[5], japanese_advance, ADVANCE_BYTES);
        cartridges.english_advance = english_advance;
        cartridges.japanese_advance = japanese_advance;
    }
    if (!whole) {
        fprintf(stderr, "usage: convert US-ROM JAPANESE-ROM OUT.dat [US-GBA-ROM JAPANESE-GBA-ROM]\n"
                "(ROMs of %d bytes, and of %d)\n", CARTRIDGE_BYTES, ADVANCE_BYTES);
        return 2;
    }
    data = convert_cartridges(&cartridges, &size, NULL, NULL, why, sizeof why);
    if (data == NULL) {
        fprintf(stderr, "convert: %s\n", why);
        return 1;
    }
    file = fopen(argv[3], "wb");
    whole = file != NULL && fwrite(data, 1, size, file) == size;
    whole = file != NULL && fclose(file) == 0 && whole;
    free(data);
    return whole ? 0 : 1;
}
