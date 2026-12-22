/* Words of the ending's credits, built as sprite pictures and floated up the screen by tasks. */
#include "ff6.h"

/* A letter's sprite in a picture: across, down, then a word with its tile and its look. */
enum { LETTER_ACROSS = 8, LARGE_SPRITE = 0x80 };

/* Frames a line of words has left when something happens to it. */
enum { LINE_FRAMES = 0x01A4, STOPS_AT = 0x0164, FADES_AT = 0x0080 };

/*
 * @routine C3:DB9A EndingWordsLastGroup
 * WHAT IT DOES: Puts the last of its caller's groups of credit words on the screen.
 * HOW: Hands the group's list in bank $C2 to the common routine: five lines, seven in the
 * Japanese version, four bytes each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingWordsLastGroup(void)
{
    enum { LIST = VER(0xC29C30, 0xC29C14), LIST_BYTES = VER(0x14, 0x1C) };

    EndingWordsShowGroup(BANK(LIST), PTR(LIST), LIST_BYTES);
}

/*
 * @routine C3:DBA5 EndingWordsShowGroup
 * WHAT IT DOES: Starts one task for each line of a group of credit words.
 * HOW: An entry of the list is a word with the picture's address in bank $7E and two bytes with
 * its place across and down, which go through $60.
 * WAITS: no.
 * Entry: A is the list's bank, X its address, Y how many bytes it has. Exit: nothing.
 */
void EndingWordsShowGroup(u8 a, u16 x, u16 y)
{
    u16 at;

    wr16(menu_digits + 3, y);
    wr16(menu_digits, x);
    wr8(menu_digits + 2, a);
    at = rd16(zero_word);
    do {
        u16 picture = rd16(rd24(menu_digits) + at);

        at = (u16)(at + 2);
        wr16(menu_portrait_slots, rd16(rd24(menu_digits) + at));
        EndingWordsStartLine(picture);
        at = (u16)(at + 2);
    } while (at != rd16(menu_digits + 3));
}

/*
 * @routine C3:DBC8 EndingWordsBuildSmall
 * WHAT IT DOES: Builds the pictures of a list of credit words in small letters.
 * HOW: An entry of the list is two words: where the text is in bank $C2, and where its picture
 * goes in bank $7E.
 * WAITS: no.
 * Entry: the list's address at $4A, its length in bytes at $4D. Exit: nothing.
 */
void EndingWordsBuildSmall(void)
{
    u16 at = rd16(zero_word);

    do {
        u16 text;

        EndingWordsLookSmall();
        text = rd16(rd24(menu_list_first_row) + at);
        at = (u16)(at + 2);
        wr16(menu_scratch_address_1, rd16(rd24(menu_list_first_row) + at));
        at = (u16)(at + 2);
        EndingWordBuildSmall(text, rd16(menu_scratch_address_1));
    } while (at != rd16(menu_hand_column));
}

/*
 * @routine C3:DBE8 EndingWordsBuildLarge
 * WHAT IT DOES: Builds the pictures of a list of credit words in large letters.
 * HOW: The same list as for small letters, with the other routines.
 * WAITS: no.
 * Entry: the list's address at $4A, its length in bytes at $4D. Exit: nothing.
 */
void EndingWordsBuildLarge(void)
{
    u16 at = rd16(zero_word);

    do {
        u16 text;

        EndingWordsLookLarge();
        text = rd16(rd24(menu_list_first_row) + at);
        at = (u16)(at + 2);
        wr16(menu_scratch_address_1, rd16(rd24(menu_list_first_row) + at));
        at = (u16)(at + 2);
        EndingWordBuildLarge(text, rd16(menu_scratch_address_1));
    } while (at != rd16(menu_hand_column));
}

/*
 * @routine C3:DC08 EndingWordsLookSmall
 * WHAT IT DOES: Sets the look of small credit letters.
 * HOW: $0B00 is added to each letter's number: tiles from $100 on, palette 5.
 * WAITS: no.
 * Entry: nothing. Exit: the look at $F1.
 */
void EndingWordsLookSmall(void)
{
    wr16(menu_scratch_word_1, 0x0B00);
}

/*
 * @routine C3:DC0E EndingWordsLookLarge
 * WHAT IT DOES: Sets the look of large credit letters.
 * HOW: $0900 is added to each letter's number: tiles from $100 on, palette 4.
 * WAITS: no.
 * Entry: nothing. Exit: the look at $F1.
 */
void EndingWordsLookLarge(void)
{
    wr16(menu_scratch_word_1, 0x0900);
}

/*
 * @routine C3:DC14 EndingWordsStartLine
 * WHAT IT DOES: Starts the task that shows one line of credit words.
 * HOW: A task in group 0 with its picture in bank $7E and 420 frames to live. $AF is cleared: the
 * colours of the group have not begun to fade.
 * WAITS: no.
 * Entry: Y is the picture's address; the place across is at $60 and down at $61. Exit: nothing.
 */
void EndingWordsStartLine(u16 y)
{
    u16 task;

    wr16(menu_scratch_word_1, y);
    wr8(menu_shared_flag_1, 0);
    task = MenuTaskStart(0, at_EndingWordsTask).x;
    wr16(menu_task_animation + task, rd16(menu_scratch_word_1));
    wr16(menu_task_counter + task, LINE_FRAMES);
    wr8(menu_task_animation_bank + task, 0x7E);
    wr8(menu_task_across + task, rd8(menu_portrait_slots));
    wr8(menu_task_down + task, rd8(menu_portrait_slots + 1));
}

/*
 * @routine C3:DC44 EndingWordsTask
 * WHAT IT DOES: Task: one line of credit words.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingWordsTask(u16 a)
{
    return EndingWordsStateTable(a);
}

/*
 * @routine C3:DC4C EndingWordsLineBegin
 * WHAT IT DOES: First state of a line: it starts 32 dots lower and rises half a dot a frame.
 * HOW: The first line of a group to come here sets $AF and starts the fade from black, with one
 * of two pairs of palettes picked by $B4. Then it goes on as the second state does.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool EndingWordsLineBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_down + task, (u8)(rd8(menu_task_down + task) + 0x20));
    wr16(menu_task_speed_down + task, 0xFF80);
    wr16(menu_task_speed_across + task, 0);
    (void)MenuPicturesBegin(task);
    if (rd8(menu_shared_flag_1) == 0) {
        if (rd8(menu_shared_flag_2) == 0) {
            EndingLettersFadeIn();
        } else {
            EndingLettersFadeInOther();
        }
        wr8(menu_shared_flag_1, 1);
    }
    return EndingWordsLineRun();
}

/*
 * @routine C3:DC84 EndingWordsLineRun
 * WHAT IT DOES: Second state of a line: it rises for 64 frames, stands, fades and ends.
 * HOW: The frames left are at $3349. At $164 the speed becomes 0. At $80 the first line of the
 * group finds $AF set, clears it and starts the fade to black for all. At 0 the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingWordsLineRun(void)
{
    u16 task = rd16(menu_task_slot);
    u16 frames = rd16(menu_task_counter + task);

    if (frames == 0) {
        return false;
    }
    if (frames == STOPS_AT) {
        wr8(menu_task_speed_down + task, 0);
        wr8(menu_task_bar_step + task, 0);
    }
    if (frames == FADES_AT) {
        if (rd8(menu_shared_flag_1) != 0) {
            wr8(menu_shared_flag_1, 0);
            EndingLettersFadeOut();
        }
    }
    (void)EndingDriftStep();
    task = rd16(menu_task_slot);
    (void)dec16(menu_task_counter + task);
    return true;
}

/*
 * @routine C3:DCBC EndingWordBuildSmall
 * WHAT IT DOES: Builds the picture of one credit word in small letters.
 * HOW: Head and count of the picture first, then letter after letter, 8 dots apart.
 * WAITS: no.
 * Entry: X is the text in bank $C2, Y where the picture goes in bank $7E; the look at $F1. Exit: nothing.
 */
void EndingWordBuildSmall(u16 x, u16 y)
{
    u16 at = EndingWordWriteCount(EndingWordBegin(x, y));

    for (;;) {
        struct r_y16_c letter = EndingWordAddLetter(at);

        if (!letter.c) {
            return;
        }
        at = letter.y;
        wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + LETTER_ACROSS));
    }
}

/*
 * @routine C3:DCD1 EndingWordBuildLarge
 * WHAT IT DOES: Builds the picture of one credit word in large letters.
 * HOW: As for small letters, but bit 7 of the place across marks each sprite as a large one.
 * WAITS: no.
 * Entry: X is the text in bank $C2, Y where the picture goes in bank $7E; the look at $F1. Exit: nothing.
 */
void EndingWordBuildLarge(u16 x, u16 y)
{
    u16 at = EndingWordWriteCount(EndingWordBegin(x, y));

    for (;;) {
        u8 letter = rd8(rd24(menu_scratch_address_1));
        u8 across;
        u16 tile;

        if (letter == 0) {
            return;
        }
        wr8(menu_scratch_byte_4, letter);
        across = rd8(menu_scratch_byte_1) | LARGE_SPRITE;
        wr8(rd24(menu_scratch_address_2) + at, across);
        at++;
        wr8(rd24(menu_scratch_address_2) + at, 0);
        at++;
        tile = rd8(menu_scratch_byte_4);
        tile = (u16)(tile + rd16(menu_scratch_word_1));
        wr16(rd24(menu_scratch_address_2) + at, tile);
        (void)inc16(menu_scratch_address_1);
        at = (u16)(at + 2);
        wr8(menu_scratch_byte_1, (u8)(rd8(menu_scratch_byte_1) + LETTER_ACROSS));
    }
}

/*
 * @routine C3:DD02 EndingWordAddLetter
 * WHAT IT DOES: Adds one small letter of a credit word to the picture.
 * HOW: Four bytes: across from $E0, down 0, and the letter's number with the look added.
 * WAITS: no.
 * Entry: Y is the place in the picture; the text at $E7, the picture at $EB, the look at $F1. Exit: C
 * true and Y four further on; or at the text's end C false and Y as it was.
 */
struct r_y16_c EndingWordAddLetter(u16 y)
{
    u8 letter = rd8(rd24(menu_scratch_address_1));
    u16 tile;

    if (letter == 0) {
        return (struct r_y16_c){ y, false };
    }
    wr8(menu_scratch_byte_4, letter);
    wr8(rd24(menu_scratch_address_2) + y, rd8(menu_scratch_byte_1));
    y++;
    wr8(rd24(menu_scratch_address_2) + y, 0);
    y++;
    tile = rd8(menu_scratch_byte_4);
    tile = (u16)(tile + rd16(menu_scratch_word_1));
    wr16(rd24(menu_scratch_address_2) + y, tile);
    (void)inc16(menu_scratch_address_1);
    return (struct r_y16_c){ (u16)(y + 2), true };
}

/*
 * @routine C3:DD25 EndingWordWriteCount
 * WHAT IT DOES: Writes how many sprites a word's picture has and puts its places to 0.
 * HOW: The count is the picture's first byte. $E0, across, and the word at $EF are cleared.
 * WAITS: no.
 * Entry: A is the count; the picture at $EB. Exit: Y is the place of the first sprite, 1.
 */
u16 EndingWordWriteCount(u8 a)
{
    u16 at = rd16(zero_word);

    wr8(rd24(menu_scratch_address_2) + at, a);
    at++;
    wr8(menu_scratch_byte_1, 0);
    wr8(menu_scratch_address_3, 0);
    wr8(menu_scratch_address_3 + 1, 0);
    return at;
}

/*
 * @routine C3:DD31 EndingWordBegin
 * WHAT IT DOES: Writes the head of a word's picture and counts the word's letters.
 * HOW: The head is a list of pictures with a single step: the address of the picture, which
 * follows right after, and $FE, which holds it for good. The pointer at $EB is moved past it; its
 * last step is 8 bits wide, so the head must not end at a page's end.
 * WAITS: no.
 * Entry: X is the text in bank $C2, ended by 0; Y the place for the picture in bank $7E. Exit: A is the
 * number of letters; the text's pointer at $E7, the picture's at $EB.
 */
u8 EndingWordBegin(u16 x, u16 y)
{
    enum { TEXT_BANK = 0xC2, HEAD_BYTES = 3, HOLD = 0xFE };
    u16 picture, at, letters;

    wr16(menu_scratch_address_1, x);
    wr8(menu_scratch_bank_1, TEXT_BANK);
    wr16(menu_scratch_address_2, y);
    wr8(menu_scratch_bank_2, 0x7E);
    picture = (u16)(rd16(menu_scratch_address_2) + HEAD_BYTES);
    wr16(rd24(menu_scratch_address_2), picture);
    (void)inc16(menu_scratch_address_2);
    (void)inc16(menu_scratch_address_2);
    wr8(rd24(menu_scratch_address_2), HOLD);
    (void)inc8(menu_scratch_address_2);
    at = rd16(zero_word);
    letters = at;
    while (rd8(rd24(menu_scratch_address_1) + at) != 0) {
        at++;
        letters++;
    }
    return LO(letters);
}
