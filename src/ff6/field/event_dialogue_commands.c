/* Event commands that open the text window and hold the script for it. */
#include "ff6.h"

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/* The two bytes after the command: the text's number, bit 14 for no frame, bit 15 for low down. */
static u16 open_text_window(void)
{
    enum { ROW_HIGH = 1, ROW_LOW = 18 };
    u16 a;

    wr16(dialog_message, rd16(event_parameters) & 0x1FFF);
    wr8(dialog_window_first_row, (rd8(event_parameters + 1) & 0x80) ? ROW_LOW : ROW_HIGH);
    wr8(dialog_text_only, (rd8(event_parameters + 1) & 0x40) >> 6);
    a = DialogOpenMessage();
    wr8(dialog_window_state, 1);
    return a;
}

/*
 * @routine C0:A475 EventShowText
 * WHAT IT DOES: Event command $48: opens the text window and lets the script go on.
 * HOW: Notes the text's number, where the window goes and whether it has a frame, finds
 * the text and sets the window's state to 1.
 * WAITS: no.
 * Entry: the text word after the command. Exit: what the script's next commands leave.
 */
u16 EventShowText(void)
{
    u16 a = open_text_window();

    return next_command(a, 3);
}

/*
 * @routine C0:A4A6 EventHoldForTextEnd
 * WHAT IT DOES: Event command $49: holds the script until the text window has closed.
 * HOW: Leaves without moving the script on while $BA is not zero, so the command comes
 * round again on the next pass.
 * WAITS: no; the script is held, not the program.
 * Entry: nothing of its own. Exit: the window's state while held, else what the script's
 * next commands leave.
 */
u16 EventHoldForTextEnd(u16 a_in)
{
    u8 window = rd8(dialog_window_state);

    if (window != 0) {
        return W(HI(a_in), window);
    }
    return next_command(a_in, 1);
}

/*
 * @routine C0:A4B0 EventHoldForTextKey
 * WHAT IT DOES: Event command $4A: holds the script until the text stands still for a key.
 * HOW: Leaves without moving the script on until $D3 is 1, which is when the text code
 * looks for a new press.
 * WAITS: no; the script is held, not the program.
 * Entry: nothing of its own. Exit: the state while held, else what the script's next
 * commands leave.
 */
u16 EventHoldForTextKey(u16 a_in)
{
    u8 key_state = rd8(dialog_key_wait);

    if (key_state != 1) {
        return W(HI(a_in), key_state);
    }
    return next_command(a_in, 1);
}

/*
 * @routine C0:A4BC EventShowTextAndHold
 * WHAT IT DOES: Event command $4B: opens the text window and holds the script until it has closed.
 * HOW: Opens it as command $48 does, then calls the event at CA:0001 as a subroutine by
 * writing that address over the command's own bytes; the script goes on when it returns.
 * WAITS: no; the script is held, not the program.
 * Entry: the text word after the command. Exit: what the called event's commands leave.
 */
u16 EventShowTextAndHold(void)
{
    u16 a = open_text_window();

    wr8(event_parameters, 1);
    wr8(event_parameters + 1, 0);
    wr8(event_parameters + 2, 0);
    return EventCallAfter(W(HI(a), 3));
}
