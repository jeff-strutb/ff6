/* The ride through the tunnel: loading it, its pictures in all sizes, and drawing a frame. */
#include "ff6.h"

enum { WORK_RAM = 0x7E };

/* Copies the 24-bit pointer at `pointer` to a place on the direct page. */
static void copy_pointer(u32 to, u32 pointer)
{
    u8 part;

    for (part = 0; part < 3; part++) {
        wr8(to + part, rd8(pointer + part));
    }
}

static void unpack(u32 pointer, u16 to)
{
    copy_pointer(world_unpack_from, pointer);
    wr16(world_unpack_to, to);
    wr8(world_unpack_to + 2, WORK_RAM);
    WorldUnpack();
}

/* Sets up one of the two next pieces of the tunnel, and goes on to the piece after it. */
static void add_piece(void)
{
    enum { PIECE_BYTES = 5 };

    wr16(world_scratch_7, rd16(world_place_x));
    WorldTrenchLoadStep();
    wr16(world_place_x, (u16)(rd16(world_place_x) + PIECE_BYTES));
}

/*
 * @routine EE:8C48 WorldTunnelRideSetUp
 * WHAT IT DOES: Loads the ride through the tunnel, at its start or after a battle on the way, and
 * starts it.
 * HOW: After a battle the direct page kept at $0A00 comes back and the place in the list of
 * pieces, $34, goes one piece back; at the start the field's variables are put aside. Then the
 * music, the palettes, the sprites, the tunnel's pictures, unpacked to $7E:A000 and spread out
 * into all sizes, and the tables that say where they go. The turning layer gets 256 tiles of one
 * colour each, so that a tile in its map is a dot of the picture, and an empty map. The two halves
 * of the tunnel's table are filled from the next two pieces, the half in bit 5 of $36 first.
 * WAITS: as the ride does.
 * Entry: nothing. Exit: nothing.
 */
void WorldTunnelRideSetUp(void)
{
    enum { AFTER_BATTLE = 0x02, HALF = 0x0020 };
    u16 half;

    wr8(INIDISP, 0x80);
    WorldClearRegisters();
    wr8(world_heading, 0);
    wr8(world_heading + 1, 0);
    if (rd8(world_flags) & AFTER_BATTLE) {
        WorldDirectPageBack();
        wr8(world_place_x, (u8)(rd8(world_place_x) - 5));
    } else {
        WorldKeepFieldState();
    }
    wr8(sound_command, 0x10);
    wr8(sound_operand_1, rd8(tunnel_song));
    wr8(sound_operand_2, 0xFF);
    SoundDoorRequest();

    copy_pointer(world_scratch_long_1, tunnel_colours_pointer);
    WorldLoadColours();
    unpack(world_party_sprites_1, 0x2000);
    WorldSendSpriteGraphics();
    unpack(tunnel_pictures_pointer, PTR(tunnel_pictures_packed));
    WorldTunnelSpreadPictures();
    wr16(world_scratch_long_1, 0xDD00); /* D8:DD00 */
    wr8(world_scratch_long_1 + 2, 0xD8);
    WorldCopyThroughVram();
    WorldMakeSolidTiles();

    wr16(DMAP0, 0x1808); /* from a fixed place, to VMDATAL */
    wr16(A1T0L, PTR(world_scratch_1));
    wr8(A1B0, 0);
    wr16(DAS0L, 0x4000);
    wr8(world_scratch_1, 0);
    wr8(VMAIN, 0);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(MDMAEN, 1);

    half = rd16(trench_row) & HALF;
    wr16(world_scratch_1, half);
    add_piece();
    wr16(world_scratch_1, half);
    wr16(world_scratch_1, (u16)(HALF - rd16(world_scratch_1)));
    add_piece();
    WorldStartTunnelRide();
}

/* One dot of a picture: its colour in the picture's palette, or 0 where nothing is. */
static void put_dot(u8 colour)
{
    wr8(WMDATA, colour == 0 ? 0 : (u8)(colour | rd8(world_scratch_1)));
}

/* Goes on to the next smaller size in the tables of sizes, which count by twos; 0 is the end. */
static u8 next_size(void)
{
    (void)dec8(world_loop_count_2);
    return dec8(world_loop_count_2);
}

/*
 * @routine EE:9A05 WorldTunnelSpreadPictures
 * WHAT IT DOES: Spreads the tunnel's pictures out to a byte a dot, and makes mirror images of the
 * first twelve.
 * HOW: Each of 29 pictures comes in twelve sizes, square, of 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4
 * and 3 dots. Packed, each is a byte with its palette in the upper half and then two dots a byte,
 * the upper half first; an odd last dot has a byte of its own, whose lower half is skipped. The
 * numbers of dots are at EE:99D1. A dot of colour 0 stays 0. The result begins at $7E:2000. Then
 * every row of the first 12 pictures is copied backward over the last 12, from $7E:68D9 on, with
 * the widths at EE:99EB.
 * WAITS: no.
 * Entry: the packed pictures at $7E:A000. Exit: nothing.
 */
void WorldTunnelSpreadPictures(void)
{
    enum { PICTURES = 29, MIRRORED = 12, LARGEST = 12 * 2, MIRRORS_AT = 0x68D9 };
    u16 at, from, dots, left, width;

    wr16(WMADDL, 0x2000);
    wr8(WMADDH, WORK_RAM);
    at = 0;
    wr8(world_loop_count_1, PICTURES);
    do {
        wr16(world_loop_count_2, LARGEST);
        do {
            wr16(world_scratch_2, 0);
            dots = rd16(tunnel_picture_dots + rd16(world_loop_count_2));
            if (dots & 1) {
                (void)inc16(world_scratch_2);
            }
            wr8(world_scratch_1, rd8(tunnel_pictures_packed + at));
            at++;
            for (left = dots >> 1; left != 0; left--) {
                put_dot(rd8(tunnel_pictures_packed + at) >> 4);
                put_dot(rd8(tunnel_pictures_packed + at) & 0x0F);
                at++;
            }
            if (rd8(world_scratch_2) != 0) {
                put_dot(rd8(tunnel_pictures_packed + at) >> 4);
                at++;
            }
        } while (next_size() != 0);
    } while (dec8(world_loop_count_1) != 0);

    wr16(WMADDL, MIRRORS_AT);
    at = 0;
    wr16(world_loop_count_1, MIRRORED);
    do {
        wr16(world_loop_count_2, LARGEST);
        do {
            wr8(world_scratch_1, rd8(tunnel_picture_widths + rd16(world_loop_count_2))); /* as many rows as dots in one */
            do {
                width = rd16(tunnel_picture_widths + rd16(world_loop_count_2));
                wr16(world_scratch_2, width);
                at = (u16)(at + rd16(tunnel_picture_widths + rd16(world_loop_count_2)));
                from = at;
                do {
                    wr8(WMDATA, rd8(tunnel_pictures_base + from));
                    from--;
                } while (dec8(world_scratch_2) != 0);
            } while (dec8(world_scratch_1) != 0);
        } while (next_size() != 0);
    } while (dec8(world_loop_count_1) != 0);
}

/* A run of entries in the drawing list whose pictures have the same size. */
struct size_run {
    u32 pictures; /* where in a row of the table at $7F:0800 this size's picture is */
    u32 left;     /* the leftmost dot when the middle one is at place 0 */
    u16 size;     /* dots a row, and rows */
    u16 end;      /* the offset after the last entry of the run */
};

/* Draws the entries of one run, each upward from its bottom row, and leaves alone what lies under
   the dots of colour 0. */
static u16 draw_run(u16 entry, const struct size_run *run)
{
    enum { ROW = 0x0100, ENTRY_BYTES = 4 };
    u16 which, place, row, across;
    u8 dot;

    for (; entry != run->end; entry += ENTRY_BYTES) {
        which = rd16(world_map + 2 + entry);
        wr16(WMADDL, rd16(run->pictures + which));
        place = rd16(world_map + entry);
        if (place == 0) {
            continue;
        }
        wr16(tunnel_draw_entry, entry);
        for (row = 0; row < run->size; row++) {
            for (across = 0; across < run->size; across++) {
                dot = rd8(WMDATA);
                if (dot != 0) {
                    wr8(run->left + place + across, dot);
                }
            }
            place -= ROW;
        }
        entry = rd16(tunnel_draw_entry);
    }
    return entry;
}

/*
 * @routine EE:9F14 WorldTunnelDraw
 * WHAT IT DOES: Draws one frame of the ride through the tunnel: clears the picture and puts all
 * the pieces of the tunnel in it, from the far end to the near one.
 * HOW: The picture is 80 by 80 dots at $7F:9618, 256 bytes a row; the interrupts send it to the
 * map of the turning layer. The list at $7F:0000 has four bytes an entry: the place of the
 * picture's bottom row and the row of the table at $7F:0800 that says where the picture stands in
 * its twelve sizes. Place 0 is no picture. Entries $01E0 to $05FF are drawn, in runs of one size
 * that grows from 4 dots to 16, so that near pieces cover far ones; sizes 13 and 15 are not there,
 * and size 3 and the entries before $01E0 are not used. $24 and $FA are 0 while the frame is
 * drawn; $24 is 1 when it is ready to be sent.
 * WAITS: no.
 * Entry: the list and the table set up, the pictures at $7E:2000. Exit: nothing.
 */
void WorldTunnelDraw(void)
{
    enum { ROWS = 80, ROW_BYTES = 80, ROW = 0x0100, FIRST_ENTRY = 0x01E0, RUNS = 11 };
    static const struct size_run runs[RUNS] = {
        { tunnel_picture_table + 20, tunnel_dot_origins + 6, 4, 0x0300 },
        { tunnel_picture_table + 18, tunnel_dot_origins + 5, 5, 0x03C0 },
        { tunnel_picture_table + 16, tunnel_dot_origins + 5, 6, 0x0420 },
        { tunnel_picture_table + 14, tunnel_dot_origins + 4, 7, 0x0480 },
        { tunnel_picture_table + 12, tunnel_dot_origins + 4, 8, 0x04E0 },
        { tunnel_picture_table + 10, tunnel_dot_origins + 3, 9, 0x0510 },
        { tunnel_picture_table + 8, tunnel_dot_origins + 3, 10, 0x0540 },
        { tunnel_picture_table + 6, tunnel_dot_origins + 2, 11, 0x0570 },
        { tunnel_picture_table + 4, tunnel_dot_origins + 2, 12, 0x05A0 },
        { tunnel_picture_table + 2, tunnel_dot_origins + 1, 14, 0x05D0 },
        { tunnel_picture_table, tunnel_dot_origins, 16, 0x0600 }
    };
    u16 row, at, entry, run;

    wr8(WMADDH, 0); /* bank $7E */
    wr8(world_frames_passed, 0);
    wr8(world_vblank_word_1, 0);
    for (row = 0; row < ROWS; row++) {
        for (at = 0; at < ROW_BYTES; at += 2) {
            wr16(tunnel_frame + row * ROW + at, 0);
        }
    }
    entry = FIRST_ENTRY;
    for (run = 0; run < RUNS; run++) {
        entry = draw_run(entry, &runs[run]);
    }
    wr16(world_frames_passed, 1);
}
