/* language.c: the game's language, and changing it (language.h). */
#include <string.h>

#include "btlgfx/btlgfx_menus.h"
#include "cutscene/cutscene.h"
#include "data/data.h"
#include "data/field_frame_tables.h"
#include "data/field_objects_tables.h"
#include "field/field.h"
#include "field/field_frame.h"
#include "menu/menu_core.h"
#include "system/language.h"
#include "system/settings.h"
#include "system/system.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

bool language_japanese;
static bool own_frame;                  /* a frame of the game itself is under way, none ahead of it */

void language_start(void)
{
    language_japanese = settings_japanese();
    data_load(language_japanese);
}

bool language_waits(void)
{
    return language_japanese != settings_japanese();
}

bool language_may_change(void)
{
    return own_frame && language_waits();
}

bool language_show(bool japanese)
{
    bool before = language_japanese;

    if (japanese != before) {
        language_japanese = japanese;
        data_language(japanese);
    }
    return before;
}

/* The lists are not as wide in both languages, so where a cursor stood in them means nothing in the other. */
void language_change(void)
{
    language_show(settings_japanese());
    language_names_fit(&game);
    MenuForgetCursors();
    BattleGfxForgetCursors();
    MenuPadsSetup();
}

static bool on_the_world(const FrameWork *work)
{
    return work->run == WorldWalkVblank || work->run == WorldVehicleVblank || work->run == WorldPlainVblank
        || work->run == WorldPictureVblank;
}

/* The menus and the battle see to it themselves, where they can (menu/menu_run.c, btlgfx/battle_language.c). */
void language_update(void)
{
    const FrameWork *work = system_frame_work_now();

    own_frame = true;
    if (!language_waits()) {
        return;
    }
    if (work == NULL) {
        if (cutscene_title_shows) {
            language_change();
            system_restart();
        }
    } else if (work->run == FieldVblank) {
        language_change();
        FieldLanguageChanged();
    } else if (on_the_world(work)) {
        language_change();
    }
}

void language_update_ends(void)
{
    own_frame = false;
}

/* ---- names ---- */

static bool is_unset(const u8 name[NAME_LETTERS])
{
    return name[0] == 0 || name[0] == NOTHING;
}

/* The number of the game's own name that a character has; if the player has named him, of the one he had before. */
static u8 own_name(const Character *character, bool japanese)
{
    const u8 (*names)[NAME_LETTERS] = data_section_of(japanese, "character_names", NAME_LETTERS, CHARACTER_NAMES);
    u8 number = character->number;

    if (number < CHARACTER_NAMES && memcmp(names[number], character->name, NAME_LETTERS) == 0) {
        return number;
    }
    for (u8 n = 0; n < CHARACTER_NAMES; n++) {
        if (memcmp(names[n], character->name, NAME_LETTERS) == 0) {
            return n;
        }
    }
    return number;
}

static void exchange_names(Game *of, u8 n)
{
    Character *character = &of->characters[n];
    u8 *other = of->other_names[n], before[NAME_LETTERS];
    u8 own = own_name(character, of->names_japanese);

    memcpy(before, character->name, NAME_LETTERS);
    if (!is_unset(other)) {
        memcpy(character->name, other, NAME_LETTERS);
    } else if (own < CHARACTER_NAMES) {
        memcpy(character->name, character_names[own], NAME_LETTERS);
    }
    memcpy(other, before, NAME_LETTERS);
}

/* The names of the sword techniques are Japanese in either language, for only there are they seen. A game saved before
   both were in one has none. */
void language_names_fit(Game *of)
{
    if (of->swordtech_names[0][0] == 0) {
        memcpy(of->swordtech_names, starting_technique_names, sizeof of->swordtech_names);
    }
    if (of->names_japanese == language_japanese) {
        return;
    }
    for (u8 n = 0; n < CHARACTERS; n++) {
        if (of->characters[n].number != NOTHING) {
            exchange_names(of, n);
        }
    }
    of->names_japanese = language_japanese;
}

void language_name_given(Game *of, u8 character)
{
    memset(of->other_names[character], 0, NAME_LETTERS);
}
