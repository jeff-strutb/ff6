/* btlgfx_anim_slots_tables.c: the sections of btlgfx_anim_slots_tables.h. */
#include "data/btlgfx_anim_slots_tables.h"

const WayPoses *way_poses;
const WayPoses *way_poses_b;
const u8 *die_face_pictures;

void data_bind_btlgfx_anim_slots(void)
{
    DATA_BIND(way_poses, "way_poses", 2);
    DATA_BIND(way_poses_b, "way_poses_b", 2);
    DATA_BIND(die_face_pictures, "die_face_pictures", DIE_FACES);
}
