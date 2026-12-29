/* display_requests.c: what the battle's rules ask of its display. */
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"
#include "sound/sound.h"
#include <string.h>

u8 item_queue_put;
EnemyLine enemy_window_drawn[ENEMY_LINES];
static bool win_tune_started;           /* $6284: a tune was started after the fighting */

enum { SOUND_FADE = 0x81 };             /* operands: time, volume */

/*
 * WHAT IT DOES: Sets all of this part's state as at a battle's start.
 */
void BattleGfxActsStart(void)
{
    shown_order = display_orders;
    shown_act = act_records;
    action_not_counted = false;
    number_row = 0;

    targets_aimed = 0;
    targets_struck = 0;
    targets_apart = 0;
    targets_blocked = 0;
    animation_actor = 0;
    animation_on_actor = false;
    one_striker = false;
    blow_list_on = false;

    effect_slots_settled = false;
    animation_last_slots_only = false;
    extra_sounds_on = false;
    animation_own_sound = 0;
    memset(dice_faces, 0, sizeof dice_faces);
    strike_left_hand = false;
    second_weapon_records = false;

    memset(target_columns, NOBODY, sizeof target_columns);
    memset(enemies_in_order, NOBODY, sizeof enemies_in_order);

    memset(single_numbers, 0, sizeof single_numbers);
    single_number_next = 0;
    memset(shown_numbers, 0, sizeof shown_numbers);
    numbers_ready = false;
    countdown_turn = 0;

    item_queue_put = 0;
    memset(enemy_window_drawn, 0, sizeof enemy_window_drawn);
    win_tune_started = false;
}

/*
 * @routine C1:0105 BattleGfxCloseMenus
 * WHAT IT DOES: Empties the line of members waiting for a command menu and lets frames go by, at least one, until the
 * menu that is open has closed.
 */
static Flow close_menus(void)
{
    (void)FLOW_ENTER_PLAIN();
    do {
        memset(menu_queue_place, NOT_QUEUED, sizeof menu_queue_place);
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    } while (menu_open);
    return flow_done();
}

/* A member's figure with nothing of the scene left on it. The next formation says where he stands. */
static void clear_member(MemberFigure *figure)
{
    figure->stepped_out = false;
    figure->step_facing = STEP_NONE;
    figure->x = 0;
    figure->y = 0;
    figure->act_pose = 0;
    figure->palette = 0;
    figure->priority = 0;
    figure->mirrored = false;
    figure->upside_down = false;
    figure->usual_pose_row = 0;
    figure->asked_pose_row = ROW_NOT_ASKED;
    figure->forced_pose = POSE_NOT_FORCED;
    figure->step_count = 0;
    figure->pose = 0;
    figure->pose_built = 0;
    figure->leap_x = 0;
    figure->leap_y = 0;
    figure->ground_x = 0;
    figure->ground_x_shown = 0;
    figure->change_count = 0;
    figure->status_sign = NO_SIGN;
    figure->fast_steps = false;
    figure->float_held = false;
    figure->shift_x = 0;
    figure->shift_y = 0;
}

/* What the display knows of the scene's figures. */
static void clear_figures(void)
{
    cost_shown = 0;
    second_weapon_records = false;
    window_restore_asked = false;
    formation_enemies = 0;
    enemies_shown = 0;
    enemies_not_hidden = 0;
    enemies_reflected = 0;
    members_shown = 0;
    members_not_hidden = 0;
    members_seen = 0;
    members_not_turned = 0;
    members_reflected = 0;
    memset(member_as_enemy, NOBODY, sizeof member_as_enemy);
    for (int enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].mirror_now = false;
        enemy_figures[enemy].has_flashed = false;
    }
    for (int member = 0; member < MEMBERS; member++) {
        clear_member(&member_figures[member]);
    }
}

/*
 * @routine C1:002D BattleGfxRequestClearScene
 * WHAT IT DOES: Empties the battle's scene: the menus are closed, the party is taken off, the scene is faded and what
 * is known of the figures is cleared. On the last battle's background the song is faded out first, and the screen
 * shakes.
 */
Flow BattleGfxRequestClearScene(void)
{
    enum { START, CLOSING, FADING };
    enum { BACKGROUND_LAST = 0x35, FADE_TIME = 0x80 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (battle_background_shown == BACKGROUND_LAST) {
            SoundRequest(SOUND_FADE, FADE_TIME, 0, 0);
        }
        screen_shake = SHAKE_ACROSS;
        battle_held = true;
        running_forbidden = true;
        step->at = CLOSING;
        /* fall through */
    case CLOSING:
        if (close_menus() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxSaveCursors();
        BattleGfxAddLayer2ToFigures();
        BattleGfxSetPartyPriority(0);
        step->at = FADING;
        /* fall through */
    case FADING:
        if (BattleGfxPartyToBlack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        clear_figures();
    }
    return flow_done();
}

/*
 * @routine C1:00AF BattleGfxRequestShutDown
 * WHAT IT DOES: Ends the battle's display: the song fades, and the screen goes dark one step a frame.
 * HOW: The song is left alone when the battle is one that keeps it and no tune was started after the fighting.
 */
Flow BattleGfxRequestShutDown(void)
{
    enum { START, DARKENING };
    enum { FADE_TIME = 0x10 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START: {
        bool keeps_song = battle_record.keeps_song || (battle_request.flags & BATTLE_KEEPS_SONG) != 0;

        if (!keeps_song || win_tune_started) {
            SoundRequest(SOUND_FADE, FADE_TIME, 0, 0);
        }
        step->at = DARKENING;
    }
        /* fall through */
    case DARKENING:
        while (battle_brightness != 0) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            battle_brightness--;
        }
        BattleGfxSaveCursors();
        picture.off = true;
        (void)system_frame_work(NULL);
    }
    return flow_done();
}

/*
 * @routine C1:0117 BattleGfxRequestAfterWin
 * WHAT IT DOES: The display's part once a battle is won: menus closed, the enemies' window brought up to date, the tune
 * started and the scene of the winners shown. Some battles have neither tune nor scene, and some only no tune.
 */
Flow BattleGfxRequestAfterWin(void)
{
    enum { START, CLOSING, WINDOW, WAITING, SHOWING };
    enum { SCENE_WINNERS = 1, SONG_WON = 0x2F, FRAMES_BEFORE = 2 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        running_forbidden = true;
        step->at = CLOSING;
        /* fall through */
    case CLOSING:
        if (close_menus() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = WINDOW;
        /* fall through */
    case WINDOW:
        if (BattleGfxRequestUpdateEnemyWindow() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (battle_record.quiet_win) {
            return flow_done();
        }
        display_orders[0] = (DisplayOrder){ .kind = SHOW_SCENE, .what = SCENE_WINNERS };
        display_orders[1] = (DisplayOrder){ .kind = SHOW_END };
        step->at = WAITING;
        /* fall through */
    case WAITING:
        if (BattleGfxWaitFrames(FRAMES_BEFORE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if ((battle_request.flags & BATTLE_KEEPS_SONG) == 0) {
            win_tune_started = true;
            SoundRequest(SOUND_SONG, SONG_WON, SOUND_FULL, 0);
        }
        after_win_begun = true;
        step->at = SHOWING;
        /* fall through */
    case SHOWING:
        if (BattleGfxRunDisplayScript() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:0171 BattleGfxRequestRedrawMenu
 * WHAT IT DOES: Draws the command menu again if it is open for this member.
 */
void BattleGfxRequestRedrawMenu(u8 member)
{
    if (menu_open && member == open_menu_member) {
        BattleGfxLayoutPartyMap();
        BattleGfxDrawCommandWindow();
    }
}

/*
 * @routine C1:0187 BattleGfxRedrawEnemyWindow
 * @routine C1:01BD BattleGfxRememberEnemyWindow
 * WHAT IT DOES: Draws the enemies' window again, remembers what it was drawn from, and lets the frame go by in which it
 * is shown.
 */
Flow BattleGfxRedrawEnemyWindow(void)
{
    enum { START, SHOWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattlePointsShown();
        BattleGfxDrawEnemyNames();
        BattleGfxLayoutPartyMap();
        memcpy(enemy_window_drawn, enemy_lines, sizeof enemy_window_drawn);
        step->at = SHOWN;
        /* fall through */
    case SHOWN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:0197 BattleGfxRequestUpdateEnemyWindow
 * WHAT IT DOES: Draws the enemies' window again if its lines have changed since it was last drawn. While a command menu
 * is open nothing is drawn; the difference stays, so a later call does it.
 */
Flow BattleGfxRequestUpdateEnemyWindow(void)
{
    enum { START, DRAWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (menu_open || (!BattlePointsStale()
                          && memcmp(enemy_window_drawn, enemy_lines, sizeof enemy_window_drawn) == 0)) {
            return flow_done();
        }
        step->at = DRAWING;
        /* fall through */
    case DRAWING:
        if (BattleGfxRedrawEnemyWindow() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:01CC BattleGfxRequestQueueItem
 * WHAT IT DOES: Puts one change of an item into the queue the menus take them from.
 */
void BattleGfxRequestQueueItem(const BattleItem *change)
{
    item_change_queue[item_queue_put % ITEM_CHANGES] = *change;
    item_queue_put++;
}

/*
 * @routine C1:01EC BattleGfxRequestStart
 * WHAT IT DOES: Sets up the whole display of the battle and shows its opening and the first frame after it.
 */
Flow BattleGfxRequestStart(void)
{
    enum { START, SETTING_UP, SHOWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxStartDisplay();
        step->at = SETTING_UP;
        /* fall through */
    case SETTING_UP:
        if (BattleGfxSetUpBattle() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SHOWN;
        /* fall through */
    case SHOWN:
        if (BattleGfxFrameStepFull() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxOrderByDepth();
    }
    return flow_done();
}
