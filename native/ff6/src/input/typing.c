/* typing.c: letters from a keyboard (typing.h). */
#include <string.h>

#include "input/typing.h"
#include "system/settings.h"

enum { KEY_SHIFT = 0x10, KEY_CAPS_LOCK = 0x14 };
enum { TYPED_MOST = 16 };

static char typed[TYPED_MOST];
static u8 typed_count;
static u8 asked;                        /* updates for which it still counts that somebody asked */
static bool keyboard_wanted, keyboard_there;    /* the system's */

bool typing_on(void)
{
    return asked != 0;
}

bool typing_needs_keyboard(void)
{
    return !settings_has_window() && !nshvc_display_info().keyboard;
}

void typing_switch_keyboard(void)
{
    keyboard_wanted = !keyboard_wanted;
}

char typing_next(void)
{
    enum { ASKED_FOR = 4 };
    char next = typed[0];

    asked = ASKED_FOR;
    if (typed_count == 0) {
        return 0;
    }
    typed_count--;
    memmove(typed, typed + 1, typed_count);
    return next;
}

static void add(char letter)
{
    if (typed_count < TYPED_MOST) {
        typed[typed_count++] = letter;
    }
}

/* Of a real keyboard the engine gives letters as capitals, and figures, whatever is held with them. */
static void add_letter(char letter, bool shift, bool capitals)
{
    if (letter == ' ') {                /* it takes the letter under the hand */
        return;
    }
    if (letter >= 'A' && letter <= 'Z' && !capitals) {
        letter = (char)(letter - 'A' + 'a');
    } else if (letter == '1' && shift) {
        letter = '!';
    }
    add(letter);
}

/* The signs that a name can have, by the keys of a real keyboard they are on. */
static void add_signs(const nshvc_input *input, bool shift)
{
    static const struct { u8 key; char plain, shifted; } signs[] = {
        { 0xBA, ':', ':' }, { 0xBB, '+', '+' }, { 0xBD, '-', '-' }, { 0xBE, '.', '.' }, { 0xBF, '/', '?' },
        { 0xDB, '[', '[' }, { 0xDD, ']', ']' }, { 0xDE, '\'', '"' }
    };

    for (unsigned i = 0; i < COUNT(signs); i++) {
        if (NSHVC_KEY_PRESSED(input, signs[i].key)) {
            add(shift ? signs[i].shifted : signs[i].plain);
        }
    }
}

static void add_keys(const nshvc_input *input, const char *letters, u32 count)
{
    bool shift = NSHVC_KEY_HELD(input, KEY_SHIFT), lock = NSHVC_KEY_HELD(input, KEY_CAPS_LOCK);

    for (u32 i = 0; i < count; i++) {
        add_letter(letters[i], shift, shift != lock);
    }
    add_signs(input, shift);
}

/* The system's keyboard on the screen gives what was typed itself. */
static void add_characters(const char *characters, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        if (characters[i] != ' ') {     /* it takes the letter under the hand */
            add(characters[i]);
        }
    }
}

/* Both are read in every update, so that nothing old waits in either. */
void typing_read(const nshvc_input *input)
{
    char letters[TYPED_MOST], characters[TYPED_MOST];
    u32 letter_count = nshvc_text_read(letters, TYPED_MOST);
    u32 character_count = nshvc_text_typed(characters, TYPED_MOST);

    if (asked != 0) {
        asked--;
    }
    if (asked == 0) {
        typed_count = 0;
        keyboard_wanted = false;
    } else if (typing_needs_keyboard()) {
        add_characters(characters, character_count);
    } else {
        add_keys(input, letters, letter_count);
    }
    if (keyboard_wanted != keyboard_there) {
        keyboard_there = keyboard_wanted;
        nshvc_text_input(keyboard_there);
    }
}
