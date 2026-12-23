/*
 * menu_party.h: the main menu, the settings, the screen where the characters
 * are divided into parties, the party's order, and the order of the fighters in
 * the last battle. In front what other parts of the menu call; behind it what
 * these files share.
 */
#ifndef FF6_MENU_PARTY_H
#define FF6_MENU_PARTY_H

#include "data/menu_party_tables.h"
#include "menu/menu.h"

/* ==== the steps ==== */

/* the plain fades between two screens: then comes menu_step_next */
void MenuStepFadeOut(void);
void MenuStepFadeIn(void);
void MenuStepFadeWait(void);

/* the main menu */
void MenuStepMainAgain(void);
void MenuStepMain(void);
void MenuStepMemberChoose(void);
void MenuStepMembersAll(void);
void MenuStepGearOfAllLeave(void);      /* STEP_PARTY_GEAR */
void MenuStepOrderFirst(void);
void MenuStepOrderSecond(void);
Flow MenuStepOrderSwap(void);
void MenuStepOrderRow(void);
void MenuStepSlideAcross(void);

/* the settings */
void MenuStepSettings(void);
void MenuStepConfigScrollDown(void);
void MenuStepConfigScrollUp(void);
void MenuStepPadsOpen(void);            /* STEP_PADS_OPEN: what the buttons do in Japanese, else who has which pad */
void MenuStepPads(void);
void MenuStepButtons(void);
void MenuStepPadsOpenOwn(void);         /* STEP_PADS_OPEN_OWN: who has which pad */

/* the parties */
void MenuStepGroupsOpen(void);
void MenuStepGroupsReopen(void);
void MenuStepGroupsFirst(void);
void MenuStepGroupsSecond(void);
void MenuStepGroupsFadeIn(void);
void MenuStepGroupsFadeOut(void);
void MenuStepGroupsFadeWait(void);
void MenuStepGroupsMessage(void);

/* the last battle's order */
void MenuStepLastOrderOpen(void);
void MenuStepLastOrderReopen(void);
void MenuStepLastOrder(void);

/* ==== for other parts ==== */

/* party_list.c */
void MenuClearVariables(void);          /* everything the menus share, to its first values */
void MenuClearScroll(void);             /* all three layers at 0 */
void MenuListParty(void);               /* menu_party from the characters' places */
void MenuKeepPartyOrder(void);          /* and back */

/* main_menu.c, main_menu_frame.c, party_swap.c, party_order.c */
bool MenuMemberRefused(void);           /* the screen menu_main_choice has nothing for member menu_chosen_number */
bool MenuGearOfAllOffered(void);        /* menu_main_choice can be looked at for all members together */
void MenuMainDraw(void);
void MenuSaveAskDraw(void);             /* the saved game in `game`, and the question */
void MenuLoadAskDraw(void);
void MenuMembersDrawClean(void);        /* the four panels, on empty maps */
void MenuMembersDraw(void);
void MenuMoneyLimit(void);
void MenuMainLineSpacing(void);
void MenuPortraitsEnd(void);            /* the four portraits and their marks go: all tasks run once */

/* config_screen.c, config_colours.c, config_change.c, button_setting.c */
void MenuConfigDraw(void);              /* both pages; the first is shown */
void MenuConfigMaskOn(void);            /* window 2 keeps the pages inside their frame */
void MenuConfigMaskOff(void);
void MenuLetterColourSet(void);         /* the letters in the player's colour */
void MenuSoundStereoOrMono(bool mono);
void MenuForgetHands(void);             /* hands_kept all zeros */

/* group_figures.c: small figures as on the map, and small marks like them. They stay as long as figures_shown says. */
enum {
    FIGURES_STAY = 0x01,                /* the first kind is there while it is set */
    FIGURES_SECOND_GO = 0x02, FIGURES_THIRD_GO = 0x04   /* these kinds are drawn once more and end when it is set */
};
extern u8 figures_shown;                /* $47 in the menus */
/* The first states of MenuFigureGroupTask: which kind it is. */
enum { FIGURE_FIRST_KIND, FIGURE_SECOND_KIND, FIGURE_THIRD_KIND };
MenuTaskRoutine MenuFigureGroupTask, MenuFigureUpperTask;       /* who: a character or NOTHING */
void MenuFigurePictures(MenuTask *task, u8 sprite);             /* standing, by Character.sprite */

/* group_screen.c: whose portrait, name and vitals the parties' screen shows; MenuStepLookOpen's character */
extern u8 menu_looked_at;               /* $C9 */

/* ==== between these files ==== */

extern MenuTexts party_texts;           /* MenuTextHere(&party_texts, PARTY_TEXT_..., colour) */
extern MenuPictures party_pictures;     /* lists: PARTY_PICTURES_... */

/* the main menu */
void MenuMainChoose(void);
void MenuMainToOrder(void);
void MenuMainWindows(void);             /* the main menu's, and the members' one while the order is changed */
void MenuMembersWindowAlone(void);
void MenuClockFrame(void);

/* Two members who change places: their boxes close, the panels are drawn anew, and they open again. */
extern u8 party_swap_left;              /* $22: frames left; PARTY_SWAP_MIDDLE: now they change */
extern bool party_swap_drawn;           /* $45 bit 3: the panels stand in their new order */
enum { PARTY_SWAP_FRAMES = 24, PARTY_SWAP_MIDDLE = 12 };
void MenuPartySwapStart(void);

/* the settings */
extern u8 config_page;                  /* $4A: 0 or 1 */
enum { CONFIG_ROWS_MOST = 10 };
#define CONFIG_ROWS VER(9, 10)          /* of the first page: in Japanese one is for what the buttons do */
void MenuConfigChange(void);            /* the one under the hand, by left or right */
bool MenuConfigTouch(MenuTouched at);   /* the same, to the value a finger is on; false: it is so already */
void MenuConfigShowPageOne(void);
void MenuConfigShowPageTwo(void);
void MenuConfigShowBattleMode(void);
void MenuConfigShowBattleSpeed(void);
void MenuConfigShowMessageSpeed(void);
void MenuConfigShowCommandSet(void);
void MenuConfigShowGauge(void);
void MenuConfigShowSound(void);
void MenuConfigShowCursor(void);
void MenuConfigShowReequip(void);
void MenuConfigShowButtons(void);
void MenuConfigShowPads(void);
void MenuConfigShowMagicOrder(void);
void MenuConfigShowDesign(void);
void MenuConfigShowColourChoice(void);
void MenuConfigShowColour(void);
void config_mask(const MaskRun *runs);  /* window 2's edges line by line, in place of what else moves by lines there */
void MenuConfigColourBarFrames(void);
bool MenuConfigTouchBar(u8 bar, u8 value);              /* 0 to 2, 0 to 31; false: it is so already */
void MenuConfigChangeRed(void);
void MenuConfigChangeGreen(void);
void MenuConfigChangeBlue(void);
void MenuButtonsDraw(void);
void MenuButtonsLineSpacing(void);
void MenuButtonsLine(u8 line);          /* 0 to 6: its six jobs, the chosen one white */
void MenuButtonsChange(void);
void MenuButtonsTouch(MenuTouched at);  /* the job a finger is on, for the button under the hand */
bool MenuButtonsCheck(void);            /* every job has a button */

/* The parties. A place is a number: 0 to 15 those in no party, shown in two rows of eight; from 16 on the parties, four
   places to each. */
enum {
    GROUPS_MOST = 7, GROUP_MEMBERS = 4, POOL_PLACES = 16, POOL_COLUMNS = 8,
    GROUP_PLACES = POOL_PLACES + GROUPS_MOST * GROUP_MEMBERS
};
extern u8 group_places[GROUP_PLACES];   /* $7E9D89: who is there, or NOTHING */
extern bool group_hand_below;           /* $4A: the hand is among the parties, not above them */
extern HandChoice group_hand_kept;      /* $8E: where the hand was before the status screen; menu_run.c empties it */
u8 group_count(void);                   /* how many parties are to be formed: 1 to 3 */
u8 group_hand_place(void);              /* the place under the hand */
bool group_locked(u8 character);        /* he may not be moved */

void MenuGroupsDraw(void);
void MenuGroupsTitle(void);
void MenuGroupsNumber(MenuPlace place); /* how many, in the gap of a text */
void MenuGroupsScrollTable(void);
void MenuGroupsPortrait(void);
void MenuGroupsVitals(void);
void MenuGroupsShowMember(void);        /* each frame: whoever is under the hand */
void MenuGroupsHandDown(void);
void MenuGroupsHandMove(void);
void MenuGroupsHandPlace(void);
void MenuGroupsColumnUp(u8 column);
void MenuGroupsLayoutUpper(void);
void MenuGroupsPlaceUpper(void);
void MenuGroupsBuild(void);              /* everything from the characters' places */
void MenuGroupsBuildRest(void);         /* the parties and the figures: those in none stay where they are */
void MenuFiguresUpper(void);
void MenuFiguresGroups(void);

#endif
