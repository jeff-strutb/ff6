/*
 * battle_flow_tables.h: the stages of the last battle, and what battles and
 * levels teach, made by tools/convert/battle_flow.py.
 */
#ifndef FF6_BATTLE_FLOW_TABLES_H
#define FF6_BATTLE_FLOW_TABLES_H

#include "data/data.h"
#include "data/field_objects_tables.h"

/* A stage of the last battle, and the one that follows when it is won. */
enum { LAST_BATTLE_STAGES = 3 };
typedef struct BattleStage {
    u16 battle, next;
    u8 way;                             /* how the scene changes to the next */
} BattleStage;
_Static_assert(sizeof(BattleStage) == 6, "BattleStage");
extern const BattleStage *last_battle_stages;

/* Magic points that a battle gives for learning, by its number. */
enum { BATTLES_WITH_POINTS = 512 };
extern const u8 *battle_magic_points;

/* Terra's own magic, by rising level; Celes's (celes_spell_levels) is in field_objects_tables.h. */
extern const SpellAtLevel *terra_spell_levels;  /* SPELLS_BY_LEVEL */

#endif
