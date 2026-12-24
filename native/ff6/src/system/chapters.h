/* chapters.h: which chapters of Kefka's story the player has been through (tools/convert/story_choice.py). They are
   kept beside the saved games, for all of these together. */
#ifndef FF6_CHAPTERS_H
#define FF6_CHAPTERS_H

#include "system/types.h"

enum { CHAPTERS = 8 };                  /* room for so many; in the order of the story */

u8 chapters_won(void);                  /* a bit for each */
void chapter_won_note(u8 chapter);

#endif
