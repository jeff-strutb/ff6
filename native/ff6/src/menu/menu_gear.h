/*
 * menu_gear.h: equipment, relics and the status screen, the panels of the four members, how a character's name,
 * calling, esper and ailments are written, the hand beside the members, and, in the Japanese version, the naming of a
 * sword technique.
 *
 * What the other parts call comes first; from "within this part" on it is for menu_gear's own files.
 */
#ifndef FF6_MENU_GEAR_H
#define FF6_MENU_GEAR_H

#include "menu/menu.h"

/* ==== writing about a character (member_panels.c) ====
 *
 * The record keeps the character in $67 and the colour in $29 for these; here both are given. */

/* His name, six letters. MenuNameDrawOf is this too. */
void MenuNameDraw(MenuPlace place, const Character *character, u8 colour);
#if JP
/* The title of his calling, seven letters and a blank. The US version writes none, and has no such routine. */
void MenuCallingDraw(MenuPlace place, const Character *character, u8 colour);
#endif
/* The name of the esper he has, or eight blanks. */
void MenuEsperNameDraw(MenuPlace place, const Character *character, u8 colour);
/* What ails menu_member: a sign for each ailment, the first at x, y, ten dots apart; or, when he has fallen, the word
   for that at `word`. When nothing ails him the Japanese version writes his calling there. `kind` is the state the
   signs' tasks begin in: FIGURE_FIRST_KIND and so on (menu_party.h). */
void MenuAilmentsDraw(u8 x, u8 y, MenuPlace word, u8 kind);
/* A member's panel with his portrait: name, level, points, ailments. For an empty place the portrait alone is started,
   out of sight. Stands for MenuPanelFirst to MenuPanelFourth, place 0 to 3; it makes the member menu_member. */
void MenuPanel(u8 place);

/* The command menu_member has in a slot, 0 to 3, as his relics change it, written at a place: grey when his weapons do
   not allow it, blanks when he cannot use it. Goes by `worn`: BattleDoorEquipmentStats for him first.
   (battle_commands.c) */
void MenuCommandNameOfSlot(MenuPlace place, u8 slot);

/* ==== the hands (member_hands.c) ==== */

/* The hand in the main menu's list and the one beside the members, for MenuTaskStart in TASKS_FRONT. They go on while
   HAND_MAIN, and HAND_SECOND, is set; each sets its own bits when it begins, and keeps its place in hands_kept. */
MenuTaskRoutine MenuMainHandTask, MenuMemberHandTask;
void MenuMemberPlacesCopy(void);        /* menu_all_hands: a place beside each member */
void MenuMemberPlaces(void);            /* the same, x 0 where the party has nobody */

/* A blinking hand stays where the hand is now: two dots to the right, or four to the right and four up. */
void MenuChosenHandStart(void);
MenuTask *MenuChosenHandStartAbove(void);
void MenuEsperHandMark(void);           /* a hand on the skills' first choice while the list of espers is open */

/* ==== equipment ==== */

/* The bit of a character, 0 to 15, in ItemRecord.wearers; with it WEARERS_HEAVY when `worn` allows heavy things. */
u16 MenuWearerBit(u8 character);        /* equip_lists.c */
/* His lasting states, by what he wears: `barred` are the low bits of WornStats.states_barred, `given` states_given. */
void MenuGearStatesTakeOff(u8 barred, Character *character);    /* gear_figures.c */
void MenuGearStatesPutOn(u8 given, Character *character);

void MenuEquipTakeAllOff(void);         /* the member menu_chosen_number: hands, head and body into the bag */
void MenuEquipBest(void);               /* the same member puts on the best there is */
void MenuEquipBestFor(void);            /* the character menu_request.operand, without a screen (MenuDoorEquipMember) */

/* What MenuStepEquipOpen and the like (menu_core) put together. */
void MenuEquipScreenDraw(void);         /* gear_screen.c */
void MenuGearScreenOther(void);         /* the top shows a heading in place of the choices */
void MenuTextEquip(void);               /* the headings: equip_steps.c */
void MenuTextRemove(void);
void MenuEquipOptionsHandLayout(void);  /* gear_hand.c */
void MenuEquipOptionsHandPlace(void);
void MenuEquipSlotsHandLayout(void);
void MenuEquipSlotsHandPlace(void);

/* Lines of letters twelve dots apart (gear_line_tables.c). */
void MenuGearLineSpacing(void);         /* equipment and relics: layer 3, and layer 1 for the list */
void MenuGearOfAllLineSpacing(void);    /* everyone's gear; also the last battle's order: layer 1 */

/* The list of things to put on, LIST_GEAR. For a page turned: MenuGearListLines, then MenuWearListDraw. */
void MenuGearListLines(void);           /* its lines, by menu_items' MenuListLines: that lets them slide too */
void MenuWearListDraw(void);            /* equip_list_window.c */
void MenuWearListRow(u16 entry, u8 row);

void MenuGearOfAllDraw(void);           /* what everybody wears: gear_of_all.c */

/* Leaves a member's relics: true when they changed what he may hold, and then the notice about it is up and
   menu_step is STEP_RELIC_NOTICE; else the main menu comes next. menu_items' MenuMemberSwitch looks at the answer. */
bool MenuRelicLeave(void);

/* ==== the status screen ==== */

void MenuStatusDraw(void);              /* the member menu_chosen_number: status_page.c */
void MenuStatusPortraitStart(void);     /* his portrait, by his row: status_sprites.c */

/* ==== the steps, for menu_run.c's table ==== */

void MenuStepEquipOptions(void);        /* STEP_EQUIP_OPTIONS: gear_screen.c */
Flow MenuStepEquipSlot(void);           /* STEP_EQUIP_SLOT; waits: equip_steps.c */
void MenuStepRemoveSlot(void);          /* STEP_REMOVE_SLOT */
void MenuStepEquipItem(void);           /* STEP_EQUIP_ITEM */

void MenuStepRelicOpen(void);           /* STEP_RELIC_OPEN: relic_screen.c */
void MenuStepRelicSlotsOpen(void);      /* STEP_RELIC_SLOTS_OPEN */
void MenuStepRelicRemoveOpen(void);     /* STEP_RELIC_REMOVE_OPEN */
void MenuStepRelicChoices(void);        /* STEP_RELIC_CHOICES */
Flow MenuStepRelicSlot(void);           /* STEP_RELIC_SLOT; waits */
void MenuStepRelicItem(void);           /* STEP_RELIC_ITEM */
void MenuStepRelicRemoveSlot(void);     /* STEP_RELIC_REMOVE_SLOT */
void MenuStepRelicNotice(void);         /* STEP_RELIC_NOTICE */

Flow MenuStepStatus(void);              /* STEP_STATUS; waits: status_screen.c */
void MenuStepBackOnly(void);            /* STEP_BACK_ONLY */
void MenuStepCommandChoice(void);       /* STEP_COMMAND_CHOICE: battle_commands.c */
void MenuStepLookOpen(void);            /* STEP_LOOK_OPEN: status_page.c */
void MenuStepLook(void);                /* STEP_LOOK */

#if JP
void MenuStepSwordNameOpen(void);       /* STEP_SWORD_NAME_OPEN: sword_names.c */
void MenuStepSwordNamePlace(void);      /* STEP_SWORD_NAME_PLACE */
void MenuStepSwordNameLetter(void);     /* STEP_SWORD_NAME_LETTER */
void MenuStepSwordNameScrollDown(void); /* STEP_SWORD_NAME_SCROLL_DOWN */
void MenuStepSwordNameScrollUp(void);   /* STEP_SWORD_NAME_SCROLL_UP */
#endif

/* ======== within this part ======== */

enum { COMMAND_SLOTS = 4 };

/* WornStats.effects_equipment */
enum { WORN_ONE_WEAPON_BOTH_HANDS = 0x08, WORN_TWO_WEAPONS = 0x10, WORN_HEAVY = 0x20 };

/* Places in the bag of the things that can go in the slot: $9D89 how many, from $9D8A on the places. */
enum { GEAR_ROWS = 9 };                 /* that the window shows */
typedef struct GearList { u16 count; u8 places[BAG_PLACES]; } GearList;
extern GearList menu_gear_list;
static inline u8 menu_gear_list_item(u16 entry) { return game.bag_items[menu_gear_list.places[entry]]; }

/* member_panels.c: the signs or the word of MenuAilmentsDraw without the calling, and what was found. */
enum { MEMBER_FALLEN = 0x80 };          /* Character.states */
typedef enum Ailing { AILS_NOTHING, AILS_SOMETHING, AILS_FALLEN } Ailing;
Ailing menu_ailments(u8 x, u8 y, MenuPlace word, u8 kind);

/* equip_lists.c */
void MenuListWeapons(void);
void MenuListShields(void);
void MenuListForSlot(u8 slot);          /* GEAR_RIGHT_HAND to GEAR_BODY */
void MenuListRelics(void);
void MenuListSort(void);

/* equip_best.c */
void menu_gear_to_bag(u8 *slot);        /* empties a slot of Character.gear */

/* equip_hands.c */
void MenuEquipHandNames(void);
bool MenuEquipOneWeaponInBothHands(const Character *character);     /* of MenuEquipNoteHands; by `worn` */
bool MenuEquipMayTake(u16 entry, u8 slot);                          /* an entry of the list, by the other hand */

/* equip_list_window.c */
void MenuWearListCursor(void);
void MenuWearListOpen(void);
void MenuNewFiguresWipe(void);

/* gear_figures.c */
void MenuGearSumsUp(void);              /* `worn` for the member menu_chosen_number */
void MenuGearFiguresDraw(void);
void MenuGearFiguresCompare(void);
u16 MenuGearPower(const WornStats *sums, bool one_in_both, bool two_weapons);    /* both hands together */

/* gear_line_tables.c */
void MenuGearListShow(bool shown);      /* the list's lines in sight or not: $9BD0 */

/* gear_hand.c */
void MenuEquipOptionsHandMove(void);
void MenuEquipSlotsHandMove(void);
void MenuGearListHandLayout(void);
void MenuGearListLongHandMove(void);
void MenuGearListLongHandPlace(void);
void MenuGearListShortHandMove(void);
void MenuGearListShortHandPlace(void);
void MenuRelicOptionsHandLayout(void);
void MenuRelicOptionsHandMove(void);
void MenuRelicOptionsHandPlace(void);
void MenuRelicSlotsHandLayout(void);
void MenuRelicSlotsHandMove(void);
void MenuRelicSlotsHandPlace(void);

/* gear_screen.c */
Character *MenuTakeUpChosenMember(void);        /* menu_member is the one at menu_chosen_number */
void MenuGearScreenTop(void);
void MenuRelicScreenDraw(void);
void MenuRelicOptionsWrite(void);
void MenuEquipWornDraw(void);
void MenuRelicWornDraw(void);
bool MenuGearHandsEmpty(const Character *character);
extern u8 menu_relics_before[2];        /* $B0, $B1: worn when the relic screen was opened */

/* gear_of_all.c: the name of a thing worn, blanks for NOTHING; `both_empty`: NOTHING is written by its own name. */
void MenuGearNameDraw(MenuPlace place, u8 item, bool both_empty, u8 colour);

/* equip_steps.c */
void MenuTextHeadingBlank(void);
void MenuEquipChoice(void);
void menu_gear_other_member(MenuStep reopen);  /* L and R: `reopen` shows the screen for another member */

/* status_page.c */
Flow MenuStatusRedraw(void);

/* status_sprites.c */
void MenuStatusPortraitChange(void);
void MenuEquipPortraitStart(void);
void MenuLookPortraitStart(u8 character);
void MenuStatusAilments(void);

/* battle_commands.c */
void MenuCommandChoiceDraw(void);
void MenuCommandChoiceHand(void);       /* as many lines as there are commands */
void MenuCommandChoicePlace(void);
void MenuStatusCommands(void);

#if JP
/* sword_name_drawing.c */
enum { SWORD_HALF_LETTERS = 56 };
extern bool menu_sword_second_half;     /* $4A: which half of the letters is shown */
void MenuSwordNameDraw(void);
void MenuSwordNameHandData(void);
void MenuSwordNameHandMove(void);
void MenuSwordNameHandPlace(void);
void MenuSwordLetterHandData(void);
void MenuSwordLetterHandMove(void);
void MenuSwordLetterHandPlace(void);
void MenuSwordNameScreenDraw(void);
void MenuSwordPlaceMark(void);
MenuTaskRoutine MenuSwordHalfMarkTask;
#endif

#endif
