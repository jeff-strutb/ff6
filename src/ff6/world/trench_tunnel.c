/* The Serpent Trench: the tunnel of rock that bends round the party as the current carries it. */
#include "ff6.h"

enum {
    RING_MASK = 0x3F,        /* the bends of 64 rows ahead are kept in a ring */
    ROWS_BENT = 24,          /* rows whose middle is worked out each frame */
    ROWS_DRAWN = 22,
    DOTS_IN_ROW = 12,
    DOT_LIST = 0x01E0,       /* $7F:01E0, four bytes for every dot */
    MIDDLE_ACROSS = 0x40,
    MIDDLE_DOWN = 0x28,
    HORIZON_DOWN = 0x32,
    FULL_TURN = 360,
    HALF_TURN = 180,
    QUARTER_TURN = 90
};

/* What the multiplier made, in whole numbers, with the sign that was set aside. */
static u8 signed_product(u32 minus_flag)
{
    if (rd8(minus_flag) != 0) {
        return (u8)((0xFF ^ rd8(RDMPYH)) + 1);
    }
    return rd8(RDMPYH);
}

/* The size of a signed number; a minus is counted in the flag. */
static u8 size_of(u8 number, u32 minus_flag)
{
    if (number & 0x80) {
        number = (u8)((number ^ 0xFF) + 1);
        inc8(minus_flag);
    }
    return number;
}

/* Where the middle of each row stands down the screen. `high` is the high byte of A. */
static void bend_down(u8 high)
{
    u16 here;
    u8 middle, row;

    wr8(world_scratch_5, 0);
    here = rd16(trench_row);
    wr16(world_place_y, here);
    middle = (u8)(rd8(trench_depth + here) + MIDDLE_DOWN);
    wr8(world_scratch_1, middle);
    wr8(WRMPYA, size_of((u8)(HORIZON_DOWN - middle), world_scratch_5));
    wr8(world_scratch_3, rd8(trench_bend_down + here));

    for (row = ROWS_BENT; row != 0; row--) {
        u8 bend, down, next;
        u16 next_index;

        wr8(WRMPYB, rd8(trench_bend_scales + row));
        here = rd16(world_place_y);
        bend = rd8(trench_bend_down + here);
        bend = (u8)(bend - rd8(world_scratch_3));
        wr8(world_scratch_4, bend);
        down = signed_product(world_scratch_5);
        down = (u8)(down - rd8(world_scratch_4));
        down = (u8)(down + rd8(world_scratch_1));
        wr8(trench_middle_y + here, down);

        next = (u8)((here + 1) & RING_MASK);
        wr8(world_place_y, next);
        next_index = W(high, next);
        if (next_index == 0 || next == 0x20) {
            /* A new half of the ring begins: its bends are counted from here on. */
            bend = rd8(trench_bend_down + next_index);
            wr8(world_scratch_3, (u8)(bend - rd8(world_scratch_4)));
        }
    }
}

/* Where the middle of each row stands across the screen. */
static void bend_across(u8 high)
{
    u16 here;
    u16 row;

    wr8(world_scratch_5, 0);
    here = rd16(trench_row);
    wr16(world_place_y, here);
    wr8(WRMPYA, size_of(rd8(trench_bend_across + here), world_scratch_5));

    for (row = 0; row != ROWS_BENT; row++) {
        u8 part = rd8(trench_bend_parts + row);
        u8 across;

        if (part & 0x80) {
            part = (u8)((part ^ 0xFF) + 1);
            dec8(world_scratch_5);
        }
        wr8(WRMPYB, part);
        across = rd8(world_place_y);
        here = W(high, across);
        wr8(world_place_y, (u8)((across + 1) & RING_MASK));
        across = signed_product(world_scratch_5);
        wr8(trench_middle_x + here, (u8)(across + MIDDLE_ACROSS));
    }
}

/* One coordinate of a dot, drawn in towards the middle of its row and sent to the list. */
static void send_drawn_in(u32 coordinate, u32 middle)
{
    u8 distance, place;

    wr8(world_scratch_3, 0);
    distance = rd8(coordinate);
    distance = (u8)(distance - rd8(middle));
    wr8(WRMPYB, size_of(distance, world_scratch_3));
    place = signed_product(world_scratch_3);
    place = (u8)(place + rd8(middle));
    wr8(WMDATA, place);
}

/* The list of dots, from the farthest row to the nearest. */
static void list_dots(void)
{
    wr16(world_loop_count_1, ROWS_DRAWN);
    wr16(world_place_y, (u16)((rd16(trench_row) + 0x17) & RING_MASK));
    wr16(WMADDL, DOT_LIST);
    wr8(WMADDH, 0x7F);

    do {
        u8 here = rd8(world_place_y);
        u16 shape, dot;
        u8 count;

        wr8(world_scratch_1, rd8(trench_middle_x + here));
        wr8(world_scratch_2, rd8(trench_middle_y + here));
        wr8(WRMPYA, rd8(trench_row_scales + rd8(world_loop_count_1)));

        /* A shape is twelve dots of four bytes: 48 bytes. */
        here = rd8(world_place_y);
        shape = (u16)(rd16(trench_row_shapes + here) & 0x00FF);
        wr16(world_scratch_long_1, (u16)(shape * 32));
        dot = (u16)(shape * 16 + rd16(world_scratch_long_1));

        for (count = DOTS_IN_ROW; count != 0; count--) {
            if (rd16(trench_shapes + dot) == 0) {
                wr8(WMDATA, 0);
                wr8(WMDATA, 0);
                wr8(WMDATA, 0);
                wr8(WMDATA, 0);
            } else {
                (void)rd16(trench_shapes + 2 + dot);
                send_drawn_in(trench_shapes + dot, world_scratch_1);
                send_drawn_in(trench_shapes + 1 + dot, world_scratch_2);
                wr8(WMDATA, rd8(trench_shapes + 2 + dot));
                wr8(WMDATA, rd8(trench_shapes + 3 + dot));
            }
            dot = (u16)(dot + 4);
        }
        wr8(world_place_y, (u8)((rd8(world_place_y) - 1) & RING_MASK));
    } while (dec8(world_loop_count_1) != 0);
}

/* The picture sways: its speed of turning grows one way or the other for a random time. */
static void sway(void)
{
    u16 speed, angle;
    u8 part;
    bool carry;

    inc8(trench_row);
    if (rd8(world_heading) == 0) {
        u8 place = rd8(world_heading + 1);

        inc8(world_heading + 1);
        wr8(world_turn_speed + 3, (rd8(random_table + place) & 0x80) ? 0xFF : 0x00);
        wr8(world_heading, (u8)((rd8(random_table + place) & 0x3F) + 1));
    }
    dec8(world_heading);

    if (rd8(world_turn_speed + 3) != 0) {
        carry = true;
        speed = sub16(rd16(world_turn_speed), 2, &carry);
        wr16(world_turn_speed, speed);
        part = sub8(rd8(world_turn_speed + 2), 0, &carry);
        wr8(world_turn_speed + 2, part);
    } else {
        carry = false;
        speed = add16(rd16(world_turn_speed), 2, &carry);
        wr16(world_turn_speed, speed);
        part = add8(rd8(world_turn_speed + 2), 0, &carry);
        wr8(world_turn_speed + 2, part);
    }

    carry = false;
    part = rd8(trench_angle_part);
    part = add8(part, rd8(world_turn_speed), &carry);
    wr8(trench_angle_part, part);
    angle = rd16(trench_angle);
    angle = add16(angle, rd16(world_turn_speed + 1), &carry);
    if (angle & 0x8000) {
        angle = (u16)(angle + FULL_TURN);
    } else if (angle >= FULL_TURN) {
        angle = (u16)(angle - FULL_TURN);
    }
    wr16(trench_angle, angle);
}

static void negate16(u32 place)
{
    wr16(place, (u16)-rd16(place));
}

/* The turned picture's matrix, three times life size. */
static void set_matrix(void)
{
    u16 angle = rd16(trench_angle);
    u16 sine;

    if (angle >= HALF_TURN) {
        angle = (u16)(angle - HALF_TURN);
    }
    wr16(world_scratch_1, (u16)(rd16(world_sine_table + angle) & 0x00FF));
    wr16(world_scratch_2, (u16)(rd16(world_cosine_table + angle) & 0x00FF));

    angle = rd16(trench_angle);
    if (angle >= HALF_TURN) {
        negate16(world_scratch_1);
        if (angle < HALF_TURN + QUARTER_TURN) {
            negate16(world_scratch_2);
        }
    } else if (angle >= QUARTER_TURN) {
        negate16(world_scratch_2);
    }

    wr16(trench_matrix_a, (u16)(3u * rd16(world_scratch_2)));
    sine = (u16)(3u * rd16(world_scratch_1));
    wr16(trench_matrix_b, sine);
    wr16(trench_matrix_c, (u16)-sine);
}

/*
 * @routine EE:235B WorldTrenchDrawTunnel
 * WHAT IT DOES: One frame of the Serpent Trench: works out how the tunnel ahead bends, lists the dots its
 * walls are made of, turns the picture and moves one row on.
 * HOW: The bends of the rows ahead stand in rings of 64, with $36 the row the party is in. First the middle
 * of 24 rows is worked out, down the screen (ring $7F:0AF8) and across it (ring $7F:0AB8), by multiplying the
 * bend with a table of distances. Then 22 rows, the farthest first, each give twelve dots of the shape the
 * step names; a dot is drawn in towards the middle of its row by the row's scale, and goes with its picture's
 * offset to the list at $7F:01E0, zeros for a dot that is not there. If bit 7 of $11F6 is set the picture
 * also sways: a speed of 24 bits that grows by 2 or falls by 2 for a random number of frames is added to the
 * angle, which is kept from 0 to 359 degrees, and $36 goes on a row more. Last the sine and cosine of the
 * angle, times three, become the matrix.
 * Original bugs: the sign flag of the bend across is counted down once for every part below zero and never
 * put back, so that later parts can come out with the wrong sign. And the high byte A came in with is taken
 * into the index: a step that leaves something other than zero there has the middles across written 256 bytes
 * or more too far on for that frame.
 * WAITS: no.
 * Entry: the high byte of A as said. Exit: nothing.
 */
void WorldTrenchDrawTunnel(u16 a)
{
    u8 high = HI(a);

    bend_down(high);
    bend_across(high);
    list_dots();
    if (rd8(world_flags) & 0x80) {
        sway();
    }
    set_matrix();
    wr8(trench_row, (u8)((rd8(trench_row) + 1) & RING_MASK));
}

/* Every table a step picks from has lines of 32 bytes. */
static u16 line_picked(u32 step_byte)
{
    return (u16)((rd16(step_byte) & 0x00FF) * 32);
}

/* A line from bank EE into the half of a ring that $58 names. */
static void copy_to_ring(u16 from, u32 ring)
{
    u16 to = (u16)(PTR(ring) + rd16(world_scratch_1));

    move_up(AT(0x7F, to), AT(0xEE, from), 32);
}

/*
 * @routine EE:25F5 WorldTrenchLoadStep
 * WHAT IT DOES: Reads one step of the Serpent Trench's course: how the next 32 rows bend, how they look and
 * what happens there.
 * HOW: A step is five bytes at EE:2EF2 plus $64: the bend down (it picks a line from each of two tables), the
 * bend across, the shapes of the rows, the parts of the bend for each row, and the order that is
 * carried out next. Each of the first four picks a line of 32 bytes. Four of the lines go into the half of
 * the ring that $58 names; the parts of the bend are not a ring and go to $7F:0BF8 always. The order goes to
 * $F0.
 * WAITS: no.
 * Entry: $64 the step's offset, $58 the half of the ring, 0 or 32. Exit: nothing; $F0 the order.
 */
void WorldTrenchLoadStep(void)
{
    enum {
        BENDS_DOWN = VER(0x2692, 0x268C),
        DEPTHS = VER(0x2832, 0x282C),
        BEND_PARTS = VER(0x2A12, 0x2A0C),
        BENDS_ACROSS = VER(0x2A32, 0x2A2C),
        ROW_SHAPES = VER(0x2A92, 0x2A8C)
    };
    u16 line;

    line = line_picked(trench_course + rd16(world_scratch_7));
    wr16(world_scratch_2, line);
    copy_to_ring((u16)(line + BENDS_DOWN), trench_bend_down);
    line = rd16(world_scratch_2);
    copy_to_ring((u16)(line + DEPTHS), trench_depth);

    line = line_picked(trench_course + 1 + rd16(world_scratch_7));
    copy_to_ring((u16)(line + BENDS_ACROSS), trench_bend_across);

    line = line_picked(trench_course + 2 + rd16(world_scratch_7));
    copy_to_ring((u16)(line + ROW_SHAPES), trench_row_shapes);

    line = line_picked(trench_course + 3 + rd16(world_scratch_7));
    move_up(trench_bend_parts, AT(0xEE, line + BEND_PARTS), 32);

    wr8(world_script_command, rd8(trench_course + 4 + rd16(world_scratch_7)));
}
