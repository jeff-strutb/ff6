/*
 * battle_commands.h: the battle's commands: how one is chosen in a menu or by
 * chance, put in a battler's line, started and carried out, strike by strike;
 * the members' menus, spell lists and items as the battle has them.
 *
 * A battler is his number: the members 0 to 3, the monsters 4 to 9, NOBODY. A
 * BattlerSet has a bit for each, member 0 the lowest (battle/battle.h).
 * The commands themselves are BattleCommand, in data/battle_commands_tables.h.
 */
#ifndef FF6_BATTLE_COMMANDS_H
#define FF6_BATTLE_COMMANDS_H

#include "battle/battle.h"
#include "data/battle_commands_tables.h"
#include "data/battle_rules_tables.h"
#include "data/bonus_tables.h"
#include "system/flow.h"
#include "system/game.h"

/* ==== the members' menus ==== */

/* What the menus draw gray and refuse is `barred`. */
typedef struct MemberCommand {
    u8 command;                         /* BattleCommand; NO_COMMAND for an empty place */
    bool barred;
    u8 aim;                             /* how it is aimed, as an attack's */
} MemberCommand;
enum { MENU_COMMANDS = 4 };
extern MemberCommand member_commands[MEMBERS][MENU_COMMANDS];   /* $202E */
/* The list in their place while he controls a monster: `command` is one of its attacks, NOTHING for none.
   BattleMenuForControlled (battle_rules.h) fills it. */
extern MemberCommand controlled_attacks[MEMBERS][MENU_COMMANDS];        /* $205E */

/* A member's spells: the esper he can summon, then the spells, then the lores. All members have the same spell in the
   same place; one a member does not know is NOTHING. */
typedef struct SpellListEntry {
    u8 spell;                           /* as in game.spells; a lore is counted from 0 */
    bool barred;
    u8 aim;
    u8 cost;                            /* magic points, his relics counted in */
} SpellListEntry;
enum {
    SPELL_PLACES = 60,                  /* the spells, and up to whole rows of two and of three */
    SPELL_LIST_SUMMON = 0, SPELL_LIST_SPELLS = 1, SPELL_LIST_LORES = SPELL_LIST_SPELLS + SPELL_PLACES,
    LORES = 24, SPELL_LIST_ENTRIES = SPELL_LIST_LORES + LORES
};
extern SpellListEntry member_spell_lists[MEMBERS][SPELL_LIST_ENTRIES];  /* $208E, $21CA, $2306, $2442 */
extern u8 member_esper[MEMBERS];        /* $3344: NOTHING for none, or when it was called already */
extern u8 member_spells_known[MEMBERS]; /* $3CF8: how many of SPELLS */

/* An item as the battle's list has it. */
typedef struct BattleItem {
    u16 item;                           /* NOTHING for an empty place */
    u8 flags;                           /* BATTLE_ITEM_ bits; the menus pick out items by one of them */
    u8 aim;
    u8 count;
    u8 cannot_hold;                     /* a bit for each member, the first the lowest; all when nobody can wear it */
} BattleItem;
enum {
    BATTLE_ITEM_SHIELD = 0x08, BATTLE_ITEM_WEAPON = 0x10, BATTLE_ITEM_THROWN = 0x20, BATTLE_ITEM_TOOL = 0x40,
    BATTLE_ITEM_NOT_USED = 0x80         /* cannot be used from the list in battle */
};
extern BattleItem item_described;       /* $2E72: made by BattleItemDescribe, for BattleGfxRequestQueueItem */

/* The commands the player has chosen, which the menus put in a ring and BattleCommandsFromMenus takes out. */
typedef struct ChosenAct { u16 what; BattlerSet targets; } ChosenAct;
typedef struct MenuChoice {
    u8 member;                          /* NOBODY: the place is free */
    u8 command;
    ChosenAct first;                    /* what: a spell, an item, a dance and so on */
    ChosenAct second;                   /* the second spell of X-Magic */
} MenuChoice;
enum { MENU_CHOICES = 4 };
extern MenuChoice menu_commands[MENU_CHOICES];  /* $2BAE */

/* ==== who waits for what ==== */

/* Battlers in the order they came. A battler can be struck out of it: NOBODY. */
typedef struct BattlerLine {
    u8 battlers[256];                   /* goes round: `first` and `end` pass from 255 to 0 */
    u8 first;                           /* next to be taken */
    u8 end;                             /* where the next goes; the line is empty when `first` has come to it */
} BattlerLine;
extern BattlerLine ready_line;          /* $3720, $3A64, $3A65: have chosen, and make ready */
extern BattlerLine turn_line;           /* $3820, $3A66, $3A67: their turn has come */
extern BattlerLine counter_line;        /* $3920, $3A68, $3A69: answer an act */

/* What BattleSettleAll does for each battler after an act. It goes from the lowest bit, then from the highest down. */
enum {
    REQUEST_JUMP = 0x01, REQUEST_MORPH = 0x02, REQUEST_GAUGE_SPEED = 0x04, REQUEST_COMMANDS = 0x08,
    REQUEST_CONDEMNED_ENDS = 0x10, REQUEST_CONDEMNED_BEGINS = 0x20, REQUEST_QUEUE_EMPTIED = 0x40,
    REQUEST_SPELL_LIST = 0x80
};
extern u8 battler_requests[BATTLERS];   /* $3204: REQUEST_ bits */

extern BattlerSet battlers_in_play;     /* $3408: who counts in the battle */
extern u8 forced_action;                /* $340A: entry of the next act that goes before any turn; NOTHING for none */
extern u8 ready_to_run;                 /* $3A38: a bit for each member who has run far enough */
extern bool end_held_off;               /* $3A95: the battle must not end now, though no monster is left */
extern bool aim_at_anyone_once;         /* $3A46 bit 1: the next act's targets are not looked over */
extern bool queues_to_be_emptied;       /* bit 2: the members' lines of acts, by the main loop */
extern bool turn_ends_early;            /* bit 4: this turn ends though the battler has acts left */
extern bool monsters_keep_points;       /* bit 15: new monsters go on with the points of those before them */

/* ==== the battlers ==== */

extern u8 special_attack[BATTLERS];     /* $322D: a monster's: what it does in bits 0 to 5, and SPECIAL_ bits */
enum { SPECIAL_NO_DAMAGE = 0x40, SPECIAL_SURE = 0x80 };
extern u8 special_attack_picture[BATTLERS];     /* $3C81 */
extern u8 dance_chosen[BATTLERS];       /* $32E1: NOTHING for none */
extern u16 rage_monster[BATTLERS];      /* $33A8: a monster's own number; the one a member rages as, NO_RAGE for none */
extern u16 battler_item_held[BATTLERS]; /* $32F4: taken out or gained, and may go back in the bag; NOTHING for none */

typedef struct Loot { u8 rare, common; } Loot;
extern Loot battler_loot[BATTLERS];     /* $3308: what can be stolen from him, NOTHING for nothing */
extern u16 battler_money[BATTLERS];     /* $3D98: only the monsters' is used */

enum {
    ACT_MARK_RETORT = 0x01,             /* stands ready for a blow that he answers */
    ACT_MARK_RUNIC = 0x04,              /* stands ready to catch a spell, once */
    ACT_MARK_RUNIC_ALWAYS = 0x02,       /* the same for good: from a monster's record */
    ACT_MARK_SAP_OR_REGEN_DUE = 0x08, ACT_MARK_POISON_DUE = 0x10,
    ACT_MARK_GOES_AT_ONCE = 0x80        /* from a monster's record: fallen, it goes though it has an answer waiting */
};
extern u8 battler_act_marks[BATTLERS];  /* $3E4C: ACT_MARK_ bits */

/* What he fights with, by hand: 0 the right. A monster has it all in the first. */
enum { HANDS = 2 };
extern u16 weapon_held[BATTLERS][HANDS];    /* $3CA8: NOTHING for an empty hand */
extern u8 weapon_power[BATTLERS][HANDS];    /* $3B68: 0 for a hand that does not strike */
enum {
    WEAPON_SWORDTECH = 0x02, WEAPON_FROM_BACK_ROW = 0x20, WEAPON_IN_BOTH_HANDS = 0x40, WEAPON_RUNIC = 0x80
};
extern u8 weapon_abilities[BATTLERS][HANDS];    /* $3BA4: WEAPON_ bits */
extern u16 relics_worn[BATTLERS][2];     /* $3CD0 */

extern u8 last_stand_used;              /* $3F2F: a bit for each member who has made his desperate attack */
extern u16 rage_count;                  /* $3A9A: how many rages are known */

/* ---- Morph ---- */

extern u8 morphed_battler;              /* $3EE2: NOBODY for none */
extern u16 morph_time_step;             /* $3F32: what each step of the clock takes off battle_morph_time */

/* ==== the act being carried out ==== */

/* Marks of the battle that last beyond an act ($B1). */
typedef struct BattleMarks {
    bool out_of_turn;                   /* bit 0: an answer or a forced act, not somebody's turn */
    bool no_running;                    /* bit 1 */
    bool no_escape;                     /* bit 2: not by a spell or an item either */
    bool item_kept;                     /* bit 4: the item in use is not used up */
    bool party_began_badly;             /* bit 5 */
    bool next_act_free;                 /* bit 6: costs no magic points */
    bool monster_strikes_first;         /* bit 7: before the battle is even shown */
} BattleMarks;
extern BattleMarks battle_marks;

/* How this act differs from any other. All false when an act begins: the original has the bits the other way. */
typedef struct ActSwitches {
    bool name_shown;                    /* $B2 bit 0: its name has been announced */
    bool is_blow;                       /* bit 1: with a weapon: guards and cover may step in, and it may hit hard */
    bool spell_follows;                 /* bit 4: what comes next is the spell of the weapon that struck */
    bool aimed_before;                  /* bit 5: a strike has picked its targets already */
    bool start_shown_anew;              /* bit 6: a spell was caught, and who is aimed at has changed */
    bool drains_past_full;              /* bit 7: takes more than the drainer can still take up */
    bool hits_nobody;                   /* $B3 bit 0: the wrong buttons for a Blitz */
    bool hits_hard;                     /* bit 1: for certain */
    bool may_have_no_target;            /* bit 2: an empty aim stands, and no other target is found */
    bool raised_past_defence;           /* bit 4: strength steps count though defence does not */
    bool back_row_weakens;              /* bit 5 */
    bool in_both_hands;                 /* bit 6: one weapon in both hands: power by 1.75 */
    bool finds_the_vanished;            /* bit 7: Vanish neither wards it off nor is ended by it */
    bool hurts_by_one;                  /* the weapon is the poor copy of Excalibur: each blow of it takes one point */
    bool after_blow;                    /* this strike is a spell or the like that follows a blow, and no blow */
    bool not_cast;                      /* the caster was mute or an imp, or his magic points did not reach */
} ActSwitches;
extern ActSwitches act_switches;

/* What the display is told of. The kind is the command, or one of these. */
enum { SHOWN_NOTHING = 0x12, SHOWN_STUMBLE = 0x20, SHOWN_CHARGE = 0x23, SHOWN_THROW_FRIEND = 0x24 };
extern u8 act_shown_kind;               /* $B5 */
extern u16 act_shown_number;            /* $B6: attack, item or weapon; with SHOWN_SECOND the left hand, or a stance */
enum { SHOWN_SECOND = 0x80 };

/* How the attack's name is announced. */
typedef enum {
    ANNOUNCE_SPELL, ANNOUNCE_ITEM, ANNOUNCE_SUMMON, ANNOUNCE_UNUSED, ANNOUNCE_SWORDTECH, ANNOUNCE_COMMAND,
    ANNOUNCE_SPECIAL_ATTACK, ANNOUNCE_DESPERATION, ANNOUNCE_BLITZ,
    ANNOUNCE_NOT = 0xFF
} AnnounceKind;
extern AnnounceKind announce_kind;      /* $3412 */

extern u8 strength_steps;               /* $BC: how many times half the strength is added on top of this strike */
extern u8 strength_steps_of_act;        /* $BD: what each strike of the act begins with */
extern u16 attack_waiting;              /* $3400: attack that follows in the same act; NOTHING for none */
extern u16 attack_used;                 /* $3410: spell or skill at work; NOTHING for none */
extern u8 attack_lender;                /* $3417: battler whose level and magic it uses; NOBODY: the attacker's own */
extern u8 blow_command;                 /* $3413: command that strikes with the weapons; NO_COMMAND for none */
extern u8 act_message;                  /* $3401: message to show after the strike; NOTHING for none */
extern u16 act_mp_cost;                 /* $3A4C: magic points the act takes from the attacker */

extern s8 strikes_left;                 /* $3A70: still to come in this act; below 0 when it is over */
extern u8 monsters_seen_to_fall;        /* a set of monsters: in this act, before a further strike at others */
extern s8 strokes_left;                 /* $3405: further strokes of an attack that hits often; below 0 for none */
extern bool jump_goes_on;               /* $3A8E: a jump with several blows */
extern u8 dog_answers_for;              /* $3416: member whose dog took the blow and may answer it, or NOBODY */

extern bool targets_as_aimed;           /* $3415: the targets are those that were chosen, not to be drawn by chance */
extern bool leave_out_off_ground;       /* $341B: those off the ground cannot be aimed at */
extern bool misses_shown;               /* $341C */
extern u8 target_count;                 /* $3EC9: how many the strike is aimed at */
extern bool target_missed;              /* $3A48: something made the hit on the target in hand a miss */
extern BattlerSet targets_kept;         /* $3A30: of the attack before, for the one after it */
extern BattlerSet mimic_jump_targets;   /* $3F2A: of the jump that Mimic would repeat */

/* ==== routines for the rest of the battle ==== */

/* battler_bits.c. The bits may be battlers, statuses or elements. */
u8 BattleHighestBit(u16 bits);          /* the number of the highest bit set; 0 when none is */
u8 BattleCountBits(u16 bits);
u8 BattleSlotOfBit(BattlerSet battlers);        /* the last battler of the set, or NOBODY */
u16 BattlePickOneBit(u16 bits);         /* one of the bits by chance; 0 when there is none */
/* One of four choices by chance. allowed: a bit for each, at least one; row: of pick_weights. */
u8 BattlePickByWeights(u8 allowed, u8 row);

/* command_carry.c */
/* This part's state as a battle begins, before anything else is set up; and, with first_of_chain, what lasts from one
   battle of a chain to the next: who is morphed, the desperate attacks made, and what Mimic needs. */
void BattleCommandsClear(bool first_of_chain);
Flow BattleCarryOutCommand(u8 battler); /* from beginning to end: the act taken out of his line */
Flow BattleTakeForcedCommand(void);     /* the act at forced_action */
Flow BattleStartWait(u8 battler);       /* a battler from ready_line begins the wait before his act */
void BattleApplyNewEquipment(void);     /* hands' equipment changed in the battle's menu */

/* command_lines.c */
void BattleCommandsFromMenus(void);
u8 BattleEntryNew(void);                /* a free entry for a waiting act */
void BattleQueueGetReady(u8 battler);   /* into ready_line */
void BattleQueueTurn(u8 battler);       /* into turn_line */
/* The act at action_to_queue goes to the end of a battler's line (waiting_acts, battle_script.h). It takes along
   act_targets, or act_operands when it is an act of a script or of the battle itself, whose command reads those. Both
   are stored, and only the one the command has is ever read. Whoever queues an act sets the one it has. */
void BattleActAnswer(u8 battler);       /* to the end of his answers */
void BattleActTurn(u8 battler);         /* to the end of his turns */
void BattleActByOccasion(u8 battler);   /* the one or the other: whether his script is answering */
void BattleActNow(u8 command, u16 what); /* before anybody's turn; stores the same two */

/* item_effects.c */
void BattleItemAsAttack(u16 item, u8 user, bool thrown);        /* fills in `attack` */

/* item_spell_lists.c */
void BattleItemListBuild(void);
void BattleItemDescribe(u16 item);      /* into item_described, but for its count */
void BattleSpellListsSetUp(void);

/* member_commands.c */
void BattleMenuCommandsSetUp(u8 member);
void BattleMenuCommandsJudge(u8 member);        /* which are barred at this moment */

/* money_and_theft.c: effects of attacks, for the tables of effects */
void BattleEffectSteal(u8 target, u8 thief);
void BattleEffectThrowMoney(u8 attacker);
void BattleEffectLastDigitOfMoney(u8 attacker);

/* morph_and_jump.c */
void BattleMorphChange(u8 battler);
void BattleMorphSupplyPay(void);
void BattleJumpUp(u8 battler);

/* random_commands.c */
typedef struct CommandChoice { u8 command; u16 what; } CommandChoice;
CommandChoice BattleCommandAtRandom(u8 member); /* COMMAND_FIGHT when nothing can be drawn */
bool BattleSpellAtRandom(u8 member, u16 *spell);        /* its attack. False when he has none or is mute; 0 then */
u8 BattleBeamAtRandom(void);
u8 BattleDanceStepAtRandom(u8 member);  /* and the dance too, when he has none yet */
u8 BattleRageAttackAtRandom(u8 member); /* and the rage too */
void BattleMonsterActAtRandom(u8 monster);      /* queues it */

/* strike_loop.c */
void BattleStrikeSelf(u8 battler);      /* the loaded attack, by him on himself */
void BattleStrikeParty(u8 battler);     /* and by him on all the members, the fallen too */
enum { AIMED_AT_PARTY = 0x80 };         /* as the number of COMMAND_AIMED_SPELL */

/* ==== between this part's own files ==== */

/* command_lines.c, item_spell_lists.c: the place of each spell or lore, by its attack's number, in the members' lists;
   NOTHING for none. The espers' is SPELL_LIST_SUMMON. */
extern u8 spell_place[ATTACKS];         /* $3084 */
void BattleItemTakeInHand(u8 member, u16 item);
extern u8 dance_picked;                 /* $3A6F: the dance danced last, for one who mimics it */
extern u8 menu_choice_next;             /* $3A6A: place of menu_commands to be read next */
extern u16 last_rage;                   /* $3A93: monster a member raged as last, for one who mimics him; NO_RAGE */
extern u8 lores_known_count;            /* $3A87 */
extern u8 tools_owned;                  /* $3A9B: a bit for each of the eight */

/* The start of each command, for BattleCommandTable. BattleCommandScan is the one that waits, so it is called apart. */
void BattleCommandIdle(u8 battler);     /* command_fight.c */
void BattleCommandFight(u8 battler);
void BattleCommandCapture(u8 battler);
void BattleCommandSteal(u8 battler);
void BattleCommandBlitz(u8 battler);
void BattleCommandSwordTech(u8 battler);
void BattleCommandJump(u8 battler);
void BattleCommandPossess(u8 battler);
void BattleCommandMagic(u8 battler);    /* command_magic.c */
void BattleCommandSpell(u8 battler);
void BattleCommandSummon(u8 battler);
u16 BattleActOfEsper(u16 attack_number);        /* which of its acts an esper does this time */
void BattleCommandSlot(u8 battler);
void BattleCommandDance(u8 battler);
void BattleCommandTools(u8 battler);
void BattleCommandThrow(u8 battler);
void BattleCommandItem(u8 battler);
void BattleCommandHealth(u8 battler);
void BattleCommandShock(u8 battler);
void BattleCommandLoreWithRequest(u8 battler);
void BattleCommandSketch(u8 battler);   /* command_tricks.c */
void BattleCommandControl(u8 battler);
void BattleCommandRage(u8 battler);
void BattleCommandLeap(u8 battler);
void BattleCommandMorph(u8 battler);
void BattleCommandRevert(u8 battler);
void BattleCommandRow(u8 battler);
void BattleCommandRunic(u8 battler);
void BattleCommandDefend(u8 battler);
void BattleCommandCoinToss(u8 battler);
void BattleCommandNewFormation(u8 battler);     /* system_commands.c */
void BattleCommandShowMessage(u8 battler);
void BattleCommandShowTwo(u8 battler);
void BattleCommandScene(u8 battler);
void BattleCommandSlowDamage(u8 battler);
void BattleCommandMonstersComeGo(u8 battler);
void BattleCommandAimedSpell(u8 battler);
void BattleCommandStatusRunsOut(u8 battler);
void BattleCommandShowBattler(u8 battler);
void BattleCommandDrainHeld(u8 battler);
Flow BattleCommandScan(void);

void BattleCommandTable(u8 command, u8 battler);        /* command_carry.c: starts any of them but COMMAND_SCAN */
void BattleStartAttackBySpell(u8 battler);      /* command_tricks.c: act_shown_number as the command it belongs to */
bool BattleLoadWithCommand(u16 number);         /* command_magic.c: true when an item or tool works by itself */
void BattleRageTakeMonster(u8 member);          /* random_commands.c */

/* strike_loop.c and repeated_attacks.c */
void BattleCarryOutAttack(u8 attacker); /* the loaded attack, with every strike still to come */
void BattleBounceAttack(BattlerSet throwers, u8 attacker);
void BattleRunicCatchesSpell(u8 attacker);
void BattleWeaponSpellMayFollow(void);
void BattleTakeFollowingSpell(u8 attacker);
void BattleDoomedAttackerDies(u8 attacker);
void BattleKeepOrTakeTargets(void);

#endif
