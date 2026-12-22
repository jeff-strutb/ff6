/*
 * cutscene.h: the four scenes of the cutscene program, for the field's events
 * that show them: the title, the march under the credits, the picture that
 * shrinks away, and the body that breaks in two. The scenes' own insides are in
 * cutscene/scenes.h.
 *
 * A scene takes the whole screen. It resets the picture (picture_reset), puts
 * the caller's frame work aside while it runs and gives it back at the end, and
 * leaves the screen off: who called it puts its own picture up again.
 *
 * The scenes' pictures, by their places in the original's video memory:
 *
 *   scene    place          name                     what it is
 *   title    $0000 to $0FFF title_scene_map          layer 1: sky, logo
 *            $1000 to $17FF title_far_map            layer 2: the far wave
 *            $1800 to $1FFF title_near_map           layer 3: the near wave
 *            $2000          title_near_tiles
 *            $2800          title_far_tiles
 *            $3000 to $6FFF title_scene_tiles
 *            $7000          title_sprite_tiles       bolts and sprite texts
 *   march    $0000 to $3FFF march_ground_map, march_ground_tiles
 *            $4000          march_sky_tiles
 *            $6400          march_sprite_tiles       walkers and snow
 *            $7000          credits_tiles
 *            $7400          credits_map              layer 3
 *            $7C00          march_sky_map            layer 2
 *   shrink   $0000 to $0FFF shrink_map, shrink_tiles
 *   split    $0000          split_map                layer 1
 *            $3000          split_tiles
 *            $6000          split_sprite_tiles       the halves and the flashes
 */
#ifndef FF6_CUTSCENE_H
#define FF6_CUTSCENE_H

#include "system/flow.h"
#include "system/types.h"

/* What menu_request.which holds after a scene: whether the A button ended it (the title and the march only). */
enum { SCENE_RAN_TO_ITS_END = 0, SCENE_CUT_SHORT = 0xFF };

extern bool cutscene_title_shows;       /* the title is on, or the notice before it */

Flow CutsceneDoorFirst(void);           /* the title; it and the march end with all sound stopped */
Flow CutsceneDoorSecond(void);          /* the march through the snow, with the credits */
Flow CutsceneDoorThird(void);           /* the picture that shrinks away */
Flow CutsceneDoorFourth(void);          /* the body that breaks in two */

#endif
