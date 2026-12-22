/* Changing a setting with left and right. */
#include "ff6.h"

/* Buttons at $0B, pressed or repeating. */
enum { RIGHT = 0x01 };
/* $1D4D. */
enum { BATTLE_SPEED = 0x07, BATTLE_WAIT = 0x08, MESSAGE_SPEED = 0x70, COMMANDS_SHORT = 0x80 };
/* $1D4E. */
enum {
    WINDOW_DESIGN = 0x0F,
    REEQUIP_EMPTY = 0x10,
    SOUND_MONO = 0x20,
    CURSOR_MEMORY = 0x40,
    GAUGE_OFF = 0x80
};
/* $1D54. */
enum { MAGIC_ORDER = 0x07, COLOUR_EDITED = 0x38, OWN_BUTTONS = 0x40, TWO_PADS = 0x80 };

static bool right_pressed(void)
{
    return (rd8(menu_buttons_repeating + 1) & RIGHT) != 0;
}

/* Right sets an option's bit, left takes it away. */
static void set_or_clear(u32 place, u8 bit)
{
    if (right_pressed()) {
        set8(place, bit);
    } else {
        clear8(place, bit);
    }
}

/* One up or down for the number at $E0, between 0 and `last`; false if it is at its end. */
static bool step_number(u8 last)
{
    if (right_pressed()) {
        if (rd8(menu_scratch_byte_1) == last) {
            return false;
        }
        (void)inc8(menu_scratch_byte_1);
    } else {
        if (rd8(menu_scratch_byte_1) == 0) {
            return false;
        }
        (void)dec8(menu_scratch_byte_1);
    }
    return true;
}

/* Puts the bits at $E0 into their place among an option byte's others. */
static void store_number(u32 place, u8 field)
{
    u8 others = (u8)(rd8(place) & ~field);

    wr8(place, others | rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:3D2F MenuConfigChange
 * WHAT IT DOES: Left or right was pressed: changes the setting under the hand.
 * HOW: One jump table for each page. On the second page the sound of the hand is asked for
 * here, on the first each setting does it.
 * WAITS: no.
 * Entry: the page at $4A, the row at $4B. Exit: nothing.
 */
void MenuConfigChange(void)
{
    u8 index = (u8)(rd8(menu_hand_number) << 1);

    if (rd8(menu_list_first_row) != 0) {
        MenuSoundHand();
        MenuConfigChangeSecondPageTable(index);
        return;
    }
    MenuConfigChangeFirstPageTable(index);
}

/*
 * @routine C3:3D61 MenuConfigChangeBattleMode
 * WHAT IT DOES: Battle mode: left for Active, right for Wait.
 * HOW: Bit 3 of $1D4D; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeBattleMode(void)
{
    MenuSoundHand();
    set_or_clear(config_battle, BATTLE_WAIT);
    MenuConfigShowBattleMode();
}

/*
 * @routine C3:3D7A MenuConfigChangeBattleSpeed
 * WHAT IT DOES: Battle speed: one down or up, between 1 and 6.
 * HOW: Kept as 0 to 5 in the low three bits of $1D4D; at either end nothing is drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeBattleSpeed(void)
{
    MenuSoundHand();
    wr8(menu_scratch_byte_1, rd8(config_battle) & BATTLE_SPEED);
    if (!step_number(5)) {
        return;
    }
    store_number(config_battle, BATTLE_SPEED);
    MenuConfigShowBattleSpeed();
}

/*
 * @routine C3:3DAB MenuConfigChangeMessageSpeed
 * WHAT IT DOES: Message speed: one down or up, between 1 and 6.
 * HOW: Kept as 0 to 5 in bits 4 to 6 of $1D4D; at either end nothing is drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeMessageSpeed(void)
{
    MenuSoundHand();
    wr8(menu_scratch_byte_1, (rd8(config_battle) & MESSAGE_SPEED) >> 4);
    if (!step_number(5)) {
        return;
    }
    wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) << 4));
    store_number(config_battle, MESSAGE_SPEED);
    MenuConfigShowMessageSpeed();
}

/*
 * @routine C3:3DE8 MenuConfigChangeCommandSet
 * WHAT IT DOES: Command menu: left for Window, right for Short.
 * HOW: Bit 7 of $1D4D; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeCommandSet(void)
{
    MenuSoundHand();
    set_or_clear(config_battle, COMMANDS_SHORT);
    MenuConfigShowCommandSet();
}

/*
 * @routine C3:3E01 MenuConfigChangeGauge
 * WHAT IT DOES: Battle gauge: left for On, right for Off.
 * HOW: Bit 7 of $1D4E; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeGauge(void)
{
    MenuSoundHand();
    set_or_clear(config_display, GAUGE_OFF);
    MenuConfigShowGauge();
}

/*
 * @routine C3:3E1A MenuConfigChangeSound
 * WHAT IT DOES: Sound: left for Stereo, right for Mono.
 * HOW: Tells the sound program first, then sets bit 5 of $1D4E and asks for the hand's sound.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeSound(void)
{
    enum { ORDER_STEREO = 0x00, ORDER_MONO = 0xFF };

    if (right_pressed()) {
        MenuSoundStereoOrMono(ORDER_MONO);
        set8(config_display, SOUND_MONO);
    } else {
        MenuSoundStereoOrMono(ORDER_STEREO);
        clear8(config_display, SOUND_MONO);
    }
    MenuSoundHand();
    MenuConfigShowSound();
}

/*
 * @routine C3:3E3F MenuSoundStereoOrMono
 * WHAT IT DOES: Tells the sound program to play in stereo or in mono.
 * HOW: Order $F3 with the choice as its operand, through the sound door.
 * WAITS: as the sound door does.
 * Entry: A is 0 for stereo, $FF for mono. Exit: nothing.
 */
void MenuSoundStereoOrMono(u8 output)
{
    enum { SOUND_OUTPUT = 0xF3 };

    wr8(sound_operand_1, output);
    wr8(sound_command, SOUND_OUTPUT);
    SoundDoorRequest();
}

/*
 * @routine C3:3E4E MenuConfigChangeCursor
 * WHAT IT DOES: Cursor: left for Reset, right for Memory.
 * HOW: Bit 6 of $1D4E. Either way the remembered places are put back to their beginning.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeCursor(void)
{
    MenuSoundHand();
    if (right_pressed()) {
        set8(config_display, CURSOR_MEMORY);
        MenuForgetCursors();
    } else {
        MenuForgetHands();
        clear8(config_display, CURSOR_MEMORY);
    }
    MenuConfigShowCursor();
}

/*
 * @routine C3:3E6D MenuConfigChangeReequip
 * WHAT IT DOES: Equipment after a change of relics: left for Optimum, right for Empty.
 * HOW: Bit 4 of $1D4E; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeReequip(void)
{
    MenuSoundHand();
    set_or_clear(config_display, REEQUIP_EMPTY);
    MenuConfigShowReequip();
}

/*
 * @routine C3:3E86 MenuConfigChangeNinth
 * WHAT IT DOES: The ninth setting. US: controllers, left for Single, right for Multiple.
 * Japanese: buttons, left for the usual layout, right for the player's own.
 * HOW: Bit 7 or bit 6 of $1D54; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeNinth(void)
{
    MenuSoundHand();
#if JP
    set_or_clear(config_other, OWN_BUTTONS);
    MenuConfigShowButtons();
#else
    set_or_clear(config_other, TWO_PADS);
    MenuConfigShowPads();
#endif
}

#if JP
/*
 * @routine_jp C3:3FA6 MenuConfigChangePads
 * WHAT IT DOES: Controllers: left for one, right for two.
 * HOW: Bit 7 of $1D54; then the setting is drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangePads(void)
{
    MenuSoundHand();
    set_or_clear(config_other, TWO_PADS);
    MenuConfigShowPads();
}
#endif

/*
 * @routine C3:3E9F MenuConfigChangeMagicOrder
 * WHAT IT DOES: Order of the magic list: one down or up, between 1 and 6.
 * HOW: Kept as 0 to 5 in the low three bits of $1D54; at either end nothing is drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeMagicOrder(void)
{
    wr8(menu_scratch_byte_1, rd8(config_other) & MAGIC_ORDER);
    if (!step_number(5)) {
        return;
    }
    store_number(config_other, MAGIC_ORDER);
    MenuConfigShowMagicOrder();
}

/*
 * @routine C3:3ECD MenuConfigChangeDesign
 * WHAT IT DOES: Window design: one down or up, between 1 and 8, seen at once.
 * HOW: Kept as 0 to 7 in the low four bits of $1D4E. The number, the design's tiles and
 * colours and the colour bars are all done again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeDesign(void)
{
    wr8(menu_scratch_byte_1, rd8(config_display) & WINDOW_DESIGN);
    if (!step_number(7)) {
        return;
    }
    store_number(config_display, WINDOW_DESIGN);
    MenuConfigShowDesign();
    MenuWindowDesignSet();
    MenuConfigShowColour();
}

/*
 * @routine C3:3F01 MenuConfigChangeColourChoice
 * WHAT IT DOES: Picks the colour that the bars change: the letters' or one of the window's seven.
 * HOW: 0 to 7 in bits 3 to 5 of $1D54; the choice and the bars are drawn again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeColourChoice(void)
{
    wr8(menu_scratch_byte_1, (rd8(config_other) & COLOUR_EDITED) >> 3);
    if (!step_number(7)) {
        return;
    }
    wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) << 3));
    store_number(config_other, COLOUR_EDITED);
    MenuConfigShowColourChoice();
    MenuConfigShowColour();
}
