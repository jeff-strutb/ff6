/* party_step_effects.c: what every step of the party does by itself: poison, healing, flags and the step count. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_objects.h"

enum {
    STATE_POISON = 0x04,
    STATES_NO_HEALING = 0xC2,           /* wounded, petrified, or a zombie */
    ITEM_HEALING_RELIC = 0xE5
};

static void heal(Character *who)
{
    u16 most = FieldFindMostHitPoints(who);
    u16 hp = (u16)(who->hp + who->stamina / 4);

    who->hp = hp < most ? hp : most;
}

/* Poison takes a thirty second part of the most hit points, but never the last one, and the screen flashes. Who has
   none left is not touched. */
static void poison(Character *who)
{
    u16 loss = FieldFindMostHitPoints(who) / 32;

    map_change.mosaic_speed = 0x0F;
    mosaic_left = 0x0F00;
    who->hp = who->hp > loss ? (u16)(who->hp - loss) : 1;
}

/*
 * @routine C0:4A3F FieldStepPoisonAndHeal
 * WHAT IT DOES: The hit points a step costs or gives to the members of the party that walks: who wears the healing
 * relic gains a quarter of his stamina, who is poisoned loses some.
 */
void FieldStepPoisonAndHeal(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        Character *who = &game.characters[n];

        if (!game.places[n].present || game.places[n].party != game.party) {
            continue;
        }
        if (!(who->states & STATES_NO_HEALING)
            && (who->gear[GEAR_RELIC_1] == ITEM_HEALING_RELIC || who->gear[GEAR_RELIC_2] == ITEM_HEALING_RELIC)) {
            heal(who);
        }
        if ((who->states & STATE_POISON) && who->hp != 0) {
            poison(who);
        }
    }
}

/*
 * @routine C0:4AEC FieldStepClearPartyFlags
 * WHAT IT DOES: Clears the four event flags that belong to the party that walks.
 */
void FieldStepClearPartyFlags(void)
{
    enum { FLAG_PARTY_FIRST = 0x2C4, FLAGS_A_PARTY = 4, PARTIES = 3 };

    if (game.party < 1 || game.party > PARTIES) {
        return;
    }
    for (unsigned i = 0; i < FLAGS_A_PARTY; i++) {
        event_flag_set(FLAG_PARTY_FIRST + (game.party - 1u) * FLAGS_A_PARTY + i, false);
    }
}

/*
 * @routine C0:4B60 FieldStepCount
 * WHAT IT DOES: Counts a step.
 */
void FieldStepCount(void)
{
    enum { MOST_STEPS = 9999999 };

    if (game.steps != MOST_STEPS) {
        game.steps++;
    }
}
