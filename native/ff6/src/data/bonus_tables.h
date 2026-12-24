/*
 * bonus_tables.h: the bonus content of the game's Game Boy Advance version: the Dragon's Den and the Soul Shrine, four
 * espers, three spells, fifteen things to wear or wield, and their monsters. Made by tools/convert/bonus.py.
 *
 * What is new stands behind what the original has, in the same tables. Its numbers are here. A game.dat made without
 * the bonus content has empty entries in those places, and bonus_places says that nothing of it is there; then nothing
 * leads to it. It is there in both languages, or in neither.
 */
#ifndef FF6_BONUS_TABLES_H
#define FF6_BONUS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- numbers ---- */

enum {
    ITEM_APOCALYPSE = 256, ITEM_ZWILL_CROSSBLADE, ITEM_ZANMATO, ITEM_OBOROZUKI, ITEM_LONGINUS, ITEM_GODHAND,
    ITEM_SAVE_THE_QUEEN, ITEM_STARDUST_ROD, ITEM_ANGEL_BRUSH, ITEM_FINAL_TRUMP, ITEM_GUNGNIR, ITEM_DUELING_MASK,
    ITEM_SCORPION_TAIL, ITEM_BONE_WRIST, ITEM_EXCALIPOOR,
    FIRST_NEW_ITEM = ITEM_APOCALYPSE
};
enum { SPELL_FLOOD = 54, SPELL_GRAVIJA, SPELL_VALOR, OLD_SPELLS = SPELL_FLOOD };
enum { ESPER_LEVIATHAN = 27, ESPER_CACTUAR, ESPER_DIABOLOS, ESPER_GILGAMESH };

enum { FORMATION_BIG_CACTUS = 0x27F };
enum { FIRST_NEW_BATTLE = 576, FIRST_NEW_MONSTER = 384 };

/* The first 81 attacks are the old spells and espers in their order; the new ones have theirs behind all others. */
enum {
    ATTACK_FLOOD = 256, ATTACK_GRAVIJA, ATTACK_VALOR, ATTACK_LEVIATHAN, ATTACK_NEEDLES, ATTACK_DIABOLOS,
    ATTACK_EXCALIBUR, ATTACK_EXCALIPOOR, ATTACK_MASAMUNE, ATTACK_ENKIDU, ATTACK_MORE_NEEDLES,
    FIRST_NEW_ATTACK = ATTACK_FLOOD, OLD_ATTACKS = 256
};
static inline u16 attack_of_spell(unsigned spell)
{
    return (u16)(spell < SPELL_FLOOD ? spell : ATTACK_FLOOD + spell - SPELL_FLOOD);
}
static inline u16 attack_of_esper(unsigned esper)
{
    return (u16)(esper < ESPER_LEVIATHAN ? OLD_SPELLS + esper : ATTACK_LEVIATHAN + esper - ESPER_LEVIATHAN);
}
/* 0xFF for an attack that is no spell, or no esper's. */
static inline u8 spell_of_attack(u16 attack)
{
    return (u8)(attack < OLD_SPELLS ? attack
                : attack >= ATTACK_FLOOD && attack <= ATTACK_VALOR ? SPELL_FLOOD + attack - ATTACK_FLOOD : 0xFF);
}
static inline u8 esper_of_attack(u16 attack)
{
    if (attack >= OLD_SPELLS && attack < OLD_SPELLS + ESPER_LEVIATHAN) {
        return (u8)(attack - OLD_SPELLS);
    }
    if (attack < ATTACK_LEVIATHAN) {
        return 0xFF;
    }
    return attack == ATTACK_MORE_NEEDLES ? ESPER_CACTUAR
        : attack < ATTACK_EXCALIBUR ? (u8)(ESPER_LEVIATHAN + attack - ATTACK_LEVIATHAN) : ESPER_GILGAMESH;
}

/* ---- whether it is there ---- */

typedef enum BonusPlace {
    BONUS_THERE,                        /* 1; 0: there is no bonus content */
    BONUS_AFTER_THE_END,                /* in either case: the script behind the ending's last picture */
    BONUS_PLACES
} BonusPlace;
extern const u32 *bonus_places;         /* BONUS_PLACES */
static inline bool bonus_there(void) { return bonus_places[BONUS_THERE] != 0; }

/* ---- the pictures of the new espers and spells that are taken whole ---- */

typedef enum SummonTiles {
    /* for the sprites, 128 each */
    SUMMON_MORE_NEEDLES_SPRITES, SUMMON_GILGAMESH_SPRITES, SUMMON_DIABOLOS_SPRITES,
    /* backgrounds on layer 1, 192 each */
    SUMMON_LEVIATHAN_BACK, SUMMON_NEEDLES_BACK, SUMMON_MORE_NEEDLES_BACK, SUMMON_GILGAMESH_BACK,
    SUMMON_GILGAMESH_BACK_2, SUMMON_DIABOLOS_BACK,
    /* for layer 3, 128 */
    SUMMON_LEVIATHAN_LAYER_3,
    SUMMON_TILE_BLOCKS
} SummonTiles;
extern BlockSet summon_tiles;           /* SUMMON_TILE_BLOCKS: runs of Tile */

typedef enum SummonColours {
    SUMMON_LEVIATHAN_COLOURS, SUMMON_NEEDLES_COLOURS, SUMMON_MORE_NEEDLES_COLOURS, SUMMON_GILGAMESH_COLOURS,
    SUMMON_GILGAMESH_COLOURS_2, SUMMON_DIABOLOS_COLOURS, SUMMON_DIABOLOS_SPRITE_COLOURS,
    SUMMON_GILGAMESH_SPRITE_COLOURS, SUMMON_MORE_NEEDLES_SPRITE_COLOURS,
    /* four each: layer 3 */
    SUMMON_LEVIATHAN_LAYER_3_COLOURS, SUMMON_WAVE_LAYER_3_COLOURS,
    SUMMON_COLOUR_SETS
} SummonColours;
extern const u16 (*summon_colours)[16]; /* SUMMON_COLOUR_SETS */

#endif
