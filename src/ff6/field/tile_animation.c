/* Map tiles that move: eight groups of four tiles, and the third layer's own picture. */
#include "ff6.h"

/*
 * A group's record, 13 bytes from $1069: +0 clock, +2 what is added to the clock
 * each time, +4 bank and +5 the four addresses of its pictures. Bits 9 and 10 of
 * the clock pick the picture. The table in ROM has 10 bytes to a group: the
 * speed, then the four addresses.
 */
enum { GROUPS = 8, GROUP_SIZE = 13, GROUP_SOURCE = 10, PICTURE_BYTES = 0x80, TILE_BANK = 0xE6 };

/* Bits of the map's $053B. */
enum { TILE_SET = 0x1F, LAYER3_SET = 0xE0 };

static void start_transfer(u32 from, u16 count)
{
    wr16(A1T0L, PTR(from));
    wr8(A1B0, BANK(from));
    wr8(DASB0, BANK(from));
    wr16(DAS0L, count);
    wr8(MDMAEN, 1);
}

/*
 * @routine C0:8ED5 MapAnimationLoad
 * WHAT IT DOES: Sets up all the moving tiles of a map.
 * HOW: First the groups of the first two layers, then the third layer's picture.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches an index. Exit: nothing.
 */
void MapAnimationLoad(u16 a)
{
    MapLayer3AnimationLoad(MapTileAnimationLoad(a));
}

/* Where in C0:91FF the map's set of moving tiles starts. */
static u16 tile_set_start(u8 high)
{
    u16 set = W(high, (rd8(map_animation) & TILE_SET) << 1);
    return rd16(tile_anim_sets + set);
}

/*
 * @routine C0:8EDC MapTileAnimationLoad
 * WHAT IT DOES: Sets up the eight groups of moving tiles that the map asks for
 * and sends their first pictures to video memory.
 * HOW: The low five bits of $053B pick a start in C0:91FF from the table at
 * C0:91D5. Eight records are filled from there, clocks at 0. Then the first
 * pictures, 128 bytes each from bank E6, are gathered at $7E:9F00 and sent to
 * word $2800. That second pass takes sixteen groups, twice what the first one
 * does: the tiles behind the eight moving groups come from the eight that
 * follow in the table and stand still.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the index. Exit: 1, a leftover.
 */
u16 MapTileAnimationLoad(u16 a)
{
    u16 source = tile_set_start(HI(a));
    u16 group = rd16(zero_word);

    do {
        wr8(tile_anim_bank + group, TILE_BANK);
        wr16(tile_anim_clock + group, 0);
        wr16(tile_anim_speed + group, rd16(tile_anim_table + source));
        wr16(tile_anim_pictures + group, rd16(tile_anim_table + 2 + source));
        wr16(tile_anim_pictures + 2 + group, rd16(tile_anim_table + 4 + source));
        wr16(tile_anim_pictures + 4 + group, rd16(tile_anim_table + 6 + source));
        wr16(tile_anim_pictures + 6 + group, rd16(tile_anim_table + 8 + source));
        source = (u16)(source + GROUP_SOURCE);
        group = (u16)(group + GROUP_SIZE);      /* the sum before never carries into this one */
    } while (group != GROUPS * GROUP_SIZE);

    wr8(field_scratch_1, 2 * GROUPS);
    wr16(WMADDL, 0x9F00);
    wr8(WMADDH, 0x7E);
    source = tile_set_start(0);
    do {
        u16 picture = rd16(tile_anim_table + 2 + source);
        wr8(field_scratch_1 + 1, PICTURE_BYTES);
        do {
            wr8(WMDATA, rd8(moving_tile_pictures + picture));
            picture++;
        } while (dec8(field_scratch_1 + 1) != 0);
        source = (u16)(source + GROUP_SOURCE);
    } while (dec8(field_scratch_1) != 0);

    wr8(HDMAEN, 0);
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x2800);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, 0x18);
    start_transfer(0x7E9F00, 0x0800);
    wr8(MDMAEN, 0);
    return 1;
}

/*
 * @routine C0:8FB1 MapLayer3AnimationLoad
 * WHAT IT DOES: Sets up the third layer's moving picture and unpacks all its
 * phases.
 * HOW: The top three bits of $053B, less one, pick 20 bytes at C0:97AD through
 * the table at C0:979F: speed, size and eight places of a phase, copied to
 * $10D3; the clock $10D1 starts at 0. The packed picture is found through the
 * 24-bit offsets at E6:CDA0, counted from E6:CDC0, and unpacked to $7E:BF00.
 * With those bits 0 there is none.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the index. Exit: nothing.
 */
void MapLayer3AnimationLoad(u16 a)
{
    u8 set = (u8)((rd8(map_animation) & LAYER3_SET) >> 5);
    u16 from, entry;

    if (set == 0) {
        return;
    }
    set--;
    from = rd16(layer3_anim_sets + W(HI(a), set << 1));
    wr16(layer3_anim_clock, 0);
    for (int i = 0; i < 20; i += 2) {
        wr16(layer3_anim_speed + i, rd16(layer3_anim_table + i + from));
    }
    wr8(field_scratch_1, set);
    entry = (u8)((set << 1) + rd8(field_scratch_1));
    wr16(unpack_source, (u16)(rd16(layer3_anim_packed + entry) + 0xCDC0));
    wr8(unpack_source + 2, 0xE6);
    wr16(unpack_target, 0xBF00);
    wr8(unpack_target + 2, 0x7E);
    (void)FieldUnpack();
}

/*
 * @routine C0:903F MapTileAnimationSend
 * WHAT IT DOES: On every other frame, near the bottom of the screen, blanks the
 * screen and sends the present pictures of the eight groups of moving tiles to
 * video memory.
 * HOW: Short waits put the blanking behind the end of the line; the original
 * counts them out in instructions. Each group's clock is moved on by its speed
 * and its bits 9 and 10 pick one of four pictures. Only the low byte of the
 * transfer's count is set, the high one being 0 after the transfer before. The
 * groups follow each other in video memory from word $2800, which is set only
 * once. With $053B at 0 it only blanks the screen. The original points the
 * direct page at the records and writes the eight groups out one by one.
 * WAITS: no, but for that short fixed delay.
 * Entry: nothing. Exit: nothing.
 */
void MapTileAnimationSend(void)
{
    if (rd8(map_animation) == 0) {
        wr8(INIDISP, 0x80);
        return;
    }
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x2800);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, 0x18);
    wr8(INIDISP, 0x80);
    for (u16 group = 0; group < GROUPS * GROUP_SIZE; group += GROUP_SIZE) {
        u16 clock = rd16(tile_anim_clock + group);
        u8 picture;

        clock = (u16)(clock + rd16(tile_anim_speed + group));
        wr16(tile_anim_clock + group, clock);
        picture = HI(clock & 0x0600);
        wr16(A1T0L, rd16(DP(tile_anim_pictures + group, picture)));
        wr8(A1B0, rd8(tile_anim_bank + group));
        wr8(DAS0L, PICTURE_BYTES);
        wr8(MDMAEN, 1);
    }
}

/*
 * @routine C0:9178 MapLayer3AnimationSend
 * WHAT IT DOES: On the frames between, near the bottom of the screen, blanks the
 * screen and sends the third layer's present phase to video memory.
 * HOW: The clock $10D1 is moved on by its speed and bits 9 to 11 pick one of
 * eight places in the pictures unpacked at $7E:BF00; $10D5 bytes go to word
 * $3000. A short wait puts the blanking behind the end of the line. With the top
 * three bits of $053B at 0 it only blanks the screen.
 * WAITS: no, but for that short fixed delay.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer3AnimationSend(void)
{
    u16 clock;
    u8 phase;

    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x3000);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, 0x18);
    wr8(INIDISP, 0x80);
    if ((rd8(map_animation) & LAYER3_SET) == 0) {
        return;
    }
    wr16(DAS0L, rd16(layer3_anim_size));
    clock = rd16(layer3_anim_clock);
    clock = (u16)(clock + rd16(layer3_anim_speed));
    wr16(layer3_anim_clock, clock);
    phase = rd8(layer3_anim_clock + 1) & 0x0E;
    wr16(A1T0L, (u16)(rd16(layer3_anim_places + phase) + 0xBF00));
    wr8(A1B0, 0x7E);
    wr8(MDMAEN, 1);
}
