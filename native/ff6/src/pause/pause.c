/* pause.c: the pause screen: when it opens and closes, moving about on it, and what choosing does (pause.h). */
#include "data/own_files.h"
#include "input/controls.h"
#include "input/touch.h"
#include "movie/movie.h"
#include "pause/pause.h"
#include "pause/pause_guide.h"
#include "pause/pause_panel.h"
#include "sound/sound.h"
#include "system/quick_save.h"
#include "system/settings.h"
#include "system/system.h"

static bool open;
static bool drawn;                      /* it is over the picture */
static PauseShows shows;
static u8 held_before;                  /* PAUSE_ bits at the last update */
static bool mouse_before;
static u8 moves_wait;                   /* updates until a held direction moves on again */
enum { TOO_SLOW_FOR = 150 };            /* updates that the screen says so of the display */

/* ---- opening and closing ---- */

static bool mouse_held(const nshvc_input *input)
{
    return (input->pointer.buttons & 1) != 0;
}

/* On a phone the controls come and go with a controller. What was chosen or asked for may be gone with them. */
static void follow_controllers(void)
{
    unsigned other = PLAYERS - 1 - shows.player;

    if (!controls_can_change(shows.player) && controls_can_change(other)) {
        shows.player = other;
        shows.asks_for_key = false;
    }
    if (shows.page == PAGE_CONTROLS && !panel_offers(PAGE_CONTROLS, shows.chosen)) {
        shows.chosen = ITEM_RESUME;
        shows.asks_for_key = false;
    }
}

static void open_screen(const nshvc_input *input)
{
    open = true;
    shows = (PauseShows){ .player = 0, .chosen = ITEM_RESUME, .asks_again = ITEM_NONE };
    follow_controllers();
    held_before = controls_screen_held();
    mouse_before = mouse_held(input);
    SoundSendDirect(SOUND_PAUSE, true, 0, 0);
}

/* What the players still hold is not for the game. */
static void close_screen(void)
{
    open = false;
    controls_let_go();
    SoundSendDirect(SOUND_PAUSE, false, 0, 0);
}

/* ---- moving ---- */

/* The directions that move the choice in this update: new ones at once, a held one again and again. */
static u8 moves_of(u8 held, u8 pressed)
{
    enum { FIRST_WAIT = 24, NEXT_WAIT = 6 };

    if ((pressed & PAUSE_DIRECTIONS) != 0) {
        moves_wait = FIRST_WAIT;
        return pressed & PAUSE_DIRECTIONS;
    }
    if ((held & PAUSE_DIRECTIONS) != 0) {
        moves_wait--;
        if (moves_wait == 0) {
            moves_wait = NEXT_WAIT;
            return held & PAUSE_DIRECTIONS;
        }
    }
    return 0;
}

static void move(u8 moves)
{
    if (moves == 0) {
        return;
    }
    shows.asks_again = ITEM_NONE;
    shows.says = SAYS_NOTHING;
    shows.chosen = panel_next(shows.page, shows.chosen, moves);
}

/* ---- choosing ---- */

/* What cannot be undone asks to be chosen twice. */
static bool chosen_twice(PauseItem item)
{
    bool twice = shows.asks_again == item;

    shows.asks_again = item;
    return twice;
}

/* The controls have changed: what is held now may mean something else, and is not pressed anew by that. */
static void controls_changed(void)
{
    held_before = controls_screen_held();
    settings_save();
}

static void go_to(PausePage page, PauseItem chosen)
{
    shows.page = page;
    shows.chosen = chosen;
}

static void make_quick_save(void)
{
    if (quick_save_make()) {
        go_to(PAGE_SAVED, ITEM_NONE);
    } else {
        go_to(PAGE_CONTROLS, ITEM_SAVE);
        shows.says = SAYS_NOT_WRITTEN;
    }
}

/* Over an older one only when that has been shown and asked about. */
static void ask_to_save(void)
{
    if (quick_save_game() != NULL) {
        go_to(PAGE_SAVE, ITEM_YES);
    } else {
        make_quick_save();
    }
}

static void ask_to_load(void)
{
    if (quick_save_can_load()) {
        go_to(PAGE_LOAD, ITEM_YES);
    } else {
        shows.says = quick_save_game() == NULL ? SAYS_NO_QUICK_SAVE : SAYS_OTHER_VERSION;
    }
}

/* From a page back to where the screen was. */
static void leave_page(void)
{
    static const PauseItem from[] = {
        [PAGE_CONTROLS] = ITEM_RESUME, [PAGE_GUIDE] = ITEM_GUIDE, [PAGE_SAVE] = ITEM_SAVE, [PAGE_LOAD] = ITEM_LOAD,
        [PAGE_SAVED] = ITEM_RESUME
    };

    go_to(PAGE_CONTROLS, from[shows.page]);
}

/* It is loaded while the sound still stands, which then goes on with the one that was loaded. */
static void answer_yes(void)
{
    if (shows.page == PAGE_SAVE) {
        make_quick_save();
    } else if (quick_save_load()) {
        close_screen();
    } else {
        go_to(PAGE_CONTROLS, ITEM_LOAD);
        shows.says = SAYS_NOT_LOADED;
    }
}

static void choose(PauseItem item)
{
    shows.chosen = item;
    shows.says = SAYS_NOTHING;
    if (item != ITEM_TITLE && item != ITEM_QUIT) {
        shows.asks_again = ITEM_NONE;
    }
    switch (item) {
    case ITEM_RESUME:
        close_screen();
        break;
    case ITEM_DEFAULTS:
        controls_defaults(shows.player);
        controls_changed();
        break;
    case ITEM_SAVE:
        ask_to_save();
        break;
    case ITEM_LOAD:
        ask_to_load();
        break;
    case ITEM_GUIDE:
        guide_open();
        go_to(PAGE_GUIDE, ITEM_NONE);
        break;
    case ITEM_YES:
        answer_yes();
        break;
    case ITEM_NO:
        leave_page();
        break;
    case ITEM_WINDOW:
        settings_switch_full_screen();
        break;
    case ITEM_FILTER:
        shows.too_slow = settings_switch_filter() ? 0 : TOO_SLOW_FOR;
        break;
    case ITEM_LANGUAGE:
        settings_switch_language();
        break;
    case ITEM_MOVIES:
        movie_quality_next();
        break;
    case ITEM_FILES:
        shows.says = own_files_ask() ? SAYS_NEXT_START : SAYS_NOT_WRITTEN;
        break;
    case ITEM_TITLE:
        if (chosen_twice(item)) {
            close_screen();
            system_restart();
        }
        break;
    case ITEM_QUIT:
        if (chosen_twice(item)) {
            nshvc_quit();
        }
        break;
    case ITEM_PLAYER:
        shows.player = PLAYERS - 1 - shows.player;
        break;
    default:
        shows.asks_for_key = true;
        break;
    }
}

/* The chosen row waits: the next key or button is its own from now on. */
static void wait_for_key(bool clicked)
{
    u8 key;
    u16 control;

    if (clicked || controls_escape_pressed()) {
        shows.asks_for_key = false;
    } else if (controls_caught(shows.player, &key, &control)) {
        if (key != 0) {
            controls_bind_key(shows.player, (Action)shows.chosen, key);
        } else {
            controls_bind_control(shows.player, (Action)shows.chosen, control);
        }
        shows.asks_for_key = false;
        controls_changed();
    }
}

/* The guide's page: `clicked` at a place in the window, or what the players press. */
static void run_guide(bool clicked, float x, float y, u8 moves, u8 pressed)
{
    int across, down;

    if (clicked) {
        if (panel_dot_at(x, y, &across, &down) && !guide_touch(across, down)) {
            leave_page();
        }
    } else if (pressed & PAUSE_BACK) {
        leave_page();
    } else if (moves != 0) {
        guide_move(moves);
    } else if (pressed & PAUSE_CHOOSE) {
        guide_choose();
    }
}

/* ---- each update ---- */

static void run_screen(const nshvc_input *input)
{
    u8 held = controls_screen_held(), pressed = held & (u8)~held_before;
    bool clicked = mouse_held(input) && !mouse_before;
    float x = input->pointer.x, y = input->pointer.y;

    held_before = held;
    mouse_before = mouse_held(input);
    follow_controllers();
    if (!clicked) {
        clicked = touch_tapped(&x, &y);
    }
    if (shows.asks_for_key) {
        wait_for_key(clicked);
        return;
    }
    if (shows.too_slow > 0) {
        shows.too_slow = clicked || (pressed & (PAUSE_CHOOSE | PAUSE_BACK)) ? 0 : shows.too_slow - 1;
        return;
    }
    if (shows.page == PAGE_SAVED) {
        if (clicked || (pressed & (PAUSE_CHOOSE | PAUSE_BACK))) {
            leave_page();
        }
        return;
    }
    if (shows.page == PAGE_GUIDE) {
        run_guide(clicked, x, y, moves_of(held, pressed), pressed);
        return;
    }
    if (clicked) {
        PauseItem item = panel_item_at(shows.page, x, y);

        if (item != ITEM_NONE) {
            choose(item);
        }
        return;
    }
    if (pressed & PAUSE_BACK) {
        if (shows.page != PAGE_CONTROLS) {
            leave_page();
        } else if (shows.asks_again != ITEM_NONE) {
            shows.asks_again = ITEM_NONE;
        } else {
            close_screen();
        }
        return;
    }
    move(moves_of(held, pressed));
    if (pressed & PAUSE_CHOOSE) {
        choose(shows.chosen);
    }
}

bool pause_update(const nshvc_input *input)
{
    if (open) {
        run_screen(input);
    } else if (controls_pause_pressed()) {
        open_screen(input);
    }
    return open;
}

bool pause_is_up(void)
{
    return open;
}

void pause_draw(void)
{
    if (open) {
        panel_show(&shows);
    } else if (drawn) {
        panel_hide();
    }
    drawn = open;
}
