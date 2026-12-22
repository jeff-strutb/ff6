/* Unpacking the world map's graphics and maps from ROM into work RAM. */
#include "ff6.h"

/* One byte of the packed data, whose start is at $D2. */
static u8 packed_byte(u16 at)
{
    return rd8(rd24(world_unpack_from) + at);
}

/* The next place in the window of the last 2 KB, $7E:F800 to $7E:FFFF. */
static u16 window_next(u16 at)
{
    at = (u16)(at + 1);
    return at == 0 ? 0xF800 : at;
}

/*
 * @routine EE:A476 WorldUnpack
 * WHAT IT DOES: Unpacks a block of graphics or map data from ROM to work RAM.
 * HOW: The block starts with its own packed length, two bytes included. Then
 * come groups of a flag byte and eight items, lowest flag first: a 1 is a
 * byte as it stands, a 0 is two bytes that copy 3 to 34 bytes from the window
 * of the last 2 KB written (eleven bits of place, five of length). The window
 * is $7E:F800 to $7E:FFFF, cleared first and filled from $FFDE on. The bytes go
 * out through the work RAM port, so the target may lie in either bank.
 * WAITS: no.
 * Entry: $D2 the packed block (24 bits), $D5 the target (24 bits). Exit: nothing;
 * $D8 to $DE were used as scratch.
 */
void WorldUnpack(void)
{
    wr16(world_unpack_length, rd16(rd24(world_unpack_from)));
    wr16(WMADDL, rd16(world_unpack_to));
    wr8(WMADDH, rd8(world_unpack_to + 2) & 1);
    wr8(world_unpack_flags_left, 1);

    u16 window = 0xF800;
    do {
        wr8(world_direct_page + window, 0);
        window = (u16)(window + 1);
    } while (window != 0);

    window = 0xFFDE;
    u16 at = 2;
    do {
        if (dec8(world_unpack_flags_left) == 0) {
            wr8(world_unpack_flags_left, 8);
            wr8(world_unpack_flags, packed_byte(at));
            at = (u16)(at + 1);
        }
        u8 flags = rd8(world_unpack_flags);
        wr8(world_unpack_flags, flags >> 1);

        if (flags & 1) {
            u8 plain = packed_byte(at);
            wr8(WMDATA, plain);
            wr8(world_direct_page + window, plain);
            window = window_next(window);
        } else {
            u8 from_low = packed_byte(at);
            at = (u16)(at + 1);
            wr16(world_unpack_place, at);
            wr8(world_unpack_copy_left, (u8)((packed_byte(at) >> 3) + 3));
            u16 from = W(packed_byte(at) | 0xF8, from_low);
            do {
                u8 copied = rd8(world_direct_page + from);
                wr8(WMDATA, copied);
                wr8(world_direct_page + window, copied);
                window = window_next(window);
                from = window_next(from);
            } while (dec8(world_unpack_copy_left) != 0);
            at = rd16(world_unpack_place);
        }
        at = (u16)(at + 1);
    } while (at != rd16(world_unpack_length));
}
