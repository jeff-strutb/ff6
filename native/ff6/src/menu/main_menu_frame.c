/* Drawing the main menu and the question about a saved game: windows, words, the members, play time, steps and money.
   */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

/*
 * @routine C3:32CE MenuMoneyLimit
 * WHAT IT DOES: Keeps the party's money from going over the most there is.
 */
void MenuMoneyLimit(void)
{
    if (game.money > MOST_MONEY) {
        game.money = MOST_MONEY;
    }
}

/*
 * @routine C3:3193 MenuMembersDraw
 * WHAT IT DOES: Draws the panels of the four party members.
 */
void MenuMembersDraw(void)
{
    for (u8 place = 0; place < MENU_MEMBERS; place++) {
        MenuPanel(place);
    }
}

/*
 * @routine C3:318A MenuMembersDrawClean
 * WHAT IT DOES: Clears the maps for texts and draws the four members.
 */
void MenuMembersDrawClean(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuMembersDraw();
}

/*
 * @routine C3:3221 MenuFiguresDraw
 * WHAT IT DOES: Writes the words for play time, steps and money, and the number of steps and the money.
 */
static void draw_figures(void)
{
    enum { DIGITS = 7 };

    MenuTextHere(&party_texts, PARTY_TEXT_COLON, LETTERS_WHITE);
    MenuTextList(&party_texts, PARTY_TEXT_TIME, 3, LETTERS_3_BLUE);
    MenuTextHere(&party_texts, PARTY_TEXT_GP, LETTERS_3_BLUE);
    MenuMoneyLimit();
    MenuNumber(MENU_PLACE(LAYER_3, 23, 22), game.steps, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, 23, 25), game.money, DIGITS, LETTERS_WHITE);
}

static void draw_figures_windows(void)
{
    MenuWindow(&party_boxes[PARTY_BOX_TIME]);
    MenuWindow(&party_boxes[PARTY_BOX_STEPS]);
}

/*
 * @routine C3:3170 MenuMembersAndFigures
 * WHAT IT DOES: Draws what the main menu and the question about a saved game share: the windows for time, steps and
 * money, the four members, and the figures.
 */
static void draw_members_and_figures(void)
{
    MenuWindowShading(SHADING_WHOLE);
    draw_figures_windows();
    MenuMembersDrawClean();
    draw_figures();
}

/*
 * @routine C3:3295 MenuTimeDraw
 * WHAT IT DOES: Writes two numbers of two digits beside the colon: hours and minutes, or minutes and seconds.
 */
static void draw_time(u8 first, u8 second)
{
    MenuNumber(MENU_PLACE(LAYER_3, 25, 18), first, 2, LETTERS_WHITE);
    MenuNumberZeros(MENU_PLACE(LAYER_3, 28, 18), second, 2, LETTERS_WHITE);
}

/*
 * @routine C3:326C MenuClockDraw
 * @routine C3:3548 MenuClockFrame
 * WHAT IT DOES: Writes the clock of the main menu: the play time, or the minutes and seconds left of an event's timer
 * while one is shown.
 */
void MenuClockFrame(void)
{
    enum { FRAMES_A_SECOND = 60, SECONDS_A_MINUTE = 60 };

    if (game.timers[0].flags & TIMER_IN_BATTLE) {
        unsigned seconds = game.timers[0].frames / FRAMES_A_SECOND;

        draw_time((u8)(seconds / SECONDS_A_MINUTE), (u8)(seconds % SECONDS_A_MINUTE));
    } else {
        draw_time(game.hours, game.minutes);
    }
}

/*
 * @routine C3:31F3 MenuMainWords
 * WHAT IT DOES: Writes the seven choices of the main menu; Save in grey where it is not allowed.
 */
static void write_choices(void)
{
    MenuTextList(&party_texts, PARTY_TEXT_ITEM, 4, LETTERS_WHITE);
    MenuTextList(&party_texts, PARTY_TEXT_EQUIP, 2, LETTERS_WHITE);
    MenuTextHere(&party_texts, PARTY_TEXT_SAVE, menu_request.operand & MENU_MAY_SAVE ? LETTERS_WHITE : LETTERS_3_GREY);
}

/* The members' window under those of the list, the time and the steps: it has no right edge of its own then. */
void MenuMainWindows(void)
{
    MenuWindow(&party_boxes[PARTY_BOX_MEMBERS]);
    MenuWindow(&party_boxes[PARTY_BOX_LIST]);
    draw_figures_windows();
}

/* The same window with a right edge, while the party's order is changed and the others are off the screen. */
void MenuMembersWindowAlone(void)
{
    static const MenuBox window = { 1, 1, 20, 24 };

    MenuWindow(&window);
}

/*
 * @routine C3:30F5 MenuMainDraw
 * WHAT IT DOES: Draws the whole main menu: the windows, then the members and figures all such screens share, the play
 * time and the list of choices.
 */
void MenuMainDraw(void)
{
    /* PARTY_BOX_ORDER, a column narrower: it ends where the members' window begins, which stands a column further left
       than in the original while the order is changed. */
    static const MenuBox order_window = { 57, 1, 6, 2 };

    MenuLetterColourSet();
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuClearMap(LAYER_2, SCREEN_RIGHT);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuWindow(&order_window);
    MenuWindow(&party_boxes[PARTY_BOX_ORDER_EDGE]);
    MenuMainWindows();
    draw_members_and_figures();
    MenuClockFrame();
    write_choices();
}

/*
 * @routine C3:31A8 MenuSavedGameWindowStyle
 * WHAT IT DOES: Draws the saved game that is asked about, all but the question: its members, time, steps and money, in
 * windows of its own look.
 */
static void draw_saved_game(void)
{
    const Game *saved = saved_game(menu_saved_place);

    MenuLetterColourSet();
    MenuSendPortraits();
    MenuPartyPortraitColours();
    MenuWindowDesignSave(menu_saved_place);
    MenuWindow(&party_boxes[PARTY_BOX_MEMBERS]);
    MenuWindow(&party_boxes[PARTY_BOX_QUESTION]);
    draw_members_and_figures();
    if (saved != NULL) {
        draw_time(saved->hours, saved->minutes);
    }
}

/*
 * @routine C3:3128 MenuSaveAskDraw
 * @routine C3:31D7 MenuSaveAskWords
 * WHAT IT DOES: Draws a saved game that is about to be saved over, with the question if its data may be erased.
 */
void MenuSaveAskDraw(void)
{
    draw_saved_game();
    MenuTextList(&party_texts, PARTY_TEXT_ERASING_DATA, 5, LETTERS_WHITE);
}

/*
 * @routine C3:314C MenuLoadAskDraw
 * @routine C3:31E5 MenuLoadAskWords
 * WHAT IT DOES: Draws a saved game that is about to be loaded, with the question if it is the right one.
 */
void MenuLoadAskDraw(void)
{
    draw_saved_game();
    MenuTextList(&party_texts, PARTY_TEXT_THIS_DATA, 4, LETTERS_WHITE);
}
