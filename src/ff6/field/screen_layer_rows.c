/* The field screen's rows of layers and tilemaps: what each 8 lines show, and from where. */
#include "ff6.h"

/* The HDMA tables' entries: 27 of 3 bytes, the pointer after the line count. */
enum { TABLE_BYTES = 27 * 3 };

/* A set of tilemap settings: 8 lines of mosaic and the places of three layers. */
enum { LINE_BYTES = 4, SET_BYTES = 8 * LINE_BYTES };

/* The bit of a tilemap place that tells a layer's two pages apart. */
enum { OTHER_PAGE = 0x04 };

/* Eight lines of two bytes, by way of the work RAM port. */
static void put_eight_lines(u16 dest, u8 first, u8 second)
{
    wr16(WMADDL, dest);
    wr8(WMADDH, 0x7E);
    for (int line = 0; line < 8; line++) {
        wr8(WMDATA, first);
        wr8(WMDATA, second);
    }
}

/*
 * @routine C0:3A05 FieldLayersPointersInit
 * WHAT IT DOES: Has every row of the screen show the map's own choice of
 * layers, but the topmost row nothing at all.
 * HOW: Points the 27 entries of the layers table at the set in $8163, then the
 * first one at the empty set in $8173.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayersPointersInit(void)
{
    enum { MAP_LAYERS = 0x8163, NO_LAYERS = 0x8173 };

    for (u16 entry = rd16(zero_word); entry != TABLE_BYTES; entry += 3) {
        wr16(layers_table + 1 + entry, MAP_LAYERS);
    }
    wr16(layers_table + 1, NO_LAYERS);
}

/*
 * @routine C0:3A28 FieldLayersSetsInit
 * WHAT IT DOES: Builds the five sets of layers a row of the screen can show.
 * HOW: Each set is 8 lines of two bytes, the main screen's layers and the sub
 * screen's, sent through the work RAM port: $8173 nothing, $8183 layers 1 and
 * 3 (the dialogue window), $8193 everything (text over the map), $8163 the
 * map's own from $51 and $52, $81A3 layer 3 alone (text on black).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayersSetsInit(void)
{
    put_eight_lines(0x8173, 0x00, 0x00);
    put_eight_lines(0x8183, 0x05, 0x00);
    put_eight_lines(0x8193, 0x1F, 0x00);
    u8 main_screen = rd8(main_screen_layers);
    u8 sub_screen = rd8(sub_screen_layers);
    put_eight_lines(0x8163, main_screen, sub_screen);
    put_eight_lines(0x81A3, 0x04, 0x00);
}

/*
 * @routine C0:3EE7 FieldTilemapRowsInit
 * WHAT IT DOES: Builds the sets of tilemap settings a row of the screen can
 * use, and gives every row the map's own.
 * HOW: Points the 27 entries at the set in $8233, then fills six sets of 8
 * lines, each line four bytes: mosaic, then the tilemap places of layers 1, 2
 * and 3. $81B3 is the dialogue window (layer 1 its frame, layer 3 its text),
 * $81D3 the text alone over the map, $8213 and $8233 the map, the second with
 * mosaic allowed on every layer, $8253 the text below a cut off picture. In
 * $81F3 layer 1 is the frame too. $81B3 and $81F3 leave out layer 2's place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTilemapRowsInit(void)
{
    enum {
        MAP_SET = 0x8233,
        MOSAIC_LAYERS = 0x0F,
        FRAME_MAP = 0x40,
        TEXT_MAP = 0x44,
        LAYER1_MAP = 0x48,
        LAYER2_MAP = 0x50,
        LAYER3_MAP = 0x58,
        TEXT_BELOW = VER(tilemap_set_text_below, tilemap_set_text_below_jp),     /* the set at $8253 */
    };

    for (u16 entry = rd16(zero_word); entry != TABLE_BYTES; entry += 3) {
        wr16(tilemap_table + VER(1, 49) + entry, MAP_SET);
    }
    for (u16 line = rd16(zero_word); line != SET_BYTES; line += LINE_BYTES) {
        wr8(tilemap_set_window + line, 0);
        wr8(tilemap_set_text + line, 0);
        wr8(tilemap_set_map_plain + line, 0);
        wr8(TEXT_BELOW + line, 0);
        wr8(tilemap_set_window_mosaic + line, MOSAIC_LAYERS);
        wr8(tilemap_set_map + line, MOSAIC_LAYERS);

        wr8(tilemap_set_window + 1 + line, FRAME_MAP);
        wr8(tilemap_set_window_mosaic + 1 + line, FRAME_MAP);
        wr8(tilemap_set_map_plain + 1 + line, LAYER1_MAP);
        wr8(tilemap_set_map + 1 + line, LAYER1_MAP);
        wr8(tilemap_set_text + 1 + line, LAYER1_MAP);
        wr8(TEXT_BELOW + 1 + line, LAYER1_MAP);

        wr8(tilemap_set_text + 2 + line, LAYER2_MAP);
        wr8(tilemap_set_map_plain + 2 + line, LAYER2_MAP);
        wr8(tilemap_set_map + 2 + line, LAYER2_MAP);
        wr8(tilemap_set_text_below + VER(2, 50) + line, LAYER2_MAP);

        wr8(tilemap_set_window + 3 + line, TEXT_MAP);
        wr8(tilemap_set_text + 3 + line, TEXT_MAP);
        wr8(tilemap_set_window_mosaic + 3 + line, TEXT_MAP);
        wr8(TEXT_BELOW + 3 + line, TEXT_MAP);
        wr8(tilemap_set_map_plain + 3 + line, LAYER3_MAP);
        wr8(tilemap_set_map + 3 + line, LAYER3_MAP);
    }
}

/*
 * @routine C0:3F5E FieldLayer1FlipPage
 * WHAT IT DOES: Turns the screen to layer 1's other tilemap page, once the map
 * has been redrawn there.
 * HOW: Flips the page bit of the place kept in $058C and writes it into the
 * three sets that show the map's layer 1, all 8 lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayer1FlipPage(void)
{
    u16 line = rd16(zero_word);
    u8 place = rd8(layer1_tilemap_place) ^ OTHER_PAGE;
    wr8(layer1_tilemap_place, place);
    do {
        wr8(tilemap_set_map_plain + 1 + line, place);
        wr8(tilemap_set_map + 1 + line, place);
        wr8(tilemap_set_text + 1 + line, place);
        line += LINE_BYTES;
    } while (line != SET_BYTES);
}

/*
 * @routine C0:3F7E FieldLayer2FlipPage
 * WHAT IT DOES: Turns the screen to layer 2's other tilemap page.
 * HOW: As for layer 1, with the place kept in $058E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayer2FlipPage(void)
{
    u16 line = rd16(zero_word);
    u8 place = rd8(layer2_tilemap_place) ^ OTHER_PAGE;
    wr8(layer2_tilemap_place, place);
    do {
        wr8(tilemap_set_text + 2 + line, place);
        wr8(tilemap_set_map_plain + 2 + line, place);
        wr8(tilemap_set_map + 2 + line, place);
        line += LINE_BYTES;
    } while (line != SET_BYTES);
}

/*
 * @routine C0:3F9E FieldLayer3FlipPage
 * WHAT IT DOES: Turns the screen to layer 3's other tilemap page.
 * HOW: As for layer 1, with the place kept in $0590; only two sets show the
 * map's layer 3, as in the others it is the text.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLayer3FlipPage(void)
{
    u16 line = rd16(zero_word);
    u8 place = rd8(layer3_tilemap_place) ^ OTHER_PAGE;
    wr8(layer3_tilemap_place, place);
    do {
        wr8(tilemap_set_map_plain + 3 + line, place);
        wr8(tilemap_set_map + 3 + line, place);
        line += LINE_BYTES;
    } while (line != SET_BYTES);
}

/*
 * @routine C0:3FBA FieldAllLayersFlipPage
 * WHAT IT DOES: Turns the screen to the other tilemap page of all three layers
 * at once. Nothing calls it.
 * HOW: The three routines before it in one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldAllLayersFlipPage(void)
{
    wr8(layer1_tilemap_place, rd8(layer1_tilemap_place) ^ OTHER_PAGE);
    wr8(layer2_tilemap_place, rd8(layer2_tilemap_place) ^ OTHER_PAGE);
    wr8(layer3_tilemap_place, rd8(layer3_tilemap_place) ^ OTHER_PAGE);

    u16 line = rd16(zero_word);
    do {
        u8 place = rd8(layer1_tilemap_place);
        wr8(tilemap_set_map_plain + 1 + line, place);
        wr8(tilemap_set_map + 1 + line, place);
        wr8(tilemap_set_text + 1 + line, place);
        place = rd8(layer2_tilemap_place);
        wr8(tilemap_set_text + 2 + line, place);
        wr8(tilemap_set_map_plain + 2 + line, place);
        wr8(tilemap_set_map + 2 + line, place);
        place = rd8(layer3_tilemap_place);
        wr8(tilemap_set_map_plain + 3 + line, place);
        wr8(tilemap_set_map + 3 + line, place);
        line += LINE_BYTES;
    } while (line != SET_BYTES);
}

/*
 * @routine C0:4007 FieldTextMosaicFlicker
 * WHAT IT DOES: Gives each of the 8 lines in the set for text over the map a
 * random mosaic, so that the text would crackle. Nothing calls it.
 * HOW: Takes 8 bytes of the random table, starting at 4 times the frame
 * counter. One in four, $C0 and over, gives layer 3 a mosaic of size 1 to 4
 * from its bits 4 and 5, the others none.
 * WAITS: no.
 * Entry: a, only its high byte counts, the high byte of the place in the
 * table. Exit: nothing.
 */
void FieldTextMosaicFlicker(u16 a)
{
    enum { ONE_IN_FOUR = 0xC0, SIZE_BITS = 0x30, ON_LAYER_3 = 0x04 };

    u16 random = W(HI(a), rd8(field_frame_count_2) * 4);
    for (u16 line = rd16(zero_word); line != SET_BYTES; line += LINE_BYTES) {
        u8 mosaic = rd8(random_table + random);
        mosaic = mosaic >= ONE_IN_FOUR ? (mosaic & SIZE_BITS) | ON_LAYER_3 : 0;
        wr8(tilemap_set_text + line, mosaic);
        random++;
    }
}
