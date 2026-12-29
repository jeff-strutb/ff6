/* party_stand.c: where the party stands on the battlefield, and setting it out when a formation begins. */
#include <string.h>

#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "system/game.h"

u8 spare_sprite_palette;
static u8 colours_shared_by, colours_shared_with;       /* NOBODY: every member has his own */

/*
 * @routine C1:3A84 BattleGfxGroundToScreen
 * WHAT IT DOES: Where on the screen a place on the ground is: the nearer the line is to the bottom of the screen, the
 * further apart things stand.
 * HOW: The ground goes round after 512, and 104 lines after the end of the picture the distances begin anew: members
 * who wait below the picture until a scene brings them have their places by that.
 */
static s16 BattleGfxGroundToScreen(s16 ground_x, s16 line)
{
    enum { GROUND_WIDTH = 0x200, LINES_ABOVE = 104, SCREEN_MIDDLE = 120 };
    s32 way = (ground_x & (GROUND_WIDTH - 1)) - GROUND_MIDDLE;
    s32 spread = (u8)(line + LINES_ABOVE);
    s32 across = way < 0 ? -1 - (((-1 - way) * spread) >> 8) : (way * spread) >> 8;

    return (s16)(across + SCREEN_MIDDLE);
}

/*
 * @routine C1:3A23 BattleGfxPlaceParty
 * WHAT IT DOES: Turns each member's place across the ground into a place on the screen, if it has changed.
 */
void BattleGfxPlaceParty(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        MemberFigure *figure = &member_figures[member];

        if (figure->ground_x != figure->ground_x_shown) {
            figure->ground_x_shown = figure->ground_x;
            figure->x = BattleGfxGroundToScreen(figure->ground_x, figure->y);
        }
    }
}

/* His figure as it is before anything has happened to it, in the place the way of standing gives him. */
static void set_out_member(u8 member)
{
    enum { PALETTE_FIRST = 4, ROW_STANDS = 6, STEPS_APART = 2 };
    enum { BACKGROUND_OWN_LINES = 0x2C, LINES_ITS_OWN = 4 };
    enum { FORMATION_A = 0x23E, FORMATION_B = 0x23F, FORMATION_LINE = 104 };
    MemberFigure *figure = &member_figures[member];
    const GivenPlace *place = &member_places_given[member];
    u16 formation = battle_request.formation;
    bool turned = (members_turned_round & 1u << member) != 0;

    figure->facing_right = member_faces_right[sides_stand][member] != turned;
    figure->mirrored = member_mirrored[sides_stand][member] != turned;
    figure->upside_down = false;
    figure->ground_x = member_ground_places[sides_stand][member];
    if (member_looks[member].back_row) {
        figure->ground_x = (s16)(figure->ground_x + back_row_steps[sides_stand][member]);
    }
    figure->y = member_lines[battle_background_shown == BACKGROUND_OWN_LINES ? LINES_ITS_OWN : sides_stand][member];
    if (member == 0 && (formation == FORMATION_A || formation == FORMATION_B)) {
        figure->y = FORMATION_LINE;
    }
    if (place->given) {
        figure->ground_x = place->ground_x;
        figure->y = place->y;
    }
    figure->ground_x_shown = (s16)(figure->ground_x + 1);       /* so that his place on the screen is worked out */
    figure->leap_x = 0;
    figure->leap_y = 0;
    figure->shift_x = 0;
    figure->shift_y = 0;

    figure->palette = PALETTE_FIRST + member;
    figure->priority = PRIORITY_OVER;
    figure->usual_pose_row = ROW_STANDS;
    figure->asked_pose_row = ROW_NOT_ASKED;
    figure->forced_pose = POSE_NOT_FORCED;
    figure->act_pose = 0;
    figure->pose = 0;
    figure->step_count = STEPS_APART * member;
    figure->fast_steps = false;
    figure->status_sign = NO_SIGN;
    figure->float_held = false;
}

u8 member_colours_of(u8 member)
{
    return member == colours_shared_by ? colours_shared_with : member;
}

/* Two who look the same get one palette. The one that is free for it, or the first member's if no two do. */
static u8 share_colours(void)
{
    for (u8 one = 0; one < MEMBERS; one++) {
        for (u8 other = one + 1; other < MEMBERS; other++) {
            if (member_looks[one].picture == member_looks[other].picture) {
                colours_shared_by = other;
                colours_shared_with = one;
                member_figures[other].palette = member_figures[one].palette;
                return other;
            }
        }
    }
    return 0;
}

/*
 * @routine C1:3B08 BattleGfxSetOutParty
 * @routine C1:3ABB BattleGfxSetOutPartyLines
 * @routine C1:3CA5 BattleGfxStaggerSteps
 * @routine C1:3CBA BattleGfxFindEmptyPlace
 * @routine C1:3CCA BattleGfxFindEmptyPlaceNext
 * @routine C1:3CCE BattleGfxUseSparePalette
 * @routine C1:3D20 BattleGfxRedoPartySetOut
 * WHAT IT DOES: Sets out the party for a formation: looks, places, palettes and poses.
 * HOW: The way the sides stand gives lines, places across the ground and who looks where. Who is in the back row
 * stands a little further from the enemy; the battle's record can give a member a place of its own. The steps of the
 * four begin two apart, so that they do not move in time with each other. The sprite palette of the party's first
 * empty place is free for the armour.
 */
void BattleGfxRedoPartySetOut(void)
{
    enum { PALETTE_FIRST = 4, SPARE_COLOURS = 12 };
    u8 spare = NOBODY;

    colours_shared_by = NOBODY;
    for (u8 member = 0; member < MEMBERS; member++) {
        set_out_member(member);
    }
    status_pictures_forget();
    display_frame_count = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (member_looks[member].character == NOBODY) {
            spare = member;
            break;
        }
    }
    if (spare == NOBODY) {
        spare = party_in_armour ? share_colours() : 0;
    }
    spare_sprite_palette = PALETTE_FIRST + spare;
    if (party_in_armour) {
        memcpy(member_colours_plain[spare], spare_palette_colours, SPARE_COLOURS * sizeof(u16));
        memcpy(&battle_colours[COLOURS_MEMBERS + 16 * spare], spare_palette_colours, SPARE_COLOURS * sizeof(u16));
    }
}

/*
 * @routine C1:3D24 BattleGfxStartParty
 * WHAT IT DOES: Sets out the party when the battle's display starts, and brings all four members' colours and pictures
 * in line with their states at once.
 */
void BattleGfxStartParty(void)
{
    BattleGfxRedoPartySetOut();
    BattleGfxPlaceParty();
    display_frame_count--;
    for (u8 left = MEMBERS; left > 0; left--) {
        BattleGfxShowStatusColours();
        BattleGfxShowStatusPicture();
        display_frame_count++;
        battle_frames++;
    }
}
