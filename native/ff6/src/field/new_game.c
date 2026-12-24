/* A fresh game: what a saved game holds at its beginning, and the first event script. */
#include <string.h>

#include "data/field_frame_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_watch.h"
#include "field/story_choice.h"

/* The game as it is at the start of a new one: nobody in the records, an empty bag, no skills but the first rages, lores
   and names of techniques, nothing met and nothing done. */
void field_game_clear(void)
{
    enum { WHITE = 0x7FFF, PARTIES_LEVEL = FLOOR_UPPER };

    memset(game.characters, 0, sizeof game.characters);
    for (unsigned n = 0; n < CHARACTERS; n++) {
        game.characters[n].number = NOTHING;
        game.characters[n].esper = NOTHING;
    }
    memset(game.places, 0, sizeof game.places);
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        game.bag_items[place] = NOTHING;
    }
    game.names_japanese = JP;
    memset(game.other_names, 0, sizeof game.other_names);
    memset(game.bag_counts, 0, sizeof game.bag_counts);

    memset(game.spells, 0, sizeof game.spells);
    memset(game.espers, 0, sizeof game.espers);
    game.morph_time = 0;
    game.swordtechs = 0;
    game.blitzes = 0;
    game.dances = 0;
    memcpy(game.swordtech_names, starting_technique_names, sizeof game.swordtech_names);
    memcpy(game.lores, starting_lores, sizeof game.lores);
    memcpy(game.rages, starting_rages, sizeof game.rages);

    memset(game.battle_flags, 0, sizeof game.battle_flags);
    memset(game.formations_met, 0, sizeof game.formations_met);
    memset(game.new_formations_met, 0, sizeof game.new_formations_met);
    game.settings.window_design = 0;
    game.settings.text_colour = WHITE;
    memcpy(game.settings.window_colours[0], starting_window_colours, sizeof game.settings.window_colours[0]);
    memset(game.party_levels, PARTIES_LEVEL, sizeof game.party_levels);
    for (unsigned n = 0; n < TIMERS; n++) {
        game.timers[n].frames = 0;
        game.timers[n].script = NO_SCRIPT;
    }

    map_change.reload_wanted = false;
    field_watch_reset();
    story_choice_reset();
    field_same_map = false;
    camera_held = false;
    FieldClearEventFlags();
    ObjectResetShownFlags();
    FieldClearChestFlags();
}

/*
 * @routine C0:BD8D FieldNewGameInit
 * WHAT IT DOES: Gives the game its state at the start of a new one, and sets the opening event going.
 */
void FieldNewGameInit(void)
{
    field_game_clear();
    EventReset();
    event_start(SCRIPT_NEW_GAME);
    objects[0].movement_kept = (ObjectMovement){ .mover = MOVED_BY_PLAYER };
    object_frame_count = 0;
}
