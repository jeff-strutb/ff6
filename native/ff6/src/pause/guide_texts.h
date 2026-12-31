/*
 * guide_texts.h: what the guide has to say that does not stand in the game's own tables: the story's next step, where
 * friends, espers and dragons are, and a few things that are easily missed. Which of it is shown is guide_facts.c's.
 *
 * Every text is written for this guide. A hint says where to look and an answer what to do there, so that whoever reads
 * only the hint still finds the rest alone. The page breaks the lines itself, at blanks; a line's end in a text begins
 * a new one.
 */
#ifndef FF6_GUIDE_TEXTS_H
#define FF6_GUIDE_TEXTS_H

#include "pause/pause_words.h"

typedef struct GuideText { Words title, hint, answer; } GuideText;

/* A step of the story comes once one of its flags is set. FLAG_NEVER: there is no such flag. */
enum { FLAG_NEVER = 0xFFFF };
typedef struct GuideStep { u16 flag, or_flag; GuideText text; } GuideStep;
extern const GuideStep guide_steps_balance[], guide_steps_ruin[];      /* in the story's order */
extern const unsigned guide_steps_balance_count, guide_steps_ruin_count;

/* The three ways the party goes after the river, in any order; the flag is set when one is done. */
enum { GUIDE_SCENARIOS = 3 };
extern const GuideStep guide_scenarios[GUIDE_SCENARIOS];

/* Who can be found again, or for the first time. */
typedef struct GuideFriend { u8 character; bool in_ruin; GuideText text; } GuideFriend;
extern const GuideFriend guide_friends[];
extern const unsigned guide_friends_count;

/* By the number of the esper. The title is its name in the game's tables. */
typedef struct GuideEsper { bool in_ruin; Words hint, answer; } GuideEsper;
enum { GUIDE_ESPERS = 31, GUIDE_FIRST_BONUS_ESPER = 27 };
extern const GuideEsper guide_espers[GUIDE_ESPERS];

/* The title is the name of the battle's monster. It is beaten when `beaten` is set; or, where there is none, when
   `known` is set and `stands`, whether it is on its map, is not. */
typedef struct GuideDragon { u8 battle_group; u16 beaten, known, stands; Words hint, answer; } GuideDragon;
enum { GUIDE_DRAGONS = 8 };
extern const GuideDragon guide_dragons[GUIDE_DRAGONS];

/* Shown from a flag on, and until another. */
typedef struct GuideTip { u16 from, until; GuideText text; } GuideTip;
enum { FLAG_ALWAYS = 0xFFFE };
extern const GuideTip guide_tips[];
extern const unsigned guide_tips_count;

#endif
