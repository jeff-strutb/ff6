/* What the screen for naming a character shows: windows, letters, name, portrait and line effects. */
#include "ff6.h"

/*
 * @routine C3:66D8 MenuNamePortraitStart
 * WHAT IT DOES: Starts the portrait of the character being named, in the upper left corner.
 * HOW: The portrait task in group 3 with the first member's picture, 16 dots across and down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNamePortraitStart(void)
{
    enum { PICTURES = VER(0x0B8C, 0x0BF7) };
    u16 task = MenuTaskStart(3, at_MenuPortraitTask).x;

    wr16(menu_task_animation + task, PICTURES);
    wr16(menu_task_across + task, 16);
    wr16(menu_task_down + task, 16);
    wr8(menu_task_animation_bank + task, 0xC3);
    (void)MenuPicturesBegin(task);
}

/* Where the letters of the table come from and how many rows there are. */
static bool draw_letters(u16 place, u32 letters, u8 rows)
{
    wr16(menu_scratch_address_1, PTR(letters));
    wr8(menu_scratch_bank_1, BANK(letters));
    wr8(menu_scratch_entry, rows);
    return MenuNameLettersDraw(place);
}

/*
 * @routine C3:6705 MenuNameScreenDraw
 * WHAT IT DOES: Draws the screen for naming a character and sends it to video memory.
 * HOW: Four windows on layer 2 in the US version, three in the Japanese one; the table of letters
 * on layer 1, 7 rows, or 16 and 4 on the next screen; the name; in the US version a line that asks
 * for it. The screens of layer 1 are sent three times, overlapping.
 * WAITS: no; the screen is off.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuNameScreenDraw(void)
{
    enum { COLOUR_PLAIN = 0x20 };
    bool c;

    (void)MenuClearLayer2();
#if JP
    (void)MenuWindowHere(0x6E8C);
    (void)MenuWindowHere(0x6E90);
    (void)MenuWindowHere(0x6E94);
#else
    (void)MenuWindowHere(0x6765);
    (void)MenuWindowHere(0x6769);
    (void)MenuWindowHere(0x676D);
    (void)MenuWindowHere(0x6761);
#endif
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuClearLayer1Third();
    wr8(menu_text_attribute, COLOUR_PLAIN);
    c = draw_letters(VER(0x395B, 0x385B), 0xD8E8C8, VER(7, 16));
#if JP
    c = draw_letters(0x485B, 0xD8E968, 4);
    (void)MenuNameWrite(c);
#else
    (void)MenuNameWrite(c);
    (void)MenuTextHere(0x68E3);
#endif
    MenuSendLayer1();
    MenuSendLayer1Second();
    MenuSendLayer1Third();
    MenuClearLayer3();
    MenuSendLayer3();
}

/*
 * @routine C3:675B MenuNameWrite
 * WHAT IT DOES: Writes the name as it stands on the naming screen.
 * HOW: The common writer of names, at its place.
 * WAITS: no.
 * Entry: carry as the caller has it, the character's record at $67. Exit: carry as the text writer
 * leaves it.
 */
bool MenuNameWrite(bool c)
{
    return MenuNameDraw(VER(0x4229, 0x40E9), c).c;
}

/* One byte of the tile map that $EB points into. */
static void put_map_byte(u16 at, u8 v)
{
    wr8(rd24(menu_scratch_address_2) + at, v);
}

/*
 * @routine C3:67BF MenuNameLettersDraw
 * WHAT IT DOES: Draws the table of letters: rows of ten, with a gap after the fifth.
 * HOW: Two tiles to a letter, as in the Japanese text writer: codes from $53 have a blank above;
 * $49 to $52 are drawn as the kana $17 further on with the mark $52, $20 to $48 as the kana $40
 * further on with the mark $51; below $20 the mark stays as it was. The US version's letters are all
 * of the first kind.
 * WAITS: no.
 * Entry: X is the place in the map in bank $7E, the letters at $E7, the rows at $E5, the attribute at
 * $29. Exit: the carry of the last sum of places, which is clear.
 */
bool MenuNameLettersDraw(u16 x)
{
    enum { ACROSS = 10, GAP_AT = 6, MAP_LINE = 0x40 };
    enum { PLAIN = 0x53, HALF_VOICED = 0x49, VOICED = 0x20, BLANK = 0xFF };
    u16 letter_at;
    bool c;

    wr16(menu_scratch_address_2, x);
    wr8(menu_scratch_bank_2, 0x7E);
    letter_at = rd16(zero_word);
    do {
        u16 at;

        wr8(menu_scratch_row, ACROSS);
        at = rd16(zero_word);
        do {
            u8 letter = rd8(rd24(menu_scratch_address_1) + letter_at);
            u16 below;

            wr8(menu_scratch_byte_1, letter);
            if (letter >= PLAIN) {
                wr8(menu_scratch_byte_2, BLANK);
            } else if (letter >= HALF_VOICED) {
                wr8(menu_scratch_byte_2, 0x52);
                wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + 0x17));
            } else if (letter >= VOICED) {
                wr8(menu_scratch_byte_2, 0x51);
                wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + 0x40));
            }
            put_map_byte(at, rd8(menu_scratch_byte_2));
            put_map_byte((u16)(at + 1), rd8(menu_text_attribute));
            below = (u16)(at + MAP_LINE);
            put_map_byte(below, rd8(menu_scratch_byte_1));
            put_map_byte((u16)(below + 1), rd8(menu_text_attribute));
            at = (u16)(at + 4);
            letter_at++;
            if (rd8(menu_scratch_row) == GAP_AT) {
                at = (u16)(at + 2);
            }
        } while (dec8(menu_scratch_row) != 0);
        c = false;
        wr16(menu_scratch_address_2, add16(rd16(menu_scratch_address_2), 2 * MAP_LINE, &c));
    } while (dec8(menu_scratch_entry) != 0);
    return c;
}

/*
 * @routine C3:683C MenuNameLineEffects
 * WHAT IT DOES: Sets up the scrolling of layer 1 on the naming screen, line by line.
 * HOW: Channel 5 gives the scroll down from a list copied to $7E:9BC9, so that the Japanese version
 * can change it to turn pages; channel 6 gives the scroll across from a list in ROM. Bits 5 and 6 of
 * $43 ask for both.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameLineEffects(void)
{
    enum { TWICE_ONE_REGISTER = 0x02, SCROLL_ACROSS = 0x0D, SCROLL_DOWN = 0x0E, LIST_BYTES = 13 };
    enum { CHANNEL_5 = 0x20, CHANNEL_6 = 0x40 };
    u16 i = rd16(zero_word);

    do {
        wr8(menu_line_scroll_table + i, rd8(name_table_scroll_start + i));
        i++;
    } while (i != LIST_BYTES);
    wr8(DMAP5, TWICE_ONE_REGISTER);
    wr8(BBAD5, SCROLL_DOWN);
    wr16(A1T5L, PTR(menu_line_scroll_table));
    wr8(A1B5, 0x7E);
    wr8(DASB5, 0x7E);
    set8(menu_table_channels, CHANNEL_5);
    wr8(DMAP6, TWICE_ONE_REGISTER);
    wr8(BBAD6, SCROLL_ACROSS);
    wr16(A1T6L, VER(0x6889, 0x6FB0));
    wr8(A1B6, 0xC3);
    wr8(DASB6, 0xC3);
    set8(menu_table_channels, CHANNEL_6);
}
