/*
 * name_spelling.c: what is typed on a keyboard, as the letters of a name (menu_shops.h).
 *
 * In Japanese the kana are typed as they sound, in Latin letters: "ka" is one, "kya" are two, "tte" is a small
 * tsu and another. They are those of the page that is shown, so its name can be in hiragana or katakana. What does not
 * make a kana yet is kept until it does.
 */
#include <string.h>

#include "menu/menu_shops.h"

/* Places on a page of the table, ten to a row. */
enum {
    AT_A = 0, AT_KA = 10, AT_SA = 20, AT_TA = 30, AT_NA = 40, AT_HA = 50, AT_MA = 60, AT_YA = 70, AT_WA = 73, AT_N = 74,
    AT_RA = 80, AT_GA = 90, AT_ZA = 5, AT_DA = 15, AT_BA = 25, AT_PA = 35, AT_SMALL_TSU = 45, AT_SMALL_YA = 46,
    AT_WO = 49, AT_SMALL_A = 55, AT_LONG = 65, AT_VU = 66, AT_BANG = 67, AT_ASKS = 68, AT_DOTS = 69, AT_0 = 75,
    AT_5 = 85, AT_SLASH = 95, AT_OPENS = 96, AT_CLOSES = 97, AT_COLON = 98, AT_PLUS = 99
};
enum { VOWEL_A, VOWEL_I, VOWEL_U, VOWEL_E, VOWEL_O };
enum { SOUND_MOST = 3 };

static char sound[SOUND_MOST + 1];      /* the consonants that wait for their vowel */
static const u8 small_with_y[] = { AT_SMALL_YA, AT_SMALL_A + VOWEL_I, AT_SMALL_YA + 1, AT_SMALL_A + VOWEL_E,
                                   AT_SMALL_YA + 2 };

typedef struct Spelled { u8 *letters; unsigned count, page; } Spelled;

static void give(Spelled *to, unsigned place)
{
    to->letters[to->count++] = name_letters[to->page + place];
}

/* The consonants that have a row of five. */
static int row_of(char consonant)
{
    static const struct { char consonant; u8 row; } rows[] = {
        { 'k', AT_KA }, { 'c', AT_KA }, { 'q', AT_KA }, { 's', AT_SA }, { 't', AT_TA }, { 'n', AT_NA }, { 'h', AT_HA },
        { 'm', AT_MA }, { 'r', AT_RA }, { 'l', AT_RA }, { 'g', AT_GA }, { 'z', AT_ZA }, { 'd', AT_DA }, { 'b', AT_BA },
        { 'p', AT_PA }
    };

    for (unsigned i = 0; i < COUNT(rows); i++) {
        if (rows[i].consonant == consonant) {
            return rows[i].row;
        }
    }
    return -1;
}

/* A kana and a small one that gives it another vowel: ya, yu and yo, or the vowel alone. */
static void give_with_small(Spelled *to, unsigned place, unsigned vowel, bool y)
{
    give(to, place);
    give(to, y ? small_with_y[vowel] : AT_SMALL_A + vowel);
}

/* Those that have one vowel of their own, and any other through a small one. */
static void give_own(Spelled *to, unsigned place, unsigned own, unsigned vowel, bool y)
{
    if (vowel == own) {
        give(to, place);
    } else {
        give_with_small(to, place, vowel, y);
    }
}

static bool sounds(const char *consonants)
{
    return strcmp(sound, consonants) == 0;
}

static void give_semivowel(Spelled *to, unsigned vowel)
{
    static const u8 with_y[] = { AT_YA, AT_A + VOWEL_I, AT_YA + 1, 0, AT_YA + 2 };
    static const u8 with_w[] = { AT_WA, 0, AT_A + VOWEL_U, 0, AT_WO };
    bool y = sounds("y");
    u8 place = y ? with_y[vowel] : with_w[vowel];

    if (place != 0) {
        give(to, place);
    } else {
        give_with_small(to, AT_A + (y ? VOWEL_I : VOWEL_U), vowel, false);
    }
}

static void give_small(Spelled *to, unsigned vowel)
{
    if (sounds("xt") || sounds("xts")) {
        give(to, AT_SMALL_TSU);
    } else {
        give(to, sounds("xy") ? small_with_y[vowel] : AT_SMALL_A + vowel);
    }
}

/* The vowel has come. */
static void give_kana(Spelled *to, unsigned vowel)
{
    int row = row_of(sound[0]);

    if (sound[0] == '\0') {
        give(to, AT_A + vowel);
    } else if (sounds("y") || sounds("w")) {
        give_semivowel(to, vowel);
    } else if (sounds("sh")) {
        give_own(to, AT_SA + VOWEL_I, VOWEL_I, vowel, true);
    } else if (sounds("ch")) {
        give_own(to, AT_TA + VOWEL_I, VOWEL_I, vowel, true);
    } else if (sound[0] == 'j') {
        give_own(to, AT_ZA + VOWEL_I, VOWEL_I, vowel, true);
    } else if (sounds("ts")) {
        give_own(to, AT_TA + VOWEL_U, VOWEL_U, vowel, false);
    } else if (sounds("fy") || sounds("vy")) {
        give_with_small(to, sound[0] == 'f' ? AT_HA + VOWEL_U : AT_VU, vowel, true);
    } else if (sound[0] == 'f') {
        give_own(to, AT_HA + VOWEL_U, VOWEL_U, vowel, false);
    } else if (sound[0] == 'v') {
        give_own(to, AT_VU, VOWEL_U, vowel, false);
    } else if (sound[0] == 'x') {
        give_small(to, vowel);
    } else if (row >= 0 && sound[1] == 'h') {           /* "thi", "dhi": te and de with a small one */
        give_with_small(to, (unsigned)row + VOWEL_E, vowel, true);
    } else if (row >= 0 && sound[1] == 'y') {
        give_with_small(to, (unsigned)row + VOWEL_I, vowel, true);
    } else if (row >= 0) {
        give(to, (unsigned)row + vowel);
    }
    sound[0] = '\0';
}

/* An n that no vowel follows is a kana itself. */
static void end_sound(Spelled *to)
{
    if (sounds("n")) {
        give(to, AT_N);
    }
    sound[0] = '\0';
}

static void add_consonant(Spelled *to, char consonant)
{
    size_t length = strlen(sound);

    if (sounds("n") && consonant == 'n') {
        end_sound(to);
        return;
    }
    if (sounds("n") && consonant != 'y') {
        end_sound(to);
        length = 0;
    } else if (length == 1 && (sound[0] == consonant || (sound[0] == 't' && consonant == 'c'))) {
        give(to, AT_SMALL_TSU);
        length = 0;
    } else if (length == SOUND_MOST) {
        length = 0;
    }
    sound[length] = consonant;
    sound[length + 1] = '\0';
}

static int sign_place(char typed)
{
    static const struct { char typed; u8 place; } signs[] = {
        { '-', AT_LONG }, { '!', AT_BANG }, { '?', AT_ASKS }, { '.', AT_DOTS }, { '/', AT_SLASH }, { '[', AT_OPENS },
        { ']', AT_CLOSES }, { ':', AT_COLON }, { '+', AT_PLUS }
    };

    if (typed >= '0' && typed <= '4') {
        return AT_0 + (typed - '0');
    }
    if (typed >= '5' && typed <= '9') {
        return AT_5 + (typed - '5');
    }
    for (unsigned i = 0; i < COUNT(signs); i++) {
        if (signs[i].typed == typed) {
            return signs[i].place;
        }
    }
    return -1;
}

static unsigned spell_japanese(char typed, unsigned page, u8 letters[NAME_SPELLED_MOST])
{
    static const char vowels[] = "aiueo";
    Spelled to = { .letters = letters, .page = page };
    char small = typed >= 'A' && typed <= 'Z' ? (char)(typed - 'A' + 'a') : typed;
    const char *vowel = strchr(vowels, small);
    int sign = sign_place(typed);

    if (small == '\0') {
        end_sound(&to);
    } else if (vowel != NULL) {
        give_kana(&to, (unsigned)(vowel - vowels));
    } else if (small >= 'a' && small <= 'z') {
        add_consonant(&to, small);
    } else if (sign >= 0) {
        end_sound(&to);
        give(&to, (unsigned)sign);
    }
    return to.count;
}

static unsigned spell_english(char typed, u8 letters[NAME_SPELLED_MOST])
{
    enum { CAPITALS = 0x80, SMALL = 0x9A, FIGURES = 0xB4, SIGNS = 0xBE };
    static const char signs[] = "!?/:\"'-.";
    const char *sign = strchr(signs, typed);

    if (typed >= 'A' && typed <= 'Z') {
        letters[0] = (u8)(CAPITALS + (typed - 'A'));
    } else if (typed >= 'a' && typed <= 'z') {
        letters[0] = (u8)(SMALL + (typed - 'a'));
    } else if (typed >= '0' && typed <= '9') {
        letters[0] = (u8)(FIGURES + (typed - '0'));
    } else if (typed != '\0' && sign != NULL) {
        letters[0] = (u8)(SIGNS + (sign - signs));
    } else {
        return 0;
    }
    return 1;
}

unsigned MenuNameSpell(char typed, unsigned page, u8 letters[NAME_SPELLED_MOST])
{
    return JP ? spell_japanese(typed, page, letters) : spell_english(typed, letters);
}

bool MenuNameSpellDrop(void)
{
    bool waited = sound[0] != '\0';

    sound[0] = '\0';
    return waited;
}
