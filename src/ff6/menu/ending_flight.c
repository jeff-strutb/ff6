/* The ending's scenes that fly over a landscape laid flat. */
#include "ff6.h"

/*
 * The landscape is the screen's turning layer. $C3 is the angle, $C5 the depth at the last line
 * and $C7 what is taken from it for each step further up; $B7 and $B9 are the middle of the turning, $35
 * and $37 the layer's place. A task holds down buttons from a list to steer all this.
 */
enum { SCENE_BANK = 0xC2, SPRITE_BANK = 0xCF };

/* Steps that the scenes set when they are ready. */
enum { STEP_END = 0x00, STEP_WAIT = 0x03 };

enum { QUARTER_DOT_LEFT = 0xFFC0, EIGHTH_DOT_UP = 0xFFE0, RIGHT_EDGE = 0xF8 };

/* Gives a task its bank of pictures and its place. */
static void set_bank_and_place(u16 task, u8 bank, u8 across, u8 down)
{
    wr8(menu_task_animation_bank + task, bank);
    wr8(menu_task_across + task, across);
    wr8(menu_task_down + task, down);
}

/* Reckons the turning layer's table anew; the Japanese version also copies its first values. */
static void reckon_view(void)
{
    EndingGroundTables();
#if JP
    EndingMatrixFirstLine();
#endif
}

/*
 * @routine C3:C5E1 EndingSceneTwoBands
 * WHAT IT DOES: Step 5: sets up the scene whose picture has two bands that move by themselves.
 * HOW: Sets the video registers, the pictures and the table channels up. The second band's
 * place and middle, eight words at $7E:B68D, go to the screen by a table channel and are moved by the
 * task EndingBandsTask. Tasks for the credits and for a flicker are started as well. 540 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneTwoBands(void)
{
    enum { FRAMES = 0x021C };
    u16 zero;

    EndingOtherLetterColours();
    EndingGroundSceneRegisters();
    EndingGroundProducer();
    EndingCameraReset();
    EndingGroundHorizonChannels();
    wr16(menu_list_place_kept, 0x0010);
    wr16(menu_unpacked, 0xFFF1);
    wr16(menu_unpacked + 2, 0x002E);
    wr16(menu_unpacked + 8, 0x0071);
    wr16(menu_unpacked + 10, 0x008D);
    wr16(ending_ground_step, 0x005E);
    wr16(ending_ground_distance, 0x2F00);
    wr16(ending_ground_centre_x, 0x0100);
    wr16(ending_ground_centre_y, 0x0311);
    wr16(menu_layer1_across, 0x0080);
    wr16(menu_layer1_down, 0x0291);
    reckon_view();
    zero = rd16(zero_word);
    wr16(ending_scene_frame, zero);
    EndingTextsProducer();
    (void)MenuTaskStart(2, at_EndingCreditsProducer);
    (void)MenuTaskStart(2, at_EndingBandsTask);
    (void)MenuTaskStart(0, at_EndingFlickerTask);
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingColoursAlike();
    wr8(menu_step, STEP_WAIT);
    wr16(menu_wait_frames, FRAMES);
    EndingLightenStart();
}

/*
 * @routine C3:C681 EndingBandsTask
 * WHAT IT DOES: Task: moves the two bands of the scene of step 5.
 * HOW: Jump table of three states. The scene's setting up starts it; it is in the ending's
 * table of steps too, as step 6, which no scene asks for.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool EndingBandsTask(u16 a)
{
    return EndingBandsStateTable(a);
}

/*
 * @routine C3:C68B EndingBandsBegin
 * WHAT IT DOES: First state of the bands: moves on to the next one and does it.
 * HOW: Sets a count of 590 frames in the slot, which nothing here looks at.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingBandsBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_counter + task, 0x024E);
    return EndingBandsGrow();
}

/*
 * @routine C3:C69A EndingBandsGrow
 * WHAT IT DOES: Second state of the bands: changes the size of the first band's picture and moves the
 * second band.
 * HOW: Every other frame the value at $8E goes up by one. It is the first word of the turning table at
 * $0600; the first words of the two tables after it are 0, so that nothing turns there.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingBandsGrow(void)
{
    enum { ODD_FRAME = 0x01 };
    u16 size;

    if (!(rd8(menu_blank_count) & ODD_FRAME)) {
        (void)inc16(menu_list_place_kept);
    }
    size = rd16(menu_list_place_kept);
    wr16(ending_ground_cosine_first, size);
    wr16(ending_ground_cosines + 448, 0);
    wr16(the_end_star_colours + 4, 0);
    EndingBandMoveOn();
    return true;
}

/*
 * @routine C3:C6BA EndingBandsMove
 * WHAT IT DOES: Third state of the bands: only moves the second one.
 * HOW: Nothing in the first two states leads here.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingBandsMove(void)
{
    EndingBandMoveOn();
    return true;
}

/*
 * @routine C3:C6BF EndingBandMoveOn
 * WHAT IT DOES: Moves the second band a dot sideways, and the middle of its turning with it.
 * HOW: Writes the words that the table channels read: place across and down at $7E:B691, middle
 * across and down at $7E:B699. As part of a task it runs with data bank $7E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingBandMoveOn(void)
{
    u16 v;

    (void)dec16(menu_layer1_across);
    (void)dec16(ending_ground_centre_x);
    v = rd16(menu_layer1_across);
    wr16(menu_unpacked + 4, v);
    v = rd16(menu_layer1_down);
    wr16(menu_unpacked + 6, v);
    v = rd16(ending_ground_centre_x);
    wr16(menu_unpacked + 12, v);
    v = rd16(ending_ground_centre_y);
    wr16(menu_unpacked + 14, v);
}

/*
 * @routine C3:C794 EndingSceneCredits
 * WHAT IT DOES: Step 9: sets up the long flight with credits. Most numbers of the ending's
 * table without a scene of their own lead here too.
 * HOW: Sets the video registers, the pictures, the table channels and the palettes up; starts the
 * tasks that steer by a list and that show the credits, and goes on to the next step. 960 frames.
 * WAITS: no.
 * Entry: the step at $26. Exit: nothing.
 */
void EndingSceneCredits(void)
{
    enum { FRAMES = 0x03C0 };
    u16 zero;

    EndingOtherLetterColours();
    EndingGroundSceneRegisters();
    EndingGroundDirector();
    EndingCameraReset();
    EndingGroundWholeChannels();
    EndingSceneColours();
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingMovesStart(SCENE_BANK, VER(0x8A70, 0x8A60));
    EndingTextsDirector();
    zero = rd16(zero_word);
    wr16(ending_scene_frame, zero);
    (void)MenuTaskStart(2, at_EndingCreditsDirector);
    EndingCameraStart();
    (void)inc8(menu_step);
    wr16(menu_wait_frames, FRAMES);
    EndingLightenStart();
}

/*
 * @routine C3:C7D2 EndingStepCreditsPiece
 * WHAT IT DOES: Step 10: after the first part of the flight, lets a thing of two pieces cross the
 * picture.
 * HOW: Waits for the count at $20, starts the pieces and goes on for 2160 frames more.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepCreditsPiece(void)
{
    enum { FRAMES = 0x0870 };

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    (void)inc8(menu_step);
    wr16(menu_wait_frames, FRAMES);
    EndingCrossingStart();
}

/*
 * @routine C3:C7E1 EndingStepCreditsLast
 * WHAT IT DOES: Step 11: at the end of the flight changes a palette for the last 120 frames.
 * HOW: Waits for the count at $20, then starts a fade of the sixteen colours at $7E:30A9, a step
 * every two frames.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepCreditsLast(void)
{
    enum { FRAMES = 0x0078, COLOURS = 0x30A9, NEW_COLOURS = VER(0x10D4, 0x113F), FRAMES_A_STEP = 2 };

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    wr8(menu_step, STEP_WAIT);
    wr16(menu_wait_frames, FRAMES);
    wr8(menu_scratch_bank_2, 0xC3);
    wr16(menu_scratch_address_1, COLOURS);
    wr16(menu_scratch_address_2, NEW_COLOURS);
    MenuPaletteFadeStart(FRAMES_A_STEP, NEW_COLOURS, COLOURS);
}

/*
 * @routine C3:C802 EndingCrossingStart
 * WHAT IT DOES: Starts the two pieces that cross the picture together from its right edge.
 * HOW: Two tasks in groups 1 and 3, sixteen lines apart, with the same speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCrossingStart(void)
{
    u16 piece = EndingMoverStart();

    EndingCrossingSet(VER(0x8CDC, 0x8CCC), piece);
    set_bank_and_place(piece, SCENE_BANK, RIGHT_EDGE, 0xA0);
    piece = MenuTaskStart(3, at_EndingDriftTimedTask).x;
    EndingCrossingSet(VER(0x8CF0, 0x8CE0), piece);
    set_bank_and_place(piece, SCENE_BANK, RIGHT_EDGE, 0xB0);
}

/*
 * @routine C3:C846 EndingMoverStart
 * WHAT IT DOES: Starts a task that moves a sprite for a number of frames.
 * HOW: Task routine C3:DE84, in group 1. The caller sets the slot.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingMoverStart(void)
{
    return MenuTaskStart(1, at_EndingDriftTimedTask).x;
}

/*
 * @routine C3:C84F EndingCrossingSet
 * WHAT IT DOES: Sets the pictures, the speed and the time of a piece that crosses the picture.
 * HOW: A quarter of a dot to the left and an eighth up each frame, for 1024 frames.
 * WAITS: no.
 * Entry: A is the list of pictures, X the task's slot. Exit: nothing.
 */
void EndingCrossingSet(u16 a, u16 x)
{
    enum { TIME = 0x0400 };

    wr16(menu_task_animation + x, a);
    wr16(menu_task_speed_across + x, QUARTER_DOT_LEFT);
    wr16(menu_task_speed_down + x, EIGHTH_DOT_UP);
    wr16(menu_task_counter + x, TIME);
}

/*
 * @routine C3:C869 EndingFlightFourSeconds
 * WHAT IT DOES: Step 2: sets up a flight of 240 frames.
 * HOW: The common setting up, then a list for the steering; goes on to step 3.
 * WAITS: no.
 * Entry: the step at $26. Exit: nothing.
 */
void EndingFlightFourSeconds(void)
{
    enum { FRAMES = 0x00F0 };

    EndingShortSetup();
    wr16(menu_wait_frames, FRAMES);
    EndingMovesStart(SCENE_BANK, VER(0x8B3C, 0x8B2C));
    (void)inc8(menu_step);
    EndingLightenStart();
}

/*
 * @routine C3:C87E EndingShortSetup
 * WHAT IT DOES: What the two short flights set up alike.
 * HOW: Video registers, pictures, table channels, palettes, the depth, and the task that steers by
 * the held buttons.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingShortSetup(void)
{
    EndingGroundSceneRegisters();
    EndingGroundDirector();
    EndingCameraReset();
    EndingGroundWholeChannels();
    EndingSceneColours();
    EndingCreditColoursBlack();
    wr16(ending_ground_step, 0x0200);
    wr16(ending_ground_distance, 0xF000);
    reckon_view();
    EndingGroundColours();
    EndingCameraStart();
}

/*
 * @routine C3:C8AD EndingFlightTwoSeconds
 * WHAT IT DOES: Step 4: sets up a flight of 120 frames.
 * HOW: The common setting up with another depth, reckoned anew, and a list for the steering;
 * goes on to step 3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFlightTwoSeconds(void)
{
    enum { FRAMES = 0x0078 };

    EndingShortSetup();
    wr16(ending_ground_step, 0x8000);
    wr16(ending_ground_distance, 0x8000);
    reckon_view();
    wr16(menu_wait_frames, FRAMES);
    EndingMovesStart(SCENE_BANK, VER(0x8B42, 0x8B32));
    wr8(menu_step, STEP_WAIT);
    EndingLightenStart();
}

/*
 * @routine C3:C8D1 EndingScenePieces
 * WHAT IT DOES: Step 12: sets up the flight in which pieces drift across the picture.
 * HOW: As the long flight, with other pictures, colour added to the first layer alone, six pieces
 * and other credits. 1080 frames; goes on to the next step.
 * WAITS: no.
 * Entry: the step at $26. Exit: nothing.
 */
void EndingScenePieces(void)
{
    enum { FRAMES = 0x0438 };
    u16 zero;

    EndingGroundSceneRegisters();
    EndingAddToLayer1();
    EndingGroundField();
    EndingCameraReset();
    EndingGroundWholeChannels();
    wr16(ending_ground_distance, 0x1000);
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingSceneColours();
    EndingMovesStart(SCENE_BANK, VER(0x8AD9, 0x8AC9));
    EndingSwayersFirstSet();
    EndingTextsPlanners();
    zero = rd16(zero_word);
    wr16(ending_scene_frame, zero);
    (void)MenuTaskStart(2, at_EndingCreditsPlanners);
    EndingCameraStart();
    wr16(menu_wait_frames, FRAMES);
    (void)inc8(menu_step);
    EndingLightenStart();
}

/*
 * @routine C3:C917 EndingStepPiecesLast
 * WHAT IT DOES: Step 13: after the first part of that flight, starts two more sprites.
 * HOW: Waits for the count at $20, then goes on to step 0 with 720 frames left.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepPiecesLast(void)
{
    enum { FRAMES = 0x02D0 };

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    EndingLastSpritesStart();
    wr8(menu_step, STEP_END);
    wr16(menu_wait_frames, FRAMES);
}

/* Gives a task one of the two sprites that come in slowly from the right. */
static void set_slow_sprite(u16 task, u16 pictures, u8 down)
{
    wr16(menu_task_animation + task, pictures);
    wr16(menu_task_speed_across + task, QUARTER_DOT_LEFT);
    set_bank_and_place(task, SPRITE_BANK, RIGHT_EDGE, down);
}

/*
 * @routine C3:C926 EndingSpriteUnused
 * WHAT IT DOES: Starts one of the sprites of EndingLastSpritesStart by itself, 32 lines lower. Nothing
 * calls it.
 * HOW: A task that moves a sprite without end; a quarter of a dot to the left each frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSpriteUnused(void)
{
    set_slow_sprite(EndingFigureStart(), VER(0xF7FD, 0xF7AD), 0x70);
}

/*
 * @routine C3:C94E EndingLastSpritesStart
 * WHAT IT DOES: Starts two sprites that come in from the right edge at the same height, the
 * second 64 frames after the first.
 * HOW: The first is a task that moves a sprite without end; the second waits before it does so.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLastSpritesStart(void)
{
    u16 second;

    set_slow_sprite(EndingFigureStart(), VER(0xF809, 0xF7B9), 0x50);
    second = MenuTaskStart(1, at_EndingLateSpriteTask).x;
    set_slow_sprite(second, VER(0xF7FD, 0xF7AD), 0x50);
}

/*
 * @routine C3:C9A2 EndingLateSpriteTask
 * WHAT IT DOES: Task: a sprite that waits before it moves.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true, which keeps the task.
 */
bool EndingLateSpriteTask(u16 a)
{
    return EndingLateSpriteStateTable(a);
}

/*
 * @routine C3:C9AA EndingLateSpriteBegin
 * WHAT IT DOES: First state of the late sprite: sets its wait and its first picture.
 * HOW: 64 frames; moves on to the next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as EndingLateSpriteMove.
 */
bool EndingLateSpriteBegin(void)
{
    enum { WAIT_FRAMES = 0x0040 };
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_counter + task, WAIT_FRAMES);
    (void)MenuPicturesBegin(task);
    return EndingLateSpriteMove();
}

/*
 * @routine C3:C9BC EndingLateSpriteMove
 * WHAT IT DOES: Second state of the late sprite: counts its wait down, then moves and draws it.
 * HOW: It is not drawn while it waits.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true, which keeps the task.
 */
bool EndingLateSpriteMove(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        (void)EndingDriftStep();
    } else {
        EndingTaskCountDown();
    }
    return true;
}
