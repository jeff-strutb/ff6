/*
 * game.h: the game that is played: what a saved game holds, and the few things
 * the parts of the game hand to each other beside it.
 *
 * `game` is written to a save as it stands (menu/saved_games.c). The original's
 * address of each field is in its comment, for finding it in the record.
 */
#ifndef FF6_GAME_H
#define FF6_GAME_H

#include "system/types.h"

enum {
    CHARACTERS = 16,                    /* records; the last ones are guests' */
    MAGIC_USERS = 12,                   /* the characters who can learn spells */
    SPELLS = 57, BAG_PLACES = 256, NAME_LETTERS = 6, EVENT_FLAGS = 0x700,
    BONUS_FLAGS = 0x80, NEW_BATTLES = 69,
    NOTHING = 0xFF,                     /* no item, no esper, nobody, an empty letter */
    SPELL_LEARNT = 0xFF,                /* Character spells: learnt; below it the percentage */
    MOST_MONEY = 9999999
};

/* What a relic or esper adds to a character's most hit or magic points: the original keeps it in the top two bits. */
typedef enum { MOST_PLAIN, MOST_AND_QUARTER, MOST_AND_HALF, MOST_AND_EIGHTH } MostBonus;

typedef enum {
    GEAR_RIGHT_HAND, GEAR_LEFT_HAND, GEAR_HEAD, GEAR_BODY, GEAR_RELIC_1, GEAR_RELIC_2, GEAR_PLACES
} GearPlace;

/* A character's record, $1600 + 37 n. */
typedef struct Character {
    u8 number;                          /* +0: whose starting figures were used; NOTHING for an empty record */
    u8 sprite;                          /* +1: picture set */
    u8 name[NAME_LETTERS];              /* +2 */
    u8 level;                           /* +8 */
    u16 hp;                             /* +9 */
    u16 hp_most;                        /* +11: without the bonus */
    MostBonus hp_bonus;                 /* +11, bits 14 and 15 */
    u16 mp;                             /* +13 */
    u16 mp_most;                        /* +15: without the bonus */
    MostBonus mp_bonus;                 /* +15, bits 14 and 15 */
    u32 experience;                     /* +17 */
    u8 states;                          /* +20: lasting states, the first byte of the battle's */
    u8 states_more;                     /* +21: the fourth byte of the battle's: float, dog block and so on */
    u8 commands[4];                     /* +22 */
    u8 vigor, speed, stamina, magic_power;  /* +26 to +29 */
    u8 esper;                           /* +30: NOTHING for none */
    u16 gear[GEAR_PLACES];              /* +31: by GearPlace; NOTHING for empty */
} Character;

/* Where a character is: $1850 + n. */
typedef struct CharacterPlace {
    bool shown;                         /* bit 7 */
    bool present;                       /* bit 6 */
    bool back_row;                      /* bit 5 */
    u8 slot;                            /* bits 3 and 4: place in the party, 0 to 3 */
    u8 party;                           /* bits 0 to 2: 0 none, 1 to 3 */
} CharacterPlace;

/* An event timer: $1188 + 6 n. */
typedef struct EventTimer {
    u8 flags;                           /* TIMER_ bits */
    u16 frames;                         /* left */
    u32 script;                         /* what runs when it is over: an offset in the event script */
} EventTimer;
enum { TIMER_STILL_ELSEWHERE = 0x80, TIMER_ON_MAP = 0x40, TIMER_ENDS_BATTLE = 0x20, TIMER_IN_BATTLE = 0x10 };
enum { TIMERS = 4 };

/* A place on a map, in tiles. */
typedef struct MapPlace { u8 x, y; } MapPlace;

/* The settings, $1D4D to $1D54. */
typedef struct Settings {
    u8 battle_speed;                    /* $1D4D bits 0 to 2 */
    bool wait_mode;                     /* bit 3 */
    u8 message_speed;                   /* bits 4 to 6 */
    bool short_commands;                /* bit 7 */
    u8 window_design;                   /* $1D4E bits 0 to 3 */
    bool relics_leave_empty;            /* bit 4 */
    bool mono;                          /* bit 5 */
    bool cursor_memory;                 /* bit 6 */
    bool gauges_off;                    /* bit 7: most hit points shown in place of the time gauge */
    u8 second_pad_members;              /* $1D4F: a bit for each member the second pad steers */
    u8 button_layout[7];                /* $1D50, half a byte each: what each of the seven buttons does, 1 to 6 */
    u8 magic_order;                     /* $1D54 bits 0 to 2 */
    u8 colour_changed;                  /* bits 3 to 5: which window colour the settings screen changes */
    bool own_buttons;                   /* bit 6 */
    bool two_pads;                      /* bit 7 */
    u16 text_colour;                    /* $1D55 */
    u16 window_colours[8][7];           /* $1D57 */
} Settings;

typedef struct Game {
    Character characters[CHARACTERS];   /* $1600 */
    CharacterPlace places[CHARACTERS];  /* $1850 */
    u32 money;                          /* $1860 */
    u8 hours, minutes, seconds;         /* $1863 to $1865, and $021B to $021D while playing: one clock */
    u8 frames;                          /* $021E: frames of the present second */
    u32 steps;                          /* $1866 */
    u16 bag_items[BAG_PLACES];          /* $1869: NOTHING for an empty place */
    u8 bag_counts[BAG_PLACES];          /* $1969 */
    u8 espers[4];                       /* $1A69: a bit for each */
    u8 party;                           /* $1A6D: the party the player moves, 1 to 3 */
    u8 spells[MAGIC_USERS][SPELLS];     /* $1A6E: SPELL_LEARNT, or how much is learnt */
    u8 morph_time;                      /* $1CF6 */
    u8 swordtechs;                      /* $1CF7: a bit for each */
    u8 swordtech_names[8][NAME_LETTERS];    /* $1CF8: in Japanese, where the player names them */
    u8 blitzes;                         /* $1D28 */
    u8 lores[3];                        /* $1D29 */
    u8 rages[32];                       /* $1D2C */
    u8 dances;                          /* $1D4C */
    Settings settings;                  /* $1D4D */
    u16 times_saved;                    /* $1DC7 */
    u8 battle_flags[20];                /* $1DC9: a bit for each flag that battles keep */
    u8 formations_met[64];              /* $1DDD: a bit for each */
    u8 chests[64];                      /* $1E40: a bit for each opened */
    u8 event_flags[EVENT_FLAGS / 8];    /* $1E80: a bit for each; from 0x300 on, whether a map object is there */

    MapPlace world_place;                   /* $1F60: the party on the world map */
    MapPlace airship_place;                 /* $1F62 */
    u16 map;                            /* $1F64: the map to load, or the one a world map is */
    u8 map_flags;                       /* $1F65 bits 1 to 7, in place: how it is entered (ENTER_, data/field_map_tables.h) */
    MapPlace camera_place;                  /* $1F66 */
    u8 return_facing;                   /* $1F68 bits 0 to 6 */
    bool returned_to_parent;            /* $1F68 bit 7 */
    u16 parent_map;                     /* $1F69 */
    MapPlace parent_place;                  /* $1F6B */
    u8 parent_facing;                   /* $1FD2 */
    u8 field_random;                    /* $1F6D: place in the table of chances for events and movement */
    u16 encounter_danger;               /* $1F6E */
    u8 character_palettes[CHARACTERS];  /* $1F70: sprite palette on the map, 0 to 7 */
    u8 song;                            /* $1F80 */
    u16 character_maps[CHARACTERS];     /* $1F81 */
    u8 danger_random, formation_random; /* $1FA1, $1FA2 */
    u8 formation_random_added, danger_random_added; /* $1FA3, $1FA4 */
    u8 formations_met_at;               /* $1FA5 */
    u8 leader_object;                   /* $1FA6: the object's number (the original keeps its offset, 41 bytes each) */
    EventTimer timers[TIMERS];          /* $1FA8 saved, $1188 while playing */
    MapPlace arrival;                       /* $1FC0 */
    u16 event_numbers[8];               /* $1FC2 */
    MapPlace character_tiles[CHARACTERS];   /* $1FD3 */
    u8 party_levels[4];                 /* $1FF3: level of the map each party stands on, by its number */

    /* Not the original's. In a file from before they were there Game was shorter (system/older_game.h). */
    _Alignas(u32) bool names_japanese;  /* which language the characters' names are in */
    u8 other_names[CHARACTERS][NAME_LETTERS];       /* theirs in the other one; 0 as a first letter: none yet */
    u8 bonus_flags[BONUS_FLAGS / 8];    /* a bit for each flag of the bonus content (data/bonus_tables.h) */
    u8 cactuses;                        /* Cactrots felled, up to CACTUSES_WANTED; CACTUS_FELLED: the big one too */
    u8 new_formations_met[(NEW_BATTLES + 7) / 8];   /* formations_met of the bonus content, from FIRST_NEW_BATTLE on */
} Game;

extern Game game;

static inline bool event_flag(unsigned n) { return bit_get(game.event_flags, n); }
static inline bool bonus_flag(unsigned n) { return bit_get(game.bonus_flags, n); }
static inline void bonus_flag_set(unsigned n, bool on) { bit_put(game.bonus_flags, n, on); }
enum { CACTUSES_WANTED = 10, CACTUS_FELLED = 11 };
static inline void event_flag_set(unsigned n, bool on) { bit_put(game.event_flags, n, on); }
/* Sixteen flags as one number, the first lowest: the answers of an event command, the roster of characters. */
static inline u16 event_flags_word(unsigned first)
{
    return (u16)(game.event_flags[first / 8] | game.event_flags[first / 8 + 1] << 8);
}
static inline void event_flags_word_set(unsigned first, u16 word)
{
    game.event_flags[first / 8] = (u8)word;
    game.event_flags[first / 8 + 1] = (u8)(word >> 8);
}
enum {
    FLAG_ANSWERS = 0x1A0,               /* 16: answers of the commands that ask */
    FLAG_LEADER_FACING = 0x1B0,         /* 4: up, right, down, left; then the A button at 0x1B4 */
    FLAG_RARE_ITEMS = 0x1D0,            /* 32 */
    FLAG_ROSTER = 0x2E0,                /* 16: characters who can be had */
    FLAG_ROSTER_LEVEL = 0x2F0,          /* 16: characters whose level counts for a new one's */
    FLAG_OBJECTS = 0x300
};

/* ---- what one part of the game hands to another ---- */

/* What everything worn adds up to for one character, his own figures included ($11A0 to $11DF): worked out by battle/'s
   BattleDoorEquipmentStats for the battle, the menus and the field. */
typedef struct WornStats {
    u8 magic_power, stamina, speed, vigor;  /* $11A0, $11A2, $11A4, $11A6 */
    u8 evasion, magic_evasion;          /* $11A8, $11AA */
    u8 hand_attack[2];                  /* $11AC: battle power of each hand */
    u8 hand_spell[2];                   /* $11B4: the spell its weapon may cast, with the bits that say how */
    u8 absorbs, immune, weak, resists;  /* $11B6 to $11B9: elements */
    u8 defence, magic_defence;          /* $11BA, $11BB */
    u8 states;                          /* $11BC: the second byte of the states: the things worn keep them on him */
    u8 block_bytes[GEAR_PLACES];        /* $11BE: which way each thing worn blocks */
    u16 items[GEAR_PLACES];             /* $11C6 */
    u16 hands_hold;                     /* $11CE: bit 1 a weapon in the second hand, 2 in the first, 3 and 4 bare hands */
    u8 block_kinds[2];                  /* $11D0: four ways of blocking, against blows and against magic */
    u16 states_barred;                  /* $11D2 */
    u8 states_given;                    /* $11D4: the third byte of the states; bit 0 floats */
    u8 effects_figures;                 /* $11D5: damage, and what is added to the most hit and magic points */
    u8 effects_commands;                /* $11D6 */
    u8 effects_magic;                   /* $11D7 */
    u8 effects_equipment;               /* $11D8 */
    u8 effects_near_death;              /* $11D9 */
    u8 weapon_effects[2];               /* $11DA */
    u8 run_speed;                       /* $11DC */
    u8 party_effects;                   /* $11DF: the whole party's: bits 0 and 1 the rate of battles */
} WornStats;
extern WornStats worn;

/* A battle asked for ($11E0 to $11E4). */
typedef struct BattleRequest {
    u16 formation;
    u8 background;
    u8 background_flags;                /* $11E3 */
    u8 flags;                           /* $11E4: bit 3 keeps the song that plays */
} BattleRequest;
extern BattleRequest battle_request;

/* Between the field and the world map ($11F0 to $11FF). */
typedef struct MapChange {
    u8 mosaic_speed;                    /* $11F0 */
    bool reload_wanted;                 /* $11F1: the field's main loop brings back the last saved game */
    bool has_heading;                   /* $11F2 bit 15 */
    u16 heading;                        /* $11F2: to start flying or riding with, in degrees */
    u16 height;                         /* $11F4 */
    u8 world_flags;                     /* $11F6 (world/world.h) */
    u8 ground_kind;                     /* $11F9: under the party on the world map, 0 to 7 */
    u8 how;                             /* $11FA: into a field map, how it opens (field/field.h); onto the world map, how the
                                           party travels there (world/world.h) */
    u8 leader_pictures, leader_colours; /* $11FB, $11FC */
    u32 script;                         /* $11FD: an offset in the event script to go on with; NO_SCRIPT for none */
    bool script_is_worlds;              /* `script` was begun by the world map itself after a battle: another world map goes on
                                           with it, a field map drops it */
} MapChange;
extern MapChange map_change;
enum { NO_SCRIPT = 0 };                 /* the script's first command does nothing: resting there is running nothing */

/* The one fight in the colosseum, from its menu to the battle and back ($0205 to $0209). */
typedef struct Colosseum {
    u16 bet;                            /* $0205: the item */
    u16 rival;                          /* $0206: the monster */
    u16 prize;                          /* $0207 */
    u8 fighter;                         /* $0208: the character */
    bool prize_secret;                  /* $0209 */
} Colosseum;
extern Colosseum colosseum;

/* A menu asked for, and its answer ($0200 to $0205). */
typedef struct MenuRequest {
    u8 which;                           /* $0200: the menu, and its answer for some */
    u8 operand;                         /* $0201 */
    u16 operand_second;                 /* $0202: characters to choose from, or the shop's buyer */
    u8 answer;                          /* $0205 */
    bool saves_only;                    /* the main menu's screen of saved games alone, by the touch controls */
} MenuRequest;
extern MenuRequest menu_request;

/* Moves on each time a game is loaded or begun and starts the random numbers, so that no two are alike. It is kept beside
   the saved games, not in one of them ($307FF1): menu/saved_games.c reads it at power on and writes it. */
extern u8 saved_random_start;
void saved_random_start_keep(void);     /* after a change */

extern u8 last_saved_place;             /* $021F: which saved game was last saved or loaded, 0 for none */

#endif
