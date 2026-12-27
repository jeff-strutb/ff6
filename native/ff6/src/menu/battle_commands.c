/* battle_commands.c: the battle commands on the status screen: their names, and the list from which Gogo, who imitates
   everybody, may choose. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "data/battle_commands_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

enum { POOL = CHARACTERS * COMMAND_SLOTS };
#define COMMAND_LETTERS VER(7, 6)

/* What Gogo may take, NOTHING in front for an empty slot: $7E9D89. */
static u8 commands_offered[1 + POOL];
static u8 commands_offered_count;

/*
 * @routine C3:5F25 MenuCommandColour
 * WHAT IT DOES: Picks the colour for a command's name: grey for the two that need a certain weapon when neither hand
 * holds one.
 */
static u8 MenuCommandColour(u8 command)
{
    u8 weapons = worn.weapon_effects[0] | worn.weapon_effects[1];

    if ((command == COMMAND_RUNIC && !(weapons & WEAPON_RUNIC)) ||
        (command == COMMAND_SWORDTECH && !(weapons & WEAPON_SWORDTECH))) {
        return LETTERS_3_GREY;
    }
    return LETTERS_WHITE;
}

/*
 * @routine C3:5ED7 MenuCommandNameAt
 * @routine C3:5EE6 MenuCommandName
 * @routine C3:5F06 MenuCommandNameEnd
 * @routine C3:5F0C MenuCommandNameBlank
 * WHAT IT DOES: Writes a command's name in the colour that says if it can be used, or blanks for NOTHING.
 */
static void MenuCommandNameAt(MenuPlace place, u8 command)
{
    BuiltText name = { .length = 0 };

    if (command == NOTHING) {
        MenuBuildBlanks(&name, COMMAND_LETTERS);
        MenuBuiltText(place, name.letters, LETTERS_WHITE);
        return;
    }
    MenuBuildName(&name, command_names[command], COMMAND_LETTERS);
    MenuBuiltText(place, name.letters, MenuCommandColour(command));
}

/* Lists the commands of all characters met so far, once each, that can be lent. */
static void list_commands_offered(void)
{
    bool listed[COMMANDS_OF_PLAYERS] = { false };

    listed[COMMAND_MIMIC] = true;       /* Gogo's own */
    commands_offered[0] = NOTHING;
    commands_offered_count = 1;
    for (unsigned who = 0; who < CHARACTERS; who++) {
        if (!event_flag(FLAG_ROSTER + who)) {
            continue;
        }
        for (unsigned slot = 0; slot < COMMAND_SLOTS; slot++) {
            u8 command = game.characters[who].commands[slot];

            if (command == NOTHING || listed[command]) {
                continue;
            }
            listed[command] = true;
            if (command_data[command].can_be_lent) {
                commands_offered[commands_offered_count] = command;
                commands_offered_count++;
            }
        }
    }
}

/*
 * @routine C3:5F50 MenuCommandChoicePatch
 * WHAT IT DOES: Puts a patch of nine by six window tiles beside the screen, where the list slides in, in front of the
 * words.
 */
static void MenuCommandChoicePatch(void)
{
    enum { COLUMN = 32, ROW = 6, COLUMNS = 9, ROWS = 6, WINDOW_PALETTE = 7 };
    TileMap *map = &menu_maps[LAYER_2];

    for (unsigned y = ROW; y < ROW + ROWS; y++) {
        for (unsigned x = COLUMN; x < COLUMN + COLUMNS; x++) {
            Cell *cell = map_at(map, x, y);

            cell->palette = WINDOW_PALETTE;
            cell->priority = 1;
            cell->hflip = false;
            cell->vflip = false;
        }
    }
    map_changed(map, ROW, ROWS);
}

/*
 * @routine C3:5DC1 MenuCommandChoiceDraw
 * WHAT IT DOES: Builds and draws the list of commands that Gogo may take: every command of every character the player
 * has met, once each, if it is one that can be lent, and in front of them an empty line for none.
 * HOW: It stands beside the screen until it slides in. Its window, and the one that shows its left edge on the screen,
 * are as high as the list, three tiles to two names.
 */
void MenuCommandChoiceDraw(void)
{
    enum { WINDOWS = 2 };
    const int COLUMN = VER(32, 33);
    const int ROW = VER(2, 1);
    u8 height;

    list_commands_offered();
    height = (u8)((commands_offered_count * 3 / 2 * 2 + 2) / 2);
    for (unsigned n = 0; n < WINDOWS; n++) {
        MenuBox box = menu_gear_boxes[GEAR_BOXES_COMMANDS + n];

        box.height = height;
        MenuWindow(&box);
    }
    for (unsigned n = 0; n < commands_offered_count; n++) {
        MenuCommandNameAt(MENU_PLACE(LAYER_3, COLUMN, (u8)(ROW + 2 * n)), commands_offered[n]);
    }
    MenuCommandChoicePatch();
}

/*
 * @routine C3:612C MenuCommandInSlot
 * WHAT IT DOES: Tells which command a slot of menu_member really offers: NOTHING if he cannot use it yet, another if a
 * relic changes it.
 * HOW: Magic needs a spell or an esper, Morph that it was learnt, Leap that he may leap, Dance a dance.
 */
static u8 MenuCommandInSlot(u8 slot)
{
    enum { MORPH_LEARNT_BYTE = 8, MORPH_LEARNT = 0x04, GAU_MAY_LEAP = 0x04 };
    u8 command = menu_member->commands[slot];

    if (command == COMMAND_FIGHT && menu_member->number == CHARACTER_KEFKA) {
        return NAME_KEFKAS_FIGHT;
    }
    if ((command == COMMAND_MAGIC && !MenuHasMagic()) ||
        (command == COMMAND_MORPH && !(game.battle_flags[MORPH_LEARNT_BYTE] & MORPH_LEARNT)) ||
        (command == COMMAND_LEAP && !(battle_request.flags & GAU_MAY_LEAP)) ||
        (command == COMMAND_DANCE && game.dances == 0)) {
        return NOTHING;
    }
    for (unsigned n = 0; n < COMMAND_CHANGES; n++) {
        if ((worn.effects_commands & relic_command_changes[n].effect) && relic_command_changes[n].from == command) {
            return relic_command_changes[n].to;
        }
    }
    return command;
}

/*
 * @routine C3:5EE1 MenuCommandNameOfSlot
 * WHAT IT DOES: Writes the name of the command menu_member has in one of his four slots, as his relics change it, or
 * blanks if he cannot use it.
 */
void MenuCommandNameOfSlot(MenuPlace place, u8 slot)
{
    MenuCommandNameAt(place, MenuCommandInSlot(slot));
}

/*
 * @routine C3:6102 MenuStatusCommands
 * WHAT IT DOES: Writes the names of a character's four commands on the status screen, one under the other.
 */
void MenuStatusCommands(void)
{
    enum { COLUMN = 20 };
    const int ROW = VER(14, 13);

    for (u8 slot = 0; slot < COMMAND_SLOTS; slot++) {
        MenuCommandNameOfSlot(MENU_PLACE(LAYER_3, COLUMN, (u8)(ROW + 2 * slot)), slot);
    }
}

/*
 * @routine C3:6403 MenuCommandChoiceHand
 * WHAT IT DOES: Sets up the hand for the list of commands Gogo may take, which has as many lines as there are.
 */
void MenuCommandChoiceHand(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_COMMANDS]);
    menu_hand.rows = commands_offered_count;
}

/*
 * @routine C3:640C MenuCommandChoicePlace
 * WHAT IT DOES: Finds the hand's place on the screen in the list of commands.
 */
void MenuCommandChoicePlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_COMMANDS);
}

/*
 * @routine C3:6409 MenuCommandChoiceMove
 * WHAT IT DOES: Moves the hand in the list of commands by the buttons.
 */
static void MenuCommandChoiceMove(void)
{
    MenuHandMove();
    MenuCommandChoicePlace();
}

/*
 * @routine C3:63A7 MenuStepCommandChoice
 * WHAT IT DOES: STEP_COMMAND_CHOICE: the hand is in the list of commands Gogo may take. A gives the one under the hand
 * to the chosen slot, B leaves things as they are; both let the list slide away, and the hand is on the slot it came
 * from again.
 */
void MenuStepCommandChoice(void)
{
    enum { SLIDE_FRAMES = 6, SLIDE_DOTS = -12 };

    MenuCommandChoiceMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_party[menu_chosen_number].character->commands[menu_number_kept] = commands_offered[menu_hand.number];
        MenuStatusCommands();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    menu_hands_shown &= (u8)~HAND_CHOSEN;
    menu_wait_frames = SLIDE_FRAMES;
    menu_slide_speed = SLIDE_DOTS;
    menu_step_next = STEP_STATUS;
    menu_step = STEP_SLIDE_ACROSS;
    MenuGogoHandLayout();
    menu_hand.row = menu_member_row_kept;
    MenuGogoHandPlace();
}
