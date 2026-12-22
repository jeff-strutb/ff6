/* The settings as they are now: each choice drawn with the chosen one lit. */
#include "ff6.h"

enum { WHITE = 0x20, GREY = 0x28, ARROWS = 0x3C };
/* The tile of the digit 1. */
enum { DIGIT_ONE = VER(0xB5, 0x54) };
/* $1D4D. */
enum { BATTLE_SPEED = 0x07, BATTLE_WAIT = 0x08, MESSAGE_SPEED = 0x70, COMMANDS_SHORT = 0x80 };
/* $1D4E. */
enum {
    WINDOW_DESIGN = 0x0F,
    REEQUIP_EMPTY = 0x10,
    SOUND_MONO = 0x20,
    CURSOR_MEMORY = 0x40,
    GAUGE_OFF = 0x80
};
/* $1D54. */
enum { MAGIC_ORDER = 0x07, COLOUR_EDITED = 0x38, OWN_BUTTONS = 0x40, TWO_PADS = 0x80 };

/* A text of this bank in a palette. */
static void show_text(u8 attribute, u16 text)
{
    wr8(menu_text_attribute, attribute);
    (void)MenuTextHere(text);
}

/* The same for a text whose Japanese letters may carry voicing marks. The carry handed over
   would only come back from a text without letters, and nobody looks at it. */
static void show_marked_text(u8 attribute, u16 text)
{
    wr8(menu_text_attribute, attribute);
#if JP
    (void)MenuFrameTilesOrText(text, false);
#else
    (void)MenuTextHere(text);
#endif
}

/* The one digit text at $F7: its place is there already, now the digit and the end. */
static void set_digit(u8 value)
{
    wr8(menu_digits + 2, (u8)(value + DIGIT_ONE));
    wr8(menu_digits + 3, 0);
}

/*
 * @routine C3:3B8C MenuConfigShowBattleMode
 * WHAT IT DOES: Draws the battle mode, Active or Wait, with the chosen one white and the other grey.
 * HOW: Bit 3 of $1D4D is set for Wait.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowBattleMode(void)
{
    if (rd8(config_battle) & BATTLE_WAIT) {
        MenuConfigTextActive(GREY);
        MenuConfigTextWait(WHITE);
    } else {
        MenuConfigTextActive(WHITE);
        MenuConfigTextWait(GREY);
    }
}

/*
 * @routine C3:3BA5 MenuConfigTextActive
 * WHAT IT DOES: Writes the battle mode's first choice, Active.
 * HOW: The text at C3:49F1.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextActive(u8 attribute)
{
    show_marked_text(attribute, VER(0x49F1, 0x4ECE));
}

/*
 * @routine C3:3BAE MenuConfigTextWait
 * WHAT IT DOES: Writes the battle mode's second choice, Wait.
 * HOW: The text at C3:4918.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextWait(u8 attribute)
{
    show_text(attribute, VER(0x4918, 0x4E07));
}

/*
 * @routine C3:3BB7 MenuConfigShowBattleSpeed
 * WHAT IT DOES: Draws the battle speeds 1 to 6 in grey and the chosen one over them in white.
 * HOW: A text of one digit is built at $F7: its place from a table, the digit, the end.
 * WAITS: no.
 * Entry: the speed in the low three bits of $1D4D. Exit: nothing.
 */
void MenuConfigShowBattleSpeed(void)
{
    u8 index;

    show_text(GREY, VER(0x496E, 0x4E5C));
    wr8(menu_text_attribute, WHITE);
    index = (u8)((rd8(config_battle) & BATTLE_SPEED) << 1);
    wr16(menu_digits, rd16(config_battle_speed_places + index));
    set_digit(rd8(config_battle) & BATTLE_SPEED);
    MenuTextBuiltShort();
}

/*
 * @routine C3:3BF2 MenuConfigShowMessageSpeed
 * WHAT IT DOES: Draws the message speeds 1 to 6 in grey and the chosen one over them in white.
 * HOW: As the battle speed, with the table at C3:3C27.
 * WAITS: no.
 * Entry: the speed in bits 4 to 6 of $1D4D. Exit: nothing.
 */
void MenuConfigShowMessageSpeed(void)
{
    u8 index;

    show_text(GREY, VER(0x497C, 0x4E6A));
    wr8(menu_text_attribute, WHITE);
    index = (rd8(config_battle) & MESSAGE_SPEED) >> 3;
    wr16(menu_digits, rd16(config_message_speed_places + index));
    set_digit((rd8(config_battle) & MESSAGE_SPEED) >> 4);
    MenuTextBuiltShort();
}

/*
 * @routine C3:3C33 MenuConfigShowCommandSet
 * WHAT IT DOES: Draws the kind of command menu, Window or Short, with the chosen one white.
 * HOW: Bit 7 of $1D4D is set for Short.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowCommandSet(void)
{
    if (rd8(config_battle) & COMMANDS_SHORT) {
        MenuConfigTextShort(WHITE);
        MenuConfigTextWindow(GREY);
    } else {
        MenuConfigTextShort(GREY);
        MenuConfigTextWindow(WHITE);
    }
}

/*
 * @routine C3:3C4A MenuConfigTextShort
 * WHAT IT DOES: Writes the command menu's choice Short.
 * HOW: The text at C3:492D.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextShort(u8 attribute)
{
    show_text(attribute, VER(0x492D, 0x4E1A));
}

/*
 * @routine C3:3C53 MenuConfigTextWindow
 * WHAT IT DOES: Writes the command menu's choice Window.
 * HOW: The text at C3:49FA.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextWindow(u8 attribute)
{
    show_marked_text(attribute, VER(0x49FA, 0x4ED6));
}

/*
 * @routine C3:3C5C MenuConfigShowGauge
 * WHAT IT DOES: Draws the battle gauge's setting, On or Off, with the chosen one white.
 * HOW: Bit 7 of $1D4E is set for Off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowGauge(void)
{
    if (rd8(config_display) & GAUGE_OFF) {
        MenuConfigTextGaugeOn(GREY);
        MenuConfigTextGaugeOff(WHITE);
    } else {
        MenuConfigTextGaugeOn(WHITE);
        MenuConfigTextGaugeOff(GREY);
    }
}

/*
 * @routine C3:3C73 MenuConfigTextGaugeOn
 * WHAT IT DOES: Writes the gauge's choice On.
 * HOW: The text at C3:4935.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextGaugeOn(u8 attribute)
{
    show_text(attribute, VER(0x4935, 0x4E22));
}

/*
 * @routine C3:3C7C MenuConfigTextGaugeOff
 * WHAT IT DOES: Writes the gauge's choice Off.
 * HOW: The text at C3:493A.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextGaugeOff(u8 attribute)
{
    show_text(attribute, VER(0x493A, 0x4E27));
}

/*
 * @routine C3:3C85 MenuConfigShowSound
 * WHAT IT DOES: Draws the sound setting, Stereo or Mono, with the chosen one white.
 * HOW: Bit 5 of $1D4E is set for Mono.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowSound(void)
{
    if (rd8(config_display) & SOUND_MONO) {
        MenuConfigTextStereo(GREY);
        MenuConfigTextMono(WHITE);
    } else {
        MenuConfigTextStereo(WHITE);
        MenuConfigTextMono(GREY);
    }
}

/*
 * @routine C3:3C9E MenuConfigTextStereo
 * WHAT IT DOES: Writes the sound's choice Stereo.
 * HOW: The text at C3:4940.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextStereo(u8 attribute)
{
    show_text(attribute, VER(0x4940, 0x4E2C));
}

/*
 * @routine C3:3CA7 MenuConfigTextMono
 * WHAT IT DOES: Writes the sound's choice Mono.
 * HOW: The text at C3:4949.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextMono(u8 attribute)
{
    show_text(attribute, VER(0x4949, 0x4E33));
}

/*
 * @routine C3:3CB0 MenuConfigShowCursor
 * WHAT IT DOES: Draws the cursor setting, Reset or Memory, with the chosen one white.
 * HOW: Bit 6 of $1D4E is set for Memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowCursor(void)
{
    if (rd8(config_display) & CURSOR_MEMORY) {
        MenuConfigTextCursorReset(GREY);
        MenuConfigTextCursorMemory(WHITE);
    } else {
        MenuConfigTextCursorReset(WHITE);
        MenuConfigTextCursorMemory(GREY);
    }
}

/*
 * @routine C3:3CC9 MenuConfigTextCursorReset
 * WHAT IT DOES: Writes the cursor's choice Reset.
 * HOW: The text at C3:4A03.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextCursorReset(u8 attribute)
{
    show_marked_text(attribute, VER(0x4A03, 0x4EDE));
}

/*
 * @routine C3:3CD2 MenuConfigTextCursorMemory
 * WHAT IT DOES: Writes the cursor's choice Memory.
 * HOW: The text at C3:4950.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextCursorMemory(u8 attribute)
{
    show_text(attribute, VER(0x4950, 0x4E3A));
}

/*
 * @routine C3:3CDB MenuConfigShowReequip
 * WHAT IT DOES: Draws what becomes of equipment after a change of relics, Optimum or Empty,
 * with the chosen one white.
 * HOW: Bit 4 of $1D4E is set for Empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowReequip(void)
{
    bool empty = (rd8(config_display) & REEQUIP_EMPTY) != 0;

#if JP
    MenuConfigTextReequipBest(empty ? GREY : WHITE);
    MenuConfigTextReequipEmpty(empty ? WHITE : GREY);
#else
    MenuConfigTextReequipOptimum(empty ? GREY : WHITE);
    MenuConfigTextReequipNone(empty ? WHITE : GREY);
#endif
}

#if JP
/*
 * @routine_jp C3:3DC8 MenuConfigTextReequipBest
 * WHAT IT DOES: Writes the first choice for equipment after a change of relics.
 * HOW: The text at C3:4E40.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextReequipBest(u8 attribute)
{
    show_text(attribute, 0x4E40);
}

/*
 * @routine_jp C3:3DD1 MenuConfigTextReequipEmpty
 * WHAT IT DOES: Writes the second choice for equipment after a change of relics.
 * HOW: The text at C3:4EE4, which has voicing marks.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextReequipEmpty(u8 attribute)
{
    wr8(menu_text_attribute, attribute);
    (void)MenuFrameTilesOrText(0x4EE4, false);
}

/*
 * @routine_jp C3:3DDA MenuConfigShowButtons
 * WHAT IT DOES: Draws whether the usual buttons or the player's own are in force, with the
 * chosen one white, and puts the layout in force.
 * HOW: Bit 6 of $1D54 is set for the player's own layout, which is then copied from $1D50.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowButtons(void)
{
    if (rd8(config_other) & OWN_BUTTONS) {
        MenuPadsOwnLayout();
        MenuConfigTextReequipOptimum(GREY);
        MenuConfigTextReequipNone(WHITE);
    } else {
        MenuPadsUsualLayout();
        MenuConfigTextReequipOptimum(WHITE);
        MenuConfigTextReequipNone(GREY);
    }
}
#endif

/*
 * @routine C3:3CF4 MenuConfigTextReequipOptimum
 * WHAT IT DOES: Writes the choice Optimum for equipment after a change of relics. In the
 * Japanese version the text here is the usual button layout.
 * HOW: The text at C3:4959.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextReequipOptimum(u8 attribute)
{
    show_text(attribute, VER(0x4959, 0x4E48));
}

/*
 * @routine C3:3CFD MenuConfigTextReequipNone
 * WHAT IT DOES: Writes the choice Empty for equipment after a change of relics. In the
 * Japanese version the text here is the player's own button layout.
 * HOW: The text at C3:4A0B.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextReequipNone(u8 attribute)
{
    show_text(attribute, VER(0x4A0B, 0x4E4F));
}

/*
 * @routine C3:3D06 MenuConfigShowPads
 * WHAT IT DOES: Draws the controller setting, Single or Multiple, with the chosen one white.
 * HOW: Bit 7 of $1D54 is set for Multiple.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowPads(void)
{
    if (rd8(config_other) & TWO_PADS) {
        MenuConfigTextPadSingle(GREY);
        MenuConfigTextPadMultiple(WHITE);
    } else {
        MenuConfigTextPadSingle(WHITE);
        MenuConfigTextPadMultiple(GREY);
    }
}

/*
 * @routine C3:3D1D MenuConfigTextPadSingle
 * WHAT IT DOES: Writes the controllers' choice Single.
 * HOW: The text at C3:4A13.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextPadSingle(u8 attribute)
{
    show_marked_text(attribute, VER(0x4A13, 0x4EED));
}

/*
 * @routine C3:3D26 MenuConfigTextPadMultiple
 * WHAT IT DOES: Writes the controllers' choice Multiple.
 * HOW: The text at C3:4963.
 * WAITS: no.
 * Entry: A the attribute. Exit: nothing.
 */
void MenuConfigTextPadMultiple(u8 attribute)
{
    show_text(attribute, VER(0x4963, 0x4E56));
}

/*
 * @routine C3:3FFD MenuConfigShowMagicOrder
 * WHAT IT DOES: Draws the orders 1 to 6 of the magic list with the chosen one white, and under
 * them the names of the three kinds, healing, attack and effect, in the order that one gives.
 * HOW: The digit is a text built at $F7. Each kind is a line of its own, drawn from the third
 * line's count down; the kinds come from a table with four bytes to an order.
 * WAITS: no.
 * Entry: the order in the low three bits of $1D54. Exit: nothing.
 */
void MenuConfigShowMagicOrder(void)
{
    u8 index;
    u16 kind, lines_left;
#if JP
    u16 a = 0;
#endif

    show_text(GREY, VER(0x4AA5, 0x4F7A));
    wr8(menu_text_attribute, WHITE);
    index = (u8)((rd8(config_other) & MAGIC_ORDER) << 1);
    wr16(menu_digits, rd16(config_magic_order_places + index));
    set_digit(rd8(config_other) & MAGIC_ORDER);
    MenuTextBuiltShort();
    wr8(VER(menu_built_text + 12, menu_digits + 6), 0);
    kind = (u8)((rd8(config_other) & MAGIC_ORDER) << 2);
    for (lines_left = 3; lines_left != 0; lines_left--) {
#if JP
        a = MenuConfigMagicKind(a, kind, lines_left);
#else
        MenuConfigMagicKindFirst(kind, lines_left);
#endif
        kind++;
    }
}

#if !JP
/*
 * @routine C3:4058 MenuConfigMagicKindFirst
 * WHAT IT DOES: Writes one line of the kinds of magic, with A's high byte cleared first.
 * HOW: Clears A and goes on.
 * WAITS: no.
 * Entry: X the place in the table of orders, Y the line, 3 for the top one. Exit: nothing.
 */
void MenuConfigMagicKindFirst(u16 kind, u16 line)
{
    (void)MenuConfigMagicKind(0, kind, line);
}
#endif

/*
 * @routine C3:4059 MenuConfigMagicKind
 * WHAT IT DOES: Writes the name of one kind of magic in its line.
 * HOW: The table of orders gives the name's offset; its letters, 10 or in the Japanese version
 * 4, are copied behind a place word taken from a table by line, and the text so built is
 * written. The caller has put the end mark behind the letters.
 * WAITS: no.
 * Entry: A's high byte 0; X the place in the table of orders, Y the line, 3 for the top one.
 * Exit: of A only the high byte counts: as the text writer leaves it, which in the US version
 * is that of the place word.
 */
u16 MenuConfigMagicKind(u16 a, u16 kind, u16 line)
{
    enum { LETTERS = VER(10, 4) };
    const u32 built = VER(menu_built_text, menu_digits);
    const u32 letters = VER(menu_built_text + 2, menu_digits + 2);
    u16 name = W(HI(a), rd8(config_magic_kind_orders + kind));
    u16 index, place;
    u8 i;

    for (i = 0; i < LETTERS; i++) {
        wr8(letters + i, rd8(magic_kind_names + name + i));
    }
    index = W(VER(0, HI(a)), (u8)((u8)(line - 1) << 1));
    place = rd16(config_magic_kind_places + index);
    wr16(built, place);
    wr16(menu_scratch_address_1, PTR(built));
    wr8(menu_scratch_bank_1, VER(0x7E, 0x00));
#if JP
    return MenuTextTall(false).a;
#else
    (void)MenuText();
    return place;
#endif
}

/*
 * @routine C3:40EA MenuConfigShowDesign
 * WHAT IT DOES: Draws the window designs 1 to 8 in grey and the chosen one over them in white.
 * HOW: As the battle speed, with the table at C3:4123.
 * WAITS: no.
 * Entry: the design in the low four bits of $1D4E. Exit: nothing.
 */
void MenuConfigShowDesign(void)
{
    u8 index;

    show_text(GREY, VER(0x4A93, 0x4F68));
    wr8(menu_text_attribute, WHITE);
    index = (u8)((rd8(config_display) & WINDOW_DESIGN) << 1);
    wr16(menu_digits, rd16(config_design_places + index));
    set_digit(rd8(config_display) & WINDOW_DESIGN);
    MenuTextBuiltShort();
}

/*
 * @routine C3:4116 MenuTextBuiltShort
 * WHAT IT DOES: Writes the short text that was built at $F7.
 * HOW: Points the text writer there, bank 0.
 * WAITS: no.
 * Entry: place word, letters and end at $F7; the attribute at $29. Exit: nothing.
 */
void MenuTextBuiltShort(void)
{
    wr16(menu_scratch_address_1, PTR(menu_digits));
    wr8(menu_scratch_bank_1, 0);
    (void)MenuText();
}

/*
 * @routine C3:4133 MenuConfigShowColourChoice
 * WHAT IT DOES: Draws which colour the bars change: the letters' own, or one of the window's
 * seven, over which an arrow then stands.
 * HOW: Bits 3 to 5 of $1D54: 0 is the letters, 1 to 7 a window colour. The row of colours is
 * drawn, the row of arrows blanked, then the one arrow set from a table of texts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowColourChoice(void)
{
    u8 edited;

    show_text(ARROWS, VER(0x4AC9, 0x4F9D));
    (void)MenuTextHere(VER(0x419D, 0x427E));
    edited = rd8(config_other) & COLOUR_EDITED;
    if (edited == 0) {
        wr8(menu_text_attribute, WHITE);
        MenuConfigTextFont();
        wr8(menu_text_attribute, GREY);
        MenuConfigTextWindowColour();
        return;
    }
    wr8(menu_text_attribute, WHITE);
    wr16(menu_scratch_address_1, rd16(config_colour_arrow_texts + (edited >> 2)));
    wr8(menu_scratch_bank_1, 0xC3);
    (void)MenuText();
    wr8(menu_text_attribute, GREY);
    MenuConfigTextFont();
    wr8(menu_text_attribute, WHITE);
    MenuConfigTextWindowColour();
}

/*
 * @routine C3:417F MenuConfigTextFont
 * WHAT IT DOES: Writes the choice Font for the colour to change.
 * HOW: The text at C3:4AB3.
 * WAITS: no.
 * Entry: the attribute at $29. Exit: nothing.
 */
void MenuConfigTextFont(void)
{
    (void)MenuTextHere(VER(0x4AB3, 0x4F88));
}

/*
 * @routine C3:4186 MenuConfigTextWindowColour
 * WHAT IT DOES: Writes the choice Window for the colour to change.
 * HOW: The text at C3:4ABA.
 * WAITS: no.
 * Entry: the attribute at $29. Exit: nothing.
 */
void MenuConfigTextWindowColour(void)
{
#if JP
    (void)MenuFrameTilesOrText(0x4F8F, false);
#else
    (void)MenuTextHere(0x4ABA);
#endif
}
