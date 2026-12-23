/* The lists of the skills screen: magic, lores, dances, rages, espers, blitzes and SwdTechs. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"

u8 menu_list_entries[LIST_PLACES];

u8 MenuChosenEntry(void)
{
    return menu_list_entries[menu_hand.number];
}

/* The wrong choice's sound and the flicker of the picture. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/*
 * @routine C3:29A5 MenuListToSkills
 * WHAT IT DOES: Goes from one of the skill lists back to the choice of skills, the hand in the row it left.
 */
static void back_to_skills(void)
{
    MenuSoundHandAlways();
    picture.layer[LAYER_2].scroll_x = 0;
    picture.layer[LAYER_3].scroll_x = 0;
    menu_step = STEP_SKILLS;
    MenuSkillsDrawMember();
    MenuSkillsHandLayout();
    menu_hand.row = menu_member_row_kept;
    MenuSkillsHandPlace();
    MenuPortraitAskAway();
}

/* A on a spell that can be cast. X-Zone and Warp leave the menu at once, where the place can be left so, and are paid
   for first. Any other spell goes on to the choice of a member. */
static void cast_chosen(void)
{
    enum { SPELL_X_ZONE = 0x12, SPELL_WARP = 0x2A };
    u8 spell;

    MenuSoundChosen();
    menu_list_kept = (ListPlaceKept){ { menu_hand.list_column, menu_hand.list_row }, menu_list.first_row };
    menu_spell_place = menu_hand.number;
    spell = MenuSpellChosen();
    if (spell != SPELL_X_ZONE && spell != SPELL_WARP) {
        menu_step_next = STEP_MAGIC_ON_MEMBER;
        menu_step = STEP_FADE_OUT;
        return;
    }
    if (!(menu_request.operand & (spell == SPELL_WARP ? MENU_MAY_WARP : MENU_MAY_X_ZONE))) {
        refuse();
        return;
    }
    menu_request.answer = spell == SPELL_WARP ? MENU_ANSWER_WARP : MENU_ANSWER_X_ZONE;
    MenuCasterPay();
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:27E2 MenuStepMagicList
 * WHAT IT DOES: The player picks a spell. Y changes between showing the magic points a spell takes and how far it is
 * learnt; B goes back to the skills; A casts a spell that can be cast here.
 */
void MenuStepMagicList(void)
{
    menu_shows.no_description = false;
    menu_list.kind = LIST_MAGIC;
    if (MenuListTurnPage()) {
        return;
    }
    MenuMagicHandMove();
    MenuExplainListed(&spell_texts);
    MenuMagicCostNow();
    if (buttons.pressed & BUTTON_Y) {
        MenuSoundChosen();
        menu_spell_costs = !menu_spell_costs;
        menu_shows.no_description = true;
        MenuMagicList();
        MenuMagicLines();
    } else if (buttons.pressed & BUTTON_A) {
        if (menu_spell_castable[menu_hand.number]) {
            cast_chosen();
        } else {
            refuse();
        }
    } else if (buttons.pressed & BUTTON_B) {
        back_to_skills();
    }
}

/*
 * @routine C3:288A MenuStepLoreList
 * WHAT IT DOES: The player looks through the lores; B goes back to the skills.
 */
void MenuStepLoreList(void)
{
    menu_shows.no_description = false;
    menu_list.kind = LIST_LORES;
    if (MenuListTurnPage()) {
        return;
    }
    MenuLoreHandMove();
    MenuExplainListed(&lore_texts);
    if (buttons.pressed & BUTTON_B) {
        back_to_skills();
    }
}

/*
 * @routine C3:28AA MenuStepDanceList
 * WHAT IT DOES: The player looks through the dances, which have no description; B goes back to the skills.
 */
void MenuStepDanceList(void)
{
    MenuEightHandMove();
    if (buttons.pressed & BUTTON_B) {
        back_to_skills();
    }
}

/*
 * @routine C3:28BA MenuStepRageList
 * WHAT IT DOES: The player looks through the rages, which have no description; B goes back to the skills.
 */
void MenuStepRageList(void)
{
    menu_list.kind = LIST_RAGES;
    if (MenuListTurnPage()) {
        return;
    }
    MenuRageHandMove();
    if (buttons.pressed & BUTTON_B) {
        back_to_skills();
    }
}

/*
 * @routine C3:28D3 MenuStepEsperList
 * WHAT IT DOES: The player picks an esper to look at; an empty place takes off the one the member has. B goes back to
 * the skills.
 */
Flow MenuStepEsperList(void)
{
    enum { CHOOSES, OPENS_PAGE, TAKEN_OFF };
    struct { u8 esper; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case CHOOSES:
        menu_shows.no_description = false;
        menu_list.kind = LIST_ESPERS;
        if (MenuListTurnPage()) {
            break;
        }
        MenuEsperHandMove();
        MenuExplainListed(&esper_texts);
        if (!(buttons.pressed & BUTTON_A)) {
            if (buttons.pressed & BUTTON_B) {
                menu_hands_shown &= ~HAND_ALL_MEMBERS;
                back_to_skills();
            }
            break;
        }
        MenuSoundChosen();
        k->esper = MenuChosenEntry();
        if (k->esper == NOTHING) {
            MenuEsperPutOn(NOTHING);
            MenuEsperLines();
            step->at = TAKEN_OFF;
            return flow_wait();
        }
        step->at = OPENS_PAGE;
        // fall through
    case OPENS_PAGE:
        if (MenuEsperPageOpen(k->esper) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        menu_step = STEP_ESPER_PAGE;
        break;
    case TAKEN_OFF:
        break;
    }
    return flow_done();
}

/*
 * @routine C3:2929 MenuEsperPutOn
 * WHAT IT DOES: Gives the member of the skills screen an esper, or none, and writes its name anew.
 */
void MenuEsperPutOn(u8 esper)
{
    menu_party[menu_chosen_number].character->esper = esper;
    MenuSkillsMemberEsper();
}

/*
 * @routine C3:293A MenuStepEsperRefused
 * WHAT IT DOES: Leaves the message about an esper that somebody else has on the screen for a while, then goes back to
 * the list.
 */
Flow MenuStepEsperRefused(void)
{
    enum { MESSAGE, CLOSES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case MESSAGE:
        if (menu_wait_frames != 0) {
            break;
        }
        MenuTextHere(&menu_items_texts, ITEMS_TEXT_WORN_BLANK, LETTERS_WHITE);
        step->at = CLOSES;
        // fall through
    case CLOSES:
        if (MenuEsperPageClose() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C3:2977 MenuStepBlitzList
 * WHAT IT DOES: The player looks through the blitzes; B goes back to the skills.
 */
void MenuStepBlitzList(void)
{
    menu_shows.no_description = false;
    MenuEightHandMove();
    MenuExplainListed(&blitz_texts);
    if (buttons.pressed & BUTTON_B) {
        back_to_skills();
    }
}

/*
 * @routine C3:298E MenuStepSwdTechList
 * WHAT IT DOES: The player looks through the SwdTechs; B goes back to the skills. In Japanese A on a known
 * one leaves the menu to give it a new name.
 * HOW: There, an unknown one is refused, and B is still looked at then. The small names are wiped a frame before the
 * list is left.
 */
Flow MenuStepSwdTechList(void)
{
    enum { LOOKS, LEAVES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LOOKS:
        menu_shows.no_description = false;
        MenuEightHandMove();
        MenuExplainListed(&swordtech_texts);
        if (JP && buttons.pressed & BUTTON_A) {
            if (MenuChosenEntry() != NOTHING) {
                menu_next_operand = MenuChosenEntry();
                menu_request.answer = MENU_ANSWER_SWORD_NAME;
                menu_step_next = STEP_LEAVE;
                menu_step = STEP_FADE_OUT;
                break;
            }
            refuse();
        }
        if (!(buttons.pressed & BUTTON_B)) {
            break;
        }
        step->at = LEAVES;
        if (JP) {
            MenuClearMap(LAYER_3, SCREEN_RIGHT);
            MenuSkillDescriptionTiles();
            return flow_wait();
        }
        // fall through
    case LEAVES:
        back_to_skills();
        break;
    }
    return flow_done();
}
