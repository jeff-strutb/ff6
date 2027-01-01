/* pause_words.h: a text of the pause screen in both languages (pause_art.h says which letters there are). */
#ifndef FF6_PAUSE_WORDS_H
#define FF6_PAUSE_WORDS_H

#include "system/types.h"

typedef struct Words { const char *english, *japanese; } Words;

static inline const char *in_words(const Words *of)
{
    return VER(of->english, of->japanese);
}

static inline int letters_in(const char *text)
{
    int letters = 0;

    for (; *text != '\0'; text++) {
        letters += ((u8)*text & 0xC0) != 0x80;          /* but for the further bytes of one in UTF-8 */
    }
    return letters;
}

#endif
