/* window_text.c: the texts of the battle's windows: names, labels, points, the scale of the SwdTech gauge. */
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_targets.h"

#include <string.h>

#include "battle/battle_flow.h"
#include "battle/kefka_statues.h"
#include "battle/kefka_worldfall.h"
#include "data/battle_commands_tables.h"
#include "data/btlgfx_menus_tables.h"

Cell drawn_enemy_names[WINDOW_TEXT_ROWS][12];
Cell drawn_party_names[WINDOW_TEXT_ROWS][7];
Cell drawn_party_hp[WINDOW_TEXT_ROWS][4];
Cell drawn_party_gauges[WINDOW_TEXT_ROWS][6];
Cell drawn_party_mp[WINDOW_TEXT_ROWS + 2][7];
Cell drawn_word_row[5][WINDOW_WORD_LETTERS];
Cell drawn_word_defend[5][WINDOW_WORD_LETTERS];
Cell drawn_tech_scale[6][12];
Cell drawn_conditions[WINDOW_TEXT_ROWS][10];

void window_text_start(void)
{
    memset(drawn_enemy_names, 0, sizeof drawn_enemy_names);
    memset(drawn_party_names, 0, sizeof drawn_party_names);
    memset(drawn_party_hp, 0, sizeof drawn_party_hp);
    memset(drawn_party_gauges, 0, sizeof drawn_party_gauges);
    memset(drawn_party_mp, 0, sizeof drawn_party_mp);
    memset(drawn_word_row, 0, sizeof drawn_word_row);
    memset(drawn_word_defend, 0, sizeof drawn_word_defend);
    memset(drawn_tech_scale, 0, sizeof drawn_tech_scale);
    memset(drawn_conditions, 0, sizeof drawn_conditions);
    memset(shown_wait_gauge, 0, sizeof shown_wait_gauge);
    memset(shown_morph_gauge, 0, sizeof shown_morph_gauge);
}

/* A pen at the beginning of a line in cells that are `width` to a row. */
static TextPen pen_at_line(Cell *cells, u8 width, u8 line)
{
    return (TextPen){ .at = cells + 2 * line * width, .row_cells = width, .palette = TEXT_WHITE };
}
#define LINE_OF(cells, line) pen_at_line(&(cells)[0][0], sizeof (cells)[0] / sizeof (cells)[0][0], (line))

/* A monster that the player has, with its points: on two lines, or its name cut short on one. */
static void draw_own_points(TextPen *pen, const PointsLine *own)
{
    enum { CELLS = COUNT(drawn_enemy_names[0]), DIGITS = 5, SHORT_NAME = 5 };
    const int DIGIT_ZERO = VER(0xB4, 0x53);
    const u8 *name = monster_names[own->monster];
    u8 digits = own->name ? DIGITS - 1 : DIGITS;
    u8 letters = 0;

    if (own->name) {
        u8 most = own->numbers ? SHORT_NAME : MONSTER_NAME_LETTERS;

        while (letters < most && (!own->numbers || (name[letters] != NOTHING && name[letters] != NOTHING - 1))) {
            letters++;
        }
        BattleGfxTextLetters(pen, name, letters);
    }
    if (!own->numbers) {
        BattleGfxTextBlanks(pen, CELLS - letters);
        return;
    }
    BattleGfxTextBlanks(pen, (u8)(SHORT_NAME + DIGITS - digits - letters));
    for (u16 place = own->name ? 1000 : 10000; place != 0; place /= 10) {
        if (own->points < place && place != 1) {
            BattleGfxTextBlanks(pen, 1);
        } else {
            BattleGfxPutTile(pen, (u8)(DIGIT_ZERO + own->points / place % 10));
        }
    }
    BattleGfxTextBlanks(pen, CELLS - SHORT_NAME - DIGITS);
}

/*
 * @routine C1:4A5E BattleGfxDrawEnemyNames
 * WHAT IT DOES: Draws the names of the enemies, in Japanese with how many there are.
 */
void BattleGfxDrawEnemyNames(void)
{
    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        TextPen pen = LINE_OF(drawn_enemy_names, line);
        PointsLine own;

        if (BattlePointsOfLine(line, &own)) {
            draw_own_points(&pen, &own);
            continue;
        }
        BattleGfxTextMonsterName(&pen, line);
        if (JP) {
            BattleGfxTextBlanks(&pen, 1);
            BattleGfxTextMonsterCountJp(&pen, line);
        }
        BattleGfxTextBlanks(&pen, 2);
    }
}

/*
 * @routine C1:4A8C BattleGfxDrawPartyNames
 * WHAT IT DOES: Draws the names of the party's members.
 */
void BattleGfxDrawPartyNames(void)
{
    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        TextPen pen = LINE_OF(drawn_party_names, line);

        BattleGfxTextPartyLine(&pen, line, SHOWS_NAME);
        BattleGfxTextBlanks(&pen, 1);
    }
}

void BattleGfxDrawLineHp(u8 line)
{
    TextPen pen = LINE_OF(drawn_party_hp, line);

    BattleGfxTextPartyLine(&pen, line, SHOWS_HP);
}

void BattleGfxDrawLineMp(u8 line)
{
    enum { STROKE = 0x15 };
    TextPen pen = LINE_OF(drawn_party_mp, line);

    BattleGfxTextPartyLine(&pen, line, SHOWS_MP);
    BattleGfxPutTile(&pen, STROKE);
    BattleGfxTextPartyLine(&pen, line, SHOWS_MOST_MP);
}

void BattleGfxDrawLineGauge(u8 line, bool morph)
{
    TextPen pen = LINE_OF(drawn_party_gauges, line);

    if (morph) {
        pen.palette = TEXT_GAUGE_MORPH;
    }
    BattleGfxTextPartyLine(&pen, line, morph ? SHOWS_MORPH_GAUGE : SHOWS_GAUGE);
}

static void draw_word(Cell cells[5][WINDOW_WORD_LETTERS], const u8 *word)
{
    TextPen pen = { .at = cells[1], .row_cells = WINDOW_WORD_LETTERS, .palette = TEXT_WHITE };

    for (u8 row = 0; row < 5; row++) {
        for (u8 column = 0; column < WINDOW_WORD_LETTERS; column++) {
            cells[row][column] = (Cell){ .tile = LETTERS_FONT + NOTHING };
        }
    }
    BattleGfxTextLetters(&pen, word, WINDOW_WORD_LETTERS);
}

/*
 * @routine C1:4A65 BattleGfxDrawRowAndDefend
 * WHAT IT DOES: Draws the small windows' words Row and Def.
 */
static void BattleGfxDrawRowAndDefend(void)
{
    draw_word(drawn_word_row, word_row);
    draw_word(drawn_word_defend, word_defend);
}

/* The scale of the SwdTech gauge: the numbers 1 to 8, white for the techniques that are known and grey after them, and
   the empty bar below. */
static void draw_tech_scale(void)
{
    enum { TECHNIQUES = 8 };
    const int DIGIT_ONE = VER(0xB5, 0x54);
    const int LEFT_END = VER(0xF9, 0x19);
    const int EMPTY_PIECE = VER(0xF0, 0x10);
    const int RIGHT_END = VER(0xFA, 0x1A);
    TextPen pen = LINE_OF(drawn_tech_scale, 0);

    BattleGfxTextBlanks(&pen, 2);
    for (u8 technique = 0; technique < TECHNIQUES; technique++) {
        pen.palette = technique < swordtechs_known ? TEXT_WHITE : TEXT_GREY;
        BattleGfxPutTile(&pen, (u8)(DIGIT_ONE + technique));
    }
    BattleGfxTextBlanks(&pen, 2);

    pen = LINE_OF(drawn_tech_scale, 1);
    pen.palette = TEXT_GAUGE;
    BattleGfxTextBlanks(&pen, 1);
    BattleGfxPutTile(&pen, LEFT_END);
    for (u8 technique = 0; technique < TECHNIQUES; technique++) {
        BattleGfxPutTile(&pen, EMPTY_PIECE);
    }
    BattleGfxPutTile(&pen, RIGHT_END);
    BattleGfxTextBlanks(&pen, 1);

    pen = LINE_OF(drawn_tech_scale, 2);
    BattleGfxTextBlanks(&pen, sizeof drawn_tech_scale[0] / sizeof drawn_tech_scale[0][0]);
}

/*
 * @routine C1:49FE BattleGfxDrawFixedTexts
 * @routine C1:4B20 BattleGfxDrawPartyHp
 * @routine C1:4B48 BattleGfxDrawPartyBothHp
 * @routine C1:4B50 BattleGfxDrawPartyGauges
 * WHAT IT DOES: Draws all texts of the menu windows at the start of a battle: enemies, names, points, gauges, the words
 * Row and Def. and the scale of the SwdTech gauge.
 */
void BattleGfxDrawFixedTexts(void)
{
    BattleGfxDrawEnemyNames();
    BattleGfxDrawPartyNames();
    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        BattleGfxDrawLineHp(line);
        BattleGfxDrawLineMp(line);
        BattleGfxDrawLineGauge(line, false);
    }
    BattleGfxDrawRowAndDefend();
    draw_tech_scale();
}

enum { NO_CONDITION = STATE_NAMES - 1 };        /* the last state's number stands for none, its name is empty */

/*
 * @routine C1:4584 BattleGfxWorstCondition
 * WHAT IT DOES: Picks the one state that is shown for a member who has several: the first that is set, from the first
 * byte of his states on and in each from the highest bit down. The bit's place in that order is the number of its name.
 */
static u8 BattleGfxWorstCondition(States states)
{
    for (u8 number = 0; number < NO_CONDITION; number++) {
        u8 bit = (u8)(number / 8 * 8 + 7 - number % 8);

        if ((states >> bit & 1) != 0) {
            return number;
        }
    }
    return NO_CONDITION;
}

/*
 * @routine C1:45C0 BattleGfxDrawConditions
 * @routine C1:45B0 BattleGfxRecordOfLine
 * WHAT IT DOES: Draws the states of the members on the four lines of the party window, one name each.
 */
void BattleGfxDrawConditions(void)
{
    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        TextPen pen = LINE_OF(drawn_conditions, line);
        u8 member = party_window_order[line];
        u8 condition = member == NOBODY ? NO_CONDITION : BattleGfxWorstCondition(member_figures[member].states);

        BattleGfxTextLetters(&pen, state_names[condition], STATE_NAME_LETTERS);
        BattleGfxTextBlanks(&pen, (u8)(COUNT(drawn_conditions[0]) - STATE_NAME_LETTERS));
    }
}

static void draw_command_name(TextPen *pen, const MemberCommand *command)
{
    bool is_kefkas_fight = command->command == COMMAND_FIGHT
        && member_looks[open_menu_member].character == CHARACTER_KEFKA;

    pen->palette = command->barred ? TEXT_GREY : TEXT_WHITE;
    if (command->command == COMMAND_HEALTH && BattleHisWord() != NOTHING) {
        BattleGfxTextLetters(pen, attack_names[BattleHisWord() - FIRST_OTHER_ATTACK], COMMAND_NAME_LETTERS);
    } else if (command->command == COMMAND_SHOCK && BattleWithGoddess()) {
        BattleGfxTextCommandName(pen, NAME_DRAW);
    } else {
        BattleGfxTextCommandName(pen, is_kefkas_fight ? NAME_KEFKAS_FIGHT : BattleCommandNameOf(command->command));
    }
    pen->palette = TEXT_WHITE;
}

static void draw_attack_name(TextPen *pen, const MemberCommand *attack)
{
    const u8 *own = BattleNameOfAttack(attack->command);

    pen->palette = attack->barred ? TEXT_GREY : TEXT_WHITE;
    if (own != NULL) {
        BattleGfxTextLetters(pen, own, ATTACK_NAME_LETTERS);
    } else {
        BattleGfxTextAttackName(pen, attack->command);
    }
    pen->palette = TEXT_WHITE;
}

void BattleGfxDrawCommandNames(CommandsShape shape, const MemberCommand commands[MENU_COMMANDS], Cell *map)
{
    const int FIRST_COLUMN = VER(2, 3);
    const int BESIDE_ATTACK = VER(1, 2);
    TextPen pens[WINDOW_TEXT_LINES];

    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        pens[line] = pen_at_line(map + FIRST_COLUMN, WINDOW_CELLS, line);
    }
    switch (shape) {
    case COMMANDS_LISTED:
        for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
            BattleGfxTextBlanks(&pens[line], 2);
            draw_command_name(&pens[line], &commands[line]);
            BattleGfxTextBlanks(&pens[line], 1);
        }
        break;
    case COMMANDS_CROSS:
        BattleGfxTextBlanks(&pens[0], 6);
        draw_command_name(&pens[0], &commands[0]);
        BattleGfxTextBlanks(&pens[0], 5);
        BattleGfxTextBlanks(&pens[1], 2);
        draw_command_name(&pens[1], &commands[1]);
        BattleGfxTextBlanks(&pens[1], 2);
        draw_command_name(&pens[1], &commands[2]);
        BattleGfxTextBlanks(&pens[1], 1);
        BattleGfxTextBlanks(&pens[2], 6);
        draw_command_name(&pens[2], &commands[3]);
        BattleGfxTextBlanks(&pens[2], 5);
        BattleGfxTextBlanks(&pens[3], VER(19, 17));
        break;
    case COMMANDS_CONTROLLED:
        for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
            BattleGfxTextBlanks(&pens[line], BESIDE_ATTACK);
            draw_attack_name(&pens[line], &commands[line]);
            BattleGfxTextBlanks(&pens[line], BESIDE_ATTACK);
        }
        break;
    }
}

void BattleGfxDrawHandsHeading(Cell *map)
{
    TextPen pen = pen_at_line(map, WINDOW_CELLS, 0);

    BattleGfxTextLetters(&pen, hands_heading, HANDS_HEADING_LETTERS);
}

void BattleGfxClearNameRows(Cell *at)
{
    enum { NAME_CELLS = 18 };

    for (u8 line = 0; line < WINDOW_TEXT_LINES; line++) {
        TextPen pen = pen_at_line(at, WINDOW_CELLS, line);

        BattleGfxTextBlanks(&pen, NAME_CELLS);
    }
}
