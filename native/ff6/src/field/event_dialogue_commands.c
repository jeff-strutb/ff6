/* event_dialogue_commands.c: event commands that open the text window and hold the script for it. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_map.h"

bool dialog_text_only;

/* The two bytes after the command: the message's number, with a bit for no window and one for low on the screen. */
static void open_text_window(const u8 *operand)
{
    enum { ROW_HIGH = 1, ROW_LOW = 18 };
    enum { MESSAGE = 0x1FFF, TEXT_ONLY = 0x4000, LOW = 0x8000 };
    u16 word = script_word(operand);

    dialog_window_first_row = (word & LOW) ? ROW_LOW : ROW_HIGH;
    dialog_text_only = (word & TEXT_ONLY) != 0;
    DialogOpenMessage(word & MESSAGE);
    dialog_window_state = DIALOG_WINDOW_OPEN;
}

/*
 * @routine C0:A475 EventShowText
 * WHAT IT DOES: Event command 0x48: opens the text window and lets the script go on.
 */
EventTurn EventShowText(const u8 *operand)
{
    open_text_window(operand);
    return EventNextCommand(3);
}

/*
 * @routine C0:A4A6 EventHoldForTextEnd
 * WHAT IT DOES: Event command 0x49: holds the script until the text window has closed.
 */
EventTurn EventHoldForTextEnd(const u8 *operand)
{
    (void)operand;
    return dialog_window_state == DIALOG_WINDOW_NONE ? EventNextCommand(1) : EVENT_TURN_OVER;
}

/*
 * @routine C0:A4B0 EventHoldForTextKey
 * WHAT IT DOES: Event command 0x4A: holds the script until the text stands still for a press of the button.
 */
EventTurn EventHoldForTextKey(const u8 *operand)
{
    (void)operand;
    return dialog_key_wait == DIALOG_KEY_PRESS ? EventNextCommand(1) : EVENT_TURN_OVER;
}

/*
 * @routine C0:A4BC EventShowTextAndHold
 * WHAT IT DOES: Event command 0x4B: opens the text window and holds the script until it has closed.
 * HOW: By a call of the piece of script that waits for just that.
 */
EventTurn EventShowTextAndHold(const u8 *operand)
{
    open_text_window(operand);
    event_call(SCRIPT_HOLD_FOR_TEXT, event_place + 3, 1);
    return EVENT_GOES_ON;
}
