/* Loading the two large world maps for the airship, the chocobo and the walking party. */
#include "ff6.h"

/* The first place of the drawing routines ($CA) and the way to travel ($20) take these. */
enum { AIRSHIP = 1, CHOCOBO = 2, WALKING = 3 };
enum { COLORS_SIZE = 0x0100 };
enum { TILES_KEPT = 0x08, MAP_KEPT = 0x04, STATE_KEPT = 0x02 };
/* Where the unpacked blocks go. */
enum {
    BACKDROP_AT = 0x7E2000,
    SPRITES_COMMON_AT = 0x7E2000,
    SPRITES_PARTY_AT = 0x7E2800,
    SPRITES_WORLD_AT = 0x7E4000,
    SPRITES_TRAVEL_AT = 0x7E4800,
    TILES_AT = 0x7E6F50,
    MAP_AT = 0x7F0000
};

/* The song: the one that plays if the script has fixed it, the special one if an event
   flag asks for it, otherwise one of four, by world and by another event flag. */
static void start_song(u32 songs)
{
    enum { PLAY = 0x10, FULL_VOLUME = 0xFF, SPECIAL_SONG = 0x19 };
    u8 song;

    wr8(sound_command, PLAY);
    wr8(sound_operand_2, FULL_VOLUME);
    if (rd8(event_flags + 57) & 0x10) {
        song = rd8(song_now);
    } else {
        if (rd8(event_flags + 55) & 0x08) {
            song = SPECIAL_SONG;
        } else {
            u16 choice = (u16)((rd8(map_number_with_flags) & 0x03) * 2);
            if (rd8(event_flags + 55) & 0x01) {
                choice++;
            }
            song = rd8(songs + choice);
        }
        wr8(song_now, song);
    }
    wr8(sound_operand_1, song);
    SoundDoorRequest();
}

/* The colors of the ground, 128 of them, for the first or the second world.
   `world` is $1F64, 0 for the first. */
static void load_ground_colors(u8 world)
{
    u16 from = world ? COLORS_SIZE : 0;
    u16 i;

    for (i = 0; i != COLORS_SIZE; i += 2) {
        wr16(world_colours + i, rd16(world_color_sets + from + i));
    }
}

/* The colors of the sprites, laid out the same way behind the others. */
static void load_sprite_colors(void)
{
    u16 from = rd8(map_number_with_flags) ? 3 * COLORS_SIZE : 2 * COLORS_SIZE;
    u16 i;

    for (i = 0; i != COLORS_SIZE; i += 2) {
        wr16(world_sprite_colors + i, rd16(world_color_sets + from + i));
    }
}

/* Unpacks the block a three-byte pointer in ROM names. */
static void unpack(u32 pointer, u32 to)
{
    u32 packed = rd24(pointer);

    wr8(world_unpack_from, (u8)packed);
    wr8(world_unpack_from + 1, (u8)(packed >> 8));
    wr8(world_unpack_from + 2, (u8)(packed >> 16));
    wr16(world_unpack_to, PTR(to));
    wr8(world_unpack_to + 2, BANK(to));
    WorldUnpack();
}

static void unpack_for_world(u32 first_world, u32 second_world, u32 to)
{
    unpack(rd8(map_number_with_flags) ? second_world : first_world, to);
}

/* The layers above the horizon, for those who see one: pictures, then their arrangement. */
static void load_backdrop(void)
{
    unpack(backdrop_tiles_pointer, BACKDROP_AT);
    WorldSendLayerGraphics();
    unpack(backdrop_map_pointer, BACKDROP_AT);
    WorldSendLayerMaps();
}

/* The ground's tiles and the map, each left alone once if it is still there from before;
   then the part of the map around the party is laid out. */
static void load_ground(void)
{
    u8 flags = rd8(world_flags);

    if (flags & TILES_KEPT) {
        wr8(world_flags, (u8)(flags & ~TILES_KEPT));
    } else {
        unpack_for_world(world_tiles_packed_1, world_tiles_packed_2, TILES_AT);
        WorldGroundTilesSend();
        WorldFetchSea();
    }

    flags = rd8(world_flags);
    if (flags & MAP_KEPT) {
        wr8(world_flags, (u8)(flags & ~MAP_KEPT));
    } else {
        unpack_for_world(world_map_packed_1, world_map_packed_2, MAP_AT);
        WorldApplyMapChanges();
    }
    WorldGroundLayLarge();
}

/* The party's place in dots, 16 to a tile, from its tile. */
static void place_in_dots(u16 within_tile)
{
    wr16(world_place_y, (u16)((rd16(world_party_place) >> 4 & 0x0FF0) + within_tile));
    wr16(world_place_x, (u16)((rd16(world_party_place) << 4 & 0x0FF0) + within_tile));
}

/*
 * @routine EE:8422 WorldLoadAirship
 * WHAT IT DOES: Loads the world map for flying over it and starts it.
 * HOW: Darkens the screen and resets the picture unit. Coming back from a battle or the
 * like (bit 1 of $11F6) the kept direct page is put back; otherwise the present one is put
 * aside and the place is worked out from the party's tile. Then the song, the colors, the
 * packed pictures, tiles and map, and four pairs of numbers from 0 to 63 at $0B00, taken
 * from the random table: a pair begins with the byte the one before ended on. The
 * special song can never play here, as its flag was cleared at the start.
 * WAITS: as the world map does; it returns when the party leaves it.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoadAirship(void)
{
    u8 random_place;
    u16 pair;

    wr8(INIDISP, 0x80);
    WorldClearRegisters();
    clear8(event_flags + 55, 0x08);
    if (rd8(world_flags) & STATE_KEPT) {
        WorldDirectPageBack();
    } else {
        WorldKeepFieldState();
        place_in_dots(0);
        wr8(world_centre_screen_x, 0x80);
        wr8(world_centre_screen_y, 0xD0);
    }
    wr8(world_picture_routines, AIRSHIP);
    wr8(world_view_mode, AIRSHIP);
    wr8(world_picture_work + 2, 1);
    start_song(world_songs_airship);
    load_ground_colors(rd8(map_number_with_flags));
    load_sprite_colors();

    load_backdrop();
    unpack(world_common_sprites, SPRITES_COMMON_AT);
    unpack_for_world(world_party_sprites_1, world_party_sprites_2, SPRITES_PARTY_AT);
    unpack_for_world(world_sprites_1, world_sprites_2, SPRITES_WORLD_AT);
    WorldApplyColourChange();
    unpack(world_more_sprites, SPRITES_TRAVEL_AT);
    WorldSendSpriteGraphics();
    load_ground();

    random_place = (u8)(rd8(field_random_index) + 3);
    wr8(field_random_index, random_place);
    for (pair = 0; pair != 0x10; pair += 4) {
        wr8(sky_enemy_places + pair, rd8(random_table + random_place) & 0x3F);
        wr8(sky_enemy_places + 1 + pair, 0);
        random_place++;
        wr8(sky_enemy_places + 2 + pair, rd8(random_table + random_place) >> 2);
        wr8(sky_enemy_places + 3 + pair, 0);
    }
    WorldStartRide();
}

/* Sends the leader's riding pictures to video memory, two rows of sprites, and the
   leader's colors to the sprite colors. $11FB is whose pictures, $11FC whose colors. */
static void load_rider(void)
{
    enum { PICTURES = 0xD50180, SET_SIZE_LOW = 0xA0, SET_SIZE_HIGH = 0x16 };
    u16 i, from, product;
    u32 pictures;
    u8 low, high;

    /* Number times $16A0, in two goes, plus the first set's address. */
    wr8(world_scratch_long_1, 0);
    wr8(world_scratch_long_1 + 1, 0);
    wr8(world_scratch_long_1 + 2, 0);
    wr8(WRMPYA, rd8(world_leader_pictures));
    wr8(WRMPYB, SET_SIZE_LOW);
    product = rd16(RDMPYL);
    wr8(WRMPYB, SET_SIZE_HIGH);
    low = rd8(RDMPYL);
    high = rd8(RDMPYH);
    pictures = PICTURES + product + ((u32)W(high, low) << 8);
    wr8(world_scratch_long_1, (u8)pictures);
    wr8(world_scratch_long_1 + 1, (u8)(pictures >> 8));
    wr8(world_scratch_long_1 + 2, (u8)(pictures >> 16));

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x6AC0);
    for (i = 0; i != 0x0040; i += 2) {
        wr16(VMDATAL, rd16(rd24(world_scratch_long_1) + i));
    }
    wr16(VMADDL, 0x6BC0);
    for (i = 0x00C0; i != 0x0100; i += 2) {
        wr16(VMDATAL, rd16(rd24(world_scratch_long_1) + i));
    }

    from = (u16)((rd8(world_leader_colors) & 0x07) << 5);
    for (i = 0; i != 0x0020; i += 2) {
        wr16(world_sprite_colors + 64 + i, rd16(object_colour_sets + from + i));
    }
}

/*
 * @routine EE:86CC WorldLoadChocobo
 * WHAT IT DOES: Loads the world map for riding over it on a chocobo and starts it.
 * HOW: Darkens the screen, puts the direct page aside and resets the picture unit. The
 * heading, in degrees with the top bit set as a sign that it is new, is 90 times bits 13
 * and 14 of the map's word taken as 0, 2, 4 or 6. The party stands in the middle of its tile.
 * Then the song, the colors, the packed pictures, tiles and map, and the leader's own
 * pictures and colors.
 * WAITS: as the world map does; it returns when the party leaves it.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoadChocobo(void)
{
    wr8(INIDISP, 0x80);
    WorldKeepFieldState();
    WorldClearRegisters();
    start_song(world_songs_chocobo);

    wr8(WRMPYA, (u8)((rd16(map_number_with_flags) & 0x6000) >> 12));
    wr8(WRMPYB, 90);
    wr16(world_start_heading, rd16(RDMPYL) | 0x8000);
    wr16(world_start_height, 0);
    place_in_dots(8);
    load_ground_colors(rd8(map_number_with_flags));
    load_sprite_colors();

    load_backdrop();
    unpack(world_common_sprites, SPRITES_COMMON_AT);
    unpack(world_chocobo_sprites, SPRITES_PARTY_AT);
    unpack_for_world(world_sprites_1, world_sprites_2, SPRITES_WORLD_AT);
    WorldApplyColourChange();
    unpack(world_more_chocobo_sprites, SPRITES_TRAVEL_AT);
    WorldSendSpriteGraphics();
    load_ground();

    wr8(world_picture_routines, CHOCOBO);
    wr8(world_view_mode, CHOCOBO);
    wr8(world_centre_screen_x, 0x80);
    wr8(world_centre_screen_y, 0xD0);
    load_rider();
    WorldStartRide();
}

/*
 * @routine EE:89E0 WorldLoadWalking
 * WHAT IT DOES: Loads the world map for walking on it and starts it.
 * HOW: Like the other two without the layers above the horizon. The party's place is kept in
 * 256ths of a tile in $DF and $E1, and in dots in $34 and $38. The first sixteen sprite
 * colors are copied to the next sixteen by overlapping words; the last word reaches one byte
 * further, so the low byte of color 32 becomes that of color 0. The leader stands
 * facing the way in $1F68.
 * WAITS: as the world map does; it returns when the party leaves it.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoadWalking(void)
{
    u16 tile, i;
    u8 world, facing;

    wr8(INIDISP, 0x80);
    WorldKeepFieldState();
    WorldClearRegisters();
    start_song(world_songs_walking);

    wr16(world_buttons_new, 0);
    tile = rd16(world_party_place);
    wr8(world_party_place_x + 1, LO(tile));
    wr8(world_party_place_y + 1, HI(tile));
    wr16(world_place_x, rd16(world_party_place_x) >> 4);
    wr16(world_place_y, rd16(world_party_place_y) >> 4);
    world = rd8(map_number_with_flags);
    if (world) {
        wr8(world_unpack_from, world); /* a leftover: the unpacking below writes over it */
    }
    load_ground_colors(world);
    load_sprite_colors();

    unpack(world_common_sprites, SPRITES_COMMON_AT);
    unpack_for_world(world_party_sprites_1, world_party_sprites_2, SPRITES_PARTY_AT);
    unpack_for_world(world_sprites_1, world_sprites_2, SPRITES_WORLD_AT);
    WorldApplyColourChange();
    unpack(world_more_sprites, SPRITES_TRAVEL_AT);
    WorldSendSpriteGraphics();
    load_ground();

    for (i = 0; i != 0x0020; i += 4) {
        wr16(world_sprite_colors + 32 + i, rd16(world_sprite_colors + i));
        wr16(world_sprite_colors + 33 + i, rd16(world_sprite_colors + 1 + i));
        wr16(world_sprite_colors + 34 + i, rd16(world_sprite_colors + 2 + i));
        wr16(world_sprite_colors + 35 + i, rd16(world_sprite_colors + 3 + i));
    }

    wr16(world_map_number, rd16(map_number_with_flags));
    facing = rd8(return_facing);
    wr8(world_party_facing, facing);
    wr8(world_leader_pose, rd8(world_walk_poses + (u8)(facing << 2)));
    wr8(world_picture_routines, WALKING);
    wr8(world_view_mode, WALKING);
    wr8(world_centre_screen_x, 0x80);
    wr8(world_centre_screen_y, 0x70);
    WorldStartWalk();
}
