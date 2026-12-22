/*
 * Overlay sprites: pieces of the map that are drawn over the leader, such as
 * what stands in front of him. Each map tile can name one of 16 sprite
 * pictures; up to four are shown on the tiles the leader touches.
 */
#include "ff6.h"

enum { FIRST_PICTURE = 0xC0, NO_COVER = 0xFF, OFF_SCREEN = 0xEF, SPRITES_END = 0x10, TWO_LEVELS = 0x04 };

/*
 * @routine C0:C723 MapLoadOverlay
 * WHAT IT DOES: Makes the map's overlay ready: which tiles have one, and the pictures.
 * HOW: Unpacks the map's list, then copies the 16 pictures it names to video memory.
 * WAITS: no.
 * Entry: the accumulator (high byte only). Exit: 0.
 */
u16 MapLoadOverlay(u16 a)
{
    return MapCopyOverlayPictures(MapUnpackOverlay(a));
}

/*
 * @routine C0:C72A MapCopyOverlayPictures
 * WHAT IT DOES: Copies the map's 16 overlay pictures, 16 by 16 dots each, to the sprite tiles in
 * video memory.
 * HOW: Each byte of the list at $0633 chooses a picture, and a picture is four offsets into the
 * 8 by 8 tiles at C0:E2A0. These hold one bit a dot: eight bytes go into the first plane, and the
 * other three planes are filled with 0. The video addresses come from a table of 64 words
 * right after the routine.
 * WAITS: no; the screen must be off.
 * Entry: the accumulator, whose high byte (0 in the game) goes into the first picture's
 * offset. Exit: 0.
 */
u16 MapCopyOverlayPictures(u16 a)
{
    enum { VIDEO_ADDRESSES = VER(0xC0C800, 0xC0C732), PICTURE_TILES = 0xC0EEA0, PICTURES = 16 };
    u8 high = HI(a);
    u16 picture, quarter, tile;
    int row;

    wr8(VMAIN, 0x80);
    wr16(field_scratch_pointer_2, PTR(VIDEO_ADDRESSES));
    wr8(field_scratch_pointer_2 + 2, BANK(VIDEO_ADDRESSES));
    picture = rd16(zero_word);
    do {
        u16 number = W(high, rd8(map_overlay_pictures + picture));

        wr16(field_scratch_pointer, (u16)((number << 3) + PTR(PICTURE_TILES)));
        wr8(field_scratch_pointer + 2, BANK(PICTURE_TILES));
        quarter = rd16(zero_word);
        do {
            wr16(VMADDL, rd16(rd24(field_scratch_pointer_2)));
            tile = rd16(rd24(field_scratch_pointer) + quarter);
            for (row = 0; row < 8; row++) {
                wr8(VMDATAL, rd8(overlay_tiles + tile + row));
                wr8(VMDATAH, 0);
            }
            for (row = 0; row < 8; row++) {
                wr8(VMDATAL, 0);
                wr8(VMDATAH, 0);
            }
            wr16(field_scratch_pointer_2, (u16)(rd16(field_scratch_pointer_2) + 2));
            quarter = (u16)(quarter + 2);
        } while (quarter != 8);
        high = 0;
        picture++;
    } while (picture != PICTURES);
    return 0;
}

/*
 * @routine C0:C880 MapUnpackOverlay
 * WHAT IT DOES: Unpacks the map's overlay list to $0633: 16 picture numbers, then one byte for
 * each of the 256 kinds of map tile.
 * HOW: The number at $0531 chooses a word of the table at C0:F4A0, an offset from C0:F500. The
 * unpacker is given its two 24-bit pointers at $F3 and $F6.
 * WAITS: no.
 * Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the
 * accumulator from the unpacker.
 */
u16 MapUnpackOverlay(u16 a)
{
    enum { PACKED = 0xC0F500, LIST = 0x000633 };
    u16 entry = W(HI(a), rd8(map_overlay_number) << 1);

    wr16(unpack_source, (u16)(rd16(overlay_list_offsets + entry) + PTR(PACKED)));
    wr8(unpack_source + 2, BANK(PACKED));
    wr16(unpack_target, PTR(LIST));
    wr8(unpack_target + 2, BANK(LIST));
    return FieldUnpack();
}

/* A sprite at the leader's place plus an offset from a table: across, then down. */
static void put_place(u32 across_offset, u32 down_offset)
{
    u8 at = rd8(field_scratch_7);

    wr8(WMDATA, (u8)(at + rd8(across_offset)));
    at = rd8(field_scratch_8);
    wr8(WMDATA, (u8)(at + rd8(down_offset)));
}

/* The picture and attributes chosen in $1B and $1A. */
static u8 put_choice(void)
{
    u8 attributes;

    wr8(WMDATA, rd8(field_scratch_1 + 1));
    attributes = rd8(field_scratch_1);
    wr8(WMDATA, attributes);
    return attributes;
}

/* Picture 0 is not shown. */
static void choose_nothing(void)
{
    wr8(field_scratch_1, 1);
    wr8(field_scratch_1 + 1, 0);
}

/* The overlay of a kind of tile: low six bits the picture, top two the flips.
   Bit 0 of the attributes sends the sprite behind the characters. */
static void choose_cover(u16 tile, bool behind)
{
    u8 cover = rd8(map_overlay_tiles + tile);

    if (cover == NO_COVER) {
        choose_nothing();
        return;
    }
    wr8(field_scratch_1, cover);
    wr8(field_scratch_1 + 1, (u8)((cover & 0x3F) + FIRST_PICTURE));
    wr8(field_scratch_1, (u8)((rd8(field_scratch_1) & 0xC0) + (behind ? 1 : 0)));
}

/* Whether the tile above covers the head of somebody who stands on a tile of the given level. */
static bool tile_above_covers(u8 level, u32 properties_place)
{
    u8 above = rd8(properties_place);

    if (level == 2) {
        return (above & 0x07) != 1;
    }
    if (level == 3) {
        return above == 0xF7 || (above & 0x02) != 0;
    }
    return above == 0xF7 || (above & 0x07) == 1;
}

/* On stairs: three sprites from the nine bytes the direction has in the table, the fourth unused. */
static void put_stair_overlay(u8 direction)
{
    u16 entry;
    int piece, i;

    wr8(field_scratch_1, direction);
    entry = (u8)((u8)(direction << 3) + rd8(field_scratch_1));
    wr8(field_scratch_1, (u8)entry);
    for (piece = 0; piece < 3; piece++) {
        u16 tile;
        u8 properties, cover, picture = 0;
        bool covers = true;

        put_place(overlay_stair_pieces + entry, overlay_stair_pieces + 1 + entry);
        tile = rd8(tiles_round_leader + rd8(overlay_stair_pieces + 2 + entry));
        properties = rd8(tile_floors + tile);
        if (properties & TWO_LEVELS) {
            covers = rd8(party_level) != 1;
        }
        if (covers) {
            cover = rd8(map_overlay_tiles + tile);
            if (cover != NO_COVER) {
                picture = (u8)((cover & 0x3F) + FIRST_PICTURE);
            }
        }
        wr8(WMDATA, picture);
        wr8(WMDATA, rd8(map_overlay_tiles + tile) & 0xC0);
        entry = (u16)(entry + 3);
    }
    for (i = 0; i < 4; i++) {
        wr8(WMDATA, OFF_SCREEN);
    }
}

/*
 * @routine C0:C8A5 MapPlaceOverlaySprites
 * WHAT IT DOES: Chooses the overlay sprites for the tiles the leader touches and writes the
 * four of them (across, down, picture, attributes) at $0763.
 * HOW: Only while the leader is moved by the player. His place on the screen goes in $26 and
 * $28. On stairs ($B8 bits 6 and 7) that have one level, standing still or moving in one of the
 * diagonal ways, the three pieces come from the nine byte entries at C0:C9ED. Otherwise the
 * four are: the tile he goes to, the one above it, and two more that depend on the way he moves
 * ($087E), from the table at C0:CC7D; a list of tile numbers around him is at $A3.
 * A tile with two levels (bit 2 of its properties) covers nobody on its upper level and
 * lies behind somebody on its lower one; for the tiles above, the properties decide.
 * An unused sprite has picture 0.
 * WAITS: no.
 * Entry: the accumulator (its high byte is handed back when there is nothing to do). Exit: the
 * accumulator: the movement kind looked at, $EF from the stairs, or the last attributes.
 */
u16 MapPlaceOverlaySprites(u16 a)
{
    enum { MOVED_BY_PLAYER = 2, SPRITES = 0x7E0763, STAIRS = 0xC0 };
    u16 leader, tile, pieces, place, scroll;
    u8 kind, direction, level;

    leader = rd16(leader_object);
    kind = rd8(object_movement + leader) & 0x0F;
    if (kind != MOVED_BY_PLAYER) {
        return W(HI(a), kind);
    }
    place = rd16(object_y + leader);
    scroll = rd16(layer1_scroll_y);
    wr16(field_scratch_8, (u16)(place - scroll - 1));
    place = rd16(object_x + leader);
    scroll = rd16(layer1_scroll_x);
    wr16(field_scratch_7, (u16)(place - scroll + 8));
    (void)rd8(field_scratch_7 + 1);    /* looked at and not used */
    (void)rd8(field_scratch_8 + 1);
    wr8(WMADDH, BANK(SPRITES));
    wr16(WMADDL, PTR(SPRITES));

    if (rd8(leader_tile_floors) & STAIRS) {
        if (rd8(leader_tile_floors) & TWO_LEVELS) {
            (void)rd8(party_level);    /* compared with 1, and the same done either way */
        } else {
            direction = rd8(object_direction + leader);
            if (direction == 0 || direction >= 5) {
                put_stair_overlay(direction == 0 ? 0 : (u8)(direction - 4));
                return OFF_SCREEN;
            }
        }
    }

    /* The tile itself. */
    if (rd8(leader_tile_floors) & TWO_LEVELS) {
        if (rd8(party_level) == 1) {
            choose_nothing();
        } else {
            choose_cover(rd8(tiles_round_leader + 7), true);
        }
    } else {
        choose_cover(rd8(tiles_round_leader + 7), false);
    }
    if (rd8(scroll_speed_1_x + 1) & 0x80) {
        wr8(field_scratch_7, (u8)(rd8(field_scratch_7) + 0x10));
    }
    wr8(WMDATA, rd8(field_scratch_7));
    if (rd8(scroll_speed_1_y + 1) & 0x80) {
        wr8(field_scratch_8, (u8)(rd8(field_scratch_8) + 0x10));
    }
    wr8(WMDATA, rd8(field_scratch_8));
    (void)put_choice();

    /* The tile above it. */
    if (rd8(leader_tile_floors) & TWO_LEVELS) {
        if (rd8(party_level) == 1) {
            choose_nothing();
        } else {
            choose_cover(rd8(tiles_round_leader + 4), true);
        }
    } else {
        level = rd8(leader_tile_floors) & 0x03;
        if (tile_above_covers(level, tile_above_leader_floors)) {
            choose_cover(rd8(tiles_round_leader + 4), false);
        } else {
            choose_nothing();
        }
    }
    wr8(WMDATA, rd8(field_scratch_7));
    wr8(WMDATA, (u8)(rd8(field_scratch_8) - 0x10));
    (void)put_choice();

    /* The first of the two that depend on the way he moves. */
    leader = rd16(leader_object);
    pieces = rd8(overlay_move_offsets + rd8(object_direction + leader));
    wr16(field_scratch_pointer, pieces);
    if (rd8(object_direction + leader) == 0) {
        choose_nothing();
    } else {
        u8 properties;

        tile = rd8(DP(tiles_round_leader, rd8(overlay_move_pieces + 2 + pieces)));
        properties = rd8(tile_floors + tile);
        wr8(field_scratch_3, properties);
        if (!(properties & TWO_LEVELS)) {
            (void)rd8(leader_tile_floors);    /* looked at, and the same done either way */
            choose_cover(tile, false);
        } else {
            bool on_top;

            if (rd8(leader_tile_floors) & TWO_LEVELS) {
                on_top = rd8(party_level) == 1;
            } else {
                on_top = (rd8(leader_tile_floors) & 0x03) == 1;
            }
            if (on_top) {
                choose_nothing();
            } else {
                choose_cover(tile, true);
            }
        }
    }
    pieces = rd16(field_scratch_pointer);
    put_place(overlay_move_pieces + pieces, overlay_move_pieces + 1 + pieces);
    (void)put_choice();

    /* The second, the tile above the first. */
    leader = rd16(leader_object);
    if (rd8(object_direction + leader) == 0) {
        choose_nothing();
    } else {
        tile = rd8(DP(tiles_round_leader, rd8(overlay_move_pieces + 5 + pieces)));
        if (rd8(field_scratch_3) & TWO_LEVELS) {
            level = rd8(leader_tile_floors) & 0x07;
            if (level == 1 || (level != 2 && rd8(party_level) == 1)) {
                choose_nothing();
            } else {
                choose_cover(tile, true);
            }
        } else {
            level = rd8(field_scratch_3) & 0x03;
            if (tile_above_covers(level, tile_floors + tile)) {
                choose_cover(tile, false);
            } else {
                choose_nothing();
            }
        }
    }
    pieces = rd16(field_scratch_pointer);
    put_place(overlay_move_pieces + 3 + pieces, overlay_move_pieces + 4 + pieces);
    return put_choice();
}

/* How far the screen has scrolled into a tile: 0 to 15, or 1 to 16 while it moves right or down. */
static u8 scroll_in_tile(u32 speed_place, u32 scroll_place)
{
    u8 speed = rd8(speed_place);
    u8 scroll = rd8(scroll_place);

    if (speed != 0 && speed < 0x80) {
        return (u8)(((scroll - 1) & 0x0F) + 1);
    }
    return scroll & 0x0F;
}

/*
 * @routine C0:CC95 MapDrawOverlaySprites
 * WHAT IT DOES: Puts the four overlay sprites in the sprite table, moved along with the scroll
 * since they were chosen.
 * HOW: Each has a slot in front of the characters ($03E0) and one behind ($04A0). Bit 0 of its
 * attributes says which one is used; the other is moved off the screen. A sprite with picture 0
 * is left out, and its two slots stay as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapDrawOverlaySprites(void)
{
    u16 i = rd16(zero_word);

    do {
        u8 offset, at;

        offset = scroll_in_tile(scroll_speed_1_x + 1, layer1_scroll_x);
        wr8(field_scratch_1, (u8)(rd8(overlay_sprites + i) - offset));
        offset = scroll_in_tile(scroll_speed_1_y + 1, layer1_scroll_y);
        at = (u8)(rd8(overlay_sprites + 1 + i) - offset);
        wr8(field_scratch_1 + 1, (u8)(at - rd8(shake_objects)));
        if (rd8(overlay_sprites + 2 + i) != 0) {
            if (!(rd8(overlay_sprites + 3 + i) & 0x01)) {
                wr8(sprite_table + 224 + i, rd8(field_scratch_1));
                wr8(sprite_table + 225 + i, rd8(field_scratch_1 + 1));
                wr8(sprite_table + 226 + i, rd8(overlay_sprites + 2 + i));
                wr8(sprite_table + 227 + i, rd8(overlay_sprites + 3 + i) & 0xCE);
                wr8(sprite_table + 417 + i, OFF_SCREEN);
            } else {
                wr8(sprite_table + 416 + i, rd8(field_scratch_1));
                wr8(sprite_table + 417 + i, rd8(field_scratch_1 + 1));
                wr8(sprite_table + 418 + i, rd8(overlay_sprites + 2 + i));
                wr8(sprite_table + 419 + i, rd8(overlay_sprites + 3 + i) & 0xCE);
                wr8(sprite_table + 225 + i, OFF_SCREEN);
            }
        }
        i = (u16)(i + 4);
    } while (i != SPRITES_END);
}

/*
 * @routine C0:CD2C MapHideOverlaySprites
 * WHAT IT DOES: Switches the four overlay sprites off until they are next chosen.
 * HOW: Sets each one's picture to 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MapHideOverlaySprites(void)
{
    wr8(overlay_sprites + 2, 0);
    wr8(overlay_sprites + 6, 0);
    wr8(overlay_sprites + 10, 0);
    wr8(overlay_sprites + 14, 0);
    return 0;
}
