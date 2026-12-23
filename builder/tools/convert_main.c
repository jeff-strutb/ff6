/* convert_main.c: the builder's converter by itself, for build.sh to compare with convert.py:
 * convert US-ROM JAPANESE-ROM OUT.dat */
#include <stdio.h>
#include <stdlib.h>

#include "convert/convert.h"

static int read_rom(const char *path, uint8_t *rom)
{
    FILE *file = fopen(path, "rb");
    int whole = file != NULL && fread(rom, 1, CARTRIDGE_BYTES, file) == CARTRIDGE_BYTES;

    if (file != NULL) {
        fclose(file);
    }
    return whole;
}

int main(int argc, char **argv)
{
    static uint8_t english[CARTRIDGE_BYTES], japanese[CARTRIDGE_BYTES];
    char why[256] = "";
    uint8_t *data;
    size_t size = 0;
    FILE *file;
    int whole;

    if (argc != 4 || !read_rom(argv[1], english) || !read_rom(argv[2], japanese)) {
        fprintf(stderr, "usage: convert US-ROM JAPANESE-ROM OUT.dat (ROMs of %d bytes)\n", CARTRIDGE_BYTES);
        return 2;
    }
    data = convert_cartridges(english, japanese, &size, NULL, NULL, why, sizeof why);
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
