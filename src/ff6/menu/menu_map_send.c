/* The menu's tile maps on their way from work RAM to video memory, at once or at the next vertical blank. */
#include "ff6.h"

enum { MAP_BANK = 0x7E, ONE_SCREEN = 0x0800, TWO_SCREENS = 0x1000 };

/*
 * The maps lie one behind the other in bank $7E from $3849 on, each screen of 32 by 32 tiles
 * taking $800 bytes: four screens of layer 1, four of layer 2 and then those of layer 3.
 */
enum {
    LAYER_1_MAP = 0x3849,
    LAYER_1_SECOND = 0x4049,
    LAYER_1_THIRD = 0x4849,
    LAYER_2_MAP = 0x5849,
    LAYER_2_THIRD = 0x6849,
    LAYER_3_MAP = 0x7849,
    LAYER_3_SECOND = 0x8049,
    LAYER_3_THIRD = 0x8849
};

/* Two screens of a tile map to video memory, now. */
static void send_now(u16 to, u16 from)
{
    wr16(VMADDL, to);
    wr16(A1T0L, from);
    MenuSendMap();
}

/* Asks for a map to be sent at each vertical blank: the first of the two requests. */
static void send_first(u16 to, u16 from, u16 size)
{
    wr16(menu_send_first_to, to);
    wr16(menu_send_first_from, from);
    wr8(menu_send_first_from + 2, MAP_BANK);
    wr16(menu_send_first_size, size);
}

/* The same for the second request. */
static void send_second(u16 to, u16 from, u16 size)
{
    wr16(menu_send_second_to, to);
    wr16(menu_send_second_from, from);
    wr8(menu_send_second_from + 2, MAP_BANK);
    wr16(menu_send_second_size, size);
}

/*
 * @routine C3:0E28 MenuSendLayer1
 * WHAT IT DOES: Sends the first two screens of layer 1's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:3849 to word address $0000. The screen has to be dark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer1(void)
{
    send_now(0x0000, LAYER_1_MAP);
}

/*
 * @routine C3:0E36 MenuSendLayer1Second
 * WHAT IT DOES: Sends the second and third screens of layer 1's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:4049 to word address $0400.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer1Second(void)
{
    send_now(0x0400, LAYER_1_SECOND);
}

/*
 * @routine C3:0E44 MenuSendLayer1Third
 * WHAT IT DOES: Sends the third and fourth screens of layer 1's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:4849 to word address $0800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer1Third(void)
{
    send_now(0x0800, LAYER_1_THIRD);
}

/*
 * @routine C3:0E52 MenuSendLayer2
 * WHAT IT DOES: Sends the first two screens of layer 2's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:5849 to word address $1000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer2(void)
{
    send_now(0x1000, LAYER_2_MAP);
}

/*
 * @routine C3:0E60 MenuSendLayer2Third
 * WHAT IT DOES: Sends the third and fourth screens of layer 2's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:6849 to word address $1800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer2Third(void)
{
    send_now(0x1800, LAYER_2_THIRD);
}

/*
 * @routine C3:0E6E MenuSendLayer3
 * WHAT IT DOES: Sends the first two screens of layer 3's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:7849 to word address $4000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer3(void)
{
    send_now(0x4000, LAYER_3_MAP);
}

/*
 * @routine C3:0E7C MenuSendLayer3Third
 * WHAT IT DOES: Sends the third and fourth screens of layer 3's tile map to video memory at once.
 * HOW: DMA of $1000 bytes from $7E:8849 to word address $4800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendLayer3Third(void)
{
    send_now(0x4800, LAYER_3_THIRD);
}

/*
 * @routine C3:0E88 MenuSendMap
 * WHAT IT DOES: Sends $1000 bytes of bank $7E to video memory at once.
 * HOW: DMA channel 0, two registers in turn, to the video data ports.
 * WAITS: no.
 * Entry: the video address and the source address are set. Exit: nothing.
 */
void MenuSendMap(void)
{
    enum { TWO_PORTS = 0x01, VIDEO_DATA = 0x18, CHANNEL_0 = 0x01 };

    wr8(DMAP0, TWO_PORTS);
    wr8(BBAD0, VIDEO_DATA);
    wr8(A1B0, MAP_BANK);
    wr16(DAS0L, TWO_SCREENS);
    wr8(MDMAEN, CHANNEL_0);
}

/*
 * @routine C3:0EE9 MenuAskLayer1Both
 * WHAT IT DOES: Asks for the first two screens of layer 1's map to be sent at the vertical blank.
 * HOW: Fills the first request: video address at $14, source at $16, size at $12.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer1Both(void)
{
    send_first(0x0000, LAYER_1_MAP, TWO_SCREENS);
}

/*
 * @routine C3:0EFD MenuAskLayer1
 * WHAT IT DOES: Asks for the first screen of layer 1's map to be sent at the vertical blank.
 * HOW: Fills the first request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer1(void)
{
    send_first(0x0000, LAYER_1_MAP, ONE_SCREEN);
}

/*
 * @routine C3:0F11 MenuAskLayer1Second
 * WHAT IT DOES: Asks for the second screen of layer 1's map to be sent at the vertical blank.
 * HOW: Fills the first request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer1Second(void)
{
    send_first(0x0400, LAYER_1_SECOND, ONE_SCREEN);
}

/*
 * @routine C3:0F25 MenuAskLayer3Both
 * WHAT IT DOES: Asks for the first two screens of layer 3's map to be sent at the vertical blank.
 * HOW: Fills the first request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer3Both(void)
{
    send_first(0x4000, LAYER_3_MAP, TWO_SCREENS);
}

/*
 * @routine C3:0F39 MenuAskLayer3
 * WHAT IT DOES: Asks for the first screen of layer 3's map to be sent at the vertical blank.
 * HOW: Fills the first request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer3(void)
{
    send_first(0x4000, LAYER_3_MAP, ONE_SCREEN);
}

/*
 * @routine C3:0F4D MenuAskLayer3Second
 * WHAT IT DOES: Asks for the second screen of layer 3's map to be sent at the vertical blank.
 * HOW: Fills the first request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskLayer3Second(void)
{
    send_first(0x4400, LAYER_3_SECOND, ONE_SCREEN);
}

/*
 * @routine C3:0F61 MenuAskAlsoLayer3
 * WHAT IT DOES: Asks for the first screen of layer 3's map to be sent as well as another.
 * HOW: Fills the second request: video address at $1B, source at $1D, size at $19.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskAlsoLayer3(void)
{
    send_second(0x4000, LAYER_3_MAP, ONE_SCREEN);
}

/*
 * @routine C3:0F75 MenuAskAlsoLayer3Second
 * WHAT IT DOES: Asks for the second screen of layer 3's map to be sent as well as another.
 * HOW: Fills the second request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskAlsoLayer3Second(void)
{
    send_second(0x4400, LAYER_3_SECOND, ONE_SCREEN);
}

/*
 * @routine C3:0F89 MenuAskAlsoReset
 * WHAT IT DOES: Sets the video address of the second request back to 0.
 * HOW: Two byte stores at $1B and $1C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAskAlsoReset(void)
{
    wr8(menu_send_second_to, 0);
    wr8(menu_send_second_to + 1, 0);
}
