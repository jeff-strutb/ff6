/* convert_main.c: the builder's converter by itself, for build.sh to compare with convert.py: convert ROM OUT.dat */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "convert/convert.h"

int main(int argc, char **argv)
{
    static uint8_t rom[CARTRIDGE_BYTES];
    char why[256] = "";
    uint8_t *data = NULL;
    size_t size = 0;
    FILE *file = argc == 3 ? fopen(argv[1], "rb") : NULL;
    int whole = file != NULL && fread(rom, 1, sizeof rom, file) == sizeof rom;

    if (file != NULL) {
        fclose(file);
    }
    if (!whole) {
        fprintf(stderr, "usage: convert ROM OUT.dat (a ROM of %d bytes)\n", CARTRIDGE_BYTES);
        return 2;
    }
    data = convert_cartridge(rom, memcmp(&rom[0xFFC0], "FINAL FANTASY 6", 15) == 0, &size, NULL, NULL, why, sizeof why);
    if (data == NULL) {
        fprintf(stderr, "convert: %s\n", why);
        return 1;
    }
    file = fopen(argv[2], "wb");
    whole = file != NULL && fwrite(data, 1, size, file) == size;
    whole = file != NULL && fclose(file) == 0 && whole;
    free(data);
    return whole ? 0 : 1;
}
