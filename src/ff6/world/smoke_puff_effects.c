/* World map effects with puffs: the puffs of the beam scene, and the airship that flies away. */
#include "ff6.h"

/*
 * A puff is eight bytes from $B660 on: picture turn (0 for none), frames a picture stays, frames
 * left, place down, place across (16 bits). The speed they all share is the word at $B666, inside
 * the first puff. Two sets of five are shown in turn, one each frame; $B65C is the set's offset,
 * 0 or $28.
 */
enum {
    PUFF_SIZE = 8,
    PUFF_SET = 5 * PUFF_SIZE,
    PUFF_AREA = 0x80,
    PUFF_TURNS = 7,
    SHADOW_OFF = 0xE0,
    BEAM_SWEEP_OTHER = 0x08
};

/* Counts a puff's frames and turns to its next picture. Hands back the turn, 0 for no puff. */
static u8 puff_turn(u16 puff)
{
    u8 turn = rd8(world_picture_records + puff);
    u8 left;

    if (turn == 0) {
        return 0;
    }
    left = (u8)(rd8(world_picture_records + 2 + puff) - 1);
    if (left == 0) {
        turn = (u8)(rd8(world_picture_records + puff) + 1);
        if (turn >= PUFF_TURNS) {
            turn = 0;
        }
        wr8(world_picture_records + puff, turn);
        left = rd8(world_picture_records + 1 + puff);
    }
    wr8(world_picture_records + 2 + puff, left);
    return rd8(world_picture_records + puff);
}

/* Looks for a place without a puff. From the second set it first goes on past the end of both sets
   and round through 256 before it comes to the first one. False when none is free. */
static bool puff_find_free(u16 *puff)
{
    while (rd8(world_picture_records + *puff) != 0) {
        *puff = (u8)(*puff + PUFF_SIZE);
        if (*puff == PUFF_SET) {
            return false;
        }
    }
    return true;
}

/* The next byte of the random table, one place on or back. */
static u8 puff_random(u8 step)
{
    wr8(world_scratch_2, (u8)(rd8(world_scratch_2) + step));
    return rd8(random_table + rd16(world_scratch_2));
}

/* The other set has its turn in the next frame. */
static void puff_change_set(void)
{
    wr8(world_picture_work + 12, (u8)(PUFF_SET - rd8(world_picture_work + 12)));
}

/*
 * @routine EE:53DC WorldBeamPuffsStart
 * WHAT IT DOES: Starts the puffs that the beam scene leaves on the ground, and shows the first frame.
 * HOW: Puts the shadow's two sprites off the screen, sets the sprites' size bits anew, empties all
 * sixteen places and changes the effect's number to that of the running one ($16).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldBeamPuffsStart(void)
{
    u16 puff;

    wr8(world_sprites + 9, SHADOW_OFF);
    wr8(world_sprites + 13, SHADOW_OFF);
    WorldSpriteSizesFlight();
    wr16(world_picture_work + 12, 0);
    for (puff = 0; puff != PUFF_AREA; puff = (u16)(puff + PUFF_SIZE)) {
        wr8(world_picture_records + puff, 0);
        wr8(world_picture_records + 5 + puff, 0);
    }
    wr8(world_picture_routines, 0x16);
    WorldBeamPuffsFrame();
}

/*
 * @routine EE:540D WorldBeamPuffsStep
 * WHAT IT DOES: The running effect's door in the table of effects.
 * HOW: Saves the flags and the data bank and runs on into the frame's work.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldBeamPuffsStep(void)
{
    WorldBeamPuffsFrame();
}

/*
 * @routine EE:540F WorldBeamPuffsFrame
 * WHAT IT DOES: One frame of the puffs where the beam meets the ground: they shrink, sink and drift
 * to the side against the beam's way, and a new one starts at the beam's end.
 * HOW: The set of five whose turn it is goes to sprite objects 0 to 4, the pictures by the table at
 * EE:51A8. Bit 3 of $E9, which sweep the beam makes, picks 6 dots down and a drift to the left, or 4
 * dots down and a drift to the right. A new puff starts 8 dots beside the beam's end ($B651, $B653),
 * 8 to 15 dots above it, with a pace of 1 or 2 frames; the shared speed's low byte becomes 5 to 8.
 * Three random bytes are read backwards from the place at $1F6D, which goes down by one each frame.
 * WAITS: no.
 * Entry: $B650 on, the beam's ends; bit 3 of $E9. Exit: nothing.
 */
void WorldBeamPuffsFrame(void)
{
    u16 puff = rd16(world_picture_work + 12);
    u16 object;
    u8 seed;

    for (object = 0; object != PUFF_SET; object = (u16)(object + 8)) {
        u8 turn = puff_turn(puff);
        u8 fall;
        u8 down;
        u16 way;
        u16 across;
        u16 speed;

        wr8(world_picture_list + object, rd8(beam_puff_pictures + turn));
        fall = (rd8(world_scene_flags) & BEAM_SWEEP_OTHER) != 0 ? 4 : 6;
        down = (u8)(rd8(world_picture_records + 3 + puff) + fall);
        wr8(world_picture_records + 3 + puff, down);
        wr8(world_picture_list + 4 + object, down);

        way = rd16(world_scene_flags);
        across = rd16(world_picture_records + 4 + puff);
        speed = rd16(world_picture_records + 6);
        if ((way & BEAM_SWEEP_OTHER) == 0) {
            across = (u16)(across - speed);
        } else {
            across = (u16)(across + speed);
        }
        wr16(world_picture_records + 4 + puff, across);
        wr16(world_picture_list + 2 + object, across);
        puff = (u16)(puff + PUFF_SIZE);
    }

    puff = rd16(world_picture_work + 12);
    seed = dec8(field_random_index);
    wr16(world_scratch_2, seed);
    if (puff_find_free(&puff)) {
        u8 pace;
        u8 up;
        u16 beam;

        wr8(world_picture_records + 6, (u8)((puff_random(0xFF) & 3) + 5));
        pace = (u8)((puff_random(0xFF) & 1) + 1);
        wr8(world_picture_records + 1 + puff, pace);
        wr8(world_picture_records + 2 + puff, pace);
        wr8(world_scratch_3, (u8)((puff_random(0xFF) & 7) + 7));
        /* the sum before leaves the carry at 0, so one more is taken off */
        up = rd8(world_picture_work + 3);
        wr8(world_picture_records + 3 + puff, (u8)(up - rd8(world_scratch_3) - 1));

        if ((rd16(world_scene_flags) & BEAM_SWEEP_OTHER) == 0) {
            beam = (u16)((rd16(world_picture_work + 1) & 0x00FF) + 8);
        } else {
            beam = (u16)((rd16(world_picture_work + 1) & 0x00FF) - 8);
        }
        wr16(world_picture_records + 4 + puff, beam);
        wr8(world_picture_records + puff, 1);
    }
    puff_change_set();
}

/*
 * @routine EE:552F WorldAirshipAwayStart
 * WHAT IT DOES: Starts the effect of the airship that flies away over the horizon, and shows its
 * first frame.
 * HOW: Puts the shadow's two sprites off the screen, sets the sprites' size bits anew, then gives
 * the airship its place (192, 128), a speed of 96/256 across and one dot a frame up, starts the
 * picture and frame counters, empties the sixteen places for puffs and changes the effect's number
 * to that of the running one ($18).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldAirshipAwayStart(void)
{
    u16 puff;

    wr8(world_sprites + 9, SHADOW_OFF);
    wr8(world_sprites + 13, SHADOW_OFF);
    WorldSpriteSizesFlight();
    wr16(world_picture_work, 0xC000);
    wr16(world_picture_work + 2, 0x8000);
    wr16(world_picture_work + 4, 0x0060);
    wr16(world_picture_work + 6, 0xFF00);
    wr16(world_picture_work + 10, 0x0100);
    wr16(world_picture_work + 12, 0);
    wr16(world_picture_work + 14, 0);
    for (puff = 0; puff != PUFF_AREA; puff = (u16)(puff + PUFF_SIZE)) {
        wr8(world_picture_records + puff, 0);
    }
    wr8(world_picture_routines, 0x18);
    WorldAirshipAwayFrame();
}

/*
 * @routine EE:5584 WorldAirshipAwayStep
 * WHAT IT DOES: The running effect's door in the table of effects.
 * HOW: Saves the flags and the data bank and runs on into the frame's work.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldAirshipAwayStep(void)
{
    WorldAirshipAwayFrame();
}

/* The airship's speeds for the next frame, by the effect's clock at $B65E. */
static void away_change_speeds(void)
{
    u16 climb;

    wr16(world_picture_work + 4, (u16)(rd16(world_picture_work + 4) - 1));
    if (rd16(world_picture_work + 14) < 0x0078) {
        if (rd16(world_picture_work + 2) < 0x8000) {
            climb = (u16)(rd16(world_picture_work + 6) + 5);
        } else {
            climb = (u16)(rd16(world_picture_work + 6) - 2);
        }
    } else {
        wr16(world_picture_work + 4, (u16)(rd16(world_picture_work + 4) - 3));
        climb = (u16)(rd16(world_picture_work + 6) - 6);
    }
    wr16(world_picture_work + 6, climb);
}

/*
 * @routine EE:5586 WorldAirshipAwayFrame
 * WHAT IT DOES: One frame of the airship that flies away: it sways about the middle of the screen
 * for two seconds, then climbs off to the left while the ground under it goes faster.
 * HOW: From frame $98 to $B7 of the clock at $B65E the flying speed at $26 is raised from $400 by $20
 * a frame. The airship is sprite object 6, pictures $64 and $66, changed every 4 frames and from
 * frame $98 on every 2. Its place at $B650 and $B652 is in 1/256 dots with speeds at $B654 and $B656;
 * until frame $78 the speed down pulls it back to line 128, after that both speeds go steadily up
 * and to the left. The puffs work as in the plume of the rising airship, but this effect takes only
 * the first seven entries of the picture table at EE:5196, which are all 0, so none is seen. The
 * comparison of the height with $7800 at the end decides nothing.
 * WAITS: no.
 * Entry: the effect's work RAM. Exit: nothing.
 */
void WorldAirshipAwayFrame(void)
{
    u16 clock = inc16(world_picture_work + 14);
    u8 left;
    u16 speed;
    u16 place;
    u16 puff;
    u16 object;
    u8 seed;

    if (clock >= 0x0098 && clock < 0x00B8) {
        wr16(world_speed, (u16)((clock - 0x0098) * 0x20 + 0x0400));
    }

    left = (u8)(rd8(world_picture_work + 11) - 1);
    if (left == 0) {
        wr8(world_picture_work + 10, (u8)((rd8(world_picture_work + 10) + 2) & 2));
        left = rd16(world_picture_work + 14) < 0x0098 ? 4 : 2;
    }
    wr8(world_picture_work + 11, left);
    wr8(world_picture_list + 50, rd8(world_picture_work + 1));
    wr8(world_picture_list + 52, rd8(world_picture_work + 3));
    wr8(world_picture_list + 48, (u8)(0x64 + rd8(world_picture_work + 10)));

    place = rd16(world_picture_work);
    speed = rd16(world_picture_work + 4);
    wr16(world_picture_work, (u16)(place + speed));
    place = rd16(world_picture_work + 2);
    speed = rd16(world_picture_work + 6);
    wr16(world_picture_work + 2, (u16)(place + speed));
    away_change_speeds();

    puff = rd16(world_picture_work + 12);
    for (object = 0; object != PUFF_SET; object = (u16)(object + 8)) {
        u8 turn = puff_turn(puff);
        u16 across;

        wr8(world_picture_list + object, rd8(world_spray_pictures + turn));
        wr8(world_picture_list + 4 + object, rd8(world_picture_records + 3 + puff));
        across = rd16(world_picture_records + 4 + puff);
        speed = rd16(world_picture_records + 6);
        across = (u16)(across + speed);
        wr16(world_picture_records + 4 + puff, across);
        wr16(world_picture_list + 2 + object, across);
        puff = (u16)(puff + PUFF_SIZE);
    }

    puff = rd16(world_picture_work + 12);
    seed = inc8(field_random_index);
    wr16(world_scratch_2, seed);
    if (puff_find_free(&puff)) {
        u8 pace;
        u8 across;

        wr8(world_picture_records + 6, (u8)((puff_random(1) & 3) + 6));
        pace = (u8)((puff_random(1) & 1) + 1);
        wr8(world_picture_records + 1 + puff, pace);
        wr8(world_picture_records + 2 + puff, pace);
        wr8(world_picture_records + 3 + puff, (u8)((puff_random(1) & 7) + 0x8C));
        across = rd8(world_picture_work + 1);
        wr8(world_picture_records + 4 + puff, (u8)(across + rd8(world_picture_work + 8)));
        wr8(world_picture_records + puff, 1);
    }
    puff_change_set();
    (void)rd16(world_picture_work + 2);
}
