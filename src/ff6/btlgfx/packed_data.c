/* The unpacker for everything that is stored packed outside the field program's bank. */
#include "ff6.h"

/* The last two kilobytes written, kept at $7F:F800. Offsets run up to $FFFF and go on at
   $F800. */
enum { WINDOW = 0xF800 };

static u16 next_in_window(u16 at)
{
    at++;
    return at != 0 ? at : WINDOW;
}

/* A byte goes to the destination, through the work RAM port, and into the window. */
static u16 put_out(u8 value, u16 at)
{
    wr8(WMDATA, value);
    wr8(picture_ram + at, value);
    return next_in_window(at);
}

/*
 * @routine C2:FF6D BattleGfxUnpack
 * WHAT IT DOES: Unpacks a packed block into work RAM; the menus and the cutscenes use it too.
 * HOW: The block begins with its packed size. Then comes a byte of eight flags, lowest
 * first, for each eight items. A set flag is a plain byte. A clear one is two bytes that
 * name a piece written before: 11 bits of its place in the window at $7F:F800 and 5 bits
 * of its length, less 3. The window starts as zeros and is filled from $FFDE on. The
 * output goes through the work RAM port, whose address counts up by itself.
 * WAITS: no.
 * Entry: $F3 the block, $F6 where it goes, both 24 bits. Exit: 0.
 */
u16 BattleGfxUnpack(void)
{
    u16 from = 2;
    u16 at = WINDOW;

    wr16(unpack_size, rd16(rd24(unpack_source)));
    wr16(WMADDL, rd16(unpack_target));
    wr8(WMADDH, rd8(unpack_target + 2) & 0x01);
    wr8(unpack_flags_left, 1);
    do {
        wr8(picture_ram + at, 0);
        at++;
    } while (at != 0);

    at = 0xFFDE;
    do {
        u8 flags;

        if (dec8(unpack_flags_left) == 0) {
            wr8(unpack_flags_left, 8);
            wr8(unpack_flags, rd8(rd24(unpack_source) + from));
            from++;
        }
        flags = rd8(unpack_flags);
        wr8(unpack_flags, flags >> 1);
        if ((flags & 1) != 0) {
            at = put_out(rd8(rd24(unpack_source) + from), at);
        } else {
            u8 place_low = rd8(rd24(unpack_source) + from);
            u16 copy;

            from++;
            wr16(unpack_place_kept, from);
            wr8(unpack_copy_left, (u8)((rd8(rd24(unpack_source) + from) >> 3) + 3));
            copy = W(rd8(rd24(unpack_source) + from) | 0xF8, place_low);
            do {
                at = put_out(rd8(picture_ram + copy), at);
                copy = next_in_window(copy);
            } while (dec8(unpack_copy_left) != 0);
            from = rd16(unpack_place_kept);
        }
        from++;
    } while (from != rd16(unpack_size));
    return 0;
}
