/* The main menu: its choices, choosing a member, and the plain fades between two screens. */
#include "battle/battle.h"
#include "battle/battle_rules.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* What was chosen in the main menu: menu_main_choice. */
enum { CHOICE_SKILLS = 1, CHOICE_EQUIP, CHOICE_RELICS, CHOICE_STATUS };

enum { FADE_FRAMES = 8 };

/*
 * @routine C3:1D71 MenuStepFadeOut
 * WHAT IT DOES: Begins to fade the picture out, and goes on to the step that waits for its end.
 */
void MenuStepFadeOut(void)
{
    MenuFadeOutStart();
    menu_wait_frames = FADE_FRAMES;
    menu_step = STEP_FADE_WAIT;
}

/*
 * @routine C3:1D7E MenuStepFadeIn
 * WHAT IT DOES: Begins to fade the picture in, and goes on to the step that waits for its end.
 */
void MenuStepFadeIn(void)
{
    MenuFadeInStart();
    menu_wait_frames = FADE_FRAMES;
    menu_step = STEP_FADE_WAIT;
}

/*
 * @routine C3:1D8B MenuStepFadeWait
 * WHAT IT DOES: Waits for a fade to end; then comes the step that was named to follow.
 */
void MenuStepFadeWait(void)
{
    if (menu_wait_frames == 0) {
        menu_step = menu_step_next;
    }
}

/*
 * @routine C3:1D94 MenuStepMainAgain
 * WHAT IT DOES: Goes back from choosing a member to the main menu's own choices, with the hand there again.
 */
void MenuStepMainAgain(void)
{
    MenuTaskStart(TASKS_FRONT, MenuMainHandTask);
    MenuHandTaskStart();
    menu_step = STEP_MAIN;
}

/*
 * @routine C3:1DD2 MenuPartyGearEffects
 * WHAT IT DOES: Has the equipment of all in the party worked out anew, as the menu is left.
 * HOW: Forgets the effects that hold for the whole party; each member then adds his own.
 */
static void work_out_gear(void)
{
    worn.party_effects = 0;
    for (unsigned place = 0; place < MENU_MEMBERS; place++) {
        if (menu_party[place].character != NULL) {
            BattleDoorEquipmentStats(menu_party[place].number);
        }
    }
}

/*
 * @routine C3:1DA4 MenuStepMain
 * WHAT IT DOES: The main menu, while one of its choices is to be made: A opens what the hand is at, left goes to the
 * members, to change their order, and B leaves the menu.
 */
void MenuStepMain(void)
{
    MenuClockFrame();
    if (buttons.pressed & BUTTON_A) {
        MenuMainChoose();
    } else if (buttons.pressed & BUTTON_LEFT) {
        MenuSoundHand();
        MenuMainToOrder();
    } else if (buttons.pressed & BUTTON_B) {
        menu_request.answer = 0;
        MenuSoundHandAlways();
        work_out_gear();
        menu_step_next = STEP_LEAVE;
        menu_step = STEP_FADE_OUT;
    }
}

/* Equipment and relics can be looked at for all members together. */
bool MenuGearOfAllOffered(void)
{
    return menu_main_choice == CHOICE_EQUIP || menu_main_choice == CHOICE_RELICS;
}

/*
 * @routine C3:1DE8 MenuStepMemberChoose
 * WHAT IT DOES: Choosing the member whose skills, equipment, relics or status are to be shown.
 * HOW: B goes back to the menu's choices. Left, for equipment and relics only, puts a hand beside every member. A opens
 * the screen for the member the hand is at, unless it has nothing for him.
 */
void MenuStepMemberChoose(void)
{
    static const u8 screens[] = {
        [CHOICE_SKILLS] = STEP_SKILLS_OPEN, [CHOICE_EQUIP] = STEP_EQUIP_OPEN, [CHOICE_RELICS] = STEP_RELIC_OPEN,
        [CHOICE_STATUS] = STEP_STATUS_OPEN
    };

    MenuClockFrame();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
        menu_step = STEP_MAIN_AGAIN;
        return;
    }
    if ((buttons.pressed & BUTTON_LEFT) && MenuGearOfAllOffered()) {
        MenuSoundHand();
        menu_hands_shown &= (u8)~(HAND_MAIN | HAND_SECOND);
        menu_step = STEP_MEMBERS_ALL;
        menu_member_row_kept = menu_hand.row;
        MenuAllHandsStart();
        return;
    }
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    menu_chosen_number = menu_hand.number;
    if (MenuMemberRefused()) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    menu_step_next = screens[menu_main_choice];
    menu_step = STEP_FADE_OUT;
    MenuSoundChosen();
}

/*
 * @routine C3:1E4E MenuMemberRefused
 * WHAT IT DOES: Tells whether the screen chosen in the main menu has nothing for the chosen member.
 * HOW: Skills need at least one kind he can use. The last of the characters have no equipment screen, and most of these
 * none for relics. All three are closed to who is fallen, petrified or a zombie. The status screen is open to
 * everybody.
 */
bool MenuMemberRefused(void)
{
    enum { NO_EQUIP_FROM = 13, NO_RELICS_FROM = 14 };
    const Character *character = menu_party[menu_chosen_number].character;
    bool kinds[SKILL_KINDS];

    switch (menu_main_choice) {
    case CHOICE_SKILLS:
        if (!MenuSkillsMark(character, kinds)) {
            return true;
        }
        break;
    case CHOICE_EQUIP:
        if (character->number >= NO_EQUIP_FROM) {
            return true;
        }
        break;
    case CHOICE_RELICS:
        if (character->number >= NO_RELICS_FROM) {
            return true;
        }
        break;
    default:
        return false;
    }
    return (character->states & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)) != 0;
}

/*
 * @routine C3:1EB5 MenuStepMembersAll
 * WHAT IT DOES: All members have a hand, to look at the whole party's equipment. B or right goes back to choosing one,
 * with the hand where it was.
 * HOW: The tasks run once out of turn, so that the change of hands shows at once.
 */
void MenuStepMembersAll(void)
{
    MenuClockFrame();
    if (buttons.pressed & (BUTTON_B | BUTTON_RIGHT)) {
        MenuSoundHandAlways();
        MenuMemberPlaces();
        MenuHandTaskStart();
        MenuTaskStart(TASKS_FRONT, MenuMemberHandTask);
        MenuTasksRun();
        menu_hand.row = menu_member_row_kept;
        menu_step = STEP_MEMBER_CHOOSE;
        menu_hands_shown &= (u8)~HAND_ALL_MEMBERS;
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_step = STEP_FADE_OUT;
        menu_step_next = STEP_PARTY_GEAR_OPEN;
    }
}
