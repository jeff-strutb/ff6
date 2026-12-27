/* story_choice.c: a saved game that was won can go on with its own party or with a chapter of Kefka's story
 * (tools/convert/story_choice.py).
 *
 * The script of the choice asks here whether there is one. If so the game is as at the start of a new one from then on,
 * and what is played leaves no trace in the saved game, which is read again if the player goes on with that.
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/story_choice.h"
#include "menu/menu.h"
#include "system/chapters.h"
#include "system/language.h"

static u32 defeat_script;               /* begins when the party has fallen; NO_SCRIPT: the saved game comes back */
static u8 lead_pictures, lead_palette;  /* of who leads the party in the saved game */

void story_choice_reset(void)
{
    defeat_script = NO_SCRIPT;
}

bool field_defeat_script_start(void)
{
    if (defeat_script == NO_SCRIPT) {
        return false;
    }
    event_start(defeat_script);
    return true;
}

/* Event command 0x6E: jumps if the game saved or loaded last was won, and clears the one in play. The chapters are
   written in English only. */
EventTurn EventStoryChoice(const u8 *operand)
{
    enum { BONUS_FLAG_GAME_WON = 0x5E };
    const Game *saved = saved_game(last_saved_place);

    if (JP || saved == NULL || !bit_get(saved->bonus_flags, BONUS_FLAG_GAME_WON)) {
        return EventNextCommand(4);
    }
    lead_pictures = saved->characters[saved->leader_object].sprite;
    lead_palette = saved->character_palettes[saved->leader_object];
    field_game_clear();
    game.settings = saved->settings;
    event_place = script_place(operand);
    return EVENT_GOES_ON;
}

/* Event command 0x6F: somebody of the map looks like who leads the party in the saved game. */
EventTurn EventDressAsLead(const u8 *operand)
{
    Object *object = &objects[EventObjectOffset(operand[0])];

    object->pictures = lead_pictures;
    object->palette = lead_palette;
    return EventNextCommand(2);
}

/* Event command 0x76: the player has been through a chapter. */
EventTurn EventChapterWon(const u8 *operand)
{
    chapter_won_note(operand[0]);
    return EventNextCommand(2);
}

/* Event command 0x9E: the chapters he has been through, as event flags from the one named on. */
EventTurn EventChaptersWon(const u8 *operand)
{
    unsigned first = script_word(operand);
    u16 won = chapters_won();

    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        event_flag_set(first + chapter, won >> chapter & 1);
    }
    return EventNextCommand(3);
}

/* Event command 0x9F: the saved game once more, as when it was loaded. */
EventTurn EventSavedGameAgain(const u8 *operand)
{
    (void)operand;
    MenuDoorReload();
    menu_clock_from_save(last_saved_place);
    event_random_numbers_start();
    FieldGatherWornEffects();
    return EventNextCommand(1);
}

/* Event command 0xA5: the script that begins from now on when the party has fallen. */
EventTurn EventDefeatScript(const u8 *operand)
{
    defeat_script = script_place(operand);
    return EventNextCommand(4);
}
