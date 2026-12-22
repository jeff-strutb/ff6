/* The names in the ending's cast scenes: the player's own, the word "as", and the full name. */
#include "ff6.h"

/* The bank of the names' pictures, and the height the full names start from. */
enum { NAME_BANK = 0xC2, FULL_NAME_DOWN = 0xD0 };

enum { NAME_LETTERS = 6, NO_LETTER = 0xFF };

/*
 * @routine C3:DF5F EndingOwnNameLoad
 * WHAT IT DOES: Finds the name the player gave a character and draws it on the third layer.
 * HOW: Looks through the sixteen character records for the one whose first byte is the number at
 * $28 and copies the six letters that follow to $7E:9E89. If there is none, six question marks
 * take their place. Then the name is centred, its map written and its letters drawn. $E7 is
 * added to for each record passed over, but nothing uses it.
 * WAITS: no.
 * Entry: the character's number at $28. Exit: nothing.
 */
void EndingOwnNameLoad(void)
{
    enum { RECORDS = 16, RECORD_BYTES = 0x25, QUESTION_MARK = VER(0xBF, 0xCB) };
    u16 number = rd16(zero_word);
    u16 letter;

    for (;;) {
        u16 record;
        u8 who;

        wr16(menu_scratch_address_2, number);
        record = rd16(character_record_addresses + (u16)(number << 1));
        who = rd8(zero_word + record);
        if (who == rd8(menu_chosen_number)) {
            letter = rd16(zero_word);
            do {
                wr8(menu_built_text + letter, rd8(record_name_letters + record));
                record++;
                letter++;
            } while (letter != NAME_LETTERS);
            break;
        }
        wr16(menu_scratch_address_1, (u16)(RECORD_BYTES + rd16(menu_scratch_address_1)));
        number = (u16)(rd16(menu_scratch_address_2) + 1);
        if (number == RECORDS) {
            letter = rd16(zero_word);
            do {
                wr8(menu_built_text + letter, QUESTION_MARK);
                letter++;
            } while (letter != NAME_LETTERS);
            break;
        }
    }
    EndingOwnNameCentre();
    MenuSmallNameTiles();
    MenuSmallName();
}

/*
 * @routine C3:DFB3 EndingOwnNameCentre
 * WHAT IT DOES: Sets the third layer's place across so that the name stands in the middle.
 * HOW: The US version adds up the widths of the letters, up to the first empty one, and moves the
 * layer right by 128 dots less half the sum. The Japanese version has letters of one width: it
 * counts the empty places, moves the layer right by four dots for each, and copies the name to
 * a second place on the way.
 * WAITS: no.
 * Entry: the name at $7E:9E89. Exit: the place at $3D.
 */
void EndingOwnNameCentre(void)
{
    u16 at = rd16(zero_word);
    u16 right;
#if JP
    u16 empty = at;

    do {
        u8 letter = rd8(menu_built_text + at);

        wr8(menu_built_text + VER(14, 10) + at, letter);
        if (letter == NO_LETTER) {
            empty++;
        }
        at++;
    } while (at != NAME_LETTERS);
    right = (u16)(empty << 2);
#else
    enum { FIRST_LETTER = 0x60, SCREEN_MIDDLE = 0x80 };

    wr8(menu_scratch_byte_1, 0);
    wr8(menu_scratch_byte_2, 0);
    do {
        u8 letter = rd8(menu_built_text + at);
        u8 width;

        if (letter == NO_LETTER) {
            break;
        }
        width = rd8(letter_widths + (u8)(letter - FIRST_LETTER));
        wr8(menu_scratch_byte_1, (u8)(width + rd8(menu_scratch_byte_1)));
        at++;
    } while (at != NAME_LETTERS);
    wr16(menu_scratch_byte_1, rd16(menu_scratch_byte_1) >> 1);
    right = (u16)(SCREEN_MIDDLE - rd16(menu_scratch_byte_1));
#endif
    wr16(menu_layer3_across, (u16)-right);
}

/* Starts one word of the full name with the picture and the place across kept by the caller. */
static void start_full_name_word(u32 picture_kept, u32 across_kept)
{
    u16 task = EndingFullNameTaskStart();

    wr16(menu_task_animation + task, rd16(picture_kept));
    wr8(menu_task_animation_bank + task, NAME_BANK);
    wr8(menu_task_across + task, rd8(across_kept));
    wr8(menu_task_down + task, FULL_NAME_DOWN);
}

/*
 * @routine C3:E022 EndingFullNameStart
 * WHAT IT DOES: Starts the two words of a cast member's full name.
 * HOW: Six bytes for each character in a table: for each word the address of its picture in bank
 * $C2 and its place across. They are kept at $4D, $53, $4F and $54 while the tasks are started.
 * A character with one name has an empty picture for the second.
 * WAITS: no.
 * Entry: the character's number at $28. Exit: nothing.
 */
void EndingFullNameStart(void)
{
    u16 entry;
    u8 fourfold;

    wr8(menu_scratch_byte_1, (u8)(rd8(menu_chosen_number) << 2));
    fourfold = (u8)(rd8(menu_chosen_number) << 1);
    entry = (u8)(fourfold + rd8(menu_scratch_byte_1));
    wr16(menu_hand_column, rd16(ending_full_names + entry));
    wr8(menu_hand_columns, rd8(ending_full_names + 2 + entry));
    wr16(menu_hand_list_column, rd16(ending_full_names + 3 + entry));
    wr8(menu_hand_rows, rd8(ending_full_names + 5 + entry));
    start_full_name_word(menu_hand_column, menu_hand_columns);
    start_full_name_word(menu_hand_list_column, menu_hand_rows);
}

/*
 * @routine C3:E08F EndingFullNameTaskStart
 * WHAT IT DOES: Starts the task for one word of a full name.
 * HOW: A task in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingFullNameTaskStart(void)
{
    return MenuTaskStart(1, at_EndingFullNameTask).x;
}

/*
 * @routine C3:E098 EndingOneTitleStart
 * WHAT IT DOES: Starts a single title that rises as the full names do, for the scene without a
 * cast member that has one.
 * HOW: Its picture is in bank $CF; 104 dots across.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingOneTitleStart(void)
{
    enum { TITLE = VER(0xCFF8AB, 0xCFF85B) };
    u16 task = EndingFullNameTaskStart();

    wr16(menu_task_animation + task, PTR(TITLE));
    wr8(menu_task_animation_bank + task, BANK(TITLE));
    wr8(menu_task_across + task, 0x68);
    wr8(menu_task_down + task, FULL_NAME_DOWN);
}

/*
 * @routine C3:E897 EndingWordAsStart
 * WHAT IT DOES: Starts the small word "as" below the player's own name.
 * HOW: A drifting picture in group 3 with no speed set here, for 600 frames, at 121 across and
 * 192 down, in the second sprite palette.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingWordAsStart(void)
{
    enum { WORD_AS = VER(0xC28E38, 0xC28E28), FRAMES = 0x0258, DOWN = 0xC0 };
    u16 task = MenuTaskStart(3, at_EndingDriftTimedTask).x;

    wr16(menu_task_animation + task, PTR(WORD_AS));
    wr16(menu_task_counter + task, FRAMES);
    wr8(menu_task_animation_bank + task, BANK(WORD_AS));
    wr8(menu_task_across + task, 0x79);
    wr8(menu_task_down + task, DOWN);
}
