/* build.c: checking the player's ROMs and assembling the build.
 *
 * Mac: an app bundle, Final Fantasy VI.app: the builder's copy of the app with the game's data in it
 *   (Contents/Resources/game.dat), sealed
 * iPhone: an .ipa, the app (Payload/...app) with game.dat inside, signed with the player's Xcode
 *   signing when this Mac has it (rb_ios_signing), else unsigned for the player to sign
 * Android: an .apk with the data inside, signed with a key of the player's own (apk.c)
 * Windows, Linux: a folder with the game, game.dat and what build.sh puts beside them
 *
 * Only the data is made here, by the converter in convert/. It is the same on every system, so its
 * MD5 is known: a result that is another is refused. It is one of two, for the bonus content goes in when the Game Boy
 * Advance version's two ROMs lie beside the American one.
 *
 * The build is made in a hidden folder beside its destination and renamed into place when
 * complete; an earlier build is replaced only when it carries this builder's marker. */
#include <stdlib.h>
#include <string.h>
#include "convert/convert.h"
#include "rb_int.h"

#define MARKER ".ff6-builder"
#define DATA_FILE "game.dat"
#define COPIER_HEADER 512u                  /* what some copiers put before the ROM (.smc) */

/* what the converted data must be: without the bonus content, and with it */
static const char *const DATA_MD5[2] = { "75cd64383c2fc5410cad00baf2efcf41", "317c68c44d0d5ee2afae2b5746814319" };
/* the ROMs with the bonus content, Final Fantasy VI Advance (USA) and (Japan) */
static const char *const ADVANCE_MD5[RB_ROMS] = { "d1c3d1798a3f347fbab41f151c99dece", "09daf6531ded19b7921367084e439b2f" };

const rb_rom rb_roms[RB_ROMS] = {
    { "English", "Final Fantasy III (USA) (Rev 1)", "544311e104805e926083acf29ec664da" },
    { "Japanese", "Final Fantasy VI (Japan)", "97bf78e916b80f47cf35edf502be34dc" },
};

const char *rb_target_name(int t)
{
    return t == RB_MACOS ? "the Mac" : t == RB_IOS ? "iPhone and iPad" : t == RB_LINUX ? "Linux" : t == RB_ANDROID ? "Android" : "Windows";
}

const char *rb_output_name(int t)
{
    static const char *const ext[] = { [RB_MACOS] = ".app", [RB_IOS] = ".ipa", [RB_WINDOWS] = "", [RB_LINUX] = "", [RB_ANDROID] = ".apk" };
    static _Thread_local char name[64];
    snprintf(name, sizeof name, RB_PRODUCT "%s", ext[t]);
    return name;
}

void rb_output_path(const rb_job *job, char *out, size_t n)
{
    rb_join(out, n, job->dest_dir, rb_output_name(job->target));
}

/* ---- checks --------------------------------------------------------------------------- */
static void md5_hex(const uint8_t *p, size_t n, char hex[33])
{
    rb_md5 m;
    uint8_t d[16];
    rb_md5_init(&m);
    rb_md5_update(&m, p, n);
    rb_md5_final(&m, d);
    rb_md5_hex(d, hex);
}

/* whether the ROM calls itself by either name: its title, where the cartridge's header has it */
static int says_ff6(const uint8_t *r)
{
    return !memcmp(r + 0xFFC0, "FINAL FANTASY 3", 15) || !memcmp(r + 0xFFC0, "FINAL FANTASY 6", 15);
}

/* the ROM `which`, read, without a copier's header; NULL when the file is not that, with what it is in out */
static uint8_t *load_rom(const char *path, int which, rb_check *out)
{
    size_t n, header;
    uint8_t *r;
    char md5[33];
    int v;
    memset(out, 0, sizeof *out);
    if (rb_file_size(path) > 4 * (uint64_t)RB_ROM_SIZE) {     /* (no SNES ROM: not read whole to say so) */
        snprintf(out->note, sizeof out->note, "This is not a ROM of the game (3 MB, .sfc or .smc).");
        return NULL;
    }
    if (!(r = rb_read_file(path, &n))) {
        snprintf(out->note, sizeof out->note, "The file could not be read.");
        return NULL;
    }
    md5_hex(r, n, out->md5);
    header = n == RB_ROM_SIZE + COPIER_HEADER ? COPIER_HEADER : 0;
    if (header) {
        n -= header;
        memmove(r, r + header, n);
    }
    md5_hex(r, n, md5);
    for (v = 0; n == RB_ROM_SIZE && v < RB_ROMS; v++) {
        if (strcmp(md5, rb_roms[v].md5))
            continue;
        if (v != which) {
            snprintf(out->note, sizeof out->note, "This is %s, the other of the two: here it is %s that is needed.", rb_roms[v].dump,
                     rb_roms[which].dump);
            free(r);
            return NULL;
        }
        out->ok = 1;
        if (header)
            snprintf(out->note, sizeof out->note, "%s, with a copier's header: without it its MD5 is %s.", rb_roms[v].dump, md5);
        else
            snprintf(out->note, sizeof out->note, "%s.", rb_roms[v].dump);
        return r;
    }
    if (n > 4 && r[0] == 'P' && r[1] == 'K' && r[2] == 3)
        snprintf(out->note, sizeof out->note, "This is a zip: unzip it and choose the ROM that is in it.");
    else if (n >= RB_ROM_SIZE && says_ff6(r))
        snprintf(out->note, sizeof out->note, "This is another version of the game (the first American one, Rev 0, say), or a "
                 "changed copy: only the two dumps named here are supported.");
    else
        snprintf(out->note, sizeof out->note, "This is not a ROM of the game (3 MB, .sfc or .smc).");
    free(r);
    return NULL;
}

/* ---- the bonus content ------------------------------------------------------------------- */
typedef struct advance { uint8_t *rom[RB_ROMS]; } advance;

static int try_advance(void *ctx, const char *path)
{
    advance *a = ctx;
    char md5[33];
    size_t n;
    uint8_t *file;
    int v;
    if (rb_file_size(path) != ADVANCE_BYTES || !(file = rb_read_file(path, &n)))
        return 0;
    md5_hex(file, n, md5);
    for (v = 0; file && v < RB_ROMS; v++) {
        if (!a->rom[v] && !strcmp(md5, ADVANCE_MD5[v])) {
            a->rom[v] = file;
            file = NULL;
        }
    }
    free(file);
    return a->rom[RB_US] && a->rom[RB_JP];
}

/* the Game Boy Advance version's ROMs, as far as they lie beside the American one, whatever they are called */
static advance find_advance(const char *rom_path)
{
    advance a = { { NULL } };
    char dir[2048];
    rb_dirname(dir, sizeof dir, rom_path);
    rb_each_file(dir, try_advance, &a);
    return a;
}

static void free_advance(advance *a)
{
    free(a->rom[RB_US]);
    free(a->rom[RB_JP]);
}

int rb_check_rom(const char *path, int which, rb_check *out)
{
    uint8_t *rom = load_rom(path, which, out);
    if (rom && which == RB_US) {
        advance a = find_advance(path);
        size_t n = strlen(out->note);
        const char *bonus = a.rom[RB_US] && a.rom[RB_JP]
            ? "\nWith the bonus content: both ROMs of " RB_ADVANCE " are in its folder."
            : a.rom[RB_US] ? "\nFor the bonus content, " RB_ADVANCE " (Japan) (.gba) is missing in its folder."
            : a.rom[RB_JP] ? "\nFor the bonus content, " RB_ADVANCE " (USA) (.gba) is missing in its folder."
            : "\nFor the bonus content, put " RB_ADVANCE ", (USA) and (Japan) (.gba), in its folder.";
        snprintf(out->note + n, sizeof out->note - n, "%s", bonus);
        free_advance(&a);
    }
    free(rom);
    return out->ok;
}

#ifdef __APPLE__
int rb_ios_signing(char *desc, size_t n)
{
    char sh[2048], err[256], line[2048] = "";
    const char *argv[] = { "sh", sh, "check", NULL };
    if (!rb_host_payload("ios-sign", sh, sizeof sh, err, sizeof err) ||
        rb_run("/bin/sh", argv, NULL, NULL, line, sizeof line) != 0 || !line[0])
        return 0;
    line[strcspn(line, "\t")] = 0;                    /* the certificate's name */
    snprintf(desc, n, "%s", line);
    return 1;
}
#else
int rb_ios_signing(char *desc, size_t n)
{
    (void)desc, (void)n;
    return 0;
}
#endif

/* ---- the output ------------------------------------------------------------------------- */
/* whether a zip (the .ipa, the .apk) has a file of this name: whether it is this builder's */
static int zip_has(const char *path, const char *name)
{
    size_t n, i, k = strlen(name);
    char *d = rb_read_file(path, &n);
    int has = 0;
    for (i = 0; d && !has && i + k <= n; i++)
        has = d[i] == name[0] && !memcmp(d + i, name, k);
    free(d);
    return has;
}

int rb_output_exists(const rb_job *job, int *ours)
{
    char out[2048], dir[2048], mk[2048];
    rb_output_path(job, out, sizeof out);
    if (!rb_exists(out))
        return 0;
    if (ours) {
        if (job->target == RB_IOS) {
            snprintf(mk, sizeof mk, "Payload/%s/" MARKER, rb_output_name(RB_MACOS));
            *ours = zip_has(out, mk);
        } else if (job->target == RB_ANDROID) {
            *ours = zip_has(out, RB_APK_MARKER);
        } else {
            snprintf(dir, sizeof dir, "%s", out);
            if (job->target == RB_MACOS)
                rb_join(dir, sizeof dir, out, "Contents/Resources");
            rb_join(mk, sizeof mk, dir, MARKER);
            *ours = rb_exists(mk);
        }
    }
    return 1;
}

typedef struct ctx {
    const rb_job *job;
    rb_progress cb;
    void *cctx;
    volatile int *cancel;
    char *err;
    size_t errlen;
    char root[2048];           /* the hidden folder the build is made in */
    char made[2048];           /* the build itself: the app, the .ipa, the .apk or the folder */
    char res[2048];            /* where the data goes in it (not Android's) */
    uint8_t *data;             /* the converted data */
    size_t data_n;
} ctx;

static void say(ctx *c, double f, const char *s)
{
    if (c->cb)
        c->cb(c->cctx, f, s);
}

static int cancelled(ctx *c)
{
    if (c->cancel && *c->cancel) {
        rb_err(c->err, c->errlen, "the build was cancelled");
        return 1;
    }
    return 0;
}

/* a piece of the payload copied to `to` */
static int payload(ctx *c, const char *name, const char *to)
{
    char src[2048];
    if (!rb_host_payload(name, src, sizeof src, c->err, c->errlen))
        return 0;
    if (!rb_copy_tree(src, to)) {
        rb_err(c->err, c->errlen, "cannot copy the game to %s (is the disk full?)", to);
        return 0;
    }
    return 1;
}

/* the hidden folder, and the game in it without its data */
static int stage(ctx *c)
{
    char name[256], dir[2048];
    int t = c->job->target;
    snprintf(name, sizeof name, ".%s.building", rb_output_name(t));
    rb_join(c->root, sizeof c->root, c->job->dest_dir, name);
    if (rb_exists(c->root) && !rb_rmtree(c->root)) {        /* a build that stopped partway */
        rb_err(c->err, c->errlen, "cannot clear %s", c->root);
        return 0;
    }
    if (!rb_mkdirs(c->root)) {
        rb_err(c->err, c->errlen, "cannot make folders in %s (is it writable?)", c->job->dest_dir);
        return 0;
    }
    rb_join(c->made, sizeof c->made, c->root, rb_output_name(t));
    if (t == RB_ANDROID)
        return 1;
    if (t == RB_IOS) {
        rb_join(dir, sizeof dir, c->root, "Payload");
        if (!rb_mkdirs(dir)) {
            rb_err(c->err, c->errlen, "cannot make %s", dir);
            return 0;
        }
        rb_join(c->res, sizeof c->res, dir, rb_output_name(RB_MACOS));
        return payload(c, "ios-app", c->res);
    }
    snprintf(c->res, sizeof c->res, "%s", c->made);
    if (t == RB_MACOS)
        rb_join(c->res, sizeof c->res, c->made, "Contents/Resources");
    return payload(c, "game", c->made);
}

static void converting(void *p, double done)
{
    ctx *c = p;
    say(c, 0.3 + 0.3 * done, "Converting the game's data from the ROMs");
}

/* the game's data, from both ROMs */
static int convert(ctx *c)
{
    char why[256] = "", md5[33];
    uint8_t *rom[RB_ROMS] = { NULL };
    int v, ok = 1, bonus = 0;
    say(c, 0.2, "Reading the ROMs");
    for (v = 0; ok && v < RB_ROMS; v++) {
        rb_check ck;
        if (!(rom[v] = load_rom(c->job->rom[v], v, &ck))) {
            rb_err(c->err, c->errlen, "%s: %s", c->job->rom[v], ck.note);
            ok = 0;
        }
    }
    if (ok && !cancelled(c)) {
        advance a = find_advance(c->job->rom[RB_US]);
        Cartridges cartridges = { .english = rom[RB_US], .japanese = rom[RB_JP] };
        bonus = a.rom[RB_US] && a.rom[RB_JP];
        if (bonus) {
            cartridges.english_advance = a.rom[RB_US];
            cartridges.japanese_advance = a.rom[RB_JP];
        }
        c->data = convert_cartridges(&cartridges, &c->data_n, converting, c, why, sizeof why);
        free_advance(&a);
        if (!c->data)
            rb_err(c->err, c->errlen, "converting the game's data failed: %s", why);
    }
    for (v = 0; v < RB_ROMS; v++)
        free(rom[v]);
    if (!c->data)
        return 0;
    md5_hex(c->data, c->data_n, md5);
    if (strcmp(md5, DATA_MD5[bonus])) {
        rb_err(c->err, c->errlen, "the converted data is not what it should be (%s, not %s)", md5, DATA_MD5[bonus]);
        return 0;
    }
    return !cancelled(c);
}

/* the data put into the build, and the build sealed */
static int seal(ctx *c)
{
    char path[2048];
    int t = c->job->target;
    if (t == RB_ANDROID) {
        char base[2048];
        say(c, 0.6, "Packing and signing the .apk");
        return rb_host_payload("android", base, sizeof base, c->err, c->errlen) &&
               rb_apk_make(base, c->data, c->data_n, c->made, c->err, c->errlen);
    }
    say(c, 0.6, "Putting the data into the game");
    rb_join(path, sizeof path, c->res, DATA_FILE);
    if (!rb_write_file(path, c->data, c->data_n)) {
        rb_err(c->err, c->errlen, "cannot write %s (is the disk full?)", path);
        return 0;
    }
    rb_join(path, sizeof path, c->res, MARKER);
    if (!rb_write_file(path, RB_VERSION "\n", strlen(RB_VERSION "\n"))) {
        rb_err(c->err, c->errlen, "cannot write %s", path);
        return 0;
    }
#ifdef __APPLE__
    if (t == RB_MACOS) {       /* the bundle signed as a whole (ad hoc), so its parts are sealed together */
        const char *argv[] = { "codesign", "--force", "--sign", "-", c->made, NULL };
        char out[1024];
        say(c, 0.8, "Signing the app");
        if (rb_run("/usr/bin/codesign", argv, NULL, NULL, out, sizeof out) != 0) {
            rb_err(c->err, c->errlen, "signing the app failed: %s", out);
            return 0;
        }
    } else if (t == RB_IOS) {
        char sh[2048], dir[2048], who[256], out[1024];
        const char *sign[] = { "sh", sh, "sign", c->res, NULL };
        const char *zip[] = { "ditto", "-c", "-k", "--norsrc", "--noextattr", "--keepParent", dir, c->made, NULL };
        if (rb_ios_signing(who, sizeof who)) {
            say(c, 0.75, "Signing the app with your Xcode signing");
            if (!rb_host_payload("ios-sign", sh, sizeof sh, c->err, c->errlen))
                return 0;
            if (rb_run("/bin/sh", sign, NULL, NULL, out, sizeof out) != 0) {
                rb_err(c->err, c->errlen, "signing the iPhone app failed; check your certificate in Xcode. %s", out);
                return 0;
            }
        }
        say(c, 0.85, "Packing the .ipa");
        rb_join(dir, sizeof dir, c->root, "Payload");
        if (rb_run("/usr/bin/ditto", zip, NULL, NULL, out, sizeof out) != 0) {
            rb_err(c->err, c->errlen, "cannot pack the .ipa: %s", out);
            return 0;
        }
    }
#endif
    return 1;
}

/* moved into place. An earlier build is set aside first, whole, and comes back when the new one
 * cannot take its place: one that is running cannot be moved on Windows */
static int place(ctx *c)
{
    char out[2048], old[2048];
    int ours = 0, was;
    say(c, 0.95, "Moving the build into place");
    if (cancelled(c))
        return 0;
    rb_output_path(c->job, out, sizeof out);
    was = rb_output_exists(c->job, &ours);
    if (was && !ours) {
        rb_err(c->err, c->errlen, "%s already exists and was not made by this builder; move it away or pick another folder", out);
        return 0;
    }
    rb_join(old, sizeof old, c->root, "earlier");
    if (was && !rb_rename(out, old)) {
        rb_err(c->err, c->errlen, "cannot replace the earlier build at %s: if the game is running, quit it and build again", out);
        return 0;
    }
    if (!rb_rename(c->made, out)) {
        if (was)
            rb_rename(old, out);
        rb_err(c->err, c->errlen, "cannot move the build into place at %s", out);
        return 0;
    }
    return 1;
}

int rb_build(const rb_job *job, rb_progress cb, void *cctx, volatile int *cancel, char *err, size_t errlen)
{
    ctx c;
    int ok;
    memset(&c, 0, sizeof c);
    c.job = job;
    c.cb = cb;
    c.cctx = cctx;
    c.cancel = cancel;
    c.err = err;
    c.errlen = errlen;
    if (err && errlen)
        err[0] = 0;
    say(&c, 0, "Preparing");
    if (!rb_is_dir(job->dest_dir) && !rb_mkdirs(job->dest_dir)) {
        rb_err(err, errlen, "cannot make the folder %s", job->dest_dir);
        return 0;
    }
    ok = stage(&c) && !cancelled(&c) && convert(&c) && seal(&c) && place(&c);
    free(c.data);
    if (c.root[0])
        rb_rmtree(c.root);                             /* nothing half-made is left behind */
    if (!ok && err && errlen && !err[0])
        rb_err(err, errlen, "the build failed");
    if (ok)
        say(&c, 1.0, "Done");
    return ok;
}
