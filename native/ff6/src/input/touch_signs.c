/* touch_signs.c: the few pictures of the touch controls that the game has none for, in the colours of its menus' hand. */
#include "data/menu_core_tables.h"
#include "input/touch_art.h"

/* A letter is a colour (colour_for), a point is clear. */
static const char *const signs[TOUCH_SIGNS][TOUCH_SIGN] = {
    [SIGN_BACK] = {
        "................",
        ".....kk.........",
        "....kwk.........",
        "...kwwk.........",
        "..kwwwkkkkkk....",
        ".kwwwwwwwwwwkk..",
        "kwwwwwwwwwwwwwk.",
        ".klwwwwwwwwwwwk.",
        "..klwwkkkkkllwwk",
        "...klwk....klwwk",
        "....klk....klwwk",
        ".....kk....klwwk",
        "..kkkkkkkkkklwlk",
        "..kwwwwwwwwwwlk.",
        "..kllllllllllk..",
        "..kkkkkkkkkkk..."
    },
    [SIGN_DONE] = {
        "................",
        "............kkk.",
        "...........kwwlk",
        "..........kwwwlk",
        ".........kwwwlk.",
        ".kkk....kwwwlk..",
        "kwwlk..kwwwlk...",
        "kwwwlkkwwwlk....",
        ".kwwwwwwwwlk....",
        "..kwwwwwwlk.....",
        "...kwwwwwlk.....",
        "....kwwwlk......",
        ".....kwlk.......",
        "......kk........",
        "................",
        "................"
    },
    [SIGN_ERASE] = {
        "................",
        "................",
        ".....kkkkkkkkkkk",
        "....kwwwwwwwwwwk",
        "...kwwwwwwwwwwwk",
        "..kwwwkkwwkkwwlk",
        ".kwwwwkkkkkkwwlk",
        "kwwwwwwkkkkwwwlk",
        "kwwwwwwkkkkwwwlk",
        ".klwwwkkkkkkwwlk",
        "..klwwkkwwkkwwlk",
        "...klwwwwwwwwwlk",
        "....kllllllllllk",
        ".....kkkkkkkkkkk",
        "................",
        "................"
    },
    [SIGN_KEYBOARD] = {
        "................",
        "................",
        "................",
        "kkkkkkkkkkkkkkkk",
        "kwwwwwwwwwwwwwwk",
        "kwkkwkkwkkwkkwlk",
        "kwkkwkkwkkwkkwlk",
        "kwwwwwwwwwwwwwlk",
        "kwwkkwkkwkkwwwlk",
        "kwwkkwkkwkkwwwlk",
        "kwwwwwwwwwwwwwlk",
        "kwwwkkkkkkkkwwlk",
        "kwlllllllllllllk",
        "kkkkkkkkkkkkkkkk",
        "................",
        "................"
    },
    [SIGN_LESS] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "..kkkkkkkkkkkk..",
        "..kwwwwwwwwwwk..",
        "..kllllllllllk..",
        "..kkkkkkkkkkkk..",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................"
    },
    [SIGN_MORE] = {
        "................",
        "................",
        "......kkkk......",
        "......kwwk......",
        "......kwwk......",
        "......kwwk......",
        "..kkkkkwwkkkkk..",
        "..kwwwwwwwwwwk..",
        "..klllwwwwlllk..",
        "..kkkkkwwkkkkk..",
        "......kwwk......",
        "......kwwk......",
        "......kllk......",
        "......kkkk......",
        "................",
        "................"
    },
    [SIGN_CHEST] = {
        "................",
        "..kkkkkkkkkkkk..",
        ".kyyyyyyyyyyyyk.",
        "kyoobbbbbbbboyyk",
        "kyoobbbbbbbbooyk",
        "kyoobbbbbbbbooyk",
        "kyyyyyykkyyyyyyk",
        "kkkkkkkwwkkkkkkk",
        "kyyyyyykkyyyyyyk",
        "kyoobbbkkbbbooyk",
        "kyoobbbbbbbbooyk",
        "kyoobbbbbbbbooyk",
        "kyoobbbbbbbbooyk",
        "kooooooooooooook",
        "kkkkkkkkkkkkkkkk",
        "................"
    }
};

/* The hand's own from dark to light, and a chest's wood and brass. */
static u16 colour_for(char letter)
{
    enum { WOOD = 0x10AD, BRASS_DARK = 0x11F5, BRASS = 0x2B3E };

    switch (letter) {
    case 'k':
        return menu_last_sprite_colours[0];
    case 'w':
        return menu_last_sprite_colours[1];
    case 'l':
        return menu_last_sprite_colours[2];
    case 'b':
        return WOOD;
    case 'o':
        return BRASS_DARK;
    default:
        return BRASS;
    }
}

void touch_sign(ArtScreen *screen, int x, int y, TouchSign sign)
{
    for (int row = 0; row < TOUCH_SIGN; row++) {
        for (int column = 0; column < TOUCH_SIGN; column++) {
            char letter = signs[sign][row][column];

            if (letter != '.') {
                art_dot(screen, x + column, y + row, colour_for(letter));
            }
        }
    }
}
