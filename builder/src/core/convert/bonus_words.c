/* bonus_words.c: the bonus content's words, from the Game Boy Advance version's texts (advance.c) into this game's
 * letters and lines.
 *
 * The Japanese texts were made for lines of eighteen letters, as they are here, and names of eight. The English ones
 * are longer than this game has room for: in the dialogue the game breaks the lines itself, so there a line's end is
 * kept only where it was meant; the menus' texts and what is said in a battle are broken here; and the names that are
 * too long are shortened as the original's are. */
#include <string.h>

#include "bonus_parts.h"

/* The letters by their codes in the dialogue, from a first one on. */
typedef struct Row {
    int first;
    const char *letters;
} Row;

static const Row ENGLISH[] = {
    { 0x20, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/:”'-.,…;#+()%~" }, { 0x73, "“" },
    { 0x7F, " " }, { 0, NULL }
};
static const Row JAPANESE[] = {
    { 0x20, "バばビびブぶベべボぼガがギぎグぐゲげゴごザざジじズずゼぜゾぞダだヂぢヅづデでドどヴ" },
    { 0x49, "パぱピぴプぷペぺポぽ" }, { 0x53, "0123456789" },
    { 0x60, "ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタた" },
    { 0x80, "チちツつテてトとウうアあイいエえオおナなニにヌぬネねノのマまミみ" },
    { 0xA0, "ムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃ" },
    { 0xC0, "ュゅョょァーィ‥ゥ!ェ?ォ、/:「」。+" }, { 0xD5, "『』" }, { 0xFF, " " }, { 0, NULL }
};
/* The Latin letters of the Japanese fonts, on a page of their own. */
static const struct { char letter; uint8_t code; } PAGED[] = { { 'Y', 0x53 }, { 'H', 0x57 }, { 'P', 0x59 } };

/* codes of the dialogue, and the last one of what is said in a battle: it waits for the reader */
enum { NEW_LINE = 0x01, SECOND = 0x10, NEW_PAGE = 0x13, BLANKS = 0x14, CHOICE = 0x15, OTHER_PAGE = 0x1E, READ = 0x05 };

/* In English the menus' and the battles' letters stand further on than the dialogue's, and the blank inside a name is
 * another than in a text. */
enum { MENU_LETTERS = 0x60, BLANK = 0xFF, NAME_BLANK = 0xFE };

enum {
    LINES = 4,                          /* of a page */
    LINE_LETTERS = 18, LINE_DOTS = 220,
    MEANT = 34,                         /* a line that the next word would still have fitted into, by letters */
    MENU_LINE_LETTERS = 32, MENU_LINES = 2, SAID_LETTERS = 30
};

/* English names that are too long without their blanks too, and two texts. */
static const struct { const char *text, *shorter; } SHORTENED[] = {
    { "Zwill Crossblade", "ZwillXblade" }, { "Gravija", "Gravja" }, { "Leviathan", "Leviathn" },
    { "Gilgamesh", "Gilgamsh" }, { "1000 Needles", "1000Needls" }, { "10,000 Needles?", "10000Ndls?" },
    { "Dark Messenger", "DarkMssngr" }, { "Armodullahan", "Armdullahn" }, { "Crystal Dragon", "CrystlDrgn" },
    { "Shield Dragon", "ShieldDrgn" }, { "Dragon Aevis", "DrgnAevis" }, { "Great Dragon", "GreatDrgn" },
    { "Magic Dragon", "MagicDrgn" }, { "Flan Princess", "FlanPrncss" }, { "Malboro Menace", "MlbrMenace" },
    { "Dark Behemoth", "DrkBehemth" }, { "Omega Weapon", "OmegaWeapn" }, { "Skull Dragon", "SkullDrgn" },
    { "Storm Dragon", "StormDrgn" }, { "Earth Dragon", "EarthDrgn" }, { "Kaiser Dragon", "KaiserDrgn" },
    { "Sharpened Claw", "SharpClaw" }, { "Needle Breath", "NeedleBrth" }, { "Jarring Blow", "JarringBlw" },
    { "Mystery Waltz", "MystrWaltz" }, { "Megaton Punch", "MegatnPnch" }, { "Megaton Smash", "MegatnSmsh" },
    { "Heavenly Wrath", "HeavnWrath" },
    { "Ceremonial crown awarded for overcoming the challenges of the Soul Shrine.",
      "Crown awarded for overcoming the Soul Shrine's challenges." },
    { "Increases the damage dealt by each ally's next physical attack.",
      "Increases the damage of each ally's next physical attack." }
};

/* ---- letters ---- */

static int code_of(int letter)
{
    for (const Row *row = g_japanese ? JAPANESE : ENGLISH; row->letters; row++) {
        const char *at = row->letters;
        for (int code = row->first; *at; code++) {
            if (next_letter(&at) == letter) {
                return code;
            }
        }
    }
    fail("there is no such letter: %X", (unsigned)letter);
}

static void put_letter(Bytes *out, int letter)
{
    for (size_t n = 0; g_japanese && n < COUNT(PAGED); n++) {
        if (PAGED[n].letter == letter) {
            put8(out, OTHER_PAGE);
            put8(out, PAGED[n].code);
            return;
        }
    }
    put8(out, code_of(letter));
}

/* One of the menus and the battles. */
static void put_menu_letter(Bytes *out, int letter, int blank)
{
    if (g_japanese) {
        put_letter(out, letter);
    } else {
        put8(out, letter == ' ' ? blank : code_of(letter) + MENU_LETTERS);
    }
}

static bool is_letter(int letter)
{
    return (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z');
}

static bool is_mark(const Text *text, size_t at, int mark)
{
    return at < text->count && text->letters[at] == mark;
}

static void add_string(Text *text, const char *string)
{
    while (*string) {
        add_letter(text, next_letter(&string));
    }
}

static bool text_is(const Text *text, const char *string)
{
    size_t n = 0;
    for (; *string; n++) {
        if (n == text->count || text->letters[n] != next_letter(&string)) {
            return false;
        }
    }
    return n == text->count;
}

static Text shortened(const Text *text)
{
    for (size_t n = 0; n < COUNT(SHORTENED); n++) {
        if (text_is(text, SHORTENED[n].text)) {
            Text out = { 0 };
            add_string(&out, SHORTENED[n].shorter);
            return out;
        }
    }
    return *text;
}

/* The marks that this game has a letter of its own for; and a quotation's first where there are only last ones. */
static Text one_letter_marks(const Text *text)
{
    enum { ELLIPSIS = 0x2026, QUOTE_BEGINS = 0x201C, QUOTE_ENDS = 0x201D };
    Text out = { 0 };
    for (size_t at = 0; at < text->count; at++) {
        int letter = text->letters[at], before = out.count ? out.letters[out.count - 1] : ' ';
        if (letter == '.' && is_mark(text, at + 1, '.') && is_mark(text, at + 2, '.')) {
            letter = ELLIPSIS;
            at += 2;
        } else if (letter == QUOTE_ENDS && (before == ' ' || before == LINE || before == PAGE || before == CENTRED)) {
            letter = QUOTE_BEGINS;
        }
        add_letter(&out, letter);
    }
    return out;
}

/* ---- the dialogue ---- */

/* Where a line that begins at `at` ends. */
static size_t line_end(const Text *text, size_t at)
{
    while (at < text->count && text->letters[at] != LINE && text->letters[at] != PAGE) {
        at++;
    }
    return at;
}

/* Takes out the ends of lines that only came from the lines' length. */
static void join_lines(Text *text)
{
    size_t start = 0, end;
    while ((end = line_end(text, start)) < text->count) {
        size_t next = end + 1, next_end = line_end(text, next), word = next;
        while (word < next_end && text->letters[word] != ' ') {
            word++;
        }
        bool meant = start == end || next == next_end || is_mark(text, start, ANSWER) || is_mark(text, start, CENTRED)
            || is_mark(text, next, ANSWER) || is_mark(text, next, CENTRED) || end - start + 1 + word - next <= MEANT;
        if (text->letters[end] == LINE && !meant) {
            text->letters[end] = ' ';
        }
        start = next;
    }
}

/* How many blanks go before a line that is centred; none if it is as long as a line or longer. */
static int blanks_before(const Text *text, size_t at, size_t end, const uint8_t *widths)
{
    int room = LINE_LETTERS - (int)(end - at), blank = 1;
    if (!g_japanese) {
        room = LINE_DOTS;
        blank = widths[code_of(' ')];
        for (; at < end; at++) {
            room -= widths[code_of(text->letters[at])];
        }
    }
    return room > 0 ? room / 2 / blank : 0;
}

static bool has_answer(const Text *text, size_t at, size_t end)
{
    while (at < end && text->letters[at] != ANSWER) {
        at++;
    }
    return at < end;
}

static void put_line(Bytes *out, const Text *text, size_t at, size_t end, const uint8_t *widths)
{
    if (at < end && is_mark(text, at, CENTRED)) {
        int blanks = blanks_before(text, ++at, end, widths);
        if (blanks) {
            put8(out, BLANKS);
            put8(out, blanks);
        }
    }
    while (has_answer(text, at, end) && text->letters[at] == ' ') {
        at++;
    }
    for (; at < end; at++) {
        int letter = text->letters[at];
        if (letter == ANSWER || letter == PAUSE) {
            put8(out, letter == ANSWER ? CHOICE : SECOND);
        } else {
            put_letter(out, letter);
        }
    }
}

/* A page with too many lines is made two: the question and its answers are one of their own. */
static size_t lines_before_question(const Text *text, size_t at)
{
    size_t lines = 0, question = 0;
    for (;; at++) {
        size_t end = line_end(text, at);
        if (!question && has_answer(text, at, end)) {
            question = lines - 1;
        }
        lines++;
        at = end;
        if (!is_mark(text, end, LINE)) {
            return lines > LINES ? question : 0;
        }
    }
}

void put_dialogue(Bytes *out, Text there, const uint8_t *widths)
{
    Text text = { 0 };
    for (size_t at = 0; at < there.count; at++) {
        if (there.letters[at] == SELECT) {      /* what does here what that button does there */
            add_string(&text, g_japanese ? "『Y』" : "Y");
        } else {
            add_letter(&text, there.letters[at]);
        }
    }
    if (!g_japanese) {
        text = one_letter_marks(&text);
        join_lines(&text);
    }
    size_t line = 0, question = lines_before_question(&text, 0);
    for (size_t at = 0;; at++) {
        size_t end = line_end(&text, at);
        put_line(out, &text, at, end, widths);
        at = end;
        line++;
        if (at == text.count) {
            break;
        }
        bool page = text.letters[at] == PAGE;
        put8(out, page || line == question ? NEW_PAGE : NEW_LINE);
        if (page) {
            line = 0;
            question = lines_before_question(&text, at + 1);
        }
    }
    put8(out, 0);
}

void put_written(Bytes *out, const char *text)
{
    while (*text) {
        int letter = next_letter(&text);
        if (letter == LINE || letter == ANSWER) {
            put8(out, letter == LINE ? NEW_LINE : CHOICE);
        } else {
            put_letter(out, letter);
        }
    }
    put8(out, 0);
}

/* ---- the menus and the battles ---- */

/* Puts a stretch of a text behind another in lines of whole words, with `between` at their ends. Gives how many. */
static int add_broken(Text *out, const Text *text, size_t at, size_t end, size_t longest, const char *between)
{
    size_t length = 0;
    int lines = 1;
    while (at < end) {
        size_t word = at;
        while (word < end && text->letters[word] != ' ') {
            word++;
        }
        if (word > at) {
            if (length && length + 1 + word - at > longest) {
                add_string(out, between);
                length = 0;
                lines++;
            } else if (length) {
                add_letter(out, ' ');
                length++;
            }
            length += word - at;
            while (at < word) {
                add_letter(out, text->letters[at++]);
            }
        }
        at++;
    }
    return lines;
}

/* A text without the blanks at the ends of its lines, which may become ends of words. */
static Text trimmed(const Text *text, int between)
{
    Text out = { 0 };
    for (size_t at = 0; at <= text->count; at++) {
        if (at == text->count || text->letters[at] == LINE) {
            while (is_mark(&out, out.count - 1, ' ')) {
                out.count--;
            }
        }
        if (at < text->count) {
            add_letter(&out, text->letters[at] == LINE ? between : text->letters[at]);
        }
    }
    return out;
}

void put_menu_text(Bytes *out, const Text *there)
{
    Text text = trimmed(there, g_japanese ? LINE : ' ');
    int lines = 1;
    if (g_japanese) {
        for (size_t at = 0; at < text.count; at++) {
            lines += text.letters[at] == LINE;
        }
    } else {
        Text whole = shortened(&text);
        whole = one_letter_marks(&whole);
        text.count = 0;
        lines = add_broken(&text, &whole, 0, whole.count, MENU_LINE_LETTERS, "\n");
    }
    if (lines > MENU_LINES) {
        fail("a text of the menus has too many lines");
    }
    for (size_t at = 0; at < text.count; at++) {
        if (text.letters[at] == LINE) {
            put8(out, NEW_LINE);
        } else {
            put_menu_letter(out, text.letters[at], BLANK);
        }
    }
    put8(out, 0);
}

/* Each line waits for the reader, but for a last one that did not there either. */
void put_said(Bytes *out, Text text)
{
    if (!g_japanese) {
        Text there = one_letter_marks(&text), whole = { 0 };
        for (size_t at = 0; at < there.count; at++) {       /* a sentence that goes on */
            bool goes_on = is_mark(&there, at, WAIT) && is_mark(&there, at + 1, LINE) && at > 0
                && is_letter(there.letters[at - 1]);
            add_letter(&whole, goes_on ? ' ' : there.letters[at]);
            at += goes_on;
        }
        text.count = 0;
        for (size_t at = 0;; at++) {
            size_t end = line_end(&whole, at), last = end;
            while (last > at && whole.letters[last - 1] == WAIT) {
                last--;
            }
            add_broken(&text, &whole, at, last, SAID_LETTERS, "\r\n");
            if (last < end) {
                add_letter(&text, WAIT);
            }
            at = end;
            if (at == whole.count) {
                break;
            }
            add_letter(&text, LINE);
        }
    }
    for (size_t at = 0; at < text.count; at++) {
        int letter = text.letters[at];
        if (letter == WAIT || letter == LINE) {
            put8(out, letter == WAIT ? READ : NEW_LINE);
        } else {
            put_menu_letter(out, letter, BLANK);
        }
    }
    put8(out, 0);
}

void put_name(Bytes *out, Text there, size_t letters)
{
    Text name = { 0 };
    for (size_t at = is_mark(&there, 0, KIND); at < there.count; at++) {
        add_letter(&name, there.letters[at]);
    }
    name = trimmed(&name, LINE);
    if (!g_japanese && name.count > letters) {
        Text shorter = shortened(&name);
        if (shorter.count == name.count) {
            shorter.count = 0;
            for (size_t at = 0; at < name.count; at++) {
                if (name.letters[at] != ' ') {
                    add_letter(&shorter, name.letters[at]);
                }
            }
        }
        name = shorter;
    }
    size_t start = out->size;
    for (size_t at = 0; at < name.count; at++) {
        put_menu_letter(out, name.letters[at], NAME_BLANK);
    }
    if (out->size - start > letters) {
        fail("a name is too long");
    }
    while (out->size - start < letters) {
        put8(out, BLANK);
    }
}

void put_item_name(Bytes *out, uint32_t number, size_t letters)
{
    put8(out, (int)ver(0xD7, 0xE2) + advance_picture(number));
    put_name(out, advance_text(MENUS, number), letters);
}

void put_spell_name(Bytes *out, uint32_t number, size_t letters)
{
    enum { FIRST_KIND = 17 };           /* of the three kinds of spells among the pictures there */
    static const uint8_t KINDS[2][3] = { { 0xE8, 0xE9, 0xEA }, { 0xF7, 0xF5, 0xF6 } };
    int kind = advance_picture(number) - FIRST_KIND;
    if (kind < 0 || kind > 2) {
        fail("a spell of an unknown kind");
    }
    put8(out, KINDS[g_japanese][kind]);
    put_name(out, advance_text(MENUS, number), letters);
}
