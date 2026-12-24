/*
 * older_game.h: the present game as it was kept in the files of earlier builds.
 *
 * Its first form had a byte for an item and 54 spells. The second was the same with the names of both languages at its
 * end. The third had room for the bonus content (data/bonus_tables.h). Today's has the formations met of it as well.
 */
#ifndef FF6_OLDER_GAME_H
#define FF6_OLDER_GAME_H

#include "system/game.h"

typedef struct OldCharacter {
    u8 number, sprite, name[NAME_LETTERS], level;
    u16 hp, hp_most;
    MostBonus hp_bonus;
    u16 mp, mp_most;
    MostBonus mp_bonus;
    u32 experience;
    u8 states, states_more, commands[4], vigor, speed, stamina, magic_power, esper;
    u8 gear[GEAR_PLACES];
} OldCharacter;

typedef struct OldGame {
    OldCharacter characters[CHARACTERS];
    CharacterPlace places[CHARACTERS];
    u32 money;
    u8 hours, minutes, seconds, frames;
    u32 steps;
    u8 bag_items[BAG_PLACES], bag_counts[BAG_PLACES];
    u8 espers[4];
    u8 party;
    u8 spells[MAGIC_USERS][54];
    /* and as it is now, from `morph_time` to the names, which the first form had not */
    u8 behind[offsetof(Game, bonus_flags) - offsetof(Game, morph_time)];
} OldGame;
_Static_assert(offsetof(OldGame, behind) % 4 == offsetof(Game, morph_time) % 4, "what is behind the spells");

enum {
    FIRST_GAME_BYTES = offsetof(OldGame, behind) + offsetof(Game, names_japanese) - offsetof(Game, morph_time),
    SECOND_GAME_BYTES = sizeof(OldGame),
    THIRD_GAME_BYTES = (offsetof(Game, new_formations_met) + _Alignof(Game) - 1) / _Alignof(Game) * _Alignof(Game)
};
_Static_assert(THIRD_GAME_BYTES < sizeof(Game), "the third form is known by its size");
_Static_assert(sizeof(OldGame) <= sizeof(Game), "an old one fits in a new one");

/* Makes the first `size` bytes, a game of an older form, into one of today in its place; false, with nothing changed,
   when no form had that size. */
bool older_game(Game *of, size_t size);

#endif
