/* cli.c: a build without a window, the same on every system:
 *
 *   --cli --target NAME --rom-us FILE --rom-jp FILE --dest DIR
 *
 * --target is this system when it is not given (the names: rb_target_arg). An earlier build of this builder's is
 * replaced. The exit status is 0 when the build is made, 1 when it is not, 2 when something is wrong with what was given. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"

/* each thing it does, once */
static void said(void *ctx, double f, const char *s)
{
    const char **last = ctx;
    if (!s || (*last && !strcmp(*last, s)))
        return;
    *last = s;
    printf("%3d%%  %s\n", (int)(f * 100), s);
}

static int usage(void)
{
    int t[RB_TARGETS], n = rb_targets(t), i;
    fprintf(stderr, RB_BUILDER " " RB_VERSION "\n--cli --target ");
    for (i = 0; i < n; i++)
        fprintf(stderr, "%s%s", i ? "|" : "", rb_target_arg_of(t[i]));
    fprintf(stderr, " --rom-us FILE --rom-jp FILE --dest DIR\n");
    for (i = 0; i < RB_ROMS; i++)
        fprintf(stderr, "  --rom-%s  %s, MD5 %s\n", i == RB_US ? "us" : "jp", rb_roms[i].dump, rb_roms[i].md5);
    fprintf(stderr, "In the folder of the American ROM, if you have them:\n  both ROMs of " RB_ADVANCE ", (USA) and (Japan), for the "
                    "bonus content\n  the disc of " RB_PLAYSTATION " (a .bin), for its two movies\n");
    return 2;
}

int rb_cli(int argc, char **argv)
{
    int t[RB_TARGETS], i, ours = 0;
    volatile int cancel = 0;
    const char *last = NULL;
    char err[1024] = "", out[2048];
    rb_job job;
    rb_check c;
    setvbuf(stdout, NULL, _IONBF, 0);               /* (what is said and what went wrong, in their order) */
    memset(&job, 0, sizeof job);
    rb_targets(t);
    job.target = t[0];
    for (i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(k, "--cli") || !strcmp(k, "--build"))
            continue;
        if (!strcmp(k, "--target")) {
            if ((job.target = rb_target_arg(v)) < 0) {
                fprintf(stderr, "this builder does not build for \"%s\"\n", v);
                return usage();
            }
        }
        else if (!strcmp(k, "--rom-us")) job.rom[RB_US] = v;
        else if (!strcmp(k, "--rom-jp")) job.rom[RB_JP] = v;
        else if (!strcmp(k, "--dest")) job.dest_dir = v;
        else {
            fprintf(stderr, "unknown argument %s\n", k);
            return usage();
        }
        i++;
    }
    if (!job.dest_dir || !job.dest_dir[0])
        return usage();
    for (i = 0; i < RB_ROMS; i++)
        if (!job.rom[i] || !job.rom[i][0])
            return usage();
    for (i = 0; i < RB_ROMS; i++) {
        rb_check_rom(job.rom[i], i, &c);
        printf("%s: %s\n  MD5 %s, %s\n  %s\n", rb_roms[i].language, job.rom[i], c.md5[0] ? c.md5 : "unknown", c.ok ? "matches" : "does not match",
               c.note);
        if (!c.ok) {
            fprintf(stderr, "needed: %s, MD5 %s\n", rb_roms[i].dump, rb_roms[i].md5);
            return 2;
        }
        if (c.extras[0])
            printf("%s\n", c.extras);
    }
    rb_output_path(&job, out, sizeof out);
    if (rb_output_exists(&job, &ours) && !ours) {
        fprintf(stderr, "%s already exists and was not made by this builder; move it away or choose another folder\n", out);
        return 1;
    }
    printf("Building " RB_PRODUCT " for %s\n", rb_target_name(job.target));
    if (!rb_build(&job, said, &last, &cancel, err, sizeof err)) {
        fprintf(stderr, RB_PRODUCT " could not be built: %s\n", err);
        return 1;
    }
    printf("Built %s\n", out);
    if (job.target == RB_IOS) {
        if (rb_ios_signing(err, sizeof err))
            printf("Signed with %s\n", err);
        else
            printf("Not signed: sign it when you install it\n");
    }
    if (rb_is_android(job.target) && rb_key_path(out, sizeof out))
        printf("Signed with your own key, %s: keep it, Android takes an update only with the same one\n", out);
    return 0;
}
