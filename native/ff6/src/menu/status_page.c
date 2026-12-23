/* status_page.c: the status screen: its windows and words, a character's figures, and the look at someone who is being
   put into a party. */
#include "battle/battle.h"
#include "data/menu_gear_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

static MenuMode mode_kept;              /* $22: the menu's own while the screen for looking is up */

/*
 * @routine C3:5D17 MenuStatusWindows
 * WHAT IT DOES: Empties the maps the status screen uses and draws its three windows.
 */
static void MenuStatusWindows(void)
{
    enum { WINDOWS = 3 };

    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_BELOW_RIGHT);
    for (unsigned n = 0; n < WINDOWS; n++) {
        MenuWindow(&menu_gear_boxes[GEAR_BOXES_STATUS + n]);
    }
}

/*
 * @routine C3:5D41 MenuStatusWordsPlain
 * WHAT IT DOES: Writes the small words of the status screen: four white ones, three blue ones.
 */
static void MenuStatusWordsPlain(void)
{
    MenuTextList(&menu_gear_texts, GEAR_TEXT_STATUS_PLAIN, 4, LETTERS_WHITE);
    MenuTextList(&menu_gear_texts, GEAR_TEXT_STATUS_GREY, 3, LETTERS_1_BLUE);
}

/*
 * @routine C3:5D5C MenuStatusWordsTitles
 * WHAT IT DOES: Writes the names of the figures on the status screen.
 */
static void MenuStatusWordsTitles(void)
{
    MenuTextList(&menu_gear_texts, GEAR_TEXT_STATUS_TITLES, GEAR_STATUS_TITLES, LETTERS_3_BLUE);
    MenuTextList(&menu_gear_texts, GEAR_TEXT_STATUS_TITLES_MORE, 6, LETTERS_3_BLUE);
}

/*
 * @routine C3:5D3C MenuStatusWords
 * WHAT IT DOES: Writes all the fixed words of the status screen.
 */
static void MenuStatusWords(void)
{
    MenuStatusWordsPlain();
    MenuStatusWordsTitles();
}

/*
 * @routine C3:60CA MenuExperienceForLevel
 * WHAT IT DOES: Works out the experience that the level after `level` takes, counted from the beginning.
 */
static u32 MenuExperienceForLevel(u8 level)
{
    u32 eighths = 0;

    for (unsigned n = 0; n < level; n++) {
        eighths += level_experience[n];
    }
    return eighths * 8;
}

/*
 * @routine C3:60A0 MenuExperienceMissing
 * WHAT IT DOES: Works out how much experience a character still needs for his next level; at the last level 0.
 */
static u32 MenuExperienceMissing(const Character *character)
{
    enum { LEVEL_MOST = 99 };

    if (character->level == LEVEL_MOST) {
        return 0;
    }
    return MenuExperienceForLevel(character->level) - character->experience;
}

/*
 * @routine C3:5FC2 MenuStatusFigures
 * WHAT IT DOES: Fills in the figures of menu_member, whose record is `number`: vigor and the rest, name, esper,
 * commands, level and points, experience and what is missing to the next level, and what ails him.
 * HOW: The battle's rules work out the figures with everything worn. The tasks run once before the signs of ailments
 * are started, with the figures' mark taken away, so that the signs of the member shown before are gone.
 */
static void MenuStatusFigures(u8 number)
{
    enum { DIGITS = 3, OWN_COLUMN = 12, WORN_COLUMN = 26, EXPERIENCE_COLUMN = 7, EXPERIENCE_DIGITS = 8 };
    bool two_weapons, one_in_both;

    BattleDoorEquipmentStats(number);
    two_weapons = (worn.effects_equipment & WORN_TWO_WEAPONS) != 0;
    one_in_both = MenuEquipOneWeaponInBothHands(menu_member);
    MenuNumber(MENU_PLACE(LAYER_3, OWN_COLUMN, 26), worn.vigor, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, OWN_COLUMN, 28), worn.speed, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, OWN_COLUMN, 30), worn.stamina, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, OWN_COLUMN, 32), worn.magic_power, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, WORN_COLUMN, 24), MenuGearPower(&worn, one_in_both, two_weapons), DIGITS,
               LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, WORN_COLUMN, 26), worn.defence, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, WORN_COLUMN, 28), worn.evasion, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, WORN_COLUMN, 30), worn.magic_defence, DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, WORN_COLUMN, 32), worn.magic_evasion, DIGITS, LETTERS_WHITE);
    MenuNameDraw(MENU_PLACE(LAYER_1, 3, VER(5, 4)), menu_member, LETTERS_WHITE);
    if (JP) {
        MenuCallingDraw(MENU_PLACE(LAYER_1, 10, 4), menu_member, LETTERS_WHITE);
    }
    MenuEsperNameDraw(MENU_PLACE(LAYER_1, 20, VER(5, 4)), menu_member, LETTERS_WHITE);
    MenuStatusCommands();
    MenuVitals(&menu_gear_vitals[VITALS_STATUS], LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, EXPERIENCE_COLUMN, 18), menu_member->experience, EXPERIENCE_DIGITS, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, EXPERIENCE_COLUMN, 22), MenuExperienceMissing(menu_member), EXPERIENCE_DIGITS,
               LETTERS_WHITE);
    figures_shown = 0;
    MenuTasksRun();
    MenuStatusAilments();
}

/*
 * @routine C3:5F8D MenuStatusMember
 * @routine C3:5F9D MenuStatusMemberFirst
 * @routine C3:5FA7 MenuStatusMemberSecond
 * @routine C3:5FB1 MenuStatusMemberThird
 * @routine C3:5FBB MenuStatusMemberFourth
 * WHAT IT DOES: Fills in the figures of the chosen party member.
 */
static void MenuStatusMember(void)
{
    menu_member = menu_party[menu_chosen_number].character;
    MenuStatusFigures(menu_party[menu_chosen_number].number);
}

/*
 * @routine C3:5D05 MenuStatusDraw
 * WHAT IT DOES: Draws the whole status screen of the chosen member and starts his portrait.
 */
void MenuStatusDraw(void)
{
    MenuStatusWindows();
    MenuCommandChoiceDraw();
    MenuStatusWords();
    MenuStatusMember();
    MenuStatusPortraitStart();
}

/*
 * @routine C3:5D83 MenuStatusRedraw
 * WHAT IT DOES: Shows another member on the open status screen: words and figures again, and his portrait for the old
 * one's. Two frames pass with it.
 */
Flow MenuStatusRedraw(void)
{
    enum { START, SHOWN, DONE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        MenuStatusWordsPlain();
        MenuStatusMember();
        MenuStatusPortraitChange();
        MenuTasksRun();
        step->at = SHOWN;
        return flow_wait();
    case SHOWN:
        step->at = DONE;
        return flow_wait();
    case DONE:
        break;
    }
    return flow_done();
}

/*
 * @routine C3:6354 MenuLookDraw
 * @routine C3:6379 MenuLookTakeCharacter
 * WHAT IT DOES: Draws the status screen of a character who is not in the party, with his portrait.
 */
static void MenuLookDraw(void)
{
    MenuStatusWindows();
    MenuStatusWords();
    menu_chosen_number = menu_looked_at;
    menu_member = &game.characters[menu_looked_at];
    MenuStatusFigures(menu_looked_at);
    MenuLookPortraitStart(menu_looked_at);
}

/* The menu is what it was before the look. */
void MenuLookLeave(void)
{
    menu_request.which = mode_kept;
}

/*
 * @routine C3:631D MenuStepLookOpen
 * WHAT IT DOES: STEP_LOOK_OPEN: opens the status screen of a character who is not in the party, to look at while
 * parties are put together. Meanwhile the menu counts as the main menu.
 */
void MenuStepLookOpen(void)
{
    MenuScreenOff();
    mode_kept = menu_request.which;
    menu_request.which = MENU_MODE_MAIN;
    menu_main_choice = 0;
    MenuStatusLineEffect();
    MenuLookDraw();
    menu_step = STEP_FADE_IN;
    menu_step_next = STEP_LOOK;
    MenuScreenOn();
}

/*
 * @routine C3:633F MenuStepLook
 * WHAT IT DOES: STEP_LOOK: the status screen stays until the player presses B; then it goes back to where it was asked
 * for.
 */
void MenuStepLook(void)
{
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = menu_step_after_status;
        menu_step = STEP_FADE_OUT;
        MenuLookLeave();
    }
}
