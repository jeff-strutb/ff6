/* relic_screen.c: the relic screen: opening it, its steps, and what follows when relics change the hands' use. */
#include "data/menu_gear_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

enum { UMARO = 0x0D };
static MenuStep relic_step_before;      /* $D1: the step the screen was at, for the place of the notice */
static u8 notice_frames;                /* $22: left for the notice */

/* B on the slots: the hand goes back to the row of choices. */
static void back_to_choices(void)
{
    MenuSoundHandAlways();
    MenuRelicOptionsHandLayout();
    MenuRelicOptionsHandPlace();
    menu_step = STEP_RELIC_CHOICES;
}

/*
 * @routine C3:9E50 MenuRelicReady
 * WHAT IT DOES: Begins a relic screen: screen off, scrolling set up, the description line made ready but held back, the
 * hand on the row of choices.
 */
static void MenuRelicReady(void)
{
    MenuScreenOff();
    MenuWindowMaskStop();
    menu_list.first_row = 0;
    menu_list.map_row = 0;
    menu_shows.no_description = true;
    relic_step_before = STEP_RELIC_CHOICES;
    MenuDescriptionReady();
    MenuGearLineSpacing();
    MenuRelicOptionsHandLayout();
    MenuRelicOptionsHandPlace();
    MenuHandTaskStart();
}

/*
 * @routine C3:9E4B MenuStepRelicOpen
 * @routine C3:9E6F MenuRelicFinish
 * WHAT IT DOES: STEP_RELIC_OPEN: opens the relic screen of the chosen member, at the row of choices.
 */
void MenuStepRelicOpen(void)
{
    MenuRelicReady();
    MenuRelicScreenDraw();
    menu_step = STEP_FADE_IN;
    menu_step_next = STEP_RELIC_CHOICES;
    MenuScreenOn();
}

/*
 * @routine C3:9E99 MenuRelicSlotsReady
 * WHAT IT DOES: Draws the relic screen for choosing a slot: the row of choices is out of sight.
 */
static void MenuRelicSlotsReady(void)
{
    MenuRelicReady();
    MenuRelicScreenDraw();
    MenuGearScreenOther();
}

/*
 * @routine C3:9EA8 MenuRelicSlotsCursor
 * @routine C3:9EB3 MenuRelicFinishOpening
 * WHAT IT DOES: Puts the hand on the relic slots and lets the screen fade in, with a step to follow.
 */
static void open_slots(MenuStep next)
{
    MenuRelicSlotsHandLayout();
    MenuRelicSlotsHandPlace();
    menu_step = STEP_FADE_IN;
    menu_step_next = next;
    MenuScreenOn();
}

/*
 * @routine C3:9E7D MenuStepRelicSlotsOpen
 * WHAT IT DOES: STEP_RELIC_SLOTS_OPEN: opens the relic screen straight at the slots, under "EQUIP", when L or R changes
 * the member.
 */
void MenuStepRelicSlotsOpen(void)
{
    MenuRelicSlotsReady();
    MenuTextEquip();
    open_slots(STEP_RELIC_SLOT);
}

/*
 * @routine C3:9E8B MenuStepRelicRemoveOpen
 * WHAT IT DOES: STEP_RELIC_REMOVE_OPEN: opens the relic screen straight at the slots, under "REMOVE".
 */
void MenuStepRelicRemoveOpen(void)
{
    MenuRelicSlotsReady();
    MenuTextRemove();
    open_slots(STEP_RELIC_REMOVE_SLOT);
}

/* The hand goes to the relic slots; the step that follows. */
static void choose_slots(MenuStep step)
{
    MenuRelicSlotsHandLayout();
    MenuRelicSlotsHandPlace();
    menu_step = step;
}

/*
 * @routine C3:9FDB MenuRelicChoiceEquip
 * WHAT IT DOES: First choice: the hand goes to the slots, to put a relic on.
 */
static void MenuRelicChoiceEquip(void)
{
    MenuGearScreenOther();
    MenuTextEquip();
    choose_slots(STEP_RELIC_SLOT);
}

/*
 * @routine C3:9FEC MenuRelicChoiceRemove
 * WHAT IT DOES: Second choice: the hand goes to the slots, to take a relic off.
 */
static void MenuRelicChoiceRemove(void)
{
    MenuGearScreenOther();
    MenuTextRemove();
    choose_slots(STEP_RELIC_REMOVE_SLOT);
}

/*
 * @routine C3:9FCF MenuRelicChoice
 * WHAT IT DOES: Does what was chosen in the row of the relic screen: equip or remove.
 */
static void MenuRelicChoice(void)
{
    if (menu_hand.number == 0) {
        MenuRelicChoiceEquip();
    } else {
        MenuRelicChoiceRemove();
    }
}

/*
 * @routine C3:9EE6 MenuRelicNoteStep
 * WHAT IT DOES: Notes the step the relic screen is at, for the place of the notice about equipment.
 */
static void MenuRelicNoteStep(void)
{
    relic_step_before = menu_step;
}

/*
 * @routine C3:9EB8 MenuStepRelicChoices
 * WHAT IT DOES: STEP_RELIC_CHOICES: the row of choices of the relic screen, equip or remove.
 * HOW: A does what was chosen. B leaves the screen, by way of the check whether the equipment has to be changed as
 * well. L and R open the screen for another member, after the same check.
 */
void MenuStepRelicChoices(void)
{
    MenuGearScreenTop();
    MenuRelicOptionsWrite();
    MenuRelicOptionsHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        MenuRelicChoice();
        return;
    }
    MenuRelicNoteStep();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        MenuRelicLeave();
        return;
    }
    menu_gear_other_member(STEP_RELIC_OPEN);
}

/* Whether a relic changes what the hands and the body may carry. */
static bool changes_equipment(u16 relic)
{
    enum { GAUNTLET = 0xD0, GENJI_GLOVE = 0xD1, MERIT_AWARD = 0xDA };

    return relic == GENJI_GLOVE || relic == GAUNTLET || relic == MERIT_AWARD;
}

/*
 * @routine C3:9F5C MenuRelicChangeCheck
 * WHAT IT DOES: Finds out whether the change of relics means that the equipment must be changed.
 * HOW: If both relics are the ones worn when the screen was opened, no. Else yes if one of the old or of the new ones
 * is the Gauntlet, the Genji Glove or the Merit Award, even if that one stayed on. The same two changed about count as
 * a change.
 */
static bool MenuRelicChangeCheck(const Character *member)
{
    const u16 *now = &member->gear[GEAR_RELIC_1], *before = menu_relics_before;

    if (now[0] == before[0] && now[1] == before[1]) {
        return false;
    }
    return changes_equipment(before[0]) || changes_equipment(before[1]) || changes_equipment(now[0]) ||
           changes_equipment(now[1]);
}

/*
 * @routine C3:9F1C MenuRelicNotice
 * WHAT IT DOES: Writes the notice "Equipment changed" with "Optimum" or "Empty", by the player's setting, and names the
 * step that does it. From the row of choices the second text stands two rows higher.
 */
static void MenuRelicNotice(void)
{
    bool high = relic_step_before == STEP_RELIC_CHOICES;

    MenuTextHeadingBlank();
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_CHANGED, LETTERS_WHITE);
    if (game.settings.relics_leave_empty) {
        menu_step_next = STEP_EQUIP_EMPTY_OPEN;
        MenuTextHere(&menu_gear_texts, high ? GEAR_TEXT_EMPTY_HIGH : GEAR_TEXT_EMPTY, LETTERS_WHITE);
    } else {
        menu_step_next = STEP_EQUIP_BEST_OPEN;
        MenuTextHere(&menu_gear_texts, high ? GEAR_TEXT_BEST_HIGH : GEAR_TEXT_BEST, LETTERS_WHITE);
    }
}

/*
 * @routine C3:9EEB MenuRelicLeave
 * WHAT IT DOES: Leaves a member's relics: back to the main menu, or, if a relic that changes the use of the hands was
 * put on or taken off, to the notice that the equipment is changed. Umaro is never asked. True when it is the notice.
 */
bool MenuRelicLeave(void)
{
    enum { NOTICE_FRAMES = 240 };
    const Character *member = MenuTakeUpChosenMember();

    MenuGearSumsUp();
    if (member->number != UMARO && MenuRelicChangeCheck(member)) {
        menu_hands_shown &= (u8)~HAND_ANY;
        MenuRelicNotice();
        notice_frames = NOTICE_FRAMES;
        menu_step = STEP_RELIC_NOTICE;
        return true;
    }
    menu_step_next = STEP_MAIN_OPEN;
    menu_step = STEP_FADE_OUT;
    return false;
}

/*
 * @routine C3:9FB1 MenuStepRelicNotice
 * WHAT IT DOES: STEP_RELIC_NOTICE: shows the notice about the equipment until its time is up or L, R or B is pressed.
 */
void MenuStepRelicNotice(void)
{
    if (notice_frames == 0) {
        menu_step = STEP_FADE_OUT;
        return;
    }
    notice_frames--;
    if (buttons.pressed & (BUTTON_R | BUTTON_L | BUTTON_B)) {
        menu_step = STEP_FADE_OUT;
    }
}

/*
 * @routine C3:9FFD MenuStepRelicSlot
 * WHAT IT DOES: STEP_RELIC_SLOT: the player chooses the slot to put a relic in.
 * HOW: A lists the relics in the bag and goes to that list; if there are none the step comes back here. B goes back to
 * the row of choices. L and R open the same screen for another member.
 */
Flow MenuStepRelicSlot(void)
{
    enum { START, LIST_CLEARED, LIST_DRAWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        MenuRelicSlotsHandMove();
        if (buttons.pressed & BUTTON_A) {
            MenuSoundChosen();
            menu_row_kept = menu_hand.row;
            menu_step = STEP_RELIC_ITEM;
            MenuListRelics();
            MenuListSort();
            MenuWearListOpen();
            menu_step_next = STEP_RELIC_SLOT;
            MenuClearMap(LAYER_1, SCREEN_FIRST);
            step->at = LIST_CLEARED;
            return flow_wait();
        }
        if (buttons.pressed & BUTTON_B) {
            back_to_choices();
        } else {
            MenuRelicNoteStep();
            menu_gear_other_member(STEP_RELIC_SLOTS_OPEN);
        }
        break;
    case LIST_CLEARED:
        MenuWearListDraw();
        MenuGearFiguresCompare();
        step->at = LIST_DRAWN;
        return flow_wait();
    case LIST_DRAWN:
        break;
    }
    return flow_done();
}

/*
 * @routine C3:A1D8 MenuRelicDescribe
 * WHAT IT DOES: Makes ready the description of the relic under the hand in the list.
 */
static void MenuRelicDescribe(void)
{
    MenuExplain(&item_texts, menu_gear_list_item(menu_hand.number));
}

/*
 * @routine C3:A097 MenuStepRelicItem
 * WHAT IT DOES: STEP_RELIC_ITEM: the player chooses the relic to put on, while its description and the figures it would
 * give are shown.
 * HOW: A gives the relic worn before to the bag and takes the new one out of it. After that, or with B, the list, the
 * figures and the description go and the hand is on the slot again.
 */
void MenuStepRelicItem(void)
{
    menu_shows.no_description = false;
    MenuWearListCursor();
    MenuGearFiguresCompare();
    MenuRelicDescribe();
    if (buttons.pressed & BUTTON_A) {
        u16 *slot = &MenuTakeUpChosenMember()->gear[GEAR_RELIC_1 + menu_row_kept];
        u16 item;

        MenuSoundChosen();
        if (*slot != NOTHING) {
            MenuBagAdd(*slot);
        }
        item = menu_gear_list_item(menu_hand.number);
        *slot = item;
        MenuBagTake(item);
        MenuRelicWornDraw();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    menu_shows.no_description = true;
    MenuNewFiguresWipe();
    MenuGearListShow(false);
    menu_hands_shown &= (u8)~(HAND_CHOSEN | ARROWS);
    MenuRelicSlotsHandLayout();
    menu_hand.row = menu_row_kept;
    MenuRelicSlotsHandPlace();
    menu_step = STEP_RELIC_SLOT;
}

/*
 * @routine C3:A10A MenuStepRelicRemoveSlot
 * WHAT IT DOES: STEP_RELIC_REMOVE_SLOT: the player chooses the relic to take off.
 * HOW: A gives what is in the slot back to the bag and stays. B goes back to the row of choices. L and R open the same
 * screen for another member.
 */
void MenuStepRelicRemoveSlot(void)
{
    MenuRelicSlotsHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_gear_to_bag(&MenuTakeUpChosenMember()->gear[GEAR_RELIC_1 + menu_hand.number]);
        MenuRelicWornDraw();
    }
    if (buttons.pressed & BUTTON_B) {
        back_to_choices();
        return;
    }
    MenuRelicNoteStep();
    menu_gear_other_member(STEP_RELIC_REMOVE_OPEN);
}
