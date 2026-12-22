/* character_places.c: the characters' maps, tiles and palettes, kept in the saved game while the party is elsewhere. */
#include "field/field_objects.h"

/*
 * @routine C0:6E88 ObjectSavePlaces
 * WHAT IT DOES: Notes on which map and tile each character is.
 */
void ObjectSavePlaces(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        const Object *object = &objects[n];

        game.character_maps[n] = object->map;
        game.character_tiles[n] = (MapPlace){ (u8)(object->x >> 12), (u8)(object->y >> 12) };
    }
}

/*
 * @routine C0:6EBF ObjectRestoreMaps
 * WHAT IT DOES: Gives each character the map noted for him.
 */
void ObjectRestoreMaps(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        objects[n].map = game.character_maps[n];
    }
}

/*
 * @routine C0:6EDA ObjectRestorePlaces
 * WHAT IT DOES: Puts each character on the tile noted for him, drawn at least with the usual priority.
 */
void ObjectRestorePlaces(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        Object *object = &objects[n];

        object_put(object, game.character_tiles[n]);
        object->upper_priority |= PRIORITY_BEHIND;      /* one that is in front stays there */
        object->lower_priority |= PRIORITY_BEHIND;
    }
}

/*
 * @routine C0:6F21 ObjectSavePalettes
 * WHAT IT DOES: Notes the palette of each character.
 */
void ObjectSavePalettes(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        game.character_palettes[n] = objects[n].palette;
    }
}

/*
 * @routine C0:6F3D ObjectRestorePalettes
 * WHAT IT DOES: Gives each character the palette noted for him.
 */
void ObjectRestorePalettes(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        objects[n].palette = game.character_palettes[n];
    }
}
