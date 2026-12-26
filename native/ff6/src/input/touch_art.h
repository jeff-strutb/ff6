/*
 * touch_art.h: the pictures of the touch controls (touch.h). They are the game's own: the leader's portrait and he
 * himself as he walks, the light of a save point, the small map of the world, the airship, a chocobo, a battle's shield
 * and blades, and the hand. The few that it has none for are drawn as its menus' signs are (touch_signs.c).
 */
#ifndef FF6_TOUCH_ART_H
#define FF6_TOUCH_ART_H

#include "input/touch.h"
#include "pause/pause_art.h"

/* All that a control's picture depends on. It is compared byte for byte, and what a control does not use stays 0. */
typedef struct TouchLook {
    s32 dot;                            /* pixels */
    u16 text, colours[7];               /* the player's window colours */
    u16 ways;                           /* the stick: a bit for each Action */
    u8 design;
    u8 beat;                            /* which picture of one that moves */
    u8 world;
    bool japanese, held;
    bool opens;                         /* SPOT_HAND: a chest is before the party */
    bool reels;                         /* SPOT_STOP */
    TouchFigure figure;
} TouchLook;

/* Which picture a control shows after so many draws; 0 for one that stands still. */
u8 touch_art_beat(TouchSpot spot, bool held, u32 clock);

/* Each is drawn on an empty screen with its upper left corner there. */
enum { TOUCH_ART_X = 64, TOUCH_ART_Y = 64 };
void touch_art_spot(ArtScreen *screen, TouchSpot spot, const TouchLook *look);
void touch_art_stick(ArtScreen *screen, const TouchLook *look);
void touch_art_knob(ArtScreen *screen, const TouchLook *look);

/* ---- touch_signs.c ---- */

typedef enum TouchSign {
    SIGN_BACK, SIGN_DONE, SIGN_ERASE, SIGN_KEYBOARD, SIGN_LESS, SIGN_MORE, SIGN_CHEST, TOUCH_SIGNS
} TouchSign;
enum { TOUCH_SIGN = 16 };               /* dots, each way */
void touch_sign(ArtScreen *screen, int x, int y, TouchSign sign);

#endif
