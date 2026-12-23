/* window_look.c: what the player's choice of window look and colours puts on the battle screen, and how all of the
   windows' state begins. */
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_windows.h"
#include "system/game.h"

enum {
    LETTER_TILES_AT = TILES_WINDOWS + 8, LOOK_TILES_AT = TILES_WINDOWS + 32, SIGN_TILES_AT = TILES_WINDOWS + 64,
    MESSAGE_LOOK_TILES_AT = TILES_ANIMATION + 160,      /* the message window's frame is on layer 1's picture */
    LOOK_COLOURS = 7, GREY_COLOURS = 8, LETTER_COLOURS = 16, TEXT_COLOURS = 12,
    TEXT_COLOUR = 3                     /* of palette 0: the letters themselves */
};

/* The look the player has chosen. */
static u8 chosen_look(void)
{
    return game.settings.window_design % WINDOW_LOOKS;
}

/*
 * @routine C1:4031 BattleGfxQueueWindowTiles
 * @routine C1:400D BattleGfxFindWindowTiles
 * WHAT IT DOES: Sends the chosen look's tiles to where the message window's frame uses them, while the display runs.
 */
Flow BattleGfxQueueWindowTiles(void)
{
    return BattleGfxSendTiles(MESSAGE_LOOK_TILES_AT, window_look_tiles[chosen_look()], WINDOW_LOOK_TILES);
}

/* What is not the same in both languages. */
void BattleGfxLoadLetters(void)
{
    battle_tiles_write(SIGN_TILES_AT, window_sign_tiles, WINDOW_SIGN_TILES);
    battle_tiles_write(LETTER_TILES_AT, window_letter_tiles, WINDOW_LETTERS);
    battle_letters_write(LETTERS_FONT, small_letters, SMALL_LETTERS);
}

/*
 * @routine C1:403C BattleGfxLoadWindows
 * WHAT IT DOES: Loads what the battle's windows and texts are drawn with: the chosen look's tiles, the small signs, the
 * letters, and their colours.
 * HOW: The look's seven colours are the player's own, made 8 of 32 steps lighter: the windows' rows are darkened from
 * line to line. The letters get his text colour. A few letters are there a second time, for layers of 16 colours.
 */
void BattleGfxLoadWindows(void)
{
    enum { LIGHTER_BY = 8 };
    u8 look = chosen_look();

    battle_tiles_write(LOOK_TILES_AT, window_look_tiles[look], WINDOW_LOOK_TILES);
    BattleGfxLoadLetters();

    for (unsigned i = 0; i < LOOK_COLOURS; i++) {
        battle_colours[COLOURS_WINDOW_LOOK + i] =
            BattleGfxLightenColour(game.settings.window_colours[look][i], LIGHTER_BY);
    }
    for (unsigned i = 0; i < LETTER_COLOURS; i++) {
        battle_colours[COLOURS_LETTERS + i] = letter_colours[i];
    }
    battle_colours[COLOURS_LETTERS + TEXT_COLOUR] = game.settings.text_colour;
    BattleGfxLoadTextColours();
}

/*
 * @routine C1:40FB BattleGfxLoadTextColours
 * WHAT IT DOES: Loads the usual colours of the twelve that fade with the menus' texts.
 */
void BattleGfxLoadTextColours(void)
{
    for (unsigned i = 0; i < TEXT_COLOURS; i++) {
        battle_colours[COLOURS_TEXT_BLOCK + i] = text_block_colours[i];
    }
}

/*
 * @routine C1:411B BattleGfxBlackGreys
 * WHAT IT DOES: Makes the eight colours behind the look's black.
 */
void BattleGfxBlackGreys(void)
{
    for (unsigned i = 0; i < GREY_COLOURS; i++) {
        battle_colours[COLOURS_GREY_BLOCK + i] = 0;
    }
}

/* The windows' rows: layer 2, with the frames and grounds, gets darker towards the bottom, a step every third line. */
static void window_lines_shade(void)
{
    enum { LINES_A_STEP = 3, WINDOW_END = 223 };

    for (unsigned line = BATTLE_PICTURE_LINES; line < WINDOW_END; line++) {
        u16 step = (u16)((line - BATTLE_PICTURE_LINES) / LINES_A_STEP);

        line_blend[line] = (LineBlend){
            .fixed = (u16)(step | step << 5 | step << 10), .layers = SHOW_2, .subtract = true, .with_sub = true
        };
    }
}

/* All of this part's state as at a battle's start. */
void BattleGfxWindowsStart(void)
{
    battle_main_layers = menu_main_layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    battle_sub_layers = menu_sub_layers = 0;
    window_lines_shade();
    window_frames_start();
    window_layout_start();
    window_motion_start();
    window_commands_start();
    party_window_start();
    battle_messages_start();
}
