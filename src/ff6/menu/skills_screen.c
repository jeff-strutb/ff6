/* The skills screen: the seven kinds of skills, and the opening of each one's list. */
#include "ff6.h"

/* New button presses: the pad's low byte at $08 and its high byte at $09. */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_L = 0x20, BUTTON_R = 0x10 };

enum { CURSOR_REMEMBERED = 0x40, SCREEN_RELICS = 3 };

/* Starts the scroll bar's task: how far it moves for a row, in 256ths of a line, and where it begins. */
static void start_scroll_bar(u16 step)
{
    u16 task;

    wr8(menu_list_first_row, 0);
    task = MenuListArrowStart().x;
    wr16(menu_task_bar_step + task, step);
    wr16(menu_task_bar_begin + task, VER(0x0068, 0x0060));
}

/* A list's size: the last row that can stand at the top, the rows of a page, the columns. */
static void set_list_size(u8 last_top, u8 rows, u8 columns)
{
    wr8(menu_list_last_first_row, last_top);
    wr8(menu_list_page_rows, rows);
    wr8(menu_list_columns, columns);
}

/* Moves the second and third layers one screen across, to the half that holds the list. */
static void show_list_half(void)
{
    enum { ONE_SCREEN = 0x0100 };

    wr16(menu_layer2_across, ONE_SCREEN);
    wr16(menu_layer3_across, ONE_SCREEN);
}

/* The lists that fit on the screen: their cursor, and the layers in place. */
static bool open_short_list(void)
{
    bool c;

    wr8(menu_list_first_row, 0);
    MenuEightHandLayout();
    c = MenuEightHandPlace();
    show_list_half();
    return c;
}

/*
 * @routine C3:1FF4 MenuStepSkills
 * WHAT IT DOES: Menu step $0A: the skills screen, while one of the seven kinds is to be chosen.
 * HOW: Moves the cursor. B fades out to the main menu, A opens the kind's list, and L and R go to another
 * member, for whom this screen opens anew by step $09.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSkills(void)
{
    set8(menu_mode_flags, 0x10);
    clear8(menu_hands_shown, 0xC0);
    MenuSkillsHandMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, 0x04);
        wr8(menu_step, 0x00);
        return;
    }
    if (rd8(menu_buttons_new) & BUTTON_A) {
        wr8(menu_member_row_kept, rd8(menu_hand_row));
        MenuSkillsOpenKind();
        return;
    }
    wr8(menu_scratch_byte_1, 0x09);
#if JP
    MenuMemberSwitch();
#else
    MenuMemberSwitchSteady();
#endif
}

#if !JP
/*
 * @routine C3:2022 MenuMemberSwitchSteady
 * WHAT IT DOES: Goes to another member with L and R, but not while the picture still flickers in blocks.
 * HOW: The upper half of $B5 is the size of the mosaic's blocks. The Japanese version does not look
 * at it.
 * WAITS: no.
 * Entry: the step to go to at $E0. Exit: nothing.
 */
void MenuMemberSwitchSteady(void)
{
    if (rd8(menu_mosaic) & 0xF0) {
        MenuMemberSwitchEnd();
        return;
    }
    MenuMemberSwitch();
}
#endif

/*
 * @routine C3:2028 MenuMemberSwitch
 * WHAT IT DOES: Goes to the next member with R and to the one before with L, on the screens of one member.
 * HOW: Goes round the party's four places until one is taken whose member the screen has something
 * for. On the relic screen C3:9EEB is asked first; if it leaves $99 not 0, it has taken
 * the matter over and no switch follows.
 * WAITS: no.
 * Entry: the step that opens the screen anew at $E0. Exit: nothing.
 */
void MenuMemberSwitch(void)
{
    enum { NOBODY = 0x80 };
    u8 way;

    if (rd8(menu_buttons_new) & BUTTON_R) {
        way = 1;
    } else if (rd8(menu_buttons_new) & BUTTON_L) {
        way = 0xFF;
    } else {
        MenuMemberSwitchEnd();
        return;
    }
    if (rd8(menu_main_choice) == SCREEN_RELICS) {
        MenuRelicLeave();
        if (rd8(menu_screen_value_1) != 0) {
            MenuSoundHand();
            return;
        }
    }
    do {
        u8 place;

        do {
            place = (u8)(rd8(menu_chosen_number) + way) & 0x03;
            wr8(menu_chosen_number, place);
        } while (rd8(DP(menu_party_members, place)) & NOBODY);
    } while (MenuMemberRefused());
    wr8(menu_step, rd8(menu_scratch_byte_1));
    MenuSoundHand();
}

/*
 * @routine C3:2089 MenuMemberSwitchEnd
 * WHAT IT DOES: The way out of the switch between members when nothing is to be done.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberSwitchEnd(void)
{
}

/*
 * @routine C3:208A MenuSkillsOpenKind
 * WHAT IT DOES: Opens the list of the kind of skill the cursor stands at.
 * HOW: The colour its name is written in says if the member can use it. If so, a table of routines
 * opens it; if not, the buzzer sounds and the picture flickers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenKind(void)
{
    enum { WHITE = 0x20 };
    u16 kind = rd8(menu_hand_number);

    if (rd8(DP(skill_kind_attributes, kind)) != WHITE) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSoundChosen();
    kind = (u8)(rd8(menu_hand_number) << 1);
    MenuSkillsOpenTable(kind);
}

/*
 * @routine C3:20B3 MenuSkillsOpenEspers
 * WHAT IT DOES: Opens the list of espers; step $1E comes next.
 * HOW: Scroll bar, cursor and list size, then the list itself on the other half of the layers, and a task
 * for the mark on the member's own esper.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenEspers(void)
{
    bool c;

    start_scroll_bar(VER(0x1000, 0x1333));
#if JP
    MenuLoreHandLayout();
    c = MenuLoreHandPlace();
#else
    MenuEsperHandLayout();
    c = MenuEsperHandPlace();
#endif
    set_list_size(VER(6, 5), VER(8, 9), 2);
    show_list_half();
    MenuEsperDraw(c);
    wr8(menu_step, 0x1E);
    MenuEsperHandMark();
}

/*
 * @routine C3:20EE MenuSkillsOpenSwordTech
 * WHAT IT DOES: Opens the list of sword techniques; step $3E comes next.
 * HOW: The list fits on the screen, so it has no scroll bar.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenSwordTech(void)
{
    MenuSwordTechDraw(open_short_list());
    wr8(menu_step, 0x3E);
}

/*
 * @routine C3:2105 MenuSkillsOpenBlitz
 * WHAT IT DOES: Opens the list of blitzes; step $33 comes next.
 * HOW: The list fits on the screen, so it has no scroll bar.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenBlitz(void)
{
    MenuBlitzDraw(open_short_list());
    wr8(menu_step, 0x33);
}

/*
 * @routine C3:211C MenuSkillsOpenMagic
 * WHAT IT DOES: Opens the list of spells; step $1A comes next.
 * HOW: Scroll bar, cursor, list size and list, then the points the spell under the cursor costs. The
 * half of the tile map with the list is sent in the next vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenMagic(void)
{
    MenuMagicScrollBar();
    MenuMagicCursor();
#if JP
    MenuMagicListThreeColumns();
#else
    MenuMagicListTwoColumns();
#endif
    MenuMagicCostNow();
    MenuAskLayer3Second();
    wr8(menu_step, 0x1A);
}

/*
 * @routine C3:2130 MenuMagicScrollBar
 * WHAT IT DOES: Puts the list of spells at its top and starts its scroll bar.
 * HOW: The bar's task gets how far it moves for a row and where it begins.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicScrollBar(void)
{
    start_scroll_bar(VER(0x050D, 0x08BA));
}

/*
 * @routine C3:2148 MenuMagicCursor
 * WHAT IT DOES: Puts the cursor on the list of spells.
 * HOW: With the cursor setting on "Memory" the place the member's cursor had last time is taken.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicCursor(void)
{
    MenuMagicHandLayout();
    if (rd8(config_display) & CURSOR_REMEMBERED) {
        MenuHandRecallMemberList();
    }
    MenuMagicHandPlace();
}

#if JP
/*
 * @routine_jp C3:21B8 MenuMagicListThreeColumns
 * WHAT IT DOES: Sets the size of the list of spells and draws it: three columns and pages of nine rows.
 * HOW: The layers go to the half that holds the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicListThreeColumns(void)
{
    set_list_size(11, 9, 3);
    show_list_half();
    MenuMagicDraw();
}
#endif

#if !JP
/*
 * @routine C3:2158 MenuMagicListTwoColumns
 * WHAT IT DOES: Sets the size of the list of spells and draws it: two columns and pages of eight rows.
 * HOW: The layers go to the half that holds the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicListTwoColumns(void)
{
    set_list_size(19, 8, 2);
    show_list_half();
    MenuMagicDraw();
}
#endif

/*
 * @routine C3:216E MenuSkillsOpenLores
 * WHAT IT DOES: Opens the list of lores; step $1B comes next.
 * HOW: Scroll bar, cursor and list size, then the list itself. The US version has one column, the Japanese
 * two.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenLores(void)
{
    bool c;

    start_scroll_bar(VER(0x0600, 0x2000));
    MenuLoreHandLayout();
    c = MenuLoreHandPlace();
    set_list_size(VER(16, 3), VER(8, 9), VER(1, 2));
    show_list_half();
    MenuLoreDraw(c);
    wr8(menu_step, 0x1B);
}

/*
 * @routine C3:21A6 MenuSkillsOpenRages
 * WHAT IT DOES: Opens the list of rages; step $1D comes next.
 * HOW: Scroll bar, cursor and list size, then the list itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenRages(void)
{
    bool c;

    start_scroll_bar(VER(0x00CC, 0x00CE));
#if JP
    MenuEsperHandLayout();
#else
    MenuRageHandLayout();
#endif
    c = MenuRageHandPlace();
    set_list_size(VER(0x78, 0x77), VER(8, 9), 2);
    show_list_half();
    MenuRageDraw(c);
    wr8(menu_step, 0x1D);
}

/*
 * @routine C3:21DE MenuSkillsOpenDances
 * WHAT IT DOES: Opens the list of dances; step $1C comes next.
 * HOW: The list fits on the screen, so it has no scroll bar.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsOpenDances(void)
{
    MenuDanceDraw(open_short_list());
    wr8(menu_step, 0x1C);
}
