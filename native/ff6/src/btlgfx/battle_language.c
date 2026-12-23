/* battle_language.c: the battle's windows put into the other language while the battle goes on (system/language.h). */
#include <string.h>

#include "battle/battle.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"
#include "system/language.h"

/* No menu, no window on its way, and no text on the screen that would stay half in the one language. */
static bool windows_rest(void)
{
    return !menu_open && menu_jobs[0] == MENU_JOB_NONE && menu_steps[0] == MENU_STEP_NOTHING
        && window_send.rows_left == 0 && ready_map_send.rows_left == 0 && !window_scroll.moving
        && !window_outline.moving && !battle_message_shows() && !dialogue_open;
}

static void take_names(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (battlers[member].record != NOTHING) {
            memcpy(member_looks[member].name, member_character(member)->name, NAME_LETTERS);
        }
    }
}

/* As at the battle's start (load_pictures of display_setup.c), but for the colours, which may be fading. */
static void draw_windows_anew(void)
{
    BattleGfxLoadLetters();
    battle_tiles_write(TILES_SPRITES + SPRITE_TILES_ALWAYS, &shared_battle_tiles[SHARED_TILES_COMMON],
                       SHARED_TILES_MISS - SHARED_TILES_COMMON);
    BattleGfxDrawWindowFrames();
    BattleGfxDrawSlotAndLabels();
    BattleGfxClearPartyMap();
    BattleGfxDrawFixedTexts();
    BattleGfxLayoutPartyMap();
    BattleGfxResetSideMap();
}

/* An open menu closes. Whose it is keeps his place in line, so it opens again in the other language. One that closes
   already, with an order or for another member, does so as it was going to. The reels of Slot are first played out: a
   spin cannot be taken back. */
bool BattleGfxFollowLanguage(void)
{
    if (!language_waits()) {
        return false;
    }
    if (menu_open) {
        if (!menu_close_asked && !slots_open && menu_jobs[0] == MENU_JOB_NONE) {
            menu_left_how = MENU_LEFT_FOR_LANGUAGE;
            menu_close_asked = true;
        }
    } else if (windows_rest() && language_may_change()) {
        language_change();
        take_names();
        draw_windows_anew();
    }
    return language_waits();
}
