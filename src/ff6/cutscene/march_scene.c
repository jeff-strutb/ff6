/* The march through the snow under the credits: its preparation and its steps. */
#include "ff6.h"

/* Black, 16 colours of it, in the program's own data. */
enum { BLACK_COLOURS = VER(0x7465, 0x73F1) };

/* Starts the drift of one walker up the screen: which one, the frames until it begins, the frames
   it takes and the speed in 256ths of a line. */
static void start_drift(u8 walker, u8 wait, u8 length, u16 speed)
{
    u16 task = CutsceneTaskStart(0, at_CutsceneWalkerDriftTask).x;

    wr8(cutscene_task_work + 1 + task, walker);
    wr8(cutscene_task_wait + task, wait);
    wr8(cutscene_task_work + task, length);
    wr16(cutscene_task_speed_y + task, speed);
}

/*
 * @routine F0:5813 CutsceneMarchSetUp
 * WHAT IT DOES: Prepares the march.
 * HOW: Registers, the picture mode, the scene's song at full volume, the program's variables, empty video
 * memory, empty task list, then the graphics.
 * WAITS: as the sound request does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchSetUp(void)
{
    enum { PLAY_SONG = 0x10, MARCH_SONG = 0x04 };

    CutsceneScreenSetup();
    CutsceneMarchPicture();
    wr8(sound_operand_2, 0xFF);
    wr8(sound_command, PLAY_SONG);
    wr8(sound_operand_1, MARCH_SONG);
    SoundDoorRequest();
    CutsceneVariablesClear();
    CutsceneVideoClear();
    CutsceneTasksClear();
    CutsceneGroundLoad();
}

/*
 * @routine F0:583C CutsceneMarchPicture
 * WHAT IT DOES: Sets the picture registers for the march.
 * HOW: Mode 7 for the ground, and the places of maps and tiles for the lines in another mode above it,
 * which the line by line transfers switch to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchPicture(void)
{
    wr8(OBSEL, 0x03);
    wr16(OAMADDL, rd16(zero_word));
    wr8(BGMODE, 7);
    wr8(BG1SC, 0x78);
    wr8(BG2SC, 0x7C);
    wr8(BG3SC, 0x74);
    wr8(BG4SC, 0x74);
    wr8(BG12NBA, 0x22);
    wr8(BG34NBA, 0x77);
    wr8(M7SEL, 0);
}

/*
 * @routine F0:58B5 CutsceneMarchStart
 * WHAT IT DOES: First step of the march: ground, sky and the three walkers come up out of the dark.
 * HOW: Sets the scene's variables and the line by line transfers, has the world map code in bank EE work out
 * the ground's slant and copies that to the scene's own tables. Ten rows of colours go black and nine are
 * faded in. Then the tasks: the walkers' bobbing, six sprite tasks for the pieces of each walker, the snow,
 * the ground's motion and one per walker for its place. One frame passes at the lowest brightness before the
 * full one.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchStart(void)
{
    enum { WALKER_COLOURS = VER(0x6490, 0x643B) };
    static const u16 dark_rows[10] = {
        0x3100, 0x3120, 0x3160, 0x3180, 0x31A0, 0x3000, 0x3020, 0x3040, 0x3060, 0x30E0
    };
    static const struct {
        u16 row;
        u16 colours;
        u8 wait;
    } fades[9] = {
        { 0x3120, WALKER_COLOURS, 1 },
        { 0x3160, WALKER_COLOURS, 2 },
        { 0x3180, WALKER_COLOURS, 4 },
        { 0x31A0, WALKER_COLOURS, 6 },
        { 0x3100, VER(0x6470, 0x641B), 3 },
        { 0x3020, VER(0x6410, 0x63BB), 2 },
        { 0x3040, VER(0x6430, 0x63DB), 2 },
        { 0x3060, VER(0x6450, 0x63FB), 2 },
        { 0x30E0, VER(0x7C43, 0x7C05), 4 }
    };
    int i;

    CutsceneMarchVariables();
    CutsceneMarchTransfers();
    WorldDoorLowMemoryAside();
    WorldDoorGroundStraight();
    CutsceneMarchSlantTables();
    CutsceneTasksClear();
    for (i = 0; i < 10; i++) {
        CutscenePaletteCopy(dark_rows[i], BLACK_COLOURS);
    }

    /* the walkers' places: three across, then three down */
    wr8(march_walker_x, 0x68);
    wr8(march_walker_x + 1, 0x48);
    wr8(march_walker_x + 2, 0x78);
    wr8(march_walker_y, 0xC0);
    wr8(march_walker_y + 1, 0x80);
    wr8(march_walker_y + 2, 0x90);
    wr8(cutscene_layer2_scroll_x, 0);
    wr8(cutscene_layer2_scroll_x + 1, 0);
    wr16(cutscene_layer2_scroll_y, 0x0038);
    wr8(walkers_across, 0);
    wr8(walkers_down, 0);
    CutsceneTaskStart(0, at_CutsceneWalkerBobTask);
    CutsceneWalkerPieces(0);
    CutsceneWalkerPieces(1);
    CutsceneWalkerPieces(2);

    for (i = 0; i < 9; i++) {
        CutsceneFadeStart(fades[i].wait, fades[i].row, fades[i].colours);
    }
    CutsceneTaskStart(0, at_CutsceneSnowTask);
    CutsceneTaskStart(0, at_CutsceneGroundTask);
    start_drift(0, 1, 90, 0xFFA0);
    start_drift(1, 10, 40, 0xFF60);
    start_drift(2, 7, 45, 0xFF80);
    inc8(cutscene_step);
    wr8(cutscene_brightness, 1);
    CutsceneFrameWait();
    wr16(cutscene_countdown, VER(0x00CA, 0x0142));
    wr8(cutscene_brightness, 0x0F);
}

/*
 * @routine F0:5A4C CutsceneMarchCredits
 * WHAT IT DOES: Second step: starts the credits and the flicker of one row of colours, and holds the
 * ground's centre each frame.
 * HOW: Waits out the first step's countdown, then gives the credits 3300 frames, 3060 in the Japanese
 * version.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchCredits(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
        wr16(cutscene_countdown, VER(3300, 3060));
        CutsceneTaskStart(0, at_CutsceneCreditsTask);
        CutsceneFlickerStart();
    }
    CutsceneMarchCentre();
}

/*
 * @routine F0:5A66 CutsceneMarchWait
 * WHAT IT DOES: Third step: waits until the credits are over, holding the ground's centre each frame.
 * HOW: Goes to the last step when the countdown is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchWait(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
    }
    CutsceneMarchCentre();
}

/*
 * @routine F0:5A70 CutsceneMarchEnd
 * WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
 * HOW: $FF as the step ends the loop; $0200 becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchEnd(void)
{
    wr8(cutscene_step, 0xFF);
    wr8(menu_request, 0);
}

/*
 * @routine F0:5A79 CutsceneMarchCentre
 * WHAT IT DOES: Gives the picture chip the centre the ground is slanted around.
 * HOW: Each register takes its low byte, then its high one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchCentre(void)
{
    wr8(M7X, rd8(mode7_centre_x));
    wr8(M7X, rd8(mode7_centre_x + 1));
    wr8(M7Y, rd8(mode7_centre_y));
    wr8(M7Y, rd8(mode7_centre_y + 1));
}

/*
 * @routine F0:5B5D CutsceneMarchTransfers
 * WHAT IT DOES: Sets the march's layers and its six line by line transfers.
 * HOW: Layers 1 to 3 and the sprites on the main screen, layer 2 on the second, no fixed colour. Channel 2
 * drives the fixed colour, 3 the picture mode, 4 the colour mathematics, 5 the text layer's scroll across,
 * 6 and 7 the four numbers of the ground's slant, through pointers. Their lists are in the program's own
 * data. $31 turns the channels on at the next vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchTransfers(void)
{
    enum { LIST_BANK = 0x7E, CHANNELS_2_TO_7 = 0xFC };

    wr8(TM, 0x17);
    wr8(TS, 0x02);
    wr8(COLDATA, 0xE0);
    wr8(DMAP2, 0);
    wr8(BBAD2, LO(COLDATA));
    wr16(A1T2L, VER(0x5C23, 0x5BD7));
    wr8(A1B2, LIST_BANK);
    wr8(DASB2, LIST_BANK);
    wr8(DMAP3, 0);
    wr8(BBAD3, LO(BGMODE));
    wr16(A1T3L, VER(0x5C40, 0x5BF4));
    wr8(A1B3, LIST_BANK);
    wr8(DASB3, LIST_BANK);
    wr8(DMAP4, 0x01);
    wr8(BBAD4, LO(CGWSEL));
    wr16(A1T4L, VER(0x5C0E, 0x5BC2));
    wr8(A1B4, LIST_BANK);
    wr8(DASB4, LIST_BANK);
    wr8(A1B5, LIST_BANK);
    wr8(DASB5, LIST_BANK);
    wr8(DMAP5, 0x02);
    wr8(BBAD5, LO(BG3HOFS));
    wr16(A1T5L, VER(0x5C01, 0x5BB5));
    wr8(DMAP6, 0x43);
    wr8(BBAD6, LO(M7A));
    wr16(A1T6L, VER(0x5C15, 0x5BC9));
    wr8(A1B6, LIST_BANK);
    wr8(DASB6, LIST_BANK);
    wr8(DMAP7, 0x43);
    wr8(BBAD7, LO(M7C));
    wr16(A1T7L, VER(0x5C1C, 0x5BD0));
    wr8(A1B7, LIST_BANK);
    wr8(DASB7, LIST_BANK);
    set8(cutscene_line_channels, CHANNELS_2_TO_7);
}

/*
 * @routine F0:5C45 CutsceneMarchSlantTables
 * WHAT IT DOES: Puts the ground's slant, one set of numbers a line, in the order the transfers read it.
 * HOW: The world map code leaves four tables of 224 words. The first two are laced into $3D00, the other two
 * into $4080.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchSlantTables(void)
{
    enum { TABLE_SIZE = 224 * 2 };
    u16 from;
    u16 to = 0;

    for (from = 0; from != TABLE_SIZE; from += 2) {
        wr16(cutscene_layer1_lines + to, rd16(cutscene_sprites + from));
        wr16(cutscene_layer2_lines + to, rd16(world_matrix_c + from));
        to += 2;
        wr16(cutscene_layer1_lines + to, rd16(cutscene_sprites + 448 + from));
        wr16(cutscene_layer2_lines + to, rd16(world_matrix_d + from));
        to += 2;
    }
}

/*
 * @routine F0:5C70 CutsceneMarchVariables
 * WHAT IT DOES: Sets the march's starting numbers.
 * HOW: The ground's centre at 256 across and 128 down, layer 1's scroll at 128 across; at $72 to $90 what the
 * world map code in bank EE works out the slant from; the credits' map empty, and the vertical blank sends
 * its 640 bytes to $7440 of video memory every frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchVariables(void)
{
    wr16(mode7_centre_x, 0x0100);
    wr16(mode7_centre_y, 0x0080);
    wr16(cutscene_layer1_scroll_x, 0x0080);
    wr16(cutscene_layer1_scroll_y, 0);
    wr8(world_direction_fraction, 0);
    wr8(world_heading, 0);
    wr8(world_heading + 1, 0);
    wr16(world_ground_lines, 0x00E0);
    wr16(world_scale, 0x4000);
    wr16(world_distance_first, 0x0000);
    wr16(world_distance_last, 0xFFFF);
    CutsceneMarchClearText();
    wr16(cutscene_send_vram, 0x7440);
    wr16(cutscene_send_from, PTR(cutscene_layer3_lines));
    wr8(cutscene_send_from + 2, BANK(cutscene_layer3_lines));
    wr16(cutscene_send_size, 0x0280);
}

/*
 * @routine F0:5CB1 CutsceneMarchClearText
 * WHAT IT DOES: Empties the credits' map.
 * HOW: 640 bytes of 0 at $4400: ten rows of 32 cells.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchClearText(void)
{
    u16 i;

    for (i = 0; i != 0x0280; i++) {
        wr8(cutscene_layer3_lines + i, 0);
    }
}
