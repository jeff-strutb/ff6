/* member_figures.c: a member's figures for the battle, worked out from his record and what he wears. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_narshe.h"
#include "data/menu_items_tables.h"

static u16 at_most(u16 value, u16 most)
{
    return value > most ? most : value;
}

/*
 * @routine C2:27A8 BattleLoadMemberRecord
 * WHAT IT DOES: Brings a member's points, states and level from his record into the battle.
 * HOW: Whom the battle itself brings has full points, but for the columns at Narshe, and none of the states that would keep him out of it. The states
 * he came with and those that things worn keep on him are to be laid on him. Who rides in armour already has Mimic
 * repeat one of its weapons.
 */
void BattleLoadMemberRecord(u8 member)
{
    enum { MOST_HP = 9999, MOST_MP = 999, STATES_MORE = 0xC0, ATTACK_OF_ARMOUR = 0x83 };
    Character *character = member_character(member);
    Fighter *fighter = &fighters[member];
    Battler *battler = &battlers[member];

    fighter->hp = character->hp;
    fighter->mp = character->mp;
    fighter->hp_most = at_most(BattleAddGearBonus(character->hp_most, character->hp_bonus), MOST_HP);
    battler->mp_most = at_most(BattleAddGearBonus(character->mp_most, character->mp_bonus), MOST_MP);
    if ((members_of_battle & battler_bit(member)) && !BattleNarsheKeepsPoints(member)) {
        fighter->hp = fighter->hp_most;
        fighter->mp = battler->mp_most;
        character->states &= (u8)~(STATE_WOUND | STATE_PETRIFY | STATE_VANISH | STATE_ZOMBIE);
    }

    if (battler->lasting_states & STATE_CONDEMNED) {
        battler_requests[member] &= (u8)~REQUEST_CONDEMNED_ENDS;
    }
    if (character->states & STATE_MAGITEK) {
        mimic.act = (CommandChoice){ COMMAND_MAGITEK, ATTACK_OF_ARMOUR };
    }
    fighter->states_to_set = battler->lasting_states
        | states_from_bytes(character->states, 0, 0, character->states_more & STATES_MORE);
    fighter->level = character->level;
}

/*
 * @routine C2:283C BattleAddGearBonus
 * @routine C2:2850 BattleGearBonusNone
 * @routine C2:2851 BattleGearBonusEighth
 * @routine C2:2852 BattleGearBonusQuarter
 * @routine C2:2853 BattleGearBonusHalf
 * WHAT IT DOES: Raises the most hit or magic points by what the things worn give.
 */
u16 BattleAddGearBonus(u16 points, MostBonus bonus)
{
    switch (bonus) {
    case MOST_PLAIN:
        break;
    case MOST_AND_QUARTER:
        return points + points / 4;
    case MOST_AND_HALF:
        return points + points / 2;
    case MOST_AND_EIGHTH:
        return points + points / 8;
    }
    return points;
}

/*
 * @routine C2:2861 BattleTurnGuardOver
 * WHAT IT DOES: Turns a figure of evasion into the share of 256 that it lets through.
 * HOW: 256 less twice the figure, at least 1 and at most 255.
 */
u8 BattleTurnGuardOver(u8 guard)
{
    int share = 256 - guard * 2;

    return share < 1 ? 1 : share > 255 ? 255 : (u8)share;
}

/* What each hand strikes with. */
static void copy_hands(u8 member)
{
    enum { WARDS_OFF = 0x0F };

    for (unsigned hand = 0; hand < HANDS; hand++) {
        fighters[member].hands[hand] = (FighterHand){
            .hit_rate = worn_weapons.hit_rate[hand], .element = worn_weapons.element[hand],
            .effect = worn.block_bytes[hand] / (WARDS_OFF + 1), .spell = worn.hand_spell[hand]
        };
        weapon_held[member][hand] = worn.items[hand];
        weapon_power[member][hand] = worn.hand_attack[hand];
        weapon_abilities[member][hand] = worn.weapon_effects[hand];
    }
}

/*
 * @routine C2:286D BattleCopyMemberFigures
 * WHAT IT DOES: Copies a member's figures, as `worn` has them, to his places in the battle.
 * HOW: Strength counts twice over. What holds for the whole party is gathered. Without the relic for it no weapon is
 * held in both hands, and with two weapons in his hands the relic for two has done its work. The moogle suit gives him
 * a moogle's pictures.
 */
void BattleCopyMemberFigures(u8 member)
{
    enum { ITEM_MOOGLE_SUIT = 0x9F, PICTURE_MOOGLE = 0x0A };
    enum { MAY_HOLD_HEAVY = 0x20, FLOATS = 0x01 };
    enum { FIRST_BLOW_LIKELIER = 0x01, NOT_SURPRISED = 0x02 };      /* effects_commands */
    Fighter *fighter = &fighters[member];
    Battler *battler = &battlers[member];

    if (worn.items[GEAR_BODY] == ITEM_MOOGLE_SUIT) {
        member_looks[member].picture = PICTURE_MOOGLE;
    }
    two_weapons_allowed[member] = (worn.effects_equipment & RELIC_TWO_WEAPONS) != 0;
    fighter->strength = (u8)at_most(worn.vigor * 2, 255);
    battler->speed = worn.speed;
    fighter->stamina = worn.stamina;
    fighter->magic = worn.magic_power;
    fighter->blows_let_through = BattleTurnGuardOver(worn.evasion);
    fighter->magic_let_through = BattleTurnGuardOver(worn.magic_evasion);
    if (worn.hands_hold & HOLDS_TWO_WEAPONS) {
        worn.effects_equipment &= (u8)~RELIC_TWO_WEAPONS;
    }
    battler->lasting_states = states_from_bytes(0, worn.states, worn.states_given & (u8)~FLOATS, 0)
        | (worn.states_given & FLOATS ? STATE_FLOAT : 0);
    run_speed[member] = worn.run_speed;
    fighter->nature = NATURE_HUMAN | (worn.effects_near_death & NATURE_UNDEAD);

    party_first_blow_likelier |= (worn.effects_commands & FIRST_BLOW_LIKELIER) != 0;
    party_not_surprised |= (worn.effects_commands & NOT_SURPRISED) != 0;
    /* The mark for jumping again is among those for commands. */
    fighter->damage_relics = (worn.effects_figures & (u8)~RELIC_JUMPS_AGAIN)
        | (worn.effects_commands & RELIC_JUMPS_AGAIN);
    fighter->skill_relics = worn.effects_magic;
    if (!(worn.effects_equipment & RELIC_WEAPON_IN_BOTH_HANDS)) {
        worn.weapon_effects[0] &= (u8)~WEAPON_IN_BOTH_HANDS;
        worn.weapon_effects[1] &= (u8)~WEAPON_IN_BOTH_HANDS;
    }
    copy_hands(member);

    fighter->defence = worn.defence;
    fighter->magic_defence = worn.magic_defence;
    fighter->open_states = states_from_bytes((u8)~worn.states_barred, (u8)~(worn.states_barred >> 8),
                                             (u8)(fighter->open_states >> 16), (u8)(fighter->open_states >> 24));
    fighter->absorbs = worn.absorbs;
    fighter->immune = worn.immune;
    fighter->weak = worn.weak;
    fighter->halves = worn.resists;
    fighter->guards[0] = worn.block_kinds[0];
    fighter->guards[1] = worn.block_kinds[1];
    relics_worn[member][0] = worn.items[GEAR_RELIC_1];
    relics_worn[member][1] = worn.items[GEAR_RELIC_2];
    fighter->fight_relics = worn.effects_equipment;
    battler->near_death_relics = worn.effects_near_death;

    battler->wearer_bit &= (u16)~WEARERS_HEAVY;
    if (worn.effects_equipment & MAY_HOLD_HEAVY) {
        battler->wearer_bit |= WEARERS_HEAVY;
    }
    BattleSetDeathAndPoisonGuards(member);
}
