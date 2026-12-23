/*
 * controls.h: the two players' controls. Each player has keys and a controller of his own, and every action of the game
 * has one key and one controller button, which the pause screen changes (pause/pause.h) and the settings keep
 * (system/settings.h).
 *
 * Controllers belong to players in the order they were connected: the first is player 1's, the second player 2's, and
 * whoever has one keeps it until it is disconnected. While the game is played by one (its own setting, Config:
 * Controller), all of them are player 1's. The left stick always moves, whatever the buttons do.
 *
 * What is held on a controller as it appears, or as the pause screen closes, does not count until it is let go.
 *
 * Where there is a touch screen, player 1 has the controls on it too (input/touch.h).
 */
#ifndef FF6_CONTROLS_H
#define FF6_CONTROLS_H

#include "nshvc/nshvc.h"
#include "system/types.h"

enum { PLAYERS = 2 };

/* What a player can do. */
typedef enum Action {
    ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT,
    ACTION_CONFIRM,                     /* A: and talk, look, go forward on a mount */
    ACTION_CANCEL,                      /* B: and get off a mount; held on a map, dash */
    ACTION_MENU,                        /* X: in a battle the next member */
    ACTION_PARTY,                       /* Y: the other party; in a battle the member before */
    ACTION_PREVIOUS, ACTION_NEXT,       /* L, R: pages and members; both held run from a battle */
    ACTION_MAP,                         /* Start: the small map of the world, and the end of naming or of forming
                                           parties */
    ACTION_PAUSE,                       /* the pause screen; the game itself knows nothing of it */
    ACTIONS
} Action;

typedef struct Bindings {
    u8 keys[ACTIONS];                   /* nshvc_key: no two the same, of either player */
    u16 controls[ACTIONS];              /* one NSHVC_CTL_ bit: no two the same */
} Bindings;
extern Bindings bindings[PLAYERS];

void controls_start(void);                            /* the usual ones for both, before the settings are read */
void controls_read(const nshvc_input *input);           /* once an update, before all else */
void controls_let_go(void);                             /* nothing held now counts until it is let go */

/* A bit for each Action; none for player 2 while one plays. What the touch controls hold is touch_held. */
u16 controls_held(unsigned player);
bool controls_pause_pressed(void);                      /* Escape, or an ACTION_PAUSE, the touch controls' too */

/* ---- changing them ---- */

void controls_defaults(unsigned player);
/* Whoever had the key or the button before gets the one this action had. */
void controls_bind_key(unsigned player, Action action, u8 key);
void controls_bind_control(unsigned player, Action action, u16 control);
bool controls_valid(const Bindings of[PLAYERS]);        /* whether a file's can be used */
/* Whether a key, or a button on a controller this player may use, has just gone down that an action can have. The one
   that has not is 0. */
bool controls_caught(unsigned player, u8 *key, u16 *control);

/* ---- for the pause screen ---- */

/* What moves about on that screen, whatever the players' controls are: the arrows, Return and Escape; each controller's
   cross, left stick, bottom button, right button and menu button. Beside them the keys of ACTION_CONFIRM, ACTION_CANCEL
   and ACTION_PAUSE do what they say, where they are none of the keys above. */
enum {
    PAUSE_UP = 1, PAUSE_DOWN = 2, PAUSE_LEFT = 4, PAUSE_RIGHT = 8, PAUSE_CHOOSE = 16, PAUSE_BACK = 32,
    PAUSE_DIRECTIONS = 15
};
u8 controls_screen_held(void);
bool controls_escape_pressed(void);

/* Whether a player has any to see and change: on a computer always, on a phone or tablet while he has a controller. */
bool controls_can_change(unsigned player);
enum { NO_CONTROLLER = -1 };
/* The controller he played with last; NO_CONTROLLER: his keys. On a phone or a tablet it is his own as long as he
   has one, since only its buttons can be changed there. */
int controls_controller(unsigned player);
/* The name of what does an action, on the device he played with last. */
void controls_name(unsigned player, Action action, char *text, size_t size);

#endif
