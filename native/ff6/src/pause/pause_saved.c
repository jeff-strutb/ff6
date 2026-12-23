/* pause_saved.c: the quick save as the menu shows a saved game that it asks about (pause_saved.h). */
#include <string.h>

#include "data/menu_gear_tables.h"
#include "data/menu_party_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"
#include "pause/pause_saved.h"
#include "system/language.h"

/* ---- places and texts ---- */

/* The line of dots of a row of letters. The menu has layer 1 two dots up, and draws the rows of its question, on layer
   3, closer together (MenuSaveAskScrollRows). */
static int row_line(unsigned layer, int row)
{
    enum { QUESTION_FIRST = 3, QUESTION_END = 8, CLOSER = 2 };

    if (layer == LAYER_1) {
        return row * LETTER_DOTS - 2;
    }
    if (row >= QUESTION_FIRST && row < QUESTION_END) {
        return row * LETTER_DOTS - (row - QUESTION_FIRST) * CLOSER;
    }
    return row * LETTER_DOTS;
}

/* A text of a set at its own place. A tall one has its letters in the second of its rows. */
static void put_text(ArtScreen *screen, const MenuTexts *set, unsigned n, u8 colour)
{
    const PlacedText *text = &set->texts[n];

    art_letters(screen, text->x * LETTER_DOTS, row_line(text->layer, text->y + text->tall), &set->letters[text->first],
                text->tall, colour);
}

static void put_texts(ArtScreen *screen, const MenuTexts *set, unsigned first, unsigned count, u8 colour)
{
    for (unsigned n = first; n < first + count; n++) {
        put_text(screen, set, n, colour);
    }
}

static void put_number(ArtScreen *screen, MenuPlace place, u32 value, u8 digits, bool zeros, u8 colour)
{
    enum { MOST_DIGITS = 8 };
    u8 letters[MOST_DIGITS + 1] = { 0 };

    MenuNumberLetters(letters, value, digits, zeros);
    art_letters(screen, place.x * LETTER_DOTS, row_line(place.layer, place.y), letters, false, colour);
}

/* ---- the party ---- */

enum { PANEL_DOWN = 48, PANEL_ROWS = 6 };       /* from one member to the next */

/* The signs of what ails him; false if nothing does. */
static bool put_ailments(ArtScreen *screen, const Character *who, unsigned place)
{
    enum { STONE = 0x40, IMP = 0x20, VANISHED = 0x10, POISON = 0x04, ZOMBIE = 0x02, DARK = 0x01, FLOATS = 0x80 };
    enum { SIGNS_X = 0x78, SIGNS_Y = 22, DOTS_APART = 10 };
    const bool ails[] = {
        (who->states_more & FLOATS) != 0, (who->states & STONE) != 0, (who->states & IMP) != 0,
        (who->states & VANISHED) != 0, (who->states & POISON) != 0, (who->states & ZOMBIE) != 0,
        (who->states & DARK) != 0
    };
    int x = SIGNS_X;

    for (unsigned sign = 0; sign < COUNT(ails); sign++) {
        if (ails[sign]) {
            art_ailment(screen, x, SIGNS_Y + (int)place * PANEL_DOWN, sign);
            x += DOTS_APART;
        }
    }
    return x != SIGNS_X;
}

/* The word behind his name: that he has fallen, else in Japanese his calling if nothing ails him. */
static void put_state(ArtScreen *screen, const Character *who, unsigned place, int line)
{
    enum { WORD_X = 15 * LETTER_DOTS };

    if (who->states & MEMBER_FALLEN) {
        art_letters(screen, WORD_X, line, text_fallen, true, LETTERS_1_GREY);
    } else if (!put_ailments(screen, who, place) && JP) {
        u8 title[TITLE_LETTERS + 1] = { 0 };

        memcpy(title, character_titles[who->number], TITLE_LETTERS);
        art_letters(screen, WORD_X, line, title, true, LETTERS_WHITE);
    }
}

static u16 points_most(u16 most, u16 limit)
{
    return most > limit ? limit : most;
}

/* His level, hit points, and magic points if he has any use for them, with their names. */
static void put_vitals(ArtScreen *screen, const Game *saved, const Character *who, unsigned place, u8 colour)
{
    enum { LABELS = 3, STROKES = 2, DIGITS = 4 };
    const VitalsPlaces *places = &menu_gear_vitals[VITALS_PANELS + place];
    u16 hp_most = MenuLimitHitPoints(MenuAddBoost(who->hp_most, who->hp_bonus));
    u16 mp_most = MenuLimitMagicPoints(MenuAddBoost(who->mp_most, who->mp_bonus));
    unsigned shown = menu_has_magic(saved, who) ? 0 : 1;        /* the last of each is for magic */

    put_texts(screen, &menu_gear_texts, GEAR_TEXT_PANEL_LABELS + place * LABELS, LABELS - shown, LETTERS_1_BLUE);
    put_texts(screen, &menu_gear_texts, GEAR_TEXT_PANEL_STROKES + place * STROKES, STROKES - shown, colour);
    put_number(screen, places->level, who->level, 2, false, colour);
    put_number(screen, places->hp, points_most(who->hp, hp_most), DIGITS, false, colour);
    put_number(screen, places->hp_most, hp_most, DIGITS, false, colour);
    if (shown == 0) {
        put_number(screen, places->mp, points_most(who->mp, mp_most), DIGITS, false, colour);
        put_number(screen, places->mp_most, mp_most, DIGITS, false, colour);
    }
}

/* A member's panel, as MenuPanel draws it. */
static void put_member(ArtScreen *screen, const Game *saved, unsigned number)
{
    enum { NAME_X = 8 * LETTER_DOTS, NAME_ROW = 3, FRONT_X = 14, BACK_X = 26, PORTRAIT_Y = 22 };
    const Character *who = &saved->characters[number];
    const CharacterPlace *stands = &saved->places[number];
    unsigned place = stands->slot;
    int line = row_line(LAYER_1, NAME_ROW + (int)place * PANEL_ROWS);
    u8 colour = who->states & MEMBER_FALLEN ? LETTERS_1_GREY : LETTERS_WHITE;
    u8 name[NAME_LETTERS + 1] = { 0 };

    memcpy(name, who->name, NAME_LETTERS);
    art_portrait(screen, stands->back_row ? BACK_X : FRONT_X, PORTRAIT_Y + (int)place * PANEL_DOWN,
                 menu_portrait_of(who));
    art_letters(screen, NAME_X, line, name, true, colour);
    put_state(screen, who, place, line);
    put_vitals(screen, saved, who, place, colour);
}

static void put_party(ArtScreen *screen, const Game *saved)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        const CharacterPlace *stands = &saved->places[n];

        if (stands->present && stands->party == saved->party && stands->slot < MENU_MEMBERS) {
            put_member(screen, saved, n);
        }
    }
}

/* ---- beside it ---- */

/* Play time, steps and money. */
static void put_figures(ArtScreen *screen, const Game *saved)
{
    enum { DIGITS = 7 };
    u32 money = saved->money > MOST_MONEY ? MOST_MONEY : saved->money;

    put_text(screen, &party_texts, PARTY_TEXT_TIME, LETTERS_1_BLUE);
    put_text(screen, &party_texts, PARTY_TEXT_COLON, LETTERS_WHITE);
    put_number(screen, MENU_PLACE(LAYER_3, 25, 18), saved->hours, 2, false, LETTERS_WHITE);
    put_number(screen, MENU_PLACE(LAYER_3, 28, 18), saved->minutes, 2, true, LETTERS_WHITE);
    put_text(screen, &party_texts, PARTY_TEXT_STEPS, LETTERS_1_BLUE);
    put_number(screen, MENU_PLACE(LAYER_3, 23, 22), saved->steps, DIGITS, false, LETTERS_WHITE);
    put_text(screen, &party_texts, PARTY_TEXT_GP, LETTERS_1_BLUE);
    put_number(screen, MENU_PLACE(LAYER_3, 23, 25), money, DIGITS, false, LETTERS_WHITE);
}

/* The menu's own questions with their answers, or that the game is saved. */
static void put_question(ArtScreen *screen, PausePage page)
{
    enum { SAVE_TEXTS = 5, LOAD_TEXTS = 4, SAID_X = 23 * LETTER_DOTS };

    if (page == PAGE_SAVE) {
        put_texts(screen, &party_texts, PARTY_TEXT_ERASING_DATA, SAVE_TEXTS, LETTERS_WHITE);
    } else if (page == PAGE_LOAD) {
        put_texts(screen, &party_texts, PARTY_TEXT_THIS_DATA, LOAD_TEXTS, LETTERS_WHITE);
    } else {
        art_text(screen, SAID_X, row_line(LAYER_3, 3), VER("Saved.", "セーブ"), LETTERS_WHITE);
        art_text(screen, SAID_X, row_line(LAYER_3, 5), VER("", "しました"), LETTERS_WHITE);
    }
}

void saved_draw(ArtScreen *screen, const Game *saved, PausePage page)
{
    static const u8 boxes[] = { PARTY_BOX_MEMBERS, PARTY_BOX_QUESTION, PARTY_BOX_TIME, PARTY_BOX_STEPS };

    static Game shown;

    if (saved == NULL) {
        return;
    }
    shown = *saved;
    language_names_fit(&shown);
    art_look_of(&shown.settings);
    for (unsigned i = 0; i < COUNT(boxes); i++) {
        art_window(screen, &party_boxes[boxes[i]], 0);
    }
    put_party(screen, &shown);
    put_figures(screen, &shown);
    put_question(screen, page);
    art_look_of(NULL);
}
