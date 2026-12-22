/* The Japanese version's screen for naming a sword technique: what it shows, and its hand. */
#include "ff6.h"

#if JP
enum { WHITE = 0x20, HEADING = 0x30, NAME_LETTERS = 6, LETTER_TILE_WORDS = 0x20 };

/* One row of tiles for a strip of letters, every other tile, up to the place at $E7. */
static void strip_row(u16 from, u16 end, u16 first_tile)
{
    wr16(menu_scratch_address_1, end);
    wr16(menu_scratch_byte_1, first_tile);
    MenuTileRow(from);
}

/* The map that strips of letters are laid into. */
static void strip_map(void)
{
    enum { MAP_AT = 0x8049 };

    wr16(menu_scratch_address_2, MAP_AT);
    wr8(menu_scratch_bank_2, 0x7E);
}

/* The pen at the left end of the strip. */
static void pen_to_left(void)
{
    wr8(menu_letter_pen, 0);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
}

/*
 * @routine_jp C3:BF8A MenuSwordTextTiles
 * WHAT IT DOES: Lays out the tiles for the text about the technique.
 * HOW: Two rows of 21 tiles, upper halves of the letters above lower ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordTextTiles(void)
{
    strip_map();
    strip_row(0x0186, 0x01B0, 0x3680);
    strip_row(0x01C6, 0x01F0, 0x3681);
}

/*
 * @routine_jp C3:BFB3 MenuSwordTextDraw
 * WHAT IT DOES: Draws the text about the technique and sends it to video memory.
 * HOW: The texts are in bank $CF, their pointers at CF:FFAE. The text is read to $7E:9EC9, joined
 * letter by letter into the strip, and the strip sent to $7400 at once. The order for it is then
 * taken back.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: nothing.
 */
void MenuSwordTextDraw(void)
{
    enum { STRIP_BYTES = 0x280, POINTERS_AT = 0xFFAE, TEXTS_AT = 0xFD00, TEXT_BANK = 0xCF };
    u16 at;
    u8 letter;

    wr16(menu_scratch_word_2, STRIP_BYTES);
    MenuLetterStripClear();
    wr16(menu_scratch_address_1, POINTERS_AT);
    wr16(menu_scratch_address_2, TEXTS_AT);
    wr8(menu_scratch_bank_1, TEXT_BANK);
    wr8(menu_scratch_bank_2, TEXT_BANK);
    wr16(WMADDL, PTR(menu_letter_text));
    MenuExplainNumber(rd8(menu_operand));
    pen_to_left();
    at = rd16(zero_word);
    while ((letter = rd8(menu_letter_text + at)) != 0) {
        struct r_a8_x16 read = MenuLetterFind(letter, at);

        MenuLetterJoin(read.a);
        at = (u16)(read.x + 1);
    }
    wr16(menu_send_second_to, 0x7400);
    wr16(menu_send_second_from, PTR(menu_letter_strip));
    wr16(menu_send_second_size, 0x700);
    MenuSendVideoSecond();
    wr8(menu_send_second_to, 0);
    wr8(menu_send_second_to + 1, 0);
}

/*
 * @routine_jp C3:C00A MenuSwordNameTiles
 * WHAT IT DOES: Lays out the tiles for the technique's name.
 * HOW: Two rows of nine tiles, upper halves of the letters above lower ones.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameTiles(void)
{
    strip_map();
    strip_row(0x009E, 0x00B0, 0x3600);
    strip_row(0x00DE, 0x00F0, 0x3601);
}

/*
 * @routine_jp C3:C033 MenuSwordNameDraw
 * WHAT IT DOES: Draws the technique's name and asks the vertical blank to send it.
 * HOW: Its six letters are joined into a clean strip, which goes to $7000. The letters are those of
 * the font's third extra set.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: carry as the last letter leaves it.
 */
bool MenuSwordNameDraw(void)
{
    enum { STRIP_BYTES = 0x120, LETTER_SET = 0x3F40 };
    bool passed;
    u16 at;

    wr16(menu_scratch_word_2, STRIP_BYTES);
    MenuLetterStripClear();
    pen_to_left();
    wr8(menu_scratch_word_1, NAME_LETTERS);
    at = MenuSwordNameOffset().x;
    do {
        u8 letter = rd8(sword_technique_names + at);

        wr16(menu_scratch_address_2, LETTER_SET);
        passed = MenuLetterJoin(letter);
        at++;
    } while (dec8(menu_scratch_word_1) != 0);
    wr16(menu_send_second_to, 0x7000);
    wr16(menu_send_second_from, PTR(menu_letter_strip));
    wr16(menu_send_second_size, STRIP_BYTES);
    clear8(menu_mode_flags, 0x01);
    return passed;
}

/*
 * @routine_jp C3:C06E MenuSwordNameOffset
 * WHAT IT DOES: Works out where the technique's name begins among the names.
 * HOW: Six bytes each: four times the number and twice the number.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: A and X are the offset.
 */
struct r_a16_x16 MenuSwordNameOffset(void)
{
    u8 offset;

    wr8(menu_scratch_byte_1, (u8)(rd8(menu_operand) << 2));
    offset = (u8)(rd8(menu_operand) << 1);
    offset = (u8)(offset + rd8(menu_scratch_byte_1));
    return (struct r_a16_x16){ offset, offset };
}

/*
 * @routine_jp C3:C07F MenuSwordNameHandData
 * WHAT IT DOES: Gives the hand the layout of the name's six places.
 * HOW: Points at the five bytes in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameHandData(void)
{
    MenuHandLayoutHere(0xC08E);
}

/*
 * @routine_jp C3:C085 MenuSwordNameHandMove
 * WHAT IT DOES: Moves the hand along the name by the buttons and puts it in its place.
 * HOW: The move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameHandMove(void)
{
    MenuHandMove();
    MenuSwordNameHandPlace();
}

/*
 * @routine_jp C3:C088 MenuSwordNameHandPlace
 * WHAT IT DOES: Puts the hand on its place in the name.
 * HOW: Points at the six places in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameHandPlace(void)
{
    MenuHandPlaceAcrossFirst(0xC093);
}

/*
 * @routine_jp C3:C09F MenuSwordLetterHandData
 * WHAT IT DOES: Gives the hand the layout of the letters: seven across, eight down.
 * HOW: Points at the five bytes in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordLetterHandData(void)
{
    MenuHandLayoutHere(0xC0AE);
}

/*
 * @routine_jp C3:C0A5 MenuSwordLetterHandMove
 * WHAT IT DOES: Moves the hand among the letters by the buttons and puts it in its place.
 * HOW: The move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordLetterHandMove(void)
{
    MenuHandMove();
    MenuSwordLetterHandPlace();
}

/*
 * @routine_jp C3:C0A8 MenuSwordLetterHandPlace
 * WHAT IT DOES: Puts the hand beside its letter.
 * HOW: Points at the 56 places in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordLetterHandPlace(void)
{
    MenuHandPlaceAcrossFirst(0xC0B3);
}

/*
 * @routine_jp C3:C123 MenuSwordNameScreenDraw
 * WHAT IT DOES: Draws the whole naming screen.
 * HOW: Three windows; the heading and the technique's number on the first layer; on the third the
 * letters, both halves, 16 rows of seven from a table of places and first tiles, then the text and
 * the name.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: nothing.
 */
void MenuSwordNameScreenDraw(void)
{
    enum { TABLE_BYTES = 0x40, MAP_AT = 0x7849 };
    u16 at;

    MenuWindowHere(0xC238);
    MenuWindowHere(0xC23C);
    MenuWindowHere(0xC240);
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuSwordGaugeDraw();
    MenuSwordNumberDraw();
    MenuSendLayer1();
    MenuClearLayer3();
    MenuClearLayer3Second();
    wr8(menu_text_attribute, WHITE);
    wr16(menu_scratch_address_2, MAP_AT);
    wr8(menu_scratch_bank_2, 0x7E);
    at = rd16(zero_word);
    do {
        u16 place = rd16(technique_letter_rows + at);
        u16 first_tile;

        at = (u16)(at + 2);
        first_tile = rd16(technique_letter_rows + at);
        at = (u16)(at + 2);
        MenuSwordLetterRow(first_tile, place);
    } while (at != TABLE_BYTES);
    MenuSwordLettersSend();
    MenuSwordTextTiles();
    MenuSwordTextDraw();
    MenuSwordNameTiles();
    (void)MenuSwordNameDraw();
    MenuSendLayer3();
}

/*
 * @routine_jp C3:C1CA MenuSwordNumberDraw
 * WHAT IT DOES: Writes the heading and the technique's number, 1 to 8.
 * HOW: The number is a text of one digit built at $F7: its place, the digit, and a 0.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: nothing.
 */
void MenuSwordNumberDraw(void)
{
    enum { HEADING_AT = 0xC251, DIGIT_0 = 0x53, NUMBER_AT = 0x38DD };
    u8 digit;

    wr8(menu_text_attribute, WHITE);
    MenuFrameTilesOrText(HEADING_AT, false);
    digit = (u8)(rd8(menu_operand) + 1);
    wr8(menu_digits + 2, (u8)(digit + DIGIT_0));
    wr8(menu_digits + 3, 0);
    wr16(menu_digits, NUMBER_AT);
    wr16(menu_scratch_address_1, PTR(menu_digits));
    wr8(menu_scratch_bank_1, 0);
    MenuText();
}

/*
 * @routine_jp C3:C1F2 MenuSwordGaugeDraw
 * WHAT IT DOES: Draws the gauge of the sword techniques, filled as far as the one that is named.
 * HOW: The empty gauge is a text in this bank. As many filled pieces as the technique's number, 0 for
 * the first, are written over it from a second text built at $7E:9E89.
 * WAITS: no.
 * Entry: $0201 is the technique. Exit: nothing.
 */
void MenuSwordGaugeDraw(void)
{
    enum { EMPTY_GAUGE = 0xC244, FILLED_AT = 0x3911 };
    u16 left, at;

    wr8(menu_text_attribute, HEADING);
    MenuTextHere(EMPTY_GAUGE);
    left = rd8(menu_operand);
    if (left == 0) {
        return;
    }
    wr16(menu_built_text, FILLED_AT);
    wr16(WMADDL, PTR(menu_built_text + 2));
    at = rd16(zero_word);
    do {
        wr8(WMDATA, rd8(technique_gauge_pieces + at));
        at++;
        left--;
    } while (left != 0);
    wr8(WMDATA, 0);
    wr16(menu_scratch_address_1, PTR(menu_built_text));
    wr8(menu_scratch_bank_1, BANK(menu_built_text));
    MenuText();
}

/*
 * @routine_jp C3:C25A MenuSwordLetterRow
 * WHAT IT DOES: Lays out the tiles for one row of seven letters.
 * HOW: Each letter has four tiles of its own and is four tiles of the map from the next.
 * WAITS: no.
 * Entry: X is the first tile, Y the place in the map at $EB. Exit: nothing.
 */
void MenuSwordLetterRow(u16 first_tile, u16 place)
{
    wr8(menu_scratch_byte_3, 7);
    do {
        MenuSwordLetterTiles(first_tile, place);
        first_tile = (u16)(first_tile + 4);
        place = (u16)(place + 8);
    } while (dec8(menu_scratch_byte_3) != 0);
}

/*
 * @routine_jp C3:C27C MenuSwordLetterTiles
 * WHAT IT DOES: Lays out the four tiles of one letter.
 * HOW: The tiles run down the left side and then the right, so the upper row is the first and the
 * third, the lower the second and the fourth.
 * WAITS: no.
 * Entry: X is the first tile, Y the place in the map at $EB. Exit: nothing.
 */
void MenuSwordLetterTiles(u16 first_tile, u16 place)
{
    enum { MAP_ROW = 0x40 };
    u16 tile;

    wr16(menu_scratch_byte_1, first_tile);
    tile = rd16(menu_scratch_byte_1);
    wr16(rd24(menu_scratch_address_2) + place, tile);
    inc16(menu_scratch_byte_1);
    inc16(menu_scratch_byte_1);
    tile = rd16(menu_scratch_byte_1);
    wr16(rd24(menu_scratch_address_2) + (u16)(place + 2), tile);
    dec16(menu_scratch_byte_1);
    place = (u16)(place + MAP_ROW);
    tile = rd16(menu_scratch_byte_1);
    wr16(rd24(menu_scratch_address_2) + place, tile);
    inc16(menu_scratch_byte_1);
    inc16(menu_scratch_byte_1);
    tile = rd16(menu_scratch_byte_1);
    wr16(rd24(menu_scratch_address_2) + (u16)(place + 2), tile);
}

/*
 * @routine_jp C3:C2A5 MenuSwordLettersSend
 * WHAT IT DOES: Draws all 112 letters that can be chosen into video memory.
 * HOW: One after the other in a clean strip, each sent at once, $20 words further on from $6000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordLettersSend(void)
{
    enum { LETTERS_TO = 0x6000, LETTERS = 0x70 };

    wr8(menu_scratch_byte_5, 0);
    wr16(menu_scratch_word_1, LETTERS_TO);
    do {
        MenuSwordLetterDraw();
        MenuSmallTextSendNow(rd16(menu_scratch_word_1));
        wr16(menu_scratch_word_1, (u16)(rd16(menu_scratch_word_1) + LETTER_TILE_WORDS));
        inc8(menu_scratch_byte_5);
    } while (rd8(menu_scratch_byte_5) != LETTERS);
    wr8(menu_send_second_to, 0);
    wr8(menu_send_second_to + 1, 0);
}

/*
 * @routine_jp C3:C2DE MenuSwordLetterDraw
 * WHAT IT DOES: Draws one of the letters that can be chosen into a clean strip.
 * HOW: Sets the strip's size, two columns of tiles, and runs on into the drawing.
 * WAITS: no.
 * Entry: $E4 is the letter, 0 to 111. Exit: nothing.
 */
void MenuSwordLetterDraw(void)
{
    wr16(menu_scratch_word_2, 0x40);
    MenuStepShopOpen();
}

/*
 * @routine_jp C3:C2F9 MenuSwordPlaceMark
 * WHAT IT DOES: Leaves a second hand on the place of the name that is being changed.
 * HOW: Starts its task, in the second group, where the hand is.
 * WAITS: no.
 * Entry: $55 and $57 are the hand's place. Exit: nothing.
 */
void MenuSwordPlaceMark(void)
{
    enum { TASK_GROUP = 2 };
    u16 task = MenuTaskStart(TASK_GROUP, at_MenuSwordPlaceMarkTask).x;

    wr16(menu_task_across + task, rd16(menu_hand_place_x));
    wr16(menu_task_down + task, rd16(menu_hand_place_y));
}

/*
 * @routine_jp C3:C312 MenuSwordPlaceMarkTask
 * WHAT IT DOES: The task that shows the second hand on the name.
 * HOW: Two states: begin, then draw.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false ends the task, true keeps it.
 */
bool MenuSwordPlaceMarkTask(u16 state)
{
    return MenuSwordPlaceMarkStateTable(state);
}

/*
 * @routine_jp C3:C31A MenuSwordPlaceMarkBegin
 * WHAT IT DOES: Sets the second hand's pictures and draws it for the first time.
 * HOW: Sets bit 0 of $46, which keeps it alive; its list of pictures is at C3:C34E. Moves on to state 1.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: false ends the task, true keeps it.
 */
bool MenuSwordPlaceMarkBegin(void)
{
    enum { PICTURES_AT = 0xC34E };
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, 0x01);
    wr16(menu_task_animation + task, PICTURES_AT);
    wr8(menu_task_animation_bank + task, 0xC3);
    MenuPicturesBegin(task);
    inc8(menu_task_state + task);
    return MenuSwordPlaceMarkDraw();
}

/*
 * @routine_jp C3:C335 MenuSwordPlaceMarkDraw
 * WHAT IT DOES: Draws the second hand while bit 0 of $46 is set.
 * HOW: When the bit is clear nothing is drawn and the task ends.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: false ends the task, true keeps it.
 */
bool MenuSwordPlaceMarkDraw(void)
{
    if ((rd8(menu_hands_shown) & 0x01) == 0) {
        return false;
    }
    (void)rd16(menu_task_slot);
    MenuTaskDraw();
    return true;
}

/*
 * @routine_jp C3:C357 MenuSwordHalfMarkTask
 * WHAT IT DOES: The task of the blinking mark that shows which half of the letters is there.
 * HOW: Two states: begin, then draw.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool MenuSwordHalfMarkTask(u16 state)
{
    return MenuSwordHalfMarkStateTable(state, state);
}

/*
 * @routine_jp C3:C35F MenuSwordHalfMarkBegin
 * WHAT IT DOES: Sets the mark's pictures and place, and draws it for the first time.
 * HOW: It stands at 120 across and 72 down. Moves on to the second state.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuSwordHalfMarkBegin(void)
{
    enum { PICTURES_AT = 0xC3A3, PICTURES_BANK = 0xC3 };
    u16 task = rd16(menu_task_slot);
    u16 drawn;

    wr16(menu_task_animation + task, PICTURES_AT);
    wr16(menu_task_across + task, 120);
    wr16(menu_task_down + task, 72);
    wr8(menu_task_animation_bank + task, PICTURES_BANK);
    inc8(menu_task_state + task);
    drawn = MenuPicturesBegin(task);
    return MenuSwordHalfMarkDraw(drawn);
}

/*
 * @routine_jp C3:C382 MenuSwordHalfMarkDraw
 * WHAT IT DOES: Draws the blinking mark that shows which half of the letters is there.
 * HOW: One of two lists of pictures, by whether the half's first letter at $4A is 0. For the second half
 * only the low byte of the index is set, so that A's high byte is part of it; it is 0 as long as the
 * callers leave it so.
 * WAITS: no.
 * Entry: $2D is the task's slot; A's high byte. Exit: true: the task goes on.
 */
bool MenuSwordHalfMarkDraw(u16 a)
{
    enum { SECOND_LIST = 2 };
    u16 task = rd16(menu_task_slot);
    u16 list = 0;

    if (rd8(menu_list_first_row) != 0) {
        list = W(HI(a), SECOND_LIST);
    }
    wr16(menu_task_animation + task, rd16(technique_page_mark_lists + list));
    MenuTaskDraw();
    return true;
}
#endif
