/* One frame of travel by airship or on a mount: turning, tilting, moving and climbing. */
#include "ff6.h"

/* Bits of $1E: parts of the flight that a scene has switched off. */
enum {
    NO_PAD = 0x0001,
    NO_TURNING = 0x0002,
    NO_BACKDROP_TURN = 0x0004,
    NO_LEANING = 0x0008,
    NO_PITCHING = 0x0010,
    NO_CLIMBING = 0x0040
};

/* The size of a signed 16-bit speed; one too small for a negative one, as the original has it. */
static u16 rough_size(u16 speed)
{
    return (speed & 0x8000) != 0 ? (u16)~speed : speed;
}

/* Takes down the tile below and the place, for the event program to look at. */
static void note_tile_below(void)
{
    u16 world_words = (rd16(map_number_with_flags) & 0x01FF) == 1 ? 0x0200 : 0x0000;
    u16 row, place, tile;

    wr16(world_scratch_7, world_words);
    row = (u16)(rd16(world_place_y) << 4) & 0xFF00;
    wr16(world_scratch_1, row);
    place = (u16)((rd16(world_place_x) >> 4) + row);
    tile = rd8(world_map + place);
    wr16(world_tile_number, tile);
    wr16(world_tile_properties, rd16(world_tile_kinds + (u16)(tile * 2 + world_words)));
    wr16(world_tile_x, rd16(world_place_x));
    wr16(world_tile_y, rd16(world_place_y));
}

/* The direction, a 24-bit number with a byte of fraction, goes on by the turning speed. */
static void turn(void)
{
    bool carry = false;
    u8 fraction = rd8(world_direction_fraction);
    u8 fraction_more = rd8(world_turn_speed);
    u16 direction, degrees_more;

    wr8(world_direction_fraction, add8(fraction, fraction_more, &carry));
    direction = rd16(world_heading);
    degrees_more = rd16(world_turn_speed + 1);
    direction = add16(direction, degrees_more, &carry);
    if ((direction & 0x8000) != 0) {
        direction = (u16)(direction + 360);
    } else if (direction >= 360) {
        direction = (u16)(direction - 360);
    }
    wr16(world_heading, direction);
}

/* The backdrop behind the horizon scrolls 1024 pixels, twice its width, in a whole turn. */
static void turn_backdrop(void)
{
    u16 product, high, direction, across;

    wr8(WRMPYA, 0x6C);
    wr8(WRMPYB, rd8(world_heading));
    wr8(world_scratch_long_1, rd8(RDMPYH));
    wr8(world_scratch_long_1 + 1, 0);
    wr8(WRMPYB, rd8(world_heading + 1));
    product = rd16(RDMPYL);
    high = rd16(world_scratch_long_1);
    direction = rd16(world_heading);
    across = (u16)((product + high + direction) * 2) & 0x01FF;
    wr16(world_scratch_1, across);
    wr16(world_backdrop_x, (u16)(0x01FF - across));
}

/* The horizon leans into a turn, by turning speed times forward speed. */
static void lean(void)
{
    u16 turning = rd16(world_turn_speed);
    u8 amount;

    wr8(WRMPYA, LO(rough_size(turning) >> 3));
    wr16(WRMPYB, rd16(world_speed) >> 4);
    wr8(WRMPYA, rd8(RDMPYH));
    wr8(WRMPYB, 0xF0);
    turning = rd16(world_turn_speed);
    amount = rd8(RDMPYH);
    if ((turning & 0x8000) != 0) {
        wr16(world_lean, amount);
    } else {
        wr16(world_scratch_1, amount);
        wr16(world_lean, (u16)(0 - amount));
    }
}

/* The horizon goes up when sinking and down when climbing, by climbing speed times forward speed. */
static void pitch(void)
{
    enum { LEVEL = 0x92 };
    u8 climb_high, amount;

    wr16(world_scratch_1, rough_size(rd16(world_climb_speed)) >> 3);
    wr8(WRMPYA, LO(rd16(world_speed) >> 4));
    wr8(WRMPYB, rd8(world_scratch_1));
    wr8(WRMPYA, rd8(RDMPYH));
    wr8(WRMPYB, 0xF0);
    climb_high = rd8(world_climb_speed + 1);
    amount = rd8(RDMPYH);
    wr8(world_ground_lines_level, (u8)((climb_high & 0x80) != 0 ? LEVEL + amount : LEVEL - amount));
}

/* Keeps the places and the way to scroll, so that a move can be taken back. */
static void keep_place(void)
{
    wr16(world_place_before, rd16(world_place_x_fraction));
    wr16(world_place_before + 2, rd16(world_place_x + 1));
    wr16(world_place_before + 4, rd16(world_place_y_fraction));
    wr16(world_place_before + 6, rd16(world_place_y + 1));
    wr16(world_place_before + 8, rd16(world_gone_x));
    wr16(world_place_before + 10, rd16(trench_matrix_a + 1));
    wr16(world_place_before + 12, rd16(world_gone_y));
    wr16(world_place_before + 14, rd16(trench_matrix_c + 1));
}

/* The height goes on by the climbing speed, and the ground's scale at the two ends of the picture
   follows it. */
static void climb(void)
{
    enum { TOO_HIGH = 0x7E01 };
    u16 speed = rd16(world_climb_speed);
    u16 height = rd16(world_height);

    height = (u16)(height + speed);
    if (height < TOO_HIGH) {
        wr16(world_height, height);
    }
    wr16(world_scale, (u16)(rd16(world_height) + 0x3000));
    wr8(WRMPYA, rd8(world_height + 1));
    wr8(WRMPYB, 0x4F);
    wr16(world_distance_first, (u16)(rd16(RDMPYL) + 0x1800));
}

/*
 * @routine EE:1998 WorldFlightStep
 * WHAT IT DOES: One frame of travel by airship or on a mount: the pad or a running script steers,
 * then direction, backdrop, the horizon's lean and height, the place and the height above the
 * ground follow.
 * HOW: First the tile below is taken down at $C2 to $C9. Bit 0 of $E7 says that a script runs; it
 * then steers instead of the pad. While bit 2 of $E8 is on, right and left on the pad clear and
 * set bit 7 of the event byte $1EB6. Bits of $1E switch single parts off. Vehicle 2, a mount that
 * keeps to the ground, is taken back when the new tile bars it, and tries to slide aside. A height
 * that goes below 0 or above $7E00 is not taken. The lean is worked out with a 16-bit store to the
 * multiplier, whose high byte falls into the divider's register and does nothing.
 * WAITS: no.
 * Entry: speeds in $26 (forward), $29 (turning) and $2D (climbing). Exit: nothing.
 */
void WorldFlightStep(void)
{
    enum { SCRIPT_RUNS = 0x0001, MOUNT = 2, BARRED = 0x0001 };
    note_tile_below();

    if ((rd16(world_party_state) & SCRIPT_RUNS) != 0) {
        wr16(world_scratch_5, 0);
        WorldRideScriptStep();
        WorldVehicleScriptSteer();
    } else if ((rd16(world_flight_off) & NO_PAD) == 0) {
        WorldVehiclePadSteer();
    }

    if ((rd8(world_request_flags) & 0x04) != 0) {
        u8 pad = rd8(world_pad_held + 1);

        if ((pad & 0x01) != 0) {
            clear8(event_flags + 54, 0x80);
        } else if ((pad & 0x02) != 0) {
            set8(event_flags + 54, 0x80);
        }
    }

    if ((rd16(world_flight_off) & NO_TURNING) == 0) {
        turn();
    }
    if ((rd16(world_flight_off) & NO_BACKDROP_TURN) == 0) {
        turn_backdrop();
    }
    if ((rd16(world_flight_off) & NO_LEANING) == 0) {
        lean();
    }
    if ((rd16(world_flight_off) & NO_PITCHING) == 0) {
        pitch();
    }

    keep_place();
    WorldMoveAhead();
    if (rd16(world_view_mode) == MOUNT && (WorldTileUnderView() & BARRED) != 0) {
        WorldMoveUndo();
        WorldSlideAside();
    }

    if ((rd16(world_flight_off) & NO_CLIMBING) == 0) {
        climb();
    }
}
