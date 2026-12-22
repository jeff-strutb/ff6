/*
 * btlgfx_anim_slots_tables.h: the poses and pictures that commands of animation
 * scripts pick, made by tools/convert/btlgfx_anim_slots.py.
 */
#ifndef FF6_BTLGFX_ANIM_SLOTS_TABLES_H
#define FF6_BTLGFX_ANIM_SLOTS_TABLES_H

#include "data/data.h"

enum { WAY_EIGHTHS = 8, DIE_FACES = 8 };

/* The row of poses a member takes by the way he is about to go: eighths of a turn from the direction of a flight; the
   second eight for one who faces the other way. */
typedef struct WayPoses { u8 rows[WAY_EIGHTHS]; } WayPoses;
extern const WayPoses *way_poses;       /* [2]: rows 2 to 5 */
extern const WayPoses *way_poses_b;     /* [2]: rows 0x18 to 0x1B */

/* What is added to a script's pictures for each face of a die. */
extern const u8 *die_face_pictures;     /* DIE_FACES */

#endif
