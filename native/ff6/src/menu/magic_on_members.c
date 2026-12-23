/* Casting a spell from the menu: the screen where a party member, or all four, is picked, what the spell does, and the
   magic points it takes. */
#include "battle/battle.h"
#include "battle/battle_rules.h"
#include "data/battle_rules_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

ListPlaceKept menu_list_kept;
u8 menu_spell_place;

/* Any of the buttons that change between one member and all of them. */
static bool wants_other_targets(void)
{
    return buttons.pressed & (BUTTON_L | BUTTON_R | BUTTON_LEFT | BUTTON_RIGHT);
}

/* The spell that is chosen can be cast on all of them at once. */
bool MenuSpellForAll(void)
{
    return (attack_records[MenuSpellChosen()].aim & AIM_ONE_OR_SIDE) != 0;
}

/* The wrong choice's sound and the flicker of the picture. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

static void back_to_spells(void)
{
    menu_step_next = STEP_MAGIC_BACK;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:2D03 MenuCasterRecord
 * WHAT IT DOES: The caster: the member whose skills were on view.
 */
static Character *caster(void)
{
    return menu_party[menu_chosen_number].character;
}

/*
 * @routine C3:2D0B MenuTargetRecord
 * WHAT IT DOES: The member under the hand.
 */
Character *MenuTargetRecord(void)
{
    return menu_party[menu_hand.number].character;
}

/*
 * WHAT IT DOES: After something was used on the member under the hand, puts the states right that what he wears keeps
 * on or off. The last part of the record's MenuSpellDo, which is needed after an item too.
 */
void MenuTargetGearStates(void)
{
    Character *member = MenuTargetRecord();

    BattleDoorEquipmentStats(menu_party[menu_hand.number].number);
    menu_member = member;
    MenuGearStatesTakeOff((u8)worn.states_barred, member);
    MenuGearStatesPutOn(worn.states_given, member);
}

/*
 * @routine C3:2D13 MenuSpellChosen
 * WHAT IT DOES: Tells which spell was picked.
 */
u8 MenuSpellChosen(void)
{
    return menu_list_entries[menu_spell_place];
}

/*
 * @routine C3:2CDF MenuCasterGear
 * WHAT IT DOES: Works out the caster's figures with all he wears, into `worn`.
 */
static void work_out_caster(void)
{
    BattleDoorEquipmentStats(menu_party[menu_chosen_number].number);
}

/*
 * @routine C3:2CEA MenuCasterPay
 * WHAT IT DOES: Takes the spell's price off the caster's magic points. `worn` is his.
 */
void MenuCasterPay(void)
{
    caster()->mp -= MenuAttackCost(MenuSpellChosen());
}

/*
 * @routine C3:2B9A MenuCapHitPoints
 * WHAT IT DOES: Keeps a character's hit points from going over the most he can have, with the boost of what he wears
 * worked in. True when he has the most.
 */
bool MenuCapHitPoints(Character *character)
{
    u16 most = MenuLimitHitPoints(MenuAddBoost(character->hp_most, character->hp_bonus));

    if (character->hp < most) {
        return false;
    }
    character->hp = most;
    return true;
}

/*
 * @routine C3:2BBC MenuCapMagicPoints
 * WHAT IT DOES: The same for magic points.
 */
bool MenuCapMagicPoints(Character *character)
{
    u16 most = MenuLimitMagicPoints(MenuAddBoost(character->mp_most, character->mp_bonus));

    if (character->mp < most) {
        return false;
    }
    character->mp = most;
    return true;
}

/*
 * @routine C3:2C01 MenuMembersRedraw
 * WHAT IT DOES: Draws the four members anew after something was used on them, the portrait of the one under the hand
 * with them.
 */
void MenuMembersRedraw(void)
{
    MenuPortraitsEnd();
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuMembersDraw();
    MenuPartyPortraitColours();
    MenuAskMemberPortrait(menu_hand.number);
}

/*
 * @routine C3:2C14 MenuSpellWouldHelp
 * WHAT IT DOES: Tells if the spell would do anything to a member.
 * HOW: A fallen one can only be brought back by Life and Life 2, which do nothing to the living. Cures need lost hit
 * points and somebody who is neither stone nor a zombie; Antdot needs poison, Remedy poison, darkness or stone, Dispel
 * floating or being unseen, Float somebody who does not float yet. Imp always works, and no other spell does.
 */
static bool would_help(u8 spell, Character *member)
{
    enum {
        SPELL_FLOAT = 0x22, SPELL_IMP = 0x23, SPELL_DISPEL = 0x2C, SPELL_CURE = 0x2D, SPELL_CURE_2, SPELL_CURE_3,
        SPELL_LIFE, SPELL_LIFE_2, SPELL_ANTDOT, SPELL_REMEDY
    };
    States states = states_from_bytes(member->states, 0, 0, member->states_more);

    if (states & STATE_WOUND) {
        return spell == SPELL_LIFE || spell == SPELL_LIFE_2;
    }
    switch (spell) {
    case SPELL_CURE:
    case SPELL_CURE_2:
    case SPELL_CURE_3:
        return !(states & (STATE_PETRIFY | STATE_ZOMBIE)) && !MenuCapHitPoints(member);
    case SPELL_ANTDOT:
        return states & STATE_POISON;
    case SPELL_REMEDY:
        return states & (STATE_PETRIFY | STATE_POISON | STATE_DARK);
    case SPELL_FLOAT:
        return !(states & STATE_FLOAT);
    case SPELL_IMP:
        return true;
    case SPELL_DISPEL:
        return states & (STATE_FLOAT | STATE_VANISH);
    default:
        return false;
    }
}

/* What the spell does to one: hit points given back, states healed. Among all it gives half, rounded up. */
static void work_on(Character *member, u8 magic, bool on_all)
{
    MenuActResult result = BattleMenuWorkOutDamage(MENU_SPELL, MenuSpellChosen(), member, magic, caster()->level);

    member->hp += on_all ? result.points / 2 + result.points % 2 : result.points;
    MenuCapHitPoints(member);
    member->states = (u8)result.states;
    member->states_more = (u8)(result.states >> 24);
}

/*
 * @routine C3:2BDE MenuSpellDone
 * WHAT IT DOES: After a spell: draws the members anew, and goes back to the list of spells when the caster has too few
 * magic points left for another.
 */
static void spell_done(void)
{
    MenuMembersRedraw();
    work_out_caster();
    if (caster()->mp < MenuAttackCost(MenuSpellChosen())) {
        menu_hands_shown = HAND_MAIN;
        back_to_spells();
    }
}

/*
 * @routine C3:2B39 MenuSpellDo
 * @routine C3:2CCC MenuCasterReady
 * WHAT IT DOES: Casts the spell on the member under the hand, if it would do anything.
 */
static void cast_on_one(void)
{
    Character *member = MenuTargetRecord();
    u8 magic;

    work_out_caster();
    if (!would_help(MenuSpellChosen(), member)) {
        refuse();
        return;
    }
    magic = worn.magic_power;
    MenuCasterPay();
    MenuEffectC5();
    work_on(member, magic, false);
    MenuTargetGearStates();
    spell_done();
}

/*
 * @routine C3:2C86 MenuSpellOnAll
 * WHAT IT DOES: Casts the spell on all members it would help. The magic points are taken once; when it would help
 * nobody, it is refused, and the members are drawn anew all the same.
 */
static void cast_on_all(void)
{
    bool paid = false;

    work_out_caster();
    for (unsigned n = 0; n < MENU_MEMBERS; n++) {
        Character *member = menu_party[n].character;

        if (member == NULL || !would_help(MenuSpellChosen(), member)) {
            continue;
        }
        work_on(member, worn.magic_power, true);
        if (!paid) {
            MenuEffectC5();
            MenuCasterPay();
            paid = true;
        }
    }
    if (!paid) {
        refuse();
    }
    spell_done();
}

/*
 * @routine C3:2A76 MenuMemberChoiceScreen
 * WHAT IT DOES: Sets the screen up for a page that lists the four members to use something on.
 */
void MenuMemberChoiceScreen(void)
{
    MenuScreenOff();
    MenuWindowMaskStart();
    MenuClearScroll();
    MenuPartyReady();
    picture_lines_off(NSHVC_LINE_SCROLL_X + LAYER_1);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    picture.layer[LAYER_1].scroll_y = 2;
    MenuMemberPlaces();
    MenuTaskStart(TASKS_FRONT, MenuMemberHandTask);
}

/*
 * @routine C3:2AA5 MenuFadeInThen
 * WHAT IT DOES: Fades a screen in that has been drawn, and names the step that follows.
 */
void MenuFadeInThen(MenuStep next)
{
    menu_step_next = next;
    menu_step = STEP_FADE_IN;
    MenuScreenOn();
}

/*
 * @routine C3:2A65 MenuStepMagicOnMember
 * WHAT IT DOES: Opens the screen where a party member is picked for a spell.
 */
void MenuStepMagicOnMember(void)
{
    menu_shows.members_for_use = true;
    MenuMemberChoiceScreen();
    MenuCastDraw();
    MenuHandTaskStart();
    MenuFadeInThen(STEP_SPELL_ON_ONE);
}

/*
 * @routine C3:2AAE MenuStepSpellOnOne
 * WHAT IT DOES: A spell is cast on the member under the hand. L, R, left and right change to all four members, if the
 * spell can be cast so; B goes back to the list of spells.
 */
void MenuStepSpellOnOne(void)
{
    if (wants_other_targets()) {
        MenuSoundHand();
        if (MenuSpellForAll()) {
            menu_row_kept = menu_hand.row;
            menu_hands_shown &= ~HAND_ANY;
            MenuAllHandsStart();
            menu_step = STEP_SPELL_ON_ALL;
            return;
        }
    }
    if (buttons.pressed & BUTTON_A) {
        cast_on_one();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        back_to_spells();
    }
}

/*
 * @routine C3:2D1C MenuStepMagicBack
 * WHAT IT DOES: Opens the list of spells again after a spell was cast or given up, the hand and the list where they
 * were.
 */
Flow MenuStepMagicBack(void)
{
    enum { DRAWS, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DRAWS:
        MenuScreenOff();
        MenuWindowMaskStop();
        menu_shows.one_column = false;
        menu_shows.members_for_use = false;
        menu_list.first_row = 0;
        menu_list.map_row = 0;
        MenuSkillsLineTables();
        MenuSkillsDraw();
        MenuHandTaskStart();
        MenuMagicScrollBar();
        MenuMagicHandLayout();
        menu_hand.column = menu_list_kept.hand.column;
        menu_hand.list_column = menu_list_kept.hand.column;
        menu_hand.list_row = menu_list_kept.hand.row;
        menu_list.first_row = menu_list_kept.first_row;
        menu_hand.row = menu_hand.list_row - menu_list.first_row;
        MenuMagicHandPlace();
        MenuMagicListOpen();
        MenuMagicCostNow();
        step->at = SHOWS;
        return flow_wait();
    case SHOWS:
        picture.layer[LAYER_1].scroll_x = 0;
        MenuDescriptionReady();
        menu_shows.no_description = true;
        menu_step_next = STEP_MAGIC_LIST;
        menu_step = STEP_FADE_IN;
        MenuScreenOn();
        break;
    }
    return flow_done();
}

/*
 * @routine C3:2DB7 MenuAllHandsToOne
 * WHAT IT DOES: Changes from four hands beside the members to one, in the row where it was.
 */
static void back_to_one_hand(void)
{
    MenuMemberPlaces();
    MenuHandTaskStart();
    MenuTaskStart(TASKS_FRONT, MenuMemberHandTask);
    MenuTasksRun();
    menu_hand.row = menu_row_kept;
    menu_hands_shown &= ~HAND_ALL_MEMBERS;
}

/*
 * @routine C3:2D78 MenuStepSpellOnAll
 * WHAT IT DOES: A spell is cast on all four members. L, R, left and right go back to one; B goes back to the list of
 * spells.
 */
void MenuStepSpellOnAll(void)
{
    if (wants_other_targets()) {
        MenuSoundHand();
        back_to_one_hand();
        menu_step = STEP_SPELL_ON_ONE;
    } else if (buttons.pressed & BUTTON_A) {
        cast_on_all();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        back_to_one_hand();
        back_to_spells();
    }
}
