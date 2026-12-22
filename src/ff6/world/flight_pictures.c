/* The pictures of flight seen from behind: the airship, its shadow and the left or right choice. */
#include "ff6.h"

enum {
    BELOW_SCREEN = 0xF0,
    PUT_AWAY = 0x20,            /* bit of $E7: the pictures go below the screen */
    CHOICE_UP = 0x02,           /* bit of $E8: the choice of left or right is up */
    CHOSEN_LEFT = 0x80          /* bit of $1EB6 */
};

/* 1 when a speed is $AA or more one way, -1 when it is more than that the other way, else 0. */
static int way_of(u16 speed)
{
    if ((s16)(u16)(speed - 0x00AA) >= 0) {
        return 1;
    }
    return (s16)(u16)(speed - 0xFF56) < 0 ? -1 : 0;
}

/* The two pictures of a machine in flight take turns, the faster the sooner. Gives 0 or 1. */
static u8 beat(u8 slowest)
{
    u8 speed = rd8(world_speed + 1);
    u8 left;

    wr8(world_picture_work + 4, (u8)(((u8)(slowest - speed) >> 1) + 1));
    left = (u8)(rd8(world_picture_work + 2) - 1);
    if (left == 0) {
        (void)dec8(world_picture_work);
        wr8(world_picture_work + 2, rd8(world_picture_work + 4));
    } else {
        wr8(world_picture_work + 2, left);
    }
    return rd8(world_picture_work) & 1;
}

/* The flier is in the middle, up to 80 lines higher with its height. */
static void place_by_height(void)
{
    wr8(WRMPYA, rd8(world_height + 1));
    wr8(WRMPYB, 0x51);
    wr8(world_picture_list + 2, 0x80);
    wr8(world_picture_list + 4, (u8)(0x80 - rd8(RDMPYH)));
    if (rd8(world_party_state) & PUT_AWAY) {
        wr8(world_picture_list + 4, BELOW_SCREEN);
    }
}

/* The arrow of the choice has four pictures, four frames each; the first is no picture. */
static void next_arrow_picture(void)
{
    enum { PICTURES = 4, FRAMES = 4 };
    u8 frame = inc8(world_picture_records + 1);

    if (frame >= FRAMES) {
        u8 picture;

        wr8(world_picture_records + 1, 0);
        picture = (u8)(rd8(world_picture_records) + 1);
        wr8(world_picture_records, picture >= PICTURES ? 0 : picture);
    }
}

static u8 arrow_picture(u8 before_first)
{
    u8 picture = rd8(world_picture_records);

    return picture == 0 ? 0 : (u8)(picture + before_first);
}

/*
 * @routine EE:440F WorldPictureAirship
 * WHAT IT DOES: Shows the airship in flight from behind, with its shadow below and, when a choice
 * of left or right is up, the arrow for the side that is chosen.
 * HOW: Turning ($29) and climbing or sinking ($2D), each one way, the other or neither, give the
 * place in the table at EE:4566; a two step beat that is quicker at speed is added. The height $30
 * times $51 / 256 lifts the picture. The shadow is the third and fourth sprite, the right one
 * mirrored; its tile goes by twos with the height and wavers with bits 2 and 3 of $C2. Bit 5 of
 * $E7 puts both below the screen. The arrow is on the side of bit 7 of $1EB6, on line $FF less
 * $85, so that it keeps with the horizon.
 * WAITS: no.
 * Entry: the flight's numbers. Exit: nothing.
 */
void WorldPictureAirship(void)
{
    static const u16 by_turning[3] = { 5, 1, 9 };
    static const u16 by_climbing[3] = { 2, 0, 1 };
    u16 attitude;
    u8 step, waver, tile, down;

    wr16(world_scratch_1, by_turning[way_of(rd16(world_turn_speed)) + 1]);
    attitude = by_climbing[way_of(rd16(world_climb_speed)) + 1];
    attitude = (u16)(attitude + rd16(world_scratch_1));

    step = beat(8);
    wr8(world_picture_list, (u8)(step + rd8(world_airship_attitudes + attitude)));
    place_by_height();

    wr8(WRMPYA, rd8(world_height + 1));
    wr8(WRMPYB, 0x10);
    wr8(world_scratch_1, (u8)((rd8(world_tile_properties) & 0x0C) >> 1));
    tile = (u8)((rd8(RDMPYH) & 0xFE) + 0x28);
    waver = rd8(world_scratch_1);
    tile = (u8)(tile - waver);
    wr8(world_sprites + 10, tile);
    wr8(world_sprites + 14, tile);
    wr8(world_sprites + 8, 0x74);
    wr8(world_sprites + 12, 0x7C);
    down = rd8(world_party_state) & PUT_AWAY ? BELOW_SCREEN : 0xC8;
    wr8(world_sprites + 9, down);
    wr8(world_sprites + 13, down);
    wr8(world_sprites + 11, 0x10);
    wr8(world_sprites + 15, 0x50);

    if ((rd8(world_request_flags) & CHOICE_UP) == 0) {
        wr8(world_picture_list + 16, 0);
        return;
    }
    next_arrow_picture();
    if (rd8(event_flags + 54) & CHOSEN_LEFT) {
        wr8(world_picture_list + 18, 0x60);
        wr8(world_picture_list + 16, arrow_picture(0x41));
    } else {
        wr8(world_picture_list + 18, 0x98);
        wr8(world_picture_list + 16, arrow_picture(0x3E));
    }
    wr8(world_picture_list + 20, (u8)(0xFF - rd8(world_ground_lines_level)));
}

/*
 * @routine EE:4A04 WorldPictureArrows
 * WHAT IT DOES: Shows the choice of left or right without the airship: the moving arrow on the
 * chosen side and a still picture on the other. Without a choice both are taken away.
 * HOW: As the arrow in WorldPictureAirship; the still pictures are $6A and $6B.
 * WAITS: no.
 * Entry: bit 1 of $E8, bit 7 of $1EB6, the horizon $85. Exit: nothing.
 */
void WorldPictureArrows(void)
{
    u8 down;

    if ((rd8(world_request_flags) & CHOICE_UP) == 0) {
        wr8(world_picture_list + 16, 0);
        wr8(world_picture_list + 24, 0);
        return;
    }
    next_arrow_picture();
    if (rd8(event_flags + 54) & CHOSEN_LEFT) {
        wr8(world_picture_list + 26, 0x98);
        wr8(world_picture_list + 24, 0x6A);
        wr8(world_picture_list + 18, 0x60);
        wr8(world_picture_list + 16, arrow_picture(0x41));
    } else {
        wr8(world_picture_list + 26, 0x60);
        wr8(world_picture_list + 24, 0x6B);
        wr8(world_picture_list + 18, 0x98);
        wr8(world_picture_list + 16, arrow_picture(0x3E));
    }
    down = (u8)(0xFF - rd8(world_ground_lines_level));
    wr8(world_picture_list + 20, down);
    wr8(world_picture_list + 28, down);
}

/*
 * @routine EE:4A8D WorldPictureFlierStart
 * WHAT IT DOES: Brings in the flier that has colors of its own and no shadow, then shows it.
 * HOW: Copies the 16 colors that the pointer at EE:B23C leads to into color group 10, hides the
 * shadow's two sprites and puts WorldPictureFlier's number, 13, in its own place in $CA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPictureFlierStart(void)
{
    u16 at;

    wr8(world_unpack_from, rd8(world_flier_colors_pointer));
    wr8(world_unpack_from + 1, rd8(world_flier_colors_pointer + 1));
    wr8(world_unpack_from + 2, rd8(world_flier_colors_pointer + 2));
    wr8(world_picture_records, 1);
    for (at = 0; at != 0x20; at += 2) {
        u32 colors = rd24(world_unpack_from);

        wr16(world_sprite_colors + 64 + at, rd16(colors + at));
    }
    wr8(world_picture_routines, 13);
    wr8(world_sprites + 9, 0xE0);
    wr8(world_sprites + 13, 0xE0);
    WorldPictureFlierDraw();
}

/*
 * @routine EE:4AD4 WorldPictureFlier
 * WHAT IT DOES: Shows the flier with colors of its own, each frame after the first.
 * HOW: Saves what WorldPictureFlierDraw puts back and goes on into it.
 * WAITS: no.
 * Entry: the flight's numbers. Exit: nothing.
 */
void WorldPictureFlier(void)
{
    WorldPictureFlierDraw();
}

/*
 * @routine EE:4AD6 WorldPictureFlierDraw
 * WHAT IT DOES: Chooses and places the flier's picture.
 * HOW: Two pictures each for straight on ($4E), turning one way ($50) and the other ($52), changed
 * by a beat that is quicker at speed. The height lifts it as it does the airship.
 * WAITS: no.
 * Entry: the flight's numbers. Exit: nothing.
 */
void WorldPictureFlierDraw(void)
{
    static const u16 by_turning[3] = { 0x52, 0x4E, 0x50 };
    u8 step;

    wr16(world_scratch_1, by_turning[way_of(rd16(world_turn_speed)) + 1]);
    step = beat(12);
    wr8(world_picture_list, (u8)(step + rd8(world_scratch_1)));
    place_by_height();
}
