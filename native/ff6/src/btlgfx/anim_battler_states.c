/* anim_battler_states.c: battle animations: what the script does to the battlers themselves. All but the last are
   commands behind 0x80. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

/* How a slot's owner stood when a script asked to keep it. */
static struct { bool mirrored, upside_down, facing_right; } kept_facing;        /* $60B2, $60B1 */

void forget_kept_facing(void)
{
    kept_facing.mirrored = false;
    kept_facing.upside_down = false;
    kept_facing.facing_right = false;
}

/* The member's states have changed: his picture is chosen anew. */
static void draw_member_anew(u8 member)
{
    status_picture_turn = member;
    BattleGfxShowStatusPicture();
}

/*
 * @routine C1:CB71 BattleGfxAnimShowTargetEnemy
 * WHAT IT DOES: Script command: shows or hides the enemy the slot is aimed at, by bit 0 of the parameter.
 * For a party member only the script is moved on.
 */
void BattleGfxAnimShowTargetEnemy(void)
{
    u8 bit;

    BattleGfxAnimSkipOne();
    if (!figure_is_enemy(anim_slot->target)) {
        return;
    }
    bit = (u8)(1u << enemy_of(anim_slot->target));
    if ((anim_script[0] & 1) != 0) {
        enemies_not_hidden |= bit;
    } else {
        enemies_not_hidden &= (u8)~bit;
    }
}

/*
 * @routine C1:CBB3 BattleGfxAnimOwnerBehind
 * WHAT IT DOES: Script command: draws the slot's owner, and whoever comes after him in the drawing order, behind the
 * animation.
 */
void BattleGfxAnimOwnerBehind(void)
{
    BattleGfxFiguresOver();
    BattleGfxFiguresFromUnder(anim_slot->owner);
}

/*
 * @routine C1:CBBE BattleGfxAnimTargetBehind
 * @routine C1:CBC7 BattleGfxAnimSetBehind
 * WHAT IT DOES: Script command: the same from the slot's target on.
 */
void BattleGfxAnimTargetBehind(void)
{
    BattleGfxFiguresOver();
    BattleGfxFiguresFromUnder(anim_slot->target);
}

/*
 * @routine C1:CC3C BattleGfxAnimToggleOwnerStates
 * WHAT IT DOES: Script command: turns states of the slot's owner over and draws him anew for them. The four parameters
 * are the states. For an enemy only the script is moved on.
 */
void BattleGfxAnimToggleOwnerStates(void)
{
    enum { PARAMETERS = 4 };
    u8 owner = anim_slot->owner;

    if (figure_is_member(owner)) {
        member_figures[owner].states ^=
            states_from_bytes(anim_script[1], anim_script[2], anim_script[3], anim_script[4]);
        draw_member_anew(owner);
    }
    anim_script += PARAMETERS;
}

/*
 * @routine C1:CDC1 BattleGfxAnimToggleRow
 * WHAT IT DOES: Script command: puts the party member the slot is aimed at into the other row and has him stand.
 * Enemies are left alone.
 */
void BattleGfxAnimToggleRow(void)
{
    u8 target = anim_slot->target;

    if (!figure_is_member(target)) {
        return;
    }
    member_looks[target].back_row = !member_looks[target].back_row;
    member_figures[target].asked_pose_row = ROW_NOT_ASKED;
}

/*
 * @routine C1:CDDC BattleGfxAnimWalkToRow
 * WHAT IT DOES: Script command: a step of the party member the slot is aimed at toward the row he changes to, two dots
 * one way or the other by how the two sides stand. Enemies are left alone.
 */
void BattleGfxAnimWalkToRow(void)
{
    enum { POSE_ROW_WALKING = 4 };
    u8 target = anim_slot->target;

    if (!figure_is_member(target)) {
        return;
    }
    member_figures[target].asked_pose_row = POSE_ROW_WALKING;
    member_figures[target].ground_x += member_looks[target].back_row ? row_steps_front[sides_stand][target]
                                                                     : row_steps_back[sides_stand][target];
}

/*
 * @routine C1:CE80 BattleGfxAnimMirrorBattler
 * WHAT IT DOES: Marks one battler to be drawn a second time, besides those who are marked already.
 */
static void reflect(u8 figure)
{
    if (figure_is_enemy(figure)) {
        enemies_reflected |= (u8)(1u << enemy_of(figure));
    } else if (figure_is_member(figure)) {
        members_reflected |= (u8)(1u << figure);
    }
}

/*
 * @routine C1:CE5F BattleGfxAnimMirrorBattlers
 * WHAT IT DOES: Script command: has the slot's owner and target drawn a second time below themselves when the parameter
 * is 0; anything else ends that for all.
 */
void BattleGfxAnimMirrorBattlers(void)
{
    if (anim_script[1] != 0) {
        members_reflected = 0;
        enemies_reflected = 0;
    } else {
        reflect(anim_slot->owner);
        reflect(anim_slot->target);
    }
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CF67 BattleGfxAnimClearPartyTurns
 * WHAT IT DOES: Script command: no member counts any longer as having left his place to act.
 */
void BattleGfxAnimClearPartyTurns(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].stepped_out = false;
    }
}

/*
 * @routine C1:CF8A BattleGfxAnimRemoveTargetEnemy
 * WHAT IT DOES: Script command: takes the enemy the slot is aimed at off the screen. A party member is left alone.
 */
void BattleGfxAnimRemoveTargetEnemy(void)
{
    if (figure_is_enemy(anim_slot->target)) {
        enemies_not_vanished &= (u8)~(1u << enemy_of(anim_slot->target));
    }
}

/* Gives a figure's sprites a palette. */
static void set_palette(u8 figure, u8 palette)
{
    if (figure_is_enemy(figure)) {
        enemy_figures[enemy_of(figure)].palette = palette;
    } else {
        member_figures[figure].palette = palette;
    }
}

/*
 * @routine C1:D187 BattleGfxAnimRestoreTargetColours
 * WHAT IT DOES: Script command: gives the slot's target the palette back that he had when the animation began.
 */
void BattleGfxAnimRestoreTargetColours(void)
{
    if (anim_slot->target != NOBODY) {
        set_palette(anim_slot->target, figure_palettes_kept[anim_slot->target]);
    }
}

/*
 * @routine C1:D1AD BattleGfxAnimRecolourTarget
 * WHAT IT DOES: Script command: draws the slot's target in the animation's palette.
 */
void BattleGfxAnimRecolourTarget(void)
{
    if (anim_slot->target != NOBODY) {
        set_palette(anim_slot->target, PALETTE_ANIMATION);
    }
}

/* The enemies' own palettes are 0 to 2; five higher they are the last three. */
enum { PALETTES_APART = 5, SPRITE_PALETTES = 8 };

/*
 * @routine C1:D264 BattleGfxAnimEnemyColoursDown
 * WHAT IT DOES: Script command: draws the six enemies with palettes five lower.
 */
void BattleGfxAnimEnemyColoursDown(void)
{
    for (unsigned enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].palette =
            (enemy_figures[enemy].palette + SPRITE_PALETTES - PALETTES_APART) % SPRITE_PALETTES;
    }
}

/*
 * @routine C1:D277 BattleGfxAnimEnemyColoursUp
 * WHAT IT DOES: Script command: draws the six enemies with palettes five higher.
 */
void BattleGfxAnimEnemyColoursUp(void)
{
    for (unsigned enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].palette = (enemy_figures[enemy].palette + PALETTES_APART) % SPRITE_PALETTES;
    }
}

/*
 * @routine C1:D459 BattleGfxAnimSetPartyPriority
 * WHAT IT DOES: Script command: sets how far in front the party's four figures are drawn.
 */
void BattleGfxAnimSetPartyPriority(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].priority = anim_script[1] >> 4 & 3;
    }
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D6BA BattleGfxAnimSetTargetVanished
 * WHAT IT DOES: Script command: has the party member the slot is aimed at vanish, and draws him anew: his outline.
 * Enemies are left alone.
 */
void BattleGfxAnimSetTargetVanished(void)
{
    if (figure_is_member(anim_slot->target)) {
        member_figures[anim_slot->target].states |= STATE_VANISH;
        draw_member_anew(anim_slot->target);
    }
}

/*
 * @routine C1:D6E2 BattleGfxAnimToggleImp
 * WHAT IT DOES: Script command: turns the slot's target into an imp, or back. For an enemy all enemies' pictures are
 * drawn again and sent.
 */
Flow BattleGfxAnimToggleImp(void)
{
    enum { TURNS, SENDS };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 target = anim_slot->target;

    switch (step->at) {
    case TURNS:
        if (figure_is_member(target)) {
            member_figures[target].states ^= STATE_IMP;
            draw_member_anew(target);
        }
        if (!figure_is_enemy(target)) {
            break;
        }
        enemy_figures[enemy_of(target)].changed = !enemy_figures[enemy_of(target)].changed;
        BattleGfxDrawFormation();
        step->at = SENDS;
        /* fall through */
    case SENDS:
        if (BattleGfxSendFormation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C1:D876 BattleGfxAnimSortByLine
 * WHAT IT DOES: Script command: draws the battlers whose feet are no lower than 70 lines below the slot's picture
 * behind it, the others in front.
 */
void BattleGfxAnimSortByLine(void)
{
    enum { LINES_BELOW = 70 };
    s16 line = (s16)(anim_slot->y + anim_slot->offset_y + LINES_BELOW);

    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].priority = line >= member_figures[member].feet_y ? PRIORITY_UNDER : PRIORITY_OVER;
    }
    for (unsigned enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].priority = line >= enemy_figures[enemy].feet_y ? PRIORITY_UNDER : PRIORITY_OVER;
    }
}

/*
 * @routine C1:D79A BattleGfxAnimKeepEnemyPlace
 * WHAT IT DOES: Script command: begins the leap of an enemy that owns the slot, by keeping the place he starts from.
 * For a party member nothing is done.
 */
void BattleGfxAnimKeepEnemyPlace(void)
{
    EnemyFigure *enemy;

    if (!figure_is_enemy(anim_slot->owner)) {
        return;
    }
    enemy = &enemy_figures[enemy_of(anim_slot->owner)];
    anim_slot->shown.leap_start_x = enemy->left_x;
    anim_slot->shown.leap_start_y = enemy->top_y;
    enemy->leap_across = 0;
    enemy->leap_down = 0;
}

/*
 * @routine C1:D97E BattleGfxAnimKeepOwnerFacing
 * WHAT IT DOES: Script command: keeps the way the slot's owner, a party member, stands, for C1:D992 to put back.
 */
void BattleGfxAnimKeepOwnerFacing(void)
{
    const MemberFigure *owner = BattleGfxSlotActingMember();

    kept_facing.mirrored = owner->mirrored;
    kept_facing.upside_down = owner->upside_down;
    kept_facing.facing_right = owner->facing_right;
}

/*
 * @routine C1:D992 BattleGfxAnimRestoreOwnerFacing
 * WHAT IT DOES: Script command: has the slot's owner stand as he did when C1:D97E was done.
 */
void BattleGfxAnimRestoreOwnerFacing(void)
{
    MemberFigure *owner = BattleGfxSlotActingMember();

    owner->mirrored = kept_facing.mirrored;
    owner->upside_down = kept_facing.upside_down;
    owner->facing_right = kept_facing.facing_right;
}

/*
 * @routine C1:DAF6 BattleGfxAnimSetGlow
 * WHAT IT DOES: Script command: chooses the way a party member's armour moves.
 * HOW: The first parameter is the way. The third says who: from 0x80 on it is the member himself, by its low two bits;
 * else the second says the slot's owner for 0 and the target for anything else, and enemies are left out.
 */
void BattleGfxAnimSetGlow(void)
{
    enum { MEMBER_GIVEN = 0x80 };
    u8 who;

    if ((anim_script[2] & MEMBER_GIVEN) != 0) {
        who = anim_script[2] % MEMBERS;
    } else {
        who = anim_script[1] == 0 ? anim_slot->owner : anim_slot->target;
    }
    if (figure_is_member(who)) {
        member_figures[who].armour_walk = anim_script[0];
    }
    anim_script += 2;
}
