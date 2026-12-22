/* portrait_tiles.c: the menu's own sprites and the portraits on their way into the sprites' tiles. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

enum { PORTRAIT_TILE_COUNT = 25, STATE_IMP = 0x20 };

/* Whose portrait a character has: the imp's, or his own. Character 1 keeps his own whatever clothes he wears. */
u8 menu_portrait_of(const Character *character)
{
    enum { ALWAYS_HIMSELF = 1 };

    if (character->states & STATE_IMP) {
        return portrait_of_looks[PORTRAIT_IMP];
    }
    return portrait_of_looks[character->number == ALWAYS_HIMSELF ? ALWAYS_HIMSELF : character->sprite];
}

/*
 * @routine C3:7000 MenuSendPortrait
 * WHAT IT DOES: Puts a portrait into the tiles of one member's place.
 */
void MenuSendPortrait(u8 place, u8 portrait)
{
    tiles_write(&menu_sprites, SPRITES_PORTRAITS + place * SPRITES_PORTRAIT_STEP, portraits[portrait],
                PORTRAIT_TILE_COUNT);
}

/*
 * @routine C3:6E67 MenuSendSpriteTiles
 * WHAT IT DOES: Loads the tiles of the menu's own sprites.
 */
void MenuSendSpriteTiles(void)
{
    tiles_write(&menu_sprites, SPRITES_MARKS, menu_sprite_tiles, MENU_SPRITE_TILES);
}

/*
 * @routine C3:6EBF MenuAskMemberPortrait
 * WHAT IT DOES: Loads one party member's portrait. Nothing happens for a place with nobody in it.
 */
void MenuAskMemberPortrait(u8 member)
{
    if (menu_party[member].character != NULL) {
        MenuSendPortrait(member, menu_portrait_of(menu_party[member].character));
    }
}

/*
 * @routine C3:6E82 MenuSendPortraits
 * WHAT IT DOES: Loads the portraits of all four party members.
 */
void MenuSendPortraits(void)
{
    for (u8 member = 0; member < MENU_MEMBERS; member++) {
        MenuAskMemberPortrait(member);
    }
}

/*
 * @routine C3:7C2F MenuGroupAskPortrait
 * @routine C3:7C6E MenuPortraitAskCharacter
 * @routine C3:7CA4 MenuPortraitAskEmpty
 * @routine C3:7010 MenuClearEmptyPortrait
 * WHAT IT DOES: When groups are formed: loads the portrait of a character, or an empty one for NOTHING, in the first
 * member's place.
 */
void MenuGroupAskPortrait(u8 character)
{
    if (character == NOTHING) {
        tiles_clear(&menu_sprites, SPRITES_PORTRAITS, PORTRAIT_TILE_COUNT);
    } else {
        MenuSendPortrait(0, menu_portrait_of(&game.characters[character]));
    }
}

/*
 * @routine C3:7CAE MenuGroupPortraitColours
 * @routine C3:7CD6 MenuPortraitColours
 * WHAT IT DOES: When groups are formed: takes the colours of a character's portrait; character 0's for NOTHING.
 */
void MenuGroupPortraitColours(u8 character)
{
    const Character *whose = &game.characters[character == NOTHING ? 0 : character];

    MenuPaletteCopy(&picture.colours[COLOURS_PORTRAITS], portrait_palettes[menu_portrait_of(whose)]);
}

/*
 * @routine C3:6C09 MenuPartyPortraitColours
 * WHAT IT DOES: Takes the colours for the portraits of all four party members.
 */
void MenuPartyPortraitColours(void)
{
    enum { COLOURS = 16 };

    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        if (menu_party[member].character != NULL) {
            MenuPaletteCopy(&picture.colours[COLOURS_PORTRAITS + member * COLOURS],
                            portrait_palettes[menu_portrait_of(menu_party[member].character)]);
        }
    }
}
