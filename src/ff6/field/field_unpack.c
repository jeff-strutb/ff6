/* The unpacker for the maps, tile sets and other packed data the field uses. */
#include "ff6.h"

enum {
    WINDOW = 0x7F0000,          /* the window's bank; it is the bank's last 2 KB */
    WINDOW_START = 0xF800,
    FIRST_WRITE = 0xFFDE,
    SHORTEST_COPY = 3
};

/* The window's next place; after the bank's end comes the window's start again. */
static u16 next_in_window(u16 at)
{
    at++;
    return at == 0 ? WINDOW_START : at;
}

/* Hands one unpacked byte out and keeps it in the window. */
static u16 put_byte(u8 byte, u16 at)
{
    wr8(WMDATA, byte);
    wr8(WINDOW + at, byte);
    return next_in_window(at);
}

/*
 * @routine C0:046C FieldUnpack
 * WHAT IT DOES: Unpacks a packed block from ROM into work RAM.
 * HOW: The block starts with its own packed length (which counts itself). After that, each
 * byte of flags stands for eight items, lowest bit first: 1 is a byte as it is, 0 is two bytes that
 * name a place in the last 2 KB unpacked (eleven bits) and a length of 3 to 34 (the top five).
 * That window is $7F:F800 to $7F:FFFF, starts full of zeros and is first written at $FFDE. The result
 * goes out through the work RAM port. The counter of items is at $FE, the flags at $FF, the copy's
 * length at $FB, the place in the block during a copy at $F9, and the block's length at $FC.
 * WAITS: no.
 * Entry: the 24-bit pointers to the block at $F3 and to where it goes at $F6. Exit: 0.
 */
u16 FieldUnpack(void)
{
    u32 block = rd24(unpack_source);
    u16 from, to;

    wr16(unpack_length, rd16(block));
    wr16(WMADDL, rd16(unpack_target));
    wr8(WMADDH, rd8(unpack_target + 2) & 0x01);
    wr8(unpack_items_left, 1);

    for (u16 i = WINDOW_START; i != 0; i++) {
        wr8(layer1_layout + i, 0);
    }

    from = 2;
    to = FIRST_WRITE;
    do {
        u8 flags;

        if (dec8(unpack_items_left) == 0) {
            wr8(unpack_items_left, 8);
            block = rd24(unpack_source);
            wr8(unpack_flags, rd8(block + from));
            from++;
        }
        flags = rd8(unpack_flags);
        wr8(unpack_flags, flags >> 1);
        if (flags & 1) {
            block = rd24(unpack_source);
            to = put_byte(rd8(block + from), to);
        } else {
            u8 low, high;
            u16 copy;

            block = rd24(unpack_source);
            low = rd8(block + from);
            from++;
            wr16(unpack_place_kept, from);
            block = rd24(unpack_source);
            high = rd8(block + from);
            wr8(unpack_copy_length, (u8)((high >> 3) + SHORTEST_COPY));
            block = rd24(unpack_source);
            high = rd8(block + from);
            copy = W(high | HI(WINDOW_START), low);
            do {
                to = put_byte(rd8(WINDOW + copy), to);
                copy = next_in_window(copy);
            } while (dec8(unpack_copy_length) != 0);
            from = rd16(unpack_place_kept);
        }
        from++;
    } while (from != rd16(unpack_length));
    return 0;
}
