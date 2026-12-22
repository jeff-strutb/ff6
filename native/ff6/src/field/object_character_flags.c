/* object_character_flags.c: whether each character is there and shown, and his party: the objects' and the saved
   game's. */
#include "field/field_objects.h"

/*
 * @routine C0:7077 ObjectLoadCharacterFlags
 * WHAT IT DOES: Gives the characters' objects what the saved game has of them.
 */
void ObjectLoadCharacterFlags(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        objects[n].state = game.places[n];
    }
}

/*
 * @routine C0:7091 ObjectSaveCharacterFlags
 * WHAT IT DOES: Puts it back into the saved game, but for the place in the party, which is the saved game's own.
 */
void ObjectSaveCharacterFlags(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        u8 slot = game.places[n].slot;

        game.places[n] = objects[n].state;
        game.places[n].slot = slot;
    }
}
