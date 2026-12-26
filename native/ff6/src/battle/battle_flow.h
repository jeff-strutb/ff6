/*
 * battle_flow.h: a battle from its first moment to its last: who takes part and
 * with which figures, the loop, the clock and the gauges, the windows' figures,
 * the end, and what the party wins and learns.
 *
 * What the display, the menu and the maps need of it is in battle/battle.h.
 */
#ifndef FF6_BATTLE_FLOW_H
#define FF6_BATTLE_FLOW_H

#include "battle/battle.h"
#include "battle/battle_commands.h"
#include "data/battle_flow_tables.h"

/* ==== the bag ==== */

extern BattleItem battle_items[BAG_PLACES];     /* $2686: the bag while the battle lasts */
extern BattleItem hand_items[HANDS][MEMBERS];   /* $2B86, $2B9A: what each member holds, as the item menu shows it; the
                                                   right hand first */
extern u8 items_to_hand_back;           /* $3A8C: a set of members whose battler_item_held goes back in the bag */

/* ==== who takes part ==== */

extern u8 members_all;                  /* $3A8D: a set of members: who began the battle */
extern u8 members_of_battle;            /* $B8: a set of members: whom the battle itself brings, or the colosseum's
                                           fighter; they begin it whole. Only while it is set up */
extern u8 member_of_character[CHARACTERS];      /* $3000: the member who is that character; NOBODY: not here */
enum {
    CHARACTER_TERRA = 0, CHARACTER_CYAN = 2, CHARACTER_SHADOW = 3, CHARACTER_SABIN = 5, CHARACTER_CELES = 6,
    CHARACTER_STRAGO = 7, CHARACTER_MOG = 10, CHARACTER_GAU = 11, CHARACTER_GOGO = 12,
    CHARACTER_GHOST_1 = 16, CHARACTER_GHOST_2 = 17,
    CHARACTER_KEFKA = 40                /* as he is played himself (tools/convert/kefka_trials.py) */
};
/* What a character has learnt of each spell (game.spells); NULL for one who learns none. */
const u8 *BattleSpellsOf(u8 character);

extern u8 summons_used;                 /* $3F2E: a set of members who have called their esper */
extern u8 blitz_count;                  /* $3A80: how many are known */
extern u16 battle_morph_time;           /* $3F30: what is left of Morph, in 256ths of a step of the gauge.
                                           morph_time_step (battle_commands.h) is taken off */

/* What each hand would strike with, beside the figures in `worn`: BattleEquipmentSum works both out. */
typedef struct WornWeapons {
    u8 hit_rate[HANDS];                 /* $11AE */
    u8 element[HANDS];                  /* $11B0 */
} WornWeapons;
extern WornWeapons worn_weapons;
enum { HOLDS_TWO_WEAPONS = 0x1000 };   /* in worn.hands_hold */

/* ==== the loop ==== */

/* What BattleCheckEnd has found, for the loop. */
typedef enum {
    BATTLE_GOES_ON,
    BATTLE_SHOWS_SCENE,                 /* won, but a scene stands in line first: the loop begins its round anew */
    BATTLE_OVER,
    BATTLE_NEXT_STAGE                   /* it goes on with another formation: BattleSetUpAndRun sets that up when the
                                           loop has returned. The original calls itself */
} BattleCourse;
extern BattleCourse battle_course;
enum { NO_BATTLE = 0xFFFF };
extern u16 first_battle;                /* $3ED4: number of the battle that the chain began with; NO_BATTLE until
                                           BattleLoadFormation has put it there */
extern bool last_battle;                /* $3EE0, the other way round: this is a stage of the last battle */
enum { NO_STAGE_CHANGE = 0xFF };
extern u8 stage_change_way;             /* $3EE1: how the scene changes to this stage; NO_STAGE_CHANGE at first */
extern u8 menus_to_refresh;             /* $3A58: a set of members whose command window is to be drawn again */

/* ==== the clock ==== */

extern u16 clock_steps;                 /* $3A3E: steps it has made */
extern u8 clock_frame;                  /* $3A6C: battle_frames at the last step */
extern bool clock_stops_for_menu;       /* $3A8F: by the settings */

/* ==== the list of enemies and running away: made by BattleMonsterListMake ==== */

extern u8 run_distance;                 /* $3A3B: how far the party must run; 0: it gets away as soon as it tries */
extern u8 enemy_name_count;             /* $3ECA: names in enemy_lines, which a script may ask about */

/* ==== the scripts' variables ==== */

/* The monsters' scripts reach them by number. Those from SCRIPT_VARIABLES_KEPT on are game.battle_flags while a battle
   lasts, and go back there at its end. */
enum {
    SCRIPT_VARIABLES = 24,
    SCRIPT_VARIABLES_KEPT = 4,          /* the first of the twenty kept; those before are cleared for each battle */

    VARIABLE_RULES = 11,                /* RULE_ bits */
    VARIABLE_EVENTS = 12,               /* EVENT_ bits */
    VARIABLE_MEMBERS = 13,              /* MEMBER_ bits */
    VARIABLE_KEPT_HP = 14,              /* and 15: hit points of the monster at hp_kept_monster, the low byte first */
    VARIABLE_CURSED_SHIELD = 16         /* battles won with the cursed shield worn: at 256 the curse is broken */
};
extern u8 script_variables[SCRIPT_VARIABLES];   /* $3EB0 */
enum { RULE_ONLY_MAGIC = 0x01, RULE_MORPH_TWICE_AS_LONG = 0x02, RULE_MORPH_LASTS = 0x04 };
enum {
    EVENT_LOST = 0x01,
    EVENT_TERRA_CASTS = 0x02,           /* the scene in which Terra's first spell is waited for */
    EVENT_MORPH_LEARNT = 0x04, EVENT_PARTY_LEARNS_MAGIC = 0x08, EVENT_FLED = 0x10,
    EVENT_ENDED_QUIETLY = 0x20, EVENT_ALL_SWALLOWED = 0x80
};
enum { MEMBER_GAU_KNOWN = 0x02, MEMBER_SHADOW_STAYS = 0x08 };

/* ==== routines for the rest of the battle ==== */

/* battle_clock.c. MARK_ bits are set with fighter_marks[battler] |= MARK_; there is no BattleClockSetFlags. */
void BattleClockOpenWindow(u8 battler);

/* battle_start.c */
void BattleClearAction(void);           /* the act in hand: nobody aims, nothing is loaded */

/* equipment_stats.c */
void BattleEquipmentSum(u8 record);     /* into worn and worn_weapons */

/* member_figures.c */
u16 BattleAddGearBonus(u16 points, MostBonus bonus);
u8 BattleTurnGuardOver(u8 guard);       /* a figure of evasion as the share of 256 that gets through */
void BattleCopyMemberFigures(u8 member);        /* from worn and worn_weapons into his fighter and battler */

/* party_panel.c */
void BattlePanelVitals(void);           /* all of it, while no act waits to be shown */
void BattlePanelStates(void);           /* all but the points now: those come with the orders (OrderPoints) */

/* spell_menu_list.c */
typedef struct SpellCost { u8 aim, mp_cost; } SpellCost;
SpellCost BattleSpellAimAndCost(u16 attack);    /* by its record, before any relic */
void BattleSpellListBuild(u8 member);
void BattleSpellListDim(u8 battler);    /* which entries are barred at this moment */

/* victory_rewards.c */
void BattleItemsHandBack(void);

/* ==== between this part's own files ==== */

/* battle_loop.c. BattleLoop is the one loop of a battle: only BattleSetUpAndRun calls it, and what the original ends
   with a jump there returns to it. */
Flow BattleSetUpAndRun(void);
Flow BattleLoop(void);

/* battle_start.c, party_lineup.c, member_figures.c, battle_tables_setup.c: setting up */
Flow BattleOpen(void);
void BattleLoadParty(void);
void BattleStartGauges(void);
void BattleClearLastingState(void);
void BattleLineUpParty(void);
void BattleLoadMemberRecord(u8 member);
void BattleLearnedListsSetup(void);

/* battle_clock.c, party_panel.c */
void BattleClockTick(void);
void BattlePanelGauges(void);
void BattleMonsterListMake(void);

/* battle_end.c */
Flow BattleCheckEnd(void);              /* into battle_course */
/* The display comes to rest: no gauges, no windows, nothing moving. battle_over: no stage follows. */
Flow BattleEndSettle(bool battle_over);

/* victory_rewards.c, level_gain.c, spell_learning.c. Lines are shown one at a time, each until it has been read. */
Flow BattleWon(void);
Flow BattleEndSay(u8 line);             /* the last thing shown before the end */
Flow BattleSayLine(u8 line);            /* what it names is in message_values */

/* What has come of a won battle so far, for the lines that tell of it. */
typedef struct Winnings {
    u8 magic_points;                    /* for learning spells */
    bool party_learns;                  /* the party can learn magic at all */
    bool points_count;                  /* somebody had a use for the points: they are told of */
    bool money_doubled;                 /* by a relic, once however many wear one */
    bool curse_broken;
    bool swordtech_told, blitz_told;    /* only the first new one of a battle is told of */
} Winnings;
extern Winnings winnings;

/* In game.spells: learnt in this battle, and SPELL_LEARNT as soon as it has been told. */
enum { SPELL_JUST_LEARNT = 0x80 };

Flow BattleLevelsGain(u8 member);       /* as many as his experience is worth */
void BattleLearnFromGear(u8 member);
void BattleLearnFromEsper(u8 member);
Flow BattleLearnedSpellsTell(u8 character);

/* Lines of the battle's messages that this part shows. */
enum {
    LINE_ITEM_FOUND = 0x20, LINE_ITEMS_FOUND = 0x21, LINE_FIRST_BLOW = 0x22, LINE_FROM_BEHIND = 0x23,
    LINE_MONSTERS_BETWEEN = 0x24, LINE_PARTY_BETWEEN = 0x25, LINE_MONEY = 0x26, LINE_EXPERIENCE = 0x27,
    LINE_LOST = 0x29, LINE_CURSE_BROKEN = 0x2A, LINE_LORE = 0x2D, LINE_LEVEL = 0x2E, LINE_SPELL = 0x32,
    LINE_BLITZ = 0x33, LINE_MAGIC_POINTS = 0x35, LINE_LOST_BY_MESSAGE = 0x36, LINE_DANCE = 0x40, LINE_SWORDTECH = 0x42,
    NO_LINE = 0xFF
};
enum { SCENE_LEAVES_PARTY = 0x0B, SCENE_RETURNS = 0x1B };       /* for SHOW_SCENE: Shadow, and Gau */

#endif
