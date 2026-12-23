/* menu_row_text.c: the text of a row in a battle menu's list, turned into cells. The text is letters and codes and ends
   with 0. Every letter takes a cell in the lower line; that over it is blank, or in Japanese has the mark
   that some letters carry. */
#include "btlgfx/btlgfx_windows.h"

enum { NO_NAME = 0xFF, BLANK = 0xFF, FIRST_LETTER = 0x20 };
#define DIGIT_ZERO VER(0xB4, 0x53)

/* The codes. Each has a byte behind it; menus has those of the names in menu_list_names.c. */
enum {
    CODE_NUMBER_OF_TWO = 0x02, CODE_TILE = 0x03, CODE_PALETTE = 0x04, CODE_BLANKS = 0x05, CODE_MAGITEK = 0x06,
    CODE_ITEM = 0x0E, CODE_ATTACK = 0x0F, CODE_ATTACK_WIDE = 0x11, CODE_ITEM_KIND = 0x12, CODE_NUMBER_OF_THREE = 0x16,
    CODE_DANCE = 0x17, CODE_MONSTER = 0x18, CODE_LORE = 0x19, CODE_ESPER = 0x1A
};

static Cell letter_cell(const RowPen *pen, u8 tile)
{
    return (Cell){ .tile = (u16)(LETTERS_FONT + tile), .palette = pen->palette, .priority = 1 };
}

static void put_cells(RowPen *pen, u8 tile, u8 above)
{
    *pen->lower++ = letter_cell(pen, tile);
    *pen->upper++ = letter_cell(pen, above);
}

/*
 * @routine C1:63FB BattleGfxRowTextPutTile
 * WHAT IT DOES: Puts one tile into the lower line of the row and a blank over it.
 */
void BattleGfxRowTextPutTile(RowPen *pen, u8 tile)
{
    put_cells(pen, tile, BLANK);
}

/*
 * @routine_jp C1:63D3 BattleGfxRowTextPutKana
 * @routine_jp C1:63E4 BattleGfxRowTextPutMarked
 * WHAT IT DOES: Puts one letter of the text into the row. In Japanese letters below 0x53 carry a mark: the
 * plain letter goes below and the mark above.
 */
void BattleGfxRowTextPutLetter(RowPen *pen, u8 letter)
{
    enum { FIRST_RING = 0x49, FIRST_PLAIN = 0x53, MARK_DOTS = 0x51, MARK_RING = 0x52 };

    if (JP && letter < FIRST_RING) {
        put_cells(pen, (u8)(letter + 0x40), MARK_DOTS);
        return;
    }
    if (JP && letter < FIRST_PLAIN) {
        put_cells(pen, (u8)(letter + 0x17), MARK_RING);
        return;
    }
    BattleGfxRowTextPutTile(pen, letter);
}

/* A name of a list, or blanks for `none`; filled up to `width`. */
static void put_name(RowPen *pen, const u8 *letters, u8 count, u8 width, bool none)
{
    if (none) {
        count = 0;
    }
    for (u8 i = 0; i < count; i++) {
        BattleGfxRowTextPutLetter(pen, letters[i]);
    }
    for (u8 i = count; i < width; i++) {
        BattleGfxRowTextPutTile(pen, BLANK);
    }
}

#define PUT_NAME(pen, names, letters, number, none) \
    put_name((pen), (none) ? NULL : (names)[number], (letters), (letters), (none))

/*
 * @routine C1:648B BattleGfxRowTextDigit
 * WHAT IT DOES: Writes one digit.
 */
static void BattleGfxRowTextDigit(RowPen *pen, u8 digit)
{
    BattleGfxRowTextPutTile(pen, (u8)(DIGIT_ZERO + digit));
}

/* The same, but a nought with nothing in front of it is a blank. */
static void put_leading_digit(RowPen *pen, u8 digit, bool first)
{
    if (digit == 0 && first) {
        BattleGfxRowTextPutTile(pen, BLANK);
    } else {
        BattleGfxRowTextDigit(pen, digit);
    }
}

/*
 * @routine C1:6447 BattleGfxRowTextNumberThree
 * WHAT IT DOES: Writes a number in three places; the ones are always there.
 */
static void BattleGfxRowTextNumberThree(RowPen *pen, u8 number)
{
    put_leading_digit(pen, number / 100, true);
    put_leading_digit(pen, number / 10 % 10, number < 100);
    BattleGfxRowTextDigit(pen, number % 10);
}

/*
 * @routine C1:6491 BattleGfxRowTextNumberTwo
 * WHAT IT DOES: Writes a number in two places; for 0 two blanks.
 */
static void BattleGfxRowTextNumberTwo(RowPen *pen, u8 number)
{
    put_leading_digit(pen, number / 10, true);
    put_leading_digit(pen, number % 10, number < 10);
}

/*
 * @routine C1:64EC BattleGfxRowTextMagitekName
 * WHAT IT DOES: Writes the name of a Magitek attack, or blanks for none.
 */
static void BattleGfxRowTextMagitekName(RowPen *pen, u8 number)
{
    PUT_NAME(pen, magitek_names, ATTACK_NAME_LETTERS, number, number >= MAGITEK_NAMES);
}

/*
 * @routine C1:6555 BattleGfxRowTextItemName
 * WHAT IT DOES: Writes the name of an item, or blanks for none. In English its first letter is the little
 * picture of the item's kind. (The Japanese version has this at C1:6514.)
 */
static void BattleGfxRowTextItemName(RowPen *pen, u16 item)
{
    PUT_NAME(pen, item_names, ITEM_NAME_LETTERS, item, item == NO_NAME);
}

/*
 * @routine C1:6514 BattleGfxRowTextItemKind
 * WHAT IT DOES: Writes the kind of an item, "SWORD" and so on; blanks for no item, or one without a picture of its
 * kind. Only the English rows ask for it.
 */
static void BattleGfxRowTextItemKind(RowPen *pen, u16 item)
{
    u8 kind = (u8)(item_names[item][0] - FIRST_ITEM_PICTURE);

    PUT_NAME(pen, item_kind_names, sizeof item_kind_names[0], kind, item == NO_NAME || kind >= ITEM_KIND_NAMES);
}

/*
 * @routine C1:6595 BattleGfxRowTextAttackName
 * @routine C1:6582 BattleGfxRowTextAttackNameWide
 * WHAT IT DOES: Writes the name of an attack: a spell, an esper or one of the others; blanks for none. It is filled up
 * to `width`, or takes the room its list's names have.
 */
static void BattleGfxRowTextAttackName(RowPen *pen, u16 attack, u8 width)
{
    u8 spell = spell_of_attack(attack);

    if (attack == NO_NAME || spell != NO_NAME) {
        put_name(pen, attack == NO_NAME ? NULL : spell_names[spell], SPELL_NAME_LETTERS,
                 width > SPELL_NAME_LETTERS ? width : SPELL_NAME_LETTERS, attack == NO_NAME);
    } else if (attack < FIRST_OTHER_ATTACK) {
        put_name(pen, esper_names[attack - FIRST_ESPER_ATTACK], sizeof esper_names[0], width, false);
    } else {
        put_name(pen, attack_names[attack - FIRST_OTHER_ATTACK], ATTACK_NAME_LETTERS, width, false);
    }
}

/*
 * @routine C1:6408 BattleGfxRowTextCode
 * @routine C1:64C6 BattleGfxRowTextRawTile
 * @routine C1:64CE BattleGfxRowTextSetLook
 * @routine C1:64DB BattleGfxRowTextBlanks
 * WHAT IT DOES: Does what one of the codes in a row's text asks for. The pen's text goes on to the byte behind it.
 */
static void BattleGfxRowTextCode(RowPen *pen)
{
    u8 code = (u8)pen->text[0], operand = (u8)pen->text[1];     /* items and attacks have higher numbers too */

    switch (code) {
    case CODE_DANCE:
        BattleGfxListDanceName(pen);
        return;
    case CODE_MONSTER:
        BattleGfxListMonsterName(pen);
        return;
    case CODE_LORE:
        BattleGfxListLoreName(pen);
        return;
    case CODE_ESPER:
        BattleGfxListEsperName(pen);
        return;
    case CODE_NUMBER_OF_TWO:
        BattleGfxRowTextNumberTwo(pen, operand);
        break;
    case CODE_NUMBER_OF_THREE:
        BattleGfxRowTextNumberThree(pen, operand);
        break;
    case CODE_TILE:                     /* one whose number would be taken for a code */
        BattleGfxRowTextPutTile(pen, operand);
        break;
    case CODE_PALETTE:                  /* names that cannot be chosen turn grey */
        pen->palette = operand;
        break;
    case CODE_BLANKS:
        BattleGfxListBlanks(pen, operand);
        break;
    case CODE_MAGITEK:
        BattleGfxRowTextMagitekName(pen, operand);
        break;
    case CODE_ITEM:
        BattleGfxRowTextItemName(pen, pen->text[1]);
        break;
    case CODE_ATTACK:
        BattleGfxRowTextAttackName(pen, pen->text[1], 0);
        break;
    case CODE_ATTACK_WIDE:
        BattleGfxRowTextAttackName(pen, pen->text[1], 10);
        break;
    case CODE_ITEM_KIND:
        BattleGfxRowTextItemKind(pen, pen->text[1]);
        break;
    default:
        return;                         /* a code without use has nothing behind it */
    }
    pen->text++;
}

/*
 * @routine C1:63A8 BattleGfxRowTextWrite
 * @routine C1:63F4 BattleGfxRowTextStep
 * WHAT IT DOES: Turns the text of one row of a list into cells: letters and codes in turn until a 0.
 */
void BattleGfxRowTextWrite(const u16 *text, Cell *cells, u8 width, u8 palette)
{
    RowPen pen = { .text = text, .lower = cells + width, .upper = cells, .palette = palette };

    while (*pen.text != 0) {
        if (*pen.text < FIRST_LETTER) {
            BattleGfxRowTextCode(&pen);
        } else {
            BattleGfxRowTextPutLetter(&pen, (u8)*pen.text);
        }
        pen.text++;
    }
}
