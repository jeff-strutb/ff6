/* The screen with the three saved games, for saving and for loading. */
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

/* The windows of the saved games, one below the other, are this many rows apart. */
enum { ROWS_APART = 7 };

static const MenuBox heading_window = { 1, 2, 28, 2 };

static const HandLayout save_layout = { true, false, 0, 0, 1, SAVED_GAMES };
static const HandLayout load_layout = { true, false, 0, 0, 1, 1 + SAVED_GAMES };
static const HandLayout ask_layout = { true, false, 0, 0, 1, 2 };

/* The new game, which only the screen for loading has, then the saved ones. */
static const HandPlace load_places[1 + SAVED_GAMES] = {
    { 0x08, 0x1C }, { 0x08, 0x3C }, { 0x08, 0x74 }, { 0x08, 0xAC }
};
static const HandPlace ask_places[] = { { 0xBF, 0x44 }, { 0xBF, 0x54 } };

/*
 * @routine C3:15A4 MenuSaveCursorData
 * WHAT IT DOES: Lays the hand out for choosing one of the three places to save in.
 */
void MenuSaveCursorData(void)
{
    MenuHandLayout(&save_layout);
}

/*
 * @routine C3:15AA MenuSaveCursorMove
 * WHAT IT DOES: Moves the hand among the three places to save in.
 */
void MenuSaveCursorMove(void)
{
    MenuHandMove();
    MenuSaveCursorPlace();
}

/*
 * @routine C3:15AD MenuSaveCursorPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the three places to save in.
 */
void MenuSaveCursorPlace(void)
{
    MenuHandPlaceAcrossFirst(&load_places[1]);
}

/*
 * @routine C3:15B8 MenuLoadCursorData
 * WHAT IT DOES: Lays the hand out for loading: a new game or one of three saved ones.
 */
void MenuLoadCursorData(void)
{
    MenuHandLayout(&load_layout);
}

/*
 * @routine C3:15BE MenuLoadCursorMove
 * WHAT IT DOES: Moves the hand among the four choices for loading.
 */
void MenuLoadCursorMove(void)
{
    MenuHandMove();
    MenuLoadCursorPlace();
}

/*
 * @routine C3:15C1 MenuLoadCursorPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the four choices for loading.
 */
void MenuLoadCursorPlace(void)
{
    MenuHandPlaceAcrossFirst(load_places);
}

/*
 * @routine C3:15D4 MenuSaveAskCursorData
 * WHAT IT DOES: Lays the hand out for the question, yes or no, that follows the choice of a saved game.
 */
void MenuSaveAskCursorData(void)
{
    MenuHandLayout(&ask_layout);
}

/*
 * @routine C3:15DA MenuSaveAskCursorMove
 * WHAT IT DOES: Moves the hand between the question's two answers.
 */
void MenuSaveAskCursorMove(void)
{
    MenuHandMove();
    MenuSaveAskCursorPlace();
}

/*
 * @routine C3:15DD MenuSaveAskCursorPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the question's two answers.
 */
void MenuSaveAskCursorPlace(void)
{
    MenuHandPlaceAcrossFirst(ask_places);
}

/* The first member the party has; NULL if there is none. */
static Character *first_member(void)
{
    unsigned n;

    for (n = 0; n < MENU_MEMBERS; n++) {
        if (menu_party[n].character != NULL) {
            return menu_party[n].character;
        }
    }
    return NULL;
}

/*
 * @routine C3:177F MenuSavedGameMember
 * WHAT IT DOES: Writes a member's name, level, hit points and most hit points. The hit points are first cut down to
 * what he can have; the most he can have counts what his gear adds.
 */
static void MenuSavedGameMember(u8 down, Character *who)
{
    enum { LEVEL_X = 28, LEVEL_Y = 8, POINTS_X = 21, MOST_X = 26, POINTS_Y = 10, NAME_X = 3 };
    const int NAME_Y = VER(8, 7);

    MenuNumber(MENU_PLACE(LAYER_3, LEVEL_X, (u8)(LEVEL_Y + down)), who->level, 2, LETTERS_WHITE);
    MenuCapHitPoints(who);
    MenuNumber(MENU_PLACE(LAYER_3, POINTS_X, (u8)(POINTS_Y + down)), who->hp, 4, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, MOST_X, (u8)(POINTS_Y + down)),
               MenuLimitHitPoints(MenuAddBoost(who->hp_most, who->hp_bonus)), 4, LETTERS_WHITE);
    MenuNameDraw(MENU_PLACE(LAYER_1, NAME_X, (u8)(NAME_Y + down)), who, LETTERS_WHITE);
}

/*
 * @routine C3:171D MenuSavedGameFirst
 * @routine C3:174D MenuSavedGameFirstMember
 * @routine C3:17BE MenuTakeUpMember
 * @routine C3:17CA MenuSavedGameSecond
 * @routine C3:17FA MenuSavedGameSecondMember
 * @routine C3:182D MenuSavedGameThird
 * @routine C3:185D MenuSavedGameThirdMember
 * WHAT IT DOES: Writes what a saved game's window says: the play time, and the first member's name, level and hit
 * points.
 */
static void write_saved_game(u8 saved)
{
    enum { HOURS_X = 2, MINUTES_X = 5, TIME_Y = 11 };
    const Game *kept = saved_game((u8)(saved + 1));
    u8 down = (u8)(saved * ROWS_APART);

    MenuTextHere(&shops_texts, SHOPS_TEXT_SAVED_COLON + saved, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, HOURS_X, (u8)(TIME_Y + down)), kept->hours, 2, LETTERS_WHITE);
    MenuNumberZeros(MENU_PLACE(LAYER_3, MINUTES_X, (u8)(TIME_Y + down)), kept->minutes, 2, LETTERS_WHITE);
    menu_member = first_member();
    if (menu_member != NULL) {
        MenuTextHere(&shops_texts, SHOPS_TEXT_SAVED_LEVEL + saved, LETTERS_3_BLUE);
        MenuTextHere(&shops_texts, SHOPS_TEXT_SAVED_STROKE + saved, LETTERS_WHITE);
        MenuSavedGameMember(down, menu_member);
    }
    MenuTextHere(&shops_texts, SHOPS_TEXT_SAVED_TIME + saved, LETTERS_3_BLUE);
}

/* The letters are white on this screen, whatever the player has set. */
static void white_letters(void)
{
    enum { WHITE = 0x7FFF };
    u16 chosen = game.settings.text_colour;

    game.settings.text_colour = WHITE;
    MenuLetterColourSet();
    game.settings.text_colour = chosen;
}

/*
 * @routine C3:1632 MenuSavedGamesDraw
 * WHAT IT DOES: Draws the three saved games, each in a window with its own look, and notes the figures of their
 * parties. A place without a good game says that it is empty, in the look of the game being played.
 * HOW: The present game is set aside, each saved one is read into its place, and its party looked up there. In the
 * end the present game is taken back.
 */
static void MenuSavedGamesDraw(void)
{
    static const MenuBox windows[SAVED_GAMES] = { { 1, 6, 28, 5 }, { 1, 13, 28, 5 }, { 1, 20, 28, 5 } };
    u8 saved;

    MenuLoadSecondSpriteColours();
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    picture.layer[LAYER_1].scroll_y = 2;
    white_letters();
    MenuWindowShading(SHADING_SAVED_GAMES);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuSetGameAside();
    for (saved = 0; saved < SAVED_GAMES; saved++) {
        u8 place = (u8)(saved + 1);

        menu_saved_place = place;
        if (MenuReadGame(place)) {
            MenuListParty();
            MenuSavedFiguresNote(saved);
            write_saved_game(saved);
        } else {
            MenuTakeGameBack();
            MenuSavedFiguresNote(saved);
            MenuTextHere(&shops_texts, SHOPS_TEXT_SAVED_EMPTY + saved, LETTERS_WHITE);
        }
        MenuWindowColoursSave(place);
    }
    MenuTakeGameBack();
    for (saved = 0; saved < SAVED_GAMES; saved++) {
        MenuWindowDesignSave((u8)(saved + 1));
        MenuWindow(&windows[saved]);
    }
    MenuFrameTiles(FRAME_OWN);
}

/*
 * @routine C3:15EC MenuSaveScreenDraw
 * WHAT IT DOES: Draws the screen for saving: the three games, and the heading in its own window.
 */
void MenuSaveScreenDraw(void)
{
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuSavedGamesDraw();
    MenuWindowDesignSet();
    MenuWindow(&heading_window);
    MenuTextHere(&shops_texts, SHOPS_TEXT_SAVE, LETTERS_WHITE);
}

/*
 * @routine C3:1608 MenuLoadScreenDraw
 * WHAT IT DOES: Draws the screen for loading: the three games, and the choice of a new game in the heading's window.
 * No game is there yet that could name a window's look, so the first design is taken, with its own colours.
 */
void MenuLoadScreenDraw(void)
{
    Settings *settings = &game.settings;

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    settings->window_design = 0;
    settings->relics_leave_empty = false;
    settings->mono = false;
    settings->cursor_memory = false;
    settings->gauges_off = false;
    MenuWindowColoursFromRom();
    MenuWindowDesignSet();
    MenuWindow(&heading_window);
    MenuSavedGamesDraw();
    MenuTextHere(&shops_texts, SHOPS_TEXT_NEW_GAME, LETTERS_WHITE);
}

/*
 * @routine C3:18D1 MenuSaveAskScrollRows
 * WHAT IT DOES: Brings the third layer's lines to their places on the screen that asks about the chosen saved game,
 * and on the colosseum's.
 */
void MenuSaveAskScrollRows(void)
{
    static const LineRun runs[] = { { 32, 0 }, { 12, 4 }, { 12, 8 }, { 8, -56 }, { 80, 0 }, { 88, 0 }, { 0, 0 } };

    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, runs);
}

/*
 * @routine C3:19C7 MenuSavedFigureTask
 * WHAT IT DOES: The task that draws one figure of a saved party for a single frame.
 */
static bool MenuSavedFigureTask(MenuTask *task)
{
    MenuPicturesBegin(task);
    MenuTaskDraw(task);
    return false;
}

/*
 * @routine C3:1903 MenuSavedFiguresDraw
 * WHAT IT DOES: Shows the figures of the three saved parties for one frame, those of the chosen game in their own
 * colours and the others grey.
 */
void MenuSavedFiguresDraw(void)
{
    enum { FIRST_X = 0x50, STEP_X = 0x18, FIRST_Y = 0x40, STEP_Y = 0x38, PALETTE_GREY = 1 };
    u8 saved, n;

    for (saved = 0; saved < SAVED_GAMES; saved++) {
        for (n = 0; n < MENU_MEMBERS; n++) {
            u8 figure = saved_figures[saved][n];
            MenuTask *task;

            if (figure == NO_FIGURE) {
                continue;
            }
            task = shops_task_start(TASKS_BEHIND, MenuSavedFigureTask, (u16)(SHOPS_PICTURES_FIGURES + figure),
                                    FIRST_X + n * STEP_X, FIRST_Y + saved * STEP_Y);
            if (menu_saved_place != saved + 1) {
                task->own_palette = true;
                task->palette = PALETTE_GREY;
            }
        }
    }
}

/* The fades of this screen, during which the figures are drawn on. */
enum { FADE_FRAMES = 8 };

static void fade_begun(void)
{
    menu_wait_frames = FADE_FRAMES;
    menu_step = STEP_SAVED_FADE_WAIT;
    MenuSavedFiguresDraw();
}

/*
 * @routine C3:19FB MenuStepSavedFadeOut
 * WHAT IT DOES: The step that begins to fade the screen of saved games out.
 */
void MenuStepSavedFadeOut(void)
{
    MenuFadeOutStart();
    fade_begun();
}

/*
 * @routine C3:1A0A MenuStepSavedFadeIn
 * WHAT IT DOES: The step that begins to fade the screen of saved games in.
 */
void MenuStepSavedFadeIn(void)
{
    MenuFadeInStart();
    fade_begun();
}

/*
 * @routine C3:1A19 MenuStepSavedFadeWait
 * WHAT IT DOES: The step that waits for the fade of the screen of saved games to end; then comes menu_step_next.
 */
void MenuStepSavedFadeWait(void)
{
    if (menu_wait_frames == 0) {
        menu_step = menu_step_next;
    }
    MenuSavedFiguresDraw();
}
