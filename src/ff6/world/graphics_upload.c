/* Sending the world map's graphics and colours to video memory while the screen is off. */
#include "ff6.h"

/* DMA modes with the video register, as one word for both registers. */
enum {
    WORDS_TO_VRAM = 0x1801,
    BYTES_TO_VRAM_HIGH = 0x1900,
    ONE_BYTE_TO_VRAM_HIGH = 0x1908,     /* the same byte again and again */
    BYTES_TO_COLOURS = 0x2200,
    BYTES_FROM_VRAM_HIGH = 0x3A80,
    BYTES_FROM_COLOURS = 0x3B80
};

static void run_dma(u16 mode, u8 bank, u16 at, u16 count)
{
    wr16(DMAP0, mode);
    wr16(A1T0L, at);
    wr8(A1B0, bank);
    wr16(DAS0L, count);
    wr8(MDMAEN, 1);
}

/* Unpacked graphics, from their place at $7E:2000 to VRAM. */
static void send_unpacked(u16 vram, u16 count)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, vram);
    run_dma(WORDS_TO_VRAM, BANK(tunnel_pictures), PTR(tunnel_pictures), count);
}

/*
 * @routine EE:AD42 WorldLoadColours
 * WHAT IT DOES: Sends a full set of 256 colours to the screen and takes a copy of it
 * at $7E:E000, where the vertical blank looks for colours.
 * HOW: One DMA into colour memory, and one back out of it.
 * WAITS: no.
 * Entry: $6A the colours (24 bits). Exit: nothing.
 */
void WorldLoadColours(void)
{
    wr8(CGADD, 0);
    u16 colours = rd16(world_scratch_long_1);
    u8 bank = rd8(world_scratch_long_1 + 2);
    run_dma(BYTES_TO_COLOURS, bank, colours, 0x200);
    wr8(CGADD, 0);
    run_dma(BYTES_FROM_COLOURS, BANK(world_colours), PTR(world_colours), 0x200);
}

/*
 * @routine EE:AD80 WorldSendLayerGraphics
 * WHAT IT DOES: Sends 8 KB of unpacked graphics to VRAM $5000, the tiles of the first
 * two layers when the screen is not in mode 7.
 * HOW: One DMA from $7E:2000.
 * WAITS: no.
 * Entry: the graphics at $7E:2000. Exit: nothing.
 */
void WorldSendLayerGraphics(void)
{
    send_unpacked(0x5000, 0x2000);
}

/*
 * @routine EE:ADA8 WorldSendLayerMaps
 * WHAT IT DOES: Sends 4 KB of unpacked data to VRAM $4400, where the second layer's
 * tile map starts.
 * HOW: One DMA from $7E:2000.
 * WAITS: no.
 * Entry: the data at $7E:2000. Exit: nothing.
 */
void WorldSendLayerMaps(void)
{
    send_unpacked(0x4400, 0x1000);
}

/*
 * @routine EE:ADD0 WorldSendSpriteGraphics
 * WHAT IT DOES: Sends 16 KB of unpacked graphics to VRAM $6000, the last quarter.
 * HOW: One DMA from $7E:2000.
 * WAITS: no.
 * Entry: the graphics at $7E:2000. Exit: nothing.
 */
void WorldSendSpriteGraphics(void)
{
    send_unpacked(0x6000, 0x4000);
}

/*
 * @routine EE:ADF8 WorldMakeSolidTiles
 * WHAT IT DOES: Fills the mode 7 tiles so that tile n is a solid square of colour n. The
 * map then works as a picture with one byte to a dot.
 * HOW: 256 DMAs of 64 bytes, each from the one byte at $58 that holds the number,
 * into the high bytes of VRAM from address 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; $58 is $FF.
 */
void WorldMakeSolidTiles(void)
{
    enum { TILES = 256, TILE_PIXELS = 64 };

    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    for (u16 colour = 0; colour < TILES; colour++) {
        wr16(world_scratch_1, colour);
        run_dma(ONE_BYTE_TO_VRAM_HIGH, 0, PTR(world_scratch_1), TILE_PIXELS);
    }
}

/*
 * @routine EE:AE29 WorldCopyThroughVram
 * WHAT IT DOES: Copies $2B8 bytes from ROM to $7F:0800 by way of VRAM.
 * HOW: One DMA into the high bytes of VRAM from address 0, and one back out of
 * them after a first read that only fills the port's buffer.
 * WAITS: no.
 * Entry: $6A the data (24 bits), the screen off. Exit: nothing.
 */
void WorldCopyThroughVram(void)
{
    enum { COUNT = 0x2B8 };

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0);
    u16 data = rd16(world_scratch_long_1);
    u8 bank = rd8(world_scratch_long_1 + 2);
    run_dma(BYTES_TO_VRAM_HIGH, bank, data, COUNT);
    wr16(VMADDL, 0);
    (void)rd8(RDVRAMH);
    run_dma(BYTES_FROM_VRAM_HIGH, 0x7F, 0x0800, COUNT);
}
