/* Casting a spell from the menu: the screen where a party member, or all four, is picked, what
   the spell does, and the magic points it takes. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_FADE_OUT = 0x00,
    STEP_FADE_IN = 0x01,
    STEP_MAGIC_LIST = 0x1A,
    STEP_ONE_MEMBER = 0x3B,
    STEP_MAGIC_BACK = 0x3C,
    STEP_ALL_MEMBERS = 0x3D
};

/* $08 holds the first four, $09 the others; new presses only. */
enum {
    BUTTON_A = 0x80,
    BUTTON_L = 0x20,
    BUTTON_R = 0x10,
    BUTTON_B = 0x80,
    BUTTON_LEFT = 0x02,
    BUTTON_RIGHT = 0x01
};

/* Bits of $46. */
enum { HAND_MEMBER = 0x04, ALL_MEMBERS_HANDS = 0x08, HANDS = 0x06 };

/* Afflictions in the first byte of a record's two, at $14. */
enum {
    AFFLICTED_DARK = 0x01,
    AFFLICTED_ZOMBIE = 0x02,
    AFFLICTED_POISON = 0x04,
    AFFLICTED_VANISH = 0x10,
    AFFLICTED_STONE = 0x40,
    AFFLICTED_DEAD = 0x80
};
/* The one in the second byte, at $15. */
enum { AFFLICTED_FLOAT = 0x80 };

enum { PARTY_SLOTS = 4 };

/* Address of a party member's record. */
static u16 record_of(u8 member)
{
    return rd16(DP(menu_member_records, (u8)(member << 1)));
}

/* Any of the buttons that change between one member and all of them. */
static bool wants_other_targets(void)
{
    return (rd8(menu_buttons_new) & BUTTON_R) || (rd8(menu_buttons_new) & BUTTON_L)
        || (rd8(menu_buttons_new + 1) & BUTTON_RIGHT) || (rd8(menu_buttons_new + 1) & BUTTON_LEFT);
}

/* The wrong choice sound and the flicker of the picture. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/* Copies a record's afflictions to where the spell's effect works on them. */
static void take_afflictions(u16 record)
{
    wr8(menu_digits + 1, rd8(menu_send_first_to + record));
    wr8(menu_digits + 4, rd8(menu_send_first_to + 1 + record));
}

/*
 * @routine C3:2A65 MenuStepMagicOnMember
 * WHAT IT DOES: Step $3A: opens the screen where a party member is picked for a spell.
 * HOW: Sets the screen up and draws it, starts the hand, and goes on with step $3B after the
 * fade in.
 * WAITS: one vertical blank, to send the screen.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMagicOnMember(void)
{
    set8(menu_mode_flags, 0x40);
    MenuMemberChoiceScreen();
    MenuCastDraw();
    (void)MenuHandTaskStart();
    MenuFadeInThen(STEP_ONE_MEMBER);
}

/*
 * @routine C3:2A76 MenuMemberChoiceScreen
 * WHAT IT DOES: Sets the screen up for a page that lists the four members to use something on.
 * HOW: Screen dark, no vertical blank requests, the portraits' pictures and colours sent, layer
 * 1's map register, line effects 6 and 7 off, and the task of the hand beside the members.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberChoiceScreen(void)
{
    enum { WINDOW_EFFECT = 0x04, LINE_EFFECTS = 0xC0, LAYER_1_MAP = 0x03 };

    MenuScreenOff();
    set8(menu_mode_flags, 0x01);
    set8(menu_table_channels, WINDOW_EFFECT);
    wr8(menu_send_second_to, 0);
    wr8(menu_send_second_to + 1, 0);
    MenuClearScroll();
    MenuPartyReady();
    wr8(BG1SC, LAYER_1_MAP);
    clear8(menu_table_channels, LINE_EFFECTS);
    wr16(menu_layer1_down, 0x0002);
    MenuMemberPlaces();
    (void)MenuTaskStart(0, at_MenuMemberHandTask);
}

/*
 * @routine C3:2AA5 MenuFadeInThen
 * WHAT IT DOES: Fades a screen in that has been drawn, and names the step that follows.
 * HOW: Step 1 is the fade in.
 * WAITS: one vertical blank.
 * Entry: A is the step that follows. Exit: nothing.
 */
void MenuFadeInThen(u8 a)
{
    wr8(menu_step_next, a);
    wr8(menu_step, STEP_FADE_IN);
    MenuScreenOn();
}

/*
 * @routine C3:2AAE MenuStepSpellOnOne
 * WHAT IT DOES: Step $3B: a spell is cast on the member under the hand. L, R, left and right
 * change to all four members, if the spell can be cast so; B goes back to the list of spells.
 * HOW: Bit 5 of the first byte of the attack's record tells that it can go to all. The change
 * ends the hand, starts four of them and keeps the row at $5F. When A is pressed, the caster's
 * magic and the spell are made ready, and a spell that would do something is paid for and done;
 * one that would not gives the wrong choice sound.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSpellOnOne(void)
{
    enum { MAY_GO_TO_ALL = 0x20 };
    u16 record;

    if (wants_other_targets()) {
        u16 spell_record;

        MenuSoundHand();
        MenuAttackRecord(MenuSpellChosen());
        spell_record = rd16(MPYL);
        if (rd8(attack_records + spell_record) & MAY_GO_TO_ALL) {
            wr8(menu_row_kept, rd8(menu_hand_row));
            clear8(menu_hands_shown, HANDS);
            MenuAllHandsStart();
            wr8(menu_step, STEP_ALL_MEMBERS);
            return;
        }
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        if (rd8(menu_buttons_new + 1) & BUTTON_B) {
            MenuSoundHandAlways();
            wr8(menu_step_next, STEP_MAGIC_BACK);
            wr8(menu_step, STEP_FADE_OUT);
        }
        return;
    }
    wr8(menu_slide_speed, 0);
    MenuCasterReady();
    if (!MenuSpellWouldHelp(MenuTargetRecord())) {
        refuse();
        return;
    }
    MenuCasterPay();
    MenuEffectC5();
    record = MenuTargetRecord();
    take_afflictions(record);
    MenuSpellDo(record);
    MenuSpellDone();
}

/*
 * @routine C3:2B39 MenuSpellDo
 * WHAT IT DOES: Does the spell to one member: hit points given back, afflictions healed.
 * HOW: The battle program's own routine works the spell out: its strength comes back at $11B0,
 * the afflictions at $FC and $FF. Cast on all members ($9C not 0) it gives half, rounded up. The
 * hit points stop at the most the member can have. For one member the battle program then looks
 * at what he wears, and the afflictions that this keeps on or off are put right.
 * WAITS: no.
 * Entry: Y is the member's record; what he has now at $F8 and $FB. Exit: nothing.
 */
void MenuSpellDo(u16 y)
{
    u16 given, now, record;
    u8 spell;

    wr8(spell_target_hp_most, rd8(menu_buttons_repeating + 1 + y));
    wr8(spell_target_hp_most + 1, rd8(menu_buttons_before + y));
    spell = MenuSpellChosen();
    BattleDoorMenuDamage(spell, LO(rd16(zero_word)));
    if (rd8(menu_slide_speed) != 0) {
        given = rd16(attack_strength);
        given = (u16)((given >> 1) + (given & 1));
    } else {
        given = rd16(attack_strength);
    }
    now = rd16(menu_buttons_new + 1 + y);
    wr16(menu_buttons_new + 1 + y, (u16)(given + now));
    (void)MenuCapHitPoints(y);
    wr8(menu_send_first_to + y, rd8(menu_digits + 5));
    wr8(menu_send_first_to + 1 + y, rd8(menu_scratch_byte_6));
    if (rd8(menu_slide_speed) != 0) {
        return;
    }
    BattleDoorEquipmentStats(rd8(DP(menu_party_members, rd8(menu_hand_number))));
    record = record_of(rd8(menu_hand_number));
    wr16(menu_member_record, record);
    MenuGearStatesTakeOff(rd8(worn_states_barred), record);
    MenuGearStatesPutOn(rd8(worn_states_given), record);
}

/*
 * @routine C3:2B9A MenuCapHitPoints
 * WHAT IT DOES: Keeps a character's hit points from going over the most he can have.
 * HOW: The most at $0B of the record, with the boost of what he wears worked in and never over
 * 9999, is compared with what he has at $09.
 * WAITS: no.
 * Entry: Y is the record. Exit: A is what he has; carry set when that is the most.
 */
bool MenuCapHitPoints(u16 y)
{
    u16 now;
    bool full;

    wr8(menu_scratch_word_2, rd8(menu_buttons_repeating + 1 + y));
    wr8(menu_scratch_word_2 + 1, rd8(menu_buttons_before + y));
    MenuAddBoost();
    MenuLimitHitPoints();
    now = rd16(menu_buttons_new + 1 + y);
    full = now >= rd16(menu_scratch_word_2);
    if (full) {
        wr16(menu_buttons_new + 1 + y, rd16(menu_scratch_word_2));
    }
    return full;
}

/*
 * @routine C3:2BBC MenuCapMagicPoints
 * WHAT IT DOES: Keeps a character's magic points from going over the most he can have.
 * HOW: As MenuCapHitPoints, with the most at $0F, what he has at $0D, and 999 the end of it.
 * WAITS: no.
 * Entry: Y is the record. Exit: A is what he has; carry set when that is the most.
 */
bool MenuCapMagicPoints(u16 y)
{
    u16 now;
    bool full;

    wr8(menu_scratch_word_2, rd8(menu_sprite_place + 1 + y));
    wr8(menu_scratch_word_2 + 1, rd8(menu_sprite_bits_place + y));
    MenuAddBoost();
    MenuLimitMagicPoints();
    now = rd16(menu_buttons_before + 1 + y);
    full = now >= rd16(menu_scratch_word_2);
    if (full) {
        wr16(menu_buttons_before + 1 + y, rd16(menu_scratch_word_2));
    }
    return full;
}

/*
 * @routine C3:2BDE MenuSpellDone
 * WHAT IT DOES: After a spell: draws the members anew, and goes back to the list of spells when
 * the caster has too few magic points left for another.
 * HOW: Works out the caster and the spell's price again; all hands but the main menu's go.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSpellDone(void)
{
    u16 caster, left;

    MenuMembersRedraw();
    MenuCasterGear();
    caster = MenuCasterRecord();
    wr16(menu_scratch_address_1, MenuAttackCost(MenuSpellChosen()).x);
    left = rd16(menu_buttons_before + 1 + caster);
    if (left < rd16(menu_scratch_address_1)) {
        wr8(menu_hands_shown, 0x02);
        wr8(menu_step_next, STEP_MAGIC_BACK);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:2C01 MenuMembersRedraw
 * WHAT IT DOES: Draws the four members anew after something was used on them.
 * HOW: Ends the portraits, clears the map, draws the panels, and has the colours and the picture
 * of the portrait at $4B sent again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMembersRedraw(void)
{
    wr8(menu_slide_speed, rd8(menu_hand_number));
    MenuPortraitsEnd();
    MenuClearLayer1();
    MenuMembersDraw();
    (void)MenuPartyPortraitColours();
    MenuAskMemberPortrait();
}

/*
 * @routine C3:2C14 MenuSpellWouldHelp
 * WHAT IT DOES: Tells if the spell would do anything to a member.
 * HOW: A dead one can only be brought back by Life and Life 2, which do nothing to the living. Cures
 * need lost hit points and somebody who is neither stone nor a zombie; Antdot needs poison,
 * Remedy poison, darkness or stone, Dispel floating or being unseen, Float somebody who does not
 * float yet. Imp always works, and no other spell does.
 * WAITS: no.
 * Entry: Y is the member's record. Exit: carry set when it would help.
 */
bool MenuSpellWouldHelp(u16 y)
{
    enum {
        SPELL_FLOAT = 0x22,
        SPELL_IMP = 0x23,
        SPELL_DISPEL = 0x2C,
        SPELL_CURE = 0x2D,
        SPELL_CURE_2 = 0x2E,
        SPELL_CURE_3 = 0x2F,
        SPELL_LIFE = 0x30,
        SPELL_LIFE_2 = 0x31,
        SPELL_ANTDOT = 0x32,
        SPELL_REMEDY = 0x33
    };
    u8 spell;

    if (rd8(menu_send_first_to + y) & AFFLICTED_DEAD) {
        spell = MenuSpellChosen();
        return spell == SPELL_LIFE || spell == SPELL_LIFE_2;
    }
    switch (MenuSpellChosen()) {
    case SPELL_CURE:
    case SPELL_CURE_2:
    case SPELL_CURE_3:
        if (rd8(menu_send_first_to + y) & (AFFLICTED_DEAD | AFFLICTED_STONE | AFFLICTED_ZOMBIE)) {
            return false;
        }
        return !MenuCapHitPoints(y);
    case SPELL_ANTDOT:
        return (rd8(menu_send_first_to + y) & AFFLICTED_POISON) != 0;
    case SPELL_REMEDY:
        return (rd8(menu_send_first_to + y) & (AFFLICTED_STONE | AFFLICTED_POISON | AFFLICTED_DARK)) != 0;
    case SPELL_FLOAT:
        return !(rd8(menu_send_first_to + 1 + y) & AFFLICTED_FLOAT);
    case SPELL_IMP:
        return true;
    case SPELL_DISPEL: {
        u8 both = rd8(menu_send_first_to + y) & 0x7F;

        both |= rd8(menu_send_first_to + 1 + y);
        return (both & (AFFLICTED_FLOAT | AFFLICTED_VANISH)) != 0;
    }
    default:
        return false;
    }
}

/*
 * @routine C3:2C86 MenuSpellOnAll
 * WHAT IT DOES: Casts the spell on all members it would help. The magic points are taken once;
 * when it would help nobody, it gives the wrong choice sound.
 * HOW: $9C is 1, which halves what is given back; $AF counts whether the price has been paid.
 * The members are drawn anew either way, by which $9C becomes the row of the hand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSpellOnAll(void)
{
    u8 member;

    wr8(menu_shared_flag_1, 0);
    wr8(menu_slide_speed, 1);
    MenuCasterReady();
    for (member = 0; member != PARTY_SLOTS; member++) {
        u16 record = record_of(member);

        if (record == 0 || !MenuSpellWouldHelp(record)) {
            continue;
        }
        take_afflictions(record);
        MenuSpellDo(record);
        MenuCasterReady();
        if (rd8(menu_shared_flag_1) == 0) {
            MenuEffectC5();
            MenuCasterPay();
            (void)inc8(menu_shared_flag_1);
        }
    }
    if (rd8(menu_shared_flag_1) == 0) {
        refuse();
    }
    MenuSpellDone();
}

/*
 * @routine C3:2CCC MenuCasterReady
 * WHAT IT DOES: Gives the battle program's routine what it needs to know of the caster.
 * HOW: His magic power goes from $11A0 to $11AE, his level to $11AF.
 * WAITS: no.
 * Entry: the caster at $28. Exit: A's high byte is 0, the low one his level.
 */
void MenuCasterReady(void)
{
    u16 caster;

    MenuCasterGear();
    wr8(attack_stat, rd8(worn_magic_power));
    caster = MenuCasterRecord();
    wr8(attack_level, rd8(menu_buttons_new + caster));
}

/*
 * @routine C3:2CDF MenuCasterGear
 * WHAT IT DOES: Has the battle program work out the caster's figures with all he wears.
 * HOW: The character's number is in the list at $69.
 * WAITS: no.
 * Entry: the caster at $28. Exit: nothing.
 */
void MenuCasterGear(void)
{
    BattleDoorEquipmentStats(rd8(DP(menu_party_members, rd8(menu_chosen_number))));
}

/*
 * @routine C3:2CEA MenuCasterPay
 * WHAT IT DOES: Takes the spell's price off the caster's magic points.
 * HOW: The price comes from the spell's record, with what he wears worked in.
 * WAITS: no.
 * Entry: the caster at $28, the spell's place in the list at $99. Exit: A is the magic points left.
 */
void MenuCasterPay(void)
{
    u16 record, left;

    wr16(menu_scratch_address_1, MenuAttackCost(MenuSpellChosen()).x);
    record = MenuCasterRecord();
    left = rd16(menu_buttons_before + 1 + record);
    left = (u16)(left - rd16(menu_scratch_address_1));
    wr16(menu_buttons_before + 1 + record, left);
}

/*
 * @routine C3:2D03 MenuCasterRecord
 * WHAT IT DOES: Finds the record of the caster.
 * HOW: The word list at $6D, by the member at $28.
 * WAITS: no.
 * Entry: nothing. Exit: A is twice the member, Y the record.
 */
u16 MenuCasterRecord(void)
{
    return record_of(rd8(menu_chosen_number));
}

/*
 * @routine C3:2D0B MenuTargetRecord
 * WHAT IT DOES: Finds the record of the member under the hand.
 * HOW: The word list at $6D, by the member at $4B.
 * WAITS: no.
 * Entry: nothing. Exit: Y is the record.
 */
u16 MenuTargetRecord(void)
{
    return record_of(rd8(menu_hand_number));
}

/*
 * @routine C3:2D13 MenuSpellChosen
 * WHAT IT DOES: Tells which spell was picked.
 * HOW: The list at $9D89, by the place kept at $99.
 * WAITS: no.
 * Entry: nothing. Exit: A is the spell, its high byte 0.
 */
u8 MenuSpellChosen(void)
{
    return rd8(menu_list_entries + rd8(menu_screen_value_1));
}

/*
 * @routine C3:2D1C MenuStepMagicBack
 * WHAT IT DOES: Step $3C: opens the list of spells again after a spell was cast or given up.
 * HOW: Draws the skills screen, starts its hand and the list's arrow, and puts the hand and the
 * list's first row back from $8E and $90. Step $1A follows the fade in.
 * WAITS: vertical blanks, to send the screen.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepMagicBack(void)
{
    u8 list_row;

    MenuScreenOff();
    MenuWindowMaskStop();
    clear8(menu_mode_flags, 0x42);
    wr8(menu_list_first_row, 0);
    wr8(menu_list_map_row, 0);
    MenuSkillsLineTables();
    MenuSkillsDraw();
    (void)MenuHandTaskStart();
    MenuMagicScrollBar();
    MenuMagicHandLayout();
    wr8(menu_hand_column, rd8(menu_list_place_kept));
    wr16(menu_hand_list_column, rd16(menu_list_place_kept));
    wr8(menu_list_first_row, rd8(menu_list_first_row_kept));
    wr8(menu_scratch_byte_1, rd8(menu_list_first_row));
    list_row = rd8(menu_hand_list_row);
    wr8(menu_hand_row, (u8)(list_row - rd8(menu_scratch_byte_1)));
    MenuMagicHandPlace();
#if JP
    MenuMagicListThreeColumns();
#else
    MenuMagicListTwoColumns();
#endif
    MenuMagicCostNow();
    MenuSendLayer3();
    MenuWaitVblank();
    wr16(menu_layer1_across, rd16(zero_word));
    (void)MenuDescriptionReady();
    set8(menu_mode_flags, 0x10);
    MenuAskLayer1();
    wr8(menu_step_next, STEP_MAGIC_LIST);
    wr8(menu_step, STEP_FADE_IN);
    MenuScreenOn();
}

/*
 * @routine C3:2D78 MenuStepSpellOnAll
 * WHAT IT DOES: Step $3D: a spell is cast on all four members. L, R, left and right go back to
 * one; B goes back to the list of spells.
 * HOW: Four hands stand beside the members meanwhile; going back ends them and starts the one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSpellOnAll(void)
{
    if (wants_other_targets()) {
        MenuSoundHand();
        MenuAllHandsToOne();
        wr8(menu_step, STEP_ONE_MEMBER);
        return;
    }
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSpellOnAll();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        MenuAllHandsToOne();
        wr8(menu_step_next, STEP_MAGIC_BACK);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:2DB7 MenuAllHandsToOne
 * WHAT IT DOES: Changes from four hands beside the members to one.
 * HOW: Starts the hand and the task that places it, runs all tasks once, puts the row back from
 * $5F, and ends the four by clearing bit 3 of $46.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAllHandsToOne(void)
{
    MenuMemberPlaces();
    (void)MenuHandTaskStart();
    (void)MenuTaskStart(0, at_MenuMemberHandTask);
    (void)MenuTasksRun();
    wr8(menu_hand_row, rd8(menu_row_kept));
    clear8(menu_hands_shown, ALL_MEMBERS_HANDS);
}
