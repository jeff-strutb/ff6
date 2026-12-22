/* The world map's script on foot: a castle that sinks into the ground or comes up, in clouds of dust. */
#include "ff6.h"

/*
 * Objects are drawn from records of 8 bytes at $B5D0: picture, place across and
 * place down, a word each. The castle is record 9, the six clouds are records 1
 * to 6. $F1 is the castle's height on the screen in 256ths of a dot, so $F2 is the
 * dot. $EF counts the frames.
 *
 * A cloud's own record at $B660 has 6 bytes: place across, place down, picture,
 * the time until the next picture, how fast that time runs, and how far it shakes.
 */
enum { CONTINUED = 0x04 };
enum { CASTLE_TOP = 0x6400, CASTLE_FIRST_RISE = 0x8B00, CASTLE_BOTTOM = 0x8C00, CASTLE_SPEED = 0x0020 };
enum { CLOUD_SIZE = 6, CLOUDS_SIZE = 6 * CLOUD_SIZE, OBJECT_SIZE = 8, OBJECTS_SIZE = 6 * OBJECT_SIZE };

static void begin_castle(u16 height)
{
    u16 i;

    wr16(world_next_map_flags, height);
    wr8(world_script_count, 0);
    for (i = 0; i != CLOUDS_SIZE; i += 2) {
        wr16(world_picture_records + i, rd16(world_dust_clouds_start + i));
    }
    set8(world_party_state, CONTINUED);
    WorldSpriteSizesFlight();
}

static void draw_castle(void)
{
    u8 frame, shake, height;

    wr8(world_picture_list + 76, rd8(world_next_map_flags + 1));
    inc8(world_script_count);
    frame = LO(rd16(world_script_count));
    shake = rd8(world_sine_table + frame) & 0x03;
    if (shake == 3) {
        shake = 1;
    }
    wr8(world_picture_list + 74, (u8)(shake + 0x76));
    height = rd8(world_next_map_flags + 1);
    wr8(world_picture_list + 72, (u8)(((u8)(height - HI(CASTLE_TOP)) >> 3) + 0x2E));
}

static void draw_clouds(void)
{
    u16 cloud, object = 0;

    for (cloud = 0; cloud != CLOUDS_SIZE; cloud += CLOUD_SIZE) {
        u8 value = rd8(world_picture_records + cloud);
        u16 time;

        value = (u8)(value + rd8(world_picture_records + 5 + cloud));
        wr8(world_picture_list + 10 + object, value);
        wr8(world_picture_list + 12 + object, rd8(world_picture_records + 1 + cloud));
        wr8(world_picture_list + 8 + object, (u8)(rd8(world_picture_records + 2 + cloud) + 0x33));

        time = rd8(world_picture_records + 3 + cloud);
        time += rd8(world_picture_records + 4 + cloud);
        wr8(world_picture_records + 3 + cloud, (u8)time);
        if (time > 0xFF) {
            wr8(world_picture_records + 2 + cloud, (rd8(world_picture_records + 2 + cloud) + 1) & 0x03);
            value = rd8(world_script_count);
            wr8(world_picture_records + 5 + cloud, rd8(world_sine_table + value) & 0x01);
        }
        object += OBJECT_SIZE;
    }
}

/* Moves the 23 sprites of the castle and its clouds below the screen. */
static void hide_castle_sprites(void)
{
    u16 sprite;

    for (sprite = 0x00D0; sprite != 0x012C; sprite += 4) {
        wr8(world_sprites + 1 + sprite, 0xE0);
    }
}

/*
 * @routine EE:7F7F WorldWalkScriptCastleDive
 * WHAT IT DOES: Command $FD: a building, by the look of it the castle that dives into the
 * desert, sinks into the ground behind six clouds of dust.
 * HOW: The first frame loads the clouds from their table and sets the sprites' sizes. Each
 * frame draws the castle at the height in $F2, shaken by 0 to 2 dots with the low bits of a
 * sine table, one picture further for every 8 dots; draws the clouds, each with four
 * pictures in turn; then sinks by an eighth of a dot. After 320 frames, 40 dots lower, bit
 * 2 of $E7 is cleared, the sprites' sizes are put back and the object records cleared. The
 * frame count in $EF is left at $40, where a walk or a pause would find it as its own count.
 * WAITS: no; the command lasts 320 frames.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptCastleDive(void)
{
    u16 height;

    if (!(rd8(world_party_state) & CONTINUED)) {
        begin_castle(CASTLE_TOP);
    }
    draw_castle();
    draw_clouds();

    height = (u16)(rd16(world_next_map_flags) + CASTLE_SPEED);
    wr16(world_next_map_flags, height);
    if (height >= CASTLE_BOTTOM) {
        clear8(world_party_state, CONTINUED);
        WorldSpriteSizesMap();
        WorldPicturesClear();
        hide_castle_sprites();
    }
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:808A WorldWalkScriptCastleRise
 * WHAT IT DOES: Command $FE: the same building comes up out of the ground.
 * HOW: As WorldWalkScriptCastleDive from the bottom up, an eighth of a dot a frame, until it is
 * above its resting height. At the end only the pictures of the six clouds are cleared;
 * the castle's own record stays, and so do the sprites' sizes and $EF, at $39.
 * WAITS: no; the command lasts 313 frames.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptCastleRise(void)
{
    u16 height;

    if (!(rd8(world_party_state) & CONTINUED)) {
        begin_castle(CASTLE_FIRST_RISE);
    }
    draw_castle();
    draw_clouds();

    height = (u16)(rd16(world_next_map_flags) - CASTLE_SPEED);
    wr16(world_next_map_flags, height);
    if (height < CASTLE_TOP) {
        u16 object;

        for (object = 0; object != OBJECTS_SIZE; object += OBJECT_SIZE) {
            wr16(world_picture_list + 8 + object, 0);
        }
        clear8(world_party_state, CONTINUED);
        hide_castle_sprites();
    }
    WorldWalkScriptFrameDone();
}
