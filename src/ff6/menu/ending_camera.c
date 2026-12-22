/*
 * The ending's camera over the turning ground: recorded pad moves, the matrix, and the slides of the
 * backdrop.
 */
#include "ff6.h"

/*
 * $C3 is the way the camera looks, 256 to a turn, $C5 its height, $C7 how fast the ground nears from line to
 * line. $B7 and $B9 are the matrix's centre, $BB to $C1 its four numbers, $35 and $37 the ground's scrolling,
 * $39 and $3B the backdrop's. $04 and $05 hold the pads as the hardware gives them.
 */

/*
 * @routine C3:CAA2 EndingBackdropSlideBack
 * WHAT IT DOES: The task that slides the backdrop to the right, a dot every other frame.
 * HOW: Takes one from the second layer's place across when the frame count is even.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingBackdropSlideBack(void)
{
    if ((rd8(menu_blank_count) & 1) == 0) {
        (void)dec16(menu_layer2_across);
    }
    return true;
}

/*
 * @routine C3:CAB0 EndingBackdropSlideOn
 * WHAT IT DOES: The task that slides the backdrop to the left, a dot every other frame.
 * HOW: Adds one to the second layer's place across when the frame count is even.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingBackdropSlideOn(void)
{
    if ((rd8(menu_blank_count) & 1) == 0) {
        (void)inc16(menu_layer2_across);
    }
    return true;
}

/*
 * @routine C3:CF9A EndingCreepForward
 * WHAT IT DOES: The task that moves the camera slowly forward in the last names' scene.
 * HOW: Every other frame the ground's centre and scrolling go a dot up; every 128 frames the backdrop goes a
 * dot up too.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCreepForward(void)
{
    if ((rd8(menu_blank_count) & 0x7F) == 0) {
        (void)inc8(menu_layer2_down);
    }
    if ((rd8(menu_blank_count) & 1) == 0) {
        (void)dec16(ending_ground_centre_y);
        (void)dec16(menu_layer1_down);
    }
    return true;
}

/*
 * @routine C3:D122 EndingDrawAwayTask
 * WHAT IT DOES: The task that lets the ground draw away in the receding scene.
 * HOW: Calls the step below.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingDrawAwayTask(void)
{
    EndingDrawAwayStep();
    return true;
}

/*
 * @routine C3:D127 EndingDrawAwayStep
 * WHAT IT DOES: Makes the ground a little smaller.
 * HOW: Both sizes in the matrix grow by two of 256 a frame, so that more of the ground fits in the picture.
 * Every eighth frame the centre goes a dot up and a dot to the right.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingDrawAwayStep(void)
{
    if ((rd8(menu_blank_count) & 7) == 0) {
        (void)dec16(ending_ground_centre_y);
        (void)inc16(ending_ground_centre_x);
    }
    (void)inc16(ground_matrix_a);
    (void)inc16(ground_matrix_a);
    (void)inc16(ground_matrix_d);
    (void)inc16(ground_matrix_d);
}

/*
 * @routine C3:D1B6 EndingThirdLayerSlide
 * WHAT IT DOES: A task that slides the third layer down, a dot every fourth frame, until a given time.
 * HOW: The time is the word at $64, compared with the scene's frame count at $CF; once they are the same the
 * task is over.
 * WAITS: no.
 * Entry: nothing. Exit: true while the task goes on, false when it is over.
 */
bool EndingThirdLayerSlide(void)
{
    u16 now = rd16(ending_scene_frame);

    if (now == rd16(menu_number_kept)) {
        return false;
    }
    if ((rd8(menu_blank_count) & 3) == 0) {
        (void)dec16(menu_layer3_down);
    }
    return true;
}

/*
 * @routine C3:D225 EndingMovesStart
 * WHAT IT DOES: Starts the task that plays the camera's recorded moves.
 * HOW: The moves are kept as a list of pictures is: a word and the frames it stays. The word is a state of
 * the pads.
 * WAITS: no.
 * Entry: A is the list's bank, Y its address. Exit: nothing.
 */
void EndingMovesStart(u8 a, u16 y)
{
    enum { GROUP_SECOND = 1 };
    u16 slot = MenuTaskStart(GROUP_SECOND, at_EndingMovesTask).x;

    wr16(menu_task_animation + slot, y);
    wr8(menu_task_animation_bank + slot, a);
}

/*
 * @routine C3:D23F EndingMovesTask
 * WHAT IT DOES: The task that plays the camera's recorded moves.
 * HOW: Goes by its state: the first call sets it up, the others play.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingMovesTask(u16 a)
{
    return EndingMovesStateTable(a);
}

/*
 * @routine C3:D247 EndingMovesBegin
 * WHAT IT DOES: Sets the list of recorded moves to its first entry and plays the first frame.
 * HOW: With the routines that step through lists of pictures.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingMovesBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    (void)MenuPicturesBegin(slot);
    return EndingMovesPlay();
}

/*
 * @routine C3:D24F EndingMovesPlay
 * WHAT IT DOES: Puts the recorded state of the pads for this frame at $04, where EndingCameraTask reads it.
 * HOW: Moves the list on by a frame, then takes the word at the place in it.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMovesPlay(void)
{
    u16 slot = MenuPicturesStep();
    u8 place = rd8(menu_task_animation_step + slot);

    wr16(pads_bare_buttons, rd16(rd24(menu_scratch_address_2) + place));
    return true;
}

/* A register that takes its low byte and then its high byte. */
static void send_word(u32 reg, u32 low, u32 high)
{
    wr8(reg, rd8(low));
    wr8(reg, rd8(high));
}

/*
 * @routine C3:D263 EndingMatrixSend
 * WHAT IT DOES: Sends the matrix of the turning ground and its centre to the screen.
 * HOW: Six registers, each written twice, low byte first, from $BB to $C2 and $B7 to $BA.
 * WAITS: no; called in the vertical blank or with the screen off.
 * Entry: nothing. Exit: nothing.
 */
void EndingMatrixSend(void)
{
    send_word(M7A, ground_matrix_a, ground_matrix_a + 1);
    send_word(M7B, ground_matrix_b, ground_matrix_b + 1);
    send_word(M7C, ground_matrix_c, ground_matrix_c + 1);
    send_word(M7D, ground_matrix_d, ground_matrix_d + 1);
    send_word(M7X, ending_ground_centre_x, ending_ground_centre_x + 1);
    send_word(M7Y, ending_ground_centre_y, ending_ground_centre_y + 1);
}

/*
 * @routine C3:D2A0 EndingCameraStart
 * WHAT IT DOES: Starts the task that moves the camera by the pads.
 * HOW: In the first group of tasks, so it runs before the task that plays the recorded moves.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCameraStart(void)
{
    (void)MenuTaskStart(0, at_EndingCameraTask);
}

/*
 * @routine C3:D2A9 EndingCameraTask
 * WHAT IT DOES: The task that moves the camera by the pads' state at $04, usually a recorded one.
 * HOW: R and L turn it, X and Y change how fast the ground nears, A and B raise and lower it by $100, the
 * cross moves the ground's centre and scrolling a dot. Then the centre is kept in its range, and if
 * anything but the cross was held, the matrix for each line is worked out anew.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingCameraTask(void)
{
    enum { BUTTON_R = 0x10, BUTTON_L = 0x20, BUTTON_X = 0x40, BUTTON_A = 0x80 };
    enum { RIGHT = 0x01, LEFT = 0x02, DOWN = 0x04, UP = 0x08, BUTTON_Y = 0x40, BUTTON_B = 0x80 };
    enum { ALL_BUT_CROSS = 0xF0FF };

    if (rd8(pads_bare_buttons) & BUTTON_R) {
        (void)inc16(ending_ground_angle);
        (void)inc8(menu_hand_stops);
    }
    if (rd8(pads_bare_buttons) & BUTTON_L) {
        (void)dec16(ending_ground_angle);
        (void)dec8(menu_hand_stops);
    }
    if (rd8(pads_bare_buttons) & BUTTON_X) {
        (void)inc16(ending_ground_step);
    }
    if (rd8(pads_bare_buttons + 1) & BUTTON_Y) {
        (void)dec16(ending_ground_step);
    }
    if (rd8(pads_bare_buttons) & BUTTON_A) {
        (void)inc8(ending_ground_distance + 1);
    }
    if (rd8(pads_bare_buttons + 1) & BUTTON_B) {
        (void)dec8(ending_ground_distance + 1);
    }
    if (rd8(pads_bare_buttons + 1) & UP) {
        (void)dec16(ending_ground_centre_y);
        (void)dec16(menu_layer1_down);
    }
    if (rd8(pads_bare_buttons + 1) & DOWN) {
        (void)inc16(ending_ground_centre_y);
        (void)inc16(menu_layer1_down);
    }
    if (rd8(pads_bare_buttons + 1) & LEFT) {
        (void)dec16(ending_ground_centre_x);
        (void)dec16(menu_layer1_across);
    }
    if (rd8(pads_bare_buttons + 1) & RIGHT) {
        (void)inc16(ending_ground_centre_x);
        (void)inc16(menu_layer1_across);
    }
    EndingCentreWrap();
    if ((rd16(pads_bare_buttons) & ALL_BUT_CROSS) != 0) {
        EndingGroundTables();
#if JP
        EndingMatrixFirstLine();
#endif
    }
    return true;
}

#if JP
/*
 * @routine_jp C3:E2BF EndingMatrixFirstLine
 * WHAT IT DOES: Makes the first line of the tables for the matrix good, and gives the registers' own copy the
 * same values.
 * HOW: The first entry of the tables at $07C2, $0984 and $0B46 is copied over the second. Then the second
 * entry of the table at $0600 goes to $BB and $C1, those of the next two tables to $BD and $BF. The US
 * version does without.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMatrixFirstLine(void)
{
    u16 size;

    wr16(ending_ground_sines, rd16(ending_ground_cosines + 448));
    wr16(ending_ground_sines_negative, rd16(the_end_star_colours + 4));
    wr16(ending_ground_fourth_second, rd16(ending_ground_sines_negative + 448));
    size = rd16(ending_ground_cosines);
    wr16(ground_matrix_a, size);
    wr16(ground_matrix_d, size);
    wr16(ground_matrix_b, rd16(ending_ground_sines));
    wr16(ground_matrix_c, rd16(ending_ground_sines_negative));
}
#endif

/*
 * @routine C3:D338 EndingCentreWrap
 * WHAT IT DOES: Keeps the ground's centre in the range the registers take.
 * HOW: Thirteen bits each across and down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCentreWrap(void)
{
    enum { THIRTEEN_BITS = 0x1FFF };

    wr16(ending_ground_centre_x, rd16(ending_ground_centre_x) & THIRTEEN_BITS);
    wr16(ending_ground_centre_y, rd16(ending_ground_centre_y) & THIRTEEN_BITS);
}

/*
 * @routine C3:D3E6 EndingCameraReset
 * WHAT IT DOES: Puts the camera at rest over the middle of the ground.
 * HOW: Centre at $100 across and $80 down, scrolling $80 across, looking straight on from a height of $100,
 * every line alike.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCameraReset(void)
{
    wr16(ending_ground_centre_x, 0x0100);
    wr16(ending_ground_centre_y, 0x0080);
    wr16(menu_layer1_across, 0x0080);
    wr16(menu_layer1_down, 0);
    wr8(menu_hand_place_y + 1, 0);
    wr8(menu_hand_stops, 0x40);
    wr16(ending_ground_step, 0);
    wr16(ending_ground_distance, 0x0100);
    wr16(ending_ground_angle, 0);
}
