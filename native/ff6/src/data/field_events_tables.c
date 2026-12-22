/* field_events_tables.c: the tables of field_events_tables.h bound to their sections. */
#include "data/field_events_tables.h"

const u8 *event_script;
BlockSet dialog_messages;
const DialogLetter *dialog_font;
const u8 *letter_widths;
#if JP
BlockSet dialog_phrases;
#else
const LetterPair *letter_pairs;
#endif
const Tile *choice_cursor;
const TintStrength *tint_strengths;
const u16 *shade_masks;
const u16 *event_hp_amounts;

void data_bind_field_events(void)
{
    DATA_BIND(event_script, "event_script", EVENT_SCRIPT_BYTES);
    dialog_messages = data_blocks("dialog_messages", DIALOG_MESSAGES);
    DATA_BIND(dialog_font, "dialog_font", DIALOG_LETTERS);
    DATA_BIND(letter_widths, "letter_widths", DIALOG_LETTERS);
#if JP
    dialog_phrases = data_blocks("dialog_phrases", DIALOG_PHRASES);
#else
    DATA_BIND(letter_pairs, "letter_pairs", DIALOG_LETTER_PAIRS);
#endif
    DATA_BIND(choice_cursor, "choice_cursor", 2);
    DATA_BIND(tint_strengths, "tint_strengths", 4);
    DATA_BIND(shade_masks, "shade_masks", 8);
    DATA_BIND(event_hp_amounts, "event_hp_amounts", POINT_AMOUNTS);
}
