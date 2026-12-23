/* settings.c: the settings of the program itself, their file, and full screen (settings.h). */
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "system/settings.h"

/* FILE_VERSION goes up when SavedSettings changes. */
enum { FILE_VERSION = 1 };
typedef struct SavedSettings {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u8 full_screen;
    u8 japanese;                        /* 0 in the files from before both languages were in one game */
    Bindings bindings[PLAYERS];
} SavedSettings;

static const char settings_file[] = "settings.sav";
static bool wants_full_screen = true;   /* until the player chooses a window */
static bool wants_japanese;

/* A file that is not whole, or whose controls could not be played with, is left alone, and everything is as usual. */
static void settings_load(void)
{
    SavedSettings file;

    if (nshvc_save_read(settings_file, &file, sizeof file) != (int)sizeof file || file.version != FILE_VERSION
        || file.size != sizeof file || !controls_valid(file.bindings)) {
        return;
    }
    wants_full_screen = file.full_screen != 0;
    wants_japanese = file.japanese != 0;
    memcpy(bindings, file.bindings, sizeof bindings);
}

void settings_save(void)
{
    SavedSettings file;

    memset(&file, 0, sizeof file);
    file.version = FILE_VERSION;
    file.size = sizeof file;
    file.full_screen = wants_full_screen;
    file.japanese = wants_japanese;
    memcpy(file.bindings, bindings, sizeof file.bindings);
    nshvc_save_write(settings_file, &file, sizeof file);
}

void settings_start(void)
{
    controls_start();
    settings_load();
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        nshvc_full_screen(wants_full_screen);
    }
}

void settings_update(void)
{
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        wants_full_screen = !wants_full_screen;
        settings_save();
    }
}

bool settings_has_window(void)
{
    return nshvc_display_info().full_screen_switch != 0;
}

bool settings_full_screen(void)
{
    return nshvc_display_info().full_screen != 0;
}

void settings_switch_full_screen(void)
{
    if (settings_has_window()) {
        wants_full_screen = !settings_full_screen();
        nshvc_full_screen(wants_full_screen);
        settings_save();
    }
}

bool settings_japanese(void)
{
    return wants_japanese;
}

void settings_switch_language(void)
{
    wants_japanese = !wants_japanese;
    settings_save();
}
