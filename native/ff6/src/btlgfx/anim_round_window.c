/* Battle animations: the round window that some of them open in the picture. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

/* Whether the slot's owner looks to the side that a member with facing_right looks to. An enemy's own side is the
   other. */
static bool owner_looks_right(void)
{
    const EnemyFigure *enemy;

    if (anim_slot->owner == NOBODY) {
        return false;
    }
    if (anim_slot->owner < MEMBERS) {
        return member_figures[anim_slot->owner].facing_right;
    }
    enemy = &enemy_figures[anim_slot->owner - MEMBERS];
    return enemy->faces_left == enemy->mirror_now;
}

/* How far a parameter moves or grows the window: 0xC0 to 0xFF go 64 to 1 back, all others go on, by up to 191. One
   animation puts the lower end of its beam of light 129 dots down from the target, and then 24 up again. */
static int script_way(u8 parameter)
{
    enum { FIRST_BACK = 0xC0, ALL_VALUES = 256 };

    return parameter < FIRST_BACK ? parameter : parameter - ALL_VALUES;
}

/* Adds to one of the window's measures, down to 0 and up to its limit. */
static void grow(u8 *measure, int by, u8 limit)
{
    int value = *measure + by;

    value = value < 0 ? 0 : value;
    *measure = value > limit ? limit : (u8)value;
}

/* Moves the middle. To the left it goes no further once it is beyond LEFT_EDGE. */
static void move_middle(int across, int down)
{
    enum { LEFT_EDGE = 0x21 };

    if (across >= 0 || round_window.middle_x >= LEFT_EDGE) {
        grow(&round_window.middle_x, across, round_window.middle_x_limit);
    }
    grow(&round_window.middle_y, down, round_window.middle_y_limit);
}

/*
 * @routine C1:EFDB BattleGfxAnimMoveRoundWindow
 * WHAT IT DOES: Script command: moves the round window's middle, forward as the slot's owner looks.
 * HOW: Two parameters, across and down.
 */
void BattleGfxAnimMoveRoundWindow(void)
{
    int across = script_way(anim_script[0]);

    move_middle(owner_looks_right() ? -across : across, script_way(anim_script[1]));
    anim_script++;
}

/*
 * @routine C1:F042 BattleGfxAnimRoundWindowOnGoal
 * WHAT IT DOES: Script command: puts the round window's middle on the place the slot is bound for.
 */
void BattleGfxAnimRoundWindowOnGoal(void)
{
    round_window.middle_x = seen_place(anim_slot->end_x);
    round_window.middle_y = seen_place(anim_slot->end_y);
    anim_script--;
}

/*
 * @routine C1:F057 BattleGfxAnimRoundWindowOnMember
 * WHAT IT DOES: Script command: puts the round window's middle on the party member the slot belongs to, wherever he has
 * moved.
 */
void BattleGfxAnimRoundWindowOnMember(void)
{
    enum { HALF_WIDTH = 8 };
    const MemberFigure *member = BattleGfxSlotActingMember();

    round_window.middle_x = seen_place((s16)(member->x + member->leap_x + member->shift_x + HALF_WIDTH));
    round_window.middle_y = seen_place((s16)(member->y + member->leap_y));
    anim_script--;
}

/*
 * @routine C1:F086 BattleGfxAnimRoundWindowOnStart
 * WHAT IT DOES: Script command: puts the round window's middle on the place the slot started from.
 */
void BattleGfxAnimRoundWindowOnStart(void)
{
    round_window.middle_x = seen_place(anim_slot->start_x);
    round_window.middle_y = seen_place(anim_slot->start_y);
    anim_script--;
}

/*
 * @routine C1:F09B BattleGfxAnimDrawRoundWindow
 * WHAT IT DOES: Script command: works the round window's edges out anew.
 */
void BattleGfxAnimDrawRoundWindow(void)
{
    BattleGfxRoundWindow();
    anim_script--;
}

/*
 * @routine C1:F0A7 BattleGfxAnimChangeRoundWindow
 * WHAT IT DOES: Script command: moves the round window's middle and changes its size.
 * HOW: Three parameters: across, down and size. Nothing is turned round here.
 */
void BattleGfxAnimChangeRoundWindow(void)
{
    move_middle(script_way(anim_script[0]), script_way(anim_script[1]));
    grow(&round_window.size, script_way(anim_script[2]), round_window.size_limit);
    anim_script += 2;
}

/*
 * @routine C1:F0FF BattleGfxAnimSetRoundWindowAll
 * WHAT IT DOES: Script command: sets the round window's middle, size and limits.
 * HOW: Seven parameters: middle across and down, size, the three limits in the same order, and the sway. The angle
 * starts at a quarter turn, or at three quarters if the slot's owner looks the other way.
 */
void BattleGfxAnimSetRoundWindowAll(void)
{
    enum { QUARTER = 0x40, THREE_QUARTERS = 0xC0 };

    round_window = (RoundWindow){
        .middle_x = anim_script[0],
        .middle_y = anim_script[1],
        .size = anim_script[2],
        .middle_x_limit = anim_script[3],
        .middle_y_limit = anim_script[4],
        .size_limit = anim_script[5],
        .sway = anim_script[6],
        .angle = owner_looks_right() ? THREE_QUARTERS : QUARTER
    };
    anim_script += 6;
}
