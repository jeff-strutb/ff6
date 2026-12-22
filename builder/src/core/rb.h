/* rb.h: the release builder's core, shared by the macOS, Windows and Linux front ends.
 *
 * The builder turns the player's own copy of the game into a build of the native game (native/ff6).
 * The code ships inside the builder, built with none of the cartridge's data in it; the data comes
 * from the player's ROM, checked by MD5. There are two versions of the game, Final Fantasy III (USA,
 * Rev 1) and Final Fantasy VI (Japan), and the ROM says which one is built. The builder converts the
 * data once, as it builds (convert/), into game.dat, which the game loads as it is. The result needs
 * no ROM.
 *
 * What it builds for:
 *   macOS     the Mac, the iPhone and iPad (an .ipa), Android (an .apk)
 *   Windows   Windows, Android
 *   Linux     Linux, Android
 *
 * Paths are UTF-8 everywhere. Every long call reports progress through an
 * rb_progress and stops early (with an error) when *cancel becomes nonzero.
 */
#ifndef RB_H
#define RB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* what the build is for */
enum { RB_MACOS, RB_IOS, RB_WINDOWS, RB_LINUX, RB_ANDROID };

typedef void (*rb_progress)(void *ctx, double fraction, const char *status);

/* the versions of the game, by the ROM that makes each */
enum { RB_US, RB_JP, RB_VERSIONS };
typedef struct rb_version {
    const char *key;          /* "us", "jp": its folder in the payload */
    const char *product;      /* the game's name, and the build's */
    const char *label;        /* what a phone calls it, where there is little room */
    const char *saves;        /* the folder of its saves */
    const char *dump;         /* the No-Intro dump it is made from */
    const char *rom_md5;
    const char *data_md5;     /* what the converted data must be */
} rb_version;
extern const rb_version rb_versions[RB_VERSIONS];

#define RB_ROM_SIZE 0x300000u
#define RB_BUILDER "Final Fantasy VI Builder"
const char *rb_target_name(int target);       /* "the Mac", "iPhone and iPad", "Windows" ...: after "for" */
/* what the build is called in the destination folder: the game's name with .app (Mac), .ipa (iPhone),
 * .apk (Android), or the folder of that name (Windows, Linux); valid until the thread's next call */
const char *rb_output_name(int version, int target);

/* ---- checking what the player provides ---------------------------------------- */
typedef struct rb_check {
    int  ok;                  /* the file is a dump the builder reads */
    int  version;             /* RB_US or RB_JP, when it is */
    char md5[33];             /* the file's MD5, as it is */
    char note[256];           /* why it is not, or how it was taken (with a copier's header) */
} rb_check;

/* the ROM, as it is in the cartridge (.sfc) or with the 512 bytes that copiers put before it (.smc) */
int rb_check_rom(const char *path, rb_check *out);

/* ---- building ---------------------------------------------------------------------- */
typedef struct rb_job {
    int         target;       /* RB_MACOS ... RB_ANDROID */
    int         version;      /* the ROM's, as rb_check_rom found it */
    const char *rom;          /* the cartridge's ROM */
    const char *dest_dir;     /* the folder the build goes into */
} rb_job;

/* 1 when dest_dir already holds this target's output; *ours is 1 when this
 * builder made it (it then may be replaced) */
int rb_output_exists(const rb_job *job, int *ours);
/* the whole build; 1 on success, else 0 with the reason in err */
int rb_build(const rb_job *job, rb_progress cb, void *ctx, volatile int *cancel, char *err, size_t errlen);
/* where the build went (dest_dir/rb_output_name) */
void rb_output_path(const rb_job *job, char *out, size_t n);

/* the iPhone build's signing: the player's own Xcode signing when this Mac has it for this version (a
 * certificate with a provisioning profile for it): 1 and its description ("Apple Development: Name (ID)")
 * in desc; 0 when the build will be an unsigned .ipa. macOS only. */
int rb_ios_signing(int version, char *desc, size_t n);

/* ---- supplied by each front end -------------------------------------------------- */
/* where a piece shipped inside the builder is; 1 on success. Of the version, each without its data:
 *   "game"      the game for this system as it is packaged (a folder: the Mac's .app, else what goes
 *               into the game's folder)
 *   "android"   the Android app (an .apk)
 *   "ios-app"   the iPhone app's folder (macOS)
 * and "ios-sign", ios_sign.sh, of neither (macOS) */
int rb_host_payload(int version, const char *name, char *path, size_t n, char *err, size_t errlen);

/* ---- utilities the core shares (md5.c) ------------------------------------------- */
typedef struct rb_md5 { uint32_t a, b, c, d; uint64_t len; uint8_t buf[64]; } rb_md5;
void rb_md5_init(rb_md5 *m);
void rb_md5_update(rb_md5 *m, const void *p, size_t n);
void rb_md5_final(rb_md5 *m, uint8_t out[16]);
void rb_md5_hex(const uint8_t d[16], char out[33]);

#ifdef __cplusplus
}
#endif
#endif
