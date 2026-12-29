/* main.c: the release builder's Linux front end (GTK 3), on a desktop or a Steam Deck in its
 * desktop mode.
 *
 *   1 what to build for: Linux or Android, each on ARM or x86-64
 *   2 the player's own two ROMs, one for each language, checked by MD5, and the folder to build into
 *   3 the build (core/build.c), with progress
 *   4 the result: the game's folder (which the player can add to the desktop's applications, where
 *     Steam's Add a Non-Steam Game finds it) or the .apk, or what went wrong
 *
 * The game and the Android app are plain files in the payload folder: in the AppImage,
 * usr/share/final-fantasy-vi-builder beside usr/bin; else payload/ beside the builder.
 *
 * Arguments fill in the choices for a scripted run, and --build starts it:
 *   --target linux|linux-x86_64|linux-arm64|android|android-x86_64  --dest DIR  --rom-us FILE  --rom-jp FILE  --build
 * With --cli it builds without a window (core/cli.c), its progress on the terminal: over SSH, say.
 * RB_SNAPSHOT=DIR writes each page to DIR as a PNG, off the screen; without --build it goes through the first two by
 * itself. Either way it quits at the end. */
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "rb.h"

#define PRG "final-fantasy-vi-builder"

static GtkWidget *s_win, *s_page_box, *s_scroll, *s_content, *s_bar, *s_status, *s_build, *s_cancel_btn, *s_romtext[RB_ROMS], *s_extras;
static int s_page, s_target = -1;
static char s_dest[2048], s_rom[RB_ROMS][2048];
static int s_checking[RB_ROMS], s_checked[RB_ROMS];     /* checks running; s_check is s_rom's */
static rb_check s_check[RB_ROMS];
static volatile int s_cancel;
static char s_err[1024], s_out[2048];
static int s_result;
static const char *s_snapshots;             /* RB_SNAPSHOT */
static int s_scripted;

/* ---- the payload ---------------------------------------------------------------------- */
void rb_host_payload(char *out, size_t n)
{
    char here[2048], d[2300], *s;
    ssize_t k = readlink("/proc/self/exe", here, sizeof here - 1);
    if (k <= 0)
        k = snprintf(here, sizeof here, "./x");
    here[k] = 0;
    if ((s = strrchr(here, '/')) != NULL)
        *s = 0;
    snprintf(d, sizeof d, "%s/../share/" PRG, here);
    if (g_file_test(d, G_FILE_TEST_IS_DIR))
        snprintf(out, n, "%s", d);
    else
        snprintf(out, n, "%s/payload", here);
}

/* ---- layout ------------------------------------------------------------------------------- */
static void clear_page(void)
{
    if (s_page_box)
        gtk_widget_destroy(s_page_box);
    s_page_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(s_page_box), 24);
    gtk_container_add(GTK_CONTAINER(s_win), s_page_box);
    s_content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    s_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(s_scroll), s_content);
    gtk_box_pack_start(GTK_BOX(s_page_box), s_scroll, TRUE, TRUE, 0);
    s_bar = s_status = s_build = s_cancel_btn = s_romtext[RB_US] = s_romtext[RB_JP] = s_extras = NULL;
}

/* The window grows with the page, up to what the screen has room for: a Steam Deck's is 800 high. Past that the page
 * scrolls, and the buttons stay in sight. */
static void fit_page(void)
{
    enum { WIDTH = 660 - 2 * 24, AROUND = 140 };    /* AROUND: our borders and buttons, and the window's title */
    GdkDisplay *d = gdk_display_get_default();
    GdkMonitor *m = gdk_display_get_primary_monitor(d);
    GdkRectangle room = { 0, 0, 0, 720 };
    int height;
    if (m || (m = gdk_display_get_monitor(d, 0)) != NULL)
        gdk_monitor_get_workarea(m, &room);
    gtk_widget_get_preferred_height_for_width(s_content, WIDTH, NULL, &height);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(s_scroll), MAX(200, MIN(height, room.height - AROUND)));
}

static gboolean snapshot(gpointer);

static void show_page(void)
{
    gtk_widget_show_all(s_page_box);
    fit_page();
    gtk_widget_show_all(s_win);
    if (s_snapshots)
        g_timeout_add(400, snapshot, GINT_TO_POINTER(s_page));
}

static GtkWidget *label(const char *markup, int wrap)
{
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), wrap);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 70);
    return l;
}

static void put(GtkWidget *w) { gtk_box_pack_start(GTK_BOX(s_content), w, FALSE, FALSE, 0); }

static GtkWidget *text(const char *s)
{
    char *m = g_markup_escape_text(s, -1);
    GtkWidget *l = label(m, 1);
    g_free(m);
    put(l);
    return l;
}

static void title(const char *s)
{
    char *m = g_markup_printf_escaped("<span size='x-large' weight='bold'>%s</span>", s);
    put(label(m, 0));
    g_free(m);
}

/* a path on one line, its middle left out when it is too long */
static GtkWidget *path_label(const char *p)
{
    char *m = g_markup_printf_escaped("<tt>%s</tt>", p);
    GtkWidget *l = label(m, 0);
    g_free(m);
    gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_MIDDLE);
    return l;
}

/* the buttons' row, at the bottom right; its buttons are added from the right */
static GtkWidget *buttons(void)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_end(GTK_BOX(s_page_box), row, FALSE, FALSE, 0);
    return row;
}

static GtkWidget *button(GtkWidget *row, const char *s, GCallback cb, int def)
{
    GtkWidget *b = gtk_button_new_with_mnemonic(s);
    g_signal_connect(b, "clicked", cb, NULL);
    gtk_box_pack_end(GTK_BOX(row), b, FALSE, FALSE, 0);
    if (def) {
        gtk_widget_set_can_default(b, TRUE);
        gtk_style_context_add_class(gtk_widget_get_style_context(b), "suggested-action");
        gtk_widget_grab_default(b);
    }
    return b;
}

/* ---- 1: what to build for ------------------------------------------------------------------- */
static void page_rom(void);
static void build(void);

static void on_target(GtkToggleButton *b, gpointer t)
{
    if (gtk_toggle_button_get_active(b))
        s_target = GPOINTER_TO_INT(t);
}

static void on_next(void) { page_rom(); }

static void page_target(void)
{
    GtkWidget *group = NULL;
    int k[RB_TARGETS], n = rb_targets(k), i;
    s_page = 1;
    clear_page();
    title(RB_BUILDER);
    text(RB_BUILDER " makes a native build of Final Fantasy VI (Super Nintendo, 1994) from your own copies of it: the "
         "game as C, in English and in Japanese, compiled for your device, with nothing emulated. Choose what to build it for.");
    for (i = 0; i < n; i++) {
        char *m = g_markup_printf_escaped("<b>%s</b>", rb_target_title(k[i]));
        GtkWidget *r = gtk_radio_button_new_from_widget(group ? GTK_RADIO_BUTTON(group) : NULL);
        gtk_container_add(GTK_CONTAINER(r), label(m, 0));
        g_free(m);
        group = r;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(r), k[i] == s_target);
        g_signal_connect(r, "toggled", G_CALLBACK(on_target), GINT_TO_POINTER(k[i]));
        gtk_widget_set_margin_top(r, 8);
        put(r);
        gtk_widget_set_margin_start(text(rb_target_what(k[i])), 26);
    }
    button(buttons(), "_Continue", G_CALLBACK(on_next), 1);
    show_page();
}

/* ---- 2: the player's ROMs ------------------------------------------------------------------- */
/* a chooser: a folder, or a ROM */
static int pick(int folder, char *out, size_t n)
{
    GtkFileChooserNative *d = gtk_file_chooser_native_new(folder ? "Choose a folder" : "Choose your ROM", GTK_WINDOW(s_win),
                                                          folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER
                                                                 : GTK_FILE_CHOOSER_ACTION_OPEN, "_Choose", "_Cancel");
    int ok = 0;
    if (!folder) {
        static const char *const pats[] = { "*.sfc", "*.smc", "*.SFC", "*.SMC" };
        GtkFileFilter *f = gtk_file_filter_new(), *all = gtk_file_filter_new();
        size_t i;
        gtk_file_filter_set_name(f, "SNES ROM (.sfc, .smc)");
        for (i = 0; i < G_N_ELEMENTS(pats); i++)
            gtk_file_filter_add_pattern(f, pats[i]);
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
        gtk_file_filter_set_name(all, "All files");
        gtk_file_filter_add_pattern(all, "*");
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), all);
    } else {
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d), out);
    }
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *p = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (p) {
            snprintf(out, n, "%s", p);
            g_free(p);
            ok = 1;
        }
    }
    g_object_unref(d);
    return ok;
}

/* a ROM's lines and the Build button, as things stand */
static void show_rom(int which)
{
    const char *rom = s_rom[which], *name = strrchr(rom, '/') ? strrchr(rom, '/') + 1 : rom;
    const rb_check *c = &s_check[which];
    char *m;
    if (s_build)
        gtk_widget_set_sensitive(s_build, s_checked[RB_US] && s_check[RB_US].ok && !s_checking[RB_US] &&
                                              s_checked[RB_JP] && s_check[RB_JP].ok && !s_checking[RB_JP]);
    if (s_extras && which == RB_US)
        gtk_label_set_text(GTK_LABEL(s_extras), s_checked[which] && c->ok ? c->extras : "Looked for once the American ROM is chosen");
    if (!s_romtext[which] || !rom[0])
        return;
    if (!s_checked[which])
        m = g_markup_printf_escaped("<tt>%s: checking...</tt>", name);
    else
        m = g_markup_printf_escaped("<tt>%s\nYour file's MD5  %s  </tt><span foreground='%s'>%s</span>\n%s", name, c->md5,
                                    c->ok ? "#2e9e4f" : "#e0443e", c->ok ? "✓ matches" : "✗ does not match", c->note);
    gtk_label_set_markup(GTK_LABEL(s_romtext[which]), m);
    g_free(m);
    fit_page();
}

typedef struct check_job { int which; char path[2048]; rb_check c; } check_job;

static gboolean checked(gpointer p)
{
    check_job *j = p;
    int which = j->which;
    s_checking[which]--;
    if (!strcmp(j->path, s_rom[which])) {      /* (a file chosen since has a check of its own) */
        s_check[which] = j->c;
        s_checked[which] = 1;
    }
    free(j);
    show_rom(which);
    return G_SOURCE_REMOVE;
}

static gpointer check_thread(gpointer p)
{
    check_job *j = p;
    rb_check_rom(j->path, j->which, &j->c);
    g_idle_add(checked, j);
    return NULL;
}

static void start_check(int which)
{
    check_job *j = calloc(1, sizeof *j);
    if (!j)
        return;
    j->which = which;
    snprintf(j->path, sizeof j->path, "%s", s_rom[which]);
    s_checked[which] = 0;
    s_checking[which]++;
    show_rom(which);
    g_thread_unref(g_thread_new("check", check_thread, j));
}

static void on_pick(int which)
{
    if (pick(0, s_rom[which], sizeof s_rom[which]))
        start_check(which);
}

static void on_pick_us(void) { on_pick(RB_US); }
static void on_pick_jp(void) { on_pick(RB_JP); }

static void on_dest(void)
{
    if (pick(1, s_dest, sizeof s_dest))
        page_rom();
}

static void on_back(void)
{
    if (s_page == 4)
        page_rom();
    else
        page_target();
}

/* a line with a Choose... button at its end */
static void choose_row(GtkWidget *a, GtkWidget *b, GCallback cb)
{
    GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8), *c = gtk_button_new_with_label("Choose...");
    gtk_box_pack_start(GTK_BOX(h), a, !b, !b, 0);
    if (b)
        gtk_box_pack_start(GTK_BOX(h), b, TRUE, TRUE, 0);
    g_signal_connect(c, "clicked", cb, NULL);
    gtk_box_pack_end(GTK_BOX(h), c, FALSE, FALSE, 0);
    gtk_widget_set_margin_top(h, 12);
    put(h);
}

static void page_rom(void)
{
    GtkWidget *r;
    int v;
    s_page = 2;
    clear_page();
    title("Your copies of the game");
    text("The game's data is copyrighted, so the builder cannot include it. Provide a ROM of both cartridges (.sfc, or .smc with "
         "a copier's header), the American one for English and the Japanese one for Japanese: the game has both languages, and its "
         "pause screen changes between them. The build takes the game's data from the ROMs; their code is not used.");
    for (v = 0; v < RB_ROMS; v++) {
        char *m = g_markup_printf_escaped("<b>%s: %s</b>", rb_roms[v].language, rb_roms[v].dump);
        choose_row(label(m, 0), NULL, v == RB_US ? G_CALLBACK(on_pick_us) : G_CALLBACK(on_pick_jp));
        g_free(m);
        m = g_markup_printf_escaped("<tt>MD5  %s</tt>", rb_roms[v].md5);
        put(label(m, 0));
        g_free(m);
        s_romtext[v] = label("<tt>No file chosen</tt>", 1);
        put(s_romtext[v]);
    }
    r = label("<b>From the folder of the American ROM, if you have them:</b>", 0);
    gtk_widget_set_margin_top(r, 12);
    put(r);
    s_extras = text("");
    choose_row(label("<b>Build into:</b>", 0), path_label(s_dest), G_CALLBACK(on_dest));
    r = buttons();
    s_build = button(r, "_Build", G_CALLBACK(build), 1);
    button(r, "Bac_k", G_CALLBACK(on_back), 0);
    show_page();
    for (v = 0; v < RB_ROMS; v++) {
        if (s_rom[v][0] && !s_checked[v] && !s_checking[v])
            start_check(v);
        show_rom(v);
    }
}

/* ---- 3: the build --------------------------------------------------------------------------- */
static GMutex s_pm;                     /* over the three below */
static double s_fraction;
static char s_status_text[256];
static int s_queued;

static gboolean progressed(gpointer p)
{
    (void)p;
    g_mutex_lock(&s_pm);
    s_queued = 0;
    if (s_bar)
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(s_bar), s_fraction);
    if (s_status && !s_cancel)
        gtk_label_set_text(GTK_LABEL(s_status), s_status_text);
    g_mutex_unlock(&s_pm);
    return G_SOURCE_REMOVE;
}

static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    g_mutex_lock(&s_pm);
    s_fraction = f;
    if (s)
        snprintf(s_status_text, sizeof s_status_text, "%s", s);
    if (!s_queued) {
        s_queued = 1;
        g_idle_add(progressed, NULL);
    }
    g_mutex_unlock(&s_pm);
}

static void page_result(void);

static gboolean built(gpointer p)
{
    (void)p;
    page_result();
    return G_SOURCE_REMOVE;
}

static gpointer build_thread(gpointer p)
{
    rb_job job = { 0 };
    (void)p;
    job.target = s_target;
    job.dest_dir = s_dest;
    job.rom[RB_US] = s_rom[RB_US];
    job.rom[RB_JP] = s_rom[RB_JP];
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    rb_output_path(&job, s_out, sizeof s_out);
    g_idle_add(built, NULL);
    return NULL;
}

static void on_cancel(void)
{
    s_cancel = 1;
    if (s_cancel_btn)
        gtk_widget_set_sensitive(s_cancel_btn, FALSE);
    if (s_status)
        gtk_label_set_text(GTK_LABEL(s_status), "Stopping...");
}

/* a message; with `ask`, whether the answer was yes */
static int message(GtkMessageType type, int ask, const char *head, const char *body)
{
    GtkWidget *m = gtk_message_dialog_new(GTK_WINDOW(s_win), GTK_DIALOG_MODAL, type, ask ? GTK_BUTTONS_YES_NO : GTK_BUTTONS_OK, "%s", head);
    int r;
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(m), "%s", body);
    r = gtk_dialog_run(GTK_DIALOG(m));
    gtk_widget_destroy(m);
    return r == GTK_RESPONSE_YES;
}

static void build(void)
{
    rb_job job = { 0 };
    char out[2048], t[4096];
    int ours = 0;
    job.target = s_target;
    job.dest_dir = s_dest;
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        if (!ours) {
            snprintf(t, sizeof t, "%s was not made by " RB_BUILDER ", so it will not be replaced. Move it away or choose another folder.", out);
            message(GTK_MESSAGE_WARNING, 0, "There is something of that name already", t);
            return;
        }
        snprintf(t, sizeof t, "It is at %s. Your saves and settings are kept: they are %s, not in the build.", out,
                 rb_is_android(s_target) ? "with the app on your device" : "in your home folder (~/.local/share)");
        if (!message(GTK_MESSAGE_QUESTION, 1, "Replace the earlier build?", t))
            return;
    }
    s_cancel = 0;
    s_page = 3;
    clear_page();
    snprintf(t, sizeof t, "Building " RB_PRODUCT " for %s", rb_target_name(s_target));
    title(t);
    s_bar = gtk_progress_bar_new();
    gtk_widget_set_margin_top(s_bar, 20);
    put(s_bar);
    s_status = text("Starting");
    s_cancel_btn = button(buttons(), "_Cancel", G_CALLBACK(on_cancel), 0);
    show_page();
    g_thread_unref(g_thread_new("build", build_thread, NULL));
}

/* ---- 4: the result --------------------------------------------------------------------------- */
static void on_show(void)
{
    char *dir = rb_is_android(s_target) ? g_path_get_dirname(s_out) : g_strdup(s_out), *uri = g_filename_to_uri(dir, NULL, NULL);
    if (uri)
        gtk_show_uri_on_window(GTK_WINDOW(s_win), uri, GDK_CURRENT_TIME, NULL);
    g_free(uri);
    g_free(dir);
}

static void on_play(void)
{
    char exe[2100], *argv[2] = { exe, NULL };
    snprintf(exe, sizeof exe, "%s/ff6", s_out);
    g_spawn_async(s_out, argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL);
}

/* the game's own install.sh (package/linux/): its launcher among the player's applications,
 * where the desktop's menus and Steam's Add a Non-Steam Game find it */
static void on_add_apps(GtkButton *b)
{
    char *argv[] = { "/bin/sh", "install.sh", NULL };
    int st = -1;
    if (g_spawn_sync(s_out, argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL, &st, NULL) && st == 0) {
        message(GTK_MESSAGE_INFO, 0, "The game is in your applications",
                "Find it in your desktop's menu. In Steam: Games, Add a Non-Steam Game to My Library, then tick it.");
        gtk_widget_set_sensitive(GTK_WIDGET(b), FALSE);
    } else {
        message(GTK_MESSAGE_ERROR, 0, "It could not be added to your applications", "Is your home folder writable?");
    }
}

static void on_done(void) { gtk_widget_destroy(s_win); }

static void page_result(void)
{
    GtkWidget *r;
    s_page = 4;
    clear_page();
    if (s_result) {
        title(RB_PRODUCT " is ready");
        text("The build is complete. It carries everything it needs, so your ROMs are no longer required to play.");
        r = path_label(s_out);
        gtk_label_set_selectable(GTK_LABEL(r), TRUE);
        put(r);
        if (rb_is_android(s_target)) {
            text("Copy the .apk to your phone or tablet and open it there; Android asks once whether to allow installing from where "
                 "you opened it. There it is called " RB_LABEL ".");
            text("It is signed with a key of your own, made the first time and kept in ~/.local/share/" RB_BUILDER ": builds from this "
                 "machine install over each other and keep your saves. To go on from another computer, copy that folder there. Removing "
                 "the app deletes its saves.");
        } else if (!rb_runs_here(s_target)) {
            text("It is for another processor than this computer's. Copy the whole folder to the computer it is for and start ff6 in "
                 "it; install.sh puts the game in the desktop's menu there.");
        } else {
            text("It opens in full screen; Alt+Enter or F11 switches to a window and back. Game controllers work as they are "
                 "connected, one for each of two players. On the keyboard, the arrows move, X confirms, Z cancels, S opens the menu "
                 "and Escape pauses; the pause screen shows every key and button and changes them, and the language too.");
            text("Your saves and settings are in ~/.local/share/" RB_SAVES "; building again keeps them.");
            text("Add to Applications puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it (on a Steam Deck, it "
                 "then plays in Game Mode).");
        }
        r = buttons();
        if (rb_runs_here(s_target)) {
            button(r, "_Play", G_CALLBACK(on_play), 1);
            button(r, "_Add to Applications", G_CALLBACK(on_add_apps), 0);
        }
        button(r, "_Open Folder", G_CALLBACK(on_show), !rb_runs_here(s_target));
        button(r, "_Done", G_CALLBACK(on_done), 0);
    } else {
        title(s_cancel ? "The build was cancelled" : "The build did not finish");
        if (!s_cancel) {
            char *m = g_markup_printf_escaped("<span foreground='#e0443e'>%s</span>", s_err[0] ? s_err : "The build failed.");
            put(label(m, 1));
            g_free(m);
        }
        text("Nothing was left behind in the folder.");
        r = buttons();
        button(r, "Bac_k", G_CALLBACK(on_back), 1);
        button(r, "_Quit", G_CALLBACK(on_done), 0);
    }
    show_page();
}

/* RB_SNAPSHOT: the page to a file, then on to the next, or the end */
static gboolean snapshot(gpointer page)
{
    static int n;
    char path[4096];
    GdkPixbuf *pb;
    if (s_page != GPOINTER_TO_INT(page))
        return G_SOURCE_REMOVE;             /* (another has taken its place) */
    if (s_checking[RB_US] || s_checking[RB_JP])
        return G_SOURCE_CONTINUE;           /* (a ROM's lines are to come) */
    if ((pb = gtk_offscreen_window_get_pixbuf(GTK_OFFSCREEN_WINDOW(s_win))) != NULL) {
        snprintf(path, sizeof path, "%s/page%02d.png", s_snapshots, ++n);
        gdk_pixbuf_save(pb, path, "png", NULL, NULL);
        g_object_unref(pb);
    }
    if (s_page == 1)
        page_rom();
    else if (s_page == 4 || (s_page == 2 && !s_scripted))
        on_done();
    return G_SOURCE_REMOVE;
}

/* ---- the window ------------------------------------------------------------------------------ */
static gboolean on_close(void)
{
    if (s_page == 3) {                 /* stop the build first; it cleans up after itself */
        on_cancel();
        return TRUE;
    }
    return FALSE;
}

/* a path given on the command line, whole: relative ones are the caller's folder's */
static void take_path(char *out, size_t n, const char *v)
{
    char *p = g_canonicalize_filename(v, NULL);
    snprintf(out, n, "%s", p);
    g_free(p);
}

int main(int argc, char **argv)
{
    int i, go = 0;
    const char *named = "linux";
    for (i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--cli"))
            return rb_cli(argc, argv);
    snprintf(s_dest, sizeof s_dest, "%s/Games", g_get_home_dir());
    for (i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(k, "--build")) { go = 1; continue; }
        if (!strcmp(k, "--version")) { printf(RB_BUILDER " %s\n", RB_VERSION); return 0; }
        if (!strcmp(k, "--target")) named = v;
        else if (!strcmp(k, "--dest")) take_path(s_dest, sizeof s_dest, v);
        else if (!strcmp(k, "--rom-us")) take_path(s_rom[RB_US], sizeof s_rom[RB_US], v);
        else if (!strcmp(k, "--rom-jp")) take_path(s_rom[RB_JP], sizeof s_rom[RB_JP], v);
        else continue;
        i++;
    }
    if ((s_target = rb_target_arg(named)) < 0) {
        fprintf(stderr, PRG ": this builder does not build for \"%s\"\n", named);
        return 2;
    }
    if (!gtk_init_check(&argc, &argv)) {
        fprintf(stderr, PRG ": no display; --cli --rom-us FILE --rom-jp FILE --dest DIR builds without one\n");
        return 1;
    }
    g_set_prgname(PRG);
    s_snapshots = getenv("RB_SNAPSHOT");
    s_scripted = go;
    s_win = s_snapshots ? gtk_offscreen_window_new() : gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_widget_set_size_request(s_win, 660, s_snapshots ? 560 : -1);
    gtk_window_set_title(GTK_WINDOW(s_win), RB_BUILDER);
    gtk_window_set_default_size(GTK_WINDOW(s_win), 660, 560);
    {
        char icon[2200], dir[2048];
        rb_host_payload(dir, sizeof dir);
        snprintf(icon, sizeof icon, "%s/linux-x86_64/icon.png", dir);
        gtk_window_set_icon_from_file(GTK_WINDOW(s_win), icon, NULL);
    }
    g_signal_connect(s_win, "delete-event", G_CALLBACK(on_close), NULL);
    g_signal_connect(s_win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    if (go) {                          /* a scripted run: the ROMs are checked here, before their page is */
        for (i = 0; i < RB_ROMS; i++) {
            s_checked[i] = 1;
            rb_check_rom(s_rom[i], i, &s_check[i]);
        }
        page_rom();
        if (s_check[RB_US].ok && s_check[RB_JP].ok)
            build();
    } else {
        page_target();
    }
    gtk_main();
    return 0;
}
