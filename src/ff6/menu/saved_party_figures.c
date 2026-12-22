/* The small figures of the party beside each saved game: which picture each one has. */
#include "ff6.h"

enum { MEMBERS = 4, NO_FIGURE = 0xFF };

/* The four pictures of the party that is in memory now. */
static void note_party(u32 figures)
{
    u16 member = rd16(zero_word);

    do {
        u8 picture;

        if (rd8(DP(menu_party_members, member)) & 0x80) {
            picture = NO_FIGURE;
        } else {
            picture = MenuPictureByFlag(MenuMemberPicture(member));
        }
        wr8(figures + member, picture);
        member++;
    } while (member != MEMBERS);
}

/*
 * @routine C3:6F61 MenuSavedFiguresFirst
 * WHAT IT DOES: Notes which pictures the party of the first saved game has.
 * HOW: A sum of 0 at $91 means that there is no good game: four times nobody.
 * WAITS: no.
 * Entry: the saved game has been read into its place and its party found. Exit: nothing; the
 * pictures are at $7E:AA71.
 */
void MenuSavedFiguresFirst(void)
{
    if (rd16(menu_saved_first_sum) == 0) {
        MenuSavedFiguresNone(rd16(zero_word));
        return;
    }
    note_party(menu_saved_figures);
}

/*
 * @routine C3:6F84 MenuSavedFiguresNone
 * WHAT IT DOES: Notes that a saved game has no figures.
 * HOW: Four times $FF.
 * WAITS: no.
 * Entry: X is 0, 4 or 8 for the first, second or third game. Exit: nothing.
 */
void MenuSavedFiguresNone(u16 x)
{
    wr8(menu_saved_figures + x, NO_FIGURE);
    wr8(menu_saved_figures + 1 + x, NO_FIGURE);
    wr8(menu_saved_figures + 2 + x, NO_FIGURE);
    wr8(menu_saved_figures + 3 + x, NO_FIGURE);
}

/*
 * @routine C3:6F97 MenuMemberPicture
 * WHAT IT DOES: Gives the number of the map picture that a party member wears.
 * HOW: The second byte of his record, whose address is at $6D.
 * WAITS: no.
 * Entry: X is the place in the party. Exit: A is the picture.
 */
u8 MenuMemberPicture(u16 x)
{
    u16 record = rd16(DP(menu_member_records, (u16)(x << 1)));

    return rd8(zero_word + 1 + record);
}

/*
 * @routine C3:6FA6 MenuPictureByFlag
 * WHAT IT DOES: Puts picture $16 in place of picture $0E when a certain thing has happened.
 * HOW: Bit 3 of the event flags at $1EA0.
 * WAITS: no.
 * Entry: A is the picture. Exit: A is the picture to show.
 */
u8 MenuPictureByFlag(u8 a)
{
    enum { PICTURE = 0x0E, OTHER_PICTURE = 0x16, FLAG = 0x08 };

    if (a != PICTURE) {
        return a;
    }
    return (rd8(event_flags + 32) & FLAG) ? OTHER_PICTURE : PICTURE;
}

/*
 * @routine C3:6FB8 MenuSavedFiguresSecond
 * WHAT IT DOES: Notes which pictures the party of the second saved game has.
 * HOW: As for the first, with the sum at $93 and the pictures at $7E:AA75.
 * WAITS: no.
 * Entry: the saved game has been read. Exit: nothing.
 */
void MenuSavedFiguresSecond(void)
{
    if (rd16(menu_saved_second_sum) == 0) {
        MenuSavedFiguresNone(MEMBERS);
        return;
    }
    note_party(menu_saved_figures + 4);
}

/*
 * @routine C3:6FDC MenuSavedFiguresThird
 * WHAT IT DOES: Notes which pictures the party of the third saved game has.
 * HOW: As for the first, with the sum at $95 and the pictures at $7E:AA79.
 * WAITS: no.
 * Entry: the saved game has been read. Exit: nothing.
 */
void MenuSavedFiguresThird(void)
{
    if (rd16(menu_saved_third_sum) == 0) {
        MenuSavedFiguresNone(2 * MEMBERS);
        return;
    }
    note_party(menu_saved_figures + 8);
}
