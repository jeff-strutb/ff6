/* The skills screen: the seven kinds of skills, and the opening of each one's list. */
#include "data/bonus_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* The mark beside a skill list: how far it moves for a row, in 256ths of a line, and where it begins. */
static void start_mark(u16 step)
{
    MenuTask *mark = MenuListArrowStart();

    mark->own.bar.step = step;
    mark->own.bar.begin = VER(0x68, 0x60);
}

void MenuEsperMarkStart(void)
{
    start_mark(bonus_there() ? 0x0C00 : VER(0x1000, 0x1333));
}

/* A list's size: the last row that can stand at the top, the rows of a page, the columns. */
static void set_list_size(u8 last_first_row, u8 rows, u8 columns)
{
    menu_list.last_first_row = last_first_row;
    menu_list.page_rows = rows;
    menu_list.columns = columns;
}

/* That of the espers: with the new ones it has two rows more. */
void MenuEsperListSize(void)
{
    set_list_size(bonus_there() ? 8 : VER(6, 5), VER(8, 9), 2);
}

/* Moves layers 2 and 3 one screen across, to the half that holds the list. */
void MenuShowListHalf(void)
{
    enum { ONE_SCREEN = 256 };

    picture.layer[LAYER_2].scroll_x = ONE_SCREEN;
    picture.layer[LAYER_3].scroll_x = ONE_SCREEN;
}

/* The lists that fit on the screen and have no mark: their hand, and the layers in place. */
static void open_short_list(void)
{
    menu_list.first_row = 0;
    MenuEightHandLayout();
    MenuEightHandPlace();
    MenuShowListHalf();
}

/*
 * @routine C3:20B3 MenuSkillsOpenEspers
 * WHAT IT DOES: Opens the list of espers, and a hand stays on its name.
 */
static void open_espers(void)
{
    menu_list.first_row = 0;
    MenuEsperMarkStart();
    MenuEsperHandLayout();
    MenuEsperHandPlace();
    MenuEsperListSize();
    MenuShowListHalf();
    MenuEsperDraw();
    menu_step = STEP_ESPER_LIST;
    MenuEsperHandMark();
}

/*
 * @routine C3:20EE MenuSkillsOpenSwordTech
 * WHAT IT DOES: Opens the list of sword techniques.
 */
static void open_swordtechs(void)
{
    open_short_list();
    MenuSwordTechDraw();
    menu_step = STEP_SWORDTECH_LIST;
}

/*
 * @routine C3:2105 MenuSkillsOpenBlitz
 * WHAT IT DOES: Opens the list of blitzes.
 */
static void open_blitzes(void)
{
    open_short_list();
    MenuBlitzDraw();
    menu_step = STEP_BLITZ_LIST;
}

/*
 * @routine C3:2130 MenuMagicScrollBar
 * WHAT IT DOES: Puts the list of spells at its top and starts the mark beside it.
 */
void MenuMagicScrollBar(void)
{
    menu_list.first_row = 0;
    start_mark(bonus_there() ? 0x0492 : VER(0x050D, 0x08BA));
}

/*
 * @routine C3:2148 MenuMagicCursor
 * WHAT IT DOES: Puts the hand on the list of spells: with the cursor setting on memory where this member's was last.
 */
static void place_hand_on_spells(void)
{
    MenuMagicHandLayout();
    if (game.settings.cursor_memory) {
        MenuHandRecallMemberList();
    }
    MenuMagicHandPlace();
}

/*
 * @routine C3:2158 MenuMagicListTwoColumns
 * @routine_jp C3:21B8 MenuMagicListThreeColumns
 * WHAT IT DOES: Sets the size of the list of spells and draws it: two columns and pages of eight rows, in the Japanese
 * version three columns and nine rows. The new spells take two rows more.
 */
void MenuMagicListOpen(void)
{
    set_list_size(bonus_there() ? 21 : VER(19, 11), VER(8, 9), VER(2, 3));
    MenuShowListHalf();
    MenuMagicDraw();
}

/*
 * @routine C3:211C MenuSkillsOpenMagic
 * WHAT IT DOES: Opens the list of spells, with the points that the one under the hand costs.
 */
static void open_magic(void)
{
    MenuMagicScrollBar();
    place_hand_on_spells();
    MenuMagicListOpen();
    MenuMagicCostNow();
    menu_step = STEP_MAGIC_LIST;
}

/*
 * @routine C3:216E MenuSkillsOpenLores
 * WHAT IT DOES: Opens the list of lores: one column, in Japanese two.
 */
static void open_lores(void)
{
    menu_list.first_row = 0;
    start_mark(VER(0x0600, 0x2000));
    MenuLoreHandLayout();
    MenuLoreHandPlace();
    set_list_size(VER(16, 3), VER(8, 9), VER(1, 2));
    MenuShowListHalf();
    MenuLoreDraw();
    menu_step = STEP_LORE_LIST;
}

/*
 * @routine C3:21A6 MenuSkillsOpenRages
 * WHAT IT DOES: Opens the list of rages.
 */
static void open_rages(void)
{
    menu_list.first_row = 0;
    start_mark(VER(0x00CC, 0x00CE));
    MenuRageHandLayout();
    MenuRageHandPlace();
    set_list_size(VER(120, 119), VER(8, 9), 2);
    MenuShowListHalf();
    MenuRageDraw();
    menu_step = STEP_RAGE_LIST;
}

/*
 * @routine C3:21DE MenuSkillsOpenDances
 * WHAT IT DOES: Opens the list of dances.
 */
static void open_dances(void)
{
    open_short_list();
    MenuDanceDraw();
    menu_step = STEP_DANCE_LIST;
}

/*
 * @routine C3:208A MenuSkillsOpenKind
 * WHAT IT DOES: Opens the list of the kind of skill the hand is on, if the member can use it.
 */
static void open_kind(void)
{
    static void (*const OPEN[SKILL_KINDS])(void) = {
        [SKILL_ESPERS] = open_espers, [SKILL_MAGIC] = open_magic, [SKILL_SWORDTECH] = open_swordtechs,
        [SKILL_BLITZ] = open_blitzes, [SKILL_LORE] = open_lores, [SKILL_RAGE] = open_rages, [SKILL_DANCE] = open_dances
    };

    if (!menu_skill_kinds[menu_hand.number]) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSoundChosen();
    OPEN[menu_hand.number]();
}

/*
 * @routine C3:1FF4 MenuStepSkills
 * WHAT IT DOES: One of the seven kinds of skills is to be chosen. B goes back to the main menu, and L and R to another
 * member, for whom this screen opens anew.
 */
void MenuStepSkills(void)
{
    menu_shows.no_description = true;
    menu_hands_shown &= ~ARROWS;
    MenuSkillsHandMove();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = STEP_MAIN_OPEN;
        menu_step = STEP_FADE_OUT;
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        menu_member_row_kept = menu_hand.row;
        open_kind();
        return;
    }
    MenuMemberSwitchSteady(STEP_SKILLS_OPEN);
}

/*
 * @routine C3:2022 MenuMemberSwitchSteady
 * WHAT IT DOES: Goes to another member with L and R, but not while the picture still flickers in blocks. The Japanese
 * version does not look at that.
 */
void MenuMemberSwitchSteady(MenuStep reopen)
{
    if (picture.layer[LAYER_1].mosaic <= 1) {
        MenuMemberSwitch(reopen);
    }
}

/*
 * @routine C3:2028 MenuMemberSwitch
 * WHAT IT DOES: Goes to the next member with R and to the one before with L, on the screens of one member.
 * HOW: Goes round the party's four places until one is taken whose member the screen has something for. When what was
 * done on the relic screen brings up its notice, no switch follows.
 */
void MenuMemberSwitch(MenuStep reopen)
{
    enum { RELICS_LINE = 3 };           /* of the main menu */
    u8 way;

    if (buttons.pressed & BUTTON_R) {
        way = 1;
    } else if (buttons.pressed & BUTTON_L) {
        way = MENU_MEMBERS - 1;
    } else {
        return;
    }
    if (menu_main_choice == RELICS_LINE && MenuRelicLeave()) {
        MenuSoundHand();
        return;
    }
    do {
        do {
            menu_chosen_number = (menu_chosen_number + way) % MENU_MEMBERS;
        } while (menu_party[menu_chosen_number].character == NULL);
    } while (MenuMemberRefused());
    menu_step = reopen;
    MenuSoundHand();
}
