/* Scrolling the map's three layers, and drawing the strips that come into view. */
#include "ff6.h"

/* A strip's flag: 0 nothing to do, 1 the layer has crossed into a new tile,
   2 the strip is built and the vertical blank may send it. */
enum { STRIP_WANTED = 1 };

enum {
    TILE_STEPS = 0x1000,            /* one 16 pixel tile, in 1/256 pixels */
    IN_TILE = TILE_STEPS - 1
};

/* One layer in one direction. */
struct scroll_axis {
    u32 speed, drift;               /* the two speeds that add up, signed, 1/256 pixels a frame */
    u32 place, place_high;          /* where the layer stands, 32 bits */
    u32 tile;                       /* the same in tiles, wrapping at 256 */
    u32 strip;                      /* flag: a new column or row is wanted */
    bool rests;                     /* left alone altogether when the speed is 0 */
};

static const struct scroll_axis axes[6] = {
    { scroll_speed_1_x, pan_speed_1_x, layer_place, layer1_scroll_x + 1, camera_tile_x, layer1_column_state, true },   /* layer 1 across */
    { scroll_speed_1_y, pan_speed_1_y, layer_place + 4, layer1_scroll_y + 1, camera_tile_y, layer1_row_state, false },  /* layer 1 down */
    { scroll_speed_2_x, pan_speed_2_x, layer_place + 8, layer2_scroll_x + 1, layer2_tile_x, layer2_column_state, true },   /* layer 2 across */
    { scroll_speed_2_y, pan_speed_2_y, layer_place + 12, layer2_scroll_y + 1, layer2_tile_y, layer2_row_state, false },  /* layer 2 down */
    { scroll_speed_3_x, pan_speed_3_x, layer_place + 16, layer3_scroll_x + 1, layer3_tile_x, layer3_column_state, true },   /* layer 3 across */
    { scroll_speed_3_y, pan_speed_3_y, layer_place + 20, layer3_scroll_y + 1, layer3_tile_y, layer3_row_state, false },  /* layer 3 down */
};

/* The high word of a place takes the carry or the borrow of the low one. */
static void scroll_forward(const struct scroll_axis *axis, u16 step)
{
    bool carry = false;

    /* With the bits above the tile filled, passing the tile's end carries out. */
    (void)add16((rd16(axis->place) & IN_TILE) | (u16)~IN_TILE, step, &carry);
    if (carry) {
        wr8(axis->strip, STRIP_WANTED);
        inc8(axis->tile);
    }

    carry = false;
    wr16(axis->place, add16(rd16(axis->place), step, &carry));
    u16 high = rd16(axis->place_high);
    wr16(axis->place_high, add16(high, rd16(zero_word), &carry));
}

static void scroll_back(const struct scroll_axis *axis, u16 step)
{
    bool no_borrow = true;

    (void)sub16(rd16(axis->place) & IN_TILE, step, &no_borrow);
    if (!no_borrow) {
        wr8(axis->strip, STRIP_WANTED);
        dec8(axis->tile);
    }

    no_borrow = true;
    wr16(axis->place, sub16(rd16(axis->place), step, &no_borrow));
    u16 high = rd16(axis->place_high);
    wr16(axis->place_high, sub16(high, rd16(zero_word), &no_borrow));
}

/*
 * @routine C0:2BD0 MapScrollLayers
 * WHAT IT DOES: Moves the map's three layers by one frame's scrolling and
 * notes which of them need a new column or row of tiles.
 * HOW: For each layer, across and then down, two speeds are added: the one at
 * $73 and the layer's own at $0547. The sum goes onto a 32-bit place counted
 * in 1/256 pixels. If its low 12 bits pass an end, a tile was crossed: the
 * layer's tile number moves by one and the strip's flag becomes 1. Backwards
 * the sum is made positive and taken away. The words at $00 and $02 stand
 * for 0 and $FFFF, as everywhere in the field code.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapScrollLayers(void)
{
    for (int i = 0; i < 6; i++) {
        const struct scroll_axis *axis = &axes[i];
        u16 speed = rd16(axis->speed);
        u16 step = (u16)(speed + rd16(axis->drift));

        wr16(field_scratch_3, step);
        if (step == 0 && axis->rests) {
            continue;
        }
        if (step & 0x8000) {
            step = (u16)((step ^ rd16(all_ones_word)) + 1);
            wr16(field_scratch_3, step);
            scroll_back(axis, step);
        } else {
            scroll_forward(axis, step);
        }
    }
    return 0;
}

/* Is the strip wanted? The flag is what the original leaves in A. */
static bool strip_wanted(u32 flag, u16 *a)
{
    u8 state = rd8(flag);

    *a = W(HI(*a), state);
    return state == STRIP_WANTED;
}

/*
 * @routine C0:2102 MapBuildNewStrips
 * WHAT IT DOES: Builds in work RAM the columns and rows of tiles that the last
 * step of scrolling asked for, so that the vertical blank can send them.
 * HOW: A flag of 1 has its strip built and becomes 2. Layer 3 gets its row or
 * else its column. Of layers 1 and 2 the columns come first, and when layer
 * 2's column was built the rows are left for the next frame, which keeps the
 * work, and the sending, of one frame short.
 * WAITS: no.
 * Entry: the high byte of a is handed on. Exit: what the last routine called
 * handed back, or the last flag looked at.
 */
u16 MapBuildNewStrips(u16 a)
{
    if (strip_wanted(layer3_row_state, &a)) {
        a = MapLayer3BuildRow();
        inc8(layer3_row_state);
    } else if (strip_wanted(layer3_column_state, &a)) {
        a = MapLayer3BuildColumn();
        inc8(layer3_column_state);
    }

    if (strip_wanted(layer1_column_state, &a)) {
        a = MapLayer1BuildColumn();
        inc8(layer1_column_state);
    }
    if (strip_wanted(layer2_column_state, &a)) {
        a = MapLayer2BuildColumn();
        inc8(layer2_column_state);
        return a;
    }
    if (strip_wanted(layer1_row_state, &a)) {
        a = MapLayer1BuildRow();
        inc8(layer1_row_state);
    }
    if (strip_wanted(layer2_row_state, &a)) {
        a = MapLayer2BuildRow();
        inc8(layer2_row_state);
    }
    return a;
}
