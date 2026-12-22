/* The text of a battle: the message line at the top, and the pages of dialogue. */
#include "ff6.h"

/* What the text goes by: $88D7 points at it, $62AC is not 0 to show a line all at once and
   0 to show it letter by letter, $E9BF is the tile place in video memory of its letters,
   and $E9C3 has bit 7 for pages of dialogue. $898D has the layers of the main screen. */
enum {
    LAYERS_ALL = 0x17,
    LAYERS_NO_TEXT = 0x12,
    LINE_LETTERS_VRAM = 0x5000,
    PAGE_LETTERS_VRAM = 0x5800,
    WINDOW_LONG = 0x0B,
    WINDOW_SHORT = 0x0C
};

/* Lines of the colour arithmetic table have four bytes. */
enum { COLOUR_LINE = 4 };

/* The text is one that was put together at $57D5. */
static void text_from_buffer(void)
{
    wr8(window_text_map_place, BANK(message_buffer));
    wr16(window_text_address, PTR(message_buffer));
}

/* A byte of the display command being done. */
static u8 command_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

/*
 * @routine C1:9626 BattleGfxShadeMessageWindow
 * WHAT IT DOES: Makes the background behind the message line darker from line to line, and
 * the battlers go behind the window.
 * HOW: 32 lines of the colour arithmetic table subtract a fixed colour from layer 1, a
 * shade more at every second line. The figures' priority goes down with it.
 * WAITS: no.
 * Entry: nothing. Exit: as the change of priority leaves it.
 */
u16 BattleGfxShadeMessageWindow(void)
{
    enum { DARKEST = 0xFF };

    wr8(display_scratch_1, 0xE0);
    wr8(display_scratch_6, 0);
    for (u16 line = 0; line != 32 * COLOUR_LINE; line += COLOUR_LINE) {
        wr8(fixed_colour_lines + 30 + line, 0x02);
        wr8(fixed_colour_lines + 31 + line, 0x81);
        wr8(fixed_colour_lines + 32 + line, rd8(display_scratch_1));
        if (inc8(display_scratch_6) == 2) {
            wr8(display_scratch_6, 0);
            if (rd8(display_scratch_1) != DARKEST) {
                inc8(display_scratch_1);
            }
        }
    }
    return BattleGfxBattlersBehindWindow();
}

/*
 * @routine C1:965C BattleGfxUnshadeMessageWindow
 * WHAT IT DOES: Takes the shade of the message window away and brings the battlers before
 * the background again.
 * HOW: The fixed colour of the first 40 lines of the colour arithmetic table becomes black.
 * WAITS: no.
 * Entry: nothing. Exit: as the change of priority leaves it.
 */
u16 BattleGfxUnshadeMessageWindow(void)
{
    for (u16 line = 0; line != 40 * COLOUR_LINE; line += COLOUR_LINE) {
        wr8(fixed_colour_lines + line, 0xE0);
    }
    return BattleGfxFiguresOver();
}

/*
 * @routine C1:9670 BattleGfxBattlersBehindWindow
 * WHAT IT DOES: Gives all battlers the priority that puts them behind the message window.
 * HOW: Priority 2 for the four members and the six enemies, whose bytes also have the
 * tile number's high bit.
 * WAITS: no.
 * Entry: nothing. Exit: $21.
 */
u16 BattleGfxBattlersBehindWindow(void)
{
    enum { MEMBER_LOOK = 0x20, ENEMY_LOOK = 0x21, ENEMIES = 6 };

    wr8(member_priority, MEMBER_LOOK);
    wr8(member_1_priority, MEMBER_LOOK);
    wr8(member_2_priority, MEMBER_LOOK);
    wr8(member_3_priority, MEMBER_LOOK);
    for (u16 i = 0; i != 2 * ENEMIES; i += 2) {
        wr8(enemy_layer + i, ENEMY_LOOK);
    }
    return ENEMY_LOOK;
}

/*
 * @routine C1:9692 BattleGfxStartDialogue
 * WHAT IT DOES: Sets the text up for pages of dialogue, from the first line on.
 * HOW: Letters go to the four lines from $5800 on, one at a time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartDialogue(void)
{
    wr8(message_kind, 0x81);
    wr16(text_page_vram, PAGE_LETTERS_VRAM);
    wr8(message_line_next, 0);
    wr8(message_lines_full, 0);
    wr8(text_at_once, 0);
}

/*
 * @routine C1:96A7 BattleGfxSceneOpenDialogue
 * WHAT IT DOES: Scene command 17: opens the dialogue window.
 * HOW: A jump.
 * WAITS: for a command menu to close and the window to open.
 * Entry: a's high byte goes on. Exit: as the opening leaves it.
 */
u16 BattleGfxSceneOpenDialogue(u16 a)
{
    return BattleGfxOpenDialogue(a);
}

/*
 * @routine C1:96AA BattleGfxSceneCloseDialogue
 * WHAT IT DOES: Scene command 16: closes the dialogue window.
 * HOW: Has its picture cleared, puts the closing down as the next step of the menus and
 * notes that the window is gone.
 * WAITS: for the clearing to be sent, and a frame.
 * Entry: nothing. Exit: as the frame leaves it.
 */
u16 BattleGfxSceneCloseDialogue(void)
{
    u16 a = BattleGfxRestoreSmallFont();

    wr8(menu_steps + 1, 0x3C);
    wr8(menu_steps, 0x02);
    a = BattleGfxFrameStep(W(HI(a), 0x02));
    wr8(dialogue_open, 0);
    return a;
}

/*
 * @routine C1:96BE BattleGfxSceneDialogue
 * WHAT IT DOES: Scene command 1: shows a text of the scene as dialogue, page by page.
 * HOW: Clears the window and its scroll, shows the text whose number follows the command,
 * and clears both again. The scroll of the window's 48 lines is then copied to the table
 * the hardware reads.
 * WAITS: for the frames that the text and the buttons it waits for take.
 * Entry: nothing. Exit: as the last frame leaves it.
 */
u16 BattleGfxSceneDialogue(void)
{
    enum { SCROLL_LINES = 48, LINE = 4 };
    u16 a;

    (void)BattleGfxClearDialogue();
    a = BattleGfxResetMenuScroll();
    BattleGfxStartDialogue();
    a = BattleGfxFindSceneText(W(HI(a), 0x81));
    (void)BattleGfxMessageRun(a);
    (void)BattleGfxClearDialogue();
    (void)BattleGfxResetMenuScroll();
    for (u16 line = 0; line != SCROLL_LINES * LINE; line += LINE) {
        wr16(list_slide_shown + line, rd16(list_slide_table + line));
    }
    return BattleGfxFrameStep(0);
}

/*
 * @routine C1:9709 BattleGfxSceneMessage
 * WHAT IT DOES: Scene command 0: shows a text of the scene on the message line.
 * HOW: Opens the line, takes the text whose number follows the command, and shows it
 * letter by letter.
 * WAITS: for the text, the time it stays, and the window.
 * Entry: a's high byte goes on. Exit: as the closing leaves it.
 */
u16 BattleGfxSceneMessage(u16 a)
{
    a = BattleGfxOpenLongMessageLine(a);
    a = BattleGfxFindSceneText(a);
    wr8(text_at_once, 0);
    return BattleGfxShowTextAndClose(a);
}

/*
 * @routine C1:9716 BattleGfxCommandDialogue
 * WHAT IT DOES: Display command 10: shows a battle message as dialogue.
 * HOW: Opens the window, shows the message whose number is the command's second byte, and
 * closes it.
 * WAITS: for the window, the text and the buttons it waits for.
 * Entry: a's high byte goes on. Exit: nothing.
 */
void BattleGfxCommandDialogue(u16 a)
{
    a = BattleGfxOpenDialogue(a);
    BattleGfxStartDialogue();
    a = BattleGfxFindMessage(W(HI(a), 0x81));
    (void)BattleGfxMessageRun(a);
    BattleGfxCloseDialogue();
}

/*
 * @routine C1:9725 BattleGfxCommandEnemyAttackName
 * WHAT IT DOES: Display command 17: shows the name of an enemy's own attack.
 * HOW: The names have 10 letters, 8 in the Japanese version, and are filled up with $FF.
 * The enemy's number is the word after the command. The name is copied to $57D5, ended
 * with 0, drawn at once and moved to the middle. The line of text is shown only when all
 * is ready, and stays for 32 frames.
 * WAITS: for the window, and 32 frames.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandEnemyAttackName(u16 a)
{
    enum { NAME_LETTERS = VER(10, 8), NAME_FILL = 0xFF, SHOWN_FRAMES = 0x20 };
    u16 name, i;
    u8 letter, layers;

    (void)BattleGfxOpenMessageLine(W(HI(a), WINDOW_SHORT));
    (void)BattleGfxLayMessageMap();
    text_from_buffer();
    wr8(display_scratch_2, 0xCF);
    name = (u16)(rd16(AT(0x7E, rd16(display_command_pointer)) + 1) << 1);
#if JP
    name = (u16)((name << 2) + 0xD400);
#else
    wr16(display_scratch_1, name);
    name = (u16)((name << 2) + name + 0xD0D0);
#endif
    wr16(display_scratch_1, name);
    for (i = 0; i != NAME_LETTERS; i++) {
        letter = rd8(rd24(display_scratch_1) + i);
        if (letter == NAME_FILL) {
            break;
        }
        wr8(message_buffer + i, letter);
    }
    wr8(message_buffer + i, 0);

    wr8(text_at_once, 1);
    layers = rd8(battle_main_layers);
    wr8(battle_main_layers, LAYERS_NO_TEXT);
    a = BattleGfxMessageRun(LAYERS_NO_TEXT);
    a = BattleGfxCentreMessage(a);
    a = BattleGfxSendEnemyLayer(a);
    wr8(battle_main_layers, layers);
    a = BattleGfxWaitFrames(W(HI(a), SHOWN_FRAMES));
    wr8(battle_main_layers, LAYERS_NO_TEXT);
    a = BattleGfxCloseMessageLine(W(HI(a), LAYERS_NO_TEXT));
    (void)BattleGfxFrameStep(a);
    wr8(battle_main_layers, LAYERS_ALL);
    wr16(scroll_table_c, 0);
}

/*
 * @routine C1:97A4 BattleGfxCommandName
 * WHAT IT DOES: Display command 1: shows the name of what is being done: an item, a spell,
 * an attack.
 * HOW: The command's second byte picks one of six text codes, which says what list the name
 * is in; the third byte is the number there. The code, the number and an end make a text of
 * three bytes. A code with bit 7 has its text built by a routine of its own instead. The
 * text is drawn at once, moved to the middle, and stays as long as the message speed says.
 * WAITS: for the window and the time the name stays.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandName(u16 a)
{
    u16 kind = W(HI(a), command_byte(1));
    u8 code = rd8(name_text_codes + kind);
    u8 number = command_byte(2);

    wr8(battle_main_layers, LAYERS_NO_TEXT);
    (void)BattleGfxOpenMessageLine(W(HI(a), WINDOW_SHORT));
    a = BattleGfxLayMessageMap();
    text_from_buffer();
    wr8(message_buffer, code);
    wr8(message_buffer + 1, number);
    wr8(message_buffer + 2, 0);
    if ((code & 0x80) != 0) {
        a = BattleGfxTextSpecialName(W(HI(a), code));
    }
    wr8(text_at_once, 1);
    a = BattleGfxMessageRun(W(HI(a), 1));
    a = BattleGfxCentreMessage(a);
    a = BattleGfxSendEnemyLayer(a);
    wr8(battle_main_layers, LAYERS_ALL);
    a = BattleGfxHoldMessage(W(HI(a), LAYERS_ALL));
    wr8(battle_main_layers, LAYERS_NO_TEXT);
    a = BattleGfxCloseMessageLine(W(HI(a), LAYERS_NO_TEXT));
    (void)BattleGfxFrameStep(a);
    wr8(battle_main_layers, LAYERS_ALL);
    wr16(scroll_table_c, 0);
}

/*
 * @routine C1:980C BattleGfxOpenLongMessageLine
 * WHAT IT DOES: Opens the message line for a text of full length.
 * HOW: Draws the window, sends the layer it is on, and lays the letters' tiles out.
 * WAITS: for the frames that sending takes.
 * Entry: a's high byte goes on. Exit: as the last step leaves it.
 */
u16 BattleGfxOpenLongMessageLine(u16 a)
{
    a = BattleGfxOpenMessageLine(W(HI(a), WINDOW_LONG));
    (void)BattleGfxSendEnemyLayer(a);
    return BattleGfxMessageMapNumbered();
}

/*
 * @routine C1:9817 BattleGfxFindSceneText
 * WHAT IT DOES: Finds a text of a scene.
 * HOW: The number is the byte after the scene command; a list of pointers at the head of
 * the texts gives the place. The scene goes on after the number.
 * WAITS: no.
 * Entry: a's high byte, always 0, goes into the number; $008F the scene's place. Exit: 0.
 */
u16 BattleGfxFindSceneText(u16 a)
{
    u16 number;

    wr8(window_text_map_place, 0xD0);
    number = W(HI(a), rd8(rd24(scene_script_pointer) + 1));
    wr16(window_text_address, rd16(scene_text_pointers + (u16)(number << 1)));
    inc16(scene_script_pointer);
    return 0;
}

/*
 * @routine C1:9832 BattleGfxCommandEnemyText
 * WHAT IT DOES: Display command 16: shows a text that an enemy's script asked for on the
 * message line.
 * HOW: The number is the word after the command; the text is shown letter by letter.
 * WAITS: for the text, the time it stays, and the window.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandEnemyText(u16 a)
{
    u16 number;

    (void)BattleGfxOpenLongMessageLine(a);
    wr8(window_text_map_place, 0xCF);
    number = rd16(AT(0x7E, rd16(display_command_pointer)) + 1);
    wr16(window_text_address, rd16(enemy_text_pointers + (u16)(number << 1)));
    wr8(text_at_once, 0);
    (void)BattleGfxShowTextAndClose(0);
}

/*
 * @routine C1:9852 BattleGfxCommandMessage
 * WHAT IT DOES: Display command 2: shows a battle message on the message line.
 * HOW: The number is the command's second byte. The line is hidden while it is opened, and
 * the text is drawn at once.
 * WAITS: for the window and the time the text stays.
 * Entry: a's high byte goes on; $0076 the command. Exit: nothing.
 */
void BattleGfxCommandMessage(u16 a)
{
    u8 layers = rd8(battle_main_layers);

    wr8(battle_main_layers, LAYERS_NO_TEXT);
    a = BattleGfxOpenLongMessageLine(W(HI(a), LAYERS_NO_TEXT));
    a = BattleGfxFindMessage(a);
    wr8(text_at_once, 1);
    wr8(battle_main_layers, layers);
    a = BattleGfxMessageRun(W(HI(a), layers));
    (void)BattleGfxHoldAndCloseMessage(a);
}

/*
 * @routine C1:9877 BattleGfxShowTextAndClose
 * WHAT IT DOES: Shows the text that was found, leaves it for its time and closes the line.
 * HOW: Two calls.
 * WAITS: for the text, its time and the window.
 * Entry: a's high byte goes on; $88D7 the text. Exit: as the closing leaves it.
 */
u16 BattleGfxShowTextAndClose(u16 a)
{
    return BattleGfxHoldAndCloseMessage(BattleGfxMessageRun(a));
}

/*
 * @routine C1:987E BattleGfxHoldAndCloseMessage
 * WHAT IT DOES: Leaves the message for its time and closes the line.
 * HOW: Two calls.
 * WAITS: for the message's time and the window.
 * Entry: a's high byte goes on. Exit: as the closing leaves it.
 */
u16 BattleGfxHoldAndCloseMessage(u16 a)
{
    return BattleGfxCloseMessageLine(BattleGfxHoldMessage(a));
}

/*
 * @routine C1:9884 BattleGfxCentreMessage
 * WHAT IT DOES: Moves the message to the middle of its window.
 * HOW: Half of what the text's width in dots leaves of 104, and 2 more, comes off the
 * layer's scroll. For a text wider than 104 the difference goes below 0 and the half is
 * wrong, but no name is that wide.
 * WAITS: no.
 * Entry: a's high byte, always 0, goes into the width; $007A the width. Exit: 0.
 */
u16 BattleGfxCentreMessage(u16 a)
{
    enum { WINDOW_WIDTH = 0x68, BORDER = 2 };
    u16 width = W(HI(a), rd8(message_pen));
    u16 move;

    wr16(display_scratch_1, width);
    move = (u16)(((u16)(WINDOW_WIDTH - width) >> 1) + BORDER);
    wr16(display_scratch_1, move);
    wr16(scroll_table_c, (u16)(rd16(scroll_table_c) - move));
    return 0;
}

/*
 * @routine C1:98A4 BattleGfxHoldMessage
 * WHAT IT DOES: Leaves a message on the screen for the time set in the configuration.
 * HOW: The message speed, 0 to 7, picks 32 to 144 frames from a table. Nothing is waited
 * for if the text had a wait of its own.
 * WAITS: 32 to 144 frames, or not at all.
 * Entry: a's high byte goes on. Exit: 0, or $E9F5's value.
 */
u16 BattleGfxHoldMessage(u16 a)
{
    u8 v = rd8(text_waited);
    u8 frames;

    if (v != 0) {
        return W(HI(a), v);
    }
    v = (rd8(config_battle) >> 4) & 0x07;
    frames = rd8(message_frames + W(HI(a), v));
    do {
        a = BattleGfxFrameStep(W(HI(a), frames));
        frames--;
    } while (frames != 0);
    return W(HI(a), 0);
}

/*
 * @routine C1:98C1 BattleGfxOpenMessageLine
 * WHAT IT DOES: Opens the message window at the top of the screen, empty.
 * HOW: Notes that it is open, clears the layer it is drawn on, sends the window's tiles,
 * keeps the colour of the text layer's third place, shades the background, clears the
 * letters, and draws the window of the kind asked for.
 * WAITS: for the frames that sending takes.
 * Entry: a is the kind of window. Exit: as drawing the window leaves it.
 */
u16 BattleGfxOpenMessageLine(u16 a)
{
    u8 window = LO(a);

    inc8(message_opened);
    wr8(draw_figures_way, 0);
    wr8(message_kind, 0x01);
    wr16(text_page_vram, LINE_LETTERS_VRAM);
    (void)BattleGfxFrameStep(W(HI(a), 0x01));
    a = BattleGfxClearEnemyLayer();
    a = BattleGfxFrameStep(a);
    BattleGfxQueueWindowTiles(a);
    wr8(message_kept_897D, rd8(battle_layer1_2_tiles_reg));
    a = BattleGfxShadeMessageWindow();
    (void)BattleGfxFrameStep(a);
    a = BattleGfxMessageClearPicture();
    wr16(text_page_vram, LINE_LETTERS_VRAM);
    a = BattleGfxMessageSendPicture(a);
    return BattleGfxDrawFrameHighTiles(W(HI(a), window));
}

/*
 * @routine C1:98FB BattleGfxFindMessage
 * WHAT IT DOES: Finds a battle message.
 * HOW: The number is the command's second byte; a table of pointers gives the place.
 * WAITS: no.
 * Entry: a's high byte, always 0, goes into the number; $0076 the command. Exit: 0.
 */
u16 BattleGfxFindMessage(u16 a)
{
    u16 number;

    wr8(window_text_map_place, 0xD1);
    number = W(HI(a), command_byte(1));
    wr16(window_text_address, rd16(battle_message_pointers + (u16)(number << 1)));
    return 0;
}

/*
 * @routine C1:9914 BattleGfxCloseMessageLine
 * WHAT IT DOES: Closes the message window, if it is open.
 * HOW: Hides the text layer, clears the text's map, the letters and the layer the window is
 * on, takes the shade away, and puts back what was kept when it opened. $629E is not
 * cleared here.
 * WAITS: for the frames that sending takes.
 * Entry: a's high byte goes on. Exit: the main screen's layers, or 0 if it was not open.
 */
u16 BattleGfxCloseMessageLine(u16 a)
{
    u8 layers;

    if (rd8(message_opened) == 0) {
        return W(HI(a), 0);
    }
    layers = rd8(battle_main_layers);
    wr8(battle_main_layers, LAYERS_NO_TEXT);
    a = BattleGfxClearMessageMap();
    (void)BattleGfxMessageMapSend(W(HI(a), LAYERS_NO_TEXT));
    a = BattleGfxMessageClearPicture();
    wr16(text_page_vram, LINE_LETTERS_VRAM);
    (void)BattleGfxMessageSendPicture(a);
    a = BattleGfxClearEnemyLayer();
    (void)BattleGfxFrameStep(a);
    a = BattleGfxUnshadeMessageWindow();
    wr8(battle_layer1_2_tiles_reg, rd8(message_kept_897D));
    wr8(battle_main_layers, layers);
    return W(HI(a), layers);
}

/*
 * @routine C1:9949 BattleGfxClearMessageMap
 * WHAT IT DOES: Empties the two rows of the map that the message line's text is on.
 * HOW: Fills 64 entries with the empty tile $1FF.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearMessageMap(void)
{
    for (u16 i = 0; i != 0x80; i += 2) {
        wr16(message_map + i, 0x01FF);
    }
    return 0;
}

/*
 * @routine C1:995E BattleGfxLayMessageMap
 * WHAT IT DOES: Lays the tiles of the letters out for a short message.
 * HOW: 22 columns from the tenth on, each with two tiles, upper and lower, counted up from
 * the first letter tile. Then the map is sent.
 * WAITS: for the frame that sends it.
 * Entry: nothing. Exit: 0, as sending leaves it.
 */
u16 BattleGfxLayMessageMap(void)
{
    u16 tile = 0x3000;

    (void)BattleGfxClearMessageMap();
    for (u16 column = 0; column != 2 * 22; column += 2) {
        wr16(message_map + 18 + column, tile);
        tile++;
        wr16(message_map + 82 + column, tile);
        tile++;
    }
    return BattleGfxMessageMapSend(0);
}
