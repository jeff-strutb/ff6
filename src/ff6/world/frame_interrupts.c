/* What the world map does in each vertical blank and at its scan line interrupts. */
#include "ff6.h"

enum {
    TO_VRAM_LOW = 0x18,     /* DMA targets, as the low byte of the register */
    TO_VRAM_HIGH = 0x19,
    TO_COLOURS = 0x22,
    TO_SPRITES = 0x04,

    SCREEN_OFF = 0x80,
    SERPENT_TRENCH = 2      /* number of the map without a moving sea tile */
};

/* Sets channel 0 up; one byte at a time to one register. */
static void dma_set(u8 target, u32 from, u16 count)
{
    wr8(DMAP0, 0);
    wr8(BBAD0, target);
    wr16(A1T0L, PTR(from));
    wr8(A1B0, BANK(from));
    wr16(DAS0L, count);
}

static void dma_go(void)
{
    wr8(MDMAEN, 1);
}

/* A register that takes its low byte and then its high byte. */
static void write_twice(u32 reg, u32 low_place, u32 high_place)
{
    wr8(reg, rd8(low_place));
    wr8(reg, rd8(high_place));
}

/* The strip of map that has come into reach: two rows if there are any new
   ones, or else two columns. A negative VRAM address means none. */
static void send_map_strip(void)
{
    enum { ROW_ORDER = 0x00, COLUMN_ORDER = 0x02 };

    u16 rows_at = rd16(world_row_to_send);
    if (!(rows_at & 0x8000)) {
        wr16(VMADDL, rows_at);
        dma_set(TO_VRAM_LOW, world_new_row_tiles, 0x100);
        wr8(VMAIN, ROW_ORDER);
        dma_go();
        return;
    }
    u16 columns_at = rd16(world_column_to_send);
    if (!(columns_at & 0x8000)) {
        wr16(VMADDL, columns_at);
        dma_set(TO_VRAM_LOW, world_new_column_left, 0x80);
        wr8(VMAIN, COLUMN_ORDER);
        dma_go();

        wr16(VMADDL, (u16)(rd16(world_column_to_send) + 1));
        dma_set(TO_VRAM_LOW, world_new_column_right, 0x80);
        wr8(VMAIN, COLUMN_ORDER);
        dma_go();
    }
}

static void send_colours(void)
{
    wr8(CGADD, 0);
    dma_set(TO_COLOURS, world_colours, 0x200);
    dma_go();
}

static void send_sprites(void)
{
    dma_set(TO_SPRITES, world_sprites, 0x220);
    dma_go();
}

/* The sea's tile, 16 by 16 pixels: its upper half, then its lower half. */
static void send_sea_tile(void)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x1100);
    dma_set(TO_VRAM_HIGH, world_sea_tile_upper, 0x80);
    dma_go();
    wr16(VMADDL, 0x1500);
    dma_set(TO_VRAM_HIGH, world_sea_tile_lower, 0x80);
    dma_go();
}

/* Scrolls the map so that the given centre lies where it belongs on the screen. */
static void scroll_to(u32 centre_x_place, u32 centre_y_place)
{
    u16 centre = rd16(centre_x_place);
    wr16(world_scroll_x, (u16)(centre - rd16(world_centre_screen_x)) & 0x1FFF);
    centre = rd16(centre_y_place);
    wr16(world_scroll_y, (u16)(centre - rd16(world_centre_screen_y)) & 0x1FFF);
    write_twice(BG1HOFS, world_scroll_x, world_scroll_x + 1);
    write_twice(BG1VOFS, world_scroll_y, world_scroll_y + 1);
}

/* The view from a vehicle: centred on the position itself. */
static void set_vehicle_view(void)
{
    scroll_to(world_place_x, world_place_y);
    write_twice(M7X, world_place_x, world_place_x + 1);
    write_twice(M7Y, world_place_y, world_place_y + 1);
}

/* The view on foot: centred 8 pixels right of the position and 2 above it. */
static void set_walking_view(void)
{
    wr16(world_vblank_word_1, (u16)(rd16(world_place_x) + 8) & 0x0FFF);
    wr16(world_vblank_word_2, (u16)(rd16(world_place_y) - 2) & 0x0FFF);
    scroll_to(world_vblank_word_1, world_vblank_word_2);
    write_twice(M7X, world_vblank_word_1, world_vblank_word_1 + 1);
    write_twice(M7Y, world_vblank_word_2, world_vblank_word_2 + 1);
}

/* Brightness 0 turns the screen off altogether. */
static void set_brightness(void)
{
    u8 brightness = rd8(world_brightness);
    wr8(INIDISP, brightness != 0 ? brightness : SCREEN_OFF);
}

/* Starts the line by line tables: always the four of the map's matrix and
   channel 1, and those of the fixed colour and the windows when asked for. */
static void start_vehicle_hdma(void)
{
    enum { MATRIX_AND_ONE = 0xF2, FIXED_COLOUR = 0x04, WINDOWS = 0x08 };

    wr8(world_vblank_word_1, 0);
    if (rd8(world_scene_flags) & 0x01) {
        set8(world_vblank_word_1, FIXED_COLOUR);
    }
    if (rd8(world_scene_flags) & 0x02) {
        set8(world_vblank_word_1, WINDOWS);
    }
    wr8(HDMAEN, MATRIX_AND_ONE | rd8(world_vblank_word_1));
}

/*
 * @routine EE:A509 WorldVehicleVblank
 * WHAT IT DOES: The world map's vertical blank while a vehicle is ridden: sends
 * the frame that was made ready to the screen.
 * HOW: Counts the frame at $24, runs the menu bank's per frame work, sends the
 * figure's picture (its number at $F7) through the field's routine, then by DMA the
 * new strip of map, the colours, the sprites and, except on the serpent
 * trench's map, the sea's tile. Scroll and centre come from the position at $34 and
 * $38. Two reads near the end ($E7 and $20) decide nothing: what hung on
 * them is gone.
 * WAITS: no.
 * Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
 * as it was.
 */
void WorldVehicleVblank(void)
{
    inc8(world_frames_passed);
    (void)rd8(RDNMI);
    MenuDoorPlayTime();
    FieldDoorLeaderPicture(rd8(world_leader_pose), 0x6F00);

    send_map_strip();
    send_colours();
    set_vehicle_view();
    send_sprites();
    if (rd8(map_number_with_flags) != SERPENT_TRENCH) {
        send_sea_tile();
    }
    if (!(rd8(world_party_state) & 1)) {
        (void)rd8(world_view_mode);
    }
    set_brightness();
    start_vehicle_hdma();
}

/*
 * @routine EE:A6B7 WorldVehicleLine
 * WHAT IT DOES: Scan line interrupt that turns the map's mode on from its line down.
 * HOW: Answers the interrupt and sets screen mode 7.
 * WAITS: no.
 * Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
 * was.
 */
void WorldVehicleLine(void)
{
    (void)rd8(TIMEUP);
    wr8(BGMODE, 7);
}

/*
 * @routine EE:A6CF WorldTwoLines
 * WHAT IT DOES: Scan line interrupt used when $20 holds 2; it acts at two lines of
 * the frame. The first turns on mode 7, the second changes the colour sums.
 * HOW: Reads the beam's line (its low eight bits). Before line $90 it sets mode 7 and
 * asks for the next interrupt at line $9C; from there on it sets the colour
 * arithmetic to $63.
 * WAITS: for the end of the horizontal blank.
 * Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
 * was.
 */
void WorldTwoLines(void)
{
    (void)rd8(TIMEUP);
    while (rd8(HVBJOY) & 0x40) {
    }
    (void)rd8(SLHV);
    u8 line = rd8(OPVCT);
    (void)rd8(OPVCT);
    if (line < 0x90) {
        wr8(VTIMEL, 0x9C);
        wr8(BGMODE, 7);
    } else {
        wr8(CGADSUB, 0x63);
    }
}

/*
 * @routine EE:A707 WorldLineWithColourSums
 * WHAT IT DOES: Scan line interrupt that turns on mode 7 and sets how colours are
 * mixed below that line. Nothing installs it.
 * HOW: Answers the interrupt, sets mode 7, colour window control 2 and colour
 * arithmetic $A3.
 * WAITS: no.
 * Entry: A, which is only saved and put back. Exit: nothing; every register is as it
 * was.
 */
void WorldLineWithColourSums(u8 a)
{
    (void)a;
    (void)rd8(TIMEUP);
    wr8(BGMODE, 7);
    wr8(CGWSEL, 2);
    wr8(CGADSUB, 0xA3);
}

/*
 * @routine EE:A728 WorldWalkVblank
 * WHAT IT DOES: The world map's vertical blank while the party is on foot.
 * HOW: Counts the frame at $24 and runs the menu bank's per frame work. Bit 5 of $E8
 * then allows only the scroll and the matrix tables; bit 7 allows nothing at
 * all. Otherwise it sends the figure's picture, the new strip of map, the
 * colours, the sprites and the sea's tile, with the view shifted by 8 and 2
 * pixels from the party's position.
 * WAITS: no.
 * Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
 * as it was.
 */
void WorldWalkVblank(void)
{
    enum { VIEW_ONLY = 0x20, SEND_NOTHING = 0x80, MATRIX = 0xF0 };

    inc8(world_frames_passed);
    (void)rd8(RDNMI);
    MenuDoorPlayTime();
    u8 state = rd8(world_request_flags);

    if (state & VIEW_ONLY) {
        set_walking_view();
        wr8(HDMAEN, MATRIX);
        return;
    }
    if (state & SEND_NOTHING) {
        return;
    }
    FieldDoorLeaderPicture(rd8(world_leader_pose), 0x6F00);
    send_map_strip();
    send_colours();
    set_walking_view();
    send_sprites();
    send_sea_tile();
    wr8(HDMAEN, MATRIX);
    set_brightness();
}

/*
 * @routine EE:A93A WorldWalkLine
 * WHAT IT DOES: Scan line interrupt while the party is on foot; there is nothing
 * to do.
 * HOW: Answers the interrupt, so that it does not come again.
 * WAITS: no.
 * Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
 * was.
 */
void WorldWalkLine(void)
{
    (void)rd8(TIMEUP);
}

/*
 * @routine EE:AB4D WorldPlainVblank
 * WHAT IT DOES: A shorter vertical blank for the vehicle view, for a scene whose map
 * and figures' pictures stay as they are.
 * HOW: As WorldVehicleVblank, without the menu bank's work, the figure's picture, the
 * strip of map and the sea's tile: colours, scroll, sprites, brightness and
 * the line by line tables.
 * WAITS: no.
 * Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
 * as it was.
 */
void WorldPlainVblank(void)
{
    inc8(world_frames_passed);
    (void)rd8(RDNMI);
    send_colours();
    set_vehicle_view();
    send_sprites();
    set_brightness();
    start_vehicle_hdma();
}
