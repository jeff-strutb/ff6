/* The screen registers for the menus and for the two kinds of ending scenes. */
#include "ff6.h"

enum {
    LAYER_1 = 0x01,
    LAYER_2 = 0x02,
    LAYER_3 = 0x04,
    LAYER_4 = 0x08,
    SPRITES = 0x10,

    MODE_1_LAYER_3_FRONT = 0x09,
    MODE_7 = 0x07,

    /* A window that is on, and counts outside its edges, for both layers of a register. */
    OUTSIDE_WINDOW_1 = 0x33,
    PICTURE_LEFT = 0x08,
    PICTURE_RIGHT = 0xF7,

    /* Colour sums: black outside the window's edges, and what is added comes from the second screen. */
    BLACK_EDGES_ADD_SCREEN = 0x82,
    SUM_SUBTRACTS = 0x80,
    SUM_HALVED = 0x40,
    ADDED_COLOUR_BLACK = 0xE0
};

/* Both windows keep the 8 dots at each side of the picture apart. */
static void set_window_edges(void)
{
    wr8(WH0, PICTURE_LEFT);
    wr8(WH2, PICTURE_LEFT);
    wr8(WH1, PICTURE_RIGHT);
    wr8(WH3, PICTURE_RIGHT);
}

/* A scroll register takes its low byte, then its high one. */
static void scroll_to_zero(u32 reg)
{
    wr8(reg, 0);
    wr8(reg, 0);
}

static void first_sprite_first(void)
{
    u16 zero = rd16(zero_word);

    wr16(OAMADDL, zero);
}

/*
 * @routine D4:CD48 MenuScreenRegisters
 * WHAT IT DOES: Sets the screen up for the menus.
 * HOW: Mode 1 with layer 3 in front. The maps of layers 1, 2 and 3 are at $0000, $1000 and $4000 in video
 * memory, 64 by 64 tiles each; layer 1 has its tiles at $5000, layers 2 and 3 theirs at $6000. The line by
 * line channels stop, every layer is scrolled to 0, and the windows cut the layers, but not the
 * sprites, off in the 8 dots at each side.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuScreenRegisters(void)
{
    enum { ALL_LAYERS = LAYER_1 | LAYER_2 | LAYER_3 | LAYER_4 };

    wr8(OBSEL, 0x01);
    first_sprite_first();
    wr8(BGMODE, MODE_1_LAYER_3_FRONT);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0x03);
    wr8(BG2SC, 0x13);
    wr8(BG3SC, 0x43);
    wr8(BG12NBA, 0x65);
    wr8(BG34NBA, 0x66);
    wr8(HDMAEN, 0);
    wr8(MDMAEN, 0);

    scroll_to_zero(BG1HOFS);
    scroll_to_zero(BG1VOFS);
    scroll_to_zero(BG2HOFS);
    scroll_to_zero(BG2VOFS);
    scroll_to_zero(BG3HOFS);
    scroll_to_zero(BG3VOFS);
    scroll_to_zero(BG4HOFS);
    scroll_to_zero(BG4VOFS);

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0);
    wr8(CGADD, 0);

    wr8(W12SEL, 0x3F);
    wr8(W34SEL, OUTSIDE_WINDOW_1);
    wr8(WOBJSEL, OUTSIDE_WINDOW_1);
    set_window_edges();
    wr8(TSW, 0);
    wr8(SETINI, 0);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TM, ALL_LAYERS | SPRITES);
    wr8(TS, ALL_LAYERS);
    wr8(TMW, ALL_LAYERS);
}

/*
 * @routine D4:CE8C EndingPlainSceneRegisters
 * WHAT IT DOES: Sets the screen up for the ending scenes with flat layers.
 * HOW: Mode 1 with layer 3 in front. Layer 1's map is at $0000, layer 2's at $1000, layers 3 and 4 share the
 * one at $1800; layers 1 and 2 have their tiles at $3000, layer 3 its own at $2000. Layer 2 also makes up
 * the second screen, and its colours are taken away from layer 1 and the sprites at half strength.
 * CGWSEL is 0 for a moment before it gets its own value.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingPlainSceneRegisters(void)
{
    wr8(OBSEL, 0x03);
    first_sprite_first();
    wr8(BGMODE, MODE_1_LAYER_3_FRONT);
    wr8(BG1SC, 0x03);
    wr8(BG2SC, 0x11);
    wr8(BG3SC, 0x19);
    wr8(BG4SC, 0x19);
    wr8(BG12NBA, 0x33);
    wr8(BG34NBA, 0x22);
    EndingWindowRegisters();
    wr8(CGWSEL, 0);
    wr8(COLDATA, ADDED_COLOUR_BLACK);
    wr8(TM, LAYER_1 | LAYER_2 | LAYER_3 | SPRITES);
    wr8(TS, LAYER_2);
    wr8(CGWSEL, BLACK_EDGES_ADD_SCREEN);
    wr8(CGADSUB, SUM_SUBTRACTS | SUM_HALVED | SPRITES | LAYER_1);
}

/*
 * @routine D4:CED7 EndingGroundSceneRegisters
 * WHAT IT DOES: Sets the screen up for the ending scenes that show the turning ground.
 * HOW: Mode 7, where only layer 1 and the sprites show; the other layers' map and tile addresses
 * are set all the same. The sprites also make up the second screen, whose colours are taken
 * away from layer 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundSceneRegisters(void)
{
    wr8(OBSEL, 0x03);
    first_sprite_first();
    wr8(BGMODE, MODE_7);
    wr8(BG1SC, 0x58);
    wr8(BG2SC, 0x50);
    wr8(BG3SC, 0x7C);
    wr8(BG4SC, 0x7C);
    wr8(BG12NBA, 0x44);
    wr8(BG34NBA, 0x77);
    EndingWindowRegisters();
    wr8(M7SEL, 0);
    wr8(TM, LAYER_1 | LAYER_2 | SPRITES);
    wr8(TS, SPRITES);
    wr8(COLDATA, ADDED_COLOUR_BLACK);
    wr8(CGWSEL, BLACK_EDGES_ADD_SCREEN);
    wr8(CGADSUB, SUM_SUBTRACTS | LAYER_1);
}

/*
 * @routine D4:CF22 EndingWindowRegisters
 * WHAT IT DOES: Cuts the ending's picture off in the 8 dots at each side.
 * HOW: Every layer has window 1 on, counted outside its edges, which are $08 and $F7; window 2 gets the same
 * edges.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingWindowRegisters(void)
{
    wr8(W12SEL, OUTSIDE_WINDOW_1);
    wr8(W34SEL, OUTSIDE_WINDOW_1);
    set_window_edges();
}
