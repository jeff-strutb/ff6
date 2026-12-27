/*
 * battle_rules.h: what an attack does: whom it reaches, whether it hits, how
 * hard, which states it lays on and what comes of them; the battlers' figures
 * and states, the ties between them, and what time does to them.
 *
 * A battler is his number: the members 0 to 3, the monsters 4 to 9, NOBODY. A
 * BattlerSet has bit n for battler n (battle/battle.h). A set of members alone
 * or of monsters alone is a u8 with bit n for the nth of them, and says so.
 */
#ifndef FF6_BATTLE_RULES_H
#define FF6_BATTLE_RULES_H

#include "battle/battle.h"
#include "battle/battle_commands.h"
#include "battle/battle_script.h"
#include "data/battle_rules_tables.h"
#include "system/game.h"

/* ==== sets of battlers ==== */

/* The original has the members' bits in one byte and the monsters' in the next ($3018). */
enum { ALL_MEMBERS = 0x00F, ALL_MONSTERS = 0x3F0, ALL_BATTLERS = ALL_MEMBERS | ALL_MONSTERS };

static inline BattlerSet battler_bit(u8 battler) { return (BattlerSet)(1u << battler); }
static inline u8 members_of(BattlerSet battlers) { return battlers & ALL_MEMBERS; }
static inline u8 monsters_of(BattlerSet battlers) { return (u8)((battlers & ALL_MONSTERS) >> MEMBERS); }
static inline BattlerSet battlers_from(u8 members, u8 monsters) { return (BattlerSet)(members | monsters << MEMBERS); }

/* ==== states ==== */

/* The bits of `States`. The saved game keeps the first byte and the last (Character). */
#define STATE_DARK          0x00000001u
#define STATE_ZOMBIE        0x00000002u
#define STATE_POISON        0x00000004u
#define STATE_MAGITEK       0x00000008u
#define STATE_VANISH        0x00000010u
#define STATE_IMP           0x00000020u
#define STATE_PETRIFY       0x00000040u
#define STATE_WOUND         0x00000080u         /* fallen */
#define STATE_CONDEMNED     0x00000100u
#define STATE_NEAR_DEATH    0x00000200u         /* an eighth of the most hit points or less */
#define STATE_IMAGE         0x00000400u
#define STATE_MUTE          0x00000800u
#define STATE_BERSERK       0x00001000u
#define STATE_MUDDLE        0x00002000u
#define STATE_SEIZURE       0x00004000u         /* loses hit points as time goes on */
#define STATE_SLEEP         0x00008000u
#define STATE_DANCE         0x00010000u
#define STATE_REGEN         0x00020000u
#define STATE_SLOW          0x00040000u
#define STATE_HASTE         0x00080000u
#define STATE_STOP          0x00100000u
#define STATE_SHELL         0x00200000u
#define STATE_SAFE          0x00400000u
#define STATE_REFLECT       0x00800000u
#define STATE_RAGE          0x01000000u
#define STATE_FREEZE        0x02000000u
#define STATE_LIFE_3        0x04000000u         /* comes back once when he falls */
#define STATE_MORPH         0x08000000u
#define STATE_CONTROLS      0x10000000u         /* he controls an enemy */
#define STATE_HIDDEN        0x20000000u         /* gone from the field */
#define STATE_DOG_BLOCK     0x40000000u
#define STATE_FLOAT         0x80000000u

static inline States states_from_bytes(u8 first, u8 second, u8 third, u8 fourth)
{
    return first | (States)second << 8 | (States)third << 16 | (States)fourth << 24;
}

/* ==== elements ==== */

enum {
    ELEMENT_FIRE = 0x01, ELEMENT_ICE = 0x02, ELEMENT_LIGHTNING = 0x04, ELEMENT_POISON = 0x08,
    ELEMENT_WIND = 0x10, ELEMENT_HOLY = 0x20, ELEMENT_EARTH = 0x40, ELEMENT_WATER = 0x80
};

/* ==== the battlers' figures ==== */

/* What each hand strikes with; a monster has it all in the first. The rest is in battle_commands.h (weapon_power). */
typedef struct FighterHand {
    u8 hit_rate;                        /* $3B7C */
    u8 element;                         /* $3B90 */
    u8 effect;                          /* $3CBC, high half: AttackEffect */
    u8 spell;                           /* $3D34: that one blow in four casts after it, or NOTHING. The gear
                                           has it in the low six bits, and it counts only with bit 6 set */
} FighterHand;

/* Against what a battler was struck, and by whom, for scripts that answer. NOTHING and NOBODY until it happens. */
typedef struct Suffered {
    u16 attack, item;                   /* $3D49, $3D5C: an attack that has a number, and an item */
    u8 attack_by, item_by;              /* $3291, $32A4 */
    u8 element, element_by;             /* $3D5D, $32A5: ELEMENT_ bits of the last strike, 0 for none */
    u8 hurt_by;                         /* $327C: who took hit or magic points from him */
} Suffered;

/* Two of a kind go together: one battler's tie to another is the other's tie back. NOBODY for none. */
typedef struct Ties {
    u8 controls;                        /* $32B8: the enemy he controls */
    u8 controlled_by;                   /* $32B9 */
    bool controls_ends;                 /* bit 7 of the two: BattleAfflictionsSettle will cut it. Until then it */
    bool controlled_ends;               /* counts as none: battler_controlled_by */
    u8 seized;                          /* $3358: the member an enemy holds */
    u8 seized_by;                       /* $3359 */
    u8 protected_by;                    /* $336C: takes his blows, by a love token */
    u8 protects;                        /* $336D */
    u8 charmed;                         /* $3394: fights for the one who charmed him */
    u8 charmed_by;                      /* $3395 */
} Ties;

/* What runs out for him, in turns of his clock; 0 when it does not run. */
typedef struct FighterTimers {
    u8 stop;                            /* $3AF1 */
    u8 sleep;                           /* $3CF9 */
    u8 reflect;                         /* $3F0C */
    u8 freeze;                          /* $3F0D */
    u8 doom;                            /* $3B05: the condemned's count. At 1 it has run out and stays */
} FighterTimers;

/* What a battler can ward an attack off with: bit n is guard n + 1 of those shown ($3CE4). Two are not his own. */
enum { GUARD_GOLEM = 0x20, GUARD_DOG = 0x40 };
enum { GUARD_SHOWN_SHIELD = 3 };        /* by its number, in ActRecord.blocks */

/* damage_relics ($3C44 low, from the relics that change figures) */
enum { RELIC_BLOWS_QUARTER_MORE = 0x01, RELIC_MAGIC_HALF_MORE = 0x02, RELIC_JUMPS_AGAIN = 0x80 };
/* skill_relics ($3C45, from those that change magic and skills) */
enum {
    RELIC_STEALS_BETTER = 0x01,
    RELIC_MAGIC_QUARTER_MORE = 0x02,
    RELIC_SKETCHES_BETTER = 0x04,
    RELIC_CONTROLS_BETTER = 0x08,
    RELIC_NEVER_MISSES = 0x10,
    RELIC_HALF_MP = 0x20,
    RELIC_ONE_MP = 0x40
};
/* fight_relics ($3C58) */
enum {
    RELIC_FOUR_STRIKES = 0x01, RELIC_COUNTERS = 0x02, RELIC_HARDER_TO_HIT = 0x04, RELIC_WEAPON_IN_BOTH_HANDS = 0x08,
    RELIC_TWO_WEAPONS = 0x10, RELIC_COVERS = 0x40
};
/* traits ($3C80, from a monster's record) */
enum {
    TRAIT_HARDER_TO_RUN_FROM = 0x01, TRAIT_STRIKES_FIRST = 0x02, TRAIT_PROTECTED = 0x04, TRAIT_NO_RUNNING = 0x08,
    TRAIT_NO_SCAN = 0x10, TRAIT_NO_SKETCH = 0x20, TRAIT_NO_CONTROL = 0x80
};
/* nature ($3C95) */
enum {
    NATURE_DIES_WITHOUT_MP = 0x01, NATURE_NAME_HIDDEN = 0x04, NATURE_HUMAN = 0x10, NATURE_STRONG_AS_IMP = 0x40,
    NATURE_UNDEAD = 0x80
};

typedef struct Fighter {
    u16 hp, hp_most;                    /* $3BF4, $3C1C */
    u16 mp;                             /* $3C08 */
    u8 level;                           /* $3B18 */
    u8 strength;                        /* $3B2C: twice over */
    u8 stamina;                         /* $3B40 */
    u8 magic;                           /* $3B41 */
    u8 defence, magic_defence;          /* $3BB8, $3BB9 */
    u8 blows_let_through;               /* $3B54: of 256, how much of a blow's hit rate counts */
    u8 magic_let_through;               /* $3B55: likewise for everything that is no blow */
    u8 guards[2];                       /* $3CE4: GUARD_ and other bits, against blows and against all else */
    FighterHand hands[HANDS];

    u8 absorbs, immune, weak, halves;   /* $3BCC, $3BCD, $3BE0, $3BE1: ELEMENT_ bits */
    u8 damage_relics;                   /* RELIC_ bits */
    u8 skill_relics;                    /* RELIC_ bits; $3C44 and $3C45 */
    u8 fight_relics;                    /* RELIC_ bits. The byte behind it, for near death, is battle_flow's */
    u8 traits;                          /* TRAIT_ bits */
    u8 nature;                          /* NATURE_ bits */
    u8 change_group;                    /* $3C94, low five bits: of change_to_items */
    u8 change_chance;                   /* its top three: of change_to_item_chances */

    States states;                      /* $3EE4, $3EF8 */
    States open_states;                 /* $331C, $3330: a state whose bit is clear can neither come nor go */
    States states_to_set;               /* $3DD4, $3DE8: marked, and put in force by BattleSettleStates */
    States states_to_clear;             /* $3DFC, $3E10 */
    States states_after_attack;         /* $3E60, $3E74: those he had right after he was attacked, for his script */
    bool window_as_controller;          /* $3E4D bit 0: set and cleared with STATE_CONTROLS, for the menu's window */
    bool rises_as_zombie;               /* bit 1: when he would fall */
    bool always_loses_hp;               /* bit 6: as with STATE_SEIZURE, for good */
    FighterTimers timers;

    Ties ties;
    Suffered suffered;
    u8 script_variable;                 /* $3DAC: a monster's own. Seizing sets its top bit, letting go clears it */

    u8 clock;                           /* $3ADC: served when it passes 255 */
    u8 clock_speed;                     /* $3ADD: what each tick that is his adds */
    u8 clock_step;                      /* $3AF0: its low three bits choose what his next turn of the clock does */
} Fighter;
extern Fighter fighters[BATTLERS];

/* Who controls him; a tie that is to be cut does not count. */
static inline u8 battler_controlled_by(u8 battler)
{
    return fighters[battler].ties.controlled_ends ? NOBODY : fighters[battler].ties.controlled_by;
}

/* ==== the attack ==== */

/* What an attack does beyond its damage. Weapons have the first fifteen, the attacks of attack_records those to 69, and
   items the ones from EFFECT_OF_ITEMS on. Many work once, before the blow (BattleAttackEffect), others on each target
   that is hit (BattleHitEffect), some in both places. */
typedef enum {
    EFFECT_NONE,
    EFFECT_MAY_STEAL,                   /* half the time */
    EFFECT_BY_HEALTH,                   /* the stronger the more hit points he has; defence does not count */
    EFFECT_DEATH_BLOW,                  /* may kill outright; the undead always, to whom it is a cure */
    EFFECT_MAN_EATER,
    EFFECT_DRAIN,
    EFFECT_DRAIN_MP,
    EFFECT_MP_BLOW,                     /* magic points spent for a hard strike */
    EFFECT_SNIPER,
    EFFECT_DICE,
    EFFECT_ADD_LOST_HP,
    EFFECT_MAY_RAISE_WIND,
    EFFECT_HEALS,
    EFFECT_CLEAVE,
    EFFECT_MP_BLOW_MAY_BREAK,
    EFFECT_DEAR_MP_BLOW,

    EFFECT_SCAN = 16,
    EFFECT_GOLEM,                       /* the attacker's hit points become the golem's */
    EFFECT_TURN_INTO_ITEM,
    EFFECT_PASS_HELPLESS,               /* leaves out who cannot take part, then makes the target jump */
    EFFECT_SHARE_OWN_HP = 21,
    EFFECT_GIVE_SELF_FOR_OTHERS,
    EFFECT_REST,                        /* a sleeper gets all his points back */
    EFFECT_ESCAPE,
    EFFECT_SACRIFICE,                   /* the attacker's hit points are its strength, and he is among the targets */
    EFFECT_THOUSAND,
    EFFECT_OWN_HP,
    EFFECT_ONLY_REFLECTING,
    EFFECT_LAST_DIGIT_OF_MONEY,
    EFFECT_BY_STEPS,
    EFFECT_HALVE_LEVEL,
    EFFECT_GIVE_SELF_UP,                /* the attacker goes, and the target has all his magic points back */
    EFFECT_EXCHANGE_STATES,
    EFFECT_SAME_LEVEL,
    EFFECT_UNANSWERED,                  /* nobody answers it */
    EFFECT_EMPTY,
    EFFECT_NOT_FLOATING,
    EFFECT_NEW_WEAKNESS,
    EFFECT_SEND_AWAY,
    EFFECT_STATE_PER_DRAW,
    EFFECT_DROP_TARGETS,
    EFFECT_LEVEL_OF_ONE,
    EFFECT_CHANGE_ROW,
    EFFECT_EIGHT_STROKES,
    EFFECT_BIND_PROTECTOR,
    EFFECT_SEIZE,
    EFFECT_MARK_TARGET,
    EFFECT_ONE_NOT_PROTECTED,
    EFFECT_SWITCH_OFF_ELEMENT,
    EFFECT_FOUR_BLOWS,
    EFFECT_PICK_FALLEN_MEMBER,          /* and sends him away for good */
    EFFECT_CHARM,
    EFFECT_UNDEAD_TURN,
    EFFECT_HP_THEN_MP,
    EFFECT_ZOMBIE_WHEN_DEAD,
    EFFECT_SEND_AWAY_TOO,
    EFFECT_SWALLOW,                     /* sent away; the battle ends when all members are */
    EFFECT_HIDE_IN_TARGET,
    EFFECT_ONE_STATE,
    EFFECT_LOST_HP = 61,
    EFFECT_ALWAYS_LOSE_HP,
    EFFECT_STATES_MAY_FAIL,
    EFFECT_LEAVE_ONE_HP,
    EFFECT_HALF_DAMAGE,
    EFFECT_QUARTER_DAMAGE,
    EFFECT_QUICK,
    EFFECT_AIM_AT_SEIZED,               /* and lets go of him */

    EFFECT_OF_ITEMS = 72,               /* an item's own number is added to it */
    EFFECT_CALL_ANY_ESPER,
    EFFECT_ONE_TO_FOUR_STROKES,         /* of damage by chance */
    EFFECT_SMOKE,                       /* out of the battle, where it can be left */
    EFFECT_FILL_BOTH,
    EFFECT_ESCAPE_BY_ITEM,
    EFFECT_TAKE_ALONG = 80,             /* may fizzle; else both leave, the attacker for good */
    EFFECT_THROW_MONEY,
    EFFECT_STEAL,
    EFFECT_CONTROL,
    EFFECT_LEAP,
    EFFECT_SKETCH,
    EFFECT_ADD_WEAKNESS,
    EFFECT_DOOM,
    EFFECT_VALOR                        /* the target's next blow is three times as hard */
} AttackEffect;

/* The attack being carried out ($11A0 on). An attack's record, a weapon or an item fills it in, and what the attacker
   and his command add changes it. The fields down to the states mean what they do in AttackRecord. */
typedef struct Attack {
    u8 aim;                             /* AIM_ bits: its own; the act goes by act_aim */
    u8 element;                         /* ELEMENT_ bits */
    u8 flags_1, flags_2, flags_3, flags_4;      /* ATTACK_ bits */
    u8 mp_cost;
    u8 power;
    u8 hit_rate;
    u8 effect;                          /* AttackEffect */
    States states;                      /* $11AA to $11AD */
    u8 stat;                            /* $11AE: strength or magic power behind it */
    u8 level;                           /* $11AF */
    u16 strength;                       /* $11B0: its damage before the target's defence */
} Attack;
extern Attack attack;
extern u8 blow_spell;                   /* $3A89: the spell the weapon may cast after this blow; NOTHING for none */
extern u16 item_used;                   /* $3411: the item at work; NOTHING for none */
extern BattlerSet valorous;             /* whose next blow is three times as hard, by the spell Valor */
extern u8 elements_switched_off;        /* $3EC8: ELEMENT_ bits: they do nothing for the rest of the battle */

/* ==== how the act takes its targets ==== */

extern u8 act_aim;                      /* $BB: AIM_ bits, from the command, the item or the attack */
extern u8 act_aim_rules;                /* $BA: act_aim_bits of the original; AIM_RULE_ bits */
enum {
    AIM_RULE_NOT_SELF = 0x01,
    AIM_RULE_CROSSES = 0x02,            /* it goes from one side to the other */
    AIM_RULE_NO_OTHERS = 0x04,          /* no new targets when those chosen are gone */
    AIM_RULE_FALLEN = 0x08,             /* the fallen may stay among them */
    AIM_RULE_BOUNCED = 0x10,            /* thrown back: at the side it came from, whatever holds for the thrower */
    AIM_RULE_SPARE = 0x20,              /* when nobody is left, at targets_spare */
    AIM_RULE_AFRESH = 0x40,             /* whatever was chosen, a side is taken anew */
    AIM_RULE_NOT_PARTY = 0x80
};
extern BattlerSet targets_spare;        /* $3A4E */
extern BattlerSet targets_missed;       /* $3A5A: in this strike */
extern BattlerSet struck_in_back;       /* $3A54: whom a blow of this attacker strikes there */
extern u8 members_in_reach;             /* $3403: a set of members who can be aimed at */
extern u8 members_unhurt;               /* $3419: a set of members; one leaves it when another hurts him in this act */
extern bool damage_varies;              /* $3414: off: as it is, without chance, defence or a drain's limit */
extern bool answers_allowed;            /* $341A: off: nobody answers the act */
extern bool empty_act_shown;            /* $341D: off: an act that reaches nobody is not shown */

/* ==== who steps in ==== */

extern u16 golem_hit_points;            /* $3A36: left to the golem that takes blows for the party */
extern u8 golem_shields;                /* $3A82: for whom it takes this strike, or NOBODY */
extern u8 dog_shields;                  /* $3A83: for whom the dog does, or NOBODY */

/* ==== between the battle and its picture ==== */

/* Records of acts and the display's orders are battle_script's. */

extern u16 act_shown_detail;            /* $B7: with act_shown_kind and act_shown_number: the weapon and 1, the picture,
                                           ground or sketched monster that goes with the attack */

extern u8 roulette_target;              /* $2F42: the battler the roulette stopped at; NOBODY until then */
extern u8 monsters_not_drawn;           /* $2F44: a set of monsters: those who have vanished */
extern BattlerSet battlers_going;       /* $2F4C: about to leave */
extern BattlerSet battlers_turned_round;        /* $2F53: shown facing their own side, muddled or controlled */

/* What the display tells of the figures, for a battle where one side stands on both sides of the other. */
extern u8 enemies_on_left, enemies_on_right;    /* $2EAC, $2EAD: sets of monsters: the two groups */
extern u8 members_facing_bits;          /* $2F50: a set of members: which way each looks */
extern u8 enemies_facing_bits;          /* $2F51: a set of monsters: the same */

/* ==== the battle as a whole ==== */

/* How the battle is to end, when something asks for it ($3A6E). */
typedef enum {
    END_NOT, END_FLED, END_GAU_LEAPS, END_LOST_BY_MESSAGE, END_PLAIN, END_RAGES_LEARNT, END_NEXT_STAGE
} BattleEndWay;
extern BattleEndWay battle_end_way;

extern u8 battle_random_place;          /* $BE: place in random_table; battle_flow sets it when a battle begins */
extern u8 clock_tick;                   /* $3A91: its low four bits choose who is served */
extern s8 quick_turns;                  /* $3402: left to quick_battler while others stand still; below 0 for none */
extern u8 monsters_fallen;              /* $3A3A: a set of monsters */
extern u8 monster_gone_inside;          /* $33F8: a battler: the monster that has gone into a member; NOBODY */
extern u8 member_entered;               /* $33F9: that member, or NOBODY */
extern u8 members_lost_for_good;        /* $3A88: a set of members who leave the party with this battle */
extern u8 members_swallowed;            /* $3A8A: a set of members */
extern u8 lores_seen[3];                /* $3A84: a bit for each lore learnt in this battle, as in game.lores */

/* ==== routines for the rest of the battle ==== */

/* This part's state as a battle begins, before all else; and, with first_of_chain, the battlers' states and what runs
   out for them, which last from one battle of a chain to the next. */
void BattleRulesClear(bool first_of_chain);

/* ---- sums and chance: battle_sums.c ---- */

u8 BattleRandomByte(void);
u8 BattleRandomBelow(u8 count);         /* 0 to count - 1 */
bool BattleTossCoin(void);
/* By 0 it gives 0xFFFF, and the number's low byte is left over. left_over may be NULL. */
u16 BattleDivide(u16 number, u8 by, u8 *left_over);
u16 BattleScaleBy256th(u16 number, u8 parts);   /* so many 256ths of it */
u8 BattleHalfAsMuchAgain(u8 number);    /* 255 at most */

/* What a spell or an item does to a character outside battle. For a spell `magic` and `level` are the caster's; for an
   item they are not looked at. */
typedef enum { MENU_SPELL, MENU_ITEM } MenuActKind;
typedef struct MenuActResult {
    u16 points;                         /* hit points that a spell gives; an item's are the menu's to work out */
    States states;                      /* he has after it */
} MenuActResult;
MenuActResult BattleMenuWorkOutDamage(MenuActKind kind, u16 number, const Character *target, u8 magic, u8 level);

/* ---- loading an attack: attack_loading.c, attack_power.c ---- */

/* what: the attack, item or tool given with the command. True when no attack was loaded: an item or tool that works by
   itself (BattleItemAsAttack). */
bool BattleLoadCommand(u8 command, u16 what);
/* The same for something without power of its own: sure to hit, no effect, no level or strength. */
void BattleLoadBareAttack(u8 command, u16 what);
void BattleLoadBareCommand(u16 what);   /* with the command being carried out */

void BattleLoadWeapon(u8 attacker, bool other_hand);    /* makes the loaded attack a blow with it */
void BattleTakeAttackerStrength(u8 attacker);   /* strength or magic power, and the level */
void BattleTakeAttackerLevel(u8 attacker);
void BattlePowerOfAttack(u8 attacker);  /* works out attack.strength */

/* ---- whom it reaches: target_masks.c, damage_results.c, attack_avoided.c ---- */

void BattleTargetsSettle(u8 attacker);  /* turns the targets asked for, act_targets, into those to be hit */
void BattleTargetsInReach(void);        /* leaves only those in act_targets who can be aimed at */
void BattleTargetsStanding(void);       /* takes out the fallen, the hidden and the absent */
void BattleCoverPickGuard(u8 attacker); /* another may take the place of the one target */
void BattleMarkBacks(u8 attacker);      /* struck_in_back, for a blow */
bool BattleAttackAvoided(u8 attacker, u8 target);

/* ---- what it does: attack_effects.c, hit_effects.c, damage_apply.c, damage_results.c, attack_strength.c ---- */

void BattleAttackEffect(u8 attacker);
void BattleHitEffect(u8 attacker, u8 target);
void BattleDamageRelics(u8 attacker);   /* what his relics add to attack.strength */
void BattleDamageToTarget(u8 attacker, u8 target);      /* added to damage_waiting and healing_waiting */
void BattleApplyDamage(u8 attacker, u8 target);         /* taken from those off his points, or put on them */
u16 BattleRaiseDamage(u16 damage);      /* by strength_steps, which it uses up */
u16 BattleRandomEsper(void);            /* the number of an esper's attack */
void BattleMenuForControlled(u8 member, u8 enemy);      /* fills the member's list with the enemy's four attacks */

/* ---- who remembers it: attack_memory.c ---- */

void BattleRememberAttack(u8 attacker, u8 target);
/* The battler will be wounded when states are put in force next. He is noted in last_hit[noted_on], with in_this_act as
   given, unless somebody of this act is there already. */
void BattleMarkDead(u8 battler, u8 noted_on, bool in_this_act);
void BattleStragoSeesLore(void);

/* ---- states: states_in_force.c, status_guards.c, battler_afflictions.c, target_masks.c ---- */

bool BattleStatusNoneOf(u8 battler, States states);
void BattleMarkStatesOfAttack(u8 target);       /* on states_to_set and states_to_clear */
void BattleSettleStates(void);          /* puts all that is marked in force, for every battler who is there */
void BattleAfflictionsSettle(void);     /* then what follows: who has fallen, who comes back, whose tie is cut */
void BattleTiesEnd(u8 battler);         /* protection, charm and Control, both ways, and his Quick */
void BattleSetDeathAndPoisonGuards(u8 battler);
void BattleSetPairedGuards(u8 battler); /* closes the states his gear gives for good, and those that would undo them */
void BattleSetAllPairedGuards(void);

/* ---- time: timed_effects.c ---- */

void BattleClockServeOne(void);         /* one tick: a battler, or something for all */

/* ---- what is shown: attack_announce.c ---- */

void BattleShowAttack(void);            /* an order for the attack as it now stands */
void BattleShowAttackName(u8 attacker); /* once for each act */

/* ==== between this part's own files ==== */

/* attack_loading.c, attack_power.c, attack_strength.c */
void BattleCopyAttackRecord(u16 number);
void BattlePowerOfMagic(void);
/* A contest of levels, as for Sketch or Control. True when the attacker loses it. */
bool BattleLevelContest(u8 attacker, u8 target, bool relic_helps);

/* attack_announce.c */
void BattleShowAttackInstead(void);     /* writes over the order last made by BattleShowAttack */
void BattleRewriteShown(DisplayOrder order);    /* the same with any order */

/* attack_memory.c */
void BattleRememberAttacker(u8 attacker, u8 target);
void BattleRememberAttackerIfNone(u8 attacker, u8 target, bool in_this_act);
void BattleTakeOutOfFight(u8 battler, u8 noted_on, bool in_this_act);  /* hidden and dead */

/* damage_apply.c */
u16 BattleTakeSixteenths(u16 value, u8 sixteenths);
void BattleStatusGive(States states, u8 target);

/* hit_rolls.c. True when the target gets off. */
bool BattleRollStaminaGuard(u8 target);
bool BattleRollStamina(u8 target);
/* Which guard is shown warding the attack off, by number; 0 for none. more: GUARD_ bits besides his own. */
u8 BattlePickGuard(u8 target, u8 more);

/* A battler's states while the changes to them are worked out ($F4 to $FF). */
typedef struct StateChanges { States held, set, clear; } StateChanges;

/* states_in_force.c */
void BattleStatesOfAttack(StateChanges *changes);       /* what `attack` sets and clears on one who has changes->held */
void BattleSumStates(StateChanges *changes);    /* leaves in held what he will have */
void BattleForgetMarkedStates(u8 battler);
void BattleMeetOpposites(StateChanges *changes, States opposites);      /* clears them, had or about to come */

/* status_changes.c: what goes with a state that comes or goes; states_in_force.c calls them. */
void BattleStatusVanishSet(u8 battler);
void BattleStatusVanishCleared(u8 battler);
void BattleStatusImpChanged(u8 battler);
void BattleStatusEquipmentAnew(u8 battler);
void BattleStatusFallenCleared(u8 battler);
void BattleStatusWoundSet(u8 battler, StateChanges *changes);
void BattleStatusPetrifySet(u8 battler, StateChanges *changes);
void BattleStatusSleepSet(u8 battler);
void BattleStatusSleepCleared(u8 battler);
void BattleStatusCondemnedSet(u8 battler);
void BattleStatusCondemnedCleared(u8 battler);
void BattleStatusMuteChanged(u8 battler);
void BattleStatusSeizureSet(StateChanges *changes);
void BattleStatusRegenSet(StateChanges *changes);
void BattleStatusSlowSet(u8 battler, StateChanges *changes);
void BattleStatusHasteSet(u8 battler, StateChanges *changes);
void BattleStatusSpeedChanged(u8 battler);
void BattleStatusMorphChanged(u8 battler);
void BattleStatusStopSet(u8 battler);
void BattleStatusReflectSet(u8 battler);
void BattleStatusFrozenSet(u8 battler);
void BattlePutRightLater(u8 requests, u8 battler);      /* REQUEST_ bits (battle_commands.h) */
void BattleMonsterStandsAgain(u8 battler);
void BattleNoteFallen(u8 battler);

/* attack_effects.c draws the targets, hit_effects.c gives a state for each draw. */
extern BattlerSet targets_drawn[4];     /* $3A5C */

#endif
