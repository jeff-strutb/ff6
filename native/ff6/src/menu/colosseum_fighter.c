/* The colosseum's second screen: the opponent, the prize, and who of the party fights. */
#include "data/bonus_tables.h"
#include "data/btlgfx_menus_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

enum { SHADOW = 3, STATE_IMP = 0x20 };

/* The two who fight stand here, and the four of the party below. */
enum { OPPONENT_X = 0x38, FIGHTER_X = 0xB8, FIGHTERS_Y = 0x68 };
#define OPPONENT_NAME MENU_PLACE(LAYER_3, VER(3, 4), VER(16, 15))
enum { MEMBERS_X = 0x20, MEMBERS_Y = 0xA8, MEMBER_STEP_X = 0x38 };

/*
 * @routine C3:B323 MenuFighterHandData
 * WHAT IT DOES: Gives the hand the layout of the fighter's screen: four places in a row.
 */
static void MenuFighterHandData(void)
{
    static const HandLayout layout = { false, true, 0, 0, MENU_MEMBERS, 1 };

    MenuHandLayout(&layout);
}

/*
 * @routine C3:B32C MenuFighterHandPlace
 * WHAT IT DOES: Puts the hand beside the member it is on.
 */
static void MenuFighterHandPlace(void)
{
    static const HandPlace places[MENU_MEMBERS] = { { 0x10, 0xB0 }, { 0x48, 0xB0 }, { 0x80, 0xB0 }, { 0xB8, 0xB0 } };

    MenuHandPlaceAcrossFirst(places);
}

/*
 * @routine C3:B329 MenuFighterHandMove
 * WHAT IT DOES: Moves the hand on the fighter's screen.
 */
static void MenuFighterHandMove(void)
{
    MenuHandMove();
    MenuFighterHandPlace();
}

/*
 * @routine C3:B2F3 MenuVersusTask
 * @routine C3:B2FB MenuVersusBegin
 * @routine C3:B31E MenuVersusDraw
 * WHAT IT DOES: The task of the sign between the opponent and the fighter.
 */
static bool MenuVersusTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state = 1;
        MenuPicturesBegin(task);
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:AE07 MenuVersusStart
 * WHAT IT DOES: Starts the task that shows the sign between the opponent and the fighter.
 */
static void MenuVersusStart(void)
{
    enum { SIGN_X = 0x70, SIGN_Y = 0x60 };

    shops_task_start(TASKS_HANDS, MenuVersusTask, SHOPS_PICTURES_VERSUS, SIGN_X, SIGN_Y);
}

/*
 * @routine C3:B1F3 MenuFighterFigure
 * @routine C3:B211 MenuFigurePlace
 * WHAT IT DOES: Starts a task that draws a character's figure, or an imp if he is one.
 */
static MenuTask *MenuFighterFigure(MenuTaskRoutine *run, u8 first_state, const Character *who, s32 x, s32 y)
{
    MenuTask *task = shops_task_start(TASKS_FIGURES, run, 0, x, y);

    MenuFigurePictures(task, who->states & STATE_IMP ? FIGURE_IMP : who->sprite);
    task->state = first_state;
    task->who = NOTHING;
    return task;
}

/*
 * @routine C3:B17D MenuFighterFirst
 * @routine C3:B197 MenuFighterSecond
 * @routine C3:B1B1 MenuFighterThird
 * @routine C3:B1CB MenuFighterFourth
 * @routine C3:B1E5 MenuFighterNameAndTask
 * WHAT IT DOES: Shows the party's members at the bottom of the colosseum's screen, name and figure. An empty place
 * shows nothing.
 */
static void MenuFighterMembers(void)
{
    enum { NAMES_X = 3, NAMES_Y = 24, NAME_STEP_X = 7 };
    u8 n;

    for (n = 0; n < MENU_MEMBERS; n++) {
        const Character *who = menu_party[n].character;

        if (who != NULL) {
            MenuNameDraw(MENU_PLACE(LAYER_3, (u8)(NAMES_X + n * NAME_STEP_X), NAMES_Y), who, LETTERS_WHITE);
            MenuFighterFigure(MenuFigureUpperTask, 0, who, MEMBERS_X + n * MEMBER_STEP_X, MEMBERS_Y);
        }
    }
}

/*
 * @routine C3:B2A5 MenuFighterShowTask
 * @routine C3:B2E5 MenuFighterNoName
 * WHAT IT DOES: The task that shows the character under the hand, name and figure, opposite the monster.
 * HOW: Each frame it starts a task for the figure that draws it once.
 */
static bool MenuFighterShowTask(MenuTask *task)
{
    const Character *who = menu_party[menu_hand.number].character;

    (void)task;
    if (who == NULL) {
        MenuTextHere(&shops_texts, SHOPS_TEXT_NO_FIGHTER, LETTERS_WHITE);
        return true;
    }
    MenuNameDraw(MENU_PLACE(LAYER_3, 22, VER(16, 15)), who, LETTERS_WHITE);
    figures_shown |= FIGURES_SECOND_GO;
    MenuFighterFigure(MenuFigureGroupTask, FIGURE_SECOND_KIND, who, FIGHTER_X, FIGHTERS_Y);
    return true;
}

/*
 * @routine C3:AE93 MenuShadowOpponent
 * WHAT IT DOES: Decides whether Shadow is the opponent: when his item is bet and he may come. Then
 * menu_request.operand becomes 1.
 */
static void MenuShadowOpponent(void)
{
    enum { SHADOWS_ITEM = 0x29, FLAG_SHADOW_COMES = 0x1EF };

    if (colosseum.bet == SHADOWS_ITEM && event_flag(FLAG_SHADOW_COMES)) {
        menu_request.operand = 1;
    }
}

/*
 * @routine C3:AEA7 MenuShadowShow
 * @routine C3:AED9 MenuShadowName
 * WHAT IT DOES: Shows Shadow as the opponent: his name where a monster's would be, and his figure, which looks the
 * other way.
 */
static void MenuShadowShow(void)
{
    unsigned n;
    MenuTask *task;

    for (n = 0; n < CHARACTERS; n++) {
        if (game.characters[n].number == SHADOW) {
            MenuNameDraw(OPPONENT_NAME, &game.characters[n], LETTERS_WHITE);
            break;
        }
    }
    figures_shown |= FIGURES_SECOND_GO;
    task = shops_task_start(TASKS_FIGURES, MenuFigureUpperTask, 0, OPPONENT_X, FIGHTERS_Y);
    MenuFigurePictures(task, SHADOW);
    MenuPicturesBegin(task);
    task->state = 1;
    task->who = NOTHING;
    task->turned = true;
}

/*
 * @routine C3:B28D MenuOpponentName
 * WHAT IT DOES: Writes the monster's name.
 */
static void MenuOpponentName(void)
{
    BuiltText name = { .length = 0 };

    MenuBuildName(&name, monster_names[colosseum.rival], VER(10, 8));
    MenuBuiltText(OPPONENT_NAME, name.letters, LETTERS_WHITE);
}

/*
 * @routine C3:B24D MenuBetName
 * WHAT IT DOES: Writes the name of the item bet, at the right.
 */
static void MenuBetName(void)
{
    ShopDrawItemName(MENU_PLACE(LAYER_3, VER(17, 19), VER(3, 2)), colosseum.bet);
}

/*
 * @routine C3:B255 MenuPrizeName
 * @routine C3:B286 MenuPrizeSecret
 * WHAT IT DOES: Writes the name of the prize at the left, or question marks if it is secret.
 */
static void MenuPrizeName(void)
{
    if (colosseum.prize_secret) {
        MenuTextHere(&shops_texts, SHOPS_TEXT_SECRET_PRIZE, LETTERS_WHITE);
    } else {
        ShopDrawItemName(MENU_PLACE(LAYER_3, VER(2, 4), VER(3, 2)), colosseum.prize);
    }
}

/*
 * @routine C3:AE34 MenuFighterDraw
 * WHAT IT DOES: Draws the screen on which the colosseum's fighter is chosen: the party, the opponent, the item bet
 * and the prize.
 */
static void MenuFighterDraw(void)
{
    static const MenuBox windows[] = { { 1, 1, 13, 2 }, { 16, 1, 13, 2 }, { 1, 18, 28, 7 } };
    unsigned i;

    for (i = 0; i < COUNT(windows); i++) {
        MenuWindow(&windows[i]);
    }
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuFighterMembers();
    MenuTextHere(&shops_texts, SHOPS_TEXT_CHOOSE_FIGHTER, LETTERS_WHITE);
    MenuBetName();
    MenuPrizeName();
    tiles_clear(&menu_letters_1, 0, 1);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuShadowOpponent();
    if (menu_request.operand == 0) {
        MenuOpponentName();
        MenuMonsterMap();
    } else {
        MenuShadowShow();
    }
}

/*
 * @routine C3:ADB7 MenuStepFighterOpen
 * WHAT IT DOES: The step that opens the screen on which the colosseum's fighter is chosen.
 */
void MenuStepFighterOpen(void)
{
    MenuScreenOff();
    picture_lines_off_all();
    MenuWindowDesignSet();
    MenuListParty();
    MenuWindowShading(SHADING_COLOSSEUM);
    MenuWindowMaskStart();
    MenuLoadColosseumMatch();
    menu_hands_shown = HAND_MAIN;
    MenuFighterHandData();
    MenuFighterHandPlace();
    MenuHandTaskStart();
    MenuVersusStart();
    MenuSaveAskScrollRows();
    MenuFighterDraw();
    MenuLetterColourSet();
    MenuTaskStart(TASKS_HANDS, MenuFighterShowTask);
    menu_step_next = STEP_FIGHTER;
    menu_step = STEP_FADE_IN;
    MenuClearScroll();
    MenuScreenOn();
}

/*
 * @routine C3:AE0F MenuStepFighter
 * @routine C3:B2EC MenuFighterUnderHand
 * WHAT IT DOES: The step in which the colosseum's fighter is chosen.
 */
void MenuStepFighter(void)
{
    const MenuMember *member;

    MenuFighterHandMove();
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    member = &menu_party[menu_hand.number];
    if (member->character == NULL) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    colosseum.fighter = member->number;
    MenuSoundChosen();
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:B22C MenuColosseumMatch
 * WHAT IT DOES: Looks up what betting an item leads to: the monster, the prize, and whether the prize is kept secret.
 * An event flag tells the colosseum's scripts when it is the Excalipoor, which somebody wants for himself.
 */
void MenuColosseumMatch(void)
{
    enum { FLAG_EXCALIPOOR_BET = 0x0DB };
    const ColosseumMatch *match = &colosseum_matches[colosseum.bet];

    colosseum.rival = match->rival;
    colosseum.prize = match->prize;
    colosseum.prize_secret = match->prize_secret;
    if (bonus_there()) {
        event_flag_set(FLAG_EXCALIPOOR_BET, colosseum.bet == ITEM_EXCALIPOOR);
    }
}
