/* The title's moving layers: clouds rolled out line by line, two waving layers and the logo that grows. */
#include "ff6.h"

/*
 * Each layer has a table for the scrolling line by line, two words to a line, across and down: layer 1 at
 * $3D00, layer 2 at $4080, layer 3 at $4400. The waves work on 48 lines from line 64 on.
 */
enum {
    WAVE_TABLE_END = 48 * 4,
    LINE = 4,            /* bytes a line takes in a scroll table */
    WAVES_OVER = 0x80,   /* in $33, set by the scene when the waves are to end */
    NOTHING_TO_SEND = 0xFFFF /* in $10, the video memory address of what the vertical blank sends */
};

/* The size of a wave at an angle: height times the sine, over 256. The multiplier is the picture chip's,
   which is free only while a line's drawing is over. */
static u16 wave_offset(u8 angle, u8 height)
{
    u8 sine = CutsceneSine(angle);

    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    wr8(M7A, height);
    wr8(M7A, 0);
    wr8(M7B, sine);
    wr8(M7B, sine);
    return rd16(MPYM);
}

/*
 * @routine F0:53C5 CutsceneWaveSideTask
 * WHAT IT DOES: The task that waves layer 2 from side to side. In the Japanese version it is the one that
 * sends a piece of the title's map instead.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state, and the carry, 0 as the task list calls it. Exit: true while it goes
 * on, false when it is over.
 */
bool CutsceneWaveSideTask(u16 state, bool carry)
{
    return CutsceneWaveSideStateTable(state, carry);
}

/*
 * @routine F0:53CD CutsceneWaveSideStart
 * WHAT IT DOES: First frame of the wave: starts it at angle 0. In the Japanese version: prepares 32 cells of
 * the title's map and has the vertical blank send them.
 * HOW: Goes to the next state and runs on into it. The Japanese cells come from the unpacked graphics at
 * $7F:8CA0, moved to their tiles and colours by $0780, and the length sent starts at one cell. The first
 * addition takes the carry of the call, which the task list leaves at 0; in all others it is 0.
 * WAITS: for a line's end, in the US version, as the next state does.
 * Entry: the task in $1D; the carry. Exit: as the next state.
 */
bool CutsceneWaveSideStart(bool carry)
{
    u16 task = rd16(cutscene_task_now);
#if JP
    enum { CELLS = 32, VRAM_PLACE = 0x05A0 };
    u16 i;

    inc8(cutscene_task_state + task);
    for (i = 0; i != CELLS * 2; i += 2) {
        wr16(title_revealed_cells + i, (u16)(rd16(title_revealed_source + i) + 0x0780 + carry));
        carry = false;
    }
    task = rd16(cutscene_task_now);
    wr16(cutscene_task_work + task, 2);
    wr16(cutscene_send_vram, VRAM_PLACE);
    wr8(cutscene_send_from + 2, BANK(title_revealed_cells));
    wr16(cutscene_send_from, PTR(title_revealed_cells));
    return CutsceneMapRevealStep();
#else
    (void)carry;
    inc8(cutscene_task_state + task);
    wr8(cutscene_task_speed_x + 1 + task, 0);
    return CutsceneWaveSideStep();
#endif
}

#if JP
/*
 * @routine_jp F0:535D CutsceneMapRevealStep
 * WHAT IT DOES: Shows a piece of the title's map from left to right.
 * HOW: The length that the vertical blank sends grows by a cell, two bytes, each frame until it is the whole
 * row of 32.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneMapRevealStep(void)
{
    u16 task = rd16(cutscene_task_now);
    u16 length = rd16(cutscene_task_work + task);

    if (length == 0x0040) {
        return false;
    }
    wr16(cutscene_send_size, length);
    inc16(cutscene_task_work + task);
    inc16(cutscene_task_work + task);
    return true;
}

/*
 * @routine_jp F0:5379 CutsceneWaveSideTaskJp
 * WHAT IT DOES: The task that waves layer 2 from side to side.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWaveSideTaskJp(u16 state)
{
    return CutsceneWaveSideStateJpTable(state);
}

/*
 * @routine_jp F0:5381 CutsceneWaveSideStartJp
 * WHAT IT DOES: First frame of the wave: starts it at angle 0.
 * HOW: Goes to the next state and runs on into it.
 * WAITS: for a line's end, as the next state does.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneWaveSideStartJp(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(cutscene_task_speed_x + 1 + task, 0);
    return CutsceneWaveSideStep();
}
#endif

/*
 * @routine F0:53D5 CutsceneWaveSideStep
 * WHAT IT DOES: Waves layer 2 from side to side, up to four dots each way.
 * HOW: Each of the 48 lines is moved by the sine of its angle, four units on from the line above; the whole
 * wave turns by one unit a frame.
 * WAITS: for a line's end before each product.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWaveSideStep(void)
{
    enum { HEIGHT = 8 };
    u16 task;
    u16 place;

    if (rd8(cutscene_task_signals) & WAVES_OVER) {
        return false;
    }
    task = rd16(cutscene_task_now);
    wr8(cutscene_task_speed_y + 1 + task, 0);
    for (place = 0; place != WAVE_TABLE_END; place += LINE) {
        u8 turn;
        u16 offset;

        task = rd16(cutscene_task_now);
        turn = rd8(cutscene_task_speed_x + 1 + task);
        offset = wave_offset((u8)(turn + rd8(cutscene_task_speed_y + 1 + task)), HEIGHT);
        wr16(cutscene_layer2_lines + 256 + place, offset);
        task = rd16(cutscene_task_now);
        wr8(cutscene_task_speed_y + 1 + task, (u8)(rd8(cutscene_task_speed_y + 1 + task) + 4));
    }
    inc8(cutscene_task_speed_x + 1 + task);
    return true;
}

/*
 * @routine F0:5431 CutsceneWaveSlantTask
 * WHAT IT DOES: The task that waves layer 3 across and down at once.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWaveSlantTask(u16 state)
{
    return CutsceneWaveSlantStateTable(state);
}

/*
 * @routine F0:5439 CutsceneWaveSlantStart
 * WHAT IT DOES: First frame of layer 3's wave.
 * HOW: Goes to the next state and runs on into it. It clears $3900 of the task, which nothing here reads;
 * the wave's angle at $3701 is not set and is 0 from the clearing of the task list.
 * WAITS: for a line's end, as the next state does.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneWaveSlantStart(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(cutscene_task_work + task, 0);
    return CutsceneWaveSlantStep();
}

/*
 * @routine F0:5441 CutsceneWaveSlantStep
 * WHAT IT DOES: Waves layer 3 across and down at once, up to five dots each way.
 * HOW: As layer 2's wave, a little higher, 16 units ahead of it, and the same offset for both directions.
 * WAITS: for a line's end before each product.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWaveSlantStep(void)
{
    enum { HEIGHT = 10, AHEAD = 0x10 };
    u16 task;
    u16 place;

    if (rd8(cutscene_task_signals) & WAVES_OVER) {
        return false;
    }
    task = rd16(cutscene_task_now);
    wr8(cutscene_task_speed_y + 1 + task, AHEAD);
    for (place = 0; place != WAVE_TABLE_END; place += LINE) {
        u8 turn;
        u16 offset;

        task = rd16(cutscene_task_now);
        turn = rd8(cutscene_task_speed_x + 1 + task);
        offset = wave_offset((u8)(turn + rd8(cutscene_task_speed_y + 1 + task)), HEIGHT);
        wr16(cutscene_layer3_lines + 256 + place, offset);
        wr16(cutscene_layer3_lines + 258 + place, offset);
        task = rd16(cutscene_task_now);
        wr8(cutscene_task_speed_y + 1 + task, (u8)(rd8(cutscene_task_speed_y + 1 + task) + 4));
    }
    inc8(cutscene_task_speed_x + 1 + task);
    return true;
}

/*
 * @routine F0:54A5 CutsceneSine
 * WHAT IT DOES: Looks up the sine of an angle.
 * HOW: The table in bank C2, 256 signed bytes to a turn. The index's high byte is the zero at $00.
 * WAITS: no.
 * Entry: the angle. Exit: the sine.
 */
u8 CutsceneSine(u8 angle)
{
    u8 zero = rd8(zero_word);

    return rd8(sine_table + W(zero, angle));
}

/*
 * @routine F0:54AF CutsceneLogoGrowTask
 * WHAT IT DOES: The task that lets the logo grow up from its foot.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneLogoGrowTask(u16 state)
{
    return CutsceneLogoGrowStateTable(state);
}

/*
 * @routine F0:54B7 CutsceneLogoGrowStart
 * WHAT IT DOES: First frame of the logo: one line high.
 * HOW: Goes to the next state and runs on into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneLogoGrowStart(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(cutscene_task_work + task, 1);
    return CutsceneLogoGrowStep();
}

/*
 * @routine F0:54C1 CutsceneLogoGrowStep
 * WHAT IT DOES: Makes the logo a line higher every other frame, up to its full height.
 * HOW: Full height is 64 lines, 42 in the Japanese version; the last one is not drawn, as it would differ
 * from the one before by a line only.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneLogoGrowStep(void)
{
    enum { FULL_HEIGHT = VER(64, 42) };
    u16 task;

    if ((rd8(cutscene_frame_count) & 1) == 0) {
        return true;
    }
    task = rd16(cutscene_task_now);
    if (rd8(cutscene_task_work + task) == FULL_HEIGHT) {
        return false;
    }
#if JP
    CutsceneLogoPressJp(task);
#else
    CutsceneLogoPress(task);
#endif
    inc8(cutscene_task_work + task);
    return true;
}

/*
 * Presses a picture of `full_height` lines into as many as the task has at $3900, foot at the bottom.
 * The scroll table is filled from the foot up, from byte `foot` of it down to byte 4. $E2 counts the
 * lines, $E9 is the place in the picture in 256ths of a line, and $E7 what it moves by for each line.
 */
static void press_picture(u16 task, u8 full_height, u16 foot)
{
    enum { EMPTY_PART = 0x0100 }; /* scrolls to a part of the map with nothing in it */
    u16 place;

    wr8(WRDIVH, full_height);
    wr8(WRDIVL, 0);
    wr8(WRDIVB, rd8(cutscene_task_work + task));
    wr8(cutscene_scratch_6 + 1, 0);
    wr8(cutscene_scratch_2, 0);
    wr8(cutscene_source + 2, 0);
    wr8(logo_picture_line, 0);
    wr8(cutscene_source + 1, rd8(RDDIVH));
    wr8(cutscene_source, rd8(RDDIVL));
    for (place = foot; place != 0; place -= LINE) {
        u8 height = rd8(cutscene_task_work + task);
        u16 scroll = EMPTY_PART;
        u16 step;

        if (height >= rd8(cutscene_scratch_2)) {
            u8 picture_line = rd8(logo_picture_line);
            u8 skipped = (u8)(picture_line - rd8(cutscene_scratch_2));

            scroll = (u16)-skipped;
        }
        wr16(cutscene_layer1_lines + 250 + place, scroll);
        step = rd16(cutscene_source);
        wr16(cutscene_source + 2, (u16)(step + rd16(cutscene_source + 2)));
        inc8(cutscene_scratch_2);
    }
}

#if JP
/*
 * @routine_jp F0:548E CutsceneLogoPressJp
 * WHAT IT DOES: Draws the Japanese logo pressed to its height of the moment.
 * HOW: Fills the down scroll of 40 lines, from the foot up: lines above the height show an empty part of the
 * map, the others skip as many picture lines as it takes. The step is 42 lines over the height, from the
 * divider.
 * WAITS: no.
 * Entry: the task, whose height is at $3900. Exit: nothing.
 */
void CutsceneLogoPressJp(u16 task)
{
    press_picture(task, 0x2A, 40 * LINE);
}
#else
/*
 * @routine F0:54DA CutsceneLogoPress
 * WHAT IT DOES: Draws the US logo pressed to its height of the moment.
 * HOW: Fills the down scroll of 63 lines, from the foot up: lines above the height show an empty part of the
 * map, the others skip as many picture lines as it takes. The step is 64 lines over the height, from the
 * divider.
 * WAITS: no.
 * Entry: the task, whose height is at $3900. Exit: nothing.
 */
void CutsceneLogoPress(u16 task)
{
    press_picture(task, 0x40, 63 * LINE);
}
#endif

/*
 * @routine F0:5539 CutsceneCloudTask
 * WHAT IT DOES: The task that rolls the clouds by.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneCloudTask(u16 state)
{
    return CutsceneCloudStateTable(state);
}

/*
 * @routine F0:5541 CutsceneCloudStart
 * WHAT IT DOES: First frame of the clouds: sets up the sending of map rows and the scroll.
 * HOW: Nothing to send yet; the rows will be 64 bytes each from bank $7F. Goes to the next state and runs on
 * into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneCloudStart(void)
{
    wr16(cutscene_send_vram, NOTHING_TO_SEND);
    wr16(cutscene_send_size, 0x0040);
    wr8(cutscene_send_from + 2, 0x7F);
    wr16(cutscene_layer1_scroll_y, 1);
    inc8(cutscene_task_state + rd16(cutscene_task_now));
    return CutsceneCloudStep();
}

/*
 * @routine F0:5559 CutsceneCloudStep
 * WHAT IT DOES: Scrolls layer 1 a line every fourth frame and brings in a new row of its map every eight
 * lines, until it stands at line $11F.
 * HOW: Below line $100 the row that has just left the screen at the top is written over with the same row of
 * the next screen's map at $7F:23C0. At the end nothing more is sent.
 * WAITS: no.
 * Entry: nothing. Exit: true while it goes on, false when it is over.
 */
bool CutsceneCloudStep(void)
{
    enum { LAST_LINE = 0x011F, MAP_LINES = 0x0100, NEXT_MAP = 0x23C0 };
    u16 line;

    if (rd8(cutscene_frame_count) & 3) {
        return true;
    }
    line = rd16(cutscene_layer1_scroll_y);
    if (line == LAST_LINE) {
        wr16(cutscene_send_vram, NOTHING_TO_SEND);
        return false;
    }
    if (line < MAP_LINES && (line & 7) == 0) {
        line = rd16(cutscene_layer1_scroll_y);
        wr16(cutscene_send_from, (u16)((((line - 8) & 0xFFF8) << 3) + NEXT_MAP));
        line = rd16(cutscene_layer1_scroll_y);
        wr16(cutscene_send_vram, (u16)(((line - 8) & 0xFFF8) << 2));
    }
    inc16(cutscene_layer1_scroll_y);
    return true;
}
