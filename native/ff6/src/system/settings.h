/*
 * settings.h: what the player has chosen for the program itself, apart from any saved game: the language, full screen
 * or a window, and both players' controls (input/controls.h). They are a file of their own beside the saved games.
 */
#ifndef FF6_SETTINGS_H
#define FF6_SETTINGS_H

#include "system/types.h"

void settings_start(void);              /* at the start of the program: reads them and sets the window by them */
void settings_update(void);             /* once an update: a switch made by the system's own keys or menu is kept too */
void settings_save(void);

bool settings_has_window(void);         /* a computer's: it can be full screen or not, and be closed */
bool settings_full_screen(void);
void settings_switch_full_screen(void);

bool settings_japanese(void);           /* the language asked for: the game follows when it can (system/language.h) */
void settings_switch_language(void);

#endif
