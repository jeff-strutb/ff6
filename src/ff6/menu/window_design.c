/* The look of the menu windows: tiles, colours and frames, for the player and for each saved game. */
#include "ff6.h"

/* The list of frame tiles, for a design whose tiles begin at `first` (palette included). */
static void set_frame_tiles(u16 first)
{
#if JP
    (void)MenuFrameTiles(first);
#else
    (void)MenuFrameTilesOrText(first, false);
#endif
}

/* The options byte of a saved game, or 0 when that place holds none. */
static u8 saved_design(u32 game_is_there, u32 options)
{
    if (rd16(game_is_there) == 0) {
        return 0;
    }
    return rd8(options);
}

/*
 * @routine C3:3A87 MenuWindowDesignSet
 * WHAT IT DOES: Gives the menu the window design the player has chosen: the transfer of its
 * tiles, its colours and the list of frame tiles.
 * HOW: Tiles are to go to video memory $7800, colours to palette 7.
 * WAITS: no.
 * Entry: the design in the low four bits of $1D4E. Exit: nothing; the transfer is described at
 * $12 to $18 for the vertical blank.
 */
void MenuWindowDesignSet(void)
{
    wr16(menu_send_first_to, 0x7800);
    MenuWindowTilesDescribe(rd8(config_display));
    (void)MenuWindowColoursCopy(rd8(config_display), 0x60);
    set_frame_tiles(0x1C00);
}

/*
 * @routine C3:3AA1 MenuWindowDesignSaveOne
 * WHAT IT DOES: Brings in the window tiles of the first saved game, for its box on the save screens.
 * HOW: The design comes from the saved options, or is 0 with no game there; the tiles are sent
 * to video memory $7A00 at once.
 * WAITS: no.
 * Entry: not 0 at $91 when the game is there. Exit: nothing.
 */
void MenuWindowDesignSaveOne(void)
{
    wr16(menu_send_first_to, 0x7A00);
    MenuWindowTilesDescribe(saved_design(menu_saved_first_sum, saved_games + 1870));
    MenuSendVideoFirst();
    set_frame_tiles(0x1820);
}

/*
 * @routine C3:3ABD MenuWindowDesignSaveTwo
 * WHAT IT DOES: Brings in the window tiles of the second saved game.
 * HOW: As for the first, to video memory $7C00.
 * WAITS: no.
 * Entry: not 0 at $93 when the game is there. Exit: nothing.
 */
void MenuWindowDesignSaveTwo(void)
{
    wr16(menu_send_first_to, 0x7C00);
    MenuWindowTilesDescribe(saved_design(menu_saved_second_sum, saved_games + 4430));
    MenuSendVideoFirst();
    set_frame_tiles(0x1440);
}

/*
 * @routine C3:3AD9 MenuWindowDesignSaveThree
 * WHAT IT DOES: Brings in the window tiles of the third saved game.
 * HOW: As for the first, to video memory $7E00.
 * WAITS: no.
 * Entry: not 0 at $95 when the game is there. Exit: nothing.
 */
void MenuWindowDesignSaveThree(void)
{
    wr16(menu_send_first_to, 0x7E00);
    MenuWindowTilesDescribe(saved_design(menu_saved_third_sum, saved_games + 6990));
    MenuSendVideoFirst();
    set_frame_tiles(0x1060);
}

/*
 * @routine C3:3AF5 MenuWindowColoursSaveOne
 * WHAT IT DOES: Brings in the window colours for the box of the first saved game.
 * HOW: The colours are those now at $1D57 for the design that game uses; they go into palette 6
 * of the copy, which is then sent if colours are to be sent at all.
 * WAITS: no.
 * Entry: not 0 at $91 when the game is there. Exit: nothing.
 */
void MenuWindowColoursSaveOne(void)
{
    (void)MenuWindowColoursCopy(saved_design(menu_saved_first_sum, saved_games + 1870), 0x40);
    MenuSendColours();
}

/*
 * @routine C3:3B09 MenuWindowColoursSaveTwo
 * WHAT IT DOES: Brings in the window colours for the box of the second saved game.
 * HOW: As for the first, into palette 5.
 * WAITS: no.
 * Entry: not 0 at $93 when the game is there. Exit: nothing.
 */
void MenuWindowColoursSaveTwo(void)
{
    (void)MenuWindowColoursCopy(saved_design(menu_saved_second_sum, saved_games + 4430), 0x20);
    MenuSendColours();
}

/*
 * @routine C3:3B1D MenuWindowColoursSaveThree
 * WHAT IT DOES: Brings in the window colours for the box of the third saved game.
 * HOW: As for the first, into palette 4.
 * WAITS: no.
 * Entry: not 0 at $95 when the game is there. Exit: nothing.
 */
void MenuWindowColoursSaveThree(void)
{
    u8 design = saved_design(menu_saved_third_sum, saved_games + 6990);

    (void)MenuWindowColoursCopy(design, rd16(zero_word));
    MenuSendColours();
}

/*
 * @routine C3:3B30 MenuWindowTilesDescribe
 * WHAT IT DOES: Describes the transfer of a window design's tiles: $400 bytes from bank $ED.
 * HOW: The designs lie $380 bytes apart from ED:0000 on; the product is made by adding, with
 * the count at $E0 going down.
 * WAITS: no.
 * Entry: A's low four bits are the design. Exit: nothing; source at $16, bank at $18, length at $12.
 */
void MenuWindowTilesDescribe(u8 options)
{
    enum { DESIGN = 0x0F, TILES_BANK = 0xED, DESIGN_BYTES = 0x380, SENT_BYTES = 0x400 };
    u16 offset = 0;

    wr8(menu_scratch_byte_1, options & DESIGN);
    wr8(menu_scratch_byte_2, 0);
    wr16(menu_send_first_from, 0);
    wr8(menu_send_first_from + 2, TILES_BANK);
    while (rd16(menu_scratch_byte_1) != 0) {
        offset = (u16)(offset + DESIGN_BYTES);
        (void)dec16(menu_scratch_byte_1);
    }
    wr16(menu_send_first_from, (u16)(offset + rd16(menu_send_first_from)));
    wr16(menu_send_first_size, SENT_BYTES);
}

/*
 * @routine C3:3B5B MenuWindowColoursCopy
 * WHAT IT DOES: Copies the seven colours of a window design into the copy of colour memory.
 * HOW: The player's colours are at $1D57, 14 bytes to a design; the address is made by adding,
 * with the count at $E0 going down, and used through the pointer at $E7. Colour 0 of the
 * palette is left as it is.
 * WAITS: no.
 * Entry: A's low four bits are the design, X the palette's offset from $7E:30C9. Exit: X 14
 * further on.
 */
u16 MenuWindowColoursCopy(u8 options, u16 palette)
{
    enum { DESIGN = 0x0F, COLOUR_BYTES = 14 };
    u16 source = PTR(window_colours_own);
    u16 at;

    wr8(menu_scratch_byte_1, options & DESIGN);
    wr8(menu_scratch_bank_1, 0);
    wr8(menu_scratch_byte_2, 0);
    while (rd16(menu_scratch_byte_1) != 0) {
        source = (u16)(source + COLOUR_BYTES);
        (void)dec16(menu_scratch_byte_1);
    }
    wr16(menu_scratch_address_1, source);
    at = rd16(zero_word);
    do {
        u32 colours = rd24(menu_scratch_address_1);

        wr8(colosseum_arena_colours + 2 + palette, rd8(colours + at));
        at++;
        palette++;
    } while (at != COLOUR_BYTES);
    return palette;
}
