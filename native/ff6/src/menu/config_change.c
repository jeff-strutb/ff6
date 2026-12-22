/* Changing a setting with left and right. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"
#include "sound/sound.h"

/* Right sets a setting to its second choice, left to its first. */
static bool right_pressed(void)
{
    return (buttons.repeating & BUTTON_RIGHT) != 0;
}

/* One up or down for a number between 0 and `last`; false if it is at its end. */
static bool step_number(u8 *number, u8 last)
{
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

#if JP
/* The Japanese version's ninth setting, which is MenuConfigChangeNinth there: what the buttons do, left for the usual
   layout, right for the player's own. */
static void change_buttons(void)
{
    MenuSoundHand();
    game.settings.own_buttons = right_pressed();
    MenuConfigShowButtons();
}
#endif

/*
 * @routine C3:3E86 MenuConfigChangeNinth
 * @routine_jp C3:3FA6 MenuConfigChangePads
 * WHAT IT DOES: Controllers: left for Single, right for Multiple.
 */
static void change_pads(void)
{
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

/*
 * @routine C3:3D2F MenuConfigChange
 * WHAT IT DOES: Left or right was pressed: changes the setting under the hand. On the second page the hand sounds here,
 * on the first each setting does it.
 */
void MenuConfigChange(void)
{
    static void (*const first_page[CONFIG_ROWS])(void) = {
        change_battle_mode, change_battle_speed, change_message_speed, change_command_set, change_gauge, change_sound,
        change_cursor, change_reequip,
#if JP
        change_buttons,
#endif
        change_pads
    };
    static void (*const second_page[])(void) = {
        change_magic_order, change_design, change_colour_choice,
        MenuConfigChangeRed, MenuConfigChangeGreen, MenuConfigChangeBlue
    };

    if (config_page != 0) {
        MenuSoundHand();
        second_page[menu_hand.number]();
    } else {
        first_page[menu_hand.number]();
    }
}
