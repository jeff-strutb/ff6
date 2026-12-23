/* btlgfx_party_tables.c: the sections of btlgfx_party_tables.h. */
#include "data/btlgfx_party_tables.h"

const BattleFormation *battle_formations;
const PartyBattle *party_battles;
const u8 (*member_lines)[MEMBERS];
const bool (*member_mirrored)[MEMBERS];
const bool (*member_faces_right)[MEMBERS];
const s16 (*member_ground_places)[MEMBERS];
const s16 (*back_row_steps)[MEMBERS];
const bool *opening_scene_first;
const u8 *battle_songs;
const s8 *shake_steps;
const PosePicture (*look_poses)[LOOK_POSES];
const u8 *look_colour_set;
const u8 (*member_pose_rows)[POSE_STEPS];
const SpritePart (*member_layouts)[2][2];
const SpritePart (*sign_parts)[SIGN_PARTS];
const u16 *sign_mirror_shift;
const s8 *float_heights;
const Tile *shared_battle_tiles;
const ArmourPicture *armour_pictures;
const u8 (*armour_steps)[4];
const SpritePart *armour_sprites;
const u16 (*party_shared_colours)[4];
const u16 *spare_palette_colours;
const u16 *petrify_colours;
const u16 *freeze_colours;
const u16 (*status_skin_colours)[2];
const u16 *glow_colours;
const u8 *glow_member_step;
const Blitz *blitzes;
const Buttons *blitz_buttons;

void data_bind_btlgfx_party(void)
{
    DATA_BIND(battle_formations, "battle_formations", BATTLE_FORMATIONS);
    DATA_BIND(party_battles, "party_battles", PARTY_BATTLES);
    DATA_BIND(member_lines, "member_lines", MEMBER_LINE_ROWS);
    DATA_BIND(member_mirrored, "member_mirrored", SIDES_STANDS);
    DATA_BIND(member_faces_right, "member_faces_right", SIDES_STANDS);
    DATA_BIND(member_ground_places, "member_ground_places", SIDES_STANDS);
    DATA_BIND(back_row_steps, "back_row_steps", SIDES_STANDS);
    DATA_BIND(opening_scene_first, "opening_scene_first", 16);
    DATA_BIND(battle_songs, "battle_songs", BATTLE_SONGS);
    DATA_BIND(shake_steps, "shake_steps", 17);
    DATA_BIND(look_poses, "look_poses", LOOKS);
    DATA_BIND(look_colour_set, "look_colour_set", LOOKS);
    DATA_BIND(member_pose_rows, "member_pose_rows", POSE_ROWS);
    DATA_BIND(member_layouts, "member_layouts", 4);
    DATA_BIND(sign_parts, "sign_parts", 2);
    DATA_BIND(sign_mirror_shift, "sign_mirror_shift", SIGN_SHIFTS);
    DATA_BIND(float_heights, "float_heights", 8);
    DATA_BIND(shared_battle_tiles, "shared_battle_tiles", SHARED_TILES);
    DATA_BIND(armour_pictures, "armour_pictures", ARMOUR_PICTURES);
    DATA_BIND(armour_steps, "armour_steps", 4);
    DATA_BIND(armour_sprites, "armour_sprites", MEMBERS);
    DATA_BIND(party_shared_colours, "party_shared_colours", MEMBERS);
    DATA_BIND(spare_palette_colours, "spare_palette_colours", 12);
    DATA_BIND(petrify_colours, "petrify_colours", 11);
    DATA_BIND(freeze_colours, "freeze_colours", 11);
    DATA_BIND(status_skin_colours, "status_skin_colours", SKIN_COLOURS);
    DATA_BIND(glow_colours, "glow_colours", GLOWS);
    DATA_BIND(glow_member_step, "glow_member_step", MEMBERS);
    DATA_BIND(blitzes, "blitzes", BLITZES);
    DATA_BIND(blitz_buttons, "blitz_buttons", BLITZ_CODES);
}
