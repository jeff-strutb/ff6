/* The scene in which the airship comes up out of its spray and flies away over the horizon. */
#include "ff6.h"

enum {
    DROP = 8,                   /* bytes to a drop of the spray, and to a picture of the list */
    DROPS_SHOWN = 5 * DROP,     /* half of the ten drops are moved and shown each frame */
    AIRSHIP = 0x64,             /* the first of the airship's two pictures */
    HIGHEST = 0x7800,           /* where the climb ends, in 256ths of a line */
    FLY_AWAY = 20               /* the number of the routine that goes on from there */
};

/* The airship's two pictures take turns; `frames` is how long the next one stays. */
static void turn_airship(u8 frames)
{
    u8 left = (u8)(rd8(world_picture_work + 11) - 1);

    if (left == 0) {
        wr8(world_picture_work + 10, (u8)((rd8(world_picture_work + 10) + 2) & 2));
        left = frames;
    }
    wr8(world_picture_work + 11, left);
}

/* The next of the 256 random bytes. $5A has the place in the table, $5B stays 0. */
static u8 next_random(void)
{
    (void)inc8(world_scratch_2);
    return rd8(random_table + rd16(world_scratch_2));
}

/* A drop has six stages, 1 to 6, then rests at 0. Gives its stage for this frame. */
static u8 drop_stage(u16 drop)
{
    u8 stage = rd8(world_picture_records + drop);
    u8 left;

    if (stage == 0) {
        return 0;
    }
    left = (u8)(rd8(world_picture_records + 2 + drop) - 1);
    if (left == 0) {
        stage = (u8)(rd8(world_picture_records + drop) + 1);
        wr8(world_picture_records + drop, stage >= 7 ? 0 : stage);
        left = rd8(world_picture_records + 1 + drop);
    }
    wr8(world_picture_records + 2 + drop, left);
    return rd8(world_picture_records + drop);
}

static void start_drop(u16 drop)
{
    u8 pace, across;

    wr8(world_picture_records + 6, (u8)((next_random() & 3) + 6));
    pace = (u8)((next_random() & 1) + 1);
    wr8(world_picture_records + 1 + drop, pace);
    wr8(world_picture_records + 2 + drop, pace);
    wr8(world_picture_records + 3 + drop, (u8)((next_random() & 7) + 0x8C));
    across = rd8(world_picture_work + 1);
    wr8(world_picture_records + 4 + drop, (u8)(across + rd8(world_picture_work + 8)));
    wr8(world_picture_records + drop, 1);
}

/*
 * @routine EE:4F26 WorldPictureSprayStart
 * WHAT IT DOES: Sets up the scene of the airship that climbs out of its spray and shows its first
 * frame.
 * HOW: Hides the shadow's sprites, sets the sprite sizes, puts the airship at $80 across and $A7
 * down, clears the stage of 16 drops, and puts WorldPictureSpray's number, 15, in $CA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPictureSprayStart(void)
{
    u8 drop;

    wr8(world_sprites + 9, 0xE0);
    wr8(world_sprites + 13, 0xE0);
    WorldSpriteSizesFlight();
    wr16(world_picture_work, 0x8000);
    wr16(world_picture_work + 2, 0xA700);
    wr16(world_picture_work + 10, 0x0100);
    wr16(world_picture_work + 12, 0);
    for (drop = 0; drop != 16 * DROP; drop += DROP) {
        wr8(world_picture_records + drop, 0);
    }
    wr8(world_picture_routines, 15);
    WorldPictureSprayDraw();
}

/*
 * @routine EE:4F69 WorldPictureSpray
 * WHAT IT DOES: Shows the airship climbing out of its spray, each frame after the first.
 * HOW: Saves what WorldPictureSprayDraw puts back and goes on into it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPictureSpray(void)
{
    WorldPictureSprayDraw();
}

/*
 * @routine EE:4F6B WorldPictureSprayDraw
 * WHAT IT DOES: One frame of the airship that climbs from the bottom to the middle of the screen
 * with spray flying from below it; at the top of the climb the next routine takes over.
 * HOW: The airship (list entry 6, pictures $64 and $66 for four frames each) goes up an eighth of
 * a line a frame. Below line $90 a splash is under it (entry 5, from picture $67, by how deep it
 * is). Ten drops, eight bytes each from $B660: stage, frames to a stage, frames left, place down,
 * place across (a word), and a speed. They are done five at a time in turn, $B65C being 0 or $28,
 * and shown as the entries 0 to 4 with a picture from EE:5196 by the airship's height and the
 * stage. One resting drop is started each frame from three random bytes; the place in the random
 * table itself ($1F6D) moves by one.
 * Bugs: the speed is written to and read from the first drop's place without the index, so all
 * drops fly at the speed of the newest. And the search for a resting drop ends only at $28, so the
 * second five search on past the tenth drop, round the byte, and may start one that is not shown.
 * WAITS: no.
 * Entry: $B650 to $B6DF as WorldPictureSprayStart sets them. Exit: nothing.
 */
void WorldPictureSprayDraw(void)
{
    enum { SPLASH_LINE = 0x90 };
    u16 climb, drop, shown;
    u8 line, depth;
    bool carry = true;

    turn_airship(4);
    wr8(world_picture_list + 50, rd8(world_picture_work + 1));
    wr8(world_picture_list + 52, rd8(world_picture_work + 3));
    wr8(world_picture_list + 48, (u8)(AIRSHIP + rd8(world_picture_work + 10)));

    climb = (u16)(rd16(world_picture_work + 2) - 0x20);
    if (climb < HIGHEST) {
        climb = HIGHEST;
    }
    wr16(world_picture_work + 2, climb);
    line = HI(climb);
    wr8(world_picture_work + 4, line >= SPLASH_LINE ? (u8)(((line - SPLASH_LINE) >> 3) + 0x67) : 0);

    /* Six pictures to every eight lines of depth. */
    depth = (u8)(rd8(world_picture_work + 3) - 0x78) & 0xF8;
    wr8(world_scratch_1, depth >> 1);
    wr8(world_picture_work + 6, (u8)((depth >> 2) + rd8(world_scratch_1)));
    line = sub8(0xA7, rd8(world_picture_work + 3), &carry);
    wr8(world_picture_work + 8, sub8(line, 0x14, &carry));

    wr8(world_picture_list + 42, rd8(world_picture_work + 1));
    wr8(world_picture_list + 44, 0x90);
    wr8(world_picture_list + 40, rd8(world_picture_work + 4));

    drop = rd16(world_picture_work + 12);
    for (shown = 0; shown != DROPS_SHOWN; shown += DROP) {
        u8 picture = drop_stage(drop);
        u16 across;

        picture = (u8)(picture + rd8(world_picture_work + 6));
        wr8(world_picture_list + shown, rd8(world_spray_pictures + picture));
        wr8(world_picture_list + 4 + shown, rd8(world_picture_records + 3 + drop));
        across = rd16(world_picture_records + 4 + drop);
        across = (u16)(across + rd16(world_picture_records + 6));
        wr16(world_picture_records + 4 + drop, across);
        wr16(world_picture_list + 2 + shown, across);
        drop += DROP;
    }

    drop = rd16(world_picture_work + 12);
    wr16(world_scratch_2, inc8(field_random_index));
    do {
        if (rd8(world_picture_records + drop) == 0) {
            start_drop(drop);
            break;
        }
        drop = (u8)(drop + DROP);
    } while (drop != DROPS_SHOWN);

    wr8(world_picture_work + 12, (u8)(DROPS_SHOWN - rd8(world_picture_work + 12)));
    if (rd16(world_picture_work + 2) == HIGHEST) {
        wr16(world_picture_work + 12, 0);
        wr16(world_picture_work + 4, 0);
        wr16(world_picture_work + 6, 0);
        wr16(world_picture_work + 8, 0);
        wr16(world_picture_routines, FLY_AWAY);
    }
}

/*
 * @routine EE:50D6 WorldPictureFlyAway
 * WHAT IT DOES: Shows the airship drifting to the right, slower at the start and the end, and then
 * shooting off to the left and up, ever faster.
 * HOW: The place across is 24 bits, $B658 over $B650. $B65C goes from 2 to 180 by twos: the sine of
 * that many degrees times $C0 / 256 is added to it. From then on the speeds $B654 across and $B656
 * up are taken off and grow by $11 and $5 a frame (by $10 and $4 when the subtraction before them
 * borrowed). The two pictures take turns every six frames, then every two. The airship is entry 6
 * of the list; the high byte of its place across lets it leave the screen.
 * WAITS: no.
 * Entry: $B650 to $B65D as the climb leaves them. Exit: nothing.
 */
void WorldPictureFlyAway(void)
{
    enum { HALF_TURN = 0xB4 };
    u16 angle = rd16(world_picture_work + 12);
    u16 place;
    bool carry = false;

    if (angle < HALF_TURN) {
        angle += 2;
        wr16(world_picture_work + 12, angle);
    }
    wr8(WRMPYA, rd8(world_sine_table + angle));
    wr8(WRMPYB, 0xC0);
    wr8(world_scratch_1, rd8(RDMPYH));
    wr8(world_scratch_1 + 1, 0);
    place = rd16(world_picture_work);
    wr16(world_picture_work, add16(place, rd16(world_scratch_1), &carry));
    wr16(world_picture_work + 8, add16(rd16(world_picture_work + 8), 0, &carry));

    if (rd16(world_picture_work + 12) == HALF_TURN) {
        carry = true;
        place = rd16(world_picture_work);
        wr16(world_picture_work, sub16(place, rd16(world_picture_work + 4), &carry));
        wr16(world_picture_work + 8, sub16(rd16(world_picture_work + 8), 0, &carry));
        wr16(world_picture_work + 4, add16(rd16(world_picture_work + 4), 0x0010, &carry));
        carry = true;
        place = rd16(world_picture_work + 2);
        wr16(world_picture_work + 2, sub16(place, rd16(world_picture_work + 6), &carry));
        wr16(world_picture_work + 6, add16(rd16(world_picture_work + 6), 0x0004, &carry));
    }

    turn_airship(rd8(world_picture_work + 12) == HALF_TURN ? 2 : 6);
    wr8(world_picture_list + 50, rd8(world_picture_work + 1));
    wr8(world_picture_list + 51, rd8(world_picture_work + 8));
    wr8(world_picture_list + 52, rd8(world_picture_work + 3));
    wr8(world_picture_list + 48, (u8)(AIRSHIP + rd8(world_picture_work + 10)));
}
