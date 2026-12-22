/* The screen with the three saved games, for saving and for loading. */
#include "ff6.h"

/* The menu step now ($26) and the one that follows a fade ($27). */
enum { STEP_SAVE_FADE = 0x54 };

/* Text colours, as the tile map's upper bytes at $29. */
enum { TEXT = 0x20, LABEL = 0x2C };

static void print(u8 colour, u16 text)
{
    wr8(menu_text_attribute, colour);
    MenuTextHere(text);
}

/* The heading of the screen. The Japanese version's text has a second line for the voicing marks. */
static void print_heading(u16 text, bool c)
{
    wr8(menu_text_attribute, TEXT);
#if JP
    MenuFrameTilesOrText(text, c);
#else
    (void)c;
    MenuTextHere(text);
#endif
}

/*
 * The cursor data in ROM: for each list of choices five bytes about it, then a place on the
 * screen for each choice. MenuHandLayoutHere takes in the first part, MenuHandPlaceAcrossFirst puts the cursor up.
 */

/*
 * @routine C3:15A4 MenuSaveCursorData
 * WHAT IT DOES: Takes in the cursor data for choosing one of the three places to save in.
 * HOW: Hands their place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveCursorData(void)
{
    MenuHandLayoutHere(VER(0x15B3, 0x161C));
}

/*
 * @routine C3:15AA MenuSaveCursorMove
 * WHAT IT DOES: Moves the cursor among the three places to save in, as the player presses.
 * HOW: Works the direction buttons, then puts the cursor where it now belongs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveCursorMove(void)
{
    MenuHandMove();
    MenuSaveCursorPlace();
}

/*
 * @routine C3:15AD MenuSaveCursorPlace
 * WHAT IT DOES: Puts the cursor beside the chosen one of the three places to save in.
 * HOW: Hands the list of screen places on; the load screen's list has the same three at its end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveCursorPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x15CE, 0x1637));
}

/*
 * @routine C3:15B8 MenuLoadCursorData
 * WHAT IT DOES: Takes in the cursor data for the load screen: a new game or one of three saved ones.
 * HOW: Hands their place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadCursorData(void)
{
    MenuHandLayoutHere(VER(0x15C7, 0x1630));
}

/*
 * @routine C3:15BE MenuLoadCursorMove
 * WHAT IT DOES: Moves the cursor among the load screen's four choices, as the player presses.
 * HOW: Works the direction buttons, then puts the cursor where it now belongs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadCursorMove(void)
{
    MenuHandMove();
    MenuLoadCursorPlace();
}

/*
 * @routine C3:15C1 MenuLoadCursorPlace
 * WHAT IT DOES: Puts the cursor beside the chosen one of the load screen's four choices.
 * HOW: Hands the list of screen places on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadCursorPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x15CC, 0x1635));
}

/*
 * @routine C3:15D4 MenuSaveAskCursorData
 * WHAT IT DOES: Takes in the cursor data for the question, yes or no, that follows the choice of a
 * saved game.
 * HOW: Hands their place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAskCursorData(void)
{
    MenuHandLayoutHere(VER(0x15E3, 0x164C));
}

/*
 * @routine C3:15DA MenuSaveAskCursorMove
 * WHAT IT DOES: Moves the cursor between the question's two answers, as the player presses.
 * HOW: Works the direction buttons, then puts the cursor where it now belongs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAskCursorMove(void)
{
    MenuHandMove();
    MenuSaveAskCursorPlace();
}

/*
 * @routine C3:15DD MenuSaveAskCursorPlace
 * WHAT IT DOES: Puts the cursor beside the chosen one of the question's two answers.
 * HOW: Hands the list of screen places on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAskCursorPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x15E8, 0x1651));
}

/*
 * @routine C3:15EC MenuSaveScreenDraw
 * WHAT IT DOES: Draws the screen for saving: the three games, the heading "Save" in its own window.
 * HOW: Clears a tile map, draws the games, then loads the present game's window look again, since
 * each game was shown in its own.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveScreenDraw(void)
{
    struct r_y16_c window;

    MenuSavedGamesDraw(MenuClearLayer2());
    MenuWindowDesignSet();
    window = MenuWindowHere(VER(0x189C, 0x1905));
    print_heading(VER(0x1A78, 0x1AE1), window.c);
    MenuSaveScreenSend();
}

/*
 * @routine C3:1608 MenuLoadScreenDraw
 * WHAT IT DOES: Draws the screen for loading: the three games and the choice of a new game in the
 * heading's window.
 * HOW: No game is there yet that could name a window look, so $1D4E is cleared for the first
 * style and the windows get the colours the game comes with. The later masking of
 * $1D4E changes nothing, as it is 0 by then.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadScreenDraw(void)
{
    struct r_y16_c window;
    bool c;

    MenuClearLayer2();
    wr8(config_display, 0);
    MenuWindowColoursFromRom();
    MenuWindowDesignSet();
    window = MenuWindowHere(VER(0x189C, 0x1905));
    wr8(config_display, rd8(config_display) & 0x70);
    c = MenuSavedGamesDraw(window.y);
    print_heading(VER(0x1A7F, 0x1AE7), c);
    MenuSaveScreenSend();
}

/* Reads one saved game over the present one and notes its sum, 0 if it is no good. */
static bool read_saved_game(u8 place, u32 sum_at)
{
    struct r_y16_z sum;

    wr8(menu_saved_place, place);
    MenuReadGame(place);
    MenuListParty();
    MenuSumGame();
    sum = MenuCheckGameSum();
    wr16(sum_at, sum.y);
    return !sum.z;
}

/*
 * @routine C3:1632 MenuSavedGamesDraw
 * WHAT IT DOES: Draws the three saved games, each in a window with its own look: the first member's name,
 * level and hit points, the play time, and the party's figures. A place without a
 * good game says that it is empty.
 * HOW: The present game is set aside, for each saved one is read into its place and its party
 * looked up there. The sums stay at $91, $93 and $95 for the screen's other routines, 0 for an
 * empty place. In the end the present game is taken back and the windows are drawn.
 * WAITS: no; the screen is off.
 * Entry: Y as the caller has it. Exit: the carry of the last window routine.
 */
bool MenuSavedGamesDraw(u16 y)
{
    enum { WHITE = 0x7FFF, CHANNEL_5 = 0x20, GRAPHICS_SET = 1, LAST_FRAME_TILES = 0x1C00 };
    struct r_y16_c window;

    MenuLoadSecondSpriteColours(y);
    clear8(menu_table_channels, CHANNEL_5);
    wr16(menu_layer1_down, 2);
    wr16(menu_scratch_address_1, rd16(text_colour_chosen));
    wr16(text_colour_chosen, WHITE);
    MenuLetterColourSet();
    wr16(text_colour_chosen, rd16(menu_scratch_address_1));
    MenuWindowShading(GRAPHICS_SET);
    MenuClearLayer1();
    MenuClearLayer3();
    MenuClearLayer3Third();
    MenuSetGameAside();

    if (read_saved_game(1, menu_saved_first_sum)) {
        MenuSavedFiguresFirst();
        MenuSavedGameFirst();
        MenuWindowColoursSaveOne();
    } else {
        MenuTakeGameBack();
        MenuSavedFiguresFirst();
        print(TEXT, VER(0x1A24, 0x1A8D));
        MenuWindowColoursSaveOne();
    }
    if (read_saved_game(2, menu_saved_second_sum)) {
        MenuSavedFiguresSecond();
        MenuSavedGameSecond();
        MenuWindowColoursSaveTwo();
    } else {
        MenuTakeGameBack();
        MenuSavedFiguresSecond();
        print(TEXT, VER(0x1A2C, 0x1A95));
        MenuWindowColoursSaveTwo();
    }
    if (read_saved_game(3, menu_saved_third_sum)) {
        MenuSavedFiguresThird();
        MenuSavedGameThird();
        MenuWindowColoursSaveThree();
    } else {
        MenuTakeGameBack();
        MenuSavedFiguresThird();
        print(TEXT, VER(0x1A34, 0x1A9D));
        MenuWindowColoursSaveThree();
    }

    MenuTakeGameBack();
    MenuWindowDesignSaveOne();
    MenuWindowHere(VER(0x18A0, 0x1909));
    MenuWindowDesignSaveTwo();
    MenuWindowHere(VER(0x18A4, 0x190D));
    MenuWindowDesignSaveThree();
    window = MenuWindowHere(VER(0x18A8, 0x1911));
#if JP
    (void)window;
    return MenuFrameTiles(LAST_FRAME_TILES);
#else
    return MenuFrameTilesOrText(LAST_FRAME_TILES, window.c).c;
#endif
}

/* The play time of the game just read: the colon, the hours and the minutes with their zero. */
static void print_play_time(u16 colon, u16 hours_at, u16 minutes_at)
{
    print(TEXT, colon);
    MenuNumberByte(rd8(saved_play_time));
    MenuDigitsLastTwoOfThree(hours_at);
    MenuNumberByteZeros(rd8(saved_play_time + 1));
    MenuDigitsLastTwoOfThree(minutes_at);
}

/* Finds the first member the party has and takes up his record. A party without any would
   be searched for ever. */
static void find_first_member(void)
{
    u16 member = 0;

    while (rd8(DP(menu_party_members, member)) & 0x80) {
        member++;
    }
    MenuTakeUpMember(member);
}

/*
 * @routine C3:171D MenuSavedGameFirst
 * WHAT IT DOES: Writes what the first saved game's window says.
 * HOW: The play time, then the first member, then the word "Time" in the label colour.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameFirst(void)
{
    print_play_time(VER(0x1A51, 0x1ABA), 0x7B0D, 0x7B13);
    MenuSavedGameFirstMember();
    print(LABEL, VER(0x1A3C, 0x1AA5));
}

/*
 * @routine C3:174D MenuSavedGameFirstMember
 * WHAT IT DOES: Writes name, level and hit points of the first member in the first saved game.
 * HOW: Finds the first place in the party that is taken, writes the label and the stroke between the two
 * hit point numbers, and hands the four tile map places on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameFirstMember(void)
{
    find_first_member();
    print(LABEL, VER(0x1A5D, 0x1AC6));
    print(TEXT, VER(0x1A6C, 0x1AD5));
    MenuSavedGameMember(0x7A81, 0x7AF3, 0x7AFD, VER(0x3A4F, 0x3A0F));
}

/*
 * @routine C3:177F MenuSavedGameMember
 * WHAT IT DOES: Writes a member's level, hit points, most hit points and name.
 * HOW: His record is at $67. The hit points are first cut down to what he can have; the most he can
 * have counts what his equipment adds and stays below 10000.
 * WAITS: no.
 * Entry: the tile map places for level, hit points, most hit points and name; the original's
 * callers left them on the stack. Exit: nothing.
 */
void MenuSavedGameMember(u16 s1, u16 s2, u16 s3, u16 s4)
{
    u16 level_at = s1, now_at = s2, most_at = s3, name_at = s4;
    u16 record = rd16(menu_member_record);
    bool c;

    MenuNumberByte(rd8(menu_buttons_new + record));
    MenuDigitsLastTwoOfThree(level_at);

    record = rd16(menu_member_record);
    MenuCapHitPoints(record);
    wr8(menu_scratch_word_2, rd8(menu_buttons_new + 1 + record));
    wr8(menu_scratch_word_2 + 1, rd8(menu_buttons_repeating + record));
    MenuNumberWord();
    MenuDigitsLastFourOfFive(now_at);

    record = rd16(menu_member_record);
    wr8(menu_scratch_word_2, rd8(menu_buttons_repeating + 1 + record));
    wr8(menu_scratch_word_2 + 1, rd8(menu_buttons_before + record));
    MenuAddBoost();
    MenuLimitHitPoints();
    MenuNumberWord();
    c = MenuDigitsLastFourOfFive(most_at);

    MenuNameDraw(name_at, c);
}

/*
 * @routine C3:17BE MenuTakeUpMember
 * WHAT IT DOES: Takes up a party member's record as the one to work on.
 * HOW: Copies his entry of the pointers at $6D to $67.
 * WAITS: no.
 * Entry: his place in the party. Exit: nothing.
 */
void MenuTakeUpMember(u16 x)
{
    u16 entry = (u16)(x << 1);

    wr16(menu_member_record, rd16(DP(menu_member_records, entry)));
}

/*
 * @routine C3:17CA MenuSavedGameSecond
 * WHAT IT DOES: Writes what the second saved game's window says.
 * HOW: As for the first, with places of its own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameSecond(void)
{
    print_play_time(VER(0x1A55, 0x1ABE), 0x7CCD, 0x7CD3);
    MenuSavedGameSecondMember();
    print(LABEL, VER(0x1A43, 0x1AAC));
}

/*
 * @routine C3:17FA MenuSavedGameSecondMember
 * WHAT IT DOES: Writes name, level and hit points of the first member in the second saved game.
 * HOW: As for the first game, with places of its own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameSecondMember(void)
{
    find_first_member();
    print(LABEL, VER(0x1A62, 0x1ACB));
    print(TEXT, VER(0x1A70, 0x1AD9));
    MenuSavedGameMember(0x7C41, 0x7CB3, 0x7CBD, VER(0x3C0F, 0x3BCF));
}

/*
 * @routine C3:182D MenuSavedGameThird
 * WHAT IT DOES: Writes what the third saved game's window says.
 * HOW: As for the first, with places of its own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameThird(void)
{
    print_play_time(VER(0x1A59, 0x1AC2), 0x7E8D, 0x7E93);
    MenuSavedGameThirdMember();
    print(LABEL, VER(0x1A4A, 0x1AB3));
}

/*
 * @routine C3:185D MenuSavedGameThirdMember
 * WHAT IT DOES: Writes name, level and hit points of the first member in the third saved game.
 * HOW: As for the first game, with places of its own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameThirdMember(void)
{
    find_first_member();
    print(LABEL, VER(0x1A67, 0x1AD0));
    print(TEXT, VER(0x1A74, 0x1ADD));
    MenuSavedGameMember(0x7E01, 0x7E73, 0x7E7D, VER(0x3DCF, 0x3D8F));
}

/*
 * @routine C3:1890 MenuSaveScreenSend
 * WHAT IT DOES: Sends the finished screen's tile maps to video memory.
 * HOW: Four transfers, one after the other.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveScreenSend(void)
{
    MenuSendLayer1();
    MenuSendLayer2();
    MenuSendLayer3();
    MenuSendLayer3Third();
}

/*
 * @routine C3:18D1 MenuSaveAskScrollRows
 * WHAT IT DOES: Sets up table channel 5 to shift the third layer's rows up and down the screen, for the
 * question after the choice of a saved game.
 * HOW: The channel writes one register twice (BG3VOFS) from a table in ROM whose entries hold the
 * values themselves; bit 5 of $43 turns it on with the next frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAskScrollRows(void)
{
    enum { ROW_TABLE = VER(0x18F0, 0x1959), ONE_REGISTER_TWICE = 0x02, TO_BG3VOFS = 0x12, CHANNEL_5 = 0x20 };

    wr8(DMAP5, ONE_REGISTER_TWICE);
    wr8(BBAD5, TO_BG3VOFS);
    wr16(A1T5L, ROW_TABLE);
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:1903 MenuSavedFiguresDraw
 * WHAT IT DOES: Shows the figures of the three saved parties for one frame, those of the chosen game in their
 * own colours and the others grey.
 * HOW: Twelve places, four to a game; $AA71 says which figure stands there, with bit 7 for none.
 * Each gets a task, MenuSavedFigureTask, that draws it once and ends, so this runs every frame. $66 is the
 * chosen game, 0 for none, and picks one of four lists of palettes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedFiguresDraw(void)
{
    enum { FIGURES = 12, NOBODY = 0x80, TASK_LIST = 3, PICTURE_BANK = 0xD8 };
    u16 figure = rd16(zero_word);

    do {
        if (!(rd8(menu_saved_figures + figure) & NOBODY)) {
            u16 task = MenuTaskStart(TASK_LIST, at_MenuSavedFigureTask).x;
            u8 chosen = rd8(menu_saved_place);
            u8 palette, picture;

            if (chosen == 0) {
                palette = rd8(saved_figure_palettes_none + figure);
            } else if (chosen == 1) {
                palette = rd8(saved_figure_palettes_first + figure);
            } else if (chosen == 2) {
                palette = rd8(saved_figure_palettes_second + figure);
            } else {
                palette = rd8(saved_figure_palettes_third + figure);
            }
            wr8(menu_task_palette + task, palette);
            wr8(menu_task_animation_bank + task, PICTURE_BANK);
            wr8(menu_task_across + 1 + task, 0);
            wr8(menu_task_down + 1 + task, 0);
            wr8(menu_task_across + task, rd8(saved_figure_across + figure));
            wr8(menu_task_down + task, rd8(saved_figure_down + figure));
            picture = rd8(menu_saved_figures + figure);
            wr16(menu_task_animation + task, rd16(figure_pictures + (u32)(picture << 1)));
        }
        figure++;
    } while (figure != FIGURES);
}

/*
 * @routine C3:19C7 MenuSavedFigureTask
 * WHAT IT DOES: Task: draws one figure of a saved party for a single frame.
 * HOW: Takes the first picture of its list, draws it where MenuSavedFiguresDraw put it, and is over.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false, which ends the task.
 */
bool MenuSavedFigureTask(void)
{
    (void)MenuPicturesBegin(rd16(menu_task_slot));
    (void)MenuTaskDraw();
    return false;
}

/*
 * @routine C3:19FB MenuStepSavedFadeOut
 * WHAT IT DOES: Menu step $53: begins to fade the screen of saved games out.
 * HOW: Starts the fading task, 8 frames of it, and goes on to the step that waits for its end.
 * The figures are drawn on meanwhile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSavedFadeOut(void)
{
    MenuFadeOutStart();
    wr16(menu_wait_frames, 8);
    wr8(menu_step, STEP_SAVE_FADE);
    MenuSavedFiguresDraw();
}

/*
 * @routine C3:1A0A MenuStepSavedFadeIn
 * WHAT IT DOES: Menu step $52: begins to fade the screen of saved games in.
 * HOW: As the fade out, with the other task.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSavedFadeIn(void)
{
    MenuFadeInStart();
    wr16(menu_wait_frames, 8);
    wr8(menu_step, STEP_SAVE_FADE);
    MenuSavedFiguresDraw();
}

/*
 * @routine C3:1A19 MenuStepSavedFadeWait
 * WHAT IT DOES: Menu step $54: waits for the fade of the screen of saved games to end.
 * HOW: When $20 has run down, the step that $27 names comes next. The figures are drawn all the while.
 * WAITS: no; it is called once a frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSavedFadeWait(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, rd8(menu_step_next));
    }
    MenuSavedFiguresDraw();
}
