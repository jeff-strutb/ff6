/* bonus_parts.h: the bonus content's parts (convert_bonus.c), and what they take from the others: the Game Boy Advance
 * version has most records in the original's forms, only at other places. */
#ifndef CONVERT_BONUS_PARTS_H
#define CONVERT_BONUS_PARTS_H

#include "parts.h"

/* ---- convert_field.c ---- */

#define SIZE_MASKS 0xC0177A             /* a map's sides by the four sizes there are */

void put_properties(Bytes *out, const uint8_t *record, const uint8_t *masks);   /* MapProperties */
void put_long_exit(Bytes *out, const uint8_t *entry);
void put_chest(Bytes *out, const uint8_t *chest);
void put_map_object(Bytes *out, const uint8_t *record);

/* ---- convert_battle.c ---- */

void put_attack(Bytes *out, const uint8_t *record);
void put_monster(Bytes *out, const uint8_t *record);
void put_battle(Bytes *out, const uint8_t *record);
void put_formation_monsters(Bytes *out, const uint8_t *record);
uint32_t put_monster_script(Bytes *steps, uint32_t place);

/* ---- convert_btlgfx.c ---- */

void put_frame_parts(Bytes *parts, uint32_t bank, uint32_t start, uint32_t end);
void put_animation(Bytes *out, const uint8_t *record);
void put_weapon(Bytes *out, const uint8_t *record, bool second);
void put_item_look(Bytes *out, int look);
void put_battle_formation(Bytes *out, const uint8_t *record);

/* ---- convert_menu.c ---- */

void put_item(Bytes *out, const uint8_t *record);
void put_rival(Bytes *out, uint32_t number, Bytes *tiles);
void put_match(Bytes *out, int rival, int prize, bool secret);

/* ---- advance.c ---- */

/* A text of that version in letters, as their numbers in Unicode, with marks for what is not one. */
#define MOST_LETTERS 2048
typedef struct Text {
    size_t count;
    uint16_t letters[MOST_LETTERS];
} Text;

enum {
    LINE = '\n', PAGE = '\f', ANSWER = '>', CENTRED = '|', PAUSE = '\b', WAIT = '\r',
    SELECT = '\t',                      /* the button's name */
    KIND = '\v'                         /* the little picture in front of an item's or a spell's name */
};

typedef enum Store { DIALOGUE, MENUS } Store;

void advance_letters(void);             /* before the first text of a language */
Text advance_text(Store store, uint32_t number);
int advance_picture(uint32_t number);   /* which little picture is in front of a name of the menus */
void add_letter(Text *text, int letter);
int next_letter(const char **text);     /* of a string of ours, which is in UTF-8 */

/* Tiles as that machine has them, two dots of sixteen colours in a byte, the left one low: a byte a dot. */
void put_dots(Bytes *out, uint32_t place, size_t size);

/* ---- bonus_words.c: texts in the letters, lines and room there are here ---- */

void put_dialogue(Bytes *out, Text text, const uint8_t *widths);    /* `widths`: of the English letters, in dots */
void put_menu_text(Bytes *out, const Text *text);
void put_said(Bytes *out, Text text);                               /* what is said in a battle */
void put_name(Bytes *out, Text name, size_t letters);
void put_item_name(Bytes *out, uint32_t number, size_t letters);    /* with its little picture; by its text's number */
void put_spell_name(Bytes *out, uint32_t number, size_t letters);
void put_written(Bytes *out, const char *text);                     /* a message of our own */

/* ---- bonus_scripts.c ---- */

/* The new scripts go to behind `base` bytes of others. `messages` are all there are, the new ones too. */
void scripts_begin(uint32_t base, const Blocks *messages);
void script_follow(uint32_t place);     /* a new one, and all that it leads to */
Bytes scripts_finish(void);             /* all of them, in one piece */
uint32_t script_moved(uint32_t place);  /* from then on: where a place of the other version's is here */

/* ---- after_the_end.c ---- */

void add_questions(uint32_t first_message);
uint32_t add_scripts_after_the_end(uint32_t first_message, bool bonus);

/* ---- pictures of that version (convert_bonus.c) ---- */

typedef struct Picture {
    Bytes art;                          /* its tiles, decoded */
    int colours;                        /* its row of them */
    int width, height, rows[16];
} Picture;

Picture picture_of(uint32_t number);
#define PICTURE_COLOURS 0x6E7AD0        /* sixteen bytes a row */

/* ---- bonus_animations.c ---- */

enum { NEW_FRAMES = 2948, FRAMES = 3025 };

void add_empty_summons(void);
void add_animations(void);
void add_animation_pictures(void);      /* for each language behind its own */

/* ---- bonus_music.c ---- */

void add_song(void);

#endif
