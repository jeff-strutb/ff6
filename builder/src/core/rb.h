/* rb.h: the release builder's core, shared by the macOS, Windows and Linux front ends.
 *
 * The builder turns the player's own copy of the game into a build of the native game (native/ff6).
 * The code ships inside the builder, built with none of the cartridge's data in it; the data comes
 * from the player's two ROMs, checked by MD5: Final Fantasy III (USA, Rev 1) for the game in English
 * and Final Fantasy VI (Japan) for the game in Japanese. The one game that is built has both, and
 * changes from one to the other as it is played. The builder converts the data once, as it builds
 * (convert/), into game.dat, which the game loads as it is. The result needs no ROM.
 *
 * Two things more go in when what they are from lies in the folder of the American ROM: the bonus content of the
 * game's Game Boy Advance version, from that version's two ROMs, RB_ADVANCE (USA) and (Japan); and the PlayStation
 * version's two movies, from its disc (movies.c), which may lie in a folder there too.
 *
 * What it builds for:
 *   macOS     the Mac, the iPhone and iPad (an .ipa), Android (an .apk)
 *   Windows   Windows, Android
 *   Linux     Linux, on x86-64 and on ARM, Android
 * and for Android on ARM or x86-64, whichever the builder itself runs on.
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

/* what the build is for (RB_LINUX: on x86-64; RB_ANDROID: on ARM) */
enum { RB_MACOS, RB_IOS, RB_WINDOWS, RB_LINUX, RB_LINUX_ARM, RB_ANDROID, RB_ANDROID_X86, RB_TARGETS };

typedef void (*rb_progress)(void *ctx, double fraction, const char *status);

/* the ROMs the game is made from: both are needed */
enum { RB_US, RB_JP, RB_ROMS };
typedef struct rb_rom {
    const char *language;     /* "English": what the game takes from it */
    const char *dump;         /* its No-Intro name */
    const char *md5;
} rb_rom;
extern const rb_rom rb_roms[RB_ROMS];

#define RB_PRODUCT "Final Fantasy VI"         /* the game's name, and the build's */
#define RB_LABEL "FF VI"                      /* what a phone calls it, where there is little room */
#define RB_SAVES "ff6-us"                     /* the folder of its saves: as it was before the game had both languages */
#define RB_ROM_SIZE 0x300000u
#define RB_ADVANCE "Final Fantasy VI Advance" /* the version with the bonus content */
#define RB_PLAYSTATION "Final Fantasy Anthology - Final Fantasy VI (USA) (Rev 1)"   /* the disc with the movies */
#define RB_BUILDER "Final Fantasy VI Builder"

/* what this system's builder builds for, its own system first; how many */
int rb_targets(int out[RB_TARGETS]);
/* the target an argument names, of those: "mac", "ios", "windows", "linux-x86_64", "linux-arm64", "android-arm64",
 * "android-x86_64"; "linux" is Linux on this computer's processor, "android" Android on ARM; -1 when it is none */
int rb_target_arg(const char *s);
const char *rb_target_arg_of(int target);     /* and the other way round */
const char *rb_target_name(int target);       /* "the Mac", "iPhone and iPad", "Android on ARM" ...: after "for" */
const char *rb_target_title(int target);      /* the same as a choice: "Mac", "Android on ARM (an .apk)" ... */
const char *rb_target_what(int target);       /* a sentence on what is made, and what it needs */
int rb_is_android(int target);                /* on either processor */
int rb_runs_here(int target);                 /* the build is for this computer */
/* what the build is called in the destination folder: the game's name with .app (Mac), .ipa (iPhone),
 * .apk (Android), or the folder of that name (Windows, Linux). A build for Linux on the other processor than this
 * computer's, and one for Android on x86-64, has the processor in its name. Valid until the thread's next call */
const char *rb_output_name(int target);

/* ---- checking what the player provides ---------------------------------------- */
typedef struct rb_check {
    int  ok;                  /* the file is the ROM that was wanted */
    char md5[33];             /* the file's MD5, as it is */
    char note[320];           /* why it is not, or how it was taken (with a copier's header) */
    char extras[400];         /* with the American ROM: whether the bonus content and the movies go in, a line for each */
} rb_check;

/* whether a file is the ROM `which` (RB_US, RB_JP), as it is in the cartridge (.sfc) or with the 512 bytes that
 * copiers put before it (.smc) */
int rb_check_rom(const char *path, int which, rb_check *out);

/* ---- building ---------------------------------------------------------------------- */
typedef struct rb_job {
    int         target;       /* RB_MACOS ... RB_ANDROID */
    const char *rom[RB_ROMS]; /* the cartridges' ROMs */
    const char *dest_dir;     /* the folder the build goes into */
} rb_job;

/* 1 when dest_dir already holds this target's output; *ours is 1 when this
 * builder made it (it then may be replaced) */
int rb_output_exists(const rb_job *job, int *ours);
/* the whole build; 1 on success, else 0 with the reason in err */
int rb_build(const rb_job *job, rb_progress cb, void *ctx, volatile int *cancel, char *err, size_t errlen);
/* where the build went (dest_dir/rb_output_name) */
void rb_output_path(const rb_job *job, char *out, size_t n);

/* a build without a window, the same on every system (cli.c); the exit status */
int rb_cli(int argc, char **argv);
/* where the player's key for Android apps is kept */
int rb_key_path(char *out, size_t n);

/* the iPhone build's signing: the player's own Xcode signing when this Mac has it for the game (a
 * certificate with a provisioning profile for it): 1 and its description ("Apple Development: Name (ID)")
 * in desc; 0 when the build will be an unsigned .ipa. macOS only. */
int rb_ios_signing(char *desc, size_t n);

/* ---- supplied by each front end -------------------------------------------------- */
/* the folder with what the builder ships: the game for each system it builds for, without the game's data, and on
 * macOS ios_sign.sh (the names: k_target in build.c) */
void rb_host_payload(char *path, size_t n);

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
