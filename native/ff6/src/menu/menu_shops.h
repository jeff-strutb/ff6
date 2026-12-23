/*
 * menu_shops.h: shops, the screens of the saved games, the naming of a
 * character, the colosseum, and the order of the battle commands. In front
 * what other parts of the menu call; behind it what these files share.
 */
#ifndef FF6_MENU_SHOPS_H
#define FF6_MENU_SHOPS_H

#include "data/menu_shops_tables.h"
#include "menu/menu_core.h"

/* ==== the steps ==== */

/* the shop: menu_request.operand is its number, operand_second the pictures of who leads the party */
void MenuStepShopOpen(void);
void MenuStepShopChoice(void);
Flow MenuStepShopBuyList(void);
void MenuStepShopBuyAmount(void);
void ShopStepBought(void);
Flow ShopStepSellChoose(void);
void ShopStepSellNumber(void);
void ShopStepSold(void);

/* saving and loading; the steps that open these screens and their questions are menu_core's */
void MenuStepSaveChoose(void);
void MenuStepSaveAsk(void);             /* STEP_SAVE_ASK_AGAIN too */
void MenuStepLoadChoose(void);
void MenuStepLoadAsk(void);
void MenuStepSavedFadeIn(void);
void MenuStepSavedFadeOut(void);
void MenuStepSavedFadeWait(void);

/* a character's name: menu_request.operand is his record's number, 0 to 15 */
void MenuStepNameOpen(void);
void MenuStepName(void);
#if JP
void MenuStepNamePageDown(void);
void MenuStepNamePageUp(void);
#endif

/* the colosseum: the bet, then the fighter; everything goes into `colosseum` (system/game.h) */
Flow MenuStepBetOpen(void);
void MenuStepBet(void);
void MenuStepFighterOpen(void);
void MenuStepFighter(void);

/* the order of the commands */
void MenuStepArrangeOpen(void);
void MenuStepArrangeMember(void);
void MenuStepArrangeFirst(void);
void MenuStepArrangeSecond(void);

/* ==== for the steps that open a screen (menu_core) ==== */

void MenuSaveScreenDraw(void);          /* the three saved games, to save to one */
void MenuLoadScreenDraw(void);          /* the same with a new game above them */
void MenuSaveCursorData(void);          /* the hand for each of them, and for the question behind a choice */
void MenuSaveCursorPlace(void);
void MenuLoadCursorData(void);
void MenuLoadCursorPlace(void);
void MenuSaveAskCursorData(void);
void MenuSaveAskCursorPlace(void);
void MenuSaveAskScrollRows(void);       /* the lines of layer 3 behind the question, and on the fighter's screen */
void MenuPlayTimeClear(void);

/* For MenuLoadColosseumMatch: what comes of the bet, the monster's tiles and colours, and the arena behind him. */
void MenuMonsterSend(void);
void MenuArenaBackdrop(void);

/* ==== between these files ==== */

extern MenuTexts shops_texts;           /* MenuTextHere(&shops_texts, SHOPS_TEXT_..., colour) */
extern MenuPictures shops_pictures;     /* lists: SHOPS_PICTURES_... */
/* A task with a list of these pictures, at a place in dots. */
MenuTask *shops_task_start(u8 group, MenuTaskRoutine *run, u16 list, s32 x, s32 y);

/* ---- the shop ---- */

enum { MOST_OF_ONE = 99, SHOP_CHARACTERS = 14, SHOP_MESSAGE_FRAMES = 32 };

typedef struct Shop {
    const ShopRecord *record;           /* $67 */
    u16 prices[SHOP_GOODS];             /* $7E9F09: here, of each of the goods */
    u8 goods_in_bag[SHOP_GOODS];        /* $7E9DC9 */
    u8 number;                          /* $28: how many to buy or to sell */
    u8 in_bag;                          /* $64: how many of the chosen thing are in the bag */
    u8 worn;                            /* $65: how many of it the characters wear */
    u8 owned, room;                     /* $69, $6A: both together, and how many more there may be */
    u8 line[SHOP_CHARACTERS];           /* $7E9E09: the characters under the goods */
    u8 line_length;
} Shop;
extern Shop shop;

/* What a thing would be for a character. */
typedef enum ShopSign { SIGN_NONE, SIGN_WEARS_IT, SIGN_BETTER, SIGN_WORSE, SIGN_SAME } ShopSign;

/* shop_screen.c */
Flow ShopBackToChoice(void);            /* the list goes, and a frame later the first choice is there */
void ShopChoiceTaken(void);
void ShopShowBagAgain(void);
void ShopTurnToNumber(void);
void ShopDrawScreen(void);
void ShopDrawHeading(void);
void ShopText(ShopsText text);          /* in the plain colour */
void ShopHeading(ShopsText text);       /* in that of headings */
void ShopShowFirstPage(void);           /* the windows of the first choice and the bag */
void ShopShowGoodsPage(void);           /* and of the goods */
void ShopBeginNumberPage(void);
void ShopLineSpacing(void);
void ShopWriteOwnedHeadings(void);

/* shop_open_buy.c */
void MenuShopLeave(void);
void MenuShopFlagsAmount(void);
void MenuShopTextOfOwned(void);

/* shop_buy.c */
void ShopBuyDo(void);
void ShopOpenBuying(void);
void ShopShowGoods(void);
void ShopTryToBuy(void);
void ShopCountRoom(void);

/* shop_hand.c */
void ShopChoiceHandLayout(void);
void ShopChoiceHandMove(void);
void ShopChoiceHandPlace(void);
void ShopGoodsHandLayout(void);
void ShopGoodsHandMove(void);
void ShopGoodsHandPlace(void);

/* shop_prices.c */
u16 ShopFindPrice(u8 item);             /* what it costs in this shop */
u32 ShopSumToPay(void);                 /* shop.number of the chosen goods */
u32 ShopSumToGet(void);                 /* and of the chosen thing in the bag */
void ShopShowSumToPay(void);
void ShopShowSumToGet(void);

/* shop_comparison.c */
ShopSign ShopSignFor(u8 place);         /* the chosen goods for the character at a place of the line */
bool ShopMayWear(u8 character);
void ShopCompareGoods(void);

/* shop_figures.c */
bool ShopInLine(unsigned record);       /* he is in the roster and no guest */
void ShopStartFigures(void);
void ShopStartSigns(void);

/* shop_goods.c */
void ShopDrawGoods(void);
void ShopShowItemToBuy(void);
void ShopShowItemToSell(void);
void ShopShowInBag(void);
void ShopShowWornToBuy(void);
u8 ShopChosenGoods(void);               /* the item under the hand among the goods */
u8 ShopChosenInBag(void);               /* and in the bag */
void ShopDrawItemName(MenuPlace place, u8 item);        /* the colosseum's too */

/* ---- the saved games ---- */

enum { NO_FIGURE = 0xFF };
/* $7EAA71: the figures of each saved game's party, by their pictures; NO_FIGURE for an empty place */
extern u8 saved_figures[SAVED_GAMES][MENU_MEMBERS];

void MenuSaveCursorMove(void);
void MenuLoadCursorMove(void);
void MenuSaveAskCursorMove(void);
void MenuSavedFiguresDraw(void);        /* for one frame; menu_saved_place is the one in its own colours */
void MenuSavedFiguresNote(u8 saved);    /* 0 to 2: of the game that is in `game` now, or none if it is not good */

/* ---- the name ---- */

extern u8 name_caret;                   /* $28: the letter that is next */

/* What a typed letter adds to a name, and how many it is (name_spelling.c); 0 for `typed` ends the last sound. `page`
   is where the page of name_letters that is shown begins. */
enum { NAME_SPELLED_MOST = 2 };
unsigned MenuNameSpell(char typed, unsigned page, u8 letters[NAME_SPELLED_MOST]);
bool MenuNameSpellDrop(void);           /* forgets a sound that is not a letter yet; false: there was none */
void MenuNamePortraitStart(void);
void MenuNameScreenDraw(void);
void MenuNameWrite(void);
void MenuNameLineEffects(void);
#if JP
extern s16 name_table_scroll;           /* $7E9BCD: how far the table of letters is scrolled down */
void MenuNameTableScroll(s16 scroll);
#endif

/* ---- the colosseum ---- */

void MenuColosseumMatch(void);          /* colosseum.rival, prize and prize_secret by the bet */
void MenuMonsterMap(void);              /* the monster's picture into layer 1 */

#endif
