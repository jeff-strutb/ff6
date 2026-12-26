/*
 * battle_script.h: how a battle is made up and what its battlers do by
 * themselves: the battle's record and formation, the monsters set up from
 * theirs, the acts that wait in each battler's line, a turn and an answer from
 * the line to the act, the monsters' scripts, running away; and what is handed
 * to the picture of all that: records of acts, orders and numbers.
 *
 * A battler is his number: the members 0 to 3, the monsters 4 to 9, NOBODY. A
 * BattlerSet has a bit for each (battle/battle.h). A set of members alone or of
 * monsters alone, where it says so, is a byte with bit 0 for the first of them.
 */
#ifndef FF6_BATTLE_SCRIPT_H
#define FF6_BATTLE_SCRIPT_H

#include "battle/battle.h"
#include "battle/battle_commands.h"
#include "data/battle_script_tables.h"
#include "system/flow.h"
#include "system/game.h"

/* ==== this battle ==== */

/* Its record. It is a copy, because the battle changes its mind about some of it: quiet_win, own_people, people and
   no_running can all be set after it is loaded. The number of the battle is battle_request.formation. */
extern BattleRecord battle_record;              /* $2F48 to $2F4B */

/* The monsters of its formation. The rest of the formation is the display's. */
extern FormationMonsters formation_record;      /* $3F44 */
extern u8 formation_monsters;           /* $3A73: a bit for each place that has a monster */

extern bool colosseum_match;            /* $3A97 */
extern u8 hp_kept_monster;              /* $33FA: whose hit points are kept for the next battle with him, or NOBODY */
extern u16 battle_time;                 /* $3A44 */
extern bool party_has_first_blow;       /* $B0 bit 6 */
extern bool party_first_blow_likelier;  /* $3A6D bit 0: by a relic of any member */
extern bool party_not_surprised;        /* $3A6D bit 1: by a relic; not taken from behind nor from both sides if there
                                           is any other way */

/* ==== who is there ==== */

/* The four counts are made anew by BattleCountStanding. Who is about to come counts before he is seen. */
extern BattlerSet battlers_here;        /* $3A78: there, fallen or not */
extern BattlerSet battlers_able;        /* $3A74: members standing on the party's side, and monsters standing */
extern BattlerSet party_enemies_standing;       /* $3A42: members who stand on the monsters' side */
extern u8 members_able_count;           /* $3A76: the members in battlers_able */
extern u8 foes_able_count;              /* $3A77: the monsters in it, and party_enemies_standing */

extern BattlerSet battlers_coming;      /* $2F4E: about to come in */
extern BattlerSet battlers_off_ground;  /* $3F2C: up in the air from a Jump */
extern BattlerSet party_as_enemies;     /* $3A40: members who fight on the monsters' side */
extern BattlerSet safe_from_damage;     /* $3A3C: a script protects them */
extern u8 members_gone;                 /* $3A39: members who have left the battle */
extern u8 members_changed;              /* $3A4A: members who have changed: acts chosen before that lose their aim */
extern u8 monsters_in_reach;            /* $2F46: monsters who can be seen and aimed at */

/* ==== battler by battler ==== */

/* How each stands with the clock and in the battle ($3AA0 in the low byte, $3AA1 in the high one). Marks are cleared
   with &= ~MARK_; there is no BattleStateFlagsKeep. */
enum {
    MARK_HERE = 0x0001,
    MARK_CHOOSES = 0x0002,              /* takes commands from the player */
    MARK_MENU_ASKED = 0x0004,
    MARK_WAITS_TO_ACT = 0x0008,         /* his gauge is still: he has chosen, or may choose */
    MARK_STOPPED = 0x0010,              /* dead, stone or stopped, or another has Quick */
    MARK_WAIT_OVER = 0x0020,            /* the wait before his act is over: he is in turn_line */
    MARK_HELD = 0x0040,                 /* cannot act: controlled, seized, asleep or frozen; also while he acts */
    MARK_GAUGE_FULL = 0x0080,
    MARK_WAITS_FOR_TURN = 0x0100,       /* held up in turn_line, not in ready_line, so he goes back there */
    MARK_DEFENDS = 0x0200,
    MARK_SAFE_FROM_DEATH = 0x0400,      /* from an attack that kills at a stroke */
    MARK_AILMENT_QUEUED = 0x1000,       /* a bite of poison or the like waits in his line */
    MARK_BACK_ROW = 0x2000,
    MARK_ACT_CANCELLED = 0x4000,        /* his gauge is to be emptied */
    MARK_PASSED_OVER = 0x8000           /* his turn came while he could not act */
};
extern u16 fighter_marks[BATTLERS];

typedef struct TurnMarks {              /* $3205 */
    bool relics_to_answer;              /* bit 1: what his relics cast near death has not been cast yet */
    bool doomed;                        /* bit 2, the other way round: falls apart after his next act */
    bool jumping;                       /* bit 7, the other way round: from the jump into the air to his next act.
                                           His menu does not open */
} TurnMarks;
extern TurnMarks battler_turn_marks[BATTLERS];

extern u16 gauge_step[BATTLERS];        /* $3AC8: what each step of the clock adds to his gauge; 1/256 of its points */
extern u8 monster_gauge_speed;          /* $3A90: 255 less 24 for each step of the battle speed setting; of 256 */
enum { ACT_WAIT_NONE = 0xFF, ACT_WAIT_MOST = 0xFE };
extern u8 act_wait[BATTLERS];           /* $322C: from choosing to acting; ACT_WAIT_NONE without an act */
extern u16 battler_time[BATTLERS];      /* $3DC0: his own timer, for the scripts' questions */
extern u8 quick_battler;                /* $3404: acts while all others stand still; NOBODY */

/* Who did what to him last. */
typedef struct LastHit {
    u8 by;                              /* NOBODY for nobody */
    bool in_this_act;                   /* until BattleSettleAll */
} LastHit;
extern LastHit last_hit[BATTLERS];      /* $32E0 */
extern u8 attacked_by[BATTLERS];        /* $3290: with a command; NOBODY */
extern u8 suffered_command[BATTLERS];   /* $3D48: that command */
extern u8 marked_target[BATTLERS];      /* $32F5: one a script may aim at later, once; NOBODY */

/* Who answers an act. */
extern BattlerSet answer_scripts_left;  /* $33FC: may still run the script for being attacked */
extern BattlerSet fall_answers_given;   /* $33FE: have answered their own fall */
extern BattlerSet fell_just_now;        /* $3A56: fallen since their script last ran */

/* ---- running away ---- */

extern bool party_running;              /* $2F45: the buttons for it are held */
extern u8 run_speed[MEMBERS];           /* $3D71: how far each gets at a time, at most */

/* ==== the acts that wait ==== */

/* Every act that waits has a place here; the acts of a battler hang one on the other in a line. An act's `what` is its
   spell, item, attack or number. */
enum { WAITING_ACTS = 128, NO_ACT = 0xFF };
typedef struct WaitingAct {
    CommandChoice act;                  /* $3420 */
    BattlerSet targets;                 /* $3520 */
    u8 operands[2];                     /* $3520 again: see act_operands */
    u8 mp_cost;                         /* $3620 */
    u8 next;                            /* $3184: the one behind it in the line; its own number for the last; NO_ACT for
                                           a free place */
} WaitingAct;
extern WaitingAct waiting_acts[WAITING_ACTS];

extern u8 turn_queue[BATTLERS];         /* $32CC: first of the acts of his turns; NO_ACT for none */
extern u8 counter_queue[BATTLERS];      /* $32CD: first of his answers */

/* The act about to be put in a line, by BattleActTurn and its like: with act_targets and act_operands. */
extern CommandChoice action_to_queue;   /* $3A7A */
/* The act being carried out, as it was given. */
extern CommandChoice command_given;     /* $3A7C */

extern BattlerSet act_targets;          /* $B8: whom an act is aimed at */
/* Acts that a script or the battle itself asks for have two bytes of their own in place of targets: a script order's
   second and third operand, a spell, the states that run out ($B8, $B9 again). Such an act reads these and never
   act_targets. */
extern u8 act_operands[2];

/* What Mimic repeats. An act remembered as COMMAND_MIMIC is none. */
typedef struct MimicMemory {
    CommandChoice act;                  /* $3F20 */
    BattlerSet targets;                 /* $3F22 */
    bool has_second;                    /* $3F24: the second spell of X-Magic (the original: COMMAND_MIMIC for none) */
    CommandChoice second_act;
    BattlerSet second_targets;          /* $3F26 */
    bool has_jump;                      /* $3F28: a jump, at mimic_jump_targets, goes before both */
} MimicMemory;
extern MimicMemory mimic;

/* ==== whose turn it is ==== */

extern u8 turn_battler;                 /* $3406: has more acts in the same turn; NOBODY */
extern u8 answer_battler;               /* $3407: has more answers to give; NOBODY */
extern bool turn_goes_on;               /* $B0 bit 7: that is so for a turn, and its display is not closed yet */
extern bool enemy_names_stale;          /* $B0 bit 5: the list of enemies is to be written again */
extern bool escape_waits;               /* $B0 bit 2: the act of running away is in line already */
extern bool actor_steps_out;            /* $B0 bit 4: he steps forward when his act is shown. True as an act begins; off
                                           again once a record of it is filled in */

/* ==== what the display is told ==== */

/* ---- records of acts: who does it to whom ---- */

typedef enum {
    ACT_AT_TARGETS,                     /* an act of one battler at those he aims at */
    ACT_THROWN_BACK,                    /* each who throws it back has a target of his own */
    ACT_MANY_STROKES                    /* one battler, and each stroke has a target of its own */
} ActRecordKind;

typedef struct ActAtTargets {
    bool by_monster;                    /* $A0 bit 7 */
    bool not_at_party;                  /* bit 6: no member is aimed at */
    bool hard_blow;                     /* bit 5 */
    bool actor_stays;                   /* bit 4: he does not step forward */
    bool blows_follow;                  /* bit 1: a jump with more blows to come */
    bool special_attack;                /* bit 0: a monster's own; the second set of pictures */
    u8 actor;                           /* $A1 */
    BattlerSet aimed;                   /* $A2 */
    BattlerSet hit;                     /* $A4: those of them it reaches */
    BattlerSet bounced;                 /* $A6: who throws a spell back, who may step in front of a blow's target, or
                                           who strikes again */
    u8 covered;                         /* $A8: the one they step in front of */
} ActAtTargets;

typedef struct ActStrokes {
    u8 targets[BATTLERS];               /* $A0 to $A9: by who throws it back, or by stroke; NOBODY for none */
} ActStrokes;

typedef struct ActRecord {
    ActRecordKind kind;
    ActAtTargets at;                    /* ACT_AT_TARGETS */
    ActStrokes strokes;                 /* the other two */
    u8 blocks[MEMBERS];                 /* $AA: the guard each member is shown warding it off with, from 1; 0 none */
    BattlerSet throwers;                /* $AE: who throws it back and hits; for many strokes the one who strikes */
} ActRecord;

extern ActRecord act_record;            /* $A0: being made */
/* There is room for as many records as there can be orders, more than any act has of either. */
enum { ACT_RECORDS = 256 };
extern ActRecord act_records[ACT_RECORDS];      /* $2C6E: the display takes one for each order that shows an act */
extern u8 act_record_count;             /* $3A32: where the next goes */

/* ---- orders: what is shown, one after the other ---- */

typedef enum {
    SHOW_NOTHING = 0x00,
    SHOW_NAME = 0x01,                   /* what: AnnounceKind, number */
    SHOW_MESSAGE = 0x02,                /* what: the message */
    SHOW_ALL_NUMBERS = 0x03,            /* the next of number_sets */
    SHOW_ACT = 0x06,                    /* what: the command, or a SHOWN_; number, detail. Takes an act record */
    SHOW_SKIP_ACT = 0x07,               /* passes an act record over */
    SHOW_THROWN_BACK = 0x09,            /* number: the spell. Takes a record ACT_THROWN_BACK */
    SHOW_DIALOGUE = 0x0A,
    SHOW_NUMBER = 0x0B,                 /* what: the battler; amount */
    SHOW_COMMAND_BEGINS = 0x0C,         /* what: the command */
    SHOW_STEP_BACK = 0x0D,
    SHOW_POSE_ENDS = 0x0E,              /* what: the battler */
    SHOW_SCENE = 0x0F,                  /* what: the scene */
    SHOW_TEXT = 0x10,                   /* text: of a monster's script */
    SHOW_MONSTERS_ATTACK = 0x11,        /* text: the monster whose own attack is named */
    SHOW_NEW_FORMATION = 0x12,          /* what: the way they come; detail: monsters standing */
    SHOW_COMING_GOING = 0x13,           /* what: the way; number: monsters who go, detail: monsters who come */
    SHOW_MONSTER_EFFECT = 0x14,         /* what: the effect; number, detail: its operands */
    SHOW_STROKES = 0x15,                /* number: the attack. Takes a record ACT_MANY_STROKES */
    SHOW_FALL = 0x16,                   /* what: monsters who fall in the middle of an act */
    SHOW_END = 0xFF
} DisplayOrderKind;

/* An act is worked out to its end before any of it is shown. So that the windows are not ahead of the picture, each
   order has everybody's points as they are when it is shown. */
typedef struct OrderPoints {
    bool known;                         /* off: the order changes nothing in the windows */
    u16 hp[BATTLERS], mp[MEMBERS];
} OrderPoints;

typedef struct DisplayOrder {
    DisplayOrderKind kind;
    u8 what;                            /* second byte */
    u16 number;                         /* third */
    u16 detail;                         /* fourth */
    u16 text;                           /* second and third */
    u16 amount;                         /* third and fourth: with NUMBER_ bits */
    OrderPoints points;                 /* BattleOrderAdd fills it in */
} DisplayOrder;

enum { DISPLAY_ORDERS = 256 };
extern DisplayOrder display_orders[DISPLAY_ORDERS];     /* $2D6E: ended by SHOW_END; the display may change one as it
                                                           shows it */
extern u8 display_order_count;          /* $3A72: where the next goes */

/* ---- numbers ---- */

enum {
    NO_NUMBER = 0xFFFF,
    NUMBER_HEALS = 0x8000,              /* shown in green */
    NUMBER_MISS = 0x4000,               /* the word for a miss, no number */
    NUMBER_DIGITS = 0x3FFF
};
extern u16 damage_waiting[BATTLERS];    /* $33D0: about to be taken; NO_NUMBER for none */
extern u16 healing_waiting[BATTLERS];   /* $33E4 */
enum { NUMBER_SETS = 256 };
extern u16 number_sets[NUMBER_SETS][BATTLERS];  /* $2BCE: for SHOW_ALL_NUMBERS, in turn */
extern u8 number_set_count;             /* $3A34 */

/* ==== routines for the rest of the battle ==== */

/* This part's state as a battle begins, before BattleLoadFormation; and, with first_of_chain, what lasts from one
   battle of a chain to the next: Mimic's memory and who is in the air. */
void BattleScriptClear(bool first_of_chain);

/* action_queue.c */
void BattleGaugeFullChooseAction(u8 battler);
void BattleActionWaitAndTargets(CommandChoice act, u8 battler); /* makes it action_to_queue; draws targets
                                                                   when act_targets has none */

/* answers.c */
void BattleCountStanding(void);
Flow BattleAnswerTake(u8 battler);      /* then back to the battle's loop */
void BattleAnswersAsk(void);

/* battle_formation.c */
void BattleLoadFormation(void);         /* settles the battle's number too */
void BattleChooseFormation(void);       /* into sides_stand */
void BattleApplyFormation(void);

/* battler_settling.c */
void BattleSettleAll(void);
void BattlePartyQueuesEmpty(void);

/* battler_turn.c */
Flow BattleTurnTake(u8 battler);        /* then back to the battle's loop */
Flow BattleTurnShowEnd(void);
/* The act at a place of waiting_acts becomes the one carried out: command_given, act_shown_kind and number,
   act_targets, act_operands and act_mp_cost. Gives its command as it was queued, though an imp may be made to fight.
   battler: NOBODY for an act of the battle itself, which is never a player's command. */
u8 BattleActionLoad(u8 battler, u8 place, bool own_turn);

/* display_orders.c */
void BattleActRecordClear(void);
void BattleActRecordFill(u8 battler);   /* from him to act_targets */
void BattleActRecordAdd(void);
void BattleOrderAdd(DisplayOrder order);
void BattlePointsNote(void);            /* the orders from here on have the points as they are now */
Flow BattleShowOneOrder(DisplayOrder order);    /* at once, and alone: it takes the place of the first of the orders */
void BattleDamageTakeAndShow(u8 attacker);
void BattleActOrderShow(u8 battler);    /* COMMAND_SHOW_ACT_ORDER */

/* monster_setup.c */
void BattleLoadFormationMonsters(void);
void BattleFindMonsterScripts(u16 monster, u8 battler); /* monster: also of the one a guest goes by */
void BattleLoadMonsterNature(u16 monster, u8 battler);  /* a member in a rage takes one on as well */
bool BattleQueueFirstStrike(u8 battler);        /* true when he strikes first and is now in line for it */

/* party_panel.c: for the display, as it comes to an order */
void BattlePanelPoints(const OrderPoints *points);
void BattlePanelPointsOf(const OrderPoints *points, u8 battler);        /* his alone */

/* running_away.c */
void BattleRunCheckByClock(void);       /* a step of the battle's clock, like the ones in timed_effects.c */
void BattleRunIfReady(void);
void BattleRunProgress(u8 battler);

/* script_reader.c, script_variables.c */
u8 BattleCommandOfAttack(u16 attack);   /* BattleCommand */
u8 BattleBitOfNumber(u8 number);        /* 1 << number, for 0 to 7 */
void BattleVariableChange(u8 battler);          /* COMMAND_VARIABLE */
void BattleVariableBitChange(u8 battler);       /* COMMAND_VARIABLE_BIT */
void BattleActVarious(u8 battler);              /* COMMAND_VARIOUS */

/* ==== between this part's own files ==== */

/* action_queue.c */
void BattleQueueDropFirst(u8 *queue);   /* &turn_queue[battler] or &counter_queue[battler] */
CommandChoice BattleRouletteOwnCommand(CommandChoice act);

/* battler_settling.c */
void BattleDefendEnd(u8 battler);

/* battler_turn.c */
void BattleMonsterScriptRun(u8 battler);
void BattleMimicRemember(u8 battler);

/* monster_setup.c */
void BattleLoadMonster(u16 monster, u8 battler);

/* ---- the scripts ---- */

/* A script has parts, each ended by SCRIPT_PART_END. A question that is answered with no passes over the rest of its
   part. A step below SCRIPT_FIRST_ORDER is an attack. */
enum {
    SCRIPT_FIRST_ORDER = 0xF0,
    SCRIPT_ATTACK_OF_THREE = 0xF0, SCRIPT_AIM, SCRIPT_CHANGE_BATTLE, SCRIPT_MESSAGE, SCRIPT_COMMAND, SCRIPT_MONSTERS,
    SCRIPT_THROW_OR_USE, SCRIPT_SCENE, SCRIPT_VARIABLE, SCRIPT_VARIABLE_BIT, SCRIPT_ANIMATION, SCRIPT_VARIOUS,
    SCRIPT_QUESTION, SCRIPT_PAUSE, SCRIPT_PART_END, SCRIPT_END,
    SCRIPT_PICK_NOTHING = 0xFE          /* among the three things that an order draws one of */
};

/* Where a battler stands in one of his scripts. A guest of the party may have one too. */
enum { NO_SCRIPT_PART = 0xFF };
/* An order that draws one of three things may draw nothing. For one who has fallen that is settled as he falls, as he
   goes at once if he does nothing more; his script then keeps to it. */
typedef enum { NOT_DRAWN, DRAWN_NOTHING, DRAWN_SOMETHING } ScriptDraw;
typedef struct ScriptPlace {
    u16 start;                          /* $3254, $3268: step in script_steps; NO_SCRIPT_STEP for no script */
    u16 resume;                         /* $3D0C, $3D20: the step behind the pause it stopped at last */
    u8 resume_part;                     /* $3240, $3241: the part that pause is in, from 0; NO_SCRIPT_PART for none */
    ScriptDraw drawn;                   /* until the script has been read, or he stands again */
} ScriptPlace;
extern ScriptPlace turn_script[BATTLERS];
extern ScriptPlace answer_script[BATTLERS];
static inline bool goes_by_script(u8 battler) { return turn_script[battler].start != NO_SCRIPT_STEP; }

/* A script while it is read. */
typedef struct ScriptReading {
    u8 battler;
    u16 at;                             /* the step to be read next */
    u16 resume;
    u8 resume_part;                     /* NO_SCRIPT_PART once reading has gone on from there */
    u8 part;                            /* being read; NO_SCRIPT_PART at the script's end */
    bool over;                          /* nothing more is read now: a pause or the end */
    bool asks_only;                     /* $3A98: only parts with a question that allows it are carried out */
    bool passing;                       /* so it is in this part, up to now: any step but a question ends it */
    bool only_looks;                    /* nothing is carried out: is there an act to be seen? */
    bool finds_act;                     /* there is */
    ScriptDraw drawn;                   /* as in ScriptPlace */
    bool unsure;                        /* this part may be passed over after all, when it is read for good */
    BattlerSet aim;                     /* of the attacks to come */
    BattlerSet first_aim;               /* what `aim` is again with every part */
    ScriptStep step;                    /* the step being carried out */
} ScriptReading;

/* script_reader.c: from act_targets as its first aim, to a pause or the end; leaves in `place` where to go on. */
void BattleScriptRun(u8 battler, ScriptPlace *place, bool asks_only);
/* Whether a battler who has fallen may still answer that with something that is to be seen. */
bool BattleHasLastAct(u8 battler);

/* script_questions.c: the answer to the question in reading->step. Some change reading->aim to those they are true of,
   and two let the part go on that would else be passed. */
bool BattleScriptAsk(ScriptReading *reading);

/* script_targets.c: whom a name for targets means, into act_targets; false for nobody. The name is a character's number
   (0 to 0x2F), a monster's place (0x30 to 0x35) or a group. everybody: also those who cannot be aimed at now. */
bool BattleScriptTargets(u8 whom, u8 battler, bool everybody);

/* script_variables.c: those of script_variables all share; any higher number is the battler's own. */
u8 BattleVariableRead(u8 variable, u8 battler);

#endif
