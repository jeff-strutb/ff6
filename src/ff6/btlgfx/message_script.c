/*
 * The text of battle messages: what is said in scenes, and the names of attacks and items
 * shown at the top. A message is a string of letters and codes at the pointer $0048,
 * ending with 0; bytes below $20 are codes.
 */
#include "ff6.h"

enum {
    STRING_END = 0xFF,      /* ends a name that is shorter than its place */
    NO_NAME = 0xFF,
    BLANK = 0xFF,
    FIRST_CODE_PAST = 0x20,
    FIRST_ESPER = 0x36,     /* attack numbers: spells, espers, then the others */
    FIRST_OTHER_ATTACK = 0x51,
    COMMAND_NAME_SIZE = VER(7, 6),
    SPELL_NAME_SIZE = VER(7, 5),
    ESPER_NAME_SIZE = 8,
    ATTACK_NAME_SIZE = 10,
    ITEM_NAME_SIZE = VER(13, 9),
    DIGIT_ZERO = VER(0xB4, 0x53)
};

/* What the message pointer is at. */
static u8 message_byte(void)
{
    return rd8(rd24(battle_text_pointer));
}

static u16 print_letter(u8 letter)
{
#if JP
    return BattleGfxMessageFindLetter(letter);
#else
    return BattleGfxMessagePutLetter(letter);
#endif
}

/* Letters up to the end of the string, or as many as $616D says. */
static u16 print_letters(u32 from)
{
    u16 a = 0;

    do {
        u8 letter = rd8(from);

        if (letter == STRING_END) {
            return W(HI(a), letter);
        }
        a = print_letter(letter);
        from++;
    } while (dec8(name_letters_left) != 0);
    return a;
}

/* Where in a table of names of one size a name starts. The product comes from the
   multiplier. */
static u16 name_place(u8 number, u8 size)
{
    (void)BattleGfxStartMultiply(W(number, size));
    return rd16(RDMPYL);
}

/*
 * @routine C1:5DD2 BattleGfxMessageRun
 * WHAT IT DOES: Writes a whole message on the screen, letters and codes in turn, and stays
 * until its end.
 * HOW: Takes the pointer from $88D7 to $0048, puts the pen at 0, takes the dimmed letters
 * off and works through the bytes until a 0. The picture is sent once more at the end.
 * WAITS: for the vertical blank, for as long as the message takes.
 * Entry: the high byte of A, always 0. Exit: what the last sending hands back.
 */
u16 BattleGfxMessageRun(u16 a)
{
    u8 c;

    wr8(text_waited, 0);
    wr8(message_pen, 0);
    wr16(battle_text_pointer, rd16(window_text_address));
    wr8(window_text_upper_row, rd8(window_text_map_place));
    wr8(message_dimmed, 0);
    while ((c = message_byte()) != 0) {
        if (c < FIRST_CODE_PAST) {
            a = BattleGfxMessageCode(W(HI(a), c));
        } else {
            a = print_letter(c);
        }
        BattleGfxNextTextByte();
    }
    return BattleGfxMessageShow();
}

/*
 * @routine C1:5DFF BattleGfxMessageShow
 * WHAT IT DOES: Shows the message as it stands: sends its picture to video memory.
 * HOW: Keeps the message pointer, the word at $004A and the pen over the sending, which
 * lets the display run on. The call that waits is given 0 frames.
 * WAITS: for the vertical blank, until the picture is sent.
 * Entry: nothing. Exit: the pen in the low byte.
 */
u16 BattleGfxMessageShow(void)
{
    u16 place = rd16(battle_text_pointer);
    u16 bank_and_dim = rd16(window_text_upper_row);
    u8 pen = rd8(message_pen);
    u16 a = BattleGfxWaitFrames(0);

    a = BattleGfxMessageSendPicture(a);
    wr8(message_pen, pen);
    wr16(window_text_upper_row, bank_and_dim);
    wr16(battle_text_pointer, place);
    return W(HI(a), pen);
}

/*
 * @routine C1:5E19 BattleGfxMessageOneFrame
 * WHAT IT DOES: Lets one frame of the display pass in the middle of a message.
 * HOW: Keeps the message pointer, the word at $004A and the pen over it.
 * WAITS: for the vertical blank.
 * Entry: the high byte of A, given on. Exit: the pen in the low byte.
 */
u16 BattleGfxMessageOneFrame(u16 a)
{
    u16 place = rd16(battle_text_pointer);
    u16 bank_and_dim = rd16(window_text_upper_row);
    u8 pen = rd8(message_pen);

    a = BattleGfxFrameStep(W(HI(a), pen));
    wr8(message_pen, pen);
    wr16(window_text_upper_row, bank_and_dim);
    wr16(battle_text_pointer, place);
    return W(HI(a), pen);
}

/*
 * @routine C1:5E2F BattleGfxMessagePause
 * WHAT IT DOES: Pauses the message for some frames, then shows it as it stands.
 * HOW: Keeps the message pointer, the word at $004A and the pen over the pause.
 * WAITS: for that many vertical blanks, and until the picture is sent.
 * Entry: how many frames. Exit: the pen in the low byte.
 */
u16 BattleGfxMessagePause(u16 frames)
{
    u16 place, bank_and_dim;
    u8 pen;
    u16 a;

    wr8(display_scratch_10, LO(frames));
    place = rd16(battle_text_pointer);
    bank_and_dim = rd16(window_text_upper_row);
    pen = rd8(message_pen);
    a = BattleGfxWaitFrames(W(HI(frames), rd8(display_scratch_10)));
    a = BattleGfxMessageSendPicture(a);
    wr8(message_pen, pen);
    wr16(window_text_upper_row, bank_and_dim);
    wr16(battle_text_pointer, place);
    return W(HI(a), pen);
}

/*
 * @routine C1:5E4C BattleGfxMessageCode
 * WHAT IT DOES: Does what one of a message's codes asks for.
 * HOW: The code, doubled, picks one of 32 routines.
 * WAITS: as the code does.
 * Entry: the code; the high byte of A, always 0, goes into the index.
 * Exit: what the code's routine hands back.
 */
u16 BattleGfxMessageCode(u16 code)
{
    u16 index = W(HI(code), LO(code) << 1);

    return BattleGfxMessageCodeTable(index, index);
}

/*
 * @routine C1:5E91 BattleGfxMessageWaitButton
 * WHAT IT DOES: Message code 7: stays until the player presses A.
 * HOW: Shows the message again and again and looks at the top bit of $0004. $E9F5 counts
 * the rounds; not 0, it later saves the message its closing pause.
 * WAITS: for the A button.
 * Entry: nothing. Exit: the buttons at $0004 in the low byte.
 */
u16 BattleGfxMessageWaitButton(void)
{
    u16 a;
    u8 buttons;

    do {
        inc8(text_waited);
        a = BattleGfxMessageShow();
        buttons = rd8(battle_pad_repeating);
    } while (!(buttons & 0x80));
    return W(HI(a), buttons);
}

/*
 * @routine C1:5E9C BattleGfxMessagePauseFor
 * WHAT IT DOES: Message code 6: pauses for as many frames as the next byte says.
 * HOW: Steps the pointer on to that byte and pauses.
 * WAITS: for that many vertical blanks.
 * Entry: the high byte of A, always 0. Exit: the pen in the low byte.
 */
u16 BattleGfxMessagePauseFor(u16 a)
{
    BattleGfxNextTextByte();
    return BattleGfxMessagePause(W(HI(a), message_byte()));
}

/*
 * @routine C1:5EA4 BattleGfxMessagePauseSecond
 * WHAT IT DOES: Message code 5: pauses for a second.
 * HOW: 60 frames.
 * WAITS: for 60 vertical blanks.
 * Entry: the high byte of A, always 0. Exit: the pen in the low byte.
 */
u16 BattleGfxMessagePauseSecond(u16 a)
{
    return BattleGfxMessagePause(W(HI(a), 60));
}

/*
 * @routine C1:5EA9 BattleGfxMessageCharacterName
 * WHAT IT DOES: Message code 2: writes the name of the character whose number is the next
 * byte.
 * HOW: Looks through the 16 records at $1600, 37 bytes each, for the number and writes up
 * to six letters from the record's third byte on. Writes nothing if nobody has it.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageCharacterName(void)
{
    enum { RECORD = 0x25, RECORDS_END = 16 * RECORD };
    u16 record = 0;

    BattleGfxNextTextByte();
    wr8(display_scratch_10, message_byte());
    for (;;) {
        u8 who = rd8(character_number + record);

        if (who == rd8(display_scratch_10)) {
            break;
        }
        record += RECORD;
        if (record == RECORDS_END) {
            return 0;
        }
    }
    wr8(name_letters_left, 6);
    return print_letters(character_name + record);
}

/*
 * @routine C1:5EE3 BattleGfxMessageName
 * WHAT IT DOES: Message code $12: writes a name that the battle has set aside, of the kind
 * the next byte says.
 * HOW: 0 is a party member, 1 an item, 2 an attack, 3 a command.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0, goes into the index.
 * Exit: what writing the name hands back.
 */
u16 BattleGfxMessageName(u16 a)
{
    u16 index;

    BattleGfxNextTextByte();
    index = W(HI(a), message_byte() << 1);
    return BattleGfxMessageNameTable(index, index);
}

/*
 * @routine C1:5EFD BattleGfxMessageAttackSetAside
 * WHAT IT DOES: Writes the name of the attack whose number is at $2F35.
 * HOW: Loads it and goes on into the routine for attack names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageAttackSetAside(u16 a)
{
    return BattleGfxMessageAttackName(W(HI(a), rd8(message_values)));
}

/*
 * @routine C1:5F03 BattleGfxMessageItemSetAside
 * WHAT IT DOES: Writes the name of the item whose number is at $2F35.
 * HOW: Loads it and goes on into the routine for item names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageItemSetAside(void)
{
    return BattleGfxMessageItemName(rd8(message_values));
}

/*
 * @routine C1:5F09 BattleGfxMessageCommand
 * WHAT IT DOES: Message code $0C: writes the name of the battle command whose number is
 * the next byte.
 * HOW: Steps the pointer on to it and goes on into the routine for command names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageCommand(u16 a)
{
    BattleGfxNextTextByte();
    return BattleGfxMessageCommandName(W(HI(a), message_byte()));
}

/*
 * @routine C1:5F10 BattleGfxMessageCommandSetAside
 * WHAT IT DOES: Writes the name of the battle command whose number is at $2F35.
 * HOW: Loads it and goes on into the routine for command names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageCommandSetAside(u16 a)
{
    return BattleGfxMessageCommandName(W(HI(a), rd8(message_values)));
}

/*
 * @routine C1:5F13 BattleGfxMessageCommandName
 * WHAT IT DOES: Writes the name of a battle command.
 * HOW: Names of seven letters (six in the Japanese version) at D8:CEA0. $FF is no command.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the command. Exit: the last value looked at.
 */
u16 BattleGfxMessageCommandName(u16 command)
{
    if (LO(command) == NO_NAME) {
        return command;
    }
    wr8(name_letters_left, COMMAND_NAME_SIZE);
    return print_letters(command_names + name_place(LO(command), COMMAND_NAME_SIZE));
}

/*
 * @routine C1:5F3D BattleGfxMessageMemberName
 * WHAT IT DOES: Writes the name of the party member whose place, 0 to 3, is at $2F38.
 * HOW: Four pointers at C1:5EF5 to the members' records; the name is one byte on.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the last value looked at.
 */
u16 BattleGfxMessageMemberName(u16 a)
{
    u16 member = W(HI(a), rd8(message_values + 3) << 1);
    u16 record = rd16(member_record_places + member);

    wr8(name_letters_left, 6);
    return print_letters(zero_word + 1 + record);
}

/*
 * @routine C1:5F62 BattleGfxMessageNumberFourth
 * WHAT IT DOES: Message code $14: writes the 24-bit number at $2F3E.
 * HOW: Loads it and goes on into the routine for numbers.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what the last digit hands back.
 */
u16 BattleGfxMessageNumberFourth(void)
{
    u16 low = rd16(message_values + 9);

    return BattleGfxMessageNumber(rd8(message_values + 11), low);
}

/*
 * @routine C1:5F6A BattleGfxMessageNumberThird
 * WHAT IT DOES: Message code $13: writes the 24-bit number at $2F3B.
 * HOW: Loads it and goes on into the routine for numbers.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what the last digit hands back.
 */
u16 BattleGfxMessageNumberThird(void)
{
    u16 low = rd16(message_values + 6);

    return BattleGfxMessageNumber(rd8(message_values + 8), low);
}

/*
 * @routine C1:5F72 BattleGfxMessageNumberFirst
 * WHAT IT DOES: Message code $10: writes the 24-bit number at $2F35.
 * HOW: Loads it and goes on into the routine for numbers.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what the last digit hands back.
 */
u16 BattleGfxMessageNumberFirst(void)
{
    u16 low = rd16(message_values);

    return BattleGfxMessageNumber(rd8(message_values + 2), low);
}

/*
 * @routine C1:5F7A BattleGfxMessageNumberSecond
 * WHAT IT DOES: Message code $11: writes the 24-bit number at $2F38.
 * HOW: Loads it and goes on into the routine for numbers.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what the last digit hands back.
 */
u16 BattleGfxMessageNumberSecond(void)
{
    u16 low = rd16(message_values + 3);

    return BattleGfxMessageNumber(rd8(message_values + 5), low);
}

/*
 * @routine C1:5F80 BattleGfxMessageNumber
 * WHAT IT DOES: Writes a number of up to eight digits without the noughts in front.
 * HOW: Has it turned into eight digits at $0069, each already a letter, then passes over
 * the noughts; the last digit is always written.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the number, its top byte and its low word. Exit: what the last digit hands back.
 */
u16 BattleGfxMessageNumber(u8 top, u16 low)
{
    enum { DIGITS = 8 };
    u16 digit = 0;
    u16 a;

    wr16(display_scratch_1, low);
    wr8(display_scratch_2, top);
    wr8(number_zero_tile, DIGIT_ZERO);
    BattleGfxLongNumberDigits();
    while (digit != DIGITS - 1 && rd8(DP(number_digit_tiles, digit)) == DIGIT_ZERO) {
        digit++;
    }
    do {
        a = print_letter(rd8(DP(number_digit_tiles, digit)));
        digit++;
    } while (digit != DIGITS);
    return a;
}

/*
 * @routine C1:5FA5 BattleGfxMessageBlanks
 * WHAT IT DOES: Writes some blanks.
 * HOW: Letter $FF, once for each.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: how many, 0 meaning 256. Exit: 0 in the low byte.
 */
u16 BattleGfxMessageBlanks(u8 count)
{
    u16 a;

    do {
        a = print_letter(BLANK);
        count--;
    } while (count != 0);
    return W(HI(a), count);
}

/*
 * @routine C1:5FB0 BattleGfxMessageAttack
 * WHAT IT DOES: Message code $0F: writes the name of the attack whose number is the next
 * byte.
 * HOW: Steps the pointer on to it and goes on into the routine for attack names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the high byte of A, always 0. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageAttack(u16 a)
{
    BattleGfxNextTextByte();
    return BattleGfxMessageAttackName(W(HI(a), message_byte()));
}

/*
 * @routine C1:5FB5 BattleGfxMessageAttackName
 * WHAT IT DOES: Writes the name of an attack: a spell, an esper, or (in the US version)
 * any other.
 * HOW: Three tables. Below $36 are the spells, whose first letter, the little picture of
 * their kind, is left out; from $36 on the espers, eight letters each; from $51 on names
 * of ten letters. The Japanese version has no third table here. $FF is no attack.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the attack. Exit: the last value looked at.
 */
u16 BattleGfxMessageAttackName(u16 attack)
{
    u8 number = LO(attack);
    u16 place;

    if (number == NO_NAME) {
        return attack;
    }
    if (number < FIRST_ESPER) {
        wr8(display_scratch_1, SPELL_NAME_SIZE);
        wr8(name_letters_left, SPELL_NAME_SIZE);
        place = name_place(number, SPELL_NAME_SIZE);
        dec8(name_letters_left);
        return print_letters(spell_names + 1 + place);
    }
#if !JP
    if (number >= FIRST_OTHER_ATTACK) {
        wr8(display_scratch_1, ATTACK_NAME_SIZE);
        wr8(name_letters_left, ATTACK_NAME_SIZE);
        return print_letters(attack_names + name_place(number - FIRST_OTHER_ATTACK, ATTACK_NAME_SIZE));
    }
#endif
    wr8(display_scratch_1, ESPER_NAME_SIZE);
    wr8(name_letters_left, ESPER_NAME_SIZE);
    return print_letters(esper_names + name_place(number - FIRST_ESPER, ESPER_NAME_SIZE));
}

/*
 * @routine C1:6040 BattleGfxMessageItem
 * WHAT IT DOES: Message code $0E: writes the name of the item whose number is the next
 * byte.
 * HOW: Steps the pointer on to it and goes on into the routine for item names.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: what writing the name hands back.
 */
u16 BattleGfxMessageItem(void)
{
    BattleGfxNextTextByte();
    return BattleGfxMessageItemName(message_byte());
}

/*
 * @routine C1:6045 BattleGfxMessageItemName
 * WHAT IT DOES: Writes the name of an item.
 * HOW: Names of 13 letters (nine in the Japanese version) at D2:B300, whose first, the
 * little picture of the item's kind, is left out. For $FF, no item, it writes blanks.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the item. Exit: the last value looked at.
 */
u16 BattleGfxMessageItemName(u8 item)
{
    u16 place;

    if (item == NO_NAME) {
        return BattleGfxMessageBlanks(ITEM_NAME_SIZE);
    }
    wr8(display_scratch_1, ITEM_NAME_SIZE);
    wr8(name_letters_left, ITEM_NAME_SIZE);
    place = name_place(item, ITEM_NAME_SIZE);
    dec8(name_letters_left);
    return print_letters(item_names + 1 + place);
}

/*
 * @routine C1:6078 BattleGfxMessageDim
 * WHAT IT DOES: Message code 4: changes between bright and dimmed letters.
 * HOW: Turns the lowest bit of $004B round.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxMessageDim(void)
{
    wr8(message_dimmed, rd8(message_dimmed) ^ 1);
}

/* Moves the message's picture up by 16 dots, one a frame. Each half column is 32 bytes, 16
   lines of two bytes, and an empty line comes in from below. */
static u16 roll_line_out(void)
{
    enum { HALF_COLUMNS = 0x20, LINES = 16 };
    u16 a = 0;

    for (u8 left = LINES; left != 0; left--) {
        u16 at = 0;

        wr16(display_scratch_11, HALF_COLUMNS);
        do {
            wr16(display_scratch_10, LINES - 1);
            do {
                wr16(message_picture + at, rd16(message_picture + 2 + at));
                at += 2;
            } while (dec16(display_scratch_10) != 0);
            wr16(message_picture + at, 0);
            at += 2;
        } while (dec16(display_scratch_11) != 0);
        a = BattleGfxMessageShow();
    }
    return W(HI(a), 0);
}

/*
 * @routine C1:6089 BattleGfxMessageNewLine
 * WHAT IT DOES: Message code 1: begins a new line.
 * HOW: The pen goes back to 0. A message of one line ($E9C3 without its top bit) rolls the
 * old line out upward over 16 frames. In a scene's text four lines take turns in video
 * memory: the letters are cleared and $E9BF gets the next line's place, from four
 * addresses at C1:607F. The first two times the line is free anyway; from the third on
 * menu step $3E slides the whole text up, four frames long.
 * WAITS: for the vertical blank, 16 times, or until the slide is done.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageNewLine(void)
{
    enum { LINES = 4, SLIDE_TEXT = 0x3E };
    u16 a, line;
    u8 v;

    wr8(message_pen, 0);
    if (!(rd8(message_kind) & 0x80)) {
        return roll_line_out();
    }
    a = BattleGfxMessageClearPicture();
    if (rd8(message_line_next) == LINES) {
        wr8(message_line_next, 0);
    }
    line = W(HI(a), (rd8(message_line_next) & 3) << 1);
    wr16(text_page_vram, rd16(message_line_places + line));
    inc8(message_line_next);
    a = BattleGfxMessageShow();
    v = rd8(message_lines_full);
    if (v != 2) {
        inc8(message_lines_full);
        return W(HI(a), v);
    }
    wr8(list_scroll_frames, 4);
    wr8(menu_steps, SLIDE_TEXT);
    while ((v = rd8(menu_steps)) != 0) {
        a = BattleGfxMessageOneFrame(W(HI(a), v));
    }
    return W(HI(a), v);
}
