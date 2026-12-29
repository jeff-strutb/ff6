/* party_pictures.c: the members' pictures: loading a look, and putting together the pose that is shown. */
#include <string.h>

#include "btlgfx/btlgfx_party.h"
#include "data/btlgfx_effects_tables.h"

PosePicture member_poses[MEMBERS][LOOK_POSES];
PosePicture poses_before_change[LOOK_POSES];
u16 member_colours_plain[MEMBERS][12];
bool countdown_mirrored[MEMBERS];
Tile countdown_tiles[MEMBERS][2][2];

static PosePicture built_poses[MEMBERS];        /* $7F:A000: as each member is to be seen */

/*
 * @routine C1:36DF BattleGfxBuildPose
 * @routine C1:3744 BattleGfxBuildWholePose
 * @routine C1:3797 BattleGfxBuildPoseBorder4
 * @routine C1:37E4 BattleGfxBuildPoseBorder3
 * @routine C1:3831 BattleGfxBuildPoseBorder2
 * @routine C1:387E BattleGfxBuildPoseBorder1
 * @routine C1:38CF BattleGfxCopyBorderPiece
 * WHAT IT DOES: Puts together one member's pose as it is to be seen.
 * HOW: While he vanishes or comes back his picture as it was before is still below and the new one comes in from the
 * top, two lines at a time: change_count is how many of the 32 lines are still old. In the armour his lowest tiles are
 * empty: his legs are inside it. The count over a doomed member takes the place of the upper two tiles.
 */
static void BattleGfxBuildPose(u8 member, u8 pose)
{
    enum { TILE_ROWS = 4, POSE_LINES = 32 };
    PosePicture *built = &built_poses[member];
    u8 lines_before = member_figures[member].change_count;

    for (u8 row = 0; row < TILE_ROWS; row++) {
        if (row == TILE_ROWS - 1 && member_in_armour(member)) {
            memset(built->tiles[row], 0, sizeof built->tiles[row]);
            break;
        }
        for (u8 line = 0; line < 8; line++) {
            bool before = row * 8 + line >= POSE_LINES - lines_before;
            const PosePicture *from = before ? &poses_before_change[pose] : &member_poses[member][pose];

            for (u8 side = 0; side < 2; side++) {
                memcpy(built->tiles[row][side].dots[line], from->tiles[row][side].dots[line], 8);
            }
        }
    }
    if (member_panels[member].countdown != 0) {
        built->tiles[0][0] = countdown_tiles[member][countdown_mirrored[member]][0];
        built->tiles[0][1] = countdown_tiles[member][countdown_mirrored[member]][1];
    }
}

/*
 * @routine C1:369F BattleGfxUpdatePoses
 * WHAT IT DOES: Puts together the picture of each member whose pose has changed, and every eighth step of his movement
 * in any case. The mirrored poses are the plain ones' pictures.
 */
void BattleGfxUpdatePoses(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        MemberFigure *figure = &member_figures[member];

        if (((figure->step_count - 1) & 7) == 0 || figure->pose != figure->pose_built) {
            figure->pose_built = figure->pose;
            BattleGfxBuildPose(member, figure->pose >= POSES_MIRRORED ? figure->pose - POSES_MIRRORED : figure->pose);
        }
    }
}

/*
 * @routine C1:09DE BattleGfxSendFigureQuarter
 * WHAT IT DOES: Puts a member's pose among the sprites' tiles: the upper 16 dots and beside them the lower.
 */
void BattleGfxSendFigureQuarter(u8 member)
{
    enum { ACROSS = 4, ROW = 16 };
    u16 to = TILES_SPRITES + SPRITE_TILES_POSES + member * ACROSS;
    const PosePicture *pose = &built_poses[member];

    battle_tiles_write(to, pose->tiles[0], 2);
    battle_tiles_write(to + ROW, pose->tiles[1], 2);
    battle_tiles_write(to + 2, pose->tiles[2], 2);
    battle_tiles_write(to + ROW + 2, pose->tiles[3], 2);
}

/*
 * @routine C1:3D40 BattleGfxLoadLook
 * WHAT IT DOES: Gives a member the poses and the colours of a look. His pose is put together anew.
 * HOW: Character 1 in look 14 has the first set of colours once event flag 0x103 is set.
 */
void BattleGfxLoadLook(u8 member, u8 look)
{
    enum { CHANGING_CHARACTER = 1, CHANGING_LOOK = 0x0E, FLAG_OTHER_COLOURS = 0x103 };
    const MemberLook *who = &member_looks[member];
    u8 set;

    if (who->character == NOBODY) {
        return;
    }
    memcpy(member_poses[member], look_poses[look], sizeof member_poses[member]);
    set = look_colour_set[look];
    if (who->picture == CHANGING_LOOK && who->character == CHANGING_CHARACTER && event_flag(FLAG_OTHER_COLOURS)) {
        set = 0;
    }
    if (member_colours_of(member) == member) {
        memcpy(member_colours_plain[member], look_colours[set], sizeof member_colours_plain[member]);
    }
    member_figures[member].pose_built++;
}

/*
 * @routine C1:3E4A BattleGfxLoadSharedSpriteColours
 * WHAT IT DOES: Loads the last four colours of the members' palettes, which are not their own.
 */
void BattleGfxLoadSharedSpriteColours(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        memcpy(&battle_colours[COLOURS_MEMBERS + 16 * member + 12], party_shared_colours[member],
               sizeof party_shared_colours[member]);
    }
}

void party_pictures_start(void)
{
    memset(member_poses, 0, sizeof member_poses);
    memset(poses_before_change, 0, sizeof poses_before_change);
    memset(member_colours_plain, 0, sizeof member_colours_plain);
    memset(countdown_mirrored, 0, sizeof countdown_mirrored);
    memset(countdown_tiles, 0, sizeof countdown_tiles);
    memset(built_poses, 0, sizeof built_poses);
}
