/* Letters and window frames written into the menu's tile maps in work RAM. */
#include "ff6.h"

enum { TEXT_BANK = 0xC3, MAP_BANK = 0x7E, MAP_LINE = 0x40 };

/* One byte of the tile map that $EB points into. */
static void put_map_byte(u16 at, u8 v)
{
    wr8(rd24(menu_scratch_address_2) + at, v);
}

/* One tile of the tile map that $EB points into. */
static void put_map_tile(u16 at, u16 tile)
{
    wr16(rd24(menu_scratch_address_2) + at, tile);
}

/* Takes the tile map place that heads a text and moves the text pointer behind it. */
static u16 take_text_place(void)
{
    u16 place = rd16(rd24(menu_scratch_address_1));

    wr16(menu_scratch_address_2, place);
    (void)inc16(menu_scratch_address_1);
    (void)inc16(menu_scratch_address_1);
    wr8(menu_scratch_bank_2, MAP_BANK);
    return place;
}

/*
 * @routine C3:02F9 MenuTextHere
 * WHAT IT DOES: Writes a text of this bank into a tile map.
 * HOW: Sets the pointer's bank and goes on with the common part.
 * WAITS: no.
 * Entry: Y is the text's address in bank $C3. Exit: as MenuText.
 */
u16 MenuTextHere(u16 y)
{
    wr16(menu_scratch_address_1, y);
    wr8(menu_scratch_bank_1, TEXT_BANK);
    return MenuText();
}

/*
 * @routine C3:02FF MenuText
 * WHAT IT DOES: Writes a text into a tile map: a word with the place in bank $7E, then the
 * letters, ended by a 0.
 * HOW: Each letter is a tile number, followed in the map by the attribute byte at $29.
 * WAITS: no.
 * Entry: the text's 24-bit pointer at $E7; it is left behind the place word. Exit: X
 * counts the map bytes written.
 */
u16 MenuText(void)
{
    u16 at = rd16(zero_word);
    u16 letter_at = at;

    (void)take_text_place();
    for (;;) {
        u8 letter = rd8(rd24(menu_scratch_address_1) + letter_at);
        u8 attribute;

        if (letter == 0) {
            break;
        }
        put_map_byte(at, letter);
        at++;
        attribute = rd8(menu_text_attribute);
        put_map_byte(at, attribute);
        at++;
        letter_at++;
    }
    return at;
}

#if JP
/*
 * @routine_jp C3:032C MenuTextTall
 * WHAT IT DOES: Writes a Japanese text into a tile map, two tiles to a letter: the kana below
 * and its voicing mark, or a blank, above it.
 * HOW: Code 1 goes down two lines, to the place under the first letter. Codes from $53 have
 * nothing above; $49 to $52 are drawn as the kana $17 further on with the mark $52; $20 to $48
 * as the kana $40 further on with the mark $51. A code from 2 to $1F leaves the mark at $E1 as
 * the letter before had it.
 * WAITS: no.
 * Entry: the text's 24-bit pointer at $E7; carry. Exit: A's high byte is that of the last sum
 * of places, its low byte 0; X the map offset, carry the last sum's.
 */
struct r_a16_x16_c MenuTextTall(bool c)
{
    enum { NEXT_LINE = 1, HALF_VOICED = 0x49, VOICED = 0x20, PLAIN = 0x53 };
    u16 at = rd16(zero_word);
    u16 letter_at = at;
    u16 sum = take_text_place();

    for (;;) {
        u8 letter = rd8(rd24(menu_scratch_address_1) + letter_at);
        u8 v;

        wr8(menu_scratch_byte_1, letter);
        if (letter == 0) {
            break;
        }
        if (letter == NEXT_LINE) {
            c = false;
            sum = add16(rd16(menu_scratch_address_2), 2 * MAP_LINE, &c);
            wr16(menu_scratch_address_2, sum);
            at = rd16(zero_word);
            letter_at++;
            continue;
        }
        if (letter >= PLAIN) {
            wr8(menu_scratch_byte_2, 0xFF);
        } else if (letter >= HALF_VOICED) {
            wr8(menu_scratch_byte_2, 0x52);
            wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + 0x17));
        } else if (letter >= VOICED) {
            wr8(menu_scratch_byte_2, 0x51);
            wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + 0x40));
        }
        v = rd8(menu_scratch_byte_2);
        put_map_byte(at, v);
        v = rd8(menu_text_attribute);
        put_map_byte((u16)(at + 1), v);
        c = false;
        sum = add16(at, MAP_LINE, &c);
        v = rd8(menu_scratch_byte_1);
        put_map_byte(sum, v);
        v = rd8(menu_text_attribute);
        put_map_byte((u16)(sum + 1), v);
        at = (u16)(at + 2);
        letter_at++;
    }
    return (struct r_a16_x16_c){ W(HI(sum), 0), at, c };
}
#endif

/* The 28 frame tiles for one window style: the list in ROM plus the style's first tile and
   palette, which stay at $E7. */
static void build_frame_tiles(u16 style)
{
    enum { FRAME_TILES = 28 };
    u16 at;

    wr16(menu_scratch_address_1, style);
    at = rd16(zero_word);
    do {
        u16 tile = rd16(menu_frame_tile_list + at);

        tile = (u16)(tile + rd16(menu_scratch_address_1));
        wr16(menu_frame_tiles + at, tile);
        at = (u16)(at + 2);
    } while (at != 2 * FRAME_TILES);
}

/*
 * @routine C3:0326 MenuFrameTilesOrText
 * WHAT IT DOES: In the US version: builds the list of window frame tiles that the frame drawing
 * uses, for one window style. In the Japanese version this address holds the door to the two
 * tile text writer for a text of this bank, and the frame tiles are at C3:03A9.
 * HOW: US: the 28 words at C3:044E, each with the style's number added, go to $7E:9F19.
 * Japanese: sets the pointer's bank and goes on.
 * WAITS: no.
 * Entry: Y is the number to add (US) or the text's address (Japanese); carry. Exit: US: X
 * $38, carry set. Japanese: X and carry as MenuTextTall.
 */
struct r_x16_c MenuFrameTilesOrText(u16 y, bool c)
{
#if JP
    struct r_a16_x16_c text;

    wr16(menu_scratch_address_1, y);
    wr8(menu_scratch_bank_1, TEXT_BANK);
    text = MenuTextTall(c);
    return (struct r_x16_c){ text.x, text.c };
#else
    (void)c;
    build_frame_tiles(y);
    return (struct r_x16_c){ 0x38, true };
#endif
}

#if JP
/*
 * @routine_jp C3:03A9 MenuFrameTiles
 * WHAT IT DOES: Builds the list of window frame tiles that the frame drawing uses, for one
 * window style.
 * HOW: The 28 words of the list in ROM, each with the style's number added, go to $7E:9F19.
 * WAITS: no.
 * Entry: Y is the number to add. Exit: carry set.
 */
bool MenuFrameTiles(u16 y)
{
    build_frame_tiles(y);
    return true;
}
#endif

/*
 * @routine C3:0341 MenuWindowHere
 * WHAT IT DOES: Draws a window frame described in this bank.
 * HOW: Sets the pointer's bank and goes on with the common part.
 * WAITS: no.
 * Entry: Y is the description's address in bank $C3. Exit: as MenuWindow.
 */
struct r_y16_c MenuWindowHere(u16 y)
{
    wr8(menu_scratch_bank_1, TEXT_BANK);
    return MenuWindow(y);
}

/*
 * @routine C3:0345 MenuWindow
 * WHAT IT DOES: Draws a window with its frame and pattern into a tile map.
 * HOW: The description is a word with the place in bank $7E, a byte with the width and one with
 * the height, both without the frame. They go to $EB, $EF and $F1 as words.
 * WAITS: no.
 * Entry: Y is the description's address, its bank at $E9. Exit: Y is the map offset of the last
 * tile, carry set.
 */
struct r_y16_c MenuWindow(u16 y)
{
    u16 at, size;
    u8 width, height;

    wr16(menu_scratch_address_1, y);
    at = rd16(zero_word);
    wr16(menu_scratch_address_2, rd16(rd24(menu_scratch_address_1) + at));
    at = (u16)(at + 2);
    size = rd16(rd24(menu_scratch_address_1) + at);
    wr16(menu_scratch_byte_1, size);
    wr8(menu_scratch_byte_3, LO(size));
    wr8(menu_scratch_bank_2, MAP_BANK);
    width = rd8(menu_scratch_byte_1);
    height = rd8(menu_scratch_byte_2);
    wr16(menu_scratch_address_3, width);
    wr16(menu_scratch_word_1, height);
    return MenuWindowLines();
}

/*
 * @routine C3:0375 MenuWindowLines
 * WHAT IT DOES: Draws a window line by line: top edge, inside lines, bottom edge.
 * HOW: The inside repeats a pattern of 4 by 4 tiles, so the line's number modulo 4 picks one of
 * four routines. $F3 holds the map offset of the line.
 * WAITS: no.
 * Entry: place, width and height at $EB, $EF and $F1. Exit: Y is the map offset of the last
 * tile, carry set.
 */
struct r_y16_c MenuWindowLines(void)
{
    u16 line, at;

    MenuWindowTop();
    line = rd16(zero_word);
    at = MAP_LINE;
    wr16(menu_scratch_word_2, at);
    do {
        MenuWindowLineTable((u16)((line & 3) << 1), at);
        at = (u16)(rd16(menu_scratch_word_2) + MAP_LINE);
        wr16(menu_scratch_word_2, at);
        line++;
    } while (line != rd16(menu_scratch_word_1));
    return MenuWindowBottom(at);
}

/* The two tiles that end a line, from the frame list to $E3 and $E5. */
static void take_line_ends(u32 left, u32 right)
{
    wr16(menu_scratch_byte_4, rd16(left));
    wr16(menu_scratch_entry, rd16(right));
}

/*
 * @routine C3:03A3 MenuWindowTop
 * WHAT IT DOES: Draws a window's top edge.
 * HOW: The two upper corners, and between them the two edge tiles in turn.
 * WAITS: no.
 * Entry: place and width at $EB and $EF. Exit: nothing.
 */
void MenuWindowTop(void)
{
    u16 at = rd16(zero_word);

    MenuWindowRepeatTwo();
    take_line_ends(menu_frame_tiles + 48, menu_frame_tiles + 50);
    wr16(menu_scratch_byte_1, 0x20);
    (void)MenuWindowLine(at);
}

/*
 * @routine C3:03BB MenuWindowBottom
 * WHAT IT DOES: Draws a window's bottom edge.
 * HOW: The two lower corners, and between them the two edge tiles in turn.
 * WAITS: no.
 * Entry: Y is the line's map offset. Exit: Y is the offset of the last tile, carry set.
 */
struct r_y16_c MenuWindowBottom(u16 y)
{
    MenuWindowRepeatTwo();
    take_line_ends(menu_frame_tiles + 52, menu_frame_tiles + 54);
    wr16(menu_scratch_byte_1, 0x24);
    return MenuWindowLine(y);
}

/*
 * @routine C3:03D1 MenuWindowLineFirst
 * WHAT IT DOES: Draws an inside line with the pattern's first row.
 * HOW: Pattern tiles from offset 0 of the frame list, the first pair of side tiles.
 * WAITS: no.
 * Entry: Y is the line's map offset. Exit: nothing.
 */
void MenuWindowLineFirst(u16 y)
{
    MenuWindowRepeatFour();
    MenuWindowSidesOdd();
    wr16(menu_scratch_byte_1, 0);
    (void)MenuWindowLine(y);
}

/*
 * @routine C3:03DB MenuWindowLineSecond
 * WHAT IT DOES: Draws an inside line with the pattern's second row.
 * HOW: Pattern tiles from offset 8 of the frame list, the second pair of side tiles.
 * WAITS: no.
 * Entry: Y is the line's map offset. Exit: nothing.
 */
void MenuWindowLineSecond(u16 y)
{
    MenuWindowRepeatFour();
    MenuWindowSidesEven();
    wr16(menu_scratch_byte_1, 0x08);
    (void)MenuWindowLine(y);
}

/*
 * @routine C3:03E8 MenuWindowLineThird
 * WHAT IT DOES: Draws an inside line with the pattern's third row.
 * HOW: Pattern tiles from offset $10 of the frame list, the first pair of side tiles.
 * WAITS: no.
 * Entry: Y is the line's map offset. Exit: nothing.
 */
void MenuWindowLineThird(u16 y)
{
    MenuWindowRepeatFour();
    MenuWindowSidesOdd();
    wr16(menu_scratch_byte_1, 0x10);
    (void)MenuWindowLine(y);
}

/*
 * @routine C3:03F5 MenuWindowLineFourth
 * WHAT IT DOES: Draws an inside line with the pattern's fourth row.
 * HOW: Pattern tiles from offset $18 of the frame list, the second pair of side tiles.
 * WAITS: no.
 * Entry: Y is the line's map offset. Exit: nothing.
 */
void MenuWindowLineFourth(u16 y)
{
    MenuWindowRepeatFour();
    MenuWindowSidesEven();
    wr16(menu_scratch_byte_1, 0x18);
    (void)MenuWindowLine(y);
}

/*
 * @routine C3:0402 MenuWindowRepeatFour
 * WHAT IT DOES: Makes the line drawing repeat four tiles, as the inside pattern does.
 * HOW: The mask at $F5 is 3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowRepeatFour(void)
{
    wr16(menu_scratch_word_3, 3);
}

/*
 * @routine C3:0408 MenuWindowRepeatTwo
 * WHAT IT DOES: Makes the line drawing repeat two tiles, as the edges do.
 * HOW: The mask at $F5 is 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowRepeatTwo(void)
{
    wr16(menu_scratch_word_3, 1);
}

/*
 * @routine C3:040E MenuWindowSidesOdd
 * WHAT IT DOES: Takes the side tiles for the first and third lines of the pattern.
 * HOW: $7E:9F41 and $7E:9F43 go to $E3 and $E5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowSidesOdd(void)
{
    take_line_ends(menu_frame_tiles + 40, menu_frame_tiles + 42);
}

/*
 * @routine C3:041B MenuWindowSidesEven
 * WHAT IT DOES: Takes the side tiles for the second and fourth lines of the pattern.
 * HOW: $7E:9F45 and $7E:9F47 go to $E3 and $E5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowSidesEven(void)
{
    take_line_ends(menu_frame_tiles + 44, menu_frame_tiles + 46);
}

/*
 * @routine C3:0428 MenuWindowLine
 * WHAT IT DOES: Draws one line of a window: left tile, the tiles between, right tile.
 * HOW: The tiles between come from the frame list at $7E:9F19, from the offset at $E0 on, and
 * repeat by the mask at $F5.
 * WAITS: no.
 * Entry: Y is the line's map offset; end tiles at $E3 and $E5, width at $EF. Exit: Y is the
 * offset of the right tile, carry set.
 */
struct r_y16_c MenuWindowLine(u16 y)
{
    u16 across = rd16(zero_word);
    u16 tile = rd16(menu_scratch_byte_4);

    put_map_tile(y, tile);
    y = (u16)(y + 2);
    for (;;) {
        u16 in_list = (u16)((across & rd16(menu_scratch_word_3)) << 1);

        in_list = (u16)(in_list + rd16(menu_scratch_byte_1));
        tile = rd16(menu_frame_tiles + in_list);
        if (across == rd16(menu_scratch_address_3)) {
            break;
        }
        put_map_tile(y, tile);
        y = (u16)(y + 2);
        across++;
    }
    tile = rd16(menu_scratch_entry);
    put_map_tile(y, tile);
    return (struct r_y16_c){ y, true };
}
