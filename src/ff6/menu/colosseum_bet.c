/* The colosseum's first screen: which item is bet. */
#include "ff6.h"

enum { NO_ITEM = 0xFF, BUTTON_A = 0x80, BUTTON_B = 0x80, WHITE = 0x20, BLUE = 0x2C };
enum { STEP_FADE_OUT = 0, STEP_BET = 0x72, STEP_FIGHTER_OPEN = 0x75, MENU_OVER = 0xFF };

/* A text of this bank, by the writer that each version has for it. */
static void write_text(u16 text)
{
#if JP
    MenuFrameTilesOrText(text, false);
#else
    MenuTextHere(text);
#endif
}

/*
 * @routine C3:ACAA MenuStepBetOpen
 * WHAT IT DOES: The menu step that opens the colosseum's list of items to bet.
 * HOW: The item bet last time, still at $0205, goes back into the bag first. Then the list is readied
 * and drawn as the item screen's is, and the choosing step comes next.
 * WAITS: for the vertical blank, twice.
 * Entry: $0205 is the item to give back, or $FF. Exit: nothing.
 */
void MenuStepBetOpen(void)
{
    wr8(menu_operand, 0);
    MenuBagAdd(rd8(menu_answer));
    MenuItemListReady();
    MenuItemListPlace();
    MenuBetDraw();
    MenuWindowShading(0);
    MenuItemListTasks();
    MenuLetterColourSet();
    set8(menu_mode_flags, 0x01);
    MenuWaitVblank();
    wr8(menu_step_next, STEP_BET);
    wr8(menu_hands_shown, 2);
    MenuHandTaskStart();
    MenuScreenOn();
}

/*
 * @routine C3:ACDC MenuStepBet
 * WHAT IT DOES: The menu step in which the item to bet is chosen.
 * HOW: Nothing more is done in a frame in which the list turns a page. A on an item keeps it at $0205
 * and goes on to the choice of the fighter; on an empty line it only makes the wrong sound. B leaves
 * with $FF at $0205.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepBet(void)
{
    clear8(menu_mode_flags, 0x10);
    wr8(menu_list_kind, 0);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        return;
    }
    MenuItemListMove();
    MenuItemDescribe();
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        u16 place = rd8(menu_hand_number);
        u8 item = rd8(bag_items + place);

        if (item != NO_ITEM) {
            wr8(menu_answer, item);
            MenuSoundChosen();
            wr8(menu_step_next, STEP_FIGHTER_OPEN);
            wr8(menu_step, STEP_FADE_OUT);
            return;
        }
        MenuSoundWrong();
        MenuFlickerStart();
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        wr8(menu_answer, NO_ITEM);
        wr8(menu_step_next, MENU_OVER);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:AD27 MenuBetDraw
 * WHAT IT DOES: Draws the screen of the item to bet: four windows, the title, the question, the list
 * and the text about the item.
 * HOW: Windows on the second layer, texts on the first and third, each sent to video memory when it
 * is ready.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBetDraw(void)
{
    wr8(BG1SC, 0x01);
    MenuWindowHere(VER(0xAD8E, 0xB6FD));
    MenuWindowHere(VER(0xAD8A, 0xB6F9));
    MenuWindowHere(VER(0xAD92, 0xB701));
    MenuWindowHere(VER(0xAD96, 0xB705));
    MenuSendLayer2();
    MenuClearLayer3Second();
    MenuClearLayer3Third();
    MenuClearLayer3Fourth();
    MenuBetTitle();
    MenuBetQuestion();
    MenuOwnedLettersSend();
    MenuSendLayer3();
    MenuSendLayer3Third();
    MenuClearLayer1Second();
    MenuItemRowsAnew();
    MenuItemDescribe();
    MenuSendLayer1();
    MenuSendLayer1Second();
}

/*
 * @routine C3:AD6E MenuBetTitle
 * WHAT IT DOES: Writes the colosseum's name at the top.
 * HOW: Clears the tile map the text goes into, then writes in blue; white is set again after.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBetTitle(void)
{
    MenuClearLayer3();
    wr8(menu_text_attribute, BLUE);
    write_text(VER(0xAD9A, 0xB709));
    wr8(menu_text_attribute, WHITE);
}

/*
 * @routine C3:AD80 MenuBetQuestion
 * WHAT IT DOES: Writes the request to choose an item.
 * HOW: Lays out the tiles for the item's text first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBetQuestion(void)
{
    MenuItemDescriptionTiles();
    write_text(VER(0xADA6, 0xB711));
}
