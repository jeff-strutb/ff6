/* The small figures of the party beside each saved game: which picture each one has. */
#include "menu/menu_shops.h"

u8 saved_figures[SAVED_GAMES][MENU_MEMBERS];

/*
 * @routine C3:6FA6 MenuPictureByFlag
 * WHAT IT DOES: Gives the cloaked figure's other colours when a certain thing has happened in that game.
 */
static u8 MenuPictureByFlag(u8 picture)
{
    enum { FLAG_OTHER_CLOAK = 0x103 };

    return picture == FIGURE_CLOAKED && event_flag(FLAG_OTHER_CLOAK) ? FIGURE_CLOAKED_OTHER : picture;
}

/*
 * @routine C3:6F61 MenuSavedFiguresFirst
 * @routine C3:6FB8 MenuSavedFiguresSecond
 * @routine C3:6FDC MenuSavedFiguresThird
 * @routine C3:6F84 MenuSavedFiguresNone
 * @routine C3:6F97 MenuMemberPicture
 * WHAT IT DOES: Notes which pictures the party of a saved game has; none if there is no good game. The game is in
 * `game` and its party in menu_party.
 */
void MenuSavedFiguresNote(u8 saved)
{
    bool good = saved_game((u8)(saved + 1)) != NULL;
    unsigned n;

    for (n = 0; n < MENU_MEMBERS; n++) {
        const Character *who = menu_party[n].character;

        saved_figures[saved][n] = good && who != NULL ? MenuPictureByFlag(who->sprite) : NO_FIGURE;
    }
}
