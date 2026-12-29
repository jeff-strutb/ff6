/* kefka_judgment_party.c: the heroes on the maps of Kefka's last chapter (tools/convert/kefka_judgment.py). */
#include "battle/kefka_judgment.h"
#include "field/field_objects.h"
#include "field/kefka_events.h"

/* Those of the parties that are asked for are made, and stand in them. 0: all three, as at the top of the tower. 1 to 3:
   that one alone, in the place of the first. The script then says which party it moves (0x46, 0x45, 0x47). Everybody
   else has been taken away before (story_choice.nobody). */
void JudgmentPartyComes(unsigned which)
{
    enum { HEROES = 14 };

    for (u8 n = 0; n < HEROES; n++) {
        Object *object = &objects[n];
        u8 slot = 0, party = judgment_party_of(n, which, &slot);

        if (which == 0) {               /* the original's scene asks for them */
            event_flag_set(FLAG_ROSTER + n, party != 0);
            event_flag_set(FLAG_ROSTER_LEVEL + n, party != 0);
        }
        if (party == 0) {
            continue;
        }
        object->pictures = game.characters[n].sprite;
        object->palette = game.character_palettes[n];
        if (!object->state.present) {
            object->state.present = true;
            ObjectTakeSlot(object);
        }
        object->state.shown = false;
        object->state.party = party;
        object->state.slot = slot;
        object->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
        game.places[n] = object->state;
    }
}
