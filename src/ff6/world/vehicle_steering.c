/* Steering the airship and the chocobo on the world map, by the pad or by a script. */
#include "ff6.h"

/*
 * The buttons are a word: $80 A, $40 X, $20 L, $10 R in the low byte; $80 B, $40 Y, $10 Start,
 * 8 up, 4 down, 2 left, 1 right in the high one. The pad's is at $04, a script's at $60.
 *
 *   $26 flying speed           $29 turning speed, 32 bits, 1/256 degree in the low byte
 *   $2D climbing speed         $33, $37 place across and down, 32 bits, dots from the second byte on
 *   $73 heading, 0 to 359      $3C, $40 the place again, 16 bits, as the slide moves it
 */
enum {
    PAD_UP = 0x08,
    PAD_DOWN = 0x04,
    PAD_LEFT = 0x02,
    PAD_RIGHT = 0x01,
    FULL_TURN = 360,
    HALF_TURN = 180,
    TRANSPORT_CHOCOBO = 2,
    MAP_HIDDEN = 0x0001,
    SCRIPT_STARTS = 0x41
};

/* The top bit, as the original's signed branches see it. */
static bool is_minus(u16 value)
{
    return (value & 0x8000) != 0;
}

static void turn_add(u16 turn, u16 step)
{
    bool carry = false;

    wr16(world_turn_speed, add16(turn, step, &carry));
    wr16(world_turn_speed + 2, add16(rd16(world_turn_speed + 2), 0, &carry));
}

static void turn_sub(u16 turn, u16 step)
{
    bool carry = true;

    wr16(world_turn_speed, sub16(turn, step, &carry));
    wr16(world_turn_speed + 2, sub16(rd16(world_turn_speed + 2), 0, &carry));
}

/* Without left or right the turn dies down. */
static void turn_settle(u16 step)
{
    u16 turn = rd16(world_turn_speed);

    if (turn == 0) {
        return;
    }
    if (is_minus(turn)) {
        turn_add(turn, step);
    } else {
        turn_sub(turn, step);
    }
}

/* Right and left change the turning speed, between -$200 and $200. */
static void steer(u32 pad_place, u16 settle_step)
{
    if ((rd8(pad_place) & PAD_RIGHT) != 0) {
        turn_sub(rd16(world_turn_speed), 0x0020);
        if (!is_minus((u16)(0xFE00 - rd16(world_turn_speed)))) {
            wr16(world_turn_speed, 0xFE00);
        }
    } else if ((rd8(pad_place) & PAD_LEFT) != 0) {
        turn_add(rd16(world_turn_speed), 0x0020);
        if (is_minus((u16)(0x0201 - rd16(world_turn_speed)))) {
            wr16(world_turn_speed, 0x0200);
        }
    } else {
        turn_settle(settle_step);
    }
}

/* Faster by $40 unless that comes to `too_fast`. */
static void speed_up(u16 too_fast)
{
    u16 speed = (u16)(rd16(world_speed) + 0x0040);

    if (is_minus((u16)(speed - too_fast))) {
        wr16(world_speed, speed);
    }
}

static void slow_down(void)
{
    u16 speed = (u16)(rd16(world_speed) - 0x0080);

    wr16(world_speed, is_minus(speed) ? 0 : speed);
}

/* Without up or down the climb dies away. What is left of a rise below $10 stays. */
static void climb_settle(void)
{
    u16 climb = rd16(world_climb_speed);

    if (is_minus(climb)) {
        wr16(world_climb_speed, (u16)(climb + 0x0010));
    } else if (climb >= 0x0010) {
        wr16(world_climb_speed, (u16)(climb - 0x0010));
    }
}

/* Up and down change the climbing speed, between -$200 and $200. */
static void climb(u32 pad_place)
{
    u16 speed;

    if ((rd8(pad_place) & PAD_UP) != 0) {
        speed = (u16)(rd16(world_climb_speed) - 0x0020);
        if (!is_minus((u16)(speed - 0xFE00))) {
            wr16(world_climb_speed, speed);
        }
    } else if ((rd8(pad_place) & PAD_DOWN) != 0) {
        speed = (u16)(rd16(world_climb_speed) + 0x0020);
        if (is_minus((u16)(speed - 0x0201))) {
            wr16(world_climb_speed, speed);
        }
    } else {
        climb_settle();
    }
}

/* Left with L, or right with R, turns two degrees more at once. */
static void turn_sharply(u32 pad)
{
    enum { LEFT_AND_L = 0x0220, RIGHT_AND_R = 0x0110 };
    u16 heading;

    if ((rd16(pad) & LEFT_AND_L) == LEFT_AND_L) {
        heading = (u16)(rd16(world_heading) + 2);
        if (!is_minus((u16)(heading - FULL_TURN))) {
            heading = (u16)(heading - FULL_TURN);
        }
        wr16(world_heading, heading);
    }
    if ((rd16(pad) & RIGHT_AND_R) == RIGHT_AND_R) {
        heading = (u16)(rd16(world_heading) - 2);
        if (is_minus(heading)) {
            heading = (u16)(heading + FULL_TURN);
        }
        wr16(world_heading, heading);
    }
}

/* B gets off, where that can be done. */
static void land_button(void)
{
    if ((rd16(world_pad_held + 1) & 0x0080) != 0) {
        WorldLand();
    }
}

/* Start, newly pressed, puts the small map away or brings it back. */
static void small_map_button(void)
{
    u16 flags;

    if ((rd16(world_pad_before + 1) & 0x0010) != 0) {
        return;
    }
    if ((rd16(world_pad_held + 1) & 0x0010) == 0) {
        return;
    }
    flags = rd16(world_flags);
    if ((flags & MAP_HIDDEN) == 0) {
        wr16(world_flags, flags | MAP_HIDDEN);
        WorldSmallMapHide();
        WorldSmallMapMarksHide();
    } else {
        wr16(world_flags, (u16)(flags & ~MAP_HIDDEN));
        (void)WorldSmallMapShow();
    }
}

/* Moves the place along one axis by twice the sine or cosine given, back when `less` is set. */
static void slide_axis(u32 amount, u32 less, u32 place, u32 place_high, u32 place_again)
{
    bool carry;
    u16 step;
    u16 old;

    wr8(WRMPYA, rd8(amount));
    wr8(WRMPYB, 2);
    step = rd16(RDMPYL);
    wr16(world_scratch_long_1, step);
    if (rd8(less) == 0) {
        carry = false;
        wr16(place, add16(step, rd16(place), &carry));
        wr16(place_high, add16(rd16(place_high), 0, &carry));
        old = rd16(place_again);
        wr16(place_again, (u16)(old + rd16(world_scratch_long_1)));
    } else {
        wr16(world_scratch_long_1, step);
        carry = true;
        old = rd16(place);
        wr16(place, sub16(old, rd16(world_scratch_long_1), &carry));
        wr16(place_high, sub16(rd16(place_high), 0, &carry));
        old = rd16(place_again);
        wr16(place_again, (u16)(old - rd16(world_scratch_long_1)));
    }
}

/* With Y held the airship slides the way the cross points and keeps its heading. */
static void slide(void)
{
    u16 cross = rd16(world_pad_held + 1) & 0x000F;
    u16 way;
    u16 half;

    if (cross == 0) {
        return;
    }
    way = rd16(pad_cross_degrees + cross * 2);
    way = (u16)(way + rd16(world_heading));
    if (way >= FULL_TURN) {
        way = (u16)(way - FULL_TURN);
    }
    wr16(world_scratch_1, way);
    half = way >= HALF_TURN ? (u16)(way - HALF_TURN) : way;
    wr16(world_scratch_4, rd16(world_sine_table + half));
    wr16(world_scratch_5, rd16(world_cosine_table + half));

    way = rd16(world_scratch_1);
    wr8(world_scratch_2 + 1, way < HALF_TURN);
    wr8(world_scratch_2, way < 90 || way >= 270);

    wr16(world_scratch_long_1 + 1, 0);
    slide_axis(world_scratch_5, world_scratch_2, world_place_y_fraction, world_place_y + 1, world_gone_y);
    slide_axis(world_scratch_4, world_scratch_2 + 1, world_place_x_fraction, world_place_x + 1, world_gone_x);
    clear16(world_place_x, 0xF000);
    clear16(world_place_y, 0xF000);
}

/* X opens the airship's script, unless a way off the map is already chosen. */
static void deck_button(void)
{
    if (rd16(world_leave_asked) != 0) {
        return;
    }
    if ((rd16(world_buttons_new) & 0x0040) == 0) {
        return;
    }
    wr16(world_script_place, 0);
    wr16(world_start_height, rd16(world_height));
    wr16(world_start_heading, rd16(world_heading) | 0x8000);
    wr8(world_script_pointer, rd8(airship_deck_script));
    wr8(world_script_pointer + 1, rd8(airship_deck_script + 1));
    wr8(world_script_pointer + 2, (u8)(rd8(airship_deck_script + 2) + 0xCA));
    set8(world_party_state, SCRIPT_STARTS);
}

/* The enemy that roams the ruined world's sky: is the airship on one of its two places? */
static bool sky_enemy_met(void)
{
    u16 column;
    u16 row;
    u16 i;

    if (rd8(map_number_with_flags) != 1) {
        return false;
    }
    if ((rd8(world_pad_held) & 0x80) == 0) {
        return false;
    }
    if ((rd8(battle_flags + 9) & 0x01) != 0) {
        return false;
    }
    column = (rd16(world_place_x) >> 6) & 0x00FF;
    wr16(world_scratch_1, column);
    row = (rd16(world_place_y) >> 6) & 0x00FF;
    wr16(world_scratch_2, row);
    for (i = 0; i != 8; i = (u16)(i + 4)) {
        if (rd16(sky_enemy_places + i) == column && rd16(sky_enemy_places + 2 + i) == row) {
            return true;
        }
    }
    return false;
}

static void sky_enemy_battle(void)
{
    enum { BATTLE_GROUP = 0x0174, BACKGROUND = 0x0029 };

    wr16(world_speed, 0);
    wr16(world_speed + 2, 0);
    wr16(world_turn_speed + 1, 0);
    wr16(world_turn_speed + 3, 0);
    wr16(world_climb_speed, 0);
    wr16(battle_formation, rd16(event_battle_groups + BATTLE_GROUP));
    wr16(battle_background, BACKGROUND);
    wr8(battle_request_flags, 0);
    set8(world_flags, 0x22);
    set8(world_transport, 0x01);
}

/* The airship's frame of steering. */
static void airship_steer(void)
{
    if ((rd8(world_pad_held + 1) & 0x40) == 0) {
        steer(world_pad_held + 1, 0x0010);
        if ((rd16(world_pad_held) & 0x0080) != 0) {
            speed_up(0x0801);
        } else {
            slow_down();
        }
        climb(world_pad_held + 1);
        turn_sharply(world_pad_held);
        land_button();
    } else {
        slide();
        turn_settle(0x0010);
        climb_settle();
        slow_down();
    }
    small_map_button();
    wr16(world_pad_before, rd16(world_pad_held));
    deck_button();
    if (sky_enemy_met()) {
        sky_enemy_battle();
    }
}

/* The chocobo's: no climbing, a lower top speed, and up runs as well as A. */
static void chocobo_steer(void)
{
    steer(world_pad_held + 1, 0x0020);
    if ((rd16(world_pad_held) & 0x0880) != 0) {
        speed_up(0x0101);
    } else {
        slow_down();
    }
    turn_sharply(world_pad_held);
    land_button();
    small_map_button();
    wr16(world_pad_before, rd16(world_pad_held));
}

/*
 * @routine EE:6BEC WorldVehiclePadSteer
 * WHAT IT DOES: One frame of the player's steering on the world map: the airship or, when $20 is 2,
 * the chocobo. Turns, speeds up, climbs, gets off, puts the small map away; on the airship also
 * slides sideways, opens the airship's own script and meets the enemy that roams the sky.
 * HOW: Only speeds are changed here; the frame's work adds them to the place, the heading and the
 * altitude. With Y held the heading stays: the cross's way from the table at EE:6D2F, in degrees, is
 * added to the heading, and the place moves by twice the sine and cosine of it. X keeps heading and
 * altitude at $11F2 and $11F4 and starts the script whose place is at EE:B269. In the World of Ruin,
 * with A held and bit 0 of $1DD2 clear, a place of 64 dots square that matches one of the two at
 * $0B00 stops the airship and asks for the battle at entry $174 of the group table. The pad's word is
 * kept at $31 so that Start counts once.
 * WAITS: no.
 * Entry: the pad at $04, newly pressed buttons at $08. Exit: nothing.
 */
void WorldVehiclePadSteer(void)
{
    if (rd8(world_view_mode) == TRANSPORT_CHOCOBO) {
        chocobo_steer();
    } else {
        airship_steer();
    }
}

/*
 * @routine EE:75D3 WorldVehicleScriptSteer
 * WHAT IT DOES: One frame of steering by a script: does with the buttons a script has pressed what
 * the player's steering does with the pad's.
 * HOW: The buttons come from $60, where the script's movement command puts them. Letting go of A
 * does not slow the vehicle down here; only the B bit does.
 * WAITS: no.
 * Entry: $60 the buttons. Exit: nothing.
 */
void WorldVehicleScriptSteer(void)
{
    steer(world_scratch_5 + 1, 0x0010);
    if ((rd16(world_scratch_5) & 0x0080) != 0) {
        speed_up(0x0801);
    }
    if ((rd8(world_scratch_5 + 1) & 0x80) != 0) {
        slow_down();
    }
    climb(world_scratch_5 + 1);
    turn_sharply(world_scratch_5);
}
