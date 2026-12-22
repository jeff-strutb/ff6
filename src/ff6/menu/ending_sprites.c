/* The ending's flying and swaying sprites: tasks that move by a sine table or along a path in ROM. */
#include "ff6.h"

/*
 * A task's slot is a word in each of the tables from $3249 on. $3649 is its state, $32C9 and $35CA its
 * list of pictures and the list's bank, $33C9 and $3449 its place across and down in 1/256 dots, $34C9 and
 * $3549 its speeds, or the middle of a sway, $3349 its angle or a count of frames. $2D is the running
 * task's slot. A task gives true to go on and false when it is over.
 */
enum { NEGATIVE = 0x8000, SPRITE_DATA_BANK = 0xCF, LISTS_BANK = 0xC2, GROUP_SECOND = 1, GROUP_THIRD = 2 };

/* Keeps a wave with its sign at $EB and its size at $E0. */
static void split_wave(u16 wave)
{
    u16 size;

    wr16(menu_scratch_address_2, wave);
    wr16(menu_scratch_byte_1, wave);
    size = rd16(menu_scratch_byte_1);
    if (size & NEGATIVE) {
        size = (u16)-size;
    }
    wr16(menu_scratch_byte_1, size);
}

static bool wave_is_negative(void)
{
    return (rd16(menu_scratch_address_2) & NEGATIVE) != 0;
}

/* A sixteenth of the wave at $EB, the sign put back. */
static u16 small_wave(void)
{
    if (wave_is_negative()) {
        return (u16)-EndingWaveSixteenth();
    }
    return EndingWaveSixteenth();
}

/* An entry of four bytes: the list of pictures, the middle across, the place down. */
static void read_swayer(u16 slot, u32 entry)
{
    u16 list = rd16(entry);

    wr16(menu_task_animation + slot, list);
    wr8(menu_task_bar_begin + slot, rd8(entry + 2));
    wr8(menu_task_down + slot, rd8(entry + 3));
}

enum { SWAYER_BYTES = 4, SWAYERS_BYTES = 6 * SWAYER_BYTES };

/*
 * @routine C3:CAC7 EndingSwayersFirstSet
 * WHAT IT DOES: Starts six small swaying sprites that move with the picture's first layer.
 * HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down. Bit 0
 * of $364A ties the sprite to the layer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSwayersFirstSet(void)
{
    enum { WITH_LAYER = 1 };
    u16 entry = rd16(zero_word);

    do {
        u16 slot = EndingSwayerStart();

        read_swayer(slot, ending_swayers_1 + entry);
        wr8(menu_task_look + slot, WITH_LAYER);
        entry = (u16)(entry + SWAYER_BYTES);
    } while (entry != SWAYERS_BYTES);
}

/*
 * @routine C3:CAFD EndingSwayersSecondSet
 * WHAT IT DOES: Starts the six small swaying sprites of the designers' scene.
 * HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSwayersSecondSet(void)
{
    u16 entry = rd16(zero_word);

    do {
        u16 slot = EndingSwayerStart();

        read_swayer(slot, ending_swayers_2 + entry);
        entry = (u16)(entry + SWAYER_BYTES);
    } while (entry != SWAYERS_BYTES);
}

/*
 * @routine C3:CB2E EndingSwayersThirdSet
 * WHAT IT DOES: Starts the six small swaying sprites of the engineers' scene.
 * HOW: Six entries of four bytes in ROM: the list of pictures, the middle across and the place down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSwayersThirdSet(void)
{
    u16 entry = rd16(zero_word);

    do {
        u16 slot = EndingSwayerStart();

        read_swayer(slot, ending_swayers_3 + entry);
        entry = (u16)(entry + SWAYER_BYTES);
    } while (entry != SWAYERS_BYTES);
}

/*
 * @routine C3:CB5F EndingSwayerStart
 * WHAT IT DOES: Starts the task of one small swaying sprite.
 * HOW: In the third group of tasks.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingSwayerStart(void)
{
    return MenuTaskStart(GROUP_THIRD, at_EndingSwayerTask).x;
}

/*
 * @routine C3:CB68 EndingSwayerTask
 * WHAT IT DOES: The task of a small swaying sprite.
 * HOW: Goes by its state: the first call sets it up, the others move it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingSwayerTask(u16 a)
{
    return EndingSwayerStateTable(a);
}

/*
 * @routine C3:CB70 EndingSwayerBegin
 * WHAT IT DOES: Sets up a small swaying sprite and moves it for the first time.
 * HOW: So that the sprites do not sway in step, the angle to start from is a byte of this very program:
 * the one at the task routine's address plus the slot. It differs between the versions with the
 * addresses in the code.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingSwayerBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_counter + 1 + slot, 0);
    wr8(menu_task_counter + slot, rd8(ending_swayer_angles + slot));
    wr8(menu_task_animation_bank + slot, SPRITE_DATA_BANK);
    (void)MenuPicturesBegin(slot);
    return EndingSwayerMove();
}

/*
 * @routine C3:CB87 EndingSwayerMove
 * WHAT IT DOES: Moves a small swaying sprite by a frame and draws it.
 * HOW: Sets its place from the angle, turns the angle on by one of 256, then moves by the speeds. The word at
 * $34C9 is the sway's middle and is added again there as a speed, so the sprite stands about twice that
 * place across.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSwayerMove(void)
{
    u16 slot = EndingSwayAcross(rd16(menu_task_slot));

    (void)inc8(menu_task_counter + slot);
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:CB94 EndingSwayAcross
 * WHAT IT DOES: Sets a sprite's place across by a cosine about its middle.
 * HOW: The cosine of the angle at $3349, a sixteenth of it, is added to the middle at $34C9. $EB keeps the
 * wave, $E0 its size.
 * WAITS: no.
 * Entry: X is the task's slot. Exit: X is the slot at $2D.
 */
u16 EndingSwayAcross(u16 x)
{
    u16 wave, slot;

    split_wave(EndingCosine(LO(rd16(menu_task_counter + x))));
    wave = small_wave();
    slot = rd16(menu_task_slot);
    wr16(menu_task_across_fine + slot, (u16)(wave + rd16(menu_task_speed_across + slot)));
    return slot;
}

/*
 * @routine C3:CBC6 EndingBobberTask
 * WHAT IT DOES: The task of the designers' scene's large sprite, which bobs up and down.
 * HOW: Goes by its state: the first call sets it up, the others move it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingBobberTask(u16 a)
{
    return EndingBobberStateTable(a);
}

/*
 * @routine C3:CBCE EndingBobberBegin
 * WHAT IT DOES: Sets up the large bobbing sprite and moves it for the first time.
 * HOW: Angle 0, $78 dots across, the sway's middle at $20.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingBobberBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_counter + 1 + slot, 0);
    wr8(menu_task_counter + slot, 0);
    wr8(menu_task_across + slot, 0x78);
    wr8(menu_task_bar_step + slot, 0x20);
    (void)MenuPicturesBegin(slot);
    return EndingBobberMove();
}

/*
 * @routine C3:CBE6 EndingBobberMove
 * WHAT IT DOES: Moves the large bobbing sprite by a frame and draws it; for part of each turn it gives off
 * puffs.
 * HOW: Sets its place down from the angle and turns the angle on by one of 256; below $38 the puffs come.
 * The middle at $3549 is added once more as a speed when the sprite is moved, so it bobs about line $40.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingBobberMove(void)
{
    enum { PUFFS_END = 0x38 };
    u16 slot;
    u8 angle;

    (void)EndingSwayDown(rd16(menu_task_slot));
    slot = rd16(menu_task_slot);
    (void)inc8(menu_task_counter + slot);
    angle = rd8(menu_task_counter + slot);
    if (angle < PUFFS_END) {
        EndingPuffStart();
    }
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:CBFF EndingSwayDown
 * WHAT IT DOES: Sets a sprite's place down by a sine about its middle.
 * HOW: The sine of the angle at $3349, a sixteenth of it, is added to the middle at $3549. $EB keeps the
 * wave, $E0 its size.
 * WAITS: no.
 * Entry: X is the task's slot. Exit: X is the slot at $2D.
 */
u16 EndingSwayDown(u16 x)
{
    u16 wave, slot;

    split_wave(EndingSine(LO(rd16(menu_task_counter + x))));
    wave = small_wave();
    slot = rd16(menu_task_slot);
    wr16(menu_task_down_fine + slot, (u16)(wave + rd16(menu_task_speed_down + slot)));
    return slot;
}

/*
 * @routine C3:CC31 EndingWaveSixteenth
 * WHAT IT DOES: Gives a sixteenth of the size at $E0.
 * HOW: Four shifts.
 * WAITS: no.
 * Entry: nothing. Exit: A is the result.
 */
u16 EndingWaveSixteenth(void)
{
    return rd16(menu_scratch_byte_1) >> 4;
}

/*
 * @routine C3:CC38 EndingPuffStart
 * WHAT IT DOES: Every fourth frame starts a small sprite that drifts away from the bobbing one.
 * HOW: It begins at $7E across and $7C down and moves a dot to the right and half a dot up each frame; $18
 * goes to its count at $3349.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingPuffStart(void)
{
    enum { ONE_DOT = 0x0100, HALF_DOT_UP = 0xFF80 };
    u16 slot;

    if (rd8(menu_blank_count) & 3) {
        return;
    }
    slot = EndingMoverStart();
    wr16(menu_task_animation + slot, VER(0x8D0B, 0x8CFB));
    wr16(menu_task_speed_across + slot, ONE_DOT);
    wr16(menu_task_speed_down + slot, HALF_DOT_UP);
    wr8(menu_task_counter + slot, 0x18);
    wr8(menu_task_animation_bank + slot, LISTS_BANK);
    wr8(menu_task_across + slot, 0x7E);
    wr8(menu_task_down + slot, 0x7C);
}

/*
 * @routine C3:CC79 EndingArcTask
 * WHAT IT DOES: The task of a sprite that flies a great arc across the picture.
 * HOW: Goes by its state: the first call sets it up, the others move it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingArcTask(u16 a)
{
    return EndingArcStateTable(a);
}

/*
 * @routine C3:CC81 EndingArcBegin
 * WHAT IT DOES: Sets up the sprite that flies the arc and moves it for the first time.
 * HOW: Angle $10, the arc's middle at the picture's corner. Its place across is not set: it is what the
 * slot's last task left, and if that is less than 8 dots the first move already ends the task.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingArcBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_animation_bank + slot, SPRITE_DATA_BANK);
    wr16(menu_task_animation + slot, VER(0xF772, 0xF722));
    wr16(menu_task_counter + slot, 0x0010);
    wr8(menu_task_bar_begin + slot, 0);
    wr8(menu_task_bar_step + slot, 0);
    (void)MenuPicturesBegin(slot);
    return EndingArcMove();
}

/*
 * @routine C3:CCA8 EndingArcMove
 * WHAT IT DOES: Moves the sprite that flies the arc by a frame and draws it, until it nears the left edge.
 * HOW: Its place is the middle plus twice the cosine across and the sine down, kept to 16 bits; the angle
 * goes on by one of 256. With less than 8 dots across the task is over.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingArcMove(void)
{
    enum { LEFT_EDGE = 8 };
    u16 slot = rd16(menu_task_slot);
    u16 wave;
    bool negative;

    if (rd8(menu_task_across + slot) < LEFT_EDGE) {
        return false;
    }
    split_wave(EndingCosine(LO(rd16(menu_task_counter + slot))));
    negative = wave_is_negative();
    wave = (u16)(rd16(menu_scratch_byte_1) << 1);
    if (negative) {
        wave = (u16)-wave;
    }
    slot = rd16(menu_task_slot);
    wr16(menu_task_across_fine + slot, (u16)(wave + rd16(menu_task_speed_across + slot)));

    split_wave(EndingSine(LO(rd16(menu_task_counter + slot))));
    negative = wave_is_negative();
    wave = rd16(menu_scratch_byte_1);
    if (negative) {
        wave = (u16)-wave;
    }
    slot = rd16(menu_task_slot);
    wr16(menu_task_down_fine + slot, (u16)(wave + rd16(menu_task_speed_down + slot)));
    (void)inc16(menu_task_counter + slot);
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:CD97 EndingFlyerStart
 * WHAT IT DOES: Starts the task of one of the four flying sprites of the engineers' scene.
 * HOW: In the third group of tasks.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingFlyerStart(void)
{
    return MenuTaskStart(GROUP_THIRD, at_EndingFlyerTask).x;
}

/*
 * @routine C3:CDEA EndingFlyerTask
 * WHAT IT DOES: The task of a sprite that flies a path of seven legs.
 * HOW: Goes by its state: 0 sets it up, 1 to 7 fly the legs, 8 flies on until the left edge.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingFlyerTask(u16 a)
{
    return EndingFlyerStateTable(a);
}

/*
 * @routine C3:CE00 EndingFlyerBegin
 * WHAT IT DOES: Sets up a flying sprite, gives it the first leg and moves it for the first time.
 * HOW: $35C9 is the number of the next leg.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingFlyerBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr16(menu_task_animation + slot, VER(0xF74F, 0xF6FF));
    wr8(menu_task_animation_bank + slot, SPRITE_DATA_BANK);
    wr8(menu_task_own + slot, 0);
    EndingFlyerNextLeg();
    (void)MenuPicturesBegin(rd16(menu_task_slot));
    return EndingFlyerMove();
}

/*
 * @routine C3:CE1F EndingFlyerMove
 * WHAT IT DOES: Moves a flying sprite by a frame and draws it, taking the next leg when one is flown.
 * HOW: $3349 counts the leg's frames down; at 0 the next leg is read first.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingFlyerMove(void)
{
    u16 slot = rd16(menu_task_slot);

    if (rd16(menu_task_counter + slot) == 0) {
        EndingFlyerNextLeg();
        (void)rd16(menu_task_slot);
    }
    EndingTaskCountDown();
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:CE33 EndingFlyerLeave
 * WHAT IT DOES: Moves a flying sprite on its last leg until it has left the picture.
 * HOW: Moves and draws it, then looks at its place across: at 0 the task is over.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingFlyerLeave(void)
{
    u16 slot;

    (void)EndingDriftStep();
    slot = rd16(menu_task_slot);
    return rd8(menu_task_across + slot) != 0;
}

/*
 * @routine C3:CE43 EndingFlyerNextLeg
 * WHAT IT DOES: Gives a flying sprite its next leg.
 * HOW: Counts the leg and the state up. A leg is eight bytes in ROM: the speeds across and down in 1/256
 * dots and the frames it lasts; the last two bytes are not used.
 * WAITS: no.
 * Entry: the task at $2D. Exit: nothing.
 */
void EndingFlyerNextLeg(void)
{
    enum { LEG_SHIFT = 3 };
    u16 slot = rd16(menu_task_slot);
    u8 number = rd8(menu_task_own + slot);
    u16 leg;

    (void)inc8(menu_task_own + slot);
    (void)inc8(menu_task_state + slot);
    leg = (u8)(number << LEG_SHIFT);
    wr16(menu_task_speed_across + slot, rd16(ending_flyer_legs + leg));
    wr16(menu_task_speed_down + slot, rd16(ending_flyer_legs + 2 + leg));
    wr16(menu_task_counter + slot, rd16(ending_flyer_legs + 4 + leg));
}

/*
 * @routine C3:CFB2 EndingPairLeftStart
 * WHAT IT DOES: Starts the left sprite of a pair in the last names' scene.
 * HOW: A sprite that sways up and down, with its own list of pictures.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingPairLeftStart(void)
{
    enum { LEFT_ONE = VER(0x8D3E, 0x8D2E) };
    u16 slot = EndingFloaterStart();

    wr8(menu_task_animation_bank + slot, LISTS_BANK);
    wr16(menu_task_animation + slot, LEFT_ONE);
    return slot;
}

/*
 * @routine C3:CFC7 EndingPairRightStart
 * WHAT IT DOES: Starts the right sprite of a pair in the last names' scene.
 * HOW: A sprite that sways up and down, with its own list of pictures.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingPairRightStart(void)
{
    enum { RIGHT_ONE = VER(0x8D91, 0x8D81) };
    u16 slot = EndingFloaterStart();

    wr8(menu_task_animation_bank + slot, LISTS_BANK);
    wr16(menu_task_animation + slot, RIGHT_ONE);
    return slot;
}

/*
 * @routine C3:CFDC EndingFloaterStart
 * WHAT IT DOES: Starts the task of a sprite that sways up and down.
 * HOW: In the third group of tasks; the caller sets the pictures, the place across and the middle at $354A.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingFloaterStart(void)
{
    return MenuTaskStart(GROUP_THIRD, at_EndingFloaterTask).x;
}

/*
 * @routine C3:CFE5 EndingTaskCountDown
 * WHAT IT DOES: Takes one from the running task's count of frames.
 * HOW: The word at $3349.
 * WAITS: no.
 * Entry: the task at $2D. Exit: nothing.
 */
void EndingTaskCountDown(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)dec16(menu_task_counter + slot);
}

/*
 * @routine C3:CFEF EndingTaskSetCount
 * WHAT IT DOES: Sets a task's count of frames. Nothing found calls it.
 * HOW: The word at $3349.
 * WAITS: no.
 * Entry: X is the task's slot, Y the count. Exit: nothing.
 */
void EndingTaskSetCount(u16 x, u16 y)
{
    wr16(menu_task_counter + x, y);
}

/*
 * @routine C3:CFF8 EndingFloaterTask
 * WHAT IT DOES: The task of a sprite that sways up and down.
 * HOW: Goes by its state: the first call sets it up, the others move it. EndingFloaterStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool EndingFloaterTask(u16 a)
{
    return EndingFloaterStateTable(a);
}

/*
 * @routine C3:D000 EndingFloaterBegin
 * WHAT IT DOES: Sets up a sprite that sways up and down and moves it for the first time.
 * HOW: The angle begins at 0.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingFloaterBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_counter + slot, 0);
    (void)MenuPicturesBegin(slot);
    return EndingFloaterMove();
}

/*
 * @routine C3:D00B EndingFloaterMove
 * WHAT IT DOES: Moves a sprite that sways up and down by a frame and draws it.
 * HOW: Sets its place down from the angle and turns the angle on by one of 256.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingFloaterMove(void)
{
    u16 slot = EndingSwayDown(rd16(menu_task_slot));

    (void)inc8(menu_task_counter + slot);
    (void)MenuTaskDraw();
    return true;
}
