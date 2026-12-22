/* quick_save.c: the quick save: its file, when it can be made, and bringing it back (quick_save.h). */
#include <stdio.h>
#include <string.h>

#include "field/field_quick.h"
#include "menu/menu.h"
#include "nshvc/nshvc.h"
#include "system/quick_save.h"
#include "system/system.h"
#include "world/world_quick.h"

/* FILE_VERSION goes up when anything in it changes. */
enum { FILE_VERSION = 1 };
typedef struct QuickSave {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u32 check;                          /* of all the bytes behind it */
    QuickPlace place;
    u8 last_saved_place;                /* the saved game that a defeat goes back to */
    Game game;
    FieldQuickPlace field;              /* on a map */
    WorldQuickPlace world;              /* on the world */
} QuickSave;

static const char quick_file[] = "quick.sav";

QuickPlace quick_place;
static QuickSave quick;
static bool there;                      /* `quick` holds a good one */
static bool wanted;                     /* it is to be loaded as the game starts */

static u32 sum_of(const QuickSave *save)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)save;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(QuickSave, check) + sizeof save->check; i < sizeof *save; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

void quick_save_start(void)
{
    there = nshvc_save_read(quick_file, &quick, sizeof quick) == (int)sizeof quick && quick.version == FILE_VERSION
        && quick.size == sizeof quick && quick.check == sum_of(&quick);
}

const Game *quick_save_game(void)
{
    return there ? &quick.game : NULL;
}

bool quick_save_allowed(void)
{
    switch (quick_place) {
    case QUICK_ON_MAP:
        return FieldQuickAllowed();
    case QUICK_ON_WORLD:
        return WorldQuickAllowed();
    default:
        return false;
    }
}

/* What is noted of the place goes into `game` as well, as before the main menu. The game itself goes on without it.
   One that could not be written leaves the older one as it was. */
bool quick_save_make(void)
{
    static QuickSave before;
    Game now = game;

    before = quick;
    memset(&quick, 0, sizeof quick);
    quick.version = FILE_VERSION;
    quick.size = sizeof quick;
    quick.place = quick_place;
    quick.last_saved_place = last_saved_place;
    if (quick_place == QUICK_ON_MAP) {
        FieldQuickNote(&quick.field);
    } else {
        WorldQuickNote(&quick.world);
    }
    quick.game = game;
    game = now;
    quick.check = sum_of(&quick);
    if (nshvc_save_write(quick_file, &quick, sizeof quick) != 0) {
        fprintf(stderr, "quick save: %s could not be written\n", quick_file);
        quick = before;
        return false;
    }
    there = true;
    return true;
}

void quick_save_load(void)
{
    wanted = there;
    system_restart();
}

bool quick_save_return(void)
{
    if (!wanted) {
        return false;
    }
    wanted = false;
    game = quick.game;
    last_saved_place = quick.last_saved_place;
    menu_game_came_back();
    if (quick.place == QUICK_ON_MAP) {
        FieldQuickReturn(&quick.field);
    } else {
        FieldQuickReturnToWorld();
        WorldQuickReturn(&quick.world);
    }
    return true;
}
