/*
 * typing.h: letters from a keyboard, for the screens where a name is given. While one of them asks for letters, the
 * keys are letters and nothing else: Backspace erases, Return ends the name, the arrows lead the hand among the
 * letters on the screen, Space takes the one it is on, and Tab turns to the other page of them. Escape still pauses.
 *
 * A phone or a tablet without a keyboard has the system's, which comes when it is asked for and goes with the screen.
 * The engine names its keys and not what is written on them, so all its letters are capitals.
 */
#ifndef FF6_TYPING_H
#define FF6_TYPING_H

#include "nshvc/nshvc.h"
#include "system/types.h"

enum { TYPED_ERASE = '\b', TYPED_DONE = '\r' };

/* What has been typed next, 0 when there is no more. A screen that takes letters asks in each of its frames; what is
   typed while nobody does is lost. */
char typing_next(void);
bool typing_on(void);                                   /* somebody asks: the keys are letters */

bool typing_needs_keyboard(void);                       /* there is only the system's own on the screen */
void typing_switch_keyboard(void);                      /* there and away again */

void typing_read(const nshvc_input *input);             /* once an update, before the controls */

#endif
