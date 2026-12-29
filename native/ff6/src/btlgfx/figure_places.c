/* figure_places.c: where the enemies' and the members' figures are, and what the display knows of the party. */
#include <string.h>

#include "battle/battle_flow.h"
#include "battle/battle_script.h"
#include "battle/kefka_statues.h"
#include "battle/kefka_figaro.h"
#include "battle/kefka_narshe.h"
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "data/field_objects_tables.h"

enum { FEET_UP = 8 };                   /* the line of the feet is so far above a picture's lower edge */

MemberFigure member_figures[MEMBERS];
u8 members_in_battle, members_shown, members_not_hidden, members_not_turned;
bool party_in_armour;
u8 members_in_armour;
u8 party_window_order[MEMBERS + 1];
u8 formation_enemies, formation_layout, member_as_enemy[MONSTERS];
bool hands_locked[MEMBERS];

static void place_enemy(EnemyFigure *enemy)
{
    enum { HAND_BEFORE = 8 };

    enemy->middle_x = (s16)(enemy->left_x + enemy->width * 4);
    enemy->middle_y = (s16)(enemy->top_y + enemy->height * 4);
    enemy->feet_y = (s16)(enemy->top_y + enemy->height * 8 - FEET_UP);
    enemy->depth_line = (s16)(enemy->feet_y + enemy->foot_offset);
    enemy->hand_x = (s16)(enemy->left_x - HAND_BEFORE + enemy->hand_offset);
    enemy->hand_y = enemy->middle_y;
}

static void place_member(MemberFigure *member)
{
    enum { HALF = 8, HAND_BEFORE = 16 };
    s16 x = (s16)(member->x + member->leap_x + member->shift_x);

    member->middle_x = (s16)(x + HALF);
    member->middle_y = (s16)(member->y + member->leap_y + HALF);
    member->feet_y = (s16)(member->middle_y + HALF);
    member->hand_x = (s16)(x - HAND_BEFORE + member->hand_offset);
    member->hand_y = member->middle_y;
}

/* An enemy's place gets the points of a member who fights on their side. */
static void place_member_as_enemy(EnemyFigure *enemy, const MemberFigure *member)
{
    enum { WIDTH = 2, HEIGHT = 3, HAND_AWAY = 32, LEFT = 12, UP = 8 };
    bool party_on_left = sides_stand == STAND_FROM_BEHIND;

    enemy->hand_x = (s16)(member->hand_x + (party_on_left ? -HAND_AWAY : HAND_AWAY));
    enemy->hand_y = member->hand_y;
    enemy->middle_x = member->middle_x;
    enemy->middle_y = member->middle_y;
    enemy->feet_y = member->feet_y;
    enemy->left_x = (s16)(member->middle_x - LEFT);
    enemy->top_y = (s16)(member->middle_y - UP);
    enemy->width = WIDTH;
    enemy->height = HEIGHT;
    enemy->hand_offset = sides_stand == STAND_FACING || sides_stand == STAND_PARTY_BETWEEN;
}

/*
 * @routine C1:0659 BattleGfxUpdatePlaces
 * WHAT IT DOES: Works out in every frame the points that belong to each enemy and member: the middle, the feet, and
 * where a hand beside them goes; and which enemies can be seen.
 * HOW: Enemies from their corner and size, members from their place and what moves them from it. A member who stands
 * among the enemies takes the sixth enemy's place, and a second one the fifth, so that they can be aimed at as enemies.
 */
void BattleGfxUpdatePlaces(void)
{
    u8 turned = BattleKefkaUnseen() ? 0 : members_in_battle & members_shown & members_turned_round;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        place_enemy(&enemy_figures[enemy]);
    }
    for (u8 member = 0; member < MEMBERS; member++) {
        place_member(&member_figures[member]);
    }
    members_not_turned = (u8)~members_turned_round;
    enemies_seen = enemies_in_battle & enemies_shown & monsters_in_reach;
    memset(member_as_enemy, NOBODY, sizeof member_as_enemy);
    for (u8 member = 0, enemy = MONSTERS - 1; member < MEMBERS; member++) {
        if ((turned & 1u << member) != 0) {
            member_as_enemy[enemy] = member;
            place_member_as_enemy(&enemy_figures[enemy], &member_figures[member]);
            column_masks[COLUMN_ENEMIES] |= (u8)(1u << enemy);
            enemies_seen |= (u8)(1u << enemy);
            enemy--;
        }
    }
}

/*
 * @routine C1:0DF3 BattleGfxTakePartyState
 * WHAT IT DOES: Takes over what the battle's rules say of the members' states.
 * HOW: While the display holds the battle, and it is not over, only the armour, vanishing and the imp come through, so
 * that nobody changes his state in the middle of a scene.
 */
void BattleGfxTakePartyState(void)
{
    States taken = battle_held && !after_win_begun ? STATE_MAGITEK | STATE_VANISH | STATE_IMP : ~(States)0;

    members_not_hidden = 0;
    for (u8 member = 0; member < MEMBERS; member++) {
        States states = member_panels[member].states;

        member_figures[member].states = states & taken;
        if ((states & STATE_HIDDEN) == 0) {
            members_not_hidden |= (u8)(1u << member);
        }
    }
}

/*
 * @routine C1:0E67 BattleGfxRememberPartyState
 * WHAT IT DOES: Takes the members' states for those they are shown in.
 */
void BattleGfxRememberPartyState(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].states_shown = member_figures[member].states;
    }
}

/*
 * @routine C1:0E86 BattleGfxLoadFormation
 * WHAT IT DOES: Takes the battle's formation: where each of the six enemies stands, who is there at the start, who is
 * part of a layer, and how their pictures share their tiles.
 */
void BattleGfxLoadFormation(void)
{
    const BattleFormation *formation = &battle_formations[battle_request.formation];

    formation_layout = formation->layout;
    formation_enemies = formation->enemies;
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].left_x = formation->places[enemy].x;
        enemy_figures[enemy].top_y = formation->places[enemy].y;
        enemy_figures[enemy].marked = (formation->marked & 1u << enemy) != 0;
    }
}

/*
 * @routine C1:0F1F BattleGfxListParty
 * WHAT IT DOES: Finds which of the four places in the party are filled, and which members the party window lists:
 * those who are to be seen and stand on their own side; where Kefka is played on the other, him alone, or his men. Some battles
 * list nobody.
 */
void BattleGfxListParty(void)
{
    u8 listed = 0;

    memset(party_window_order, NOBODY, sizeof party_window_order);
    members_in_battle = 0;
    members_shown = 0;
    members_not_hidden = 0;
    for (u8 member = 0; member < MEMBERS; member++) {
        if (member_looks[member].character == NOBODY) {
            continue;
        }
        members_in_battle |= (u8)(1u << member);
        if (BattleOfNarsheColumn() ? (members_turned_round & 1u << member) != 0
            : BattleFromKefkasSide() || BattleWithEmperor() ? BattleIsPlayed(member_looks[member].character)
            : !party_battles[battle_record.people].nobody_listed
              && (members_seen & ~members_turned_round & 1u << member) != 0) {
            party_window_order[listed++] = member;
        }
    }
}

/*
 * @routine C1:0F8F BattleGfxReadCharacterFlags
 * WHAT IT DOES: Notes which members cannot change what they hold.
 */
void BattleGfxReadCharacterFlags(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        u8 character = member_looks[member].character;

        hands_locked[member] = character != NOBODY && character_starts[character].hands_locked;
    }
}

/*
 * @routine C1:0FB6 BattleGfxClearPartyRecords
 * WHAT IT DOES: Forgets the members' states, and notes whether the party rides in the armour.
 */
void BattleGfxClearPartyRecords(void)
{
    members_in_armour = 0;
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].states = 0;
        member_figures[member].states_shown = 0;
        if ((member_panels[member].states & STATE_MAGITEK) != 0 && !BattleOfTheArmors()) {
            members_in_armour |= (u8)(1u << member);
        }
    }
    party_in_armour = members_in_armour != 0;
    if (!BattleOfNarsheColumn() && party_in_armour) {
        members_in_armour = 0xFF;
    }
}

void figure_places_start(void)
{
    memset(member_figures, 0, sizeof member_figures);
    members_in_battle = 0;
    members_shown = 0;
    members_not_hidden = 0;
    members_not_turned = 0xFF;
    party_in_armour = false;
    members_in_armour = 0;
    memset(party_window_order, NOBODY, sizeof party_window_order);
    formation_enemies = 0;
    formation_layout = 0;
    memset(member_as_enemy, NOBODY, sizeof member_as_enemy);
    memset(hands_locked, 0, sizeof hands_locked);
}
