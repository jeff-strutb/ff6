/* Loading the sea floor's map, and the pictures of the second scene the events can ask for. */
#include "ff6.h"

enum { WORK_RAM = 0x7E, MAP_RAM = 0x7F };

/* Unpacks what the 24-bit pointer at `pointer` leads to. */
static void unpack(u32 pointer, u8 to_bank, u16 to)
{
    u8 part;

    for (part = 0; part < 3; part++) {
        wr8(world_unpack_from + part, rd8(pointer + part));
    }
    wr16(world_unpack_to, to);
    wr8(world_unpack_to + 2, to_bank);
    WorldUnpack();
}

/* Fills the high bytes of video memory from `at` on with the 0 at $7E:2000. */
static void clear_video(u16 at, u16 bytes)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, at);
    wr16(DMAP0, 0x1809); /* from a fixed place, to VMDATAL and VMDATAH in turn */
    wr16(A1T0L, PTR(tunnel_pictures));
    wr8(A1B0, WORK_RAM);
    wr16(DAS0L, bytes);
    wr8(MDMAEN, 1);
}

/*
 * @routine EE:8D48 WorldSeaFloorSetUp
 * WHAT IT DOES: Loads everything for the drift along the sea floor and starts the ride: music,
 * palettes, sprites, the floor's tiles and its map.
 * HOW: After a battle the direct page kept at $0A00 comes back, dark but fading in. Otherwise the
 * field's variables are put aside and the place in tiles at $1F60 becomes a place in dots. The
 * kind of view is 4. The music is one of two at EE:8397, by bit 0 of $1EB7, unless bit 4 of $1EB9
 * says that the running song stays. The layers' maps and tiles in video memory are cleared, the
 * packed data is unpacked to $7E:E000 (palettes), $2000, $2800 and $4800 (sprites), $6F50 (tiles)
 * and $7F:0000 (map), and the first piece of the map is drawn. Goes on into the main loop.
 * WAITS: as the main loop does.
 * Entry: the map asked for in $1F64, the place in $1F60. Exit: as the main loop.
 */
void WorldSeaFloorSetUp(void)
{
    enum { AFTER_BATTLE = 0x02, KEEP_SONG = 0x10, OTHER_SONG = 0x01, VIEW_SEA_FLOOR = 4 };
    u16 song_number;
    u8 song;

    wr8(INIDISP, 0x80);
    WorldClearRegisters();
    if (rd8(world_flags) & AFTER_BATTLE) {
        WorldDirectPageBack();
        wr8(world_brightness, 0);
        wr8(world_brightness_wanted, 0x0F);
    } else {
        WorldKeepFieldState();
        wr16(world_place_y, (rd16(world_party_place) >> 4) & 0x0FF0);
        wr16(world_place_x, (u16)(rd16(world_party_place) << 4) & 0x0FF0);
        wr8(world_centre_screen_x, 0x80);
        wr8(world_centre_screen_y, 0xD0);
    }
    wr8(world_picture_routines, 4);
    wr8(world_view_mode, VIEW_SEA_FLOOR);

    if (!(rd8(event_flags + 57) & KEEP_SONG)) {
        wr8(sound_command, 0x10);
        song_number = (rd8(event_flags + 55) & OTHER_SONG) ? 1 : 0;
        song = rd8(sea_floor_songs + song_number);
        wr8(song_now, song);
        wr8(sound_operand_1, song);
        wr8(sound_operand_2, 0xFF);
        SoundDoorRequest();
    }

    wr8(CGADSUB, 0xA3);
    wr8(tunnel_pictures, 0);
    wr8(tunnel_pictures + 1, 0);
    clear_video(0x5000, 0x4000);
    clear_video(0x4400, 0x1000);

    wr16(world_unpack_from, 0xE6BA); /* the palettes, packed at D8:E6BA */
    wr8(world_unpack_from + 2, 0xD8);
    wr16(world_unpack_to, 0xE000);
    wr8(world_unpack_to + 2, WORK_RAM);
    WorldUnpack();
    unpack(world_common_sprites, WORK_RAM, 0x2000);
    unpack(world_party_sprites_1, WORK_RAM, 0x2800);
    unpack(world_more_sprites, WORK_RAM, 0x4800);
    WorldSendSpriteGraphics();
    unpack(sea_floor_tiles_pointer, WORK_RAM, 0x6F50);
    WorldGroundTilesSend();
    unpack(sea_floor_map_pointer, MAP_RAM, 0x0000);
    WorldGroundLaySmall();
    WorldStartRide();
}

/*
 * @routine EE:8ED4 WorldSceneSecondSetUp
 * WHAT IT DOES: Loads the palettes and sprites for the second of the two scenes that events can
 * have the world program play, and starts it.
 * HOW: Sprite palettes 0 to 7 come from D2:EF00, the background's from the place EEB254 points
 * to, with the first colour black. Palette 6 is copied over palette 2, and then palette 0 over
 * palette 1. The sprites are unpacked to $7E:2800 and $4800 and sent to video memory. The jump at
 * $1500 is set to this scene's own vertical blank routine; its screen timer is not used.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void WorldSceneSecondSetUp(void)
{
    enum { SPRITE_COLOURS = 0x0300, PALETTES_BYTES = 0x0100, PALETTE_BYTES = 0x20 };
    u32 colours;
    u16 at;
    u8 part;

    MenuDoorD57F();
    wr8(INIDISP, 0x80);
    WorldClearRegisters();
    WorldKeepFieldState();
    wr8(world_centre_screen_x, 0x80);
    wr8(world_centre_screen_y, 0xD0);

    for (at = 0; at != PALETTES_BYTES; at += 2) {
        wr16(world_sprite_colors + at, rd16(world_color_sets + SPRITE_COLOURS + at));
    }
    for (at = 0; at != PALETTE_BYTES; at += 2) {
        wr16(world_sprite_colors + 64 + at, rd16(world_sprite_colors + 192 + at));
    }
    for (part = 0; part < 3; part++) {
        wr8(world_unpack_from + part, rd8(far_flight_colours_pointer + part));
    }
    colours = rd24(world_unpack_from);
    for (at = 0; at != PALETTES_BYTES; at += 2) {
        wr16(world_colours + at, rd16(colours + at));
    }
    wr16(world_colours, 0);
    for (at = 0; at != PALETTE_BYTES; at += 2) {
        wr16(world_sprite_colors + 32 + at, rd16(world_sprite_colors + at));
    }

    unpack(world_party_sprites_2, WORK_RAM, 0x2800);
    unpack(world_more_sprites, WORK_RAM, 0x4800);
    WorldSendSpriteGraphics();
    wr8(interrupt_jump_vblank, 0x5C); /* a long jump */
    wr16(interrupt_jump_vblank + 1, at_WorldPlainVblank);
    wr8(interrupt_jump_vblank + 3, 0xEE);
    WorldSceneFarFlight();
}
