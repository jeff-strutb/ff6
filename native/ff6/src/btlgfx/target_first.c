/* target_first.c: choosing a target in battle: the first one, before the cursor is moved. */
#include "battle/kefka_statues.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"

/* The column of the party in which the member whose menu is open stands. */
static u8 column_of_chooser(void)
{
    for (u8 place = 0; place < MEMBERS; place++) {
        if (target_columns[COLUMN_PARTY][place] == open_menu_member) {
            return COLUMN_PARTY;
        }
    }
    return COLUMN_PARTY_RIGHT;
}

static bool chooser_turned_round(void)
{
    return BattleFromKefkasSide() && (members_turned_round >> open_menu_member & 1) != 0;
}

/* Whether the first target is to be sought among the enemies. For who is played on their side they are his own. */
static bool begins_with_enemies(void)
{
    return ((target_aim & AIM_OTHER_SIDE) != 0) != (BattleIsJudgment() || chooser_turned_round());
}

/* Who stands on the enemies' side, and helps, begins with himself: with the enemy's place that is his. */
static bool find_chooser_among_enemies(FoundTarget *found)
{
    if (!chooser_turned_round() || (target_aim & AIM_OTHER_SIDE) != 0) {
        return false;
    }
    for (u8 place = 0; place < COLUMN_PLACES; place++) {
        u8 enemy = target_columns[COLUMN_ENEMIES][place];

        if (enemy < MONSTERS && member_as_enemy[enemy] == open_menu_member && (enemies_seen >> enemy & 1) != 0) {
            *found = (FoundTarget){ .bit = (u8)(1u << enemy), .place = place };
            return true;
        }
    }
    return false;
}

static void choose_the_chooser(void)
{
    if (BattleIsJudgment()) {
        target_enemies = monsters_of(battler_bit(BattleOfMenu(open_menu_member)));
    } else {
        target_members = (u8)(1u << open_menu_member);
    }
}

/* A whole column: the chooser's own, or the enemies', the left ones if any of them can be seen. */
static void choose_first_column(void)
{
    if (!begins_with_enemies()) {
        cursor_column = column_of_chooser();
        target_members = members_targetable() & column_masks[cursor_column];
    } else {
        cursor_column = (enemies_seen & column_masks[COLUMN_ENEMIES]) != 0 ? COLUMN_ENEMIES : COLUMN_ENEMIES_RIGHT;
        target_enemies = enemies_seen & column_masks[cursor_column];
    }
    several_targets_chosen = true;
}

/* One figure: the chooser himself, or the enemy nearest to the party; where Kefka points for the Statues, the spot the
   farthest from him. */
static void choose_first_figure(void)
{
    FoundTarget enemy, member;

    if (!begins_with_enemies() && (target_aim & AIM_OTHER_SIDE) != 0) {
        BattleGfxFindInLeftMembers(&member);
        BattleGfxChooseMember(member, COLUMN_PARTY);
    } else if (BattleIsJudgment() && (target_aim & AIM_OTHER_SIDE) == 0) {
        choose_the_chooser();
        cursor_place = (u8)(BattleOfMenu(open_menu_member) - MEMBERS);
    } else if (!begins_with_enemies()) {
        choose_the_chooser();
        cursor_column = column_of_chooser();
        cursor_place = open_menu_member;
    } else if (find_chooser_among_enemies(&enemy)) {
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES);
    } else if (BattleGfxFindInLeftEnemies(BattleWithEmperor() ? ENEMIES_FROM_LEFT : ENEMIES_FROM_RIGHT, &enemy)) {
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES);
    } else {
        /* If nobody is there either, nobody is chosen, and the step that follows gives up. */
        BattleGfxFindInRightEnemies(ENEMIES_FROM_LEFT, &enemy);
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES_RIGHT);
    }
}

/*
 * @routine C1:7794 BattleGfxChooseFirstTarget
 * WHAT IT DOES: Sets the targets the cursor starts on, by how what was chosen is aimed, and moves on to the menu step
 * that lets the player change them. The step before is kept, to come back to.
 */
static void BattleGfxChooseFirstTarget(BattleMenuStep next_step)
{
    u8 reach = target_aim & (AIM_ALL | AIM_SIDE);

    step_after_targets = menu_steps[0];
    target_members = 0;
    target_enemies = 0;
    several_targets_chosen = false;
    cursor_column = COLUMN_ENEMIES;
    cursor_place = 0;
    target_round_start();

    if ((target_aim & AIM_GOES_ROUND) != 0 || target_aim == AIM_SELF) {
        choose_the_chooser();
    } else if (reach == (AIM_ALL | AIM_SIDE)) {
        if (begins_with_enemies()) {
            target_enemies = enemies_seen;
        } else {
            target_members = members_targetable();
        }
        several_targets_chosen = true;
    } else if (reach == AIM_ALL) {
        target_members = members_targetable();
        target_enemies = enemies_seen;
        several_targets_chosen = true;
    } else if (reach == AIM_SIDE) {
        choose_first_column();
    } else {
        choose_first_figure();
    }
    if ((target_aim & AIM_AT_ONCE) != 0) {
        several_targets_chosen = false;
    }
    menu_steps[0] = (u8)next_step;
}

/*
 * @routine C1:7768 BattleGfxOpenBlitzInput
 * WHAT IT DOES: The Blitz command was chosen: gets the entry of its buttons ready and goes on to it instead of to the
 * target cursor.
 */
void BattleGfxOpenBlitzInput(void)
{
    enum { FRAMES_AT_FIRST = 255 };

    blitz_entry = (BlitzEntry){ .before = buttons.bare, .frames_left = FRAMES_AT_FIRST };
    blitz_entered = NO_BLITZ;
    target_aim = AIM_SELF;
    BattleGfxChooseFirstTarget(MENU_STEP_ENTER_BLITZ);
}

/*
 * @routine C1:778F BattleGfxOpenFightTargets
 * WHAT IT DOES: The Fight command was chosen: goes on to its target. The clock goes on meanwhile: no menu is open that
 * could stop it.
 */
void BattleGfxOpenFightTargets(void)
{
    battle_menu_open = false;
    BattleGfxOpenTargets();
}

/*
 * @routine C1:7792 BattleGfxOpenTargets
 * WHAT IT DOES: Goes from a menu to the target cursor.
 */
void BattleGfxOpenTargets(void)
{
    BattleGfxChooseFirstTarget(MENU_STEP_CHOOSE_TARGET);
}
