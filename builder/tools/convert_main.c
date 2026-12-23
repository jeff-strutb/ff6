/* convert_main.c: the builder's converter by itself, for build.sh to compare with convert.py:
 * convert US-ROM JAPANESE-ROM OUT.dat [BONUS-PATCH] */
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

/* A file whole; NULL when it cannot be read. */
static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    uint8_t *data = NULL;
    long length = 0;

    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && fseek(file, 0, SEEK_SET) == 0
        && (data = malloc((size_t)length)) != NULL && fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        data = NULL;
    }
    *size = data != NULL ? (size_t)length : 0;
    fclose(file);
    return data;
}

int main(int argc, char **argv)
{
    static uint8_t english[CARTRIDGE_BYTES], japanese[CARTRIDGE_BYTES];
    char why[256] = "";
    uint8_t *data, *patch, *patched = NULL;
    size_t size = 0;
    FILE *file;
    int whole;

    if (argc < 4 || argc > 5 || !read_rom(argv[1], english) || !read_rom(argv[2], japanese)) {
        fprintf(stderr, "usage: convert US-ROM JAPANESE-ROM OUT.dat [BONUS-PATCH] (ROMs of %d bytes)\n",
                CARTRIDGE_BYTES);
        return 2;
    }
    if (argc == 5) {
        patch = read_file(argv[4], &size);
        patched = patch != NULL ? bonus_cartridge(english, patch, size) : NULL;
        free(patch);
        if (patched == NULL) {
            fprintf(stderr, "convert: this is not the patch with the bonus content: %s\n", argv[4]);
            return 1;
        }
    }
    data = convert_cartridges(english, japanese, patched, &size, NULL, NULL, why, sizeof why);
    free(patched);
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
