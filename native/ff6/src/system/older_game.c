/* older_game.c: a game from an earlier build's file (older_game.h). */
#include <string.h>

#include "system/older_game.h"

static Character character_of_old(const OldCharacter *old)
{
    Character now = {
        .number = old->number, .sprite = old->sprite, .level = old->level, .hp = old->hp, .hp_most = old->hp_most,
        .hp_bonus = old->hp_bonus, .mp = old->mp, .mp_most = old->mp_most, .mp_bonus = old->mp_bonus,
        .experience = old->experience, .states = old->states, .states_more = old->states_more, .vigor = old->vigor,
        .speed = old->speed, .stamina = old->stamina, .magic_power = old->magic_power, .esper = old->esper
    };

    memcpy(now.name, old->name, sizeof now.name);
    memcpy(now.commands, old->commands, sizeof now.commands);
    for (unsigned place = 0; place < GEAR_PLACES; place++) {
        now.gear[place] = old->gear[place];
    }
    return now;
}

bool older_game(Game *of, size_t size)
{
    OldGame old = { 0 };

    if (size == THIRD_GAME_BYTES) {
        memset(of->new_formations_met, 0, sizeof *of - offsetof(Game, new_formations_met));
        return true;
    }
    if (size != FIRST_GAME_BYTES && size != SECOND_GAME_BYTES) {
        return false;
    }
    memcpy(&old, of, size);
    memset(of, 0, sizeof *of);
    for (unsigned n = 0; n < CHARACTERS; n++) {
        of->characters[n] = character_of_old(&old.characters[n]);
    }
    memcpy(of->places, old.places, sizeof of->places);
    of->money = old.money;
    of->hours = old.hours;
    of->minutes = old.minutes;
    of->seconds = old.seconds;
    of->frames = old.frames;
    of->steps = old.steps;
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        of->bag_items[place] = old.bag_items[place];
    }
    memcpy(of->bag_counts, old.bag_counts, sizeof of->bag_counts);
    memcpy(of->espers, old.espers, sizeof of->espers);
    of->party = old.party;
    for (unsigned user = 0; user < MAGIC_USERS; user++) {
        memcpy(of->spells[user], old.spells[user], sizeof old.spells[user]);
    }
    memcpy(&of->morph_time, old.behind, sizeof old.behind);
    return true;
}
