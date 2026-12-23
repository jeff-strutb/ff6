/*
 * menu_items.h: the bag, the skills, magic used in the menu, what explains an
 * item or a spell, and texts put together from names and numbers. In front
 * what other parts of the menu call; behind it what these files share.
 */
#ifndef FF6_MENU_ITEMS_H
#define FF6_MENU_ITEMS_H

#include "data/menu_items_screens.h"
#include "menu/menu.h"

/* ==== the steps ==== */

/* the bag; the step that goes through it, STEP_ITEM, is menu_core's */
Flow MenuStepBagOptions(void);          /* Use, Arrange, Rare */
void MenuStepRareList(void);
void MenuStepBagSecond(void);           /* one thing is chosen: the same again uses it, another changes places */
void MenuStepItemUseOpen(void);
void MenuStepItemUse(void);
Flow MenuStepItemUsers(void);
void MenuStepItemDetails(void);

/* the skills */
void MenuStepSkills(void);
void MenuStepMagicList(void);
void MenuStepLoreList(void);
void MenuStepDanceList(void);
void MenuStepRageList(void);
void MenuStepBlitzList(void);
Flow MenuStepSwdTechList(void);
Flow MenuStepEsperList(void);
Flow MenuStepEsperPage(void);
Flow MenuStepEsperRefused(void);

/* a spell on the party */
void MenuStepMagicOnMember(void);
void MenuStepSpellOnOne(void);
void MenuStepSpellOnAll(void);
Flow MenuStepMagicBack(void);

/* ==== the bag ==== */

enum { MOST_IN_BAG = 99 };              /* of one thing */
void MenuBagAdd(u16 item);               /* one more; past 99 it is lost */
void MenuBagTake(u16 item);              /* one less; what is not there changes nothing */

/* ==== the bag's list (item_list.c, item_cursor.c, item_scroll.c, item_description.c) ==== */

enum { ITEM_ROWS = 10 };
#define ITEM_COLUMNS VER(1, 2)
void MenuItemScreenDraw(void);
void MenuItemRows(void);                /* the ten that show: the list's page of LIST_ITEMS */
void MenuItemRowsAnew(void);            /* the same on an empty map */
void MenuItemRow(u16 entry, u8 row);

/* Layout sets the hand to its first place, Move moves and places it, Place places it. */
void MenuItemListLayout(void);
void MenuItemListMove(void);
void MenuItemListPlace(void);
void MenuItemChoiceLayout(void);        /* the three words above the list */
void MenuItemChoicePlace(void);

void MenuItemListEffects(void);         /* what is moved from line to line on the item screen; the shop's list too */
void MenuItemScrollTable(void);         /* the list's lines alone, by menu_list.map_row */
void MenuItemDescribe(void);            /* the thing under the hand, and how many different ones there are */
void MenuItemKindsBlank(void);          /* wipes that count off */

/* ==== any list that slides ==== */

/* Moves menu_hand in a list that scrolls, with its sound; MenuHandPlaceInList is to follow. */
void MenuListCursorMove(void);

/* A list's window, line by line: layer 1's scroll down from LIST_HEAD_RUNS runs of lines, then three runs for each of
   `rows` rows, which go along with menu_list.map_row, and a last one. The rows are what slides. Whoever has a list that
   is turned to another first row gives it again. */
enum { LIST_HEAD_RUNS = 6, LIST_ROW_RUNS = 3 };
void MenuListLines(const LineRun *runs, u8 rows);
void MenuListSlide(void);               /* a frame of it, for the frame's end while menu_hands_shown has LIST_SLIDES */
/* The task that lets a list slide by a row; its state says which way. */
enum { SLIDE_BACK, SLIDE_ON };
MenuTaskRoutine MenuListSlideTask;

/* ==== the description of what is under the hand (description_text.c, skills_explained.c) ==== */

/* Its letters are drawn one a frame by a task, into two lines of tiles from LETTERS_3_STRIP on. */
MenuTaskRoutine MenuDescriptionTask;
void MenuDescriptionWipe(void);
/* The text it is to be, by its number in a set of data/menu_items_tables.h (item_texts and so on); a blank for NOTHING.
   */
void MenuExplain(const BlockSet *texts, u16 number);
/* The number in dialog_font of the letter a text has next; *letters goes on behind it. The Japanese version's letters
   of further sets have a mark in front. Ends and new lines are looked for before. */
u16 MenuLetterNext(const u8 **letters);

/* ==== texts that are put together ==== */

/* Letters one behind the other, always with a 0 at the end. Begin with { .length = 0 }. */
enum { BUILT_LETTERS = 39 };
typedef struct BuiltText { u8 length; u8 letters[BUILT_LETTERS + 1]; } BuiltText;
void MenuBuildLetter(BuiltText *text, u8 letter);
void MenuBuildWords(BuiltText *text, const u8 *letters);                /* up to a 0 */
void MenuBuildName(BuiltText *text, const u8 *name, u8 letters);        /* a name as the tables have it */
void MenuBuildBlanks(BuiltText *text, u8 letters);
void MenuBuildNumber(BuiltText *text, u32 value, u8 digits);            /* with blanks for leading zeros */
void MenuItemNameLetters(BuiltText *text, u16 item);     /* its name, sign first, and a colon */

/* One tile a letter; in Japanese two, and `place` is the upper one's. */
void MenuBuiltText(MenuPlace place, const u8 *letters, u8 colour);

/* ==== the skills screen (skills_screen.c, skills_draw.c, skills_hand.c) ==== */

typedef enum SkillKind {
    SKILL_ESPERS, SKILL_MAGIC, SKILL_SWORDTECH, SKILL_BLITZ, SKILL_LORE, SKILL_RAGE, SKILL_DANCE, SKILL_KINDS
} SkillKind;
/* Which of them a character can use. True when there is any. */
bool MenuSkillsMark(const Character *character, bool kinds[SKILL_KINDS]);

void MenuSkillsDraw(void);
void MenuSkillsHandLayout(void);
void MenuSkillsHandPlace(void);
void MenuSkillsLineTables(void);        /* what is moved from line to line there */
void MenuListScrollTable(void);         /* the skill lists' lines alone, by menu_list.map_row */

/* To another member with L and R, on the screens of one member: menu_step becomes `reopen`. Steady: not while the
   picture still flickers in blocks (in English). */
void MenuMemberSwitch(MenuStep reopen);
void MenuMemberSwitchSteady(MenuStep reopen);

/* The lists' pages, for LIST_MAGIC to LIST_ESPERS, and single rows. */
void MenuMagicLines(void);
void MenuLoreLines(void);
void MenuRageLines(void);
void MenuEsperLines(void);
void MenuMagicLine(u16 entry, u8 row);
void MenuLoreLine(u16 entry, u8 row);
void MenuRageLine(u16 entry, u8 row);
void MenuEsperLine(u16 entry, u8 row);

/* ==== points ==== */

/* Bring what a character has down to the most he can have with his gear. True when he has the most now. */
bool MenuCapHitPoints(Character *character);
bool MenuCapMagicPoints(Character *character);

/* ==== what is kept between screens ==== */

/* The hand's place in the bag or the spells while a member is chosen: MenuStepItemReopen goes back by it. */
typedef struct ListPlaceKept { HandChoice hand; u8 first_row; } ListPlaceKept;
extern ListPlaceKept menu_list_kept;    /* $8E, $90 */
/* How far MenuStepSlideAcross (menu_party) moves the layers in a frame. */
extern s16 menu_slide_speed;            /* $9C */

/* ==== between these files ==== */

/* What each place of the list on view holds; NOTHING for an empty one. Not for the rages: there a place's number is the
   rage's. */
enum { LIST_PLACES = 256 };
extern u8 menu_list_entries[LIST_PLACES];       /* $7E9D89 */
u8 MenuChosenEntry(void);               /* the one under the hand */

/* The part of layer 1 in which the list lies shows its map from this column of dots on. */
typedef enum ListPart { PART_LIST = 0x000, PART_ITEM_DETAILS = 0x0E0, PART_ESPER_PAGE = 0x100 } ListPart;
void MenuListPartAcross(ListPart part);         /* $7E9A10 */
void MenuListAcross(const LineRun *runs);       /* the runs of layer 1's scroll across; the third is the list's part */

void MenuBagArrowStart(void);           /* the mark beside the bag's list */

/* rare_items.c, item_cursor.c, item_description.c */
void MenuRareListShow(void);
void MenuRareItemsLayout(void);
void MenuRareItemsMove(void);
void MenuRareItemsPlace(void);
void MenuItemChoiceMove(void);
void MenuRareItemDescribe(void);

/* Things that the menu treats in ways of their own. */
enum {
    ITEM_SOUL_SABRE = 0x16, ITEM_ATMA_WEAPON = 0x1C, ITEM_DICE = 0x51, ITEM_FIXED_DICE = 0x52,
    ITEM_RENAME_CARD = 0xE7, ITEM_TONIC, ITEM_POTION, ITEM_X_POTION, ITEM_TINCTURE, ITEM_ETHER, ITEM_X_ETHER,
    ITEM_ELIXIR, ITEM_MEGALIXIR, ITEM_FENIX_DOWN, ITEM_REVIVIFY, ITEM_ANTIDOTE, ITEM_EYEDROP, ITEM_SOFT, ITEM_REMEDY,
    ITEM_SLEEPING_BAG, ITEM_TENT, ITEM_GREEN_CHERRY,
    ITEM_WARP_STONE = 0xFD, ITEM_DRIED_MEAT
};

/* item_list.c, item_details.c, item_use.c */
void MenuItemName(BuiltText *text, u8 place);   /* what is in a place of the bag; blanks for nothing */
void MenuItemChosen(void);              /* the same thing in the bag was picked twice */

/* skills_explained.c: what the entry under the hand is, by the texts of its kind */
void MenuExplainListed(const BlockSet *texts);

/* skills_hand.c */
void MenuSkillsHandMove(void);
void MenuMagicHandLayout(void);
void MenuMagicHandMove(void);
void MenuMagicHandPlace(void);
void MenuEightHandLayout(void);         /* the lists of eight */
void MenuEightHandMove(void);
void MenuEightHandPlace(void);
void MenuLoreHandLayout(void);
void MenuLoreHandMove(void);
void MenuLoreHandPlace(void);
void MenuEsperHandLayout(void);
void MenuEsperHandMove(void);
void MenuEsperHandPlace(void);
void MenuRageHandLayout(void);
void MenuRageHandMove(void);
void MenuRageHandPlace(void);

/* skills_draw.c, skills_cast.c, skills_screen.c */
extern bool menu_skill_kinds[SKILL_KINDS];      /* $79: what the member on view can use */
void MenuSkillsDrawMember(void);
void MenuSkillsMemberEsper(void);
void MenuPortraitAskAway(void);
void MenuCastDraw(void);
void MenuMagicScrollBar(void);
void MenuEsperListSize(void);
void MenuEsperMarkStart(void);          /* the mark beside the list of espers */
void MenuMagicListOpen(void);           /* its size, and the list drawn */
void MenuShowListHalf(void);            /* layers 2 and 3 to the half with the lists */

/* the lists */
void MenuMagicDraw(void);
void MenuMagicList(void);
void MenuMagicCostNow(void);
void MenuLoreDraw(void);
void MenuRageDraw(void);
void MenuSwordTechDraw(void);
void MenuBlitzDraw(void);
void MenuDanceDraw(void);
void MenuEsperDraw(void);

/* skills_magic.c */
enum { FIRST_LORE_ATTACK = 0x8B };      /* among the attack_records */
extern bool menu_spell_costs;           /* $9E: the list shows what spells cost, not how far they are learnt */
extern bool menu_spell_castable[LIST_PLACES];   /* $7E9E09: by place in the list */
u8 MenuSpellProgress(u8 spell);         /* of the member on view: as in game.spells */
u8 MenuAttackCost(u16 attack);          /* magic points, with what `worn` does to them */

/* skills_espers.c, esper_details.c */
Flow MenuEsperPageOpen(u8 esper);
Flow MenuEsperPageClose(void);
void MenuEsperPutOn(u8 esper);          /* NOTHING takes it off */
void MenuEsperSpellText(MenuPlace place, u8 rate, u8 spell);    /* a spell that is taught, and how fast */
void MenuEsperHelpText(u8 esper);       /* for the line of the page under the hand */

/* magic_on_members.c */
void MenuMemberChoiceScreen(void);
void MenuFadeInThen(MenuStep next);
void MenuMembersRedraw(void);
Character *MenuTargetRecord(void);      /* the member under the hand */
void MenuTargetGearStates(void);        /* his states as what he wears keeps them on or off; `worn` is his then */
void MenuCasterPay(void);
extern u8 menu_spell_place;             /* $99: the chosen spell's place in the list */
u8 MenuSpellChosen(void);
bool MenuSpellForAll(void);             /* and it can be cast on all members at once */

#endif
