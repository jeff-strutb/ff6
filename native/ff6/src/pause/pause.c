/* pause.c: the pause screen: when it opens and closes, moving about on it, and what choosing does (pause.h). */
#include <stdlib.h>

#include "input/controls.h"
#include "input/touch.h"
#include "pause/pause.h"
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

static void find_chosen(unsigned *line, unsigned *place)
{
    PauseItem items[PANEL_LINE_ITEMS];

    for (*line = 0; *line < PANEL_LINES; (*line)++) {
        unsigned count = panel_line(shows.page, *line, items);

        for (*place = 0; *place < count; (*place)++) {
            if (items[*place] == shows.chosen) {
                return;
            }
        }
    }
    *line = 0;
    *place = 0;
}

static void move_across(int by)
{
    PauseItem items[PANEL_LINE_ITEMS];
    unsigned line, place, count;

    find_chosen(&line, &place);
    count = panel_line(shows.page, line, items);
    shows.chosen = items[(place + count + (unsigned)by) % count];
}

/* To the next line that has anything, and there to what is nearest. */
static void move_down(int by)
{
    PauseItem items[PANEL_LINE_ITEMS], nearest;
    unsigned line, place, count;
    int left = panel_left(shows.chosen);

    find_chosen(&line, &place);
    do {
        line = (line + PANEL_LINES + (unsigned)by) % PANEL_LINES;
        count = panel_line(shows.page, line, items);
    } while (count == 0);
    nearest = items[0];
    for (unsigned i = 1; i < count; i++) {
        if (abs(panel_left(items[i]) - left) < abs(panel_left(nearest) - left)) {
            nearest = items[i];
        }
    }
    shows.chosen = nearest;
}

static void move(u8 moves)
{
    if (moves == 0) {
        return;
    }
    shows.asks_again = ITEM_NONE;
    shows.says = SAYS_NOTHING;
    if (moves & PAUSE_UP) {
        move_down(-1);
    } else if (moves & PAUSE_DOWN) {
        move_down(1);
    } else {
        move_across(moves & PAUSE_LEFT ? -1 : 1);
    }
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

/* From the quick save's page back to where the screen was. */
static void leave_page(void)
{
    go_to(PAGE_CONTROLS, shows.page == PAGE_SAVE ? ITEM_SAVE : shows.page == PAGE_LOAD ? ITEM_LOAD : ITEM_RESUME);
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
    case ITEM_YES:
        answer_yes();
        break;
    case ITEM_NO:
        leave_page();
        break;
    case ITEM_WINDOW:
        settings_switch_full_screen();
        break;
    case ITEM_LANGUAGE:
        settings_switch_language();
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
    case ITEM_PLAYER_1:
    case ITEM_PLAYER_2:
        shows.player = item - ITEM_PLAYER_1;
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
    if (shows.page == PAGE_SAVED) {
        if (clicked || (pressed & (PAUSE_CHOOSE | PAUSE_BACK))) {
            leave_page();
        }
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
