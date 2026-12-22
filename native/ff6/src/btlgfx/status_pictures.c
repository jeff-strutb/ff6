/* status_pictures.c: the members' pictures, poses and signs as their states change them. */
#include <string.h>

#include "btlgfx/btlgfx_party.h"

/* Rows of member_pose_rows. */
enum { ROW_LIES = 1, ROW_STANDS = 6, ROW_CASTS = 9, ROW_KNEELS = 10, ROW_MUDDLED = 37 };

u8 status_picture_turn;
bool member_change_busy;
static u8 member_look_shown[MEMBERS];   /* $7B6C: the look he has */
static bool member_outlined[MEMBERS];   /* $7B70: his poses are outlines */

/*
 * @routine C1:2F21 BattleGfxPickStatusSign
 * WHAT IT DOES: The sign over a member's head: that of the first of his states that has one.
 */
static StatusSign BattleGfxPickStatusSign(States states)
{
    if ((states & STATE_SLEEP) != 0) {
        return SIGN_ASLEEP;
    }
    if ((states & STATE_MUDDLE) != 0) {
        return SIGN_MUDDLED;
    }
    if ((states & (STATE_BERSERK | STATE_RAGE)) != 0) {
        return SIGN_BERSERK;
    }
    if ((states & STATE_POISON) != 0) {
        return SIGN_POISON;
    }
    if ((states & STATE_DARK) != 0) {
        return SIGN_DARK;
    }
    return (states & STATE_MUTE) != 0 ? SIGN_MUTE : NO_SIGN;
}

/*
 * @routine C1:306E BattleGfxPickStatusPose
 * WHAT IT DOES: The row of poses a member goes through when nothing is asked of him: that of the first of his states
 * that has one, else the one for the command he has been given.
 */
static u8 BattleGfxPickStatusPose(const MemberFigure *figure)
{
    States states = figure->states;

    if ((states & STATE_WOUND) != 0) {
        return ROW_LIES;
    }
    if ((states & STATE_SLEEP) != 0) {
        return ROW_KNEELS;
    }
    if ((states & STATE_MUDDLE) != 0) {
        return ROW_MUDDLED;
    }
    if ((states & STATE_CONTROLS) != 0) {
        return ROW_CASTS;
    }
    if ((states & (STATE_POISON | STATE_NEAR_DEATH)) != 0) {
        return ROW_KNEELS;
    }
    return figure->act_pose != 0 ? figure->act_pose : ROW_STANDS;
}

/* The look he has now. Nobody is changed where nobody is shown running. */
static u8 look_for_states(u8 member, States states)
{
    if (!battle_record.no_running) {
        if ((states & STATE_MORPH) != 0) {
            return LOOK_MORPH;
        }
        if ((states & STATE_IMP) != 0) {
            return LOOK_IMP;
        }
    }
    return member_looks[member].picture;
}

/*
 * @routine C1:3103 BattleGfxOutlinePicture
 * WHAT IT DOES: Leaves only the outline of a member's poses: the dots of colour 1.
 */
static void BattleGfxOutlinePicture(u8 member)
{
    enum { OUTLINE = 1 };

    for (u8 pose = 0; pose < LOOK_POSES; pose++) {
        for (u8 tile = 0; tile < 8; tile++) {
            Tile *at = &member_poses[member][pose].tiles[tile / 2][tile % 2];

            for (u8 dot = 0; dot < 64; dot++) {
                if (at->dots[dot / 8][dot % 8] != OUTLINE) {
                    at->dots[dot / 8][dot % 8] = 0;
                }
            }
        }
    }
}

/*
 * @routine C1:2F76 BattleGfxShowStatusPicture
 * @routine C1:2F72 BattleGfxShowStatusPictureFar
 * @routine C1:304D BattleGfxKeepOldPicture
 * @routine C1:3154 BattleGfxUnpackMemberPicture
 * WHAT IT DOES: Brings one member's figure in line with his states, a member a call in turn: the look of the imp or of
 * the morphed form, the outline alone when he has vanished, his pose and the sign over his head.
 * HOW: Nothing while an earlier change of his goes on. Vanishing and coming back take a while: the old pictures are put
 * aside for it, so only one member at a time can be in such a change. Last, his states become those that are shown.
 */
void BattleGfxShowStatusPicture(void)
{
    enum { CHANGE_LINES = 0x1E };
    u8 member = status_picture_turn % MEMBERS;
    MemberFigure *figure = &member_figures[member];
    bool vanished = !battle_record.no_running && (figure->states & STATE_VANISH) != 0;
    u8 look;

    status_picture_turn++;
    if (figure->change_count != 0) {
        return;
    }
    look = look_for_states(member, figure->states);
    if (member_look_shown[member] != look) {
        member_look_shown[member] = look;
        BattleGfxLoadLook(member, look);
        member_outlined[member] = false;
    }
    if (vanished != member_outlined[member] && !member_change_busy) {
        member_change_busy = true;
        memcpy(poses_before_change, member_poses[member], sizeof poses_before_change);
        if (vanished) {
            BattleGfxOutlinePicture(member);
        } else {
            BattleGfxLoadLook(member, look);
        }
        member_outlined[member] = vanished;
        figure->change_count = CHANGE_LINES;
    }
    figure->usual_pose_row = BattleGfxPickStatusPose(figure);
    figure->status_sign = BattleGfxPickStatusSign(figure->states);
    figure->states_shown = figure->states;
}

void status_pictures_forget(void)
{
    member_change_busy = false;
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].change_count = 0;
        member_look_shown[member] = member_looks[member].picture;
        member_outlined[member] = false;
        BattleGfxLoadLook(member, member_look_shown[member]);
    }
}

void status_pictures_start(void)
{
    status_picture_turn = 0;
    member_change_busy = false;
    for (u8 member = 0; member < MEMBERS; member++) {
        member_look_shown[member] = 0;
        member_outlined[member] = false;
    }
}
