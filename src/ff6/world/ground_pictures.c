/* The pictures of travel on the ground: on foot, on a chocobo, and the airship that stands by. */
#include "ff6.h"

enum { CENTER = 0x80, STEP_DONE = 0x80 };

/*
 * The two halves of a walking picture may each be drawn in two ways, which the picture's number
 * tells by two tables. The four mixtures are the pictures $26 to $29 of the list.
 */
static u8 figure_shape(u8 pose)
{
    u8 first = rd8(world_pose_first_half + pose);
    u8 second = rd8(world_pose_second_half + pose);

    return (u8)(0x26 + (first != 0 ? 2 : 0) + (second != 0 ? 1 : 0));
}

/* Moves the walk on by the pace $F3; at 128 the next of its pictures comes, `last` being 1 or 3. */
static void walk_on(u8 last)
{
    u8 way = rd8(world_picture_work + 2);

    way = (u8)(way + rd8(world_walk_speed));
    if (way >= STEP_DONE) {
        wr8(world_picture_work, (u8)((rd8(world_picture_work) + 1) & last));
        way = 0;
    }
    wr8(world_picture_work + 2, way);
}

/* Copies 16 colors from the field's sprite colors into sprite group 0, and group 4 if asked. */
static void load_figure_colors(u8 from, bool both)
{
    u8 at;

    for (at = 0; at != 0x20; at += 2) {
        u16 color = rd16(object_colour_sets + from + at);

        wr16(world_sprite_colors + at, color);
        if (both) {
            wr16(world_sprite_colors + 128 + at, color);
        }
    }
}

/*
 * @routine EE:4606 WorldPictureChocobo
 * WHAT IT DOES: Shows the party riding a chocobo, seen from behind.
 * HOW: The picture is $13 to $18 in a round while it runs, longer each the slower it goes (7 less
 * four times the speed's high part), and $25 when it stands. Six are added for turning one way,
 * twelve for the other. While it turns the speed counts as 0. It stands at $80 across, $B8 down.
 * WAITS: no.
 * Entry: $29 turning, $26 speed. Exit: nothing.
 */
void WorldPictureChocobo(void)
{
    enum { FIRST_RUNNING = 0x13, AFTER_RUNNING = 0x19, STANDING = 0x25 };
    u16 turning = rd16(world_turn_speed);
    u16 speed = 0;
    bool standing = false;
    bool changed = true;

    if ((s16)(u16)(turning - 0x00AA) >= 0) {
        wr16(world_scratch_2, 6);
    } else if ((s16)(u16)(turning - 0xFF56) < 0) {
        wr16(world_scratch_2, 12);
    } else {
        wr16(world_scratch_2, 0);
    }

    if (rd16(world_turn_speed) == 0) {
        speed = rd16(world_speed);
        standing = speed == 0;
    }
    if (standing) {
        wr16(world_picture_work, STANDING);
        wr8(world_picture_work, STANDING);
    } else {
        u8 left;

        wr16(world_scratch_1, (u16)(speed << 2));
        wr8(world_picture_work + 4, (u8)(7 - rd8(world_scratch_1 + 1)));
        left = (u8)(rd8(world_picture_work + 2) - 1);
        if ((left & 0x80) == 0) {
            wr8(world_picture_work + 2, left);
            changed = false;
        } else {
            u8 picture = (u8)(rd8(world_picture_work) + 1);

            wr8(world_picture_work, picture >= AFTER_RUNNING ? FIRST_RUNNING : picture);
        }
    }
    if (changed) {
        u8 picture = rd8(world_picture_work);

        wr8(world_picture_list, (u8)(picture + rd8(world_scratch_2)));
        wr8(world_picture_work + 2, rd8(world_picture_work + 4));
    }
    wr8(world_picture_list + 4, 0xB8);
    wr8(world_picture_list + 2, CENTER);
}

/*
 * Puts the airship where it stands on the ground, if it is there and in sight. The place across is
 * spread by the line it is on, and one of a few sizes is chosen by that line too.
 */
static bool place_parked_airship(void)
{
    enum { AIRSHIP_THERE = 0x0002, FARTHEST = 0x7A, NEAREST = 0x38 };
    u16 down, across, spread, seen;
    u8 high, picture;
    bool carry = true;

    if ((rd16(event_flags + 55) & AIRSHIP_THERE) == 0) {
        return false;
    }
    down = (u16)((rd16(world_airship_place + 1) & 0xFF) << 4);
    down = (u16)(down - rd16(world_place_y));
    if ((s16)(u16)(down + FARTHEST) < 0 || (s16)(u16)(down - NEAREST) >= 0) {
        return false;
    }
    wr16(world_scratch_1, rd16(world_line_of_distance + (u16)(down + FARTHEST)) & 0xFF);

    /* The borrow of the first subtraction goes into the second: left of the party it is 9. */
    wr16(world_scratch_5, 0);
    across = (u16)((rd16(world_airship_place) & 0xFF) << 4);
    across = sub16(across, rd16(world_place_x), &carry);
    across = sub16(across, 8, &carry);
    if (across & 0x8000) {
        (void)dec16(world_scratch_5);
        across = (u16)-across;
    }
    wr16(world_scratch_2, across);

    /* Plus the distance times $C7 times the line, over 256 and over $EB. */
    wr8(WRMPYA, LO(across));
    wr8(WRMPYB, 0xC7);
    wr16(world_scratch_long_1, rd16(RDMPYL));
    wr8(WRMPYA, rd8(world_scratch_1));
    wr8(WRMPYB, rd8(world_scratch_long_1));
    high = rd8(world_scratch_long_1 + 1);
    wr16(world_scratch_long_1, rd16(RDMPYL));
    wr8(WRMPYB, high);
    spread = rd16(world_scratch_long_1 + 1) & 0xFF;
    spread = (u16)(spread + rd16(RDMPYL));
    wr16(WRDIVL, spread);
    wr8(WRDIVB, 0xEB);
    seen = rd16(RDDIVL) & 0xFF;
    seen = (u16)(seen + rd16(world_scratch_2));
    if (seen >= 0xA0) {
        return false;
    }

    if (rd16(world_scratch_5) & 0x8000) {
        seen = (u16)-seen;
    }
    wr16(world_picture_list + 10, (u16)(seen + CENTER));
    wr8(world_picture_list + 12, (u8)(rd8(world_scratch_1) - 8));
    picture = (u8)(0x45 + rd8(world_scratch_1) / 60);
    wr8(world_picture_list + 8, (u8)(picture + rd8(world_scratch_7)));
    return true;
}

/*
 * @routine EE:468E WorldPictureOnFoot
 * WHAT IT DOES: Shows the party's leader on foot, and the airship where it was left, if near.
 * HOW: Bit 3 of $E7 says that the leader walks: the step is moved on by the pace $F3 and the pose
 * chosen anew; else the last pose stays. The airship is there if bit 1 of $1EB7 is set, at the
 * square $1F62, $1F63. It has to be from 122 dots above to 55 below the party; the table at
 * EE:4952 gives the line of the screen for that, and the distance across is spread by the line.
 * One picture for each 60 lines, from $45, or from $62 when the map's number is not 0 (the second
 * world and its airship). Last the leader's 16 colors are copied to two color groups.
 * Bug: when the airship is not shown the second byte of its place across is cleared, not the
 * second byte of its number, which stays as it is (always 0 here).
 * WAITS: no.
 * Entry: the party's place $34 and $38. Exit: nothing.
 */
void WorldPictureOnFoot(void)
{
    enum { WALKING = 0x08, SECOND_WORLD = 0x1D };

    if (rd8(world_party_state) & WALKING) {
        wr8(world_picture_work + 3, 2);
        walk_on(3);
        WorldFigurePose();
    } else {
        WorldFigureShow();
    }

    wr16(world_scratch_7, (rd16(map_number_with_flags) & 0x01FF) != 0 ? SECOND_WORLD : 0);
    if (!place_parked_airship()) {
        wr8(world_picture_list + 8, 0);
        wr8(world_picture_list + 11, 0);
    }
    load_figure_colors((u8)((rd8(world_leader_colors) & 7) << 5), true);
}

/*
 * @routine EE:47E3 WorldFigurePose
 * WHAT IT DOES: Chooses the leader's pose from the way it faces and the step of its walk, and
 * shows it.
 * HOW: Four poses to each of the four ways in the table at EE:4842; the pose goes to $F7. Goes on
 * into WorldFigureShow.
 * WAITS: no.
 * Entry: $F6 the way, $B650 the step. Exit: nothing.
 */
void WorldFigurePose(void)
{
    u8 index = (u8)(rd8(world_party_facing) << 2);

    index = (u8)(index + rd8(world_picture_work));
    wr8(world_leader_pose, rd8(world_walk_poses + index));
    WorldFigureShow();
}

/*
 * @routine EE:47F3 WorldFigureShow
 * WHAT IT DOES: Puts the leader's figure in the middle of the screen in the pose $F7.
 * HOW: The pose's two table entries give one of four pictures from $26. Bit 4 of $E7 takes the
 * four pictures after those. Bit 5 of $E7 puts the figure below the screen.
 * WAITS: no.
 * Entry: $F7 the pose. Exit: nothing.
 */
void WorldFigureShow(void)
{
    enum { OTHER_SET = 0x10, PUT_AWAY = 0x20 };
    bool other_set;
    u8 picture;

    wr8(world_scratch_5, figure_shape(rd8(world_leader_pose)));
    other_set = (rd8(world_party_state) & OTHER_SET) != 0;
    picture = rd8(world_scratch_5);
    wr8(world_picture_list, (u8)(other_set ? picture + 4 : picture));
    wr8(world_picture_list + 2, CENTER);
    wr8(world_picture_list + 4, rd8(world_party_state) & PUT_AWAY ? 0xF8 : CENTER);
}

/*
 * @routine EE:4B57 WorldPictureOnFootTwoStep
 * WHAT IT DOES: Shows a figure that walks with two pictures for each way, in the middle of the
 * screen.
 * HOW: The step is moved on by the pace $F3. The picture is $37 plus twice the way it faces plus
 * the step. Its colors are the fifth group of the field's sprite colors.
 * WAITS: no.
 * Entry: $F6 the way, $F3 the pace. Exit: nothing.
 */
void WorldPictureOnFootTwoStep(void)
{
    bool carry = false;
    u8 picture;

    wr8(world_picture_work + 3, 2);
    walk_on(1);
    picture = (u8)(rd8(world_party_facing) << 1);
    picture = add8(picture, rd8(world_picture_work), &carry);
    picture = add8(picture, 0x37, &carry);      /* the carry is 0: there are four ways */
    wr8(world_picture_list, picture);
    wr8(world_picture_list + 2, CENTER);
    wr8(world_picture_list + 4, CENTER);
    load_figure_colors(0x80, true);
}

/*
 * @routine EE:4DE8 WorldPictureLeap
 * WHAT IT DOES: Shows a figure that falls away to the left while the airship hovers, then shakes
 * and sinks off the screen to the right; the end hands over to the routine that shows nothing.
 * HOW: $B66C counts the frames. The figure falls a line faster each frame and goes left by one,
 * until it is $B8 down; its pose is $0F for 9 frames, $09 up to the 16th, then $01. From frame $20
 * the airship shows the last of five pictures (EE:4DE3), from frame $30 the first four in turn
 * while it goes down two lines a frame and right by $60 / 256; at line $F0 routine 11 takes over.
 * At frame $28 the sound program gets command $18 with $D9 and $80. The leader's colors are copied
 * to one color group.
 * WAITS: no.
 * Entry: $B660 to $B66F set up. Exit: nothing.
 */
void WorldPictureLeap(void)
{
    enum { SOUND_AT = 0x28, STAGGER_AT = 0x20, SINK_AT = 0x30, SHOWS_NOTHING = 11, GROUND = 0xB8 };
    u16 frame, down;
    u8 pose;

    if (rd8(world_picture_records + 12) == SOUND_AT) {
        wr8(APUIO2, 0x80);
        wr8(APUIO1, 0xD9);
        wr8(APUIO0, 0x18);
    }

    frame = rd16(world_picture_records + 12);
    if (frame >= SINK_AT) {
        wr16(world_picture_records + 2, (rd16(world_picture_records + 2) + 1) & 3);
        wr16(world_picture_records + 14, (u16)(rd16(world_picture_records + 14) + 0x0060));
        down = (u16)(rd16(world_picture_records) + 2);
        wr16(world_picture_records, down);
        if ((s16)(u16)(down - 0x00F0) >= 0) {
            wr16(world_picture_routines, SHOWS_NOTHING);
        }
    } else if (frame >= STAGGER_AT) {
        wr16(world_picture_records + 2, 4);
    }

    down = rd16(world_picture_records + 8);
    if (down < GROUND) {
        wr16(world_picture_records + 8, (u16)(down + rd16(world_picture_records + 6)));
        (void)inc16(world_picture_records + 6);
        (void)dec16(world_picture_records + 10);
    }

    frame = rd16(world_picture_records + 12);
    if (frame < 9) {
        pose = 0x0F;
    } else if (frame < 16) {
        pose = 0x09;
    } else {
        pose = 0x01;
    }
    wr8(world_leader_pose, pose);

    wr8(world_picture_list + 4, rd8(world_picture_records));
    wr8(world_picture_list + 2, rd8(world_picture_records + 15));
    wr8(world_picture_list, rd8(world_leap_airship_pictures + rd8(world_picture_records + 2)));
    wr8(world_picture_list + 10, rd8(world_picture_records + 10));
    wr8(world_picture_list + 12, rd8(world_picture_records + 8));
    wr8(world_picture_list + 8, figure_shape(rd8(world_leader_pose)));
    (void)inc16(world_picture_records + 12);
    load_figure_colors((u8)((rd8(world_leader_colors) & 7) << 5), false);
}
