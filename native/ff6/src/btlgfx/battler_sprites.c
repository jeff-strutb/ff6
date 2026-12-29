/* battler_sprites.c: the sprites of the members and the enemies, 16 and 32 dots at a time. */
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

enum { ROW_RUNS = 3 };                  /* of member_pose_rows */

bool member_drawn_mirrored(const MemberFigure *figure)
{
    return figure->mirrored != (figure->pose >= POSES_MIRRORED);
}

/*
 * @routine C1:34A2 BattleGfxFloatOffset
 * WHAT IT DOES: How far from his place a member is drawn, up or down: who floats bobs 5 to 8 dots up.
 * HOW: Not while he acts or is held in a pose. In the armour everybody is 12 dots up instead.
 */
s16 BattleGfxFloatOffset(u8 member)
{
    enum { UP_IN_ARMOUR = 12 };
    const MemberFigure *figure = &member_figures[member];

    if (member_in_armour(member)) {
        return -UP_IN_ARMOUR;
    }
    if ((figure->states_shown & STATE_FLOAT) == 0 || figure->float_held || figure->forced_pose != POSE_NOT_FORCED) {
        return 0;
    }
    return float_heights[figure->step_count >> 3 & 7];
}

/* His place with all that moves him from it but the bobbing. */
static s16 member_across(const MemberFigure *figure)
{
    return (s16)(figure->x + figure->leap_x + figure->shift_x);
}

static s16 member_down(const MemberFigure *figure)
{
    return (s16)(figure->y + figure->leap_y + figure->shift_y);
}

/*
 * @routine C1:33A0 BattleGfxPutMemberExtra
 * WHAT IT DOES: Draws the sign over a member's head, if he has one now.
 * HOW: Poses 0x14 and its mirrored one, in which he is lower, have places of their own for it. For a mirrored member it
 * is moved to the other side.
 */
void BattleGfxPutMemberExtra(u8 member)
{
    enum { POSE_KNEELS = 0x14 };
    const MemberFigure *figure = &member_figures[member];
    bool kneels = figure->pose == POSE_KNEELS || figure->pose == POSES_MIRRORED + POSE_KNEELS;
    bool mirrored = member_drawn_mirrored(figure);
    const SpritePart *part;
    s16 x;

    if (figure->status_sign == NO_SIGN) {
        return;
    }
    part = &sign_parts[kneels][figure->status_sign - 1];
    x = (s16)(member_across(figure) + part->x);
    if (mirrored) {
        x = (s16)(x + sign_mirror_shift[figure->status_sign]);
    }
    *battle_sprites_take(1) = (Sprite){
        .x = x,
        .y = (s16)(member_down(figure) + BattleGfxFloatOffset(member) + part->y),
        .tile = part->tile,
        .palette = part->palette,
        .priority = figure->priority,
        .hflip = part->hflip || mirrored,
        .vflip = part->vflip || figure->upside_down,
        .shown = true
    };
}

/* Whether a member is seen running: the party tries to get away and nothing keeps him from it. */
static bool runs_away(u8 member)
{
    enum { RUNNING_SCENE = 0x21 };
    const MemberFigure *figure = &member_figures[member];
    const States cannot = STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE | STATE_SLEEP | STATE_STOP | STATE_MORPH;

    return !running_forbidden && (battle_background_shown == RUNNING_SCENE || party_running)
        && figure->blocker == 0 && !figure->has_acted && BattleMemberRuns(member)
        && (figure->states_shown & cannot) == 0;
}

/* The pose a member takes now: the one he is held in, or a step of the row of four he goes through. */
static u8 pick_pose(u8 member)
{
    const MemberFigure *figure = &member_figures[member];
    u8 row, step = figure->step_count;

    if (runs_away(member)) {
        row = ROW_RUNS;
    } else {
        if (figure->forced_pose != POSE_NOT_FORCED) {
            return figure->forced_pose;
        }
        row = figure->asked_pose_row != ROW_NOT_ASKED ? figure->asked_pose_row : figure->usual_pose_row;
        if (!figure->fast_steps) {
            step >>= 1;
        }
    }
    step >>= 2;
    if (member_in_armour(member) && battle_held) {
        step >>= 1;
    }
    return member_pose_rows[row][step % POSE_STEPS];
}

/* Whether he stands a dot higher in this step: pose 7 as part of a row, and the same mirrored. */
static bool stands_higher(const MemberFigure *figure)
{
    enum { POSE_HIGHER = 7 };

    return figure->forced_pose == POSE_NOT_FORCED
        && (figure->pose == POSE_HIGHER || figure->pose == POSES_MIRRORED + POSE_HIGHER);
}

/*
 * @routine C1:34D8 BattleGfxPutMemberSprites
 * WHAT IT DOES: Draws a member: picks the pose he is in now and puts its two sprites into the frame.
 * HOW: Poses from POSES_MIRRORED on are the first ones mirrored; in pose 0 he lies, so that his sprites are side by
 * side and not one above the other. The Image stands 8 dots beside him. The reflection is 24 lines further down,
 * upside down and behind more of the picture. Only when he himself is drawn does his movement go on.
 */
Sprite *BattleGfxPutMemberSprites(u8 member, MemberPicture which)
{
    enum { TILES_EACH = 4, IMAGE_AWAY = 8, REFLECTION_BELOW = 24 };
    MemberFigure *figure = &member_figures[member];
    Sprite *sprites = battle_sprites_take(2);
    bool mirrored, lies, upside_down;
    s16 x, y;

    if (which == MEMBER_HIMSELF) {
        figure->pose = pick_pose(member);
    }
    mirrored = member_drawn_mirrored(figure);
    lies = figure->pose % POSES_MIRRORED == 0;
    upside_down = which == MEMBER_REFLECTION || figure->upside_down;
    x = member_across(figure);
    y = (s16)(member_down(figure) + BattleGfxFloatOffset(member) - stands_higher(figure));
    if (which == MEMBER_IMAGE) {
        x = (s16)(x + (mirrored ? -IMAGE_AWAY : IMAGE_AWAY));
    } else if (which == MEMBER_REFLECTION) {
        y += REFLECTION_BELOW;
    }
    for (u8 i = 0; i < 2; i++) {
        const SpritePart *part = &member_layouts[mirrored + 2 * upside_down][lies][i];

        sprites[i] = (Sprite){
            .x = (s16)(x + part->x),
            .y = (s16)(y + part->y),
            .tile = (u16)(SPRITE_TILES_POSES + member * TILES_EACH + part->tile),
            .palette = figure->palette,
            .priority = which == MEMBER_REFLECTION ? PRIORITY_UNDER : figure->priority,
            .hflip = part->hflip || mirrored,
            .vflip = part->vflip || upside_down,
            .shown = true
        };
    }
    if (which == MEMBER_HIMSELF) {
        figure->step_count++;
    }
    return sprites;
}

/*
 * @routine C1:3932 BattleGfxPutEnemySprites
 * WHAT IT DOES: Draws an enemy: the large sprites his picture is made of, or his reflection: upside down below him and
 * behind more of the picture. Two of them go on beside their pictures in a wide one.
 */
void BattleGfxPutEnemySprites(u8 enemy, bool reflection)
{
    const EnemyFigure *figure = &enemy_figures[enemy];
    bool mirrored = figure->faces_left != figure->mirror_now;
    bool upside_down = figure->upside_down || reflection;
    s16 top = reflection ? (s16)(figure->top_y + figure->height * 8) : figure->top_y;

    for (u8 n = 0; n < enemy_parts[enemy].count; n++) {
        s16 x, y;

        enemy_part_place(enemy, n, mirrored, upside_down, &x, &y);
        *battle_sprites_take(1) = (Sprite){
            .x = (s16)(figure->left_x + x),
            .y = (s16)(top + y),
            .tile = enemy_parts[enemy].parts[n].tile,
            .palette = figure->palette,
            .priority = reflection ? PRIORITY_UNDER : figure->priority,
            .hflip = mirrored,
            .vflip = upside_down,
            .large = true,
            .shown = true
        };
    }
    enemy_beside_put(enemy, mirrored, upside_down, top, reflection ? PRIORITY_UNDER : figure->priority);
}
