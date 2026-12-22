/* The lists of the skills screen: magic, lores, dances, rages, espers, blitzes and SwdTechs. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_FADE_OUT = 0x00,
    STEP_SKILLS = 0x0A,
    STEP_MAGIC_ON_MEMBER = 0x3A,
    STEP_ESPER = 0x4D,
    STEP_LEAVE = 0xFF
};

enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_Y = 0x40 };

/* Which list is on the screen, at $2A, for the routine that turns its pages. */
enum { LIST_MAGIC = 1, LIST_LORES = 2, LIST_RAGES = 3, LIST_ESPERS = 4 };

enum { ALL_MEMBERS_HANDS = 0x08, NOTHING = 0xFF };

/* The wrong choice sound and the flicker of the picture. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/*
 * @routine C3:27E2 MenuStepMagicList
 * WHAT IT DOES: Step $1A: the player picks a spell. Y changes between showing the magic points a
 * spell takes and how far it is learnt; B goes back to the skills; A casts a spell that can be
 * cast here.
 * HOW: The list and the text beside it are sent by turns. A spell may be cast when its colour in
 * the list at $9E09 is $20. X-Zone and Warp leave the menu at once with answer 4 or 3, if bit 0
 * or bit 1 of $0201 says that the place can be left so; the magic points are taken off first.
 * Any other spell goes on to the choice of a member, with the hand's place noted at $8E and $90
 * and the spell's place in the list at $99.
 * WAITS: no.
 * Entry: carry, which is not used. Exit: nothing.
 */
void MenuStepMagicList(bool c)
{
    enum { TEXT_ENABLED = 0x20, SPELL_X_ZONE = 0x12, SPELL_WARP = 0x2A };
    enum { MAY_X_ZONE = 0x01, MAY_WARP = 0x02, ANSWER_WARP = 3, ANSWER_X_ZONE = 4 };
    u8 spell, answer;

    (void)c;
    clear8(menu_mode_flags, 0x10);
    wr8(menu_list_kind, LIST_MAGIC);
    MenuAskLayer1();
    if (rd8(play_time_frames) & 1) {
        MenuAskAlsoLayer3Second();
    } else {
        MenuLetterStripAsk();
    }
    if (MenuListTurnPage()) {
        return;
    }
    MenuMagicHandMove();
    MenuExplainSpell();
    MenuMagicCostNow();
    if (rd8(menu_buttons_new + 1) & BUTTON_Y) {
        MenuSoundChosen();
        wr8(menu_screen_value_2, rd8(menu_screen_value_2) ^ 0xFF);
        set8(menu_mode_flags, 0x10);
        MenuMagicList();
        MenuMagicLines();
        return;
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        if (rd8(menu_buttons_new + 1) & BUTTON_B) {
            MenuAskLayer1();
            MenuListToSkills();
        }
        return;
    }
    if (rd8(menu_second_list + rd8(menu_hand_number)) != TEXT_ENABLED) {
        refuse();
        return;
    }
    MenuSoundChosen();
    wr16(menu_list_place_kept, rd16(menu_hand_list_column));
    wr8(menu_list_first_row_kept, rd8(menu_list_first_row));
    wr8(menu_screen_value_1, rd8(menu_hand_number));
    spell = MenuSpellChosen();
    if (spell == SPELL_X_ZONE) {
        if (!(rd8(menu_operand) & MAY_X_ZONE)) {
            refuse();
            return;
        }
        answer = ANSWER_X_ZONE;
    } else if (spell == SPELL_WARP) {
        if (!(rd8(menu_operand) & MAY_WARP)) {
            refuse();
            return;
        }
        answer = ANSWER_WARP;
    } else {
        wr8(menu_step_next, STEP_MAGIC_ON_MEMBER);
        wr8(menu_step, STEP_FADE_OUT);
        return;
    }
    wr8(menu_answer, answer);
    MenuCasterPay();
    wr8(menu_step_next, STEP_LEAVE);
    wr8(menu_step, STEP_FADE_OUT);
}

/*
 * @routine C3:288A MenuStepLoreList
 * WHAT IT DOES: Step $1B: the player looks through the lores; B goes back to the skills.
 * HOW: Turns pages or moves the hand and draws the description.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLoreList(void)
{
    clear8(menu_mode_flags, 0x10);
    wr8(menu_list_kind, LIST_LORES);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        return;
    }
    MenuLoreHandMove();
    MenuExplainLore();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuListToSkills();
    }
}

/*
 * @routine C3:28AA MenuStepDanceList
 * WHAT IT DOES: Step $1C: the player looks through the dances; B goes back to the skills.
 * HOW: Moves the hand; dances have no description.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepDanceList(void)
{
    MenuAskLayer1();
    MenuEightHandMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuListToSkills();
    }
}

/*
 * @routine C3:28BA MenuStepRageList
 * WHAT IT DOES: Step $1D: the player looks through the rages; B goes back to the skills.
 * HOW: Turns pages or moves the hand. The two versions have the list in other columns, so each
 * calls its own routine for the hand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRageList(void)
{
    wr8(menu_list_kind, LIST_RAGES);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        return;
    }
#if JP
    MenuEsperHandMove();
#else
    MenuRageHandMove();
#endif
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuListToSkills();
    }
}

/*
 * @routine C3:28D3 MenuStepEsperList
 * WHAT IT DOES: Step $1E: the player picks an esper to look at; an empty place takes off the one
 * the member has. B goes back to the skills.
 * HOW: The espers in the list are at $9D89, $FF for an empty place. Step $4D shows one, with its
 * number at $99. Taking off writes $FF to the member's record and draws the list again.
 * WAITS: one vertical blank when an esper is taken off, to send the new screen; more when one is
 * shown.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEsperList(void)
{
    clear8(menu_mode_flags, 0x10);
    wr8(menu_list_kind, LIST_ESPERS);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        return;
    }
#if JP
    MenuLoreHandMove();
#else
    MenuEsperHandMove();
#endif
    MenuExplainEsper();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u8 esper;

        MenuSoundChosen();
        esper = rd8(menu_list_entries + rd8(menu_hand_number));
        if (esper != NOTHING) {
            wr8(menu_screen_value_1, esper);
            MenuEsperPageOpen();
            wr8(menu_step, STEP_ESPER);
            return;
        }
        wr8(menu_scratch_byte_1, NOTHING);
        (void)MenuEsperLines(MenuEsperPutOn());
        MenuAskLayer1Second();
        MenuWaitVblank();
        MenuAskLayer1();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        clear8(menu_hands_shown, ALL_MEMBERS_HANDS);
        MenuListToSkills();
    }
}

/*
 * @routine C3:2929 MenuEsperPutOn
 * WHAT IT DOES: Gives the member of the skills screen an esper, or none.
 * HOW: Writes the number at $E0 to byte $1E of the record and draws the esper's name anew.
 * WAITS: no.
 * Entry: the esper at $E0, $FF for none. Exit: carry as the drawing leaves it.
 */
bool MenuEsperPutOn(void)
{
    u16 record = rd16(DP(menu_member_records, (u8)(rd8(menu_chosen_number) << 1)));

    wr8(menu_send_second_from + 1 + record, rd8(menu_scratch_byte_1));
    return MenuSkillsMemberEsper();
}

/*
 * @routine C3:293A MenuStepEsperRefused
 * WHAT IT DOES: Step $34: leaves the message about an esper that somebody else has on the screen
 * for a while, then goes back to the list.
 * HOW: When the count at $20 has run out, a line of blanks is written over the message and the
 * list is drawn again.
 * WAITS: no; the drawing of the list waits for vertical blanks.
 * Entry: carry as the caller has it. Exit: nothing.
 */
void MenuStepEsperRefused(bool c)
{
    enum { TEXT_BLANKS = VER(0x2948, 0x29BB) };

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
#if JP
    c = MenuFrameTilesOrText(TEXT_BLANKS, c).c;
#else
    (void)MenuTextHere(TEXT_BLANKS);
#endif
    MenuEsperPageClose(c);
}

/*
 * @routine C3:2977 MenuStepBlitzList
 * WHAT IT DOES: Step $33: the player looks through the blitzes; B goes back to the skills.
 * HOW: Moves the hand and draws the description.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepBlitzList(void)
{
    clear8(menu_mode_flags, 0x10);
    MenuAskLayer1();
    MenuEightHandMove();
    MenuExplainBlitz();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuListToSkills();
    }
}

/*
 * @routine C3:298E MenuStepSwdTechList
 * WHAT IT DOES: Step $3E: the player looks through the SwdTechs; B goes back to the skills. In
 * the Japanese version A on a known one leaves the menu to give it a new name.
 * HOW: Moves the hand and draws the description. For the naming the number goes to $0206 and the
 * answer $FF to $0205, which makes the menu open again in mode 6. An unknown one, whose number
 * in the list has its top bit set, gives the wrong choice sound; B is still looked at then.
 * WAITS: no in the US version; the Japanese one waits a vertical blank to clear the texts.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSwdTechList(void)
{
    clear8(menu_mode_flags, 0x10);
    MenuAskLayer1();
    MenuEightHandMove();
    MenuExplainSwordTech();
#if JP
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u8 technique = rd8(menu_list_entries + rd8(menu_hand_number));

        if (!(technique & 0x80)) {
            wr8(menu_next_operand, technique);
            wr8(menu_answer, 0xFF);
            wr8(menu_step_next, STEP_LEAVE);
            wr8(menu_step, STEP_FADE_OUT);
            return;
        }
        refuse();
    }
#endif
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
#if JP
        MenuClearLayer3Second();
        MenuSkillDescriptionTiles();
        MenuAskLayer3Second();
        MenuWaitVblank();
#endif
        MenuListToSkills();
    }
}

/*
 * @routine C3:29A5 MenuListToSkills
 * WHAT IT DOES: Goes from one of the skill lists back to the choice of skills.
 * HOW: Puts the scroll of layers 2 and 3 back to 0, draws the member's panel, and places the hand
 * in the row it left ($5E). Step $0A is next.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListToSkills(void)
{
    u16 zero;

    MenuSoundHandAlways();
    zero = rd16(zero_word);
    wr16(menu_layer2_across, zero);
    wr16(menu_layer3_across, zero);
    wr8(menu_step, STEP_SKILLS);
    MenuSkillsDrawMember();
    MenuSkillsHandLayout();
    wr8(menu_hand_row, rd8(menu_member_row_kept));
    MenuSkillsHandPlace();
    MenuPortraitAskAway();
}
