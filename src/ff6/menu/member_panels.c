/* The panels of the four party members: portrait, name, level, hit and magic points, and what
   ails them; and the writing of names. */
#include "ff6.h"

enum { NAME_LETTERS = 6, ESPER_LETTERS = 8, NOTHING = 0xFF };

/* Colours of a text. */
enum { TEXT_WHITE = 0x20, TEXT_LABEL = 0x24, TEXT_DEAD = 0x28 };

/* Where texts are put together: a place in the map, the letters, a zero. */
enum { TEXT_BUILT = 0x9E89, TEXT_BUILT_LETTERS = 0x9E8B };

/* What differs from one member's panel to the next: addresses of texts and places in the map. */
struct panel {
    u16 labels;         /* the words for level, hit points and magic points */
    u16 ailment_text;   /* place of the word for a dead member */
    u16 ailment_icons;  /* place of the pictures of what ails him, X and Y */
    u16 bars;           /* the strokes between points and most points */
    u16 name;           /* place of the name */
    u16 numbers;        /* list of the places of the numbers */
};

/* Writes all of a panel but the portrait. */
static void write_panel(u16 record, const struct panel *at)
{
    bool c;

    wr16(menu_member_record, record);
    wr8(menu_text_attribute, TEXT_LABEL);
    (void)MenuTextList(at->labels, 0x0006);
    wr8(menu_ailment_state, 0);
    MenuAilmentsDraw(at->ailment_icons, at->ailment_text);
    wr16(menu_scratch_word_1, at->bars);
    wr16(menu_scratch_address_3, 0x0004);
    c = MenuTextList(at->bars, 0x0004);
    (void)MenuNameDraw(at->name, c);
    (void)MenuVitals(at->numbers);
}

/*
 * @routine C3:32EB MenuPanelFirstEmpty
 * WHAT IT DOES: The first place in the party is empty: its portrait is started and hidden.
 * HOW: The portrait's task goes below the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelFirstEmpty(void)
{
    MenuPortraitHide(MenuPortraitFirst());
}

/*
 * @routine C3:32F1 MenuPanelFirst
 * WHAT IT DOES: Draws the first party member's panel.
 * HOW: The character's number at $69 has its top bit set for an empty place. Labels, ailments,
 * strokes, name and numbers, then the portrait.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelFirst(void)
{
    static const struct panel at = {
        VER(0x3741, 0x3809), VER(0x3927, 0x38E7), 0x1578, VER(0x3731, 0x37F9), VER(0x3919, 0x38D9),
        VER(0x332D, 0x33C8)
    };

    if (rd8(menu_party_members) & 0x80) {
        MenuPanelFirstEmpty();
        return;
    }
    write_panel(rd16(menu_member_records), &at);
    (void)MenuPortraitFirst();
}

/*
 * @routine C3:3337 MenuPanelSecondEmpty
 * WHAT IT DOES: The second place in the party is empty: its portrait is started and hidden.
 * HOW: As MenuPanelFirstEmpty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelSecondEmpty(void)
{
    MenuPortraitHide(MenuPortraitSecond());
}

/*
 * @routine C3:333D MenuPanelSecond
 * WHAT IT DOES: Draws the second party member's panel.
 * HOW: As MenuPanelFirst, from $6A and $6F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelSecond(void)
{
    static const struct panel at = {
        VER(0x3747, 0x380F), VER(0x3AA7, 0x3A67), 0x4578, VER(0x3735, 0x37FD), VER(0x3A99, 0x3A59),
        VER(0x3379, 0x3414)
    };

    if (rd8(menu_party_members + 1) & 0x80) {
        MenuPanelSecondEmpty();
        return;
    }
    write_panel(rd16(menu_member_records + 2), &at);
    (void)MenuPortraitSecond();
}

/*
 * @routine C3:3383 MenuPanelThirdEmpty
 * WHAT IT DOES: The third place in the party is empty: its portrait is started and hidden.
 * HOW: As MenuPanelFirstEmpty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelThirdEmpty(void)
{
    MenuPortraitHide(MenuPortraitThird());
}

/*
 * @routine C3:3389 MenuPanelThird
 * WHAT IT DOES: Draws the third party member's panel.
 * HOW: As MenuPanelFirst, from $6B and $71.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelThird(void)
{
    static const struct panel at = {
        VER(0x374D, 0x3815), VER(0x3C27, 0x3BE7), 0x7578, VER(0x3739, 0x3801), VER(0x3C19, 0x3BD9),
        VER(0x33C5, 0x3460)
    };

    if (rd8(menu_party_members + 2) & 0x80) {
        MenuPanelThirdEmpty();
        return;
    }
    write_panel(rd16(menu_member_records + 4), &at);
    (void)MenuPortraitThird();
}

/*
 * @routine C3:33CF MenuPanelFourthEmpty
 * WHAT IT DOES: The fourth place in the party is empty: its portrait is started and hidden.
 * HOW: As MenuPanelFirstEmpty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelFourthEmpty(void)
{
    MenuPortraitHide(MenuPortraitFourth());
}

/*
 * @routine C3:33D5 MenuPanelFourth
 * WHAT IT DOES: Draws the fourth party member's panel.
 * HOW: As MenuPanelFirst, from $6C and $73.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPanelFourth(void)
{
    static const struct panel at = {
        VER(0x3753, 0x381B), VER(0x3DA7, 0x3D67), 0xA578, VER(0x373D, 0x3805), VER(0x3D99, 0x3D59),
        VER(0x3411, 0x34AC)
    };

    if (rd8(menu_party_members + 3) & 0x80) {
        MenuPanelFourthEmpty();
        return;
    }
    write_panel(rd16(menu_member_records + 6), &at);
    (void)MenuPortraitFourth();
}

/*
 * @routine C3:341B MenuPortraitHide
 * WHAT IT DOES: Hides a portrait.
 * HOW: Puts its task at height $D8, below the picture.
 * WAITS: no.
 * Entry: X is the task. Exit: nothing.
 */
void MenuPortraitHide(u16 x)
{
    enum { BELOW_PICTURE = 0x00D8 };

    wr16(menu_task_down + x, BELOW_PICTURE);
}

/* Starts the task of one picture of an ailment at the place in $E7. */
static void start_ailment(void)
{
    enum { PICTURES_BANK = 0xD8 };
    u16 task = MenuTaskStart(3, at_MenuFigureGroupTask).x;
    u16 ailment;

    wr8(menu_task_look + task, 1);
    wr8(menu_task_state + task, rd8(menu_ailment_state));
    ailment = rd16(menu_scratch_word_1);
    wr16(menu_task_animation + task, rd16(ailment_pictures + ailment));
    wr8(menu_task_across + task, rd8(menu_scratch_address_1));
    wr8(menu_task_down + task, rd8(menu_scratch_address_1 + 1));
    wr8(menu_task_across + 1 + task, 0);
    wr8(menu_task_down + 1 + task, 0);
    wr8(menu_task_animation_bank + task, PICTURES_BANK);
}

/*
 * @routine C3:3427 MenuAilmentsDraw
 * WHAT IT DOES: Shows what ails a character: the word for a dead one, else a small picture for
 * each ailment. Where nothing ails him the Japanese version writes the title of his calling.
 * HOW: Seven ailments are put side by side in one byte from the top: floating (from $15), stone,
 * imp, unseen, then poison, zombie and darkness from the three low bits of $14. Each that is
 * set starts a task at the place in $E7, which moves on by ten dots; $F1 counts through the
 * pictures.
 * WAITS: no.
 * Entry: X is the place for pictures, across in the low byte, down in the high one; Y the place
 * for the word in the map; the record at $67; the tasks' first state at $48. Exit: nothing.
 */
void MenuAilmentsDraw(u16 x, u16 y)
{
    enum { DEAD = 0x80, HIGH_AILMENTS = 0x70, LOW_AILMENTS = 0x07, FLOATING = 0x80 };
    enum { AILMENTS = 7, DOTS_APART = 10, DEAD_LETTERS = 8 };
    u16 record, at;
    u8 first, ailments, left;

    wr16(menu_scratch_address_1, x);
    record = MenuTextBegin(y).y;
    first = rd8(menu_send_first_to + record);
    if (first & DEAD) {
        wr16(WMADDL, TEXT_BUILT_LETTERS);
        for (at = rd16(zero_word); at != DEAD_LETTERS; at++) {
            wr8(WMDATA, rd8(text_dead + at));
        }
        wr8(WMDATA, 0);
        wr8(menu_text_attribute, TEXT_DEAD);
        (void)MenuBuiltText(true);
        return;
    }
    wr8(menu_scratch_byte_2, first & HIGH_AILMENTS);
    wr8(menu_scratch_byte_3, (u8)((rd8(menu_send_first_to + record) & LOW_AILMENTS) << 1));
    ailments = rd8(menu_send_first_to + 1 + record) & FLOATING;
    ailments |= rd8(menu_scratch_byte_2);
    ailments |= rd8(menu_scratch_byte_3);
    wr8(menu_scratch_byte_2, ailments);
    if (ailments == 0) {
        wr8(menu_text_attribute, TEXT_WHITE);
#if JP
        MenuCallingDrawOf(record);
#else
        MenuCallingDrawNothing();
#endif
        return;
    }
    wr8(menu_scratch_word_1, 0);
    wr8(menu_scratch_word_1 + 1, 0);
    for (left = AILMENTS; left != 0; left--) {
        if (ailments & 0x80) {
            start_ailment();
            wr8(menu_scratch_address_1, (u8)(rd8(menu_scratch_address_1) + DOTS_APART));
        }
        ailments <<= 1;
        (void)inc8(menu_scratch_word_1);
        (void)inc8(menu_scratch_word_1);
    }
    wr8(menu_text_attribute, TEXT_WHITE);
}

/*
 * @routine C3:34CF MenuNameDraw
 * WHAT IT DOES: Writes a character's name.
 * HOW: Begins the text with its place, then copies the letters.
 * WAITS: no.
 * Entry: Y is the place in the map, the record at $67; carry as the caller has it. Exit: as the
 * writing of the text leaves them.
 */
struct r_a16_c MenuNameDraw(u16 y, bool c)
{
    return MenuNameDrawOf(MenuTextBegin(y).y, c);
}

/*
 * @routine C3:34D2 MenuNameDrawOf
 * WHAT IT DOES: Writes the name in a record, once the text has been begun.
 * HOW: Six letters from byte 2 of the record and a zero through the work RAM port.
 * WAITS: no.
 * Entry: Y is the record; carry as the caller has it. Exit: as the writing of the text leaves
 * them.
 */
struct r_a16_c MenuNameDrawOf(u16 y, bool c)
{
    struct r_a16_x16_c written;
    u16 letter;

    for (letter = 0; letter != NAME_LETTERS; letter++) {
        wr8(WMDATA, rd8(record_name_letters + (u16)(y + letter)));
    }
    wr8(WMDATA, 0);
    written = MenuBuiltText(c);
    return (struct r_a16_c){ written.a, written.c };
}

#if JP
/*
 * @routine_jp C3:3580 MenuCallingDraw
 * WHAT IT DOES: Writes the title of a character's calling, at a place in the map.
 * HOW: Begins the text with its place, then copies the letters.
 * WAITS: no.
 * Entry: Y is the place in the map; the record at $67. Exit: nothing.
 */
void MenuCallingDraw(u16 y)
{
    MenuCallingDrawOf(MenuTextBegin(y).y);
}

/*
 * @routine_jp C3:3583 MenuCallingDrawOf
 * WHAT IT DOES: Writes the title of a character's calling, once the text has been begun.
 * HOW: Seven letters a title from the table at CF:3B40, by the character's number, then a blank
 * and a zero through the work RAM port.
 * WAITS: no.
 * Entry: Y is the record. Exit: nothing.
 */
void MenuCallingDrawOf(u16 y)
{
    enum { TITLE_LETTERS = 7, BLANK = 0xFF };
    u16 at;
    u8 left;

    wr8(WRMPYA, rd8(zero_word + y));
    wr8(WRMPYB, TITLE_LETTERS);
    at = rd16(RDMPYL);
    for (left = TITLE_LETTERS; left != 0; left--) {
        wr8(WMDATA, rd8(character_titles + at));
        at++;
    }
    wr8(WMDATA, BLANK);
    wr8(WMDATA, 0);
    (void)MenuBuiltText(false);
}
#endif

#if !JP
/*
 * @routine C3:34E5 MenuCallingDrawNothing
 * WHAT IT DOES: Nothing: the US version left out the titles the Japanese one writes here.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCallingDrawNothing(void)
{
}
#endif

/*
 * @routine C3:34E6 MenuEsperNameDraw
 * WHAT IT DOES: Writes the name of the esper a character has, or blanks.
 * HOW: Byte $1E of the record is the esper, $FF for none; eight letters to a name in the table
 * at E6:F6E1, and a zero, go through the work RAM port.
 * WAITS: no.
 * Entry: Y is the place in the map; the record at $67. Exit: carry as the writing leaves it.
 */
bool MenuEsperNameDraw(u16 y)
{
    struct r_a16_y16 text = MenuTextBegin(y);
    u8 esper = rd8(menu_send_second_from + 1 + text.y);
    u8 letter;

    if (esper == NOTHING) {
        for (letter = 0; letter != ESPER_LETTERS; letter++) {
            wr8(WMDATA, NOTHING);
        }
        wr8(WMDATA, 0);
        return MenuBuiltText(true).c;
    }
    for (letter = 0; letter != ESPER_LETTERS; letter++) {
        u16 name = W(HI(text.a), esper << 3);

        wr8(WMDATA, rd8(esper_names + (u16)(name + letter)));
    }
    wr8(WMDATA, 0);
    return MenuBuiltText((esper & 0x20) != 0).c;
}

/*
 * @routine C3:3519 MenuTextBegin
 * WHAT IT DOES: Begins a text in work RAM: its place in the map comes first.
 * HOW: Points the work RAM port at $9E89 and writes the two bytes; the letters follow through
 * the same port.
 * WAITS: no.
 * Entry: Y is the place in the map. Exit: A's high byte is 0; Y is the record at $67.
 */
struct r_a16_y16 MenuTextBegin(u16 y)
{
    wr16(WMADDL, TEXT_BUILT);
    wr8(WMDATA, LO(y));
    wr8(WMDATA, HI(y));
    return (struct r_a16_y16){ 0, rd16(menu_member_record) };
}
