/* movies.c: the PlayStation version's two movies, from the player's own disc.
 *
 * The same as native/ff6/tools/convert/movies.py: they go beside game.dat sector for sector as the disc has them, and the
 * game decodes them itself. The disc is an image of whole sectors (.bin), and what is looked at is what is on it: its
 * file's name says nothing. The disc's third movie is cut together from these two and is left out. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"

#define SECTOR 2352u                    /* of a sector's bytes: all, those before its data, and the data's */
#define HEAD 24u
#define DATA 2048u
#define FIRST_DESCRIPTOR 16u
#define ENTRY 33u                       /* the bytes of a folder's entry before its name */

static const struct { const char *name, *on_disc, *md5; } k_movie[RB_MOVIES] = {
    { "opening.str", "OPENING.STR", "08d99bd495d0149411540f8991aa6a68" },
    { "ending.str", "ENDING.STR", "487843b01787a52762c73e4d7e4b3af7" },
};

typedef struct disc { FILE *f; uint32_t sectors; } disc;
typedef struct place { uint32_t first, size; } place;      /* a file or folder on the disc: its first sector, its bytes */

const char *rb_movie_file(int movie) { return k_movie[movie].name; }

static uint32_t number(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static uint32_t sectors_of(uint32_t size) { return size / DATA + (size % DATA != 0); }

static int read_sectors(disc *d, uint32_t first, uint32_t count, uint8_t *out)
{
    return first <= d->sectors && count <= d->sectors - first && fseek(d->f, (long)(first * SECTOR), SEEK_SET) == 0 &&
           fread(out, SECTOR, count, d->f) == count;
}

/* where `name` is in a folder; 1 when it is there */
static int find(disc *d, place folder, const char *name, place *out)
{
    uint8_t s[SECTOR];
    const uint8_t *p = s + HEAD;
    size_t len = strlen(name);
    uint32_t i, at;
    for (i = 0; i < sectors_of(folder.size); i++) {
        if (!read_sectors(d, folder.first + i, 1, s))
            return 0;
        for (at = 0; at + ENTRY < DATA && p[at] > ENTRY && at + p[at] <= DATA; at += p[at]) {     /* (none goes over a sector's end) */
            uint32_t n = p[at + 32];
            if (n >= len && ENTRY + n <= p[at] && !memcmp(p + at + ENTRY, name, len) && (n == len || p[at + ENTRY + len] == ';')) {
                out->first = number(p + at + 2);
                out->size = number(p + at + 10);
                return 1;
            }
        }
    }
    return 0;
}

static int is_image(const char *path)
{
    const char *dot = strrchr(path, '.');
    return dot && (dot[1] | 32) == 'b' && (dot[2] | 32) == 'i' && (dot[3] | 32) == 'n' && !dot[4];
}

typedef struct search { rb_movies *out; int others; } search;

static int try_disc(void *ctx, const char *path)
{
    search *s = ctx;
    uint8_t sector[SECTOR];
    const uint8_t *descriptor = sector + HEAD;
    uint64_t size = is_image(path) ? rb_file_size(path) : 0;
    place root, folder, movie[RB_MOVIES];
    disc d;
    int m, ok;
    if (!size || size % SECTOR || size > 0x7FFFFFFFu || !(d.f = rb_fopen(path, "rb")))
        return 0;
    d.sectors = (uint32_t)(size / SECTOR);
    ok = read_sectors(&d, FIRST_DESCRIPTOR, 1, sector) && !memcmp(descriptor + 1, "CD001", 5);
    if (ok) {
        root.first = number(descriptor + 156 + 2);
        root.size = number(descriptor + 156 + 10);
        ok = find(&d, root, "MOVIE", &folder);
    }
    for (m = 0; ok && m < RB_MOVIES; m++)
        ok = find(&d, folder, k_movie[m].on_disc, &movie[m]);
    if (!ok) {                                  /* (another disc altogether) */
        fclose(d.f);
        return 0;
    }
    for (m = 0; ok && m < RB_MOVIES; m++) {
        uint32_t count = movie[m].size / DATA;
        rb_md5 h;
        uint8_t digest[16];
        char hex[33];
        ok = count > 0 && count <= d.sectors && (s->out->data[m] = malloc((size_t)count * SECTOR)) != NULL &&
             read_sectors(&d, movie[m].first, count, s->out->data[m]);
        if (!ok)
            break;
        s->out->n[m] = (size_t)count * SECTOR;
        rb_md5_init(&h);
        rb_md5_update(&h, s->out->data[m], s->out->n[m]);
        rb_md5_final(&h, digest);
        rb_md5_hex(digest, hex);
        ok = !strcmp(hex, k_movie[m].md5);
    }
    fclose(d.f);
    if (!ok) {
        rb_movies_free(s->out);
        s->others = 1;
    }
    return ok;
}

int rb_movies_find(const char *dir, rb_movies *out)
{
    search s = { out, 0 };
    memset(out, 0, sizeof *out);
    return rb_each_file(dir, 1, try_disc, &s) ? 1 : s.others ? -1 : 0;
}

void rb_movies_free(rb_movies *m)
{
    int i;
    for (i = 0; i < RB_MOVIES; i++)
        free(m->data[i]);
    memset(m, 0, sizeof *m);
}
