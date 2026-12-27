/* field_events_tables.h: the event scripts, the messages, and the letters they are shown in. */
#ifndef FF6_FIELD_EVENTS_TABLES_H
#define FF6_FIELD_EVENTS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* The script and dialogue counts include the cartridge, bonus.py and kefka_chapter.py, in that order. */
enum {
    EVENT_SCRIPT_BYTES = 0x2E604 + 0x4000 + 0x30000,
    SCRIPT_HOLD_FOR_TEXT = 0x00001,     /* waits until the text window has closed, and returns */
    SCRIPT_ENTRANCE_OVER = 0x2E600      /* added at the end: what follows a map's entrance script */
};
extern const u8 *event_script;

/* Numbers of two bytes and places in the script, of three, among a command's operands. */
static inline u16 script_word(const u8 *at) { return (u16)(at[0] | at[1] << 8); }
static inline u32 script_place(const u8 *at) { return at[0] | (u32)at[1] << 8 | (u32)at[2] << 16; }

/* The messages, each with the zero that ends it. */
enum { DIALOG_MESSAGES = 3084 + 178 + 4096 };
extern BlockSet dialog_messages;

/* The letters of the messages. A script byte is a letter of the first 256; in Japanese there are four pages more.
   The first 32 of all are the script's own codes and are blank here. */
#define DIALOG_LETTERS VER(0x100, 0x500)
enum { DIALOG_LETTER_ROWS = 11, DIALOG_LETTER_COLUMNS = 12 };
typedef struct DialogLetter {
    u8 dots[DIALOG_LETTER_ROWS][DIALOG_LETTER_COLUMNS];     /* 1 where the letter is */
} DialogLetter;
_Static_assert(sizeof(DialogLetter) == DIALOG_LETTER_ROWS * DIALOG_LETTER_COLUMNS, "DialogLetter");
extern const DialogLetter *dialog_font;
extern const u8 *letter_widths;         /* by the same number: dots to the next letter */

/* In Japanese: what a script byte from 0xD8 to 0xEF spells out: letters, each of another page with that page's code before it. */
enum { DIALOG_PHRASES = 24 };
extern BlockSet dialog_phrases;

/* In English: the two letters that a script byte from 0x80 on stands for. */
typedef struct LetterPair { u8 first, second; } LetterPair;
_Static_assert(sizeof(LetterPair) == 2, "LetterPair");
enum { DIALOG_LETTER_PAIRS = 128 };
extern const LetterPair *letter_pairs;

/* The hand at a line of a choice, with its shadow: the upper tile and the lower. */
extern const Tile *choice_cursor;

/* How much of each colour the four strengths of a tint are, 0 to 31. */
typedef struct TintStrength { u8 red, green, blue; } TintStrength;
_Static_assert(sizeof(TintStrength) == 3, "TintStrength");
extern const TintStrength *tint_strengths;      /* 4 */

extern const u16 *shade_masks;          /* 8: which of a grey's red, green and blue are kept, as a colour */

/* What a script gives or takes of hit points, by the command's number for it. */
enum { POINT_AMOUNTS = 8 };
extern const u16 *event_hp_amounts;     /* POINT_AMOUNTS */

#endif
