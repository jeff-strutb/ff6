/* battle_messages.c: the texts of a battle: the message line at the top, and the pages of dialogue. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"
#include "system/game.h"

enum {
    LAYERS_ALL = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES,
    LAYERS_NO_TEXT = SHOW_2 | SHOW_SPRITES,     /* and none of the message's window */

    /* The window's lines of the picture. */
    MESSAGE_FIRST_LINE = 8, MESSAGE_LINES = 32,

    MESSAGE_LETTERS = 0,                /* in battle_letters */
    BLANK_TILE = BATTLE_LETTERS - 1     /* a dialogue leaves this one empty too */
};

/* A text of a message that is one name: a code and its number, or the letters themselves. */
enum { TEXT_END = 0, TEXT_ITEM = 0x0E, TEXT_ATTACK = 0x0F, TEXT_COMMAND = 0x0C };
static u8 message_buffer[SPECIAL_NAME_LETTERS]; /* $57D5 */

static bool message_opened;             /* $629E: the message window is on the screen */

void battle_messages_start(void)
{
    message_opened = false;
    message_buffer[0] = TEXT_END;
}

bool battle_message_shows(void)
{
    return message_opened;
}

/*
 * @routine C1:9670 BattleGfxBattlersBehindWindow
 * WHAT IT DOES: Gives all battlers the priority that puts them behind the message window.
 */
static void BattleGfxBattlersBehindWindow(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].priority = PRIORITY_UNDER;
    }
    for (unsigned enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].priority = PRIORITY_UNDER;
    }
}

/*
 * @routine C1:9626 BattleGfxShadeMessageWindow
 * WHAT IT DOES: Makes the message window darker from line to line, a step every second line, and the battlers go behind
 * it.
 */
static void BattleGfxShadeMessageWindow(void)
{
    for (unsigned i = 0; i < MESSAGE_LINES; i++) {
        u16 step = (u16)(i / 2);

        line_blend[MESSAGE_FIRST_LINE + i] = (LineBlend){
            .fixed = (u16)(step | step << 5 | step << 10), .layers = SHOW_1, .subtract = true, .with_sub = true
        };
    }
    BattleGfxBattlersBehindWindow();
}

/*
 * @routine C1:965C BattleGfxUnshadeMessageWindow
 * WHAT IT DOES: Takes the shade of the message window away and brings the battlers to the front again.
 */
static void BattleGfxUnshadeMessageWindow(void)
{
    for (unsigned line = 0; line < MESSAGE_FIRST_LINE + MESSAGE_LINES; line++) {
        line_blend[line].fixed = 0;
    }
    BattleGfxFiguresOver();
}

/*
 * @routine C1:9949 BattleGfxClearMessageMap
 * WHAT IT DOES: Empties the two rows of the map that the message line's text is on.
 */
void BattleGfxClearMessageMap(void)
{
    for (unsigned row = 0; row < MESSAGE_ROWS; row++) {
        for (unsigned column = 0; column < MESSAGE_COLUMNS; column++) {
            message_map[row][column] = (Cell){ .tile = BLANK_TILE };
        }
    }
}

/*
 * @routine C1:995E BattleGfxLayMessageMap
 * WHAT IT DOES: Lays the tiles of the letters out for a short message: 22 columns, each with an upper and a lower tile.
 */
static Flow BattleGfxLayMessageMap(void)
{
    enum { START, SEND };
    enum { FIRST_COLUMN = 9, COLUMNS = 22, MESSAGE_PALETTE = 4 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxClearMessageMap();
        for (unsigned column = 0; column < COLUMNS; column++) {
            for (unsigned row = 0; row < MESSAGE_ROWS; row++) {
                message_map[row][FIRST_COLUMN + column] = (Cell){
                    .tile = (u16)(MESSAGE_LETTERS + column * MESSAGE_ROWS + row), .palette = MESSAGE_PALETTE,
                    .priority = 1
                };
            }
        }
        step->at = SEND;
        /* fall through */
    case SEND:
        if (BattleGfxMessageMapSend() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:98C1 BattleGfxOpenMessageLine
 * WHAT IT DOES: Opens the message window at the top of the screen, empty. The frame is drawn into the enemies' layer
 * map; whoever calls sends that.
 */
static Flow BattleGfxOpenMessageLine(u8 frame)
{
    enum { START, FIRST_FRAME, CLEAR_LAYER, SECOND_FRAME, WINDOW_TILES, SHADED, CLEAR_LETTERS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        message_opened = true;
        draw_marked_enemies = true;
        message_text.dialogue = false;
        message_text.first_tile = MESSAGE_LETTERS;
        step->at = FIRST_FRAME;
        /* fall through */
    case FIRST_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEAR_LAYER;
        /* fall through */
    case CLEAR_LAYER:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SECOND_FRAME;
        /* fall through */
    case SECOND_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = WINDOW_TILES;
        /* fall through */
    case WINDOW_TILES:
        if (BattleGfxQueueWindowTiles() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxShadeMessageWindow();
        step->at = SHADED;
        /* fall through */
    case SHADED:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMessageClearPicture();
        step->at = CLEAR_LETTERS;
        /* fall through */
    case CLEAR_LETTERS:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    BattleGfxDrawFrameHighTiles(frame, enemy_layer_cells);
    return flow_done();
}

/*
 * @routine C1:980C BattleGfxOpenLongMessageLine
 * WHAT IT DOES: Opens the message line for a text of full length.
 */
static Flow BattleGfxOpenLongMessageLine(void)
{
    enum { OPEN, SHOW, LAY };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case OPEN:
        if (BattleGfxOpenMessageLine(FRAME_LONG_MESSAGE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SHOW;
        /* fall through */
    case SHOW:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAY;
        /* fall through */
    case LAY:
        if (BattleGfxMessageMapNumbered() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9914 BattleGfxCloseMessageLine
 * WHAT IT DOES: Closes the message window, if it is open: the text's map, the letters and the window's layer are
 * emptied and the shade goes.
 */
Flow BattleGfxCloseMessageLine(void)
{
    enum { START, CLEAR_MAP, CLEAR_LETTERS, CLEAR_LAYER, LAST_FRAME };
    struct { u8 layers; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (!message_opened) {
            return flow_done();
        }
        message_opened = false;         /* the original forgot this and closed it anew before every animation */
        k->layers = battle_main_layers;
        battle_main_layers = LAYERS_NO_TEXT;
        BattleGfxClearMessageMap();
        step->at = CLEAR_MAP;
        /* fall through */
    case CLEAR_MAP:
        if (BattleGfxMessageMapSend() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMessageClearPicture();
        message_text.first_tile = MESSAGE_LETTERS;
        step->at = CLEAR_LETTERS;
        /* fall through */
    case CLEAR_LETTERS:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEAR_LAYER;
        /* fall through */
    case CLEAR_LAYER:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAST_FRAME;
        /* fall through */
    case LAST_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    BattleGfxUnshadeMessageWindow();
    battle_main_layers = k->layers;
    return flow_done();
}

/*
 * @routine C1:9884 BattleGfxCentreMessage
 * WHAT IT DOES: Moves the message to the middle of its window.
 */
static void BattleGfxCentreMessage(void)
{
    enum { WINDOW_WIDTH = 104, BORDER = 2 };

    layer_3_lines[0].x = (s16)(layer_3_lines[0].x - ((WINDOW_WIDTH - message_text.width) / 2 + BORDER));
}

/*
 * @routine C1:98A4 BattleGfxHoldMessage
 * WHAT IT DOES: Leaves a message on the screen for the time set in the configuration, 32 to 144 frames; not if the text
 * had a wait of its own.
 */
static Flow BattleGfxHoldMessage(void)
{
    enum { START, WAITING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (message_text.waited) {
            return flow_done();
        }
        step->at = WAITING;
        /* fall through */
    case WAITING:
        if (BattleGfxWaitFrames(message_frames[game.settings.message_speed % 8]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9877 BattleGfxShowTextAndClose
 * @routine C1:987E BattleGfxHoldAndCloseMessage
 * WHAT IT DOES: Shows a text on the message line that is open, leaves it for its time and closes the line.
 */
static Flow BattleGfxShowTextAndClose(const u8 *text)
{
    enum { RUN, HOLD, CLOSE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case RUN:
        if (BattleGfxMessageRun(text) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = HOLD;
        /* fall through */
    case HOLD:
        if (BattleGfxHoldMessage() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLOSE;
        /* fall through */
    case CLOSE:
        if (BattleGfxCloseMessageLine() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Opens the message line, shows a text on it letter by letter, and closes it. */
static Flow show_long_message(const u8 *text)
{
    enum { OPEN, SHOW };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case OPEN:
        if (BattleGfxOpenLongMessageLine() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        message_text.at_once = false;
        step->at = SHOW;
        /* fall through */
    case SHOW:
        if (BattleGfxShowTextAndClose(text) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:98FB BattleGfxFindMessage
 * WHAT IT DOES: Finds the battle message that the order names.
 */
static const u8 *BattleGfxFindMessage(void)
{
    return block(&battle_messages, shown_order->what).at;
}

/*
 * @routine C1:9709 BattleGfxSceneMessage
 * @routine C1:9817 BattleGfxFindSceneText
 * WHAT IT DOES: Scene command 0: shows a text of the scene on the message line.
 */
Flow BattleGfxSceneMessage(u8 text)
{
    return show_long_message(block(&scene_texts, text).at);
}

/*
 * @routine C1:9832 BattleGfxCommandEnemyText
 * WHAT IT DOES: Display command 16: shows a text that an enemy's script asked for on the message line.
 */
Flow BattleGfxCommandEnemyText(void)
{
    return show_long_message(block(&enemy_texts, shown_order->text).at);
}

/*
 * @routine C1:9852 BattleGfxCommandMessage
 * WHAT IT DOES: Display command 2: shows a battle message on the message line. The line is hidden while it is opened,
 * and the text is drawn at once.
 */
Flow BattleGfxCommandMessage(void)
{
    enum { START, OPEN, SHOW };
    struct { u8 layers; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->layers = battle_main_layers;
        battle_main_layers = LAYERS_NO_TEXT;
        step->at = OPEN;
        /* fall through */
    case OPEN:
        if (BattleGfxOpenLongMessageLine() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        message_text.at_once = true;
        battle_main_layers = k->layers;
        step->at = SHOW;
        /* fall through */
    case SHOW:
        if (BattleGfxShowTextAndClose(BattleGfxFindMessage()) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* The end of both names: the line is closed unseen, and the text layer goes back to its place. */
static Flow close_name_line(void)
{
    enum { START, CLOSE, LAST_FRAME };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        battle_main_layers = LAYERS_NO_TEXT;
        step->at = CLOSE;
        /* fall through */
    case CLOSE:
        if (BattleGfxCloseMessageLine() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAST_FRAME;
        /* fall through */
    case LAST_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    battle_main_layers = LAYERS_ALL;
    layer_3_lines[0].x = 0;
    return flow_done();
}

/* The text in message_buffer, drawn at once into the middle of the short window. */
static Flow draw_name(void)
{
    enum { RUN, SHOW };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case RUN:
        if (BattleGfxMessageRun(message_buffer) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxCentreMessage();
        step->at = SHOW;
        /* fall through */
    case SHOW:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9725 BattleGfxCommandEnemyAttackName
 * WHAT IT DOES: Display command 17: shows the name of an enemy's own attack.
 * HOW: The line is shown only when all is ready, and stays for 32 frames.
 */
Flow BattleGfxCommandEnemyAttackName(void)
{
    enum { OPEN, LAY, DRAW, SHOWN, CLOSE };
    enum { NAME_LETTERS = sizeof enemy_attack_names[0], NAME_FILL = 0xFF, SHOWN_FRAMES = 32 };
    struct { u8 layers; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case OPEN:
        if (BattleGfxOpenMessageLine(FRAME_SHORT_MESSAGE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAY;
        /* fall through */
    case LAY: {
        const u8 *name;
        u8 length = 0;

        if (BattleGfxLayMessageMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        name = enemy_attack_names[shown_order->text % ENEMY_ATTACK_NAMES];
        while (length < NAME_LETTERS && name[length] != NAME_FILL) {
            message_buffer[length] = name[length];
            length++;
        }
        message_buffer[length] = TEXT_END;
        message_text.at_once = true;
        k->layers = battle_main_layers;
        battle_main_layers = LAYERS_NO_TEXT;
        step->at = DRAW;
    }   /* fall through */
    case DRAW:
        if (draw_name() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_main_layers = k->layers;
        step->at = SHOWN;
        /* fall through */
    case SHOWN:
        if (BattleGfxWaitFrames(SHOWN_FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLOSE;
        /* fall through */
    case CLOSE:
        if (close_name_line() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* A name as it is, for things whose numbers are too high to stand behind a code. */
static void write_letters(const u8 *name, u8 count)
{
    u8 length = 0;

    while (length < count && name[length] != NOTHING) {
        message_buffer[length] = name[length];
        length++;
    }
    message_buffer[length] = TEXT_END;
}

/* The text that is the name of what is being done: by the list it is in, and its number there. */
static void name_text(u8 list, u16 number)
{
    u8 code = TEXT_END;

    if (list == ANNOUNCE_ITEM && number >= FIRST_NEW_ITEM) {
        write_letters(item_names[number] + 1, ITEM_NAME_LETTERS - 1);         /* behind the picture of its kind */
        return;
    }
    if (list == ANNOUNCE_SPELL && number >= FIRST_NEW_ATTACK) {
        if (spell_of_attack(number) != NOTHING) {
            write_letters(spell_names[spell_of_attack(number)] + 1, SPELL_NAME_LETTERS - 1);
        } else {
            write_letters(attack_names[number - FIRST_OTHER_ATTACK], sizeof attack_names[0]);
        }
        return;
    }

    switch (list) {
    case ANNOUNCE_SUMMON:
        BattleGfxTextSummonName((u8)number, message_buffer);
        return;
    case ANNOUNCE_SWORDTECH:
        BattleGfxTextSwordtechName((u8)number, message_buffer);
        return;
    case ANNOUNCE_SPELL:
        code = TEXT_ATTACK;
        break;
    case ANNOUNCE_ITEM:
        code = TEXT_ITEM;
        break;
    case ANNOUNCE_COMMAND:
        code = TEXT_COMMAND;
        break;
    default:
        break;
    }
    message_buffer[0] = code;
    message_buffer[1] = (u8)number;
    message_buffer[2] = TEXT_END;
}

/*
 * @routine C1:97A4 BattleGfxCommandName
 * WHAT IT DOES: Display command 1: shows the name of what is being done: an item, a spell, an attack. It stays as long
 * as the message speed says.
 */
Flow BattleGfxCommandName(void)
{
    enum { START, OPEN, LAY, DRAW, HOLD, CLOSE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        battle_main_layers = LAYERS_NO_TEXT;
        step->at = OPEN;
        /* fall through */
    case OPEN:
        if (BattleGfxOpenMessageLine(FRAME_SHORT_MESSAGE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAY;
        /* fall through */
    case LAY:
        if (BattleGfxLayMessageMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        name_text(shown_order->what, shown_order->number);
        message_text.at_once = true;
        step->at = DRAW;
        /* fall through */
    case DRAW:
        if (draw_name() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_main_layers = LAYERS_ALL;
        step->at = HOLD;
        /* fall through */
    case HOLD:
        if (BattleGfxHoldMessage() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLOSE;
        /* fall through */
    case CLOSE:
        if (close_name_line() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9692 BattleGfxStartDialogue
 * WHAT IT DOES: Sets the text up for pages of dialogue, from the first line on, a letter at a time.
 */
static void BattleGfxStartDialogue(void)
{
    message_text.dialogue = true;
    message_text.first_tile = LETTERS_FONT;
    message_text.line_next = 0;
    message_text.lines_full = 0;
    message_text.at_once = false;
}

/*
 * @routine C1:96A7 BattleGfxSceneOpenDialogue
 * WHAT IT DOES: Scene command 17: opens the dialogue window.
 */
Flow BattleGfxSceneOpenDialogue(void)
{
    return BattleGfxOpenDialogue();
}

/*
 * @routine C1:96AA BattleGfxSceneCloseDialogue
 * WHAT IT DOES: Scene command 16: closes the dialogue window: the small letters come back, and the closing is the next
 * step of the menus.
 */
Flow BattleGfxSceneCloseDialogue(void)
{
    enum { LETTERS_BACK, LAST_FRAME };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LETTERS_BACK:
        if (BattleGfxRestoreSmallFont() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        menu_steps[1] = MENU_STEP_CLOSE_DIALOGUE;
        menu_steps[0] = MENU_STEP_NEXT;
        step->at = LAST_FRAME;
        /* fall through */
    case LAST_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    dialogue_open = false;
    return flow_done();
}

/*
 * @routine C1:96BE BattleGfxSceneDialogue
 * WHAT IT DOES: Scene command 1: shows a text of the scene as dialogue, page by page, in the window that is open, and
 * leaves it empty.
 */
Flow BattleGfxSceneDialogue(u8 text)
{
    enum { CLEAR, RUN, CLEAR_AGAIN, LAST_FRAME };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CLEAR:
        if (BattleGfxClearDialogue() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxResetMenuScroll();
        BattleGfxStartDialogue();
        step->at = RUN;
        /* fall through */
    case RUN:
        if (BattleGfxMessageRun(block(&scene_texts, text).at) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEAR_AGAIN;
        /* fall through */
    case CLEAR_AGAIN:
        if (BattleGfxClearDialogue() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxResetMenuScroll();
        list_slide_show();
        step->at = LAST_FRAME;
        /* fall through */
    case LAST_FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:9716 BattleGfxCommandDialogue
 * WHAT IT DOES: Display command 10: shows a battle message as dialogue, in a window opened for it.
 */
Flow BattleGfxCommandDialogue(void)
{
    enum { OPEN, RUN, CLOSE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case OPEN:
        if (BattleGfxOpenDialogue() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxStartDialogue();
        step->at = RUN;
        /* fall through */
    case RUN:
        if (BattleGfxMessageRun(BattleGfxFindMessage()) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLOSE;
        /* fall through */
    case CLOSE:
        if (BattleGfxCloseDialogue() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
