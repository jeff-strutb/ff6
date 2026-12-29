/* actor_moves.c: who acts in a scene: stepping back to his place, turning to his target, flashing. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"

static void turn_member(MemberFigure *figure)
{
    figure->mirrored = !figure->mirrored;
}

/* Whether he still looks the way he did when he stepped out. */
static bool looks_as_he_stepped(const MemberFigure *figure)
{
    return figure->step_facing == (figure->facing_right ? STEP_RIGHT : STEP_LEFT);
}

static void step_back_begin(void)
{
    for (int enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].has_flashed = false;
    }
    for (int member = 0; member < MEMBERS; member++) {
        if (member_figures[member].stepped_out && looks_as_he_stepped(&member_figures[member])) {
            turn_member(&member_figures[member]);
        }
    }
}

/* One of those who step back does it in armour, and so slowly; who steps back with him goes as he does. */
static bool step_back_is_slow(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (member_figures[member].stepped_out && member_in_armour(member)) {
            return true;
        }
    }
    return false;
}

/* A frame of the way back: away from where he looked when he stepped out. */
static void step_back_move(void)
{
    enum { ROW_WALKING = 4, ARMOUR_WALKS_BACK = 1 };

    bool slow = step_back_is_slow();

    for (u8 member = 0; member < MEMBERS; member++) {
        MemberFigure *figure = &member_figures[member];
        s16 dots = slow ? 1 : 3;

        if (!figure->stepped_out) {
            continue;
        }
        if (member_in_armour(member)) {
            figure->armour_walk = ARMOUR_WALKS_BACK;
        }
        figure->forced_pose = POSE_NOT_FORCED;
        figure->asked_pose_row = ROW_WALKING;
        figure->shift_x += figure->step_facing != STEP_LEFT ? -dots : dots;
    }
}

static void step_back_end(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        MemberFigure *figure = &member_figures[member];

        if (figure->stepped_out) {
            figure->armour_walk = 0;
            if (looks_as_he_stepped(figure)) {
                turn_member(figure);
            }
            figure->stepped_out = false;
            figure->asked_pose_row = ROW_NOT_ASKED;
            figure->step_facing = STEP_NONE;
        }
        figure->float_held = false;
        figure->has_acted = false;
    }
}

/*
 * @routine C1:99C0 BattleGfxStepBack
 * WHAT IT DOES: Walks the members who had stepped forward back to their places: 8 frames, or 24 in armour. One who
 * still looks the way he stepped is turned about for it, and forward again at the end.
 */
Flow BattleGfxStepBack(void)
{
    enum { START, WALKING };
    enum { FRAMES = 8, FRAMES_IN_ARMOUR = 24 };
    struct { u8 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        step_back_begin();
        k->left = step_back_is_slow() ? FRAMES_IN_ARMOUR : FRAMES;
        step->at = WALKING;
        /* fall through */
    case WALKING:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step_back_move();
        } while (--k->left != 0);
    }
    step_back_end();
    return flow_done();
}

/*
 * @routine C1:9A8C BattleGfxTurnMember
 * WHAT IT DOES: Turns a member to the other side, and his picture with him.
 */
static void turn_to(MemberFigure *figure, bool right)
{
    figure->facing_right = right;
    turn_member(figure);
}

/* Notes that the acting member is out, and turns him to the enemy he aims at. */
static void ready_member(u8 member)
{
    MemberFigure *figure = &member_figures[member];

    if (targets_aimed != 0 && !action_not_counted) {
        u8 target = BattleGfxWhoIsAimedAt();

        figure->has_acted = true;
        figure->float_held = true;
        if (figure_is_enemy(target)) {
            s16 mine = figure->middle_x;
            s16 theirs = enemy_figures[enemy_of(target)].middle_x;

            if (figure->facing_right && mine >= theirs) {
                turn_to(figure, false);
            } else if (!figure->facing_right && theirs >= mine) {
                turn_to(figure, true);
            }
        }
    }
    if (!figure->stepped_out) {
        figure->step_facing = figure->facing_right ? STEP_RIGHT : STEP_LEFT;
    }
}

/* Turns the acting enemy to the member he aims at. */
static void turn_enemy(EnemyFigure *figure)
{
    u8 target = BattleGfxWhoIsAimedAt();
    s16 mine, theirs;

    if (targets_aimed == 0 || figure_is_enemy(target)) {
        return;
    }
    mine = figure->middle_x;
    theirs = member_figures[target].middle_x;
    if (figure->faces_left ? theirs >= mine : mine >= theirs) {
        figure->faces_left = !figure->faces_left;
    }
}

/*
 * @routine C1:9BC2 BattleGfxMakeFlashColours
 * WHAT IT DOES: Makes the animations' sprite palette the one an enemy flashes with: all black, and one colour white.
 */
static void make_flash_colours(void)
{
    enum { WHITE = 0x7FFF };

    for (int i = 0; i < 16; i++) {
        battle_colours[COLOURS_ANIMATION + i] = 0;
    }
    battle_colours[COLOURS_ANIMATION + 1] = WHITE;
}

/*
 * @routine C1:9B9E BattleGfxShowEnemyPalette
 * WHAT IT DOES: An enemy flashes: four frames in the flash's palette and four in his own, twice.
 */
static Flow enemy_flashes(u8 enemy)
{
    enum { START, FLASHING };
    enum { CHANGES = 4, FRAMES_EACH = 4 };
    struct { u8 own_palette, change; } *k;
    FlowStep *step = FLOW_ENTER(k);
    EnemyFigure *figure = &enemy_figures[enemy];

    switch (step->at) {
    case START:
        make_flash_colours();
        k->own_palette = figure->palette;
        step->at = FLASHING;
        /* fall through */
    case FLASHING:
        for (; k->change < CHANGES; k->change++) {
            figure->palette = k->change % 2 == 0 ? PALETTE_ANIMATION : k->own_palette;
            if (BattleGfxWaitFrames(FRAMES_EACH) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        }
    }
    return flow_done();
}

/*
 * @routine C1:9A9F BattleGfxReadyActor
 * WHAT IT DOES: Gets the figure that is about to act ready: it turns to its target, if one of the two is a member and
 * the other an enemy, and an enemy flashes twice before his first act since the last step back.
 */
Flow BattleGfxReadyActor(void)
{
    enum { START, FLASHING };
    struct { u8 enemy; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        u8 actor = BattleGfxWhoActs();

        BattleGfxResetAnimationState();
        if (!figure_is_enemy(actor)) {
            ready_member(actor);
            return flow_done();
        }
        turn_enemy(&enemy_figures[enemy_of(actor)]);
        if (enemy_figures[enemy_of(actor)].has_flashed) {
            return flow_done();
        }
        enemy_figures[enemy_of(actor)].has_flashed = true;
        k->enemy = enemy_of(actor);
        step->at = FLASHING;
    }
    if (enemy_flashes(k->enemy) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:9BB3 BattleGfxWaitFrames
 * @routine C1:9BAF BattleGfxWaitFramesFar
 * WHAT IT DOES: Waits a number of frames while the display goes on.
 */
Flow BattleGfxWaitFrames(u16 frames)
{
    struct { u16 past; } *k;

    (void)FLOW_ENTER(k);
    while (k->past < frames) {
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->past++;
    }
    return flow_done();
}
