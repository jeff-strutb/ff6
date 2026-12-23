/* build.c: checking the player's ROM and assembling the build.
 *
 * Mac: an app bundle, Final Fantasy III.app or Final Fantasy VI.app: the builder's copy of the app
 *   with the game's data in it (Contents/Resources/game.dat), sealed
 * iPhone: an .ipa, the app (Payload/...app) with game.dat inside, signed with the player's Xcode
 *   signing when this Mac has it (rb_ios_signing), else unsigned for the player to sign
 * Android: an .apk with the data inside, signed with a key of the player's own (apk.c)
 * Windows, Linux: a folder with the game, game.dat and what build.sh puts beside them
 *
 * Only the data is made here, by the converter in convert/. It is the same on every system, so its
 * MD5 is known: a result that is another is refused.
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

const rb_version rb_versions[RB_VERSIONS] = {
    { "us", "Final Fantasy III", "FF III", "ff6-us", "Final Fantasy III (USA) (Rev 1)",
      "544311e104805e926083acf29ec664da", "df9edb46b1fa55c07365421a0cb25115" },
    { "jp", "Final Fantasy VI", "FF VI", "ff6-jp", "Final Fantasy VI (Japan)",
      "97bf78e916b80f47cf35edf502be34dc", "0038122da46f7bf8fc1ddccb35e3f53c" },
};

const char *rb_target_name(int t)
{
    return t == RB_MACOS ? "the Mac" : t == RB_IOS ? "iPhone and iPad" : t == RB_LINUX ? "Linux" : t == RB_ANDROID ? "Android" : "Windows";
}

const char *rb_output_name(int v, int t)
{
    static const char *const ext[] = { [RB_MACOS] = ".app", [RB_IOS] = ".ipa", [RB_WINDOWS] = "", [RB_LINUX] = "", [RB_ANDROID] = ".apk" };
    static _Thread_local char name[64];
    snprintf(name, sizeof name, "%s%s", rb_versions[v].product, ext[t]);
    return name;
}

void rb_output_path(const rb_job *job, char *out, size_t n)
{
    rb_join(out, n, job->dest_dir, rb_output_name(job->version, job->target));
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

/* the ROM, read, without a copier's header, when it is a dump the builder is for; else NULL, with
 * what it is in out */
static uint8_t *load_rom(const char *path, rb_check *out)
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
    for (v = 0; n == RB_ROM_SIZE && v < RB_VERSIONS; v++) {
        if (strcmp(md5, rb_versions[v].rom_md5))
            continue;
        out->ok = 1;
        out->version = v;
        if (header)
            snprintf(out->note, sizeof out->note, "%s, with a copier's header: without it its MD5 is %s.", rb_versions[v].dump, md5);
        else
            snprintf(out->note, sizeof out->note, "%s.", rb_versions[v].dump);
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

int rb_check_rom(const char *path, rb_check *out)
{
    free(load_rom(path, out));
    return out->ok;
}

#ifdef __APPLE__
int rb_ios_signing(int version, char *desc, size_t n)
{
    char sh[2048], err[256], line[2048] = "";
    const char *argv[] = { "sh", sh, "check", rb_versions[version].key, NULL };
    if (!rb_host_payload(version, "ios-sign", sh, sizeof sh, err, sizeof err) ||
        rb_run("/bin/sh", argv, NULL, NULL, line, sizeof line) != 0 || !line[0])
        return 0;
    line[strcspn(line, "\t")] = 0;                    /* the certificate's name */
    snprintf(desc, n, "%s", line);
    return 1;
}
#else
int rb_ios_signing(int version, char *desc, size_t n)
{
    (void)version, (void)desc, (void)n;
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
            snprintf(mk, sizeof mk, "Payload/%s/" MARKER, rb_output_name(job->version, RB_MACOS));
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
    if (!rb_host_payload(c->job->version, name, src, sizeof src, c->err, c->errlen))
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
    snprintf(name, sizeof name, ".%s.building", rb_output_name(c->job->version, t));
    rb_join(c->root, sizeof c->root, c->job->dest_dir, name);
    if (rb_exists(c->root) && !rb_rmtree(c->root)) {        /* a build that stopped partway */
        rb_err(c->err, c->errlen, "cannot clear %s", c->root);
        return 0;
    }
    if (!rb_mkdirs(c->root)) {
        rb_err(c->err, c->errlen, "cannot make folders in %s (is it writable?)", c->job->dest_dir);
        return 0;
    }
    rb_join(c->made, sizeof c->made, c->root, rb_output_name(c->job->version, t));
    if (t == RB_ANDROID)
        return 1;
    if (t == RB_IOS) {
        rb_join(dir, sizeof dir, c->root, "Payload");
        if (!rb_mkdirs(dir)) {
            rb_err(c->err, c->errlen, "cannot make %s", dir);
            return 0;
        }
        rb_join(c->res, sizeof c->res, dir, rb_output_name(c->job->version, RB_MACOS));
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
    say(c, 0.3 + 0.3 * done, "Converting the game's data from the ROM");
}

/* the game's data, from the ROM */
static int convert(ctx *c)
{
    char why[256] = "", md5[33];
    rb_check ck;
    uint8_t *rom;
    say(c, 0.2, "Reading the ROM");
    if (!(rom = load_rom(c->job->rom, &ck))) {
        rb_err(c->err, c->errlen, "%s: %s", c->job->rom, ck.note);
        return 0;
    }
    if (ck.version != c->job->version) {
        free(rom);
        rb_err(c->err, c->errlen, "%s is no longer the ROM it was when it was checked; choose it again", c->job->rom);
        return 0;
    }
    if (cancelled(c)) {
        free(rom);
        return 0;
    }
    c->data = convert_cartridge(rom, ck.version == RB_JP, &c->data_n, converting, c, why, sizeof why);
    free(rom);
    if (!c->data) {
        rb_err(c->err, c->errlen, "converting the game's data failed: %s", why);
        return 0;
    }
    md5_hex(c->data, c->data_n, md5);
    if (strcmp(md5, rb_versions[ck.version].data_md5)) {
        rb_err(c->err, c->errlen, "the converted data is not what it should be (%s, not %s)", md5, rb_versions[ck.version].data_md5);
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
        return rb_host_payload(c->job->version, "android", base, sizeof base, c->err, c->errlen) &&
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
        const char *sign[] = { "sh", sh, "sign", c->res, rb_versions[c->job->version].key, NULL };
        const char *zip[] = { "ditto", "-c", "-k", "--norsrc", "--noextattr", "--keepParent", dir, c->made, NULL };
        if (rb_ios_signing(c->job->version, who, sizeof who)) {
            say(c, 0.75, "Signing the app with your Xcode signing");
            if (!rb_host_payload(c->job->version, "ios-sign", sh, sizeof sh, c->err, c->errlen))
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
