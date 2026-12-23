/* equipment_stats.c: a character's own figures and what he wears, summed up for the battle, the field and the menu. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "data/menu_items_tables.h"

WornWeapons worn_weapons;

/* worn.hands_hold: what stands in each hand. A shield is neither. */
enum {
    HOLDS_WEAPON_SECOND = 0x02, HOLDS_WEAPON_FIRST = 0x04, HOLDS_NOTHING_SECOND = 0x08, HOLDS_NOTHING_FIRST = 0x10
};

/* The figures that may go below 0 or past 255 until everything is added. */
typedef struct Sums { int vigor, speed, stamina, magic_power, evasion, magic_evasion; } Sums;

static u8 add_capped(u8 a, u8 b)
{
    return a + b > 255 ? 255 : (u8)(a + b);
}

static u8 held_to_byte(int value)
{
    return value < 0 ? 0 : value > 255 ? 255 : (u8)value;
}

/* What a weapon has of its own, in a hand; a bare hand has the last item's record. */
static void add_weapon(const ItemRecord *item, bool bare, unsigned hand, u8 power)
{
    if (bare) {
        worn.hands_hold |= hand == 0 ? HOLDS_NOTHING_FIRST : HOLDS_NOTHING_SECOND;
    } else {
        worn.hands_hold |= hand == 0 ? HOLDS_WEAPON_FIRST : HOLDS_WEAPON_SECOND;
    }
    worn.hand_attack[hand] = add_capped(power, worn.hand_attack[hand]);
    worn.hand_spell[hand] = item->spell_by_chance ? item->spell : NOTHING;
    worn.weapon_effects[hand] = item->weapon_flags;
    worn_weapons.hit_rate[hand] = item->hit_rate;
    worn_weapons.element[hand] = item->element;
}

/* What armour and relics have. */
static void add_armour(const ItemRecord *item, u8 defence)
{
    worn.states |= item->states_kept;
    worn.resists |= item->element;
    worn.weak |= item->weak;
    worn.absorbs |= item->absorbs;
    worn.immune |= item->immune;
    worn.defence = add_capped(defence, worn.defence);
    worn.magic_defence = add_capped(item->magic_defence, worn.magic_defence);
}

/*
 * @routine C2:0F9A BattleItemAdd
 * WHAT IT DOES: Adds one thing a character wears to his sums.
 * HOW: Its attack or defence counts only 1 when he is an imp and it is not made for imps, or the other way round. Two
 * things that make magic a quarter stronger make it half as strong again.
 */
static void add_item(Sums *sums, u16 number, unsigned place, bool is_imp)
{
    const ItemRecord *item = &item_records[number];
    bool for_imps = (item->wearers & WEARERS_IMPS) != 0;
    u8 power = for_imps == is_imp ? item->power : 1;

    worn.items[place] = number;
    worn.party_effects |= item->party_effects;
    worn.states_barred |= item->states_barred;
    worn.states_given |= item->states_given;
    worn.effects_figures |= item->effects_figures;
    worn.effects_commands |= item->effects_commands;
    worn.effects_magic |= item->effects_magic;
    worn.effects_equipment |= item->effects_equipment;
    worn.effects_near_death |= item->effects_near_death;

    sums->vigor += item->vigor;
    sums->speed += item->speed;
    sums->stamina += item->stamina;
    sums->magic_power += item->magic_power;
    sums->evasion += item->evasion;
    sums->magic_evasion += item->magic_evasion;

    if (item->kind != ITEM_WEAPON) {
        add_armour(item, power);
    } else if (place < HANDS) {
        add_weapon(item, number == NOTHING, place, power);
    }

    /* The mark for a quarter comes in as the one for a half, and goes over; only what comes on top of it stays
       there. */
    if (worn.effects_figures & RELIC_MAGIC_HALF_MORE) {
        if (!(worn.effects_magic & RELIC_MAGIC_QUARTER_MORE)) {
            worn.effects_figures &= (u8)~RELIC_MAGIC_HALF_MORE;
        }
        worn.effects_magic |= RELIC_MAGIC_QUARTER_MORE;
    }

    worn.block_bytes[place] = item->block;
    for (unsigned against = 0; against < COUNT(worn.block_kinds); against++) {
        enum { WAY = 0x03, AGAINST_BLOWS = 0x04 };

        if (item->block & AGAINST_BLOWS << against) {
            worn.block_kinds[against] |= (u8)(1u << (item->block & WAY));
        }
    }
}

/*
 * @routine C2:0F7D BattlePointsRise
 * WHAT IT DOES: Which rise of the most hit or magic points the things worn give, by the three marks from `quarter` on.
 */
static MostBonus rise_of_points(u8 quarter)
{
    if (worn.effects_figures & quarter << 1) {
        return MOST_AND_HALF;
    }
    if (worn.effects_figures & quarter) {
        return MOST_AND_QUARTER;
    }
    return worn.effects_figures & quarter << 2 ? MOST_AND_EIGHTH : MOST_PLAIN;
}

/*
 * @routine C2:0F61 BattleHandsLeftBare
 * @routine C2:0F64 BattleHandFirstNone
 * @routine C2:0F67 BattleHandsAsTheyAre
 * @routine C2:0F68 BattleHandsRightBare
 * @routine C2:0F6B BattleHandSecondNone
 * @routine C2:0F6F BattleHandsBothArmed
 * @routine C2:0F74 BattleHandsNotTogether
 * WHAT IT DOES: Settles which hands strike, by what they hold, and whether a weapon can be held in both.
 * HOW: A weapon is held in both hands only when the other hand is bare. Of two bare hands the first strikes.
 */
static void settle_hands(void)
{
    bool together = true;

    switch (worn.hands_hold) {
    case HOLDS_WEAPON_SECOND:
    case HOLDS_NOTHING_SECOND:
        worn.hand_attack[0] = 0;
        together = false;
        break;
    case HOLDS_WEAPON_FIRST:
    case HOLDS_NOTHING_FIRST:
    case HOLDS_NOTHING_FIRST | HOLDS_NOTHING_SECOND:
        worn.hand_attack[1] = 0;
        together = false;
        break;
    case HOLDS_WEAPON_FIRST | HOLDS_WEAPON_SECOND:
        worn.hands_hold |= HOLDS_TWO_WEAPONS;
        together = false;
        break;
    case HOLDS_WEAPON_FIRST | HOLDS_NOTHING_SECOND:
        worn.hand_attack[1] = 0;
        break;
    case HOLDS_WEAPON_SECOND | HOLDS_NOTHING_FIRST:
        worn.hand_attack[0] = 0;
        break;
    }
    if (!together) {
        worn.weapon_effects[0] &= (u8)~WEAPON_IN_BOTH_HANDS;
        worn.weapon_effects[1] &= (u8)~WEAPON_IN_BOTH_HANDS;
    }
}

/*
 * @routine C2:0E77 BattleEquipmentSum
 * WHAT IT DOES: Works out what a character is worth with everything he wears: his strengths, attack, defence, evasion,
 * elements and what relics do. It also notes in his record which rise of his most hit and magic points they give.
 * HOW: party_effects gathers for the whole party: whoever goes through all its members clears it before.
 */
void BattleEquipmentSum(u8 record)
{
    enum { HP_QUARTER = 0x04, MP_QUARTER = 0x20, VIGOR_HALF_MORE = 0x80, BEST_RUN_FACTOR = 3 };
    Character *character = &game.characters[record];
    const CharacterStart *start = &character_starts[character->number];
    u8 party_effects = worn.party_effects;
    Sums sums = {
        .vigor = character->vigor, .speed = character->speed, .stamina = character->stamina,
        .magic_power = character->magic_power, .evasion = start->evasion, .magic_evasion = start->magic_evasion
    };

    worn = (WornStats){
        .hand_attack = { start->attack, start->attack }, .defence = start->defence,
        .magic_defence = start->magic_defence, .run_speed = (u8)(BEST_RUN_FACTOR - start->run_factor + 2),
        .hand_spell = { NOTHING, NOTHING }, .party_effects = party_effects
    };
    worn_weapons = (WornWeapons){ { 0, 0 }, { 0, 0 } };
    for (int place = GEAR_PLACES - 1; place >= 0; place--) {
        add_item(&sums, character->gear[place], (unsigned)place, (character->states & STATE_IMP) != 0);
    }
    character->hp_bonus = rise_of_points(HP_QUARTER);
    character->mp_bonus = rise_of_points(MP_QUARTER);

    worn.vigor = held_to_byte(sums.vigor);
    worn.speed = held_to_byte(sums.speed);
    worn.stamina = held_to_byte(sums.stamina);
    worn.magic_power = held_to_byte(sums.magic_power);
    worn.evasion = held_to_byte(sums.evasion);
    worn.magic_evasion = held_to_byte(sums.magic_evasion);
    settle_hands();
    if (worn.effects_magic & VIGOR_HALF_MORE) {
        worn.vigor = held_to_byte(worn.vigor + worn.vigor / 2);
    }
}
