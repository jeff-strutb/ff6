/* The battle commands on the status screen: their names, and the list from which the one who
   imitates everybody may choose. */
#include "ff6.h"

enum { COLOUR_PLAIN = 0x20, COLOUR_GREY = 0x24 };
enum { NOTHING = 0xFF, BLANK = 0xFF, NAME_LETTERS = VER(7, 6), COMMANDS = 4 };

/* Commands by number. */
enum {
    COMMAND_MAGIC = 0x02,
    COMMAND_MORPH = 0x03,
    COMMAND_SWORD_SKILL = 0x07,
    COMMAND_RUNIC = 0x0B,
    COMMAND_LEAP = 0x11,
    COMMAND_MIMIC = 0x12,
    COMMAND_DANCE = 0x13
};

/*
 * @routine C3:5DC1 MenuCommandChoiceDraw
 * WHAT IT DOES: Builds and draws the list of commands that Gogo may take: every command of every
 * character the player has met, once each, if it is one that can be lent.
 * HOW: The four commands of each of 16 characters go to $7E:9E09, $FF for those not met yet. Later
 * copies of a command become $FF; the search for them also looks at the byte behind the list. Those
 * whose flags at CF:FE00 have bit 0 set go to $7E:9D8A, behind an $FF for "none", their number to
 * $7E:9D89; $12, the imitator's own, is left out. The window, and the one that shows its left edge
 * on the other screen, are made as high as the list, three tiles to two names. Names are two lines
 * apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCommandChoiceDraw(void)
{
    enum { POOL = 0x9E09, LIST = 0x9D8A, WINDOWS = 0xAA8D };
    enum { CHARACTERS = 16, POOL_SIZE = CHARACTERS * COMMANDS };
    enum { CAN_BE_LENT = 0x01, WINDOW_BYTES = 8, TWO_LINES = 0x80 };
    u16 who, i, place;
    u16 listed = 0;
    u8 height;

    wr16(WMADDL, POOL);
    for (who = 0; who < CHARACTERS; who++) {
        u16 met = rd16(event_roster_first);

        met &= rd16(character_bits + 2 * who);
        if (met != 0) {
            u16 record = rd16(character_record_addresses + 2 * who);

            wr8(WMDATA, rd8(menu_send_first_from + record));
            wr8(WMDATA, rd8(menu_send_first_from + 1 + record));
            wr8(WMDATA, rd8(menu_send_first_from + 2 + record));
            wr8(WMDATA, rd8(menu_send_second_size + record));
        } else {
            for (i = 0; i < COMMANDS; i++) {
                wr8(WMDATA, NOTHING);
            }
        }
    }

    for (i = 0; i < POOL_SIZE; i++) {
        u8 command = rd8(menu_second_list + i);
        u16 later;

        for (later = i; later < POOL_SIZE; later++) {
            if (command == rd8(menu_second_list + 1 + later)) {
                wr8(menu_second_list + 1 + later, NOTHING);
            }
        }
    }

    wr16(WMADDL, LIST);
    wr8(WMDATA, NOTHING);
    for (i = 0; i < POOL_SIZE; i++) {
        u8 command = rd8(menu_second_list + i);

        if ((command & 0x80) || command == COMMAND_MIMIC) {
            continue;
        }
        wr8(menu_scratch_byte_1, command);
        if (rd8(command_data + (u8)(command << 1)) & CAN_BE_LENT) {
            wr8(WMDATA, rd8(menu_scratch_byte_1));
            listed++;
        }
    }
    listed++;
    wr8(menu_list_entries, (u8)listed);

    wr16(WMADDL, WINDOWS);
    for (i = 0; i < WINDOW_BYTES; i++) {
        wr8(WMDATA, rd8(command_choice_windows + i));
    }
    /* Three times the number, at most 195, so nothing is carried. */
    wr8(menu_scratch_byte_3, (u8)listed);
    height = (u8)(listed + rd8(menu_scratch_byte_3));
    height = (u8)(height + rd8(menu_scratch_byte_3));
    height &= 0xFE;
    if (height != 0) {
        height = (u8)(height + 2);
    }
    height >>= 1;
    wr8(menu_work_list + 3, height);
    wr8(menu_work_list + 7, height);
    wr8(menu_scratch_bank_1, 0x7E);
    (void)MenuWindow(WINDOWS);
    wr8(menu_scratch_bank_1, 0x7E);
    (void)MenuWindow(WINDOWS + 4);

    wr8(menu_scratch_entry, rd8(menu_list_entries));
    wr8(menu_scratch_row, 0);
    i = 0;
    place = VER(0x80C9, 0x808B);
    do {
        MenuCommandNameAt(rd8(menu_counted_list + i), place);
        place = (u16)(place + TWO_LINES);
        i++;
    } while (i != rd16(menu_scratch_entry));
    MenuCommandChoicePatch();
}

/*
 * @routine C3:5ED7 MenuCommandNameAt
 * WHAT IT DOES: Writes a command's name at a place in a tile map, or blanks for $FF.
 * HOW: The place goes in front of the text at $7E:9E89. The carry handed on is of no account, as
 * the text always has letters.
 * WAITS: no.
 * Entry: A is the command, Y the place. Exit: nothing.
 */
void MenuCommandNameAt(u8 a, u16 y)
{
    struct r_a16_y16 text = MenuTextBegin(y);

    if (a & 0x80) {
        (void)MenuCommandNameBlank(false);
    } else {
        (void)MenuCommandName(W(HI(text.a), a));
    }
}

/*
 * @routine C3:5EE1 MenuCommandNameOfSlot
 * WHAT IT DOES: Writes the name of the command a character has in one of his four slots, as his
 * relics change it, or blanks if he cannot use it.
 * HOW: Asks MenuCommandInSlot. The place in the map has been set with the text already.
 * WAITS: no.
 * Entry: A's high byte as the caller has it, 0; Y is the character's record plus the slot. Exit: as
 * MenuCommandNameEnd.
 */
bool MenuCommandNameOfSlot(u16 a, u16 y)
{
    struct r_a16_c_n command = MenuCommandInSlot(a, y);

    if (command.n) {
        return MenuCommandNameBlank(command.c);
    }
    return MenuCommandName(command.a);
}

/*
 * @routine C3:5EE6 MenuCommandName
 * WHAT IT DOES: Writes a command's name in the colour that says if it can be used.
 * HOW: Names are 7 letters in the US version, 6 in the Japanese one; the offset is summed up in 8
 * bits, with A's high byte on top.
 * WAITS: no.
 * Entry: A is the command, its high byte 0; the text's place is set. Exit: as MenuCommandNameEnd.
 */
bool MenuCommandName(u16 a)
{
    u8 command = LO(a);
    bool c = false;
    u8 low;
    u16 at;
    int i;

    MenuCommandColour(command);
#if !JP
    wr8(menu_scratch_byte_3, command);
#endif
    wr8(menu_scratch_byte_1, (u8)(command << 2));
    low = add8((u8)(command << 1), rd8(menu_scratch_byte_1), &c);
#if !JP
    low = add8(low, rd8(menu_scratch_byte_3), &c);
#endif
    at = W(HI(a), low);
    for (i = 0; i < NAME_LETTERS; i++) {
        wr8(WMDATA, rd8(command_names + at));
        at++;
    }
    return MenuCommandNameEnd(c);
}

/*
 * @routine C3:5F06 MenuCommandNameEnd
 * WHAT IT DOES: Ends the text of a command's name and writes it into the map.
 * HOW: A 0 behind the letters, then the writer for the text at $7E:9E89.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: carry as the text writer leaves it.
 */
bool MenuCommandNameEnd(bool c)
{
    wr8(WMDATA, 0);
    return MenuBuiltText(c).c;
}

/*
 * @routine C3:5F0C MenuCommandNameBlank
 * WHAT IT DOES: Writes blanks where a command's name would be.
 * HOW: As many as a name has letters.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: as MenuCommandNameEnd.
 */
bool MenuCommandNameBlank(bool c)
{
    int i;

    for (i = 0; i < NAME_LETTERS; i++) {
        wr8(WMDATA, BLANK);
    }
    return MenuCommandNameEnd(c);
}

/* What both hands' equipment allows together. */
static u8 equipment_allows(void)
{
    u8 allows = rd8(worn_weapon_effects);

    return allows | rd8(worn_weapon_effects + 1);
}

/*
 * @routine C3:5F25 MenuCommandColour
 * WHAT IT DOES: Picks the colour for a command's name: grey for the two that need a certain weapon
 * when neither hand holds one.
 * HOW: The hands' flags at $11DA and $11DB: bit 7 for command $0B, bit 1 for command $07.
 * WAITS: no.
 * Entry: A is the command. Exit: the attribute at $29.
 */
void MenuCommandColour(u8 a)
{
    enum { ALLOWS_RUNIC = 0x80, ALLOWS_SWORD_SKILL = 0x02 };
    u8 colour = COLOUR_PLAIN;

    if (a == COMMAND_RUNIC) {
        if (!(equipment_allows() & ALLOWS_RUNIC)) {
            colour = COLOUR_GREY;
        }
    } else if (a == COMMAND_SWORD_SKILL) {
        if (!(equipment_allows() & ALLOWS_SWORD_SKILL)) {
            colour = COLOUR_GREY;
        }
    }
    wr8(menu_text_attribute, colour);
}

/*
 * @routine C3:5F50 MenuCommandChoicePatch
 * WHAT IT DOES: Gives a patch of nine by six window tiles on the second screen of layer 2 the
 * attribute $3D, which puts them in front.
 * HOW: Writes every second byte of six lines of the map from $7E:61CA on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCommandChoicePatch(void)
{
    enum { ACROSS = 9, LINES = 6, IN_FRONT = 0x3D, MAP_LINE = 0x40 };
    u16 line, at;

    wr16(menu_scratch_address_1, 0x61CA);
    wr8(menu_scratch_bank_1, 0x7E);
    for (line = 0; line < LINES; line++) {
        for (at = 0; at < 2 * ACROSS; at = (u16)(at + 2)) {
            wr8(rd24(menu_scratch_address_1) + at, IN_FRONT);
        }
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + MAP_LINE));
    }
}

/*
 * @routine C3:6102 MenuStatusCommands
 * WHAT IT DOES: Writes the names of a character's four commands on the status screen.
 * HOW: One under the other, two lines apart.
 * WAITS: no.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuStatusCommands(void)
{
    enum { TWO_LINES = 0x80 };
    u16 place = VER(0x7BF1, 0x7BB1);
    u16 slot;

    for (slot = 0; slot < COMMANDS; slot++) {
        struct r_a16_y16 text = MenuTextBegin(place);

        (void)MenuCommandNameOfSlot(text.a, (u16)(text.y + slot));
        place = (u16)(place + TWO_LINES);
    }
}

/*
 * @routine C3:612C MenuCommandInSlot
 * WHAT IT DOES: Tells which command a slot really offers: none if the character cannot use it yet,
 * another if a relic changes it.
 * HOW: Magic needs a spell or an esper, Morph bit 2 of $1DD1, Leap bit 2 of $11E4, Dance a dance at
 * $1D4C. Bits 6 to 2 of the relic flags at $11D6 change five commands in turn: the old ones are at
 * C3:6198, the new ones at C3:619D.
 * WAITS: no.
 * Entry: A's high byte as the caller has it; Y is the character's record plus the slot. Exit: A's
 * low byte is the command, $FF for none; its top bit; carry clear only for Magic that cannot be used.
 */
struct r_a16_c_n MenuCommandInSlot(u16 a, u16 y)
{
    enum { CHANGES = 5, CHANGE_BITS = 0x7C, MORPH_LEARNT = 0x04, MAY_LEAP = 0x04 };
    u8 command, bits;
    u16 i;

    if (rd8(menu_send_first_from + y) == COMMAND_MAGIC) {
        struct r_a16_c magic = MenuHasMagic(W(HI(a), COMMAND_MAGIC));

        a = magic.a;
        if (!magic.c) {
            return (struct r_a16_c_n){ W(HI(a), NOTHING), false, true };
        }
    }
    if (rd8(menu_send_first_from + y) == COMMAND_MORPH && !(rd8(morph_learnt_flag) & MORPH_LEARNT)) {
        return (struct r_a16_c_n){ W(HI(a), NOTHING), true, true };
    }
    if (rd8(menu_send_first_from + y) == COMMAND_LEAP && !(rd8(battle_request_flags) & MAY_LEAP)) {
        return (struct r_a16_c_n){ W(HI(a), NOTHING), true, true };
    }
    if (rd8(menu_send_first_from + y) == COMMAND_DANCE && rd8(dances_known) == 0) {
        return (struct r_a16_c_n){ W(HI(a), NOTHING), true, true };
    }

    wr8(menu_scratch_byte_1, rd8(menu_send_first_from + y));
    bits = (u8)((rd8(relic_effects_commands) & CHANGE_BITS) << 1);
    for (i = 0; i < CHANGES; i++) {
        bool changed = (bits & 0x80) != 0;

        bits = (u8)(bits << 1);
        if (changed) {
            u8 old = rd8(relic_changed_commands + i);

            if (old == rd8(menu_scratch_byte_1)) {
                command = rd8(relic_new_commands + i);
                return (struct r_a16_c_n){ command, true, (command & 0x80) != 0 };
            }
        }
    }
    command = rd8(menu_scratch_byte_1);
    return (struct r_a16_c_n){ command, true, (command & 0x80) != 0 };
}

/*
 * @routine C3:63A7 MenuStepCommandChoice
 * WHAT IT DOES: Menu step $6A: the hand is in the list of commands Gogo may take. A gives the one
 * under the hand to the chosen slot, B leaves things as they are; both close the list.
 * HOW: The slot's number is at $64. To close, the layer slides away by 12 dots a frame for six
 * frames (step $65), then step $0C goes on with the hand on the slot it came from.
 * WAITS: for the part of a line outside the picture, before each multiplication for the hand.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStepCommandChoice(void)
{
    enum { BUTTON_A = 0x80, BUTTON_B = 0x80, HAND_CHOSEN = 0x01, STEP_SLIDE = 0x65, STEP_STATUS = 0x0C };

    MenuCommandChoiceMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u16 line, slot;

        MenuSoundChosen();
        wr8(shop_worn, 0);
        line = rd8(menu_hand_number);
        wr8(menu_scratch_byte_1, rd8(menu_counted_list + line));
        slot = rd16(DP(menu_member_records, (u8)(rd8(menu_chosen_number) << 1)));
        slot = (u16)(slot + rd16(menu_number_kept));
        wr8(menu_send_first_from + slot, rd8(menu_scratch_byte_1));
        MenuStatusCommands();
    } else if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    clear8(menu_hands_shown, HAND_CHOSEN);
    wr8(menu_wait_frames, 6);
    wr16(menu_slide_speed, 0xFFF4);
    wr8(menu_step_next, STEP_STATUS);
    wr8(menu_step, STEP_SLIDE);
    MenuGogoHandLayout();
    wr8(menu_hand_row, rd8(menu_member_row_kept));
    MenuGogoHandPlace();
}

/*
 * @routine C3:6403 MenuCommandChoiceHand
 * WHAT IT DOES: Sets up the hand for the list of commands Gogo may take.
 * HOW: A layout in ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCommandChoiceHand(void)
{
    MenuHandLayoutHere(VER(0x6412, 0x6A5B));
}

/*
 * @routine C3:6409 MenuCommandChoiceMove
 * WHAT IT DOES: Moves the hand in the list of commands by the buttons.
 * HOW: The common mover, then the placing.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: nothing. Exit: nothing.
 */
void MenuCommandChoiceMove(void)
{
    MenuHandMove();
    MenuCommandChoicePlace();
}

/*
 * @routine C3:640C MenuCommandChoicePlace
 * WHAT IT DOES: Finds the hand's place on the screen in the list of commands.
 * HOW: A list of places in ROM.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: nothing. Exit: nothing.
 */
void MenuCommandChoicePlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x6417, 0x6A60));
}
