/* How the world map's screen goes dark: for a battle, for leaving, and the coarse pixels of a step's harm. */
#include "ff6.h"

enum {
    SOUND_BATTLE = 0xC1,
    FADE_ASKED = 0x80      /* in $E8 */
};

/* Asks the sound program for sound effect number `number`. */
static void play_sound(u8 number)
{
    wr8(APUIO2, 0x80);
    wr8(APUIO1, number);
    wr8(APUIO0, 0x18);
}

/* Waits until the vertical blank interrupt has marked a new frame. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) { }
    wr8(world_frames_passed, 0);
}

/* Takes up to `step` off the brightness. */
static void darken(u8 step)
{
    u8 brightness = rd8(world_brightness);

    while (step != 0 && brightness != 0) {
        brightness--;
        step--;
    }
    wr8(world_brightness, brightness);
}

/* What each frame in the air needs of the picture: its mode, the color arithmetic of the world it
   is, and the screen line at which the ground begins. */
static void set_up_flight_picture(void)
{
    enum { TRENCH_MAP = 2 };

    wr8(BGMODE, 0x02);
    wr8(CGADSUB, rd8(map_number_with_flags) == TRENCH_MAP ? 0x83 : 0x03);
    wr16(VTIMEL, (u16)(0x00E0 - rd16(world_ground_lines)));
}

/*
 * @routine EE:1864 WorldMosaicEase
 * WHAT IT DOES: Lets the coarse pixels shown when a step hurts the party grow fine again.
 * HOW: Takes 8 off $FF as long as it is not 0; its high four bits are the size of the pixels, on
 * the first layer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldMosaicEase(void)
{
    u8 left = rd8(world_mosaic_left);

    if (left != 0) {
        left = (u8)(left - 8);
        wr8(world_mosaic_left, left);
    }
    wr8(MOSAIC, (left & 0xF0) | 0x01);
}

/*
 * @routine EE:1875 WorldFlightBattleFade
 * WHAT IT DOES: Goes over from flying to a battle: the battle's sound, and 40 frames in which the
 * screen goes dark.
 * HOW: The picture's settings are written again in every frame, as the flight itself does. The
 * brightness loses one a frame until it is 0.
 * WAITS: the interrupt's mark of each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldFlightBattleFade(void)
{
    enum { FRAMES = 40 };

    play_sound(SOUND_BATTLE);
    wait_frame();
    wr8(world_loop_count_1, FRAMES);
    do {
        set_up_flight_picture();
        darken(1);
        wait_frame();
    } while (dec8(world_loop_count_1) != 0);
    clear8(world_request_flags, FADE_ASKED);
}

/*
 * @routine EE:18CE WorldTrenchBattleMosaic
 * WHAT IT DOES: Goes over from the trench under the sea to a battle: the battle's sound, and the
 * picture's pixels grow coarse, fine and coarse again.
 * HOW: Writes the bytes of the table at EE:1907 to the mosaic register, one a frame, up to and with
 * the $FF that ends it. $66 counts the frames of a step, of which there is one.
 * WAITS: for each step, that the interrupt has counted $FA up from 0.
 * Entry: nothing. Exit: nothing.
 */
void WorldTrenchBattleMosaic(void)
{
    enum { FRAMES_A_STEP = 1, LAST = 0xFF };
    u8 mosaic = FRAMES_A_STEP;
    u16 i = 0;

    play_sound(SOUND_BATTLE);
    wr8(world_loop_count_1, FRAMES_A_STEP);
    for (;;) {
        if (dec8(world_loop_count_1) == 0) {
            wr8(world_loop_count_1, FRAMES_A_STEP);
            mosaic = rd8(trench_battle_mosaic + i);
            i++;
            wr8(MOSAIC, mosaic);
        }
        if (mosaic == LAST) {
            break;
        }
        while (rd8(world_vblank_word_1) == 0) { }
        wr8(world_vblank_word_1, 0);
    }
}

/*
 * @routine EE:2208 WorldWalkBattleZoom
 * WHAT IT DOES: Goes over from walking on the world map to a battle: the battle's sound, and the
 * view draws near, back and near again while the screen goes dark.
 * HOW: The table at EE:224E has two bytes for each of 34 frames: the high byte of the ground's
 * scale, and the brightness.
 * WAITS: the interrupt's mark of each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkBattleZoom(void)
{
    enum { TABLE_BYTES = 0x44 };
    u16 i;

    play_sound(SOUND_BATTLE);
    wr8(TM, 0x03);
    wr8(TS, 0);
    for (i = 0; i != TABLE_BYTES; i += 2) {
        wr8(world_scale + 1, rd8(walk_battle_zoom + i));
        wr8(INIDISP, rd8(walk_battle_zoom + 1 + i));
        WorldGroundMatrixLevel();
        wait_frame();
    }
}

/*
 * @routine EE:2292 WorldWalkFadeOut
 * WHAT IT DOES: Fades the walking view out.
 * HOW: Two steps of brightness a frame, until it is 0.
 * WAITS: the interrupt's mark of each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkFadeOut(void)
{
    do {
        darken(2);
        wait_frame();
    } while (rd8(world_brightness) != 0);
    clear8(world_request_flags, FADE_ASKED);
}

/*
 * @routine EE:22B6 WorldWalkFadeOutSlow
 * WHAT IT DOES: Fades the walking view out at half the speed.
 * HOW: One step of brightness a frame, until it is 0.
 * WAITS: the interrupt's mark of each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkFadeOutSlow(void)
{
    do {
        darken(1);
        wait_frame();
    } while (rd8(world_brightness) != 0);
    clear8(world_request_flags, FADE_ASKED);
}

/*
 * @routine EE:22D7 WorldFlightFadeOut
 * WHAT IT DOES: Fades the flying view out.
 * HOW: Two steps of brightness a frame, until it is 0; the picture's settings are written again
 * each frame, as the flight itself does.
 * WAITS: the interrupt's mark of each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldFlightFadeOut(void)
{
    wait_frame();
    do {
        set_up_flight_picture();
        darken(2);
        wait_frame();
    } while (rd8(world_brightness) != 0);
    clear8(world_request_flags, FADE_ASKED);
}
