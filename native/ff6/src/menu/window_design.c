/* window_design.c: the look of the menu's windows: tiles, colours and frames, the player's and each saved game's. */
#include <string.h>

#include "data/field_frame_tables.h"
#include "menu/menu_core.h"

/* Each look's tiles, colours, and name for the frames, by the saved game's place; OWN is the player's. */
enum { OWN };
static const struct { u16 tiles, colours; MenuFrameLook look; } windows[SAVED_GAMES + 1] = {
    [OWN] = { WINDOWS_OWN, COLOURS_WINDOWS + 0x31, FRAME_OWN },
    { WINDOWS_SAVED_1, COLOURS_WINDOWS + 0x21, FRAME_SAVED_1 },
    { WINDOWS_SAVED_2, COLOURS_WINDOWS + 0x11, FRAME_SAVED_2 },
    { WINDOWS_SAVED_3, COLOURS_WINDOWS + 0x01, FRAME_SAVED_3 }
};

/*
 * @routine C3:3B30 MenuWindowTilesDescribe
 * WHAT IT DOES: Loads a window design's tiles, and has the windows drawn from now on use them.
 */
static void MenuWindowTilesDescribe(unsigned whose, u8 design)
{
    tiles_write(&menu_windows, windows[whose].tiles, window_graphics[design], WINDOW_ART_TILES);
    MenuFrameTiles(windows[whose].look);
}

/*
 * @routine C3:3B5B MenuWindowColoursCopy
 * WHAT IT DOES: Takes the seven colours of a window design from a game's settings.
 */
static void MenuWindowColoursCopy(unsigned whose, const Settings *settings, u8 design)
{
    memcpy(&picture.colours[windows[whose].colours], settings->window_colours[design],
           sizeof settings->window_colours[design]);
}

/*
 * @routine C3:3A87 MenuWindowDesignSet
 * WHAT IT DOES: Gives the menu the window design the player has chosen: its tiles, its colours and its frame.
 */
void MenuWindowDesignSet(void)
{
    MenuWindowTilesDescribe(OWN, game.settings.window_design);
    MenuWindowColoursCopy(OWN, &game.settings, game.settings.window_design);
}

/* The design of a saved game's window; the first for a place that holds none. */
static u8 saved_design(const Game *saved)
{
    return saved != NULL ? saved->settings.window_design : 0;
}

/*
 * @routine C3:3AA1 MenuWindowDesignSaveOne
 * @routine C3:3ABD MenuWindowDesignSaveTwo
 * @routine C3:3AD9 MenuWindowDesignSaveThree
 * WHAT IT DOES: Brings in the window tiles of a saved game, for its box on the screens that show it.
 */
void MenuWindowDesignSave(u8 place)
{
    MenuWindowTilesDescribe(place, saved_design(saved_game(place)));
}

/*
 * @routine C3:3AF5 MenuWindowColoursSaveOne
 * @routine C3:3B09 MenuWindowColoursSaveTwo
 * @routine C3:3B1D MenuWindowColoursSaveThree
 * WHAT IT DOES: Brings in the window colours for the box of a saved game: its own, or the present game's for a place
 * that holds none.
 */
void MenuWindowColoursSave(u8 place)
{
    const Game *saved = saved_game(place);

    MenuWindowColoursCopy(place, saved != NULL ? &saved->settings : &game.settings, saved_design(saved));
}
