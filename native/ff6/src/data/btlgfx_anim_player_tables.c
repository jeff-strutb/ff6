/* btlgfx_anim_player_tables.c: the sections of btlgfx_anim_player_tables.h. */
#include "data/btlgfx_anim_player_tables.h"

const AnimationRecord *animation_records;
const WeaponAnimation *weapon_animations;
const WeaponAnimation *weapon_animations_second;
const AnimPictures *anim_pictures;
const u8 *anim_scripts;
const u32 *anim_frame_starts;
const FramePart *anim_frame_parts;
const TileUse *anim_tile_list;
const Tile *anim_tiles;
const SharedFrames *shared_frames;
const u16 (*short_colours)[8];

void data_bind_btlgfx_anim_player(void)
{
    DATA_BIND(animation_records, "animation_records", ANIMATION_RECORDS);
    DATA_BIND(weapon_animations, "weapon_animations", WEAPON_ANIMATIONS);
    DATA_BIND(weapon_animations_second, "weapon_animations_second", WEAPON_ANIMATIONS_SECOND);
    DATA_BIND(anim_pictures, "anim_pictures", ANIMATIONS);
    DATA_BIND(anim_scripts, "anim_scripts", ANIM_SCRIPT_BYTES);
    DATA_BIND(anim_frame_starts, "anim_frame_starts", ANIM_FRAMES_ALL + 1);
    DATA_BIND(anim_frame_parts, "anim_frame_parts", 0);
    DATA_BIND(anim_tile_list, "anim_tile_list", 0);
    DATA_BIND(anim_tiles, "anim_tiles", 0);
    DATA_BIND(shared_frames, "shared_frames", SHARED_ANIMATIONS);
    DATA_BIND(short_colours, "short_colours", SHORT_COLOURS);
}
