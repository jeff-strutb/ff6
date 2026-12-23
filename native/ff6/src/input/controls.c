/* controls.c: the players' keys and controllers, and what each does (controls.h). */
#include <stdio.h>
#include <string.h>

#include "input/controls.h"
#include "input/touch.h"
#include "input/typing.h"
#include "system/game.h"
#include "system/settings.h"

enum { CONTROLLERS = 8, KEY_WORDS = 8, KEYS = 256, CONTROLS = 16, NOBODY_PLAYS = -1 };
enum {
    KEY_TAB = 0x09, KEY_RETURN = 0x0D, KEY_ALT = 0x12, KEY_ESCAPE = 0x1B, KEY_SPACE = 0x20, KEY_LEFT = 0x25,
    KEY_UP = 0x26, KEY_RIGHT = 0x27, KEY_DOWN = 0x28, KEY_F11 = 0x7A, KEY_F12 = 0x7B
};
/* The left stick's directions, beside the buttons' own bits. */
enum { STICK_UP = 1 << 16, STICK_DOWN = 1 << 17, STICK_LEFT = 1 << 18, STICK_RIGHT = 1 << 19 };

/* The stick counts as a direction from half way over, and until it is well back. */
#define STICK_ON 0.5f
#define STICK_OFF 0.35f

typedef struct Controller {
    bool on, is_new;                    /* is_new: since this update */
    u32 seq;
    u32 stick;                          /* STICK_ bits */
    u32 down, before;                   /* buttons and STICK_ bits that count, now and at the last update */
    u32 rest;                           /* those that do not until they are let go */
} Controller;

static const Bindings usual[PLAYERS] = {
    {
        .keys = { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, 'X', 'Z', 'S', 'A', 'Q', 'W', KEY_TAB, KEY_RETURN },
        .controls = { NSHVC_CTL_UP, NSHVC_CTL_DOWN, NSHVC_CTL_LEFT, NSHVC_CTL_RIGHT, NSHVC_CTL_SOUTH, NSHVC_CTL_EAST,
                      NSHVC_CTL_NORTH, NSHVC_CTL_WEST, NSHVC_CTL_LB, NSHVC_CTL_RB, NSHVC_CTL_BACK, NSHVC_CTL_MENU }
    }, {
        .keys = { 'R', 'F', 'D', 'G', 'J', 'K', 'U', 'I', 'Y', 'O', 'L', 'P' },
        .controls = { NSHVC_CTL_UP, NSHVC_CTL_DOWN, NSHVC_CTL_LEFT, NSHVC_CTL_RIGHT, NSHVC_CTL_SOUTH, NSHVC_CTL_EAST,
                      NSHVC_CTL_NORTH, NSHVC_CTL_WEST, NSHVC_CTL_LB, NSHVC_CTL_RB, NSHVC_CTL_BACK, NSHVC_CTL_MENU }
    }
};
Bindings bindings[PLAYERS];

/* What has a fixed meaning on the pause screen. */
static const struct { u8 key; u32 controls; u8 does; } screen_controls[] = {
    { KEY_UP, NSHVC_CTL_UP | STICK_UP, PAUSE_UP },
    { KEY_DOWN, NSHVC_CTL_DOWN | STICK_DOWN, PAUSE_DOWN },
    { KEY_LEFT, NSHVC_CTL_LEFT | STICK_LEFT, PAUSE_LEFT },
    { KEY_RIGHT, NSHVC_CTL_RIGHT | STICK_RIGHT, PAUSE_RIGHT },
    { KEY_RETURN, NSHVC_CTL_SOUTH, PAUSE_CHOOSE },
    { KEY_ESCAPE, NSHVC_CTL_EAST | NSHVC_CTL_MENU, PAUSE_BACK }
};

static u32 keys_down[KEY_WORDS], keys_before[KEY_WORDS];    /* that count, now and at the last update */
static u32 keys_rest[KEY_WORDS];                            /* that do not until they are let go */
static Controller controllers[CONTROLLERS];
static int own[PLAYERS] = { NO_CONTROLLER, NO_CONTROLLER };
static int last_used[PLAYERS] = { NO_CONTROLLER, NO_CONTROLLER };
static u16 held[PLAYERS], held_before[PLAYERS];
static u16 touched, touched_before;     /* on the touch screen */

/* ---- the devices ---- */

static bool key_down(u8 key)
{
    return keys_down[key >> 5] >> (key & 31) & 1;
}

static bool key_pressed(u8 key)
{
    return key_down(key) && !(keys_before[key >> 5] >> (key & 31) & 1);
}

/* What keys do while a name is typed; all others are letters. */
static const struct { u8 key; Action action; } typing_keys[] = {
    { KEY_UP, ACTION_UP }, { KEY_DOWN, ACTION_DOWN }, { KEY_LEFT, ACTION_LEFT }, { KEY_RIGHT, ACTION_RIGHT },
    { KEY_SPACE, ACTION_CONFIRM }, { KEY_TAB, ACTION_NEXT }
};

/* The letters do not count as keys until they are let go. */
static void keep_letters(void)
{
    u32 still[KEY_WORDS] = { [KEY_ESCAPE >> 5] = 1u << (KEY_ESCAPE & 31) };

    for (unsigned i = 0; i < COUNT(typing_keys); i++) {
        still[typing_keys[i].key >> 5] |= 1u << (typing_keys[i].key & 31);
    }
    for (unsigned word = 0; word < KEY_WORDS; word++) {
        keys_rest[word] |= keys_down[word] & ~still[word];
        keys_down[word] &= still[word];
    }
}

/* A key that was tapped between two updates counts as held for one. Alt with Return is the system's own switch between
   full screen and a window. */
static void follow_keys(const nshvc_input *input)
{
    for (unsigned word = 0; word < KEY_WORDS; word++) {
        u32 now = input->keys[word] | input->keys_pressed[word];

        keys_rest[word] &= now;
        keys_before[word] = keys_down[word];
        keys_down[word] = now & ~keys_rest[word];
    }
    if (key_down(KEY_ALT)) {
        keys_down[KEY_RETURN >> 5] &= ~(1u << (KEY_RETURN & 31));
    }
    if (typing_on()) {
        keep_letters();
    }
}

static u32 stick_way(float value, u32 before, u32 low, u32 high)
{
    if (value <= -(before & low ? STICK_OFF : STICK_ON)) {
        return low;
    }
    return value >= (before & high ? STICK_OFF : STICK_ON) ? high : 0;
}

static void follow_controller(const nshvc_input *input, unsigned c)
{
    Controller *controller = &controllers[c];
    u32 now;

    if (!input->controller[c].on) {
        *controller = (Controller){ 0 };
        return;
    }
    controller->is_new = !controller->on || controller->seq != input->controller[c].seq;
    if (controller->is_new) {
        *controller = (Controller){ .on = true, .is_new = true, .seq = input->controller[c].seq };
    }
    controller->stick = stick_way(input->controller[c].lx, controller->stick, STICK_LEFT, STICK_RIGHT)
        | stick_way(input->controller[c].ly, controller->stick, STICK_UP, STICK_DOWN);
    now = input->controller[c].buttons | controller->stick;
    if (controller->is_new) {
        controller->rest = now;
    }
    controller->rest &= now;
    controller->before = controller->down;
    controller->down = now & ~controller->rest;
}

/* Whoever's controller is gone gets the first that is nobody's. */
static void give_controllers(void)
{
    for (unsigned player = 0; player < PLAYERS; player++) {
        if (own[player] != NO_CONTROLLER && (!controllers[own[player]].on || controllers[own[player]].is_new)) {
            own[player] = NO_CONTROLLER;
        }
        if (last_used[player] >= 0
            && (!controllers[last_used[player]].on || controllers[last_used[player]].is_new)) {
            last_used[player] = NO_CONTROLLER;
        }
    }
    for (unsigned player = 0; player < PLAYERS; player++) {
        for (int c = 0; c < CONTROLLERS && own[player] == NO_CONTROLLER; c++) {
            if (controllers[c].on && own[1 - player] != c) {
                own[player] = c;
                last_used[player] = c;
            }
        }
    }
}

/* ---- the players ---- */

static bool plays(unsigned player)
{
    return player == 0 || game.settings.two_pads;
}

static int player_of(int c)
{
    if (!game.settings.two_pads || own[0] == c) {
        return 0;
    }
    return own[1] == c ? 1 : NOBODY_PLAYS;
}

static u16 controller_actions(const Bindings *of, u32 down)
{
    static const u32 stick[] = { STICK_UP, STICK_DOWN, STICK_LEFT, STICK_RIGHT };
    u16 on = 0;

    for (unsigned action = 0; action < ACTIONS; action++) {
        if (down & of->controls[action]) {
            on |= (u16)(1u << action);
        }
    }
    for (unsigned way = 0; way < COUNT(stick); way++) {
        if (down & stick[way]) {
            on |= (u16)(1u << (ACTION_UP + way));
        }
    }
    return on;
}

static u16 key_actions(unsigned player)
{
    u16 on = 0;

    if (typing_on()) {
        for (unsigned i = 0; i < COUNT(typing_keys) && player == 0; i++) {
            if (key_down(typing_keys[i].key)) {
                on |= (u16)(1u << typing_keys[i].action);
            }
        }
        return on;
    }
    for (unsigned action = 0; action < ACTIONS; action++) {
        if (key_down(bindings[player].keys[action])) {
            on |= (u16)(1u << action);
        }
    }
    return on;
}

static u16 player_actions(unsigned player)
{
    u16 on;

    if (!plays(player)) {
        return 0;
    }
    on = key_actions(player);
    for (int c = 0; c < CONTROLLERS; c++) {
        if (player_of(c) == (int)player) {
            on |= controller_actions(&bindings[player], controllers[c].down);
        }
    }
    return on;
}

/* A key or a button of a controller puts the touch controls away. */
static void note_device(unsigned player, int device)
{
    last_used[player] = device;
    touch_put_away();
}

/* Which device each player has just used. The pause screen's fixed keys count as player 1's. */
static void note_devices(void)
{
    for (unsigned i = 0; i < COUNT(screen_controls); i++) {
        if (key_pressed(screen_controls[i].key)) {
            note_device(0, NO_CONTROLLER);
        }
    }
    for (unsigned player = 0; player < PLAYERS; player++) {
        for (unsigned action = 0; action < ACTIONS; action++) {
            if (key_pressed(bindings[player].keys[action])) {
                note_device(player, NO_CONTROLLER);
            }
        }
    }
    for (int c = 0; c < CONTROLLERS; c++) {
        int player = player_of(c);

        if (player != NOBODY_PLAYS && (controllers[c].down & ~controllers[c].before) != 0) {
            note_device((unsigned)player, c);
        }
    }
}

void controls_read(const nshvc_input *input)
{
    typing_read(input);
    follow_keys(input);
    for (unsigned c = 0; c < CONTROLLERS; c++) {
        follow_controller(input, c);
    }
    give_controllers();
    touch_read(input);
    note_devices();
    for (unsigned player = 0; player < PLAYERS; player++) {
        held_before[player] = held[player];
        held[player] = player_actions(player);
    }
    touched_before = touched;
    touched = touch_held();
}

void controls_let_go(void)
{
    for (unsigned word = 0; word < KEY_WORDS; word++) {
        keys_rest[word] |= keys_down[word];
        keys_down[word] = 0;
    }
    for (unsigned c = 0; c < CONTROLLERS; c++) {
        controllers[c].rest |= controllers[c].down;
        controllers[c].down = 0;
    }
    touch_let_go();
    memset(held, 0, sizeof held);
    touched = 0;
}

u16 controls_held(unsigned player)
{
    return held[player];
}

bool controls_escape_pressed(void)
{
    return key_pressed(KEY_ESCAPE);
}

bool controls_pause_pressed(void)
{
    u16 pressed = (held[0] & (u16)~held_before[0]) | (held[1] & (u16)~held_before[1])
        | (touched & (u16)~touched_before);

    return controls_escape_pressed() || (pressed >> ACTION_PAUSE & 1);
}

/* ---- changing them ---- */

/* The keys an action can have: not Escape, which always pauses, nor the system's own. */
static bool key_can_be_used(unsigned key)
{
    enum { MOUSE_BUTTONS = 0x07, NO_KEY = 0xFF };

    return key > MOUSE_BUTTONS && key < NO_KEY && key != KEY_ALT && key != KEY_ESCAPE && key != KEY_F11
        && key != KEY_F12;
}

void controls_bind_key(unsigned player, Action action, u8 key)
{
    u8 had = bindings[player].keys[action];

    for (unsigned other = 0; other < PLAYERS; other++) {
        for (unsigned a = 0; a < ACTIONS; a++) {
            if (bindings[other].keys[a] == key) {
                bindings[other].keys[a] = had;
            }
        }
    }
    bindings[player].keys[action] = key;
    last_used[player] = NO_CONTROLLER;
}

void controls_bind_control(unsigned player, Action action, u16 control)
{
    u16 had = bindings[player].controls[action];

    for (unsigned a = 0; a < ACTIONS; a++) {
        if (bindings[player].controls[a] == control) {
            bindings[player].controls[a] = had;
        }
    }
    bindings[player].controls[action] = control;
}

void controls_start(void)
{
    memcpy(bindings, usual, sizeof bindings);
}

/* One after the other, so that a usual key the other player has taken comes back and leaves him another. */
void controls_defaults(unsigned player)
{
    int device = last_used[player];

    for (unsigned action = 0; action < ACTIONS; action++) {
        controls_bind_key(player, (Action)action, usual[player].keys[action]);
        controls_bind_control(player, (Action)action, usual[player].controls[action]);
    }
    last_used[player] = device;
}

bool controls_valid(const Bindings of[PLAYERS])
{
    bool taken[KEYS] = { false };

    for (unsigned player = 0; player < PLAYERS; player++) {
        u16 buttons_taken = 0;

        for (unsigned action = 0; action < ACTIONS; action++) {
            u8 key = of[player].keys[action];
            u16 control = of[player].controls[action];

            if (!key_can_be_used(key) || taken[key]) {
                return false;
            }
            if (control == 0 || (control & (control - 1)) != 0 || (buttons_taken & control) != 0) {
                return false;
            }
            taken[key] = true;
            buttons_taken |= control;
        }
    }
    return true;
}

/* While a player has no controller, any will do to choose his buttons with. */
static bool may_choose_with(unsigned player, int c)
{
    if (player == 0) {
        return player_of(c) == 0;
    }
    return own[player] == c || own[player] == NO_CONTROLLER;
}

bool controls_caught(unsigned player, u8 *key, u16 *control)
{
    *key = 0;
    *control = 0;
    for (unsigned k = 0; k < KEYS && settings_has_window(); k++) {
        if (key_can_be_used(k) && key_pressed((u8)k)) {
            *key = (u8)k;
            return true;
        }
    }
    for (int c = 0; c < CONTROLLERS; c++) {
        u32 pressed = controllers[c].down & ~controllers[c].before;

        for (unsigned b = 0; b < CONTROLS && may_choose_with(player, c); b++) {
            if (pressed >> b & 1) {
                *control = (u16)(1u << b);
                last_used[player] = c;
                return true;
            }
        }
    }
    return false;
}

/* ---- for the pause screen ---- */

static bool fixed_on_screen(u8 key)
{
    for (unsigned i = 0; i < COUNT(screen_controls); i++) {
        if (screen_controls[i].key == key) {
            return true;
        }
    }
    return false;
}

u8 controls_screen_held(void)
{
    static const struct { Action action; u8 does; } by_binding[] = {
        { ACTION_CONFIRM, PAUSE_CHOOSE }, { ACTION_CANCEL, PAUSE_BACK }, { ACTION_PAUSE, PAUSE_BACK }
    };
    u32 down = 0;
    u8 on = 0;

    for (unsigned c = 0; c < CONTROLLERS; c++) {
        down |= controllers[c].down;
    }
    for (unsigned i = 0; i < COUNT(screen_controls); i++) {
        if (key_down(screen_controls[i].key) || (down & screen_controls[i].controls) != 0) {
            on |= screen_controls[i].does;
        }
    }
    for (unsigned player = 0; player < PLAYERS; player++) {
        for (unsigned i = 0; i < COUNT(by_binding) && plays(player); i++) {
            u8 key = bindings[player].keys[by_binding[i].action];

            if (!fixed_on_screen(key) && key_down(key)) {
                on |= by_binding[i].does;
            }
        }
    }
    return on;
}

bool controls_can_change(unsigned player)
{
    return settings_has_window() || own[player] != NO_CONTROLLER;
}

int controls_controller(unsigned player)
{
    if (!settings_has_window() && own[player] != NO_CONTROLLER && last_used[player] < 0) {
        return own[player];
    }
    return last_used[player];
}

static void control_name(int c, u16 control, char *text, size_t size)
{
    const char *label = nshvc_controller_label((uint32_t)c, control);
    unsigned number = 1;

    while (control >> number != 0) {
        number++;
    }
    if (label[0] != '\0') {
        snprintf(text, size, "%s", label);
    } else {
        snprintf(text, size, "Button %u", number);
    }
}

void controls_name(unsigned player, Action action, char *text, size_t size)
{
    u8 key = bindings[player].keys[action];
    int device = controls_controller(player);

    if (device != NO_CONTROLLER) {
        control_name(device, bindings[player].controls[action], text, size);
    } else if (nshvc_key_name(key)[0] != '\0') {
        snprintf(text, size, "%s", nshvc_key_name(key));
    } else {
        snprintf(text, size, "Key %u", (unsigned)key);
    }
}
