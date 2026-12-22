/* The main menu: its choices, choosing a member, and the plain fades between two screens. */
#include "ff6.h"

/* New button presses: the pad's low byte at $08 and its high byte at $09. */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_LEFT = 0x02, BUTTON_RIGHT = 0x01 };

/* The menu step now ($26) and the one that follows a fade ($27). */
enum { STEP_FADE_OUT = 0x00, STEP_FADE_WAIT = 0x02, STEP_LEAVE = 0xFF };

/* What was chosen in the main menu, at $25. */
enum { CHOICE_SKILLS = 1, CHOICE_EQUIP = 2, CHOICE_RELICS = 3 };

/*
 * @routine C3:1D71 MenuStepFadeOut
 * WHAT IT DOES: Menu step $00: begins to fade the picture out.
 * HOW: Starts the fading task, 8 frames of it, and goes on to the step that waits for its end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepFadeOut(void)
{
    enum { FRAMES = 8 };

    MenuFadeOutStart();
    wr16(menu_wait_frames, FRAMES);
    wr8(menu_step, STEP_FADE_WAIT);
}

/*
 * @routine C3:1D7E MenuStepFadeIn
 * WHAT IT DOES: Menu step $01: begins to fade the picture in.
 * HOW: As the fade out, with the other task.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepFadeIn(void)
{
    enum { FRAMES = 8 };

    MenuFadeInStart();
    wr16(menu_wait_frames, FRAMES);
    wr8(menu_step, STEP_FADE_WAIT);
}

/*
 * @routine C3:1D8B MenuStepFadeWait
 * WHAT IT DOES: Menu step $02: waits for a fade to end.
 * HOW: When $20 has run down, the step that $27 names comes next.
 * WAITS: no; it is called once a frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepFadeWait(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, rd8(menu_step_next));
    }
}

/*
 * @routine C3:1D94 MenuStepMainAgain
 * WHAT IT DOES: Menu step $03: goes back from choosing a member to the main menu's own choices.
 * HOW: Starts the tasks of the menu's cursor and the pointing hand again, then step $05.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMainAgain(void)
{
    (void)MenuTaskStart(0, at_MenuMainHandTask);
    (void)MenuHandTaskStart();
    wr8(menu_step, 0x05);
}

/*
 * @routine C3:1DA4 MenuStepMain
 * WHAT IT DOES: Menu step $05: the main menu, while one of its choices is to be made.
 * HOW: A opens what the cursor stands at. Left goes to the members, to change their order. B
 * leaves the menu: the answer for the field is 0, and the whole party's equipment is worked
 * out anew.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMain(void)
{
    MenuClockFrame();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuMainChoose();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_LEFT) {
        MenuSoundHand();
        MenuMainToOrder();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        wr8(menu_answer, 0);
        MenuSoundHandAlways();
        MenuPartyGearEffects();
        wr8(menu_step_next, STEP_LEAVE);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:1DD2 MenuPartyGearEffects
 * WHAT IT DOES: Has the equipment of all in the party worked out anew, as the menu is left.
 * HOW: Clears the effects at $11DF that hold for the whole party; each member then adds his own.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPartyGearEffects(void)
{
    enum { NOBODY = 0x80, PARTY = 4 };
    u16 place;

    wr8(party_worn_effects, 0);
    place = rd16(zero_word);
    do {
        u8 member = rd8(DP(menu_party_members, place));

        if (!(member & NOBODY)) {
            BattleDoorEquipmentStats(member);
        }
        place++;
    } while (place != PARTY);
}

/*
 * @routine C3:1DE8 MenuStepMemberChoose
 * WHAT IT DOES: Menu step $06: choosing the member whose skills, equipment, relics or status are to
 * be shown.
 * HOW: B goes back to the menu's choices. Left, for equipment and relics only, puts a cursor on every
 * member, step $37. A takes the member the cursor is at, unless the screen has nothing for
 * him; then only the buzzer and a flicker of the picture answer. The screen's first step
 * comes from a table by the choice at $25.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMemberChoose(void)
{
    u16 choice;

    MenuClockFrame();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        clear8(menu_hands_shown, 0x05);
        wr8(menu_step, 0x03);
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_LEFT) {
        u8 screen = rd8(menu_main_choice);

        if (screen == CHOICE_EQUIP || screen == CHOICE_RELICS) {
            MenuSoundHand();
            clear8(menu_hands_shown, 0x06);
            wr8(menu_step, 0x37);
            wr8(menu_member_row_kept, rd8(menu_hand_row));
            MenuAllHandsStart();
            return;
        }
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    wr8(menu_chosen_number, rd8(menu_hand_number));
    if (MenuMemberRefused()) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    choice = rd8(menu_main_choice);
    wr8(menu_step_next, rd8(member_screen_steps + choice));
    wr8(menu_step, STEP_FADE_OUT);
    MenuSoundChosen();
}

/* The record of the member chosen at $28. */
static u16 chosen_record(void)
{
    u8 entry = (u8)(rd8(menu_chosen_number) << 1);

    return rd16(DP(menu_member_records, entry));
}

/* If none of the seven kinds of skills is written in the colour for "can be used". */
static bool has_no_skills(void)
{
    enum { GREY = 0x24, KINDS = 7 };
    u16 kind = rd16(zero_word);

    do {
        if (rd8(DP(skill_kind_attributes, kind)) != GREY) {
            return false;
        }
        kind++;
    } while (kind != KINDS);
    return true;
}

/*
 * @routine C3:1E4E MenuMemberRefused
 * WHAT IT DOES: Tells whether the screen chosen in the main menu has nothing for the member at $28.
 * HOW: Skills need at least one kind he can use. Characters from $0D on have no equipment
 * screen, those from $0E on none for relics. All three are closed to who is fallen, petrified or a
 * zombie. The status screen is open to everybody.
 * WAITS: no.
 * Entry: nothing. Exit: carry set if refused.
 */
bool MenuMemberRefused(void)
{
    enum { NO_EQUIP_FROM = 0x0D, NO_RELICS_FROM = 0x0E, FALLEN_STONE_ZOMBIE = 0xC2 };
    u8 screen = rd8(menu_main_choice);
    u16 record;

    switch (screen) {
    case CHOICE_SKILLS:
        (void)MenuSkillsMark();
        if (has_no_skills()) {
            return true;
        }
        break;
    case CHOICE_EQUIP:
        record = chosen_record();
        if (rd8(zero_word + record) >= NO_EQUIP_FROM) {
            return true;
        }
        break;
    case CHOICE_RELICS:
        record = chosen_record();
        if (rd8(zero_word + record) >= NO_RELICS_FROM) {
            return true;
        }
        break;
    default:
        return false;
    }
    record = chosen_record();
    return (rd8(menu_send_first_to + record) & FALLEN_STONE_ZOMBIE) != 0;
}

/*
 * @routine C3:1EB5 MenuStepMembersAll
 * WHAT IT DOES: Menu step $37: all members have a cursor, to look at the whole party's equipment.
 * HOW: B or right goes back to choosing one, with the cursor where it was: the four cursors go, the single
 * one and the hand come again, and the tasks run once out of turn so that the change shows at
 * once. A fades out to step $38.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMembersAll(void)
{
    MenuClockFrame();
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) || (rd8(menu_buttons_new + 1) & BUTTON_RIGHT)) {
        MenuSoundHandAlways();
        MenuMemberPlaces();
        (void)MenuHandTaskStart();
        (void)MenuTaskStart(0, at_MenuMemberHandTask);
        (void)MenuTasksRun();
        wr8(menu_hand_row, rd8(menu_member_row_kept));
        wr8(menu_step, 0x06);
        clear8(menu_hands_shown, 0x08);
        return;
    }
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        wr8(menu_step, STEP_FADE_OUT);
        wr8(menu_step_next, 0x38);
    }
}
