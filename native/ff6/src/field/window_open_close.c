/* The dialogue window opening and shutting, a step a frame. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * @routine C0:3081 FieldWindowOpenClose
 * WHAT IT DOES: Takes the dialogue window one step further open or shut. Opening, it grows out of its middle from one
 * band of 8 lines to nine, and its inside is squeezed to fit; shutting, its outer bands go first and the rest stays as
 * it is.
 * HOW: Once it has shut, a frame passes before it counts as gone. A text without a window opens its lines the same way.
 */
void FieldWindowOpenClose(void)
{
    MessageWindow *window = &message_window;

    switch (dialog_window_state) {
    case DIALOG_WINDOW_NONE:
        break;
    case DIALOG_WINDOW_OPEN:
        if (window->step < WINDOW_STEPS + chapter_menu) {
            window->step++;
            window->drawn_step = window->step;
            window->first_row = dialog_window_first_row;
            window->text_only = dialog_text_only;
        }
        break;
    case DIALOG_WINDOW_SHUTS:
        if (window->step == 0) {
            chapter_menu = false;
            locked_rows = 0;
            dialog_window_state = DIALOG_WINDOW_NONE;
        } else {
            window->step--;
        }
        break;
    }
}
