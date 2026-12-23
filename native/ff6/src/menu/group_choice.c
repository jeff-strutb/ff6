/* The screen where the characters are divided into parties: the menu steps that run it. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

HandChoice group_hand_kept;

/* The place chosen first. */
static u8 first_place;

enum { FADE_FRAMES = 8, MESSAGE_FRAMES = 32 };

/* The sound of a mistake, and the blur that goes with it. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/*
 * @routine C3:70FC MenuGroupsReady
 * WHAT IT DOES: Begins the screen: black, scrolling at 0, tasks cleared, hand and figures to be shown.
 */
static void begin_screen(void)
{
    MenuScreenOff();
    MenuClearScroll();
    picture_lines_off(NSHVC_LINE_SCROLL_X + LAYER_1);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    menu_hands_shown = HAND_MAIN;
    figures_shown |= FIGURES_SECOND_GO | FIGURES_THIRD_GO;
}

/*
 * @routine C3:7114 MenuGroupsShow
 * WHAT IT DOES: Draws the screen and lets it fade in; the first choice follows.
 */
static void show_screen(void)
{
    MenuHandTaskStart();
    MenuGroupsScrollTable();
    MenuGroupsDraw();
    MenuGroupsPortrait();
    MenuGroupsVitals();
    menu_step_next = STEP_GROUPS_FIRST;
    menu_step = STEP_GROUPS_FADE_IN;
    MenuScreenOn();
}

/*
 * @routine C3:70E7 MenuStepGroupsOpen
 * WHAT IT DOES: Opens the screen where characters are divided into parties, with the hand in the upper part.
 */
void MenuStepGroupsOpen(void)
{
    begin_screen();
    group_hand_below = false;
    first_place = 0;
    MenuGroupsBuild();
    MenuGroupsLayoutUpper();
    MenuGroupsPlaceUpper();
    show_screen();
}

/*
 * @routine C3:7131 MenuStepGroupsReopen
 * WHAT IT DOES: Opens the screen again after a look at a character's status, with the hand where it was.
 */
void MenuStepGroupsReopen(void)
{
    begin_screen();
    MenuGroupsBuildRest();
    if (!group_hand_below) {
        MenuGroupsLayoutUpper();
        menu_hand.column = group_hand_kept.column;
        menu_hand.row = group_hand_kept.row;
        MenuGroupsPlaceUpper();
    } else {
        menu_hand.column = 0;           /* what another screen left is no column here */
        MenuGroupsHandDown();
        menu_hand.column = group_hand_kept.column;
        menu_hand.row = group_hand_kept.row;
        MenuGroupsHandPlace();
    }
    show_screen();
}

/* A finger leads the hand to the part of the screen it is on; where in it is found with the hand's places. */
static void follow_finger(void)
{
    enum { POOL_FROM = 88, PARTIES_FROM = 148, PARTIES_END = 212 };     /* lines */
    s16 line;
    bool below;

    if (!MenuTouchLine(&line) || line < POOL_FROM || line >= PARTIES_END) {
        return;
    }
    below = line >= PARTIES_FROM;
    if (below == group_hand_below) {
        return;
    }
    group_hand_below = below;
    if (below) {
        MenuGroupsHandDown();
    } else {
        MenuGroupsLayoutUpper();
    }
}

/*
 * @routine C3:71B9 MenuGroupsMove
 * WHAT IT DOES: Shows who is under the hand and moves the hand, also between the characters in no party and the
 * parties: down from the second row goes to the parties, up from the first row of these goes back. False if the hand
 * has changed parts; nothing else is done in that frame then.
 */
static bool move_hand(void)
{
    enum { LAST_ROW = 1 };

    MenuGroupsShowMember();
    if ((buttons.repeating & BUTTON_DOWN) && menu_hand.row == LAST_ROW && !group_hand_below) {
        group_hand_below = true;
        MenuGroupsHandDown();
        MenuSoundHand();
        return false;
    }
    if ((buttons.repeating & BUTTON_UP) && menu_hand.row == 0 && group_hand_below) {
        u8 column = menu_hand.column;

        group_hand_below = false;
        MenuGroupsLayoutUpper();
        menu_hand.row = LAST_ROW;
        MenuGroupsColumnUp(column);
        MenuGroupsPlaceUpper();
        MenuSoundHand();
        return false;
    }
    follow_finger();
    MenuGroupsHandMove();
    return true;
}

/* The first of the parties without a member; past the last one when there is none. */
static unsigned first_empty_group(void)
{
    for (unsigned group = 0; group < group_count(); group++) {
        const u8 *members = &group_places[POOL_PLACES + group * GROUP_MEMBERS];
        unsigned slot = 0;

        while (slot < GROUP_MEMBERS && members[slot] == NOTHING) {
            slot++;
        }
        if (slot == GROUP_MEMBERS) {
            return group;
        }
    }
    return group_count();
}

/*
 * @routine C3:7296 MenuGroupsTryLeave
 * WHAT IT DOES: Leaves the screen if every party has at least one member; if not, says for a while how many parties are
 * needed, or, with one to form, that there is no one there.
 */
static void try_to_leave(void)
{
    if (first_empty_group() < group_count()) {
        MenuSoundWrong();
        if (group_count() == 1) {
            MenuTextHere(&party_texts, PARTY_TEXT_NO_ONE_THERE, LETTERS_WHITE);
        } else {
            MenuTextHere(&party_texts, PARTY_TEXT_GROUPS_NEEDED, LETTERS_WHITE);
            MenuGroupsNumber(MENU_PLACE(LAYER_1, 19, 3));
        }
        menu_wait_frames = MESSAGE_FRAMES;
        menu_step = STEP_GROUPS_MESSAGE;
        return;
    }
    MenuSoundHandAlways();
    menu_request.answer = 0;
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_GROUPS_FADE_OUT;
}

/*
 * @routine C3:7168 MenuStepGroupsFirst
 * WHAT IT DOES: The first of the two places is chosen; a character who may not be moved is refused. Start or B ends the
 * screen if every party has someone in it.
 */
void MenuStepGroupsFirst(void)
{
    enum { HAND_BEGINS_AMONG_PARTIES = 2 };

    if (!move_hand()) {
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        MenuTask *chosen;

        if (group_locked(group_places[group_hand_place()])) {
            refuse();
            return;
        }
        MenuSoundChosen();
        first_place = group_hand_place();
        menu_step = STEP_GROUPS_SECOND;
        chosen = MenuChosenHandStartAbove();
        if (group_hand_below) {
            chosen->state = HAND_BEGINS_AMONG_PARTIES;
        }
        return;
    }
    if (buttons.pressed & (BUTTON_START | BUTTON_B)) {
        try_to_leave();
    }
}

/* Where somebody is who stands in a place: as the one there has it, or, when it is empty, by the place itself. */
static CharacterPlace whereabouts(u8 place)
{
    CharacterPlace at = { .present = true };

    if (group_places[place] != NOTHING) {
        return game.places[group_places[place]];
    }
    if (place >= POOL_PLACES) {
        at.party = (u8)((place - POOL_PLACES) / GROUP_MEMBERS + 1);
        at.slot = (place - POOL_PLACES) % GROUP_MEMBERS;
    }
    return at;
}

/* Sends whoever stands in a place somewhere else. The row he fights in stays his own. */
static void send_to(u8 place, CharacterPlace at)
{
    u8 who = group_places[place];

    if (who != NOTHING) {
        at.back_row = game.places[who].back_row;
        game.places[who] = at;
    }
}

/*
 * @routine C3:72F8 MenuGroupsExchange
 * WHAT IT DOES: Exchanges the characters of the two chosen places, or moves one to an empty place.
 */
static void exchange(u8 one, u8 other)
{
    CharacterPlace at_one = whereabouts(one), at_other = whereabouts(other);
    u8 who = group_places[one];

    send_to(one, at_other);
    send_to(other, at_one);
    group_places[one] = group_places[other];
    group_places[other] = who;
}

/*
 * @routine C3:720C MenuStepGroupsSecond
 * WHAT IT DOES: The second place is chosen and the two are exchanged. The same place twice shows that character's
 * status; B gives the first choice up.
 * HOW: To exchange, the figures' tasks are told to end, the tasks run once so that they do, and the places and figures
 * are made anew. An empty place chosen twice is refused.
 */
void MenuStepGroupsSecond(void)
{
    if (!move_hand()) {
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        u8 place = group_hand_place();

        if (group_locked(group_places[place])) {
            refuse();
            return;
        }
        if (place != first_place) {
            MenuSoundChosen();
            figures_shown &= (u8)~(FIGURES_STAY | FIGURES_SECOND_GO | FIGURES_THIRD_GO);
            exchange(first_place, place);
            MenuTasksRun();
            MenuGroupsBuildRest();
            menu_step = STEP_GROUPS_FIRST;
            menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
            return;
        }
        if (group_places[place] != NOTHING) {
            MenuSoundChosen();
            group_hand_kept = (HandChoice){ menu_hand.column, menu_hand.row };
            menu_step_next = STEP_LOOK_OPEN;
            menu_step = STEP_GROUPS_FADE_OUT;
            menu_step_after_status = STEP_GROUPS_REOPEN;
            return;
        }
        refuse();
        return;
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step = STEP_GROUPS_FIRST;
        menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
    }
}

/*
 * @routine C3:79F0 MenuStepGroupsFadeOut
 * WHAT IT DOES: Starts this screen's fade out, on which the vitals go on being shown.
 */
void MenuStepGroupsFadeOut(void)
{
    MenuFadeOutStart();
    menu_wait_frames = FADE_FRAMES;
    menu_step = STEP_GROUPS_FADE_WAIT;
    MenuGroupsShowMember();
}

/*
 * @routine C3:79FF MenuStepGroupsFadeIn
 * WHAT IT DOES: Starts this screen's fade in.
 */
void MenuStepGroupsFadeIn(void)
{
    MenuFadeInStart();
    menu_wait_frames = FADE_FRAMES;
    menu_step = STEP_GROUPS_FADE_WAIT;
    MenuGroupsShowMember();
}

/*
 * @routine C3:7A0E MenuStepGroupsFadeWait
 * WHAT IT DOES: Waits for this screen's fade to end, then goes to the next step.
 */
void MenuStepGroupsFadeWait(void)
{
    if (menu_wait_frames == 0) {
        menu_step = menu_step_next;
    }
    MenuGroupsShowMember();
}

/*
 * @routine C3:7A87 MenuStepGroupsMessage
 * WHAT IT DOES: Leaves a message standing for a while, then puts the title back and goes on with the first choice.
 */
void MenuStepGroupsMessage(void)
{
    if (menu_wait_frames == 0) {
        menu_step = STEP_GROUPS_FIRST;
        MenuGroupsTitle();
    }
    MenuGroupsShowMember();
}
