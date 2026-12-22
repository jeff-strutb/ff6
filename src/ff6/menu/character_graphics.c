/* The characters in the menu: colours and tiles of their portraits and of their map figures. */
#include "ff6.h"

enum { COLOURS = 16, PORTRAIT_IMP = 0x0F };

/* A portrait's 16 colours into the copy of the palette at $7E:3149, from *to on. The count is at
   $E3. */
static void take_portrait_colours(u8 portrait, u16 *to)
{
    u16 from = (u16)(rd8(portrait_palette_numbers + portrait) << 5);

    do {
        wr16(menu_portrait_colours + *to, rd16(portrait_palettes + from));
        from = (u16)(from + 2);
        *to = (u16)(*to + 2);
    } while (dec8(menu_scratch_byte_4) != 0);
}

/*
 * @routine C3:6771 MenuNamePortraitTiles
 * WHAT IT DOES: Sends the portrait of the character being named to video memory, in the place of the
 * first party member's.
 * HOW: The portrait's number is the second byte of the record; a table has where its tiles lie. To
 * word address $2600.
 * WAITS: no; the screen is off.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuNamePortraitTiles(void)
{
    u16 record = rd16(menu_member_record);
    u16 portrait = rd8(zero_word + 1 + record);

    wr16(VMADDL, 0x2600);
    MenuSendPortrait(rd16(portrait_tile_offsets + (u16)(portrait << 1)));
}

/*
 * @routine C3:678C MenuNamePortraitColours
 * WHAT IT DOES: Takes the colours for the portrait of the character being named.
 * HOW: A table turns the portrait's number into that of its colours. They go into the first place of
 * the palette's copy at $7E:3149.
 * WAITS: no.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuNamePortraitColours(void)
{
    u16 record, to;
    u8 portrait;

    wr8(menu_scratch_byte_4, COLOURS);
    record = rd16(menu_member_record);
    portrait = rd8(zero_word + 1 + record);
    to = rd16(zero_word);
    take_portrait_colours(portrait, &to);
}

/*
 * @routine C3:6C09 MenuPartyPortraitColours
 * WHAT IT DOES: Takes the colours for the portraits of all four party members.
 * HOW: 16 colours each into the copy of the palette at $7E:3149. An imp has portrait 15; character 1
 * always has his own, whatever the second byte of his record says; the others go by that byte. An
 * empty place in the party has record 0 and gets whatever that leads to.
 * WAITS: no.
 * Entry: the members' records at $6D. Exit: X is 8.
 */
u16 MenuPartyPortraitColours(void)
{
    enum { IS_IMP = 0x20, KEEPS_HIS_OWN = 1, MEMBERS = 4 };
    u16 member = rd16(zero_word);
    u16 to = member;

    do {
        u16 record = rd16(DP(menu_member_records, member));
        u8 portrait;

        wr8(menu_scratch_byte_4, COLOURS);
        if (rd8(menu_send_first_to + record) & IS_IMP) {
            portrait = PORTRAIT_IMP;
        } else {
            portrait = rd8(zero_word + record);
            if (portrait != KEEPS_HIS_OWN) {
                portrait = rd8(zero_word + 1 + record);
            }
        }
        take_portrait_colours(portrait, &to);
        member = (u16)(member + 2);
    } while (member != 2 * MEMBERS);
    return member;
}

enum { TILE_ROW = 0x0100 };

/*
 * @routine C3:6CE9 MenuLoadFigures
 * WHAT IT DOES: Sends one standing picture of each of 22 map figures to video memory.
 * HOW: A figure is two tiles wide and three high. Its first two rows go one below the other in video
 * memory ($100 words further on), which makes one large sprite; the third goes beside the first, with
 * an empty row below it, which makes the other. Each figure has its place in the table at CF:F8E5, and
 * its tiles' bank and address in the words at CF:F911 and CF:F913.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: Y is the video address of the last empty row.
 */
u16 MenuLoadFigures(void)
{
    enum { FIGURES = 22, TOP_ROWS = 2 };
    u16 figure, y;

    for (figure = 0; figure != 2 * FIGURES; figure = (u16)(figure + 2)) {
        u16 row;

        wr16(menu_scratch_word_2, rd16(figure_tile_places + figure));
        wr16(menu_scratch_address_1, rd16(figure_tile_sources + 2 + 2 * figure));
        wr16(menu_scratch_bank_1, rd16(figure_tile_sources + 2 * figure));
        row = rd16(zero_word);
        do {
            wr16(menu_scratch_address_3, rd16(figure_row_offsets + row));
            MenuSendTwoTiles();
            wr16(menu_scratch_word_2, (u16)(rd16(menu_scratch_word_2) + TILE_ROW));
            row = (u16)(row + 2);
        } while (row != 2 * TOP_ROWS);
        /* The second large sprite is beside the first: two rows up, two tiles right. */
        wr16(menu_scratch_word_2, (u16)(rd16(menu_scratch_word_2) - (2 * TILE_ROW - 0x20)));
        wr16(menu_scratch_address_3, rd16(figure_row_offsets + row));
        MenuSendTwoTiles();
        wr16(menu_scratch_word_2, (u16)(rd16(menu_scratch_word_2) + TILE_ROW));
        y = MenuClearTwoTiles();
    }
    return y;
}

/*
 * @routine C3:6D44 MenuSendTwoTiles
 * WHAT IT DOES: Sends two sprite tiles of a map figure to video memory.
 * HOW: 32 words from the figure's 24-bit address at $E7 plus the row's offset at $EF, to the video
 * address at $F3. A jump to the next instruction in the middle does nothing.
 * WAITS: no.
 * Entry: as above. Exit: the source address at $EB.
 */
void MenuSendTwoTiles(void)
{
    enum { BYTES = 64 };
    bool c = false;
    u16 at = rd16(menu_scratch_address_3);

    wr16(menu_scratch_address_2, add16(at, rd16(menu_scratch_address_1), &c));
    wr16(menu_scratch_bank_2, add16(0, rd16(menu_scratch_bank_1), &c));
    wr16(VMADDL, rd16(menu_scratch_word_2));
    at = rd16(zero_word);
    do {
        wr16(VMDATAL, rd16(rd24(menu_scratch_address_2) + at));
        at = (u16)(at + 2);
    } while (at != BYTES);
}

/*
 * @routine C3:6D67 MenuClearTwoTiles
 * WHAT IT DOES: Makes two sprite tiles in video memory empty.
 * HOW: 32 words of 0 to the video address at $F3, counted at $E7.
 * WAITS: no.
 * Entry: the address at $F3. Exit: Y is that address.
 */
u16 MenuClearTwoTiles(void)
{
    u16 to = rd16(menu_scratch_word_2);

    wr16(VMADDL, to);
    wr16(menu_scratch_address_1, 32);
    do {
        wr16(VMDATAL, 0);
    } while (dec16(menu_scratch_address_1) != 0);
    return to;
}

/*
 * @routine C3:6D79 MenuLoadShopFigures
 * WHAT IT DOES: Sends the map figures for a shop to video memory, word address $3000: 32 tiles to each
 * pair of characters.
 * HOW: The table at C3:6E07 puts the tiles in the order of video memory, the one at C3:6E27 has each
 * one's offset in the figures' graphics, $FFFF for an empty tile. A character's graphics take $16A0
 * bytes; the picture chip multiplies that by the number of the pair's first character, and the table's
 * offsets reach into the second one's. The original then adds a zero base to the address, which
 * changes nothing.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadShopFigures(void)
{
    enum { FIGURE_BYTES = 0x16A0, FIGURES_BANK = 0xD5, NO_TILE = 0xFFFF, TILES = 32, CHARACTERS = 16 };

    wr16(VMADDL, 0x3000);
    wr8(menu_scratch_byte_4, 0);
    do {
        u16 to;

        for (to = rd16(zero_word); to != TILES; to++) {
            u8 which = rd8(shop_figure_tile_order + to);
            u16 tile = rd16(shop_figure_tiles + (u8)(which << 1));
            u8 figure;
            bool c = false;

            if (tile == NO_TILE) {
                wr16(menu_scratch_address_1, 16);
                do {
                    wr16(VMDATAL, 0);
                } while (dec16(menu_scratch_address_1) != 0);
                continue;
            }
            wr8(M7A, LO(FIGURE_BYTES));
            wr8(M7A, HI(FIGURE_BYTES));
            figure = rd8(menu_scratch_byte_4);
            wr8(M7B, figure);
            wr8(M7B, figure);
            wr16(menu_scratch_address_2, add16(tile, rd16(MPYL), &c));
            wr8(menu_scratch_bank_2, add8(rd8(MPYH), FIGURES_BANK, &c));
            /* Then 0 is added to the address. */
            wr16(menu_scratch_address_2, rd16(menu_scratch_address_2));
            wr8(menu_scratch_bank_2, rd8(menu_scratch_bank_2));
            MenuSendTile();
        }
        (void)inc8(menu_scratch_byte_4);
        (void)inc8(menu_scratch_byte_4);
    } while (rd8(menu_scratch_byte_4) != CHARACTERS);
}
