/* Using an item from the bag on a member of the party. */
#include "ff6.h"

enum { STEP_FADE_OUT = 0x00, STEP_USE_ON_MEMBER = 0x70, STEP_ITEMS_AGAIN = 0x77, STEP_LEAVE = 0xFF };

enum { TEXT = 0x20 };

enum {
    RENAME_CARD = 0xE7, TONIC, POTION, X_POTION, TINCTURE, ETHER, X_ETHER, ELIXIR,
    FENIX_DOWN = 0xF0, REVIVIFY, ANTIDOTE, EYEDROP, SOFT, REMEDY, SLEEPING_BAG,
    GREEN_CHERRY = 0xF8, DRIED_MEAT = 0xFE
};

/* A record's first byte of lasting states, at $14. */
enum {
    DARK = 0x01, UNDEAD = 0x02, POISONED = 0x04, IMP = 0x20, STONE = 0x40, FALLEN = 0x80,
    NOT_TO_BE_HEALED = FALLEN | STONE | UNDEAD
};

/* A record's second byte of lasting states, at $15. */
enum { FLOATING = 0x80 };

/* Bits of an item's flags: works on hit points, on magic points, by sixteenths. */
enum { GIVES_HP = 0x08, GIVES_MP = 0x10, BY_SHARES = 0x80 };

/*
 * @routine C3:8A0E MenuItemUseDraw
 * WHAT IT DOES: Draws the screen on which a member is chosen for the item.
 * HOW: Wipes the maps, draws three windows, sends them, draws the party's lines and the item with its
 * count, and sends those.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemUseDraw(void)
{
    (void)MenuClearLayer2();
    (void)MenuWindowHere(VER(0x8A3B, 0x91C5));
    (void)MenuWindowHere(VER(0x8A3F, 0x91C9));
    (void)MenuWindowHere(VER(0x8A43, 0x91CD));
    MenuSendLayer2();
    MenuClearLayer1Second();
    wr16(menu_layer1_across, 0xFFC0);
    set8(menu_mode_flags, 0x02);
    MenuMembersDrawClean();
    (void)MenuItemUseLine();
    MenuMapsSend();
}

/*
 * @routine C3:8A47 MenuItemUseLine
 * WHAT IT DOES: Writes the word "Owned", the item's name and how many of it there are.
 * HOW: The name without the mark that would lead to its count: the 0 at $7E:9E98 cuts it short.
 * WAITS: for the part of a line outside the picture.
 * Entry: the item's place in the bag at $4B and $28. Exit: carry as the text writer leaves it.
 */
bool MenuItemUseLine(void)
{
    bool c;

    wr8(menu_text_attribute, TEXT);
#if JP
    (void)MenuFrameTilesOrText(0x95B5, false);
#else
    (void)MenuTextHere(0x8E41);
#endif
    wr16(menu_built_text, VER(0x790B, 0x78CB));
    c = MenuItemName(rd8(menu_hand_number));
    wr8(menu_built_text + VER(15, 11), 0);
    (void)MenuBuiltText(c);
    return MenuItemUseCount();
}

/*
 * @routine C3:8A6D MenuItemUseCount
 * WHAT IT DOES: Writes how many of the item there are, and its name once more.
 * HOW: Two digits; the text built before is still at $7E:9E89.
 * WAITS: no.
 * Entry: the item's place in the bag at $28. Exit: carry as the text writer leaves it.
 */
bool MenuItemUseCount(void)
{
    bool c;

    wr8(menu_text_attribute, TEXT);
    (void)MenuNumberByte(rd8(bag_counts + rd8(menu_chosen_number)));
    c = MenuDigitsLastTwoOfThree(0x7A93);
    return MenuBuiltText(c).c;
}

/*
 * @routine C3:8A84 MenuStepItemUseOpen
 * WHAT IT DOES: Step $6F: opens the screen on which a member is chosen for the item.
 * HOW: Sets the screen up, draws it, starts the hand's task and fades in; step $70 comes next.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: the next step at $26 and $27.
 */
void MenuStepItemUseOpen(void)
{
    MenuMemberChoiceScreen();
    MenuItemUseDraw();
    (void)MenuHandTaskStart();
    set8(menu_mode_flags, 0x40);
    MenuFadeInThen(STEP_USE_ON_MEMBER);
}

/*
 * @routine C3:8A96 MenuStepItemUse
 * WHAT IT DOES: Step $70: uses the item on the member under the hand when A is pressed, and goes back to
 * the bag on B.
 * HOW: The Rename Card goes a way of its own.
 * WAITS: for the part of a line outside the picture when A is pressed.
 * Entry: nothing. Exit: the next step at $26 and $27 if there is another.
 */
void MenuStepItemUse(void)
{
    enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };

    MenuAskLayer1();
    MenuAskAlsoLayer3();
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        if (MenuItemChosenNumber() == RENAME_CARD) {
            MenuRenameCardUse();
            return;
        }
        MenuItemUseTry();
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) == 0) {
        MenuItemUseNothing();
        return;
    }
    MenuSoundHandAlways();
    MenuItemUseLeave();
}

/*
 * @routine C3:8AB5 MenuItemUseLeave
 * WHAT IT DOES: Goes back from the choice of a member to the bag.
 * HOW: Bits 1 and 6 of $45 go off and the screen fades out; step $77 follows.
 * WAITS: no.
 * Entry: nothing. Exit: the next step at $26 and $27.
 */
void MenuItemUseLeave(void)
{
    clear8(menu_mode_flags, 0x42);
    wr8(menu_step_next, STEP_ITEMS_AGAIN);
    wr8(menu_step, STEP_FADE_OUT);
    MenuItemUseNothing();
}

/*
 * @routine C3:8ABF MenuItemUseNothing
 * WHAT IT DOES: Nothing: the return that two routines share.
 * HOW: It returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemUseNothing(void)
{
}

/*
 * @routine C3:8AC0 MenuRenameCardUse
 * WHAT IT DOES: Uses a Rename Card on the member under the hand.
 * HOW: The menu closes with the answer $FE and the member's record at $0206, upon which the screen for
 * names is opened. Characters from number 14 on, who are only guests, are refused.
 * WAITS: no.
 * Entry: the hand's place in the party at $4B. Exit: the next step at $26 and $27, or none.
 */
void MenuRenameCardUse(void)
{
    enum { FIRST_GUEST = 0x0E, ANSWER_RENAME = 0xFE };
    u16 record = MenuTargetRecord();

    if (rd8(zero_word + record) >= FIRST_GUEST) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    wr16(menu_next_operand, record);
    MenuSoundChosen();
    wr8(menu_answer, ANSWER_RENAME);
    wr8(menu_step_next, STEP_LEAVE);
    wr8(menu_step, STEP_FADE_OUT);
    MenuBagTake(RENAME_CARD);
}

/*
 * @routine C3:8AE7 MenuItemUseTry
 * WHAT IT DOES: Uses the item on the member under the hand if it does him any good, else refuses.
 * HOW: Sound, effect, the count and the party's lines anew; when the last one is gone the screen is
 * left. A refusal is a sound and a shake of the picture.
 * WAITS: for the part of a line outside the picture.
 * Entry: the item's place in the bag at $28, the hand's in the party at $4B. Exit: nothing.
 */
void MenuItemUseTry(void)
{
    u16 record;

    (void)MenuItemChosenNumber();
    record = MenuTargetRecord();
    if (!MenuItemWouldHelp(record)) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuEffectC5();
    MenuItemUseUp(record);
    (void)MenuItemUseCount();
    MenuMembersRedraw();
    if (rd8(bag_counts + rd8(menu_chosen_number)) == 0) {
        MenuItemUseLeave();
    }
}

/*
 * @routine C3:8B11 MenuItemUseUp
 * WHAT IT DOES: Lets the item work on a member and takes one of it out of the bag.
 * HOW: Two calls.
 * WAITS: for the part of a line outside the picture.
 * Entry: Y is the member's record; the item's place at $28. Exit: nothing.
 */
void MenuItemUseUp(u16 y)
{
    MenuItemWork(y);
    MenuBagTake(MenuItemChosenNumber());
}

/*
 * @routine C3:8B1A MenuItemWork
 * WHAT IT DOES: Lets the item work on a member: his states, then his hit and magic points.
 * HOW: The states go to $F8 and $FB, the battle program's reckoning for items changes them, and they
 * come back from $FC and $FF. What the points gain is worked out here.
 * WAITS: for the part of a line outside the picture.
 * Entry: Y is the member's record; the item's place at $28. Exit: nothing.
 */
void MenuItemWork(u16 y)
{
    enum { RECKON_ITEM = 2 };
    u16 record = y;

    wr8(menu_digits + 1, rd8(menu_send_first_to + record));
    wr8(menu_digits + 4, rd8(menu_send_first_to + 1 + record));
    BattleDoorMenuDamage(MenuItemChosenNumber(), RECKON_ITEM);
    wr8(menu_send_first_to + record, rd8(menu_digits + 5));
    wr8(menu_send_first_to + 1 + record, rd8(menu_scratch_byte_6));
    MenuItemGivePoints(record);
}

/*
 * @routine C3:8B3D MenuItemWouldHelp
 * WHAT IT DOES: Tells whether the item would do a member any good.
 * HOW: For the fallen there is only the Fenix Down. A cure wants its own state to be there; what gives
 * hit points wants some to be missing, and no state that stops healing. Items it does not know, the
 * Fenix Down for the living among them, are refused.
 * WAITS: no.
 * Entry: Y is the member's record; the item's place at $28. Exit: carry set if it would help.
 */
bool MenuItemWouldHelp(u16 y)
{
    u16 record = y;
    u8 item, cures;

    if ((rd8(menu_send_first_to + record) & FALLEN) != 0) {
        item = MenuItemChosenNumber();
        return item == FENIX_DOWN ? MenuItemAnswerYes() : MenuItemAnswerNo();
    }
    item = MenuItemChosenNumber();
    switch (item) {
    case DRIED_MEAT:
    case TONIC:
    case POTION:
    case X_POTION:
        if ((rd8(menu_send_first_to + record) & NOT_TO_BE_HEALED) != 0) {
            return MenuItemAnswerNo();
        }
        return MenuCapHitPoints(record) ? MenuItemAnswerNo() : MenuItemAnswerYes();
    case TINCTURE:
    case ETHER:
    case X_ETHER:
        return MenuItemWouldHelpMagic(record);
    case ELIXIR:
        return MenuItemWouldHelpBoth(record);
    case SLEEPING_BAG:
        return MenuItemWouldHelpSleep(record);
    case REVIVIFY:
        cures = UNDEAD;
        break;
    case ANTIDOTE:
        cures = POISONED;
        break;
    case EYEDROP:
        cures = DARK;
        break;
    case SOFT:
        cures = STONE;
        break;
    case REMEDY:
        cures = STONE | IMP | POISONED | DARK;
        break;
    case GREEN_CHERRY:
        cures = IMP;
        break;
    default:
        return MenuItemAnswerNo();
    }
    return (rd8(menu_send_first_to + record) & cures) != 0 ? MenuItemAnswerYes() : MenuItemAnswerNo();
}

/*
 * @routine C3:8BD0 MenuItemAnswerNo
 * WHAT IT DOES: The answer that the item would not help.
 * HOW: Carry clear.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear.
 */
bool MenuItemAnswerNo(void)
{
    return false;
}

/*
 * @routine C3:8BD2 MenuItemWouldHelpSleep
 * WHAT IT DOES: The question for a Sleeping Bag.
 * HOW: A jump.
 * WAITS: no.
 * Entry: Y is the member's record. Exit: as the next routine.
 */
bool MenuItemWouldHelpSleep(u16 y)
{
    return MenuItemWouldHelpRest(y);
}

/*
 * @routine C3:8BD5 MenuItemWouldHelpMagic
 * WHAT IT DOES: The question for what gives magic points.
 * HOW: Not for those who cannot be healed; else some must be missing.
 * WAITS: no.
 * Entry: Y is the member's record. Exit: carry set if it would help.
 */
bool MenuItemWouldHelpMagic(u16 y)
{
    if ((rd8(menu_send_first_to + y) & NOT_TO_BE_HEALED) != 0) {
        return MenuItemAnswerNo();
    }
    return MenuCapMagicPoints(y) ? MenuItemAnswerNo() : MenuItemAnswerYes();
}

/*
 * @routine C3:8BE3 MenuItemAnswerYes
 * WHAT IT DOES: The answer that the item would help.
 * HOW: Carry set.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool MenuItemAnswerYes(void)
{
    return true;
}

/* Whether hit points or magic points are missing. */
static bool points_missing(u16 record)
{
    if (!MenuCapHitPoints(record)) {
        return MenuItemAnswerYes();
    }
    return MenuCapMagicPoints(record) ? MenuItemAnswerNo() : MenuItemAnswerYes();
}

/*
 * @routine C3:8BE5 MenuItemWouldHelpBoth
 * WHAT IT DOES: The question for what gives hit points and magic points.
 * HOW: Not for those who cannot be healed; else some of either must be missing.
 * WAITS: no.
 * Entry: Y is the member's record. Exit: carry set if it would help.
 */
bool MenuItemWouldHelpBoth(u16 y)
{
    if ((rd8(menu_send_first_to + y) & NOT_TO_BE_HEALED) != 0) {
        return MenuItemAnswerNo();
    }
    return points_missing(y);
}

/*
 * @routine C3:8BF8 MenuItemWouldHelpAnyone
 * WHAT IT DOES: Asks for each of the four members whether hit or magic points could be given to him,
 * and stops at the first. Nothing calls it.
 * HOW: The records' addresses are at $6D; the place of the one asked about is kept at $ED. It may once
 * have been the Megalixir's question. The answer is in the carry, which no one takes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemWouldHelpAnyone(void)
{
    enum { MEMBERS_BYTES = 8 };
    u16 member = 0;

    do {
        u16 record;

        wr16(menu_scratch_bank_2, member);
        record = rd16(menu_member_records + member);
        if (record != 0 && MenuItemWouldHelpBoth(record)) {
            (void)MenuItemAnswerYes();
            return;
        }
        member = (u16)(rd16(menu_scratch_bank_2) + 2);
    } while (member != MEMBERS_BYTES);
    (void)MenuItemAnswerNo();
}

/*
 * @routine C3:8C11 MenuItemWouldHelpRest
 * WHAT IT DOES: The question for a night's rest: any state it takes away, or points missing.
 * HOW: Every bit of the first byte of states but bit 3, and bit 7 of the second one.
 * WAITS: no.
 * Entry: Y is the member's record. Exit: carry set if it would help.
 */
bool MenuItemWouldHelpRest(u16 y)
{
    if ((rd8(menu_send_first_to + y) & 0xF7) != 0) {
        return MenuItemAnswerYes();
    }
    if ((rd8(menu_send_first_to + 1 + y) & FLOATING) != 0) {
        return MenuItemAnswerYes();
    }
    return points_missing(y);
}

/*
 * @routine C3:8C2B MenuItemChosenNumber
 * WHAT IT DOES: Tells which item is being used.
 * HOW: Looks in the bag at the place kept at $28.
 * WAITS: no.
 * Entry: nothing. Exit: A is the item.
 */
u8 MenuItemChosenNumber(void)
{
    return rd8(bag_items + rd8(menu_chosen_number));
}

/* Adds the word at one place to a member's points. */
static void add_points(u32 points_at, u32 amount_at)
{
    u16 amount = rd16(amount_at);

    wr16(points_at, (u16)(amount + rd16(points_at)));
}

/*
 * @routine C3:8C33 MenuItemGivePoints
 * WHAT IT DOES: Gives a member the hit and magic points that the item is worth.
 * HOW: The item's flags say which of the two. The amount is a number of points, or so many sixteenths of
 * the most he can have, counting what his equipment adds. The routine that keeps points below their
 * limit cuts off what is too much.
 * WAITS: for the part of a line outside the picture.
 * Entry: Y is the member's record; the item's place at $28. Exit: nothing.
 */
void MenuItemGivePoints(u16 y)
{
    u16 record = y;
    u16 data;

    MenuItemRecordOffset(MenuItemChosenNumber());
    data = rd16(MPYL);
    wr16(menu_relic_first_before, data);
    MenuItemStrength(data);
    {
        u8 flags = rd8(item_data + 19 + data);

        if ((flags & BY_SHARES) == 0) {
            if ((flags & GIVES_HP) != 0) {
                add_points(menu_buttons_new + 1 + record, item_used_sixteenths);
                (void)MenuCapHitPoints(record);
            }
            data = rd16(menu_relic_first_before);
            if ((rd8(item_data + 19 + data) & GIVES_MP) != 0) {
                add_points(menu_buttons_before + 1 + record, item_used_sixteenths);
                (void)MenuCapMagicPoints(record);
            }
            return;
        }
    }

    if ((rd8(item_data + 19 + data) & GIVES_HP) != 0) {
        wr8(menu_scratch_word_2, rd8(menu_buttons_repeating + 1 + record));
        wr8(menu_scratch_word_2 + 1, rd8(menu_buttons_before + record));
        MenuAddBoost();
        MenuLimitHitPoints();
        MenuItemShare();
        add_points(menu_buttons_new + 1 + record, menu_scratch_bank_1);
        (void)MenuCapHitPoints(record);
    }
    data = rd16(menu_relic_first_before);
    if ((rd8(item_data + 19 + data) & GIVES_MP) != 0) {
        wr8(menu_scratch_word_2, rd8(menu_sprite_place + 1 + record));
        wr8(menu_scratch_word_2 + 1, rd8(menu_sprite_bits_place + record));
        MenuAddBoost();
        MenuLimitMagicPoints();
        MenuItemShare();
        add_points(menu_buttons_before + 1 + record, menu_scratch_bank_1);
        (void)MenuCapMagicPoints(record);
    }
}

/*
 * @routine C3:8CCD MenuItemStrength
 * WHAT IT DOES: Takes out how much the item gives.
 * HOW: Byte 20 of its record, as a word at $B2.
 * WAITS: no.
 * Entry: X is the offset of the item's record. Exit: nothing.
 */
void MenuItemStrength(u16 x)
{
    wr8(item_used_sixteenths, rd8(item_data + 20 + x));
    wr8(item_used_sixteenths + 1, 0);
}

/*
 * @routine C3:8CD6 MenuItemShare
 * WHAT IT DOES: Works out so many sixteenths of a number.
 * HOW: The picture chip's multiplier gives 24 bits, which are shifted down four times. It takes both
 * numbers as signed; neither ever gets that large.
 * WAITS: for the part of a line outside the picture.
 * Entry: the number at $F3, the sixteenths at $B2. Exit: the share at $E9.
 */
void MenuItemShare(void)
{
    u8 sixteenths, turn;

    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    wr8(M7A, rd8(menu_scratch_word_2));
    wr8(M7A, rd8(menu_scratch_word_2 + 1));
    sixteenths = rd8(item_used_sixteenths);
    wr8(M7B, sixteenths);
    wr8(M7B, sixteenths);
    wr8(menu_scratch_address_2, rd8(MPYH));
    wr8(menu_scratch_address_2 + 1, 0);
    wr16(menu_scratch_bank_1, rd16(MPYL));
    for (turn = 0; turn < 4; turn++) {
        u16 upper = rd16(menu_scratch_address_2);

        wr16(menu_scratch_address_2, upper >> 1);
        wr16(menu_scratch_bank_1, (u16)(rd16(menu_scratch_bank_1) >> 1 | (upper & 1) << 15));
    }
}
