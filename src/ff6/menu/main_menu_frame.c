/* Drawing the main menu and the question about a saved game: windows, words, the members, play
   time, steps and money. */
#include "ff6.h"

/* Windows, each a place in the map, a width and a height. */
enum {
    WINDOW_LIST = VER(0x31BB, 0x3256),
    WINDOW_TIME = VER(0x31BF, 0x325A),
    WINDOW_STEPS = VER(0x31C3, 0x325E),
    WINDOW_MEMBERS = VER(0x31C7, 0x3262),
    WINDOW_QUESTION = VER(0x31CB, 0x3266),
    WINDOW_ORDER = VER(0x31CF, 0x326A),
    WINDOW_ORDER_EDGE = VER(0x31D3, 0x326E)
};

/* Colours of a text. */
enum { TEXT_WHITE = 0x20, TEXT_GREY = 0x24, TEXT_LABEL = 0x2C };

/* Lists of texts, each a row of addresses. */
enum {
    WORDS_TIME_STEPS_ORDER = VER(0x3723, 0x37EB),
    WORDS_ITEM_SKILLS = VER(0x3729, 0x37F1),
    WORDS_EQUIP_CONFIG = VER(0x3759, 0x3821),
    WORDS_THIS_DATA = VER(0x375D, 0x3825),
    WORDS_ERASING_DATA = VER(0x3765, 0x382D)
};
/* Single texts. */
enum { TEXT_SAVE = VER(0x37FD, 0x38BF), TEXT_COLON = VER(0x380B, 0x38CC), TEXT_GP = VER(0x3817, 0x38D6) };

/* Writes a list of texts in one colour; `size` is the list's length in bytes. */
static bool write_words(u8 colour, u16 list, u16 size)
{
    wr8(menu_text_attribute, colour);
    return MenuTextList(list, size);
}

/* The same with texts that the Japanese version writes in letters two tiles high. */
static bool write_tall_words(u16 list, u16 size)
{
    wr8(menu_text_attribute, TEXT_WHITE);
#if JP
    return MenuTextListTall(list, size);
#else
    return MenuTextList(list, size);
#endif
}

/*
 * @routine C3:30F5 MenuMainDraw
 * WHAT IT DOES: Draws the whole main menu.
 * HOW: Text colour, four maps cleared, the windows, then the members and figures all such
 * screens share, the play time and the list of choices, and sends the maps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainDraw(void)
{
    MenuLetterColourSet();
    (void)MenuClearLayer2();
    MenuClearLayer2Second();
    MenuClearLayer1Second();
    MenuClearLayer3Second();
    (void)MenuWindowHere(WINDOW_ORDER);
    (void)MenuWindowHere(WINDOW_ORDER_EDGE);
    (void)MenuWindowHere(WINDOW_MEMBERS);
    (void)MenuWindowHere(WINDOW_LIST);
    MenuMembersAndFigures();
    MenuClockDraw();
    (void)MenuMainWords();
    MenuMapsSend();
}

/* Everything of the question's screen up to the question itself. */
static void draw_saved_game(void)
{
    MenuLetterColourSet();
    MenuSendPortraits();
    (void)MenuPartyPortraitColours();
    MenuSavedGameWindowStyle();
    (void)MenuWindowHere(WINDOW_MEMBERS);
    (void)MenuWindowHere(WINDOW_QUESTION);
    MenuMembersAndFigures();
    MenuTimeDraw();
}

/*
 * @routine C3:3128 MenuSaveAskDraw
 * WHAT IT DOES: Draws a saved game that is about to be saved over, with the question if its data
 * may be erased.
 * HOW: The members, time, steps and money are those of the saved game, which has been read in.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSaveAskDraw(void)
{
    draw_saved_game();
    (void)MenuSaveAskWords();
    MenuMapsSend();
}

/*
 * @routine C3:314C MenuLoadAskDraw
 * WHAT IT DOES: Draws a saved game that is about to be loaded, with the question if it is the
 * right one.
 * HOW: As MenuSaveAskDraw, with the other question.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadAskDraw(void)
{
    draw_saved_game();
    (void)MenuLoadAskWords();
    MenuMapsSend();
}

/*
 * @routine C3:3170 MenuMembersAndFigures
 * WHAT IT DOES: Draws what the main menu and the question about a saved game share: the windows
 * for time, steps and money, the four members, and the figures.
 * HOW: Has the window's pictures sent by D4:CA1D, and sends layer 2 before the members are drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMembersAndFigures(void)
{
    MenuWindowShading(0);
    (void)MenuWindowHere(WINDOW_TIME);
    (void)MenuWindowHere(WINDOW_STEPS);
    MenuSendLayer2();
    MenuMembersDrawClean();
    MenuFiguresDraw();
}

/*
 * @routine C3:318A MenuMembersDrawClean
 * WHAT IT DOES: Clears the maps for texts and draws the four members.
 * HOW: The first map of layer 1 and two of layer 3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMembersDrawClean(void)
{
    MenuClearLayer1();
    MenuClearLayer3();
    (void)MenuClearLayer3Third();
    MenuMembersDraw();
}

/*
 * @routine C3:3193 MenuMembersDraw
 * WHAT IT DOES: Draws the panels of the four party members.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMembersDraw(void)
{
    MenuPanelFirst();
    MenuPanelSecond();
    MenuPanelThird();
    MenuPanelFourth();
}

/*
 * @routine C3:319F MenuMapsSend
 * WHAT IT DOES: Sends the maps of layers 1 and 3 to video memory at once.
 * HOW: Three transfers; the screen must be out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMapsSend(void)
{
    MenuSendLayer1();
    MenuSendLayer3();
    MenuSendLayer3Third();
}

/*
 * @routine C3:31A8 MenuSavedGameWindowStyle
 * WHAT IT DOES: Takes up the window style and colours of the saved game that is asked about.
 * HOW: A routine for each of the three, by the number at $66.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSavedGameWindowStyle(void)
{
    u8 number = rd8(menu_saved_place);

    if (number == 1) {
        MenuWindowDesignSaveOne();
    } else if (number == 2) {
        MenuWindowDesignSaveTwo();
    } else {
        MenuWindowDesignSaveThree();
    }
}

/*
 * @routine C3:31D7 MenuSaveAskWords
 * WHAT IT DOES: Writes "Erasing data. Okay?" with Yes and No.
 * HOW: Five texts in white.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the writing leaves it.
 */
bool MenuSaveAskWords(void)
{
    return write_tall_words(WORDS_ERASING_DATA, 0x000A);
}

/*
 * @routine C3:31E5 MenuLoadAskWords
 * WHAT IT DOES: Writes "This data?" with Yes and No.
 * HOW: Four texts in white.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the writing leaves it.
 */
bool MenuLoadAskWords(void)
{
    return write_tall_words(WORDS_THIS_DATA, 0x0008);
}

/*
 * @routine C3:31F3 MenuMainWords
 * WHAT IT DOES: Writes the seven choices of the main menu.
 * HOW: Six in white; Save in white too where saving is allowed (bit 7 of $0201), in grey where
 * it is not.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the writing leaves it.
 */
bool MenuMainWords(void)
{
    enum { SAVING_ALLOWED = 0x80 };
    bool c;

    (void)write_words(TEXT_WHITE, WORDS_ITEM_SKILLS, 0x0008);
    c = write_tall_words(WORDS_EQUIP_CONFIG, 0x0004);
    wr8(menu_text_attribute, (rd8(menu_operand) & SAVING_ALLOWED) ? TEXT_WHITE : TEXT_GREY);
#if JP
    c = MenuFrameTilesOrText(TEXT_SAVE, c).c;
#else
    (void)MenuTextHere(TEXT_SAVE);
#endif
    return c;
}

/* Writes a 24-bit number, seven digits of it. */
static void write_long(u16 low, u8 high, u16 place)
{
    wr16(menu_scratch_word_1, low);
    wr8(menu_scratch_word_2, high);
    MenuNumberLong();
    MenuDigitsLastSevenOfEight(place);
}

/*
 * @routine C3:3221 MenuFiguresDraw
 * WHAT IT DOES: Writes the words for play time, steps and money, and the number of steps and the
 * money.
 * HOW: The colon of the time in white, the words in their own colour; the money is first kept
 * from going over the limit. The time itself is written by others.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFiguresDraw(void)
{
    bool c;
    u16 low;

    wr8(menu_text_attribute, TEXT_WHITE);
    (void)MenuTextHere(TEXT_COLON);
    c = write_words(TEXT_LABEL, WORDS_TIME_STEPS_ORDER, 0x0006);
#if JP
    (void)MenuFrameTilesOrText(TEXT_GP, c);
#else
    (void)c;
    (void)MenuTextHere(TEXT_GP);
#endif
    MenuMoneyLimit();
    wr8(menu_text_attribute, TEXT_WHITE);
    low = rd16(party_steps);
    write_long(low, rd8(party_steps + 2), 0x7DF7);
    low = rd16(party_money);
    write_long(low, rd8(party_money + 2), 0x7EB7);
}

/*
 * @routine C3:326C MenuClockDraw
 * WHAT IT DOES: Writes the clock of the main menu: the play time, or what is left of an event's
 * timer while one is shown.
 * HOW: Bit 4 of $1188 shows the timer. Its frames are divided by 60 twice, which gives minutes
 * and, as what is left over, seconds. Either pair of numbers goes to $1863 and $1864, the play
 * time with its seconds in $1865.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClockDraw(void)
{
    enum { TIMER_SHOWN = 0x10 };

    if (rd8(timer_1_flags) & TIMER_SHOWN) {
        (void)MenuDivideBySixty(MenuDivideBySixty(rd16(timer_1_frames)));
        wr8(saved_play_time, rd8(menu_scratch_address_1));
        wr8(saved_play_time + 1, rd8(RDMPYL));
    } else {
        wr16(saved_play_time, rd16(play_time_hours));
        wr8(saved_play_seconds, rd8(play_time_seconds));
    }
    MenuTimeDraw();
}

/*
 * @routine C3:3295 MenuTimeDraw
 * WHAT IT DOES: Writes the play time at $1863: hours and minutes.
 * HOW: Two digits each in white; the hours lose their leading zero, the minutes keep it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTimeDraw(void)
{
    wr8(menu_text_attribute, TEXT_WHITE);
    (void)MenuNumberByte(rd8(saved_play_time));
    (void)MenuDigitsLastTwoOfThree(0x7CFB);
    MenuNumberByteZeros(rd8(saved_play_time + 1));
    (void)MenuDigitsLastTwoOfThree(0x7D01);
}

/*
 * @routine C3:32B2 MenuDivideBySixty
 * WHAT IT DOES: Divides by 60.
 * HOW: The hardware's division; the original lets the time it takes go by. What is left over
 * stays in the hardware's register at $4216.
 * WAITS: no.
 * Entry: Y is the number. Exit: Y is the quotient, also at $E7.
 */
u16 MenuDivideBySixty(u16 y)
{
    u16 quotient;

    wr16(WRDIVL, y);
    wr8(WRDIVB, 60);
    quotient = rd16(RDDIVL);
    wr16(menu_scratch_address_1, quotient);
    return quotient;
}

/*
 * @routine C3:32CE MenuMoneyLimit
 * WHAT IT DOES: Keeps the party's money from going over 9999999.
 * HOW: Compares all three bytes at $1860.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMoneyLimit(void)
{
    enum { MOST = 9999999 };

    if (rd24(party_money) > MOST) {
        wr16(party_money, (u16)MOST);
        wr8(party_money + 2, BANK(MOST));
    }
}

/*
 * @routine C3:3548 MenuClockFrame
 * WHAT IT DOES: Keeps the main menu's clock going: asks for its map to be sent and writes it.
 * HOW: Layer 3's first map is sent at the next vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClockFrame(void)
{
    MenuAskLayer3();
    MenuClockDraw();
}
