/* Changing a setting with left and right. */
#include "input/controls.h"
#include "menu/menu_core.h"
#include "menu/menu_party.h"
#include "sound/sound.h"

/* The value a finger has chosen; NONE: left or right was pressed. */
enum { NONE = 0xFF };
static u8 touched = NONE;

/* Right sets a setting to its second choice, left to its first. */
static bool right_pressed(void)
{
    if (touched != NONE) {
        return touched != 0;
    }
    return (buttons.repeating & BUTTON_RIGHT) != 0;
}

/* One up or down for a number between 0 and `last`; false if it is at its end. */
static bool step_number(u8 *number, u8 last)
{
    if (touched != NONE) {
        *number = touched;
        return true;
    }
    if (right_pressed()) {
        if (*number == last) {
            return false;
        }
        (*number)++;
    } else {
        if (*number == 0) {
            return false;
        }
        (*number)--;
    }
    return true;
}

/*
 * @routine C3:3D61 MenuConfigChangeBattleMode
 * WHAT IT DOES: Battle mode: left for Active, right for Wait.
 */
static void change_battle_mode(void)
{
    MenuSoundHand();
    game.settings.wait_mode = right_pressed();
    MenuConfigShowBattleMode();
}

/*
 * @routine C3:3D7A MenuConfigChangeBattleSpeed
 * WHAT IT DOES: Battle speed: one down or up, shown as 1 to 6. At either end nothing is drawn.
 */
static void change_battle_speed(void)
{
    MenuSoundHand();
    if (step_number(&game.settings.battle_speed, 5)) {
        MenuConfigShowBattleSpeed();
    }
}

/*
 * @routine C3:3DAB MenuConfigChangeMessageSpeed
 * WHAT IT DOES: Message speed: one down or up, shown as 1 to 6.
 */
static void change_message_speed(void)
{
    MenuSoundHand();
    if (step_number(&game.settings.message_speed, 5)) {
        MenuConfigShowMessageSpeed();
    }
}

/*
 * @routine C3:3DE8 MenuConfigChangeCommandSet
 * WHAT IT DOES: Command menu: left for Window, right for Short.
 */
static void change_command_set(void)
{
    MenuSoundHand();
    game.settings.short_commands = right_pressed();
    MenuConfigShowCommandSet();
}

/*
 * @routine C3:3E01 MenuConfigChangeGauge
 * WHAT IT DOES: Battle gauge: left for On, right for Off.
 */
static void change_gauge(void)
{
    MenuSoundHand();
    game.settings.gauges_off = right_pressed();
    MenuConfigShowGauge();
}

/*
 * @routine C3:3E3F MenuSoundStereoOrMono
 * WHAT IT DOES: Tells the sound program to play in stereo or in mono.
 */
void MenuSoundStereoOrMono(bool mono)
{
    enum { SOUND_OUTPUT = 0xF3, OUTPUT_STEREO = 0x00, OUTPUT_MONO = 0xFF };

    SoundRequest(SOUND_OUTPUT, mono ? OUTPUT_MONO : OUTPUT_STEREO, 0, 0);
}

/*
 * @routine C3:3E1A MenuConfigChangeSound
 * WHAT IT DOES: Sound: left for Stereo, right for Mono. The hand's sound comes after the change.
 */
static void change_sound(void)
{
    game.settings.mono = right_pressed();
    MenuSoundStereoOrMono(game.settings.mono);
    MenuSoundHand();
    MenuConfigShowSound();
}

/*
 * @routine C3:3E4E MenuConfigChangeCursor
 * WHAT IT DOES: Cursor: left for Reset, right for Memory. Either way the remembered places are put back to their
 * beginning.
 */
static void change_cursor(void)
{
    MenuSoundHand();
    game.settings.cursor_memory = right_pressed();
    if (game.settings.cursor_memory) {
        MenuForgetCursors();
    } else {
        MenuForgetHands();
    }
    MenuConfigShowCursor();
}

/*
 * @routine C3:3E6D MenuConfigChangeReequip
 * WHAT IT DOES: Equipment after a change of relics: left for Optimum, right for Empty.
 */
static void change_reequip(void)
{
    MenuSoundHand();
    game.settings.relics_leave_empty = right_pressed();
    MenuConfigShowReequip();
}

/* The ninth setting in Japanese, which is MenuConfigChangeNinth there: what the buttons do, left for the usual
   layout, right for the player's own. */
static void change_buttons(void)
{
    if (!controls_can_change(0)) {
        MenuSoundWrong();
        return;
    }
    MenuSoundHand();
    game.settings.own_buttons = right_pressed();
    MenuConfigShowButtons();
}

/*
 * @routine C3:3E86 MenuConfigChangeNinth
 * @routine_jp C3:3FA6 MenuConfigChangePads
 * WHAT IT DOES: Controllers: left for Single, right for Multiple. On a phone or tablet without one there is nothing to
 * choose.
 */
static void change_pads(void)
{
    if (!controls_can_change(0)) {
        MenuSoundWrong();
        return;
    }
    MenuSoundHand();
    game.settings.two_pads = right_pressed();
    MenuConfigShowPads();
}

/*
 * @routine C3:3E9F MenuConfigChangeMagicOrder
 * WHAT IT DOES: Order of the magic list: one down or up, shown as 1 to 6.
 */
static void change_magic_order(void)
{
    if (step_number(&game.settings.magic_order, 5)) {
        MenuConfigShowMagicOrder();
    }
}

/*
 * @routine C3:3ECD MenuConfigChangeDesign
 * WHAT IT DOES: Window design: one down or up, shown as 1 to 8, seen at once: its tiles, its colours and the colour
 * bars.
 */
static void change_design(void)
{
    if (step_number(&game.settings.window_design, 7)) {
        MenuConfigShowDesign();
        MenuWindowDesignSet();
        MenuConfigShowColour();
    }
}

/*
 * @routine C3:3F01 MenuConfigChangeColourChoice
 * WHAT IT DOES: Picks the colour that the bars change: the letters' or one of the window's seven.
 */
static void change_colour_choice(void)
{
    if (step_number(&game.settings.colour_changed, 7)) {
        MenuConfigShowColourChoice();
        MenuConfigShowColour();
    }
}

/* The row of the first page that only the game in Japanese has. The last one is right behind it. */
enum { ROW_BUTTONS = 8 };

/*
 * @routine C3:3D2F MenuConfigChange
 * WHAT IT DOES: Left or right was pressed: changes the setting under the hand. On the second page the hand sounds here,
 * on the first each setting does it.
 */
void MenuConfigChange(void)
{
    static void (*const first_page[])(void) = {
        change_battle_mode, change_battle_speed, change_message_speed, change_command_set, change_gauge, change_sound,
        change_cursor, change_reequip, change_pads
    };
    static void (*const second_page[])(void) = {
        change_magic_order, change_design, change_colour_choice,
        MenuConfigChangeRed, MenuConfigChangeGreen, MenuConfigChangeBlue
    };

    if (config_page != 0) {
        MenuSoundHand();
        second_page[menu_hand.number]();
    } else if (JP && menu_hand.number == ROW_BUTTONS) {
        change_buttons();
    } else {
        first_page[menu_hand.number < ROW_BUTTONS ? menu_hand.number : ROW_BUTTONS]();
    }
}

/* ---- the same with a finger ---- */

/* The rows of the second page. */
enum { ROW_MAGIC_ORDER, ROW_DESIGN, ROW_COLOUR_CHOICE, ROW_BARS };

/* The number under a column, of a row of so many. */
static u8 number_at(s16 column, u8 count)
{
    enum { FIRST = 108, APART = 16 };   /* half a letter before the first one */
    int number = (column - FIRST) / APART;

    return (u8)(column < FIRST ? 0 : number >= count ? count - 1 : number);
}

static u8 value_on_first_page(s16 column)
{
    enum { ROW_BATTLE_SPEED = 1, ROW_MESSAGE_SPEED = 2, SPEEDS = 6, SECOND_CHOICE = 168 };

    if (menu_hand.number == ROW_BATTLE_SPEED || menu_hand.number == ROW_MESSAGE_SPEED) {
        return number_at(column, SPEEDS);
    }
    return column >= SECOND_CHOICE;
}

/* The letters' colour, or one of the window's: its seven colours stand in a row under the word. */
static u8 colour_at(MenuTouched at)
{
    enum { WINDOW = 168, FIRST = 176, APART = 8, COLOURS = 7, ROW_BELOW = 12 };
    int colour = (at.column - FIRST) / APART;

    if (at.column < WINDOW) {
        return 0;
    }
    if (at.below < ROW_BELOW) {         /* on the word itself */
        return game.settings.colour_changed != 0 ? NONE : 1;
    }
    return (u8)(at.column < FIRST ? 1 : colour >= COLOURS ? COLOURS : colour + 1);
}

static u8 value_on_second_page(MenuTouched at)
{
    enum { ORDERS = 6, DESIGNS = 8, NUMBERS_HIGH = 13 };

    if (menu_hand.number == ROW_COLOUR_CHOICE) {
        return colour_at(at);
    }
    if (at.below >= NUMBERS_HIGH) {     /* the kinds of magic, which stand under their order */
        return NONE;
    }
    return number_at(at.column, menu_hand.number == ROW_MAGIC_ORDER ? ORDERS : DESIGNS);
}

/* What the setting under the hand is now, counted as the values are. */
static u8 value_now(void)
{
    const Settings *now = &game.settings;
    const u8 first_page[CONFIG_ROWS_MOST] = {
        now->wait_mode, now->battle_speed, now->message_speed, now->short_commands, now->gauges_off, now->mono,
        now->cursor_memory, now->relics_leave_empty, VER(now->two_pads, now->own_buttons), now->two_pads
    };
    const u8 second_page[ROW_BARS] = { now->magic_order, now->window_design, now->colour_changed };

    return config_page != 0 ? second_page[menu_hand.number] : first_page[menu_hand.number];
}

/* A colour bar as far as the finger is, two dots to a step. Left of it is its number, which does nothing. */
static bool touch_bar(MenuTouched at)
{
    enum { NUMBER_END = 144, BAR = 152, DOTS = 2, MOST = 31 };
    int value = at.column < BAR ? 0 : (at.column - BAR) / DOTS;

    if (at.column < NUMBER_END) {
        return false;
    }
    return MenuConfigTouchBar((u8)(menu_hand.number - ROW_BARS), (u8)(value > MOST ? MOST : value));
}

bool MenuConfigTouch(MenuTouched at)
{
    u8 value;

    if (config_page != 0 && menu_hand.number >= ROW_BARS) {
        return touch_bar(at);
    }
    value = config_page != 0 ? value_on_second_page(at) : value_on_first_page(at.column);
    if (value == NONE || value == value_now()) {
        return false;
    }
    touched = value;
    MenuConfigChange();
    touched = NONE;
    return true;
}
