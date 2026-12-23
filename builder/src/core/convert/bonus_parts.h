/* bonus_parts.h: how the bonus content's part takes things from the patched cartridge: as the other parts take the
 * original's, with their own records' forms, from other places. */
#ifndef CONVERT_BONUS_PARTS_H
#define CONVERT_BONUS_PARTS_H

#include "parts.h"

/* ---- convert_field.c ---- */

void put_properties(Bytes *out, const uint8_t *record);                 /* MapProperties */
void put_title(Blocks *titles, uint32_t number);
void put_long_exit(Bytes *out, const uint8_t *entry);
void put_chest(Bytes *out, const uint8_t *chest);
void put_map_object(Bytes *out, const uint8_t *record);
void put_overlay(Bytes *out, uint32_t number);
void put_overlay_picture(Bytes *out, uint32_t number);
void put_message(Bytes *out, uint32_t place);

/* ---- convert_battle.c ---- */

void put_attack(Bytes *out, const uint8_t *record);
void put_monster(Bytes *out, const uint8_t *record);
void put_battle(Bytes *out, const uint8_t *record);
void put_formation_monsters(Bytes *out, const uint8_t *record);
uint32_t put_monster_script(Bytes *steps, uint32_t place);

/* ---- convert_btlgfx.c ---- */

/* The lists of tiles that are in use, and those tiles, each once. */
typedef struct TileLists {
    Found starts, tiles;
    Bytes uses, art;
} TileLists;

int list_start(TileLists *lists, uint32_t number, bool four_colours);
void put_frame_parts(Bytes *parts, uint32_t bank, uint32_t start, uint32_t end);
void put_animation(Bytes *out, const uint8_t *record);
void put_weapon(Bytes *out, const uint8_t *record, bool second);
void put_item_look(Bytes *out, int look);

/* Pictures of enemies, and their tiles, which begin behind `first_tile` others. */
typedef struct EnemyPictures {
    Bytes records, art;
    Found places;
    int first_tile;
} EnemyPictures;

void put_enemy_picture(EnemyPictures *pictures, const uint8_t *entry, uint32_t apart, int later);
void put_battle_formation(Bytes *out, const uint8_t *record);
void put_battle_text(Bytes *out, uint32_t list, uint32_t bank, uint32_t number);

/* ---- convert_menu.c ---- */

void put_item(Bytes *out, const uint8_t *record);
uint32_t put_explanation(Bytes *out, uint32_t place);
void put_rival(Bytes *out, uint32_t number, Bytes *tiles);
void put_match(Bytes *out, int rival, int prize, bool secret);

/* ---- convert_sound.c: behind what there is ---- */

void put_bonus_song(Bytes *events, Bytes *songs, uint32_t number);
void put_bonus_samples(Bytes *instruments, Bytes *values, uint32_t first, uint32_t end);

/* ---- bonus_scripts.c ---- */

/* The kinds of scripts: of the maps, of the world on foot, and in a vehicle there. */
typedef enum ScriptKind { FIELD, WALK, RIDE } ScriptKind;

enum {
    OWN_SCRIPTS = 0x2FE00,              /* from here on no script is the original's */
    BONUS_SCRIPT_BYTES = 0x140 + 0x4130 + 0x90,
    FIRST_OWN_MESSAGE = 0xF20,          /* the first new message's number in the patched cartridge, */
    FIRST_NEW_MESSAGE = 3084            /* and with us */
};

/* The new scripts, moved to behind `base` bytes of others. `messages` are all there are, the new ones too. */
void scripts_begin(uint32_t base, const Blocks *messages);
void script_follow(uint32_t place, ScriptKind kind);    /* a new one, and all that it leads to */
uint32_t script_moved(uint32_t place);                  /* where a place of the patched cartridge is with us */
Bytes script_changed(uint32_t at, int answers);         /* a command of the original's scripts as it is now */
const Bytes *scripts_done(void);

/* ---- after_the_end.c ---- */

void add_questions(bool japanese, uint32_t first_message);
uint32_t add_scripts_after_the_end(uint32_t at, uint32_t first_message);

/* ---- bonus_words.c: the words in Japanese ---- */

typedef struct Words {
    const char *const *texts;
    size_t count;
} Words;

extern const Words ESPER_NAMES, ESPER_ACTS, SPELL_NAMES, ATTACK_NAMES, ITEM_NAMES, MONSTER_NAMES, MONSTER_ATTACKS,
    MAP_TITLES, ITEM_TEXTS, SPELL_TEXTS, ESPER_TEXTS, MESSAGES;
extern const char *const CROWN_NAME, *const CROWN_TEXT;
const char *said_text(size_t number);   /* what is said in a battle, from the original's text FIRST_SAID on, or NULL */
#define FIRST_SAID 141
#define ITEM_KIND_FURTHER 11            /* the little pictures of the kinds of items stand so much further on */

/* A text's codes: of so many letters, filled up with blanks; ended by 0; and as it is said in a battle. */
void put_name(Bytes *out, const char *name, size_t letters);
void put_text(Bytes *out, const char *text);
void put_said(Bytes *out, const char *text);

#endif
