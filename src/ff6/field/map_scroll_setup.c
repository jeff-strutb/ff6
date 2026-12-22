/* A map's properties, and the scrolling and sizes that follow from them. */
#include "ff6.h"

/*
 * A signed byte times 16, stored as a 16-bit speed. `high` is what the original
 * had above the byte. Negative ones are turned round, multiplied and turned
 * back with the $FFFF kept at $02.
 */
static void store_speed(u32 to, u32 from, u8 high)
{
    u8 rate = rd8(from);

    if (rate & 0x80) {
        rate ^= rd8(all_ones_word);
        rate++;
        u16 speed = (u16)(W(high, rate) << 4);
        speed ^= rd16(all_ones_word);
        wr16(to, (u16)(speed + 1));
    } else {
        wr16(to, (u16)(W(high, rate) << 4));
    }
}

/*
 * @routine C0:166D MapLoadLayerSpeeds
 * WHAT IT DOES: Sets how layers 2 and 3 move by themselves and how far they
 * follow the party.
 * HOW: The map's number at $0536 picks eight bytes: four signed speeds, stored
 * times 16 at $054B to $0551, and four plain bytes for $0553 to $0556, the
 * share of the party's movement each layer makes.
 * WAITS: no.
 * Entry: the high half of a is part of the table index and is zero. Exit: the
 * last byte.
 */
u16 MapLoadLayerSpeeds(u16 a)
{
    u16 at = W(HI(a), rd8(map_layer_speeds_no) << 3);

    store_speed(pan_speed_2_x, layer_speed_settings + at, HI(a));
    store_speed(pan_speed_2_y, layer_speed_settings + 1 + at, 0);
    store_speed(pan_speed_3_x, layer_speed_settings + 2 + at, 0);
    store_speed(pan_speed_3_y, layer_speed_settings + 3 + at, 0);

    wr8(scroll_share_2_x, rd8(layer_speed_settings + 4 + at));
    wr8(scroll_share_2_y, rd8(layer_speed_settings + 5 + at));
    wr8(scroll_share_3_x, rd8(layer_speed_settings + 6 + at));
    u8 last = rd8(layer_speed_settings + 7 + at);
    wr8(scroll_share_3_y, last);
    return last;
}

/*
 * @routine C0:1729 MapResetScroll
 * WHAT IT DOES: Clears all the scrolling before a new map, then works out the
 * layers' sizes and the first camera place.
 * HOW: Zeroes the words from $5B to $7D (scroll places and movement), the six
 * speeds from $0547 to $0551 and the six flags for new rows and columns.
 * WAITS: no.
 * Entry: the high half of a goes on to the size table's index and is zero.
 * Exit: nothing.
 */
void MapResetScroll(u16 a)
{
    u16 zero = rd16(zero_word);

    for (u32 place = layer_place; place <= scroll_speed_3_y; place += 2) {
        wr16(place, zero);
    }
    for (u32 speed = pan_speed_1_x; speed <= pan_speed_3_y; speed += 2) {
        wr16(speed, zero);
    }
    wr8(layer1_column_state, 0);
    wr8(layer1_row_state, 0);
    wr8(layer2_column_state, 0);
    wr8(layer2_row_state, 0);
    wr8(layer3_column_state, 0);
    wr8(layer3_row_state, 0);
    MapLoadLayerSizes(a);
    MapPlaceCamera();
}

/* Holds one coordinate of the camera between two bounds. */
static void hold_between(u32 camera, u32 least, u32 most)
{
    u8 bound = rd8(least);
    if (bound >= rd8(camera)) {
        wr8(camera, bound);
        return;
    }
    bound = rd8(most);
    if (bound < rd8(camera)) {
        wr8(camera, bound);
    }
}

/*
 * @routine C0:177F MapPlaceCamera
 * WHAT IT DOES: Puts the camera on the party's place, but not so near the
 * map's edge that what lies outside would show.
 * HOW: The map's size at $053E and $053F gives the bounds: 8 to width - 7
 * across, 7 to height - 7 down. A size of zero in both means no edges, 0 to
 * 255. The place at $1FC0 is copied to $1F66 and held between them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapPlaceCamera(void)
{
    wr16(camera_start_x, rd16(arrival_tile_x));

    if (rd16(map_edge_x) == 0) {
        wr8(scroll_limit_left, 0);
        wr8(scroll_limit_top, 0);
        wr8(scroll_limit_right, 0xFF);
        wr8(scroll_limit_bottom, 0xFF);
    } else {
        wr8(scroll_limit_left, 8);
        wr8(scroll_limit_right, (u8)(rd8(map_edge_x) - 7));
        wr8(scroll_limit_top, 7);
        wr8(scroll_limit_bottom, (u8)(rd8(map_edge_y) - 7));
    }
    hold_between(camera_start_x, scroll_limit_left, scroll_limit_right);
    hold_between(camera_start_y, scroll_limit_top, scroll_limit_bottom);
}

/* The mask for a layer 16, 32, 64 or 128 tiles long, from its two-bit size. */
static void store_size_mask(u32 to, u8 high, u8 size)
{
    wr8(to, rd8(layer_size_masks + W(high, size)));
}

/*
 * @routine C0:17E7 MapLoadLayerSizes
 * WHAT IT DOES: Works out the width and height of the three layers.
 * HOW: Six two-bit sizes in $0537 and $0538 pick the masks coordinates wrap
 * by, for $86 to $8B: 15, 31, 63 or 127. The lowest bits of $0538 are spread
 * over $0591 to $0593; the last two both get bit 1, and nothing found reads any
 * of the three.
 * WAITS: no.
 * Entry: the high half of a is part of the table index and is zero. Exit: nothing.
 */
void MapLoadLayerSizes(u16 a)
{
    u8 high = HI(a);

    store_size_mask(layer2_mask_y, high, rd8(map_sizes_layers_1_2) & 3);
    store_size_mask(layer2_mask_x, high, rd8(map_sizes_layers_1_2) >> 2 & 3);
    store_size_mask(layer1_mask_y, high, rd8(map_sizes_layers_1_2) >> 4 & 3);
    store_size_mask(layer1_mask_x, high, rd8(map_sizes_layers_1_2) >> 6);
    store_size_mask(layer3_mask_y, high, rd8(map_sizes_layer_3) >> 4 & 3);
    store_size_mask(layer3_mask_x, high, rd8(map_sizes_layer_3) >> 6);

    wr8(map_size_low_bits, rd8(map_sizes_layer_3) & 1);
    wr8(map_size_low_bits + 1, rd8(map_sizes_layer_3) >> 1 & 1);
    wr8(map_size_low_bits + 2, rd8(map_sizes_layer_3) >> 1 & 1);
}

enum { HALF_SCREEN = 7 }; /* tiles from the screen's edge to the camera's */

/* Layer 1's scroll in dots: the camera's tile less half a screen. */
static void place_first_layer(u32 scroll, u32 camera)
{
    u16 tile = rd16(camera) & 0x00FF;
    wr16(scroll, (u16)((tile - HALF_SCREEN) << 4));
}

/* The scroll of a layer that follows at a rate of sixteenths, from a start of its own. */
static void place_following_layer(u32 rate, u32 camera, u32 mask, u32 start, u32 tile, u32 scroll)
{
    wr8(WRMPYA, rd8(rate));
    wr8(WRMPYB, rd8(camera));
    wr16(field_scratch_3, (u16)(rd8(mask) << 4 | 0x000F));

    u16 dots = (u16)((rd16(start) & 0x00FF) << 4);
    dots = (u16)(dots + rd16(RDMPYL));
    wr16(field_scratch_4, dots);
    wr8(tile, LO(dots >> 4) & rd8(mask));

    dots = (u16)(rd16(field_scratch_4) - (HALF_SCREEN << 4));
    dots &= rd16(field_scratch_3);
    wr16(scroll, dots);
}

/*
 * @routine C0:1B7B MapPlaceLayers
 * WHAT IT DOES: Sets the scroll of all three layers for the camera's place.
 * HOW: Layer 1 is the camera's tile less 7, times 16. Layers 2 and 3 start at
 * the tiles given by the map ($0532 to $0535) and add the camera's tile times
 * their rate, where 16 is as fast as layer 1. The hardware multiplier does the
 * product. Their middle tiles are kept at $0543 to $0546, wrapped to their size.
 * WAITS: no.
 * Entry: the camera's tile at $0541 and $0542. Exit: nothing.
 */
void MapPlaceLayers(void)
{
    place_first_layer(layer1_scroll_x, camera_tile_x);
    place_first_layer(layer1_scroll_y, camera_tile_y);
    place_following_layer(scroll_share_2_x, camera_tile_x, layer2_mask_x, layer2_start_x, layer2_tile_x, layer2_scroll_x);
    place_following_layer(scroll_share_2_y, camera_tile_y, layer2_mask_y, layer2_start_y, layer2_tile_y, layer2_scroll_y);
    place_following_layer(scroll_share_3_x, camera_tile_x, layer3_mask_x, layer3_start_x, layer3_tile_x, layer3_scroll_x);
    place_following_layer(scroll_share_3_y, camera_tile_y, layer3_mask_y, layer3_start_y, layer3_tile_y, layer3_scroll_y);
}

/*
 * @routine C0:1CAD MapLoadProperties
 * WHAT IT DOES: Fetches the map's property record.
 * HOW: Copies the 33 bytes at 33 times the map's number to $0520.
 * WAITS: no.
 * Entry: the map at $82. Exit: nothing.
 */
void MapLoadProperties(void)
{
    enum { RECORD = 33 };

    u16 from = (u16)(rd16(map_number) << 5);
    from = (u16)(from + rd16(map_number));

    u16 i = rd16(zero_word);
    do {
        wr8(map_properties + i, rd8(map_property_records + from));
        from++;
        i++;
    } while (i != RECORD);
}

/*
 * @routine C0:1CCE MapUnpackTileProperties
 * WHAT IT DOES: Unpacks the properties of the map's tiles (what can be walked on
 * and how) to $7E:7600.
 * HOW: The number at $0524 picks an offset into the packed data at D9:A800; the
 * unpacker takes its source at $F3 and its destination at $F6.
 * WAITS: no.
 * Entry: the high half of a is part of the table index and is zero. Exit: nothing.
 */
void MapUnpackTileProperties(u16 a)
{
    enum { PACKED = 0xD9A800, UNPACKED = 0x7E7600 };

    u16 at = W(HI(a), rd8(map_tile_properties_no) << 1);
    wr16(unpack_source, (u16)(rd16(tile_properties_offsets + at) + PTR(PACKED)));
    wr8(unpack_source + 2, BANK(PACKED));
    wr16(unpack_target, PTR(UNPACKED));
    wr8(unpack_target + 2, BANK(UNPACKED));
    (void)FieldUnpack();
}
