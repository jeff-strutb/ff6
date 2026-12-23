/* advance.c: what is written otherwise in the Game Boy Advance version's cartridges than in the original's: texts, and
 * the dots of pictures.
 *
 * There are two stores of texts in each language: of the dialogue, with the names shown in it, and of the menus. A
 * letter is a number of the font in up to three bytes, and the fonts have their letters in no order; the Japanese
 * dialogue is there twice, with and without kanji, and here it is the one without, as in the original. */
#include <string.h>

#include "bonus_parts.h"

#define FONT 0x800              /* letters in a font at most */
#define LEFT_OUT 1              /* what stands for nothing here; 0: a letter that is not used */
#define FIRST_PICTURE ver(0xA2, 0x16D)
#define PICTURES 20

/* Where each store is, by language. */
static const uint32_t STORES[2][2] = { { 0x174454, 0x1654F8 }, { 0x17E518, 0x1727FC } };

/* A row of letters by their numbers in the font, from the first one's on. */
typedef struct Row {
    int first;
    const char *letters;
} Row;

/* English: the first text of both stores has the letters in order; the others by their numbers. */
static const char ENGLISH_ROW[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
static const Row ENGLISH_DIALOGUE[] = {
    { 0x00, " " }, { 0x0A, "." }, { 0x16, "!" }, { 0x18, "'" }, { 0x19, ":" }, { 0x1E, "," }, { 0x20, "?" },
    { 0x34, "-" }, { 0x39, "”" }, { 0x3C, "()" }, { 0x25F, "“" }, { 0, NULL }
};
static const Row ENGLISH_MENUS[] = {
    { 0x00, " " }, { 0x11, "." }, { 0x2B, "'" }, { 0x2F, "?" }, { 0x33, "-" }, { 0x36, ":," }, { 0x42, "/" },
    { 0, NULL }
};
static const Row JAPANESE_DIALOGUE[] = {
    { 0x00, " " },
    { 0x02, "いの。‥か「」なたしう!てんにっはことあるまがーをく、だられでもきおすン?りちよじさえそわルけつスやせどラゃフみ" },
    { 0x3A, "ドょイッろカめトリば0アクマガレねげゅタシぞロケひへオほナウバむィダごジず『』ぐェふ" },
    { 0x65, "1ぜチざムテぶボグブデ" }, { 0x73, "びパサ『』ギゴ" }, { 0x7B, "コプメぬ" }, { 0x81, "ヒ" },
    { 0x84, "ホャぎモ" }, { 0x8E, "ビエ" }, { 0x91, "ゆ" }, { 0x93, "ベ" }, { 0x95, "ョ" }, { 0x97, "べポュ" },
    { 0x9B, "ぼ" }, { 0x9D, "ズゾ" }, { 0xA0, "ァハ" }, { 0xA3, "2キニ" }, { 0xA7, "5ミ3" }, { 0xAC, "ザ" },
    { 0xB0, "セ" }, { 0xB3, "ピ" }, { 0xBC, "づ" }, { 0xC2, "ヤ" }, { 0xC6, "ワ" }, { 0xC8, "ツ" }, { 0xCA, "ネゲ" },
    { 0xE8, "4" }, { 0xEE, "ヌ" }, { 0xF4, "ォ" }, { 0x117, "ヴ" }, { 0x13C, "ヘ" }, { 0x17D, "ぽ" }, { 0x199, "ぴ" },
    { 0x2E2, "1" }, { 0x308, "03" }, { 0, NULL }
};
static const Row JAPANESE_MENUS[] = {
    { 0x01, " ういのーんかきンたるくしをまルすてとこス" }, { 0x17, "つ" }, { 0x19, "り" }, { 0x1A, "イょドじラ" },
    { 0x20, "なアせ" }, { 0x24, "ッ「」がリにクちフらト" }, { 0x30, "でれ" }, { 0x33, "レど" },
    { 0x36, "けはさロゅマみげダや" }, { 0x40, "ふタウサっジだブ" }, { 0x4B, "あィお" }, { 0x4F, "シほ" },
    { 0x52, "グもプ" }, { 0x56, "ェ" }, { 0x58, "ナわぶガぜよひムバめコテPベカえデむ" }, { 0x6B, "び" },
    { 0x6D, "オそ" }, { 0x70, "1ボメばモ?エH" }, { 0x7A, "ビ" }, { 0x7C, "ゃろ" }, { 0x80, "ゾへゆぼざニ" },
    { 0x87, "ゴュパ" }, { 0x8C, "セャぎずぐズミチぞ" }, { 0x99, "ザケョァソね" }, { 0x9F, "ツ" }, { 0xA8, "ポ" },
    { 0xAD, "ご" }, { 0xB1, "ハ" }, { 0xB4, "ヴ" }, { 0xBB, "/" }, { 0xC1, "ギワ" }, { 0xD1, "ヌ" }, { 0xD5, "8" },
    { 0xD9, "づ" }, { 0xE5, "ぽ" }, { 0xEB, "ぴ" }, { 0, NULL }
};
static const Row *const ROWS[2][2] = {
    { ENGLISH_DIALOGUE, ENGLISH_MENUS }, { JAPANESE_DIALOGUE, JAPANESE_MENUS }
};

/* What stands for more than a letter, or for nothing. */
typedef struct Mark {
    int code, letter;
} Mark;

static const Mark MARKS[2][2][13] = {
    { { { 0x0E, LEFT_OUT }, { 0x10E, LINE }, { 0x10F, LEFT_OUT }, { 0x135, PAUSE }, { 0x136, WAIT }, { 0x138, PAGE },
        { 0x139, ANSWER }, { 0x140, CENTRED }, { 0x142, LEFT_OUT } },
      { { 0x04, LEFT_OUT }, { 0x9D, LINE } } },
    { { { 0x01, LEFT_OUT }, { 0x5E4, LINE }, { 0x5E5, LEFT_OUT }, { 0x60C, WAIT }, { 0x60E, PAGE }, { 0x60F, ANSWER },
        { 0x616, CENTRED }, { 0x615, LEFT_OUT }, { 0x618, LEFT_OUT } },
      { { 0x00, LEFT_OUT }, { 0x168, LINE } } }
};

/* The button's name. */
static const char SELECT_ENGLISH[] = "Select";
static const uint16_t SELECT_JAPANESE[] = { 0x1C0, 0x172, 0x243, 0x172, 0x210, 0x173 };

static uint16_t s_letters[2][FONT];     /* by store: the letters by their numbers */

int next_letter(const char **text)
{
    const unsigned char *at = (const unsigned char *)*text;
    int more = at[0] < 0x80 ? 0 : at[0] < 0xE0 ? 1 : 2;
    int letter = more == 0 ? at[0] : at[0] & (more == 1 ? 0x1F : 0x0F);
    for (int n = 1; n <= more; n++) {
        letter = letter << 6 | (at[n] & 0x3F);
    }
    *text += more + 1;
    return letter;
}

void add_letter(Text *text, int letter)
{
    if (text->count == MOST_LETTERS) {
        fail("a text is too long");
    }
    text->letters[text->count++] = (uint16_t)letter;
}

/* The numbers of a text's letters: seven bits in a byte, or eleven or sixteen in two or three. The store's head says
 * how many texts there are and how often each is there; a text ends where the next one in the store begins. */
static Text text_codes(Store store, uint32_t number)
{
    uint32_t place = STORES[g_japanese][store], versions = rom8(place + 8), count = rom24(place + 9) * versions;
    uint32_t start = rom32(place + 16 + number * versions * 4), end = rom32(place + 12);
    for (uint32_t n = 0; n < count; n++) {
        uint32_t other = rom32(place + 16 + n * 4);
        end = other > start && other < end ? other : end;
    }
    const uint8_t *data = rom_at(place + start, end - start);
    Text codes = { 0 };
    for (size_t at = 0; at < end - start; ) {
        int lead = data[at], more = lead < 0x80 ? 0 : lead < 0xE0 ? 1 : 2;
        int code = more == 0 ? lead : lead & (more == 1 ? 0x1F : 0x0F);
        if (at + (size_t)more >= end - start) {
            fail("a text breaks off");
        }
        for (int n = 1; n <= more; n++) {
            code = code << 6 | (data[at + (size_t)n] & 0x3F);
        }
        add_letter(&codes, code);
        at += (size_t)more + 1;
    }
    return codes;
}

static void read_letters(Store store)
{
    uint16_t *letters = s_letters[store];
    memset(letters, 0, sizeof s_letters[store]);
    if (!g_japanese) {
        Text row = text_codes(store, 0);
        for (size_t n = 0; n < row.count && ENGLISH_ROW[n]; n++) {
            letters[row.letters[n] % FONT] = (uint8_t)ENGLISH_ROW[n];
        }
    }
    for (const Row *row = ROWS[g_japanese][store]; row->letters; row++) {
        const char *at = row->letters;
        for (int code = row->first; *at; code++) {
            letters[code] = (uint16_t)next_letter(&at);
        }
    }
    for (uint32_t n = 0; store == MENUS && n < PICTURES; n++) {
        letters[FIRST_PICTURE + n] = KIND;
    }
    for (const Mark *mark = MARKS[g_japanese][store]; mark->letter; mark++) {
        letters[mark->code] = (uint16_t)mark->letter;
    }
}

void advance_letters(void)
{
    read_letters(DIALOGUE);
    read_letters(MENUS);
}

/* Whether the button's name is there: a Japanese text is looked at before its letters are taken, an English one
 * after. */
static bool is_select(const Text *text, size_t at)
{
    size_t size = g_japanese ? COUNT(SELECT_JAPANESE) : sizeof SELECT_ENGLISH - 1;
    for (size_t n = 0; n < size; n++) {
        int letter = g_japanese ? SELECT_JAPANESE[n] : SELECT_ENGLISH[n];
        if (at + n >= text->count || text->letters[at + n] != letter) {
            return false;
        }
    }
    return true;
}

Text advance_text(Store store, uint32_t number)
{
    Text codes = text_codes(store, number), text = { 0 }, out = { 0 };
    for (size_t at = 0; at < codes.count; at++) {
        if (g_japanese && is_select(&codes, at)) {
            add_letter(&text, SELECT);
            at += COUNT(SELECT_JAPANESE) - 1;
            continue;
        }
        int code = codes.letters[at], letter = code < FONT ? s_letters[store][code] : 0;
        if (!letter) {
            fail("text %u has the unknown letter %X", (unsigned)number, (unsigned)code);
        }
        if (letter != LEFT_OUT) {
            add_letter(&text, letter);
        }
    }
    if (g_japanese) {
        return text;
    }
    for (size_t at = 0; at < text.count; at++) {
        bool select = is_select(&text, at);
        add_letter(&out, select ? SELECT : text.letters[at]);
        at += select ? sizeof SELECT_ENGLISH - 2 : 0;
    }
    return out;
}

int advance_picture(uint32_t number)
{
    return text_codes(MENUS, number).letters[0] - (int)FIRST_PICTURE;
}

void put_dots(Bytes *out, uint32_t place, size_t size)
{
    const uint8_t *data = rom_at(place, size);
    for (size_t n = 0; n < size; n++) {
        put8(out, data[n] & 0x0F);
        put8(out, data[n] >> 4);
    }
}
