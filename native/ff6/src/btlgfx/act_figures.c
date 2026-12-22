/* act_figures.c: who acts on whom, and the figures that change places while somebody steps in the way. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_enemies.h"

BattlerSet targets_aimed;

/* The first member of a set, or else the first enemy; `enemies_first` the other way about. Nobody: member 0. */
static u8 first_of(BattlerSet figures, bool enemies_first)
{
    if (enemies_first && (figures & ALL_MONSTERS) != 0) {
        figures &= ALL_MONSTERS;
    }
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        if (figures & battler_bit(figure)) {
            return figure;
        }
    }
    return 0;
}

/*
 * @routine C1:BC86 BattleGfxWhoActs
 * @routine C1:9A9B BattleGfxFindActorFar
 * @routine C1:AAAA BattleGfxFindBlowsActor
 * WHAT IT DOES: The figure that acts. That is the one of the first act of the turn; or, while one strikes many times,
 * the one whom the present record names.
 */
u8 BattleGfxWhoActs(void)
{
    if (one_striker) {
        return first_of(shown_act->throwers, false);
    }
    return act_records[0].at.actor;
}

/*
 * @routine C1:BCA3 BattleGfxWhoIsAimedAt
 * WHAT IT DOES: The first figure aimed at: an enemy, if any is.
 */
u8 BattleGfxWhoIsAimedAt(void)
{
    return first_of(targets_aimed, true);
}

typedef struct MemberPlace { s16 x, y, middle_x, middle_y, feet_y; } MemberPlace;
typedef struct EnemyPlace { s16 left_x, top_y, middle_x, middle_y, feet_y; } EnemyPlace;
static MemberPlace member_places_kept[MEMBERS];         /* $813B, $816B */
static EnemyPlace enemy_places_kept[MONSTERS];

/*
 * @routine C1:BCBC BattleGfxKeepPlaces
 * WHAT IT DOES: Puts aside where every figure stands, before somebody steps in the way.
 */
void BattleGfxKeepPlaces(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        const MemberFigure *figure = &member_figures[member];

        member_places_kept[member] = (MemberPlace){ figure->x, figure->y, figure->middle_x, figure->middle_y,
                                                    figure->feet_y };
    }
    for (int enemy = 0; enemy < MONSTERS; enemy++) {
        const EnemyFigure *figure = &enemy_figures[enemy];

        enemy_places_kept[enemy] = (EnemyPlace){ figure->left_x, figure->top_y, figure->middle_x, figure->middle_y,
                                                 figure->feet_y };
    }
}

static void put_member(u8 member, MemberPlace place)
{
    MemberFigure *figure = &member_figures[member];

    figure->x = place.x;
    figure->y = place.y;
    figure->middle_x = place.middle_x;
    figure->middle_y = place.middle_y;
    figure->feet_y = place.feet_y;
}

static void put_enemy(u8 enemy, EnemyPlace place)
{
    EnemyFigure *figure = &enemy_figures[enemy];

    figure->left_x = place.left_x;
    figure->top_y = place.top_y;
    figure->middle_x = place.middle_x;
    figure->middle_y = place.middle_y;
    figure->feet_y = place.feet_y;
}

/*
 * @routine C1:BD08 BattleGfxPutPlacesBack
 * WHAT IT DOES: Puts every figure back where it stood before somebody stepped in the way.
 */
void BattleGfxPutPlacesBack(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        put_member(member, member_places_kept[member]);
    }
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        put_enemy(enemy, enemy_places_kept[enemy]);
    }
    BattleGfxOrderByDepth();
}

static void step_in(u8 figure, s16 middle_x, s16 feet_y)
{
    s16 across, down;

    if (figure_is_enemy(figure)) {
        EnemyFigure *enemy = &enemy_figures[enemy_of(figure)];

        across = middle_x - enemy->middle_x;
        down = feet_y - enemy->feet_y;
        put_enemy(enemy_of(figure), (EnemyPlace){ enemy->left_x + across, enemy->top_y + down, middle_x,
                                                  enemy->middle_y + down, feet_y });
    } else {
        MemberFigure *member = &member_figures[figure];

        across = middle_x - member->middle_x;
        down = feet_y - member->feet_y;
        put_member(figure, (MemberPlace){ member->x + across, member->y + down, middle_x, member->middle_y + down,
                                          feet_y });
    }
}

/*
 * @routine C1:BD57 BattleGfxStepInTheWay
 * WHAT IT DOES: Moves the figures that protect another one to places right by it, so that the strike meets them.
 * HOW: Each is put with his middle and feet where the protected one has his, moved by the next pair of protector_steps,
 * which go by the way the protected one looks. Members and enemies both begin at the first pair, and a fourth of a side
 * stands where the first does.
 */
void BattleGfxStepInTheWay(void)
{
    u8 covered = shown_act->at.covered;
    BattlerSet protectors = shown_act->at.bounced;
    const FigureStep *steps;
    s16 middle_x, feet_y;
    unsigned pair = 0;

    if (protectors == 0) {
        return;
    }
    if (figure_is_enemy(covered)) {
        const EnemyFigure *figure = &enemy_figures[enemy_of(covered)];

        middle_x = figure->middle_x;
        feet_y = figure->feet_y;
        steps = protector_steps[figure->faces_left == figure->mirror_now];
    } else {
        const MemberFigure *figure = &member_figures[covered];

        middle_x = figure->middle_x;
        feet_y = figure->feet_y;
        steps = protector_steps[figure->facing_right];
    }

    for (u8 figure = 0; figure < BATTLERS; figure++) {
        if (figure == MEMBERS) {
            pair = 0;
        }
        if (protectors & battler_bit(figure)) {
            FigureStep by = steps[pair % PROTECTORS];

            step_in(figure, middle_x + by.x, feet_y + by.y);
            pair++;
        }
    }
}
