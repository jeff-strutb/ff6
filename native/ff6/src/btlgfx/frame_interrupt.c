/* frame_interrupt.c: the work of each frame of the battle's display: it shows what is ready and builds what comes
   next. */
#include "battle/battle_script.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"
#include "field/field.h"
#include "menu/menu.h"
#include "sound/sound.h"

u8 display_frame_count;
bool battle_paused, pause_forbidden, pause_held_off;
bool battle_held, battle_opening, running_forbidden, after_win_begun;
bool party_figures_off;
static bool screen_shook;               /* the shaking has moved the picture */

/* The letters that layer 1 has in the windows' rows, from tile TILES_WINDOWS + 8 on: the figures and what follows
   them. The stroke between two numbers is among them, as far behind TILES_WINDOWS as it stands in the font. */
enum {
    LETTER_FIGURE_0 = VER(0xB4, 0x53), LETTER_STROKE = 0x15, LAYER_LETTERS = 21, TILES_LAYER_LETTERS = TILES_WINDOWS + 8
};

/*
 * @routine C1:050C BattleGfxDrawNameAndNumber
 * WHAT IT DOES: Writes the magic points of the member whose menu is open, as the party window has them drawn, and the
 * number of cost_shown; both are shown beside a list of spells.
 * HOW: Zeros in front of the number stay empty in the US version.
 */
static void BattleGfxDrawNameAndNumber(void)
{
    enum { FIGURES = 3 };
    const Cell *points = drawn_party_mp[2 * BattleGfxFindActingLine() + 1];
    u8 figures[FIGURES] = { cost_shown / 100, cost_shown / 10 % 10, cost_shown % 10 };
    bool begun = JP;

    for (u8 i = 0; i < LABEL_CELLS; i++) {
        u16 letter = (u16)(points[i].tile - LETTERS_FONT - LETTER_FIGURE_0);

        if (points[i].tile == LETTERS_FONT + LETTER_STROKE) {
            name_line_cells[i].tile = TILES_WINDOWS + LETTER_STROKE;
        } else {
            name_line_cells[i].tile = letter < LAYER_LETTERS ? TILES_LAYER_LETTERS + letter : TILE_EMPTY;
        }
    }
    for (u8 i = 0; i < FIGURES; i++) {
        begun = begun || figures[i] != 0 || i == FIGURES - 1;
        number_line_cells[i] = (Cell){ .tile = begun ? TILES_LAYER_LETTERS + figures[i] : TILE_EMPTY };
    }
}

/*
 * @routine C1:0996 BattleGfxPauseByStart
 * WHAT IT DOES: Start holds the battle, and lets it go on when it is pressed again; the sound is told. True while it is
 * held. During some scenes it cannot be held.
 */
static bool BattleGfxPauseByStart(void)
{
    if ((buttons.pressed & BUTTON_START) != 0 && (battle_paused || (!pause_forbidden && !pause_held_off))) {
        SoundSendDirect(SOUND_PAUSE, !battle_paused, 0, 0);
        battle_paused = !battle_paused;
        return true;
    }
    return battle_paused;
}

/*
 * @routine C1:0B73 BattleGfxCountFrame
 * WHAT IT DOES: The small work of every frame: the picture opening, whether the party tries to run (L and R both held),
 * the count of frames, the event timers. The main program, which waits for it, may go on.
 */
static void BattleGfxCountFrame(void)
{
    BattleGfxOpenPictureStep();
    party_running = !battle_record.no_running && !running_forbidden && !battle_held
        && (buttons.bare & BUTTON_L) != 0 && (buttons.bare & BUTTON_R) != 0;
    battle_frames++;
    BattleGfxDrawTimer();
    frame_has_passed();
    FieldDoorTimers();
}

/* Everything that is ready goes into the picture. */
static void show_frame(void)
{
    BattleGfxSendFrame();
    BattleGfxSendScreenRows();
    BattleGfxSendWindowRows();
    BattleGfxSendListRow();
    BattleGfxSendAnimationPicture();
    BattleGfxSendCrumblePart();
    battle_timer_show();
    BattleGfxShowLines();
    picture.brightness = battle_paused ? battle_brightness / 2 : battle_brightness;
    picture.off = picture.brightness == 0;
}

/* The next picture: figures, hands, names, windows, the menu's step, sound. */
static void build_next_frame(void)
{
    enum { MOTION_STEPS_FAST = 3 };

    if (menu_open && menu_queue_place[open_menu_member] == NOT_QUEUED) {
        menu_close_asked = true;
    }
    battle_sprites_clear();
    BattleGfxRunRoulette();
    BattleGfxDrawFigures();
    BattleGfxUpdatePlaces();
    BattleGfxDrawHands();
    BattleGfxUpdatePoses();
    BattleGfxDrawNameAndNumber();
    if (!party_figures_off) {
        BattleGfxShowStatusColours();
    }
    for (u8 left = window_motion_fast ? MOTION_STEPS_FAST : 1; left > 0; left--) {
        BattleGfxWindowScrollStep();
        BattleGfxWindowMoveLines();
    }
    BattleGfxMenuRunStep();
    BattleGfxSendSound();
    BattleGfxCountFrame();
    MenuDoorPlayTime();
}

/* The screen's shaking, sideways alone or both ways; when it is over the picture stands where it was. */
static void shake_screen(void)
{
    enum { STEPS = 16 };
    u8 step = battle_frames % STEPS;

    if (screen_shake == SHAKE_NOT) {
        if (screen_shook) {
            shake_across = 0;
            shake_down = 0;
            screen_shook = false;
        }
        return;
    }
    if (screen_shake == SHAKE_BOTH) {
        shake_down = shake_steps[step + 1];
    }
    shake_across = shake_steps[step];
    screen_shook = true;
}

/*
 * @routine C1:0BA7 BattleGfxFrameInterrupt
 * WHAT IT DOES: The work of each frame: shows the frame that is ready, then builds the next one unless the battle is
 * paused. The shaking, the background's own changes and the pads come last, paused or not.
 */
void BattleGfxFrameWork(void)
{
    show_frame();
    if (!BattleGfxPauseByStart()) {
        build_next_frame();
    }
    shake_screen();
    BattleGfxBackgroundFrame();
    BattleGfxReadPad();
    display_frame_count++;
}

void frame_interrupt_start(void)
{
    display_frame_count = 0;
    battle_paused = false;
    pause_forbidden = false;
    pause_held_off = true;
    battle_held = false;
    battle_opening = false;
    running_forbidden = false;
    after_win_begun = false;
    party_figures_off = false;
    screen_shook = false;
}
