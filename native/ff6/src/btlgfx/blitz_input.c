/* blitz_input.c: entering a Blitz: the buttons pressed, and which Blitz they make. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/touch.h"

BlitzEntry blitz_entry;
u8 blitz_entered;

/* Whether the presses kept are those of a Blitz, with A after them. */
static bool presses_match(const Blitz *blitz)
{
    u8 before_yes = blitz->count - 1;

    for (u8 i = 0; i < before_yes; i++) {
        if ((blitz_entry.presses[i] & blitz_buttons[blitz->presses[i]]) == 0) {
            return false;
        }
    }
    return ((blitz_entry.presses[before_yes - 1] | blitz_entry.presses[before_yes]) & BUTTON_A) != 0;
}

/*
 * @routine C1:6F8D BattleGfxFindBlitz
 * WHAT IT DOES: Finds which Blitz the buttons pressed make, NO_BLITZ for none.
 * HOW: A press fits if it has any button of what is wanted, so a slanting way takes also either of its straight ones. A
 * may come together with the last press or as the one after it.
 */
static u8 BattleGfxFindBlitz(void)
{
    for (u8 blitz = 0; blitz < BLITZES; blitz++) {
        if (presses_match(&blitzes[blitz])) {
            return blitz;
        }
    }
    return NO_BLITZ;
}

/* Keeps what is pressed if it is not what was pressed in the frame before; no Blitz is so long that a press after the
   last place would matter. True for a new press. */
static bool keep_press(void)
{
    Buttons before = blitz_entry.before;

    blitz_entry.before = buttons.bare;
    if (buttons.bare == 0 || buttons.bare == before) {
        return false;
    }
    if (blitz_entry.count < BLITZ_PRESSES_KEPT) {
        blitz_entry.presses[blitz_entry.count] = buttons.bare;
        blitz_entry.count++;
    }
    return true;
}

/*
 * @routine C1:6FF5 BattleGfxStepEnterBlitz
 * WHAT IT DOES: The menu's step while a Blitz is being entered, once a frame: keeps the presses until A ends the entry
 * or B gives it up.
 * HOW: After 64 frames with nothing new the first press is emptied, so that the entry can no longer be right. With A
 * the Blitz goes into the command, NO_BLITZ when the presses make none. Who plays by touch gets a list of their names
 * instead.
 */
void BattleGfxStepEnterBlitz(void)
{
    enum { FRAMES_FOR_A_PRESS = 64 };

    if (menu_close_asked) {
        BattleGfxForgetTargets();
        first_target_taken = false;
        return;
    }

    if (touch_shows()) {
        BattleGfxForgetTargets();
        BattleGfxListBlitzes();
        return;
    }

    if (keep_press()) {
        blitz_entry.frames_left = FRAMES_FOR_A_PRESS;
    }
    if (blitz_entry.frames_left != 0) {
        blitz_entry.frames_left--;
        if (blitz_entry.frames_left == 0) {
            blitz_entry.presses[0] = 0;
        }
    }

    if ((battle_pad_pressed & BUTTON_A) != 0) {
        MenuChoice *choice = BattleGfxCommandRecord();

        sound_asks.chosen = true;
        blitz_entered = BattleGfxFindBlitz();
        choice->first.what = blitz_entered;
        choice->first.targets = battlers_from(target_members, target_enemies);
        choice->member = open_menu_member;
        BattleGfxForgetTargets();
        menu_close_asked = true;
        command_records_filled++;
    } else if ((battle_pad_pressed & BUTTON_B) != 0) {
        sound_asks.chosen = true;
        BattleGfxForgetTargets();
        first_target_taken = false;
    }
}

void blitz_input_start(void)
{
    blitz_entry = (BlitzEntry){ 0 };
    blitz_entered = NO_BLITZ;
}
