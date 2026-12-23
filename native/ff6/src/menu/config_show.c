/* The settings as they are now: each choice drawn with the chosen one lit. */
#include "input/controls.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* The two texts of a setting, one behind the other in the set: the chosen one white, the other grey. */
static void show_choice(unsigned first, bool second_chosen)
{
    MenuTextHere(&party_texts, first, second_chosen ? LETTERS_1_GREY : LETTERS_WHITE);
    MenuTextHere(&party_texts, first + 1, second_chosen ? LETTERS_WHITE : LETTERS_1_GREY);
}

/* The same for one that is about buttons or controllers: without any to speak of both are grey. */
static void show_controls_choice(unsigned first, bool second_chosen)
{
    if (controls_can_change(0)) {
        show_choice(first, second_chosen);
    } else {
        MenuTextHere(&party_texts, first, LETTERS_1_GREY);
        MenuTextHere(&party_texts, first + 1, LETTERS_1_GREY);
    }
}

/* A row of numbers from 1 on in grey, and the chosen one over them in white. The setting counts from 0. */
static void show_number(unsigned numbers, u8 row, u8 chosen)
{
    enum { FIRST_COLUMN = 14, COLUMNS_APART = 2 };

    MenuTextHere(&party_texts, numbers, LETTERS_1_GREY);
    MenuNumber(MENU_PLACE(LAYER_1, (u8)(FIRST_COLUMN + COLUMNS_APART * chosen), row), chosen + 1u, 1, LETTERS_WHITE);
}

/*
 * @routine C3:3B8C MenuConfigShowBattleMode
 * @routine C3:3BA5 MenuConfigTextActive
 * @routine C3:3BAE MenuConfigTextWait
 * WHAT IT DOES: Draws the battle mode, Active or Wait.
 */
void MenuConfigShowBattleMode(void)
{
    show_choice(PARTY_TEXT_ACTIVE, game.settings.wait_mode);
}

/*
 * @routine C3:3BB7 MenuConfigShowBattleSpeed
 * WHAT IT DOES: Draws the battle speeds 1 to 6.
 */
void MenuConfigShowBattleSpeed(void)
{
    show_number(PARTY_TEXT_BATTLE_SPEEDS, 7, game.settings.battle_speed);
}

/*
 * @routine C3:3BF2 MenuConfigShowMessageSpeed
 * WHAT IT DOES: Draws the message speeds 1 to 6.
 */
void MenuConfigShowMessageSpeed(void)
{
    show_number(PARTY_TEXT_MESSAGE_SPEEDS, 9, game.settings.message_speed);
}

/*
 * @routine C3:3C33 MenuConfigShowCommandSet
 * @routine C3:3C4A MenuConfigTextShort
 * @routine C3:3C53 MenuConfigTextWindow
 * WHAT IT DOES: Draws the kind of command menu, Window or Short.
 */
void MenuConfigShowCommandSet(void)
{
    show_choice(PARTY_TEXT_COMMANDS_WINDOW, game.settings.short_commands);
}

/*
 * @routine C3:3C5C MenuConfigShowGauge
 * @routine C3:3C73 MenuConfigTextGaugeOn
 * @routine C3:3C7C MenuConfigTextGaugeOff
 * WHAT IT DOES: Draws the battle gauge's setting, On or Off.
 */
void MenuConfigShowGauge(void)
{
    show_choice(PARTY_TEXT_GAUGE_ON, game.settings.gauges_off);
}

/*
 * @routine C3:3C85 MenuConfigShowSound
 * @routine C3:3C9E MenuConfigTextStereo
 * @routine C3:3CA7 MenuConfigTextMono
 * WHAT IT DOES: Draws the sound setting, Stereo or Mono.
 */
void MenuConfigShowSound(void)
{
    show_choice(PARTY_TEXT_STEREO, game.settings.mono);
}

/*
 * @routine C3:3CB0 MenuConfigShowCursor
 * @routine C3:3CC9 MenuConfigTextCursorReset
 * @routine C3:3CD2 MenuConfigTextCursorMemory
 * WHAT IT DOES: Draws the cursor setting, Reset or Memory.
 */
void MenuConfigShowCursor(void)
{
    show_choice(PARTY_TEXT_CURSOR_RESET, game.settings.cursor_memory);
}

/*
 * @routine C3:3CDB MenuConfigShowReequip
 * @routine C3:3CF4 MenuConfigTextReequipOptimum
 * @routine C3:3CFD MenuConfigTextReequipNone
 * @routine_jp C3:3DC8 MenuConfigTextReequipBest
 * @routine_jp C3:3DD1 MenuConfigTextReequipEmpty
 * WHAT IT DOES: Draws what becomes of equipment after a change of relics, Optimum or Empty.
 */
void MenuConfigShowReequip(void)
{
    show_choice(PARTY_TEXT_REEQUIP_OPTIMUM, game.settings.relics_leave_empty);
}

/*
 * @routine_jp C3:3DDA MenuConfigShowButtons
 * WHAT IT DOES: Draws whether the usual buttons or the player's own are in force, and puts that layout in force.
 */
void MenuConfigShowButtons(void)
{
    if (game.settings.own_buttons) {
        MenuPadsOwnLayout();
    } else {
        MenuPadsUsualLayout();
    }
    show_controls_choice(PARTY_TEXT_BUTTONS_USUAL, game.settings.own_buttons);
}

/*
 * @routine C3:3D06 MenuConfigShowPads
 * @routine C3:3D1D MenuConfigTextPadSingle
 * @routine C3:3D26 MenuConfigTextPadMultiple
 * WHAT IT DOES: Draws the controller setting, Single or Multiple.
 */
void MenuConfigShowPads(void)
{
    show_controls_choice(PARTY_TEXT_PADS_SINGLE, game.settings.two_pads);
}

/*
 * @routine C3:3FFD MenuConfigShowMagicOrder
 * @routine C3:4058 MenuConfigMagicKindFirst
 * @routine C3:4059 MenuConfigMagicKind
 * WHAT IT DOES: Draws the orders 1 to 6 of the magic list, and under them the names of the three kinds, healing, attack
 * and effect, in the order the chosen one gives.
 */
void MenuConfigShowMagicOrder(void)
{
    enum { NUMBERS_ROW = 37, KINDS_COLUMN = 16, ROWS_APART = 2 };
    const int KINDS_ROW = VER(39, 38);
    const u8 *order = config_magic_orders[game.settings.magic_order];

    show_number(PARTY_TEXT_MAGIC_ORDERS, NUMBERS_ROW, game.settings.magic_order);
    for (u8 line = 0; line < MAGIC_KINDS; line++) {
        MenuBuiltText(MENU_PLACE(LAYER_1, KINDS_COLUMN, (u8)(KINDS_ROW + ROWS_APART * line)),
                      magic_kind_names[order[line]], LETTERS_WHITE);
    }
}

/*
 * @routine C3:40EA MenuConfigShowDesign
 * WHAT IT DOES: Draws the window designs 1 to 8.
 */
void MenuConfigShowDesign(void)
{
    show_number(PARTY_TEXT_DESIGNS, 45, game.settings.window_design);
}

/*
 * @routine C3:4133 MenuConfigShowColourChoice
 * @routine C3:417F MenuConfigTextFont
 * @routine C3:4186 MenuConfigTextWindowColour
 * WHAT IT DOES: Draws which colour the bars change: the letters' own, or one of the window's seven, over which an arrow
 * then stands.
 */
void MenuConfigShowColourChoice(void)
{
    enum { COLUMN_BEFORE = 21, ROW = 50, LETTER_ARROW = 0xD4, LETTERS_WINDOW = 7 };
    static const u8 arrow[] = { LETTER_ARROW, 0 };
    u8 chosen = game.settings.colour_changed;

    MenuTextHere(&party_texts, PARTY_TEXT_WINDOW_COLOURS, LETTERS_WINDOW);
    MenuTextHere(&party_texts, PARTY_TEXT_NO_ARROWS, LETTERS_WINDOW);
    if (chosen != 0) {
        MenuText(MENU_PLACE(LAYER_1, (u8)(COLUMN_BEFORE + chosen), ROW), arrow, LETTERS_WHITE);
    }
    show_choice(PARTY_TEXT_COLOUR_FONT, chosen != 0);
}
