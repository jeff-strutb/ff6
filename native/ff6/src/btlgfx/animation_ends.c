/* animation_ends.c: where an animation begins and ends: at the figure that strikes and at the one that is struck. */
#include "btlgfx/btlgfx_anim_player.h"

/* The top three bits of a script's second byte: where at a figure the picture belongs. */
enum {
    PLACE_BITS = 0xE0,
    AT_FEET = 0x00,                     /* standing on the figure's feet, by the picture's height */
    AT_MIDDLE = 0x20,
    AT_FEET_FIXED = 0x40,               /* at a member as for a picture 16 dots high; at an enemy his top */
    AT_SIDE = 0x80,                     /* beside the figure when it is struck */
    AT_KEPT_PLACE = 0xA0,               /* the place in layer 3's picture where its middle is */
    AT_SIDE_FAR = 0xC0,
    AT_MIDDLE_CORNER = 0xE0
};

static FigurePlace kept_place(void)
{
    return (FigurePlace){ layer_3_picture.middle_x, layer_3_picture.middle_y };
}

/* At a member's feet, `aside` dots from his middle but not off the screen. */
static FigurePlace beside_member(const MemberFigure *member, s16 aside, s16 rise)
{
    enum { LAST_COLUMN = 0xFC };
    s16 across = (s16)(member->middle_x + aside);

    if (across < 0) {
        across = 0;
    } else if (across > LAST_COLUMN) {
        across = LAST_COLUMN;
    }
    return (FigurePlace){ across, (s16)(member->feet_y + rise) };
}

/*
 * @routine C1:C47D BattleGfxPickRise
 * WHAT IT DOES: How much higher than usual animations are placed at a member: 12 dots if he rides in armour.
 */
static s16 pick_rise(u8 member) { return member_in_armour(member) ? -12 : 0; }

static FigurePlace place_at_member(const MemberFigure *member, bool struck, u8 striker, u8 where, u8 height)
{
    enum { ASIDE = 24, FIXED_HEIGHT = 16 };
    s16 rise = pick_rise((u8)(member - member_figures));

    switch (where) {
    case AT_FEET:
        return (FigurePlace){ member->middle_x, (s16)(member->feet_y + 8 - height * 8 + rise) };
    case AT_FEET_FIXED:
        return (FigurePlace){ member->middle_x, (s16)(member->feet_y + 8 - FIXED_HEIGHT + rise) };
    case AT_MIDDLE:
        return (FigurePlace){ member->middle_x, (s16)(member->middle_y + rise) };
    case AT_MIDDLE_CORNER:
        return (FigurePlace){ (s16)(member->middle_x - 8), (s16)(member->middle_y + rise - 8) };
    case AT_SIDE:
    case AT_SIDE_FAR:
        if (struck) {
            return beside_member(member, figure_looks_right(striker) ? -ASIDE : ASIDE, rise);
        }
        return beside_member(member, 0, rise);
    case AT_KEPT_PLACE:
        return struck ? kept_place() : beside_member(member, 0, rise);
    default:
        return beside_member(member, 0, rise);
    }
}

/*
 * @routine C1:C435 BattleGfxFarBesideEnemy
 * WHAT IT DOES: A place so many dots past an enemy's edge, down at his feet, on the side the striker comes from.
 */
static FigurePlace beside_enemy(const EnemyFigure *enemy, u8 past, u8 striker)
{
    s16 away = (s16)(enemy->width * 4 + past);

    return (FigurePlace){ (s16)(enemy->middle_x + (figure_looks_right(striker) ? -away : away)), enemy->feet_y };
}

static FigurePlace place_at_enemy(const EnemyFigure *enemy, u8 striker, u8 where, u8 height)
{
    enum { PAST_EDGE = 16, FAR_PAST_EDGE = 32 };

    switch (where) {
    case AT_FEET:
        return (FigurePlace){ enemy->middle_x, (s16)(enemy->feet_y + 8 - height * 8) };
    case AT_FEET_FIXED:
        return (FigurePlace){ enemy->middle_x, enemy->top_y };
    case AT_SIDE:
        return beside_enemy(enemy, PAST_EDGE, striker);
    case AT_SIDE_FAR:
        return beside_enemy(enemy, FAR_PAST_EDGE, striker);
    case AT_KEPT_PLACE:
        return kept_place();
    default:
        return (FigurePlace){ enemy->middle_x, enemy->middle_y };
    }
}

/*
 * @routine C1:C49D BattleGfxPlaceAtFigure
 * WHAT IT DOES: Works out where at a figure an animation's picture belongs, as its script says.
 */
static FigurePlace place_at_figure(u8 figure, bool struck, u8 striker, const u8 *script, u8 height)
{
    u8 where = script[1] & PLACE_BITS;

    if (figure_is_enemy(figure)) {
        return place_at_enemy(&enemy_figures[enemy_of(figure)], striker, where, height);
    }
    if (figure < MEMBERS) {
        return place_at_member(&member_figures[figure], struck, striker, where, height);
    }
    return (FigurePlace){ 0, 0 };
}

/*
 * @routine C1:C48B BattleGfxPlaceAtStruck
 * WHAT IT DOES: Works out the animation's place at the figure that is struck.
 */
FigurePlace BattleGfxPlaceAtStruck(u8 struck, u8 striker, const u8 *script, u8 height)
{
    return place_at_figure(struck, true, striker, script, height);
}

/*
 * @routine C1:C496 BattleGfxPlaceAtStriker
 * WHAT IT DOES: Works out the animation's place at the figure that strikes.
 */
FigurePlace BattleGfxPlaceAtStriker(u8 striker, const u8 *script, u8 height)
{
    return place_at_figure(striker, false, striker, script, height);
}
