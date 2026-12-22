/* The colosseum's second screen: the opponent, the prize, and who of the party fights. */
#include "ff6.h"

/*
 * $0205 is the item bet, $0206 the monster, $0207 the prize, $0208 the fighter and $0209 whether the
 * prize stays unknown. $0201 is set when the opponent is no monster but Shadow. $69 holds the party's
 * four character numbers and $6D the addresses of their records.
 */
enum { BUTTON_A = 0x80, WHITE = 0x20 };
enum { STEP_FADE_OUT = 0, STEP_FADE_IN = 1, STEP_FIGHTER = 0x76, MENU_OVER = 0xFF };
enum { TASK_GROUP_1 = 1, TASK_GROUP_2 = 2, SPRITE_LIST_BANK = 0xD8 };
enum { ACTOR_SHADOW = 3, FIGURE_IMP = 0x0F, STATUS_IMP = 0x20 };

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
 * @routine C3:ADB7 MenuStepFighterOpen
 * WHAT IT DOES: The menu step that opens the screen on which the colosseum's fighter is chosen.
 * HOW: Readies the party's records, colours and pictures (which draws the monster too), starts the
 * hand, the task of the sign between the two names and the one that shows the fighter, draws the
 * screen, and sets the fade in with the choosing step after it.
 * WAITS: for the vertical blank, once.
 * Entry: $0205 is the item bet. Exit: nothing.
 */
void MenuStepFighterOpen(void)
{
    MenuScreenOff();
    wr8(menu_table_channels, 0);
    MenuWindowDesignSet();
    MenuListParty();
    MenuWindowShading(2);
    MenuWindowMaskStart();
    MenuLoadColosseumMatch();
    wr8(menu_hands_shown, 2);
    MenuFighterHandData();
    MenuFighterHandPlace();
    MenuHandTaskStart();
    MenuVersusStart();
    MenuSaveAskScrollRows();
    MenuFighterDraw();
    set8(menu_mode_flags, 0x01);
    MenuLetterColourSet();
    MenuTaskStart(TASK_GROUP_1, at_MenuFighterShowTask);
    wr8(menu_step_next, STEP_FIGHTER);
    wr8(menu_step, STEP_FADE_IN);
    MenuClearScroll();
    MenuAskLayer1();
    MenuScreenOn();
    MenuAskLayer3();
}

/*
 * @routine C3:AE07 MenuVersusStart
 * WHAT IT DOES: Starts the task that shows the sign between the opponent and the fighter.
 * HOW: The task is MenuVersusTask, in the first group.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuVersusStart(void)
{
    MenuTaskStart(TASK_GROUP_1, at_MenuVersusTask);
}

/*
 * @routine C3:AE0F MenuStepFighter
 * WHAT IT DOES: The menu step in which the colosseum's fighter is chosen.
 * HOW: Moves the hand. A on a character keeps his number at $0208 and closes the menu; on an empty
 * place it makes the wrong sound.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepFighter(void)
{
    struct r_a16_n member;

    MenuAskLayer3();
    MenuFighterHandMove();
    if ((rd8(menu_buttons_new) & BUTTON_A) == 0) {
        return;
    }
    member = MenuFighterUnderHand();
    if (member.n) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    wr8(colosseum_fighter, LO(member.a));
    MenuSoundChosen();
    wr8(menu_step_next, MENU_OVER);
    wr8(menu_step, STEP_FADE_OUT);
}

/*
 * @routine C3:AE34 MenuFighterDraw
 * WHAT IT DOES: Draws the screen on which the colosseum's fighter is chosen.
 * HOW: Three windows, the four members, the request to choose, the opponent's name, the item bet and
 * the prize. Clears one tile of video memory at $5000 for the blanks around the monster. Then either
 * the tiles of the monster or, in his place, Shadow.
 * WAITS: for a horizontal blank before each item's name.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterDraw(void)
{
    wr8(BG1SC, 0x01);
    MenuWindowHere(VER(0xB33F, 0xBCAC));
    MenuWindowHere(VER(0xB343, 0xBCB0));
    MenuWindowHere(VER(0xB347, 0xBCB4));
    MenuSendLayer2();
    MenuClearLayer3();
    wr8(menu_text_attribute, WHITE);
    MenuFighterFirst();
    MenuFighterSecond();
    MenuFighterThird();
    MenuFighterFourth();
    write_text(VER(0xB40F, 0xBD7C));
    MenuOpponentName();
    MenuBetName();
    MenuPrizeName();
    MenuSendLayer3();
    wr16(VMADDL, 0x5000);
    MenuTileEmpty();
    MenuClearLayer1();
    MenuShadowOpponent();
    if (rd8(menu_operand) == 0) {
        MenuMonsterMap();
    } else {
        MenuShadowShow();
    }
    MenuSendLayer1();
}

/*
 * @routine C3:AE93 MenuShadowOpponent
 * WHAT IT DOES: Decides whether Shadow is the opponent.
 * HOW: He is if item $29 is bet and bit 7 of the event flags at $1EBD is set; then $0201 becomes 1.
 * WAITS: no.
 * Entry: $0205 is the item bet. Exit: nothing.
 */
void MenuShadowOpponent(void)
{
    enum { SHADOWS_ITEM = 0x29, FLAG_SHADOW_COMES = 0x80 };

    if (rd8(menu_answer) == SHADOWS_ITEM && (rd8(rare_items_held + 3) & FLAG_SHADOW_COMES) != 0) {
        wr8(menu_operand, 1);
    }
}

/*
 * @routine C3:AEA7 MenuShadowShow
 * WHAT IT DOES: Shows Shadow as the opponent: his name and his figure.
 * HOW: Starts the task that draws a character's figure in state 1, sets bit 1 of the slot's $364A,
 * and gives it the pictures of figure 3 at X $38, Y $68.
 * WAITS: no; but see the search for his record.
 * Entry: nothing. Exit: carry as the figure's routine leaves it.
 */
bool MenuShadowShow(void)
{
    bool carry;
    u16 task;

    MenuShadowName();
    set8(ending_names_end, 0x02);
    task = MenuTaskStart(TASK_GROUP_2, at_MenuFigureUpperTask).x;
    wr8(menu_task_state + task, 1);
    set8(menu_task_look + task, 0x02);
    wr8(menu_scratch_byte_2, 0x38);
    wr8(menu_scratch_byte_3, 0x68);
    carry = MenuFigurePictures(ACTOR_SHADOW, task);
    MenuFigurePlace(task);
    return carry;
}

/*
 * @routine C3:AED9 MenuShadowName
 * WHAT IT DOES: Finds Shadow's record and writes his name.
 * HOW: Looks through the 16 records for actor 3 and leaves the record's address at $67.
 * WAITS: no; but if no record is his the original stops there for good in a loop.
 * Entry: nothing. Exit: nothing.
 */
void MenuShadowName(void)
{
    enum { TABLE_BYTES = 0x20, NAME_AT = 0x7C11 };
    u16 entry = 0;
    u16 record;

    for (;;) {
        wr16(menu_scratch_address_1, entry);
        record = rd16(character_record_addresses + entry);
        if (rd8(zero_word + record) == ACTOR_SHADOW) {
            break;
        }
        entry = (u16)(rd16(menu_scratch_address_1) + 2);
        if (entry == TABLE_BYTES) {
            for (;;) {
            }
        }
    }
    wr16(menu_member_record, record);
    MenuNameDraw(NAME_AT, true);
}

/* One of the four members at the bottom: his name and his figure. An empty place shows nothing. */
static void show_member(u32 record_at, u32 number_at, u16 name_at, u8 figure_x)
{
    enum { FIGURE_Y = 0xA8 };
    u16 record = rd16(record_at);
    struct r_a16_y16 task;

    if (record == 0) {
        return;
    }
    wr16(menu_member_record, record);
    task = MenuFighterNameAndTask(name_at);
    wr8(menu_scratch_byte_2, figure_x);
    wr8(menu_scratch_byte_3, FIGURE_Y);
    MenuFighterFigure(W(HI(task.a), rd8(number_at)), task.y);
}

/*
 * @routine C3:B17D MenuFighterFirst
 * WHAT IT DOES: Shows the party's first member on the colosseum's screen.
 * HOW: Name and figure, the figure at X $20.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterFirst(void)
{
    show_member(menu_member_records, menu_party_members, 0x7E4F, 0x20);
}

/*
 * @routine C3:B197 MenuFighterSecond
 * WHAT IT DOES: Shows the party's second member on the colosseum's screen.
 * HOW: Name and figure, the figure at X $58.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterSecond(void)
{
    show_member(menu_member_records + 2, menu_party_members + 1, 0x7E5D, 0x58);
}

/*
 * @routine C3:B1B1 MenuFighterThird
 * WHAT IT DOES: Shows the party's third member on the colosseum's screen.
 * HOW: Name and figure, the figure at X $90.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterThird(void)
{
    show_member(menu_member_records + 4, menu_party_members + 2, 0x7E6B, 0x90);
}

/*
 * @routine C3:B1CB MenuFighterFourth
 * WHAT IT DOES: Shows the party's fourth member on the colosseum's screen.
 * HOW: Name and figure, the figure at X $C8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterFourth(void)
{
    show_member(menu_member_records + 6, menu_party_members + 3, 0x7E79, 0xC8);
}

/*
 * @routine C3:B1E5 MenuFighterNameAndTask
 * WHAT IT DOES: Writes a member's name and starts the task that will draw his figure.
 * HOW: The task goes into the second group.
 * WAITS: no.
 * Entry: Y is the name's place in the tile map, $67 the member's record. Exit: A 0, Y the task's slot.
 */
struct r_a16_y16 MenuFighterNameAndTask(u16 name_at)
{
    u16 task;

    MenuNameDraw(name_at, false);
    task = MenuTaskStart(TASK_GROUP_2, at_MenuFigureUpperTask).x;
    return (struct r_a16_y16){ 0, task };
}

/*
 * @routine C3:B1F3 MenuFighterFigure
 * WHAT IT DOES: Gives a task the pictures and the place of a character's figure.
 * HOW: The figure is the one named by the second byte of his record, or an imp if he is one.
 * WAITS: no.
 * Entry: A is the character, Y the task's slot, $E1 and $E2 the place. Exit: nothing.
 */
void MenuFighterFigure(u16 member, u16 task)
{
    u16 entry = W(HI(member), LO(member) << 1);
    u16 record = rd16(character_record_addresses + entry);
    u8 figure;

    if ((rd8(menu_send_first_to + record) & STATUS_IMP) != 0) {
        figure = FIGURE_IMP;
    } else {
        figure = rd8(zero_word + 1 + record);
    }
    MenuFigurePictures(figure, task);
    MenuFigurePlace(task);
}

/*
 * @routine C3:B211 MenuFigurePlace
 * WHAT IT DOES: Puts a task's figure in its place.
 * HOW: Sets the bank of its pictures and its X and Y, whose high bytes become 0. The original comes
 * here with the data bank on work RAM and sets it back to 0.
 * WAITS: no.
 * Entry: Y is the task's slot, $E1 is X and $E2 is Y. Exit: nothing.
 */
void MenuFigurePlace(u16 task)
{
    wr8(menu_task_animation_bank + task, SPRITE_LIST_BANK);
    wr8(menu_task_across + task, rd8(menu_scratch_byte_2));
    wr8(menu_task_down + task, rd8(menu_scratch_byte_3));
    wr8(menu_task_across + 1 + task, 0);
    wr8(menu_task_down + 1 + task, 0);
}

/*
 * @routine C3:B22C MenuColosseumMatch
 * WHAT IT DOES: Looks up what betting an item leads to: the monster, the prize, and whether the prize
 * is kept secret.
 * HOW: Four bytes for each item in ROM, the second of which is not used here.
 * WAITS: no.
 * Entry: $0205 is the item. Exit: $0206, $0207 and $0209.
 */
void MenuColosseumMatch(void)
{
    u16 match = (u16)(rd8(menu_answer) << 2);

    wr8(menu_next_operand, rd8(colosseum_matches + match));
    wr8(colosseum_prize, rd8(colosseum_matches + 2 + match));
    wr8(colosseum_prize_secret, rd8(colosseum_matches + 3 + match));
}

/*
 * @routine C3:B24D MenuBetName
 * WHAT IT DOES: Writes the name of the item bet.
 * HOW: At the right, by the shared writer of names.
 * WAITS: for a horizontal blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuBetName(void)
{
    MenuColosseumItemName(rd8(menu_answer), VER(0x792B, 0x78EF));
}

/*
 * @routine C3:B255 MenuPrizeName
 * WHAT IT DOES: Writes the name of the prize, or question marks if it is secret.
 * HOW: $0209 says which; the name goes to the left.
 * WAITS: for a horizontal blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuPrizeName(void)
{
    if (rd8(colosseum_prize_secret) != 0) {
        MenuPrizeSecret();
        return;
    }
    MenuColosseumItemName(rd8(colosseum_prize), VER(0x790D, 0x78D1));
}

/*
 * @routine C3:B263 MenuColosseumItemName
 * WHAT IT DOES: Writes an item's name on the colosseum's screen.
 * HOW: Builds the text at $7E:9E89: the place, the name, and a 0 at $9E98 that ends it; then draws it.
 * WAITS: for a horizontal blank, as the name's address comes from the screen's multiplier.
 * Entry: A is the item, X the place in the tile map. Exit: nothing.
 */
void MenuColosseumItemName(u8 item, u16 name_at)
{
    enum { IN_HBLANK = 0x40 };

    wr16(WMADDL, PTR(menu_built_text + 2));
    wr16(menu_built_text, name_at);
    while ((rd8(HVBJOY) & IN_HBLANK) == 0) {
    }
    MenuItemNameLetters(item);
    wr8(menu_built_text + VER(15, 11), 0);
    MenuBuiltText(false);
}

/*
 * @routine C3:B286 MenuPrizeSecret
 * WHAT IT DOES: Writes question marks in place of the prize's name.
 * HOW: A text in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPrizeSecret(void)
{
    MenuTextHere(VER(0xB427, 0xBD8E));
}

/*
 * @routine C3:B28D MenuOpponentName
 * WHAT IT DOES: Writes the monster's name.
 * HOW: Puts its place before the text at $7E:9E89, chooses the monsters' list of names, takes the
 * name of the monster at $0206 and draws it.
 * WAITS: for a horizontal blank, inside the taking of the name.
 * Entry: nothing. Exit: nothing.
 */
void MenuOpponentName(void)
{
    wr16(menu_built_text, VER(0x7C4F, 0x7C11));
    MenuMonsterNames();
    MenuBuildName(rd8(menu_next_operand));
    MenuBuiltText(false);
}

/*
 * @routine C3:B2A5 MenuFighterShowTask
 * WHAT IT DOES: The task that shows the character under the hand, name and figure, opposite the
 * monster.
 * HOW: Each frame it writes the name and starts a task in state 1 for the figure, at X $B8, Y $68; on
 * an empty place it writes blanks. The task never ends itself.
 * WAITS: no.
 * Entry: $4B is the hand's place. Exit: true, which keeps the task.
 */
bool MenuFighterShowTask(void)
{
    u16 entry = (u8)(rd8(menu_hand_number) << 1);
    u16 record = rd16(DP(menu_member_records, entry));
    u16 task;

    if (record == 0) {
        MenuFighterNoName();
        return true;
    }
    wr16(menu_member_record, record);
    MenuNameDraw(VER(0x7C75, 0x7C35), false);
    set8(ending_names_end, 0x02);
    task = MenuTaskStart(TASK_GROUP_2, at_MenuFigureGroupTask).x;
    wr8(menu_task_state + task, 1);
    wr8(menu_scratch_byte_2, 0xB8);
    wr8(menu_scratch_byte_3, 0x68);
    MenuFighterFigure(MenuFighterUnderHand().a, task);
    return true;
}

/*
 * @routine C3:B2E5 MenuFighterNoName
 * WHAT IT DOES: Writes blanks where the fighter's name stands.
 * HOW: A text in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterNoName(void)
{
    write_text(VER(0xB406, 0xBD73));
}

/*
 * @routine C3:B2EC MenuFighterUnderHand
 * WHAT IT DOES: Reads the number of the character under the hand.
 * HOW: From the four at $69; an empty place holds $FF.
 * WAITS: no.
 * Entry: $4B is the hand's place. Exit: A is the character, negative if there is none.
 */
struct r_a16_n MenuFighterUnderHand(void)
{
    u16 place = rd8(menu_hand_number);
    u8 member = rd8(DP(menu_party_members, place));

    return (struct r_a16_n){ member, (member & 0x80) != 0 };
}

/*
 * @routine C3:B2F3 MenuVersusTask
 * WHAT IT DOES: The task that shows the sign between the opponent and the fighter.
 * HOW: Two states: begin, then draw.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool MenuVersusTask(u16 state)
{
    return MenuVersusStateTable(state);
}

/*
 * @routine C3:B2FB MenuVersusBegin
 * WHAT IT DOES: Sets the sign's pictures and place, and draws it for the first time.
 * HOW: The list of pictures is in bank $D8; the place is X $70, Y $60. Moves on to state 1.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuVersusBegin(void)
{
    u16 task = rd16(menu_task_slot);

    wr16(menu_task_animation + task, VER(0xEC87, 0xED11));
    wr16(menu_task_across + task, 0x70);
    wr16(menu_task_down + task, 0x60);
    inc8(menu_task_state + task);
    wr8(menu_task_animation_bank + task, SPRITE_LIST_BANK);
    MenuPicturesBegin(task);
    return MenuVersusDraw();
}

/*
 * @routine C3:B31E MenuVersusDraw
 * WHAT IT DOES: Draws the sign between the opponent and the fighter.
 * HOW: The shared drawing of a task.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuVersusDraw(void)
{
    MenuTaskDraw();
    return true;
}

/*
 * @routine C3:B323 MenuFighterHandData
 * WHAT IT DOES: Gives the hand the layout of the fighter screen: four places in a row.
 * HOW: Points at the five bytes in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterHandData(void)
{
    MenuHandLayoutHere(VER(0xB332, 0xBC9F));
}

/*
 * @routine C3:B329 MenuFighterHandMove
 * WHAT IT DOES: Moves the hand on the fighter screen by the buttons and puts it in its place.
 * HOW: The move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterHandMove(void)
{
    MenuHandMove();
    MenuFighterHandPlace();
}

/*
 * @routine C3:B32C MenuFighterHandPlace
 * WHAT IT DOES: Puts the hand beside the member it is on.
 * HOW: Points at the four places in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFighterHandPlace(void)
{
    MenuHandPlaceAcrossFirst(VER(0xB337, 0xBCA4));
}
