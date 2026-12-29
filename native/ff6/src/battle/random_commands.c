/* random_commands.c: commands and attacks taken by chance for a battler who does not obey: rage, dance, a muddled or
   berserk one, the colosseum. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"

u16 rage_count;

enum {
    FIRST_TECHNIQUE = 0x55, FIRST_BLITZ = 0x5D, FIRST_BEAM = 0x83, FIRST_LORE = 0x8B,
    ATTACK_BLOW = 0xEE,                 /* the plain blow */
    FIRST_TOOL = 0xA3                   /* an item */
};

/*
 * @routine C2:0534 BattleSpellListPick
 * WHAT IT DOES: Draws one of the entries that are filled from `first` to `last` of a member's list: `count` of them
 * are.
 */
static u8 BattleSpellListPick(u8 member, u8 first, u8 last, u8 count)
{
    u8 skip = BattleRandomBelow(count);

    for (int entry = last; entry >= first; entry--) {
        u8 spell = member_spell_lists[member][entry].spell;

        if (spell != NOTHING) {
            if (skip == 0) {
                return spell;
            }
            skip--;
        }
    }
    return 0;
}

/*
 * @routine C2:04F6 BattleLoreAtRandom
 * WHAT IT DOES: Draws one of the lores that are known. False when there is none, or the member is mute.
 */
static bool BattleLoreAtRandom(u8 member, u16 *lore)
{
    if ((fighters[member].states & STATE_MUTE) || lores_known_count == 0) {
        return false;
    }
    *lore = FIRST_LORE + BattleSpellListPick(member, SPELL_LIST_LORES, SPELL_LIST_ENTRIES - 1, lores_known_count);
    return true;
}

/*
 * @routine C2:051A BattleSpellAtRandom
 * WHAT IT DOES: Draws one of the spells a member knows.
 */
bool BattleSpellAtRandom(u8 member, u16 *spell)
{
    *spell = 0;
    if ((fighters[member].states & STATE_MUTE) || member_spells_known[member] == 0) {
        return false;
    }
    *spell = attack_of_spell(BattleSpellListPick(member, SPELL_LIST_SPELLS, SPELL_LIST_LORES - 1,
                                                 member_spells_known[member]));
    return true;
}

/*
 * @routine C2:0557 BattleMorphAtRandom
 * WHAT IT DOES: Morph can be drawn only with some of its time saved up.
 */
static bool BattleMorphAtRandom(void)
{
    enum { LEAST_MORPH_TIME = 16 };

    return game.morph_time >= LEAST_MORPH_TIME;
}

/*
 * @routine C2:0560 BattleSwordTechAtRandom
 * WHAT IT DOES: Draws one of the sword techniques that are known. False without a weapon for them.
 */
static bool BattleSwordTechAtRandom(u8 member, u16 *technique)
{
    if (!((weapon_abilities[member][0] | weapon_abilities[member][1]) & WEAPON_SWORDTECH)) {
        return false;
    }
    *technique = FIRST_TECHNIQUE + BattleRandomBelow(swordtechs_known);
    return true;
}

/*
 * @routine C2:0575 BattleBlitzAtRandom
 * WHAT IT DOES: Draws one of the Blitzes that are known.
 */
static u8 BattleBlitzAtRandom(void)
{
    return FIRST_BLITZ + BattleHighestBit(BattlePickOneBit(game.blitzes));
}

/*
 * @routine C2:0584 BattleBeamAtRandom
 * WHAT IT DOES: Draws one of the first three beams of Magitek armour.
 */
u8 BattleBeamAtRandom(void)
{
    return FIRST_BEAM + BattleRandomBelow(3);
}

/*
 * @routine C2:058D BattleToolAtRandom
 * WHAT IT DOES: Draws one of the tools the party has, as an item.
 */
static u8 BattleToolAtRandom(void)
{
    return FIRST_TOOL + BattleHighestBit(BattlePickOneBit(tools_owned));
}

/*
 * @routine C2:059C BattleDanceStepAtRandom
 * WHAT IT DOES: Draws the next step of a member's dance, and first the dance if he has none yet.
 */
u8 BattleDanceStepAtRandom(u8 member)
{
    u8 roll;
    int step = 0;

    if (dance_chosen[member] == NOTHING) {
        dance_chosen[member] = BattleHighestBit(BattlePickOneBit(game.dances));
    }
    roll = BattleRandomByte();
    for (int limit = 0; limit < DANCE_STEPS - 1; limit++) {
        if (roll < dance_step_limits[limit]) {
            step++;
        }
    }
    return dance_steps[dance_chosen[member]][step];
}

/* Draws one of the rages that are known, of which there can be 256. The list has them from its beginning. NO_RAGE when
   there is none. */
static u16 rage_draw(void)
{
    u8 place = rage_count > 0xFF ? BattleRandomByte() : BattleRandomBelow((u8)rage_count);

    return rage_list[place];
}

/*
 * @routine C2:05D1 BattleRageAttackAtRandom
 * WHAT IT DOES: Draws one of the two attacks of a member's rage, and first the rage if he has none yet. A plain blow if
 * none is known.
 */
u8 BattleRageAttackAtRandom(u8 member)
{
    if (rage_monster[member] == NO_RAGE) {
        rage_monster[member] = rage_draw();
    }
    if (rage_monster[member] == NO_RAGE) {
        return ATTACK_BLOW;
    }
    return rage_attacks[rage_monster[member]][BattleTossCoin()];
}

/*
 * @routine C2:0610 BattleRageTakeMonster
 * WHAT IT DOES: Gives a member in a rage what the monster has: its special attack, its look when it attacks, and its
 * strengths and weaknesses.
 */
void BattleRageTakeMonster(u8 member)
{
    u16 monster = rage_monster[member];

    special_attack_picture[member] = monster_attack_looks[monster];
    weapon_held[member][0] = monster_records[monster].weapon;
    weapon_held[member][1] = monster_records[monster].weapon;
    BattleLoadMonsterNature(monster, member);
}

/* What goes with a command that a member gives of himself; false when he cannot give it after all, because he knows or
   has nothing for it, for one. */
static bool attack_draw(u8 member, CommandChoice *act)
{
    switch (act->command) {
    case COMMAND_MAGIC:
    case COMMAND_X_MAGIC:
        return BattleSpellAtRandom(member, &act->what);
    case COMMAND_LORE:
        return BattleLoreAtRandom(member, &act->what);
    case COMMAND_SWORDTECH:
        return BattleSwordTechAtRandom(member, &act->what);
    case COMMAND_MORPH:
        return BattleMorphAtRandom();
    case COMMAND_BLITZ:
        act->what = BattleBlitzAtRandom();
        return game.blitzes != 0;
    case COMMAND_RAGE:
        if (rage_monster[member] == NO_RAGE && rage_count == 0) {
            return false;
        }
        act->what = BattleRageAttackAtRandom(member);
        return true;
    case COMMAND_DANCE:
        if (dance_chosen[member] == NOTHING && game.dances == 0) {
            return false;
        }
        act->what = BattleDanceStepAtRandom(member);
        return true;
    case COMMAND_MAGITEK:
        act->what = BattleBeamAtRandom();
        return true;
    case COMMAND_TOOLS:
        act->what = BattleToolAtRandom();
        return tools_owned != 0;
    default:
        return true;
    }
}

/*
 * @routine C2:0420 BattleCommandAtRandom
 * WHAT IT DOES: Draws a command for a member who acts by himself, from his own four and Fight, with what goes with it.
 * HOW: Only some commands can be drawn at all. A berserk member has fewer of them; one who is muddled or charmed, or
 * fights in the colosseum, has them all unless he is berserk too.
 */
CommandChoice BattleCommandAtRandom(u8 member)
{
    CommandChoice drawn[MENU_COMMANDS + 1] = { { COMMAND_FIGHT, 0 } };
    u8 count = 1;
    States states = fighters[member].states;
    bool all = !(states & STATE_BERSERK)
        && ((states & STATE_MUDDLE) || fighters[member].ties.charmed_by != NOBODY || colosseum_match
            || BattleIsJudgment());

    for (int place = MENU_COMMANDS - 1; place >= 0; place--) {
        CommandChoice act = { member_commands[member][place].command, 0 };

        if (act.command == NO_COMMAND || !bit_get(commands_at_random, act.command)
            || !(all || bit_get(commands_when_berserk, act.command))) {
            continue;
        }
        if (attack_draw(member, &act)) {
            drawn[count++] = act;
        }
    }
    return drawn[BattleRandomBelow(count)];
}

/*
 * @routine C2:0634 BattleMonsterActAtRandom
 * WHAT IT DOES: Puts an attack by chance in line for a monster that is muddled, berserk or charmed, or that fights in
 * the colosseum. A berserk one strikes a plain blow, and so does one that has no attack for this.
 * HOW: One of its four places is drawn, and from there down, and round again, the first that has an attack is taken.
 */
void BattleMonsterActAtRandom(u8 monster)
{
    enum { PLACES = 4 };
    const u8 *attacks = control_attacks[battlers[monster].monster_number];
    u8 place = BattleRandomByte() % PLACES;
    u8 number = NOTHING;

    for (int i = 0; i < PLACES && number == NOTHING; i++) {
        number = attacks[(place + PLACES - i) % PLACES];
    }
    if (number == NOTHING || (fighters[monster].states & STATE_BERSERK)) {
        number = ATTACK_BLOW;
    }
    BattleActionWaitAndTargets((CommandChoice){ BattleCommandOfAttack(number), number }, monster);
    BattleActTurn(monster);
}
