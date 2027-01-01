/* pause_guide.c: the guide's page: going about in it, and drawing it (pause_guide.h). */
#include <stdio.h>
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "pause/guide_facts.h"
#include "pause/pause_guide.h"
#include "pause/pause_words.h"
#include "system/language.h"
#include "system/settings.h"

static GuideSection section;
static GuideEntry entries[GUIDE_ENTRIES];
static unsigned count;
static unsigned chosen, first_shown;    /* among the entries; the list's upper row */
static unsigned page;                   /* of the answer */
static u8 answered[GUIDE_SECTIONS][GUIDE_IDS / 8];     /* a bit for each entry whose answer is shown */

/* ---- the answers that are shown, in a file ---- */

/* FILE_VERSION goes up when an entry's number (GuideEntry.id) comes to mean another entry, as when one is put between
   others in guide_texts.c. The answers are then hidden again. */
enum { FILE_VERSION = 1 };
typedef struct SavedAnswers {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u8 answered[GUIDE_SECTIONS][GUIDE_IDS / 8];
} SavedAnswers;

static const char answers_file[] = "guide.sav";

/* Once, before the guide is first shown. Without a whole file every answer is hidden. */
static void load_answers(void)
{
    static bool loaded;
    SavedAnswers file;

    if (loaded) {
        return;
    }
    loaded = true;
    if (nshvc_save_read(answers_file, &file, sizeof file) == (int)sizeof file && file.version == FILE_VERSION
        && file.size == sizeof file) {
        memcpy(answered, file.answered, sizeof answered);
    }
}

static void show_answer(bool shown)
{
    SavedAnswers file = { .version = FILE_VERSION, .size = sizeof file };

    bit_put(answered[section], entries[chosen].id, shown);
    memcpy(file.answered, answered, sizeof file.answered);
    nshvc_save_write(answers_file, &file, sizeof file);
}

/* ---- where everything is ---- */

/* The windows in tiles, but for how far down they are, which is in dots, as the rest. */
enum { TITLE_DOWN = 4, LIST_DOWN = 36, TEXT_DOWN = 132 };
static const MenuBox title_box = { 1, 0, 28, 2 }, list_box = { 1, 0, 28, 10 }, text_box = { 1, 0, 28, 9 };
enum {
    LEFT_X = 24, LETTERS = 26, RIGHT_X = LEFT_X + LETTERS * LETTER_DOTS, TITLE_Y = TITLE_DOWN + 12,
    ROWS = 6, ROW_DOWN = 13, ROWS_Y = LIST_DOWN + 11, ROW_ABOVE = 3,
    LINES = 5, LINE_DOWN = 12, TEXT_Y = TEXT_DOWN + 12, PROMPT_Y = TEXT_Y + LINES * LINE_DOWN, PROMPT_ABOVE = 4
};

/* ---- the text in lines ---- */

enum { LINES_MOST = 30, LINE_BYTES = LETTERS * 3 + 1 };
typedef struct Lines { char lines[LINES_MOST][LINE_BYTES]; unsigned count; } Lines;

/* The bytes of a text's next word, up to a blank or a line's end. */
static size_t word_bytes(const char *text)
{
    return strcspn(text, " \n");
}

static int letters_of_word(const char *word, size_t bytes)
{
    int letters = 0;

    for (size_t n = 0; n < bytes; n++) {
        letters += ((u8)word[n] & 0xC0) != 0x80;
    }
    return letters;
}

/* A word that does not fit behind what is in the line begins the next. None is longer than a line. */
static void break_lines(const char *text, Lines *lines)
{
    int used = 0;

    memset(lines, 0, sizeof *lines);
    lines->count = 1;
    while (*text != '\0') {
        size_t bytes = word_bytes(text);
        int letters = letters_of_word(text, bytes);
        char *line = lines->lines[lines->count - 1];

        if (*text == '\n' || (used > 0 && used + 1 + letters > LETTERS)) {
            text += *text == '\n';
            if (*text == '\0' || lines->count == LINES_MOST) {
                return;
            }
            lines->count++;
            used = 0;
            continue;
        }
        if (bytes > 0 && letters <= LETTERS) {
            size_t at = strlen(line);

            snprintf(line + at, LINE_BYTES - at, "%s%.*s", used > 0 ? " " : "", (int)bytes, text);
            used += letters + (used > 0);
        }
        text += bytes;
        text += *text == ' ';
    }
}

/* ---- going about ---- */

static bool answer_shown(void)
{
    return bit_get(answered[section], entries[chosen].id);
}

static unsigned pages_of(const Lines *lines)
{
    return (lines->count + LINES - 1) / LINES;
}

static void choose_entry(unsigned entry)
{
    chosen = entry;
    page = 0;
    if (chosen < first_shown) {
        first_shown = chosen;
    }
    if (chosen >= first_shown + ROWS) {
        first_shown = chosen - ROWS + 1;
    }
}

/* The words are found in the language that the pause screen is in, which the game may not have reached yet. */
static void open_section(GuideSection which)
{
    bool before = language_show(settings_japanese());

    section = which;
    count = guide_gather(section, entries);
    (void)language_show(before);
    first_shown = 0;
    choose_entry(0);
}

void guide_open(void)
{
    unsigned entry = chosen;

    load_answers();
    open_section(guide_has(section) ? section : GUIDE_NEXT);
    if (entry < count) {
        choose_entry(entry);
    }
}

static GuideSection section_beside(bool left)
{
    unsigned beside = section;

    do {
        beside = (beside + (left ? GUIDE_SECTIONS - 1 : 1)) % GUIDE_SECTIONS;
    } while (!guide_has((GuideSection)beside));
    return (GuideSection)beside;
}

void guide_move(u8 moves)
{
    if (moves & (PAUSE_LEFT | PAUSE_RIGHT)) {
        open_section(section_beside(moves & PAUSE_LEFT));
    } else if (moves & (PAUSE_UP | PAUSE_DOWN)) {
        choose_entry((chosen + (moves & PAUSE_UP ? count - 1 : 1)) % count);
    }
}

void guide_choose(void)
{
    Lines lines;

    break_lines(entries[chosen].answer, &lines);
    if (!answer_shown()) {
        show_answer(true);
        page = 0;
    } else if (page + 1 < pages_of(&lines)) {
        page++;
    } else {
        show_answer(false);
        page = 0;
    }
}

bool guide_touch(int across, int down)
{
    enum { THIRD = SCREEN_WIDTH / 3 };

    if (down < LIST_DOWN) {
        if (across < THIRD || across >= SCREEN_WIDTH - THIRD) {
            open_section(section_beside(across < THIRD));
        }
    } else if (down < TEXT_DOWN) {
        int row = (down - ROWS_Y + ROW_ABOVE) / ROW_DOWN;
        unsigned entry = first_shown + (unsigned)(row < 0 ? 0 : row);

        if (row < ROWS && entry < count) {
            if (entry == chosen) {
                guide_choose();
            } else {
                choose_entry(entry);
            }
        }
    } else if (down >= PROMPT_Y - PROMPT_ABOVE && across < SCREEN_WIDTH / 2) {
        return false;
    } else {
        guide_choose();
    }
    return true;
}

/* ---- drawing ---- */

static const char *section_name(GuideSection which)
{
    static const Words names[GUIDE_SECTIONS] = {
        [GUIDE_NEXT] = { "Next", "つぎ" }, [GUIDE_HERE] = { "Here", "ここ" }, [GUIDE_FRIENDS] = { "Friends", "なかま" },
        [GUIDE_ESPER_STONES] = { "Espers", "げんじゅう" }, [GUIDE_EIGHT_DRAGONS] = { "Dragons", "りゅう" },
        [GUIDE_TIPS] = { "Tips", "コツ" }
    };

    return in_words(&names[which]);
}

/* A text whose last letter is at the right. */
static void put_right(ArtScreen *screen, int y, const char *text, u8 colour)
{
    art_text(screen, RIGHT_X - letters_in(text) * LETTER_DOTS, y, text, colour);
}

static void put_middle(ArtScreen *screen, int y, const char *text, u8 colour)
{
    art_text(screen, (SCREEN_WIDTH - letters_in(text) * LETTER_DOTS) / 2, y, text, colour);
}

static void draw_entries(ArtScreen *screen)
{
    static const Words had[GUIDE_SECTIONS] = {
        [GUIDE_NEXT] = { "Done", "すみ" }, [GUIDE_HERE] = { "Done", "すみ" }, [GUIDE_FRIENDS] = { "With you", "いる" },
        [GUIDE_ESPER_STONES] = { "Have", "ある" }, [GUIDE_EIGHT_DRAGONS] = { "Beaten", "すみ" }, [GUIDE_TIPS] = { "", "" }
    };

    for (unsigned row = 0; row < ROWS && first_shown + row < count; row++) {
        const GuideEntry *entry = &entries[first_shown + row];
        int y = ROWS_Y + (int)row * ROW_DOWN;

        art_text(screen, LEFT_X, y, entry->title, LETTERS_WHITE);
        if (entry->done) {
            put_right(screen, y, in_words(&had[section]), LETTERS_1_BLUE);
        }
    }
    art_hand(screen, LEFT_X, ROWS_Y + (int)(chosen - first_shown) * ROW_DOWN);
}

static void draw_text(ArtScreen *screen)
{
    static const Words back = { "Back", "もどる" }, answer = { "Answer", "こたえ" }, more = { "More", "つづき" };
    static const Words hide = { "Hide", "かくす" };
    bool shown = answer_shown();
    const Words *prompt = &answer;
    char place[16];
    Lines lines;

    break_lines(shown ? entries[chosen].answer : entries[chosen].hint, &lines);
    for (unsigned n = 0; n < LINES && page * LINES + n < lines.count; n++) {
        art_text(screen, LEFT_X, TEXT_Y + (int)n * LINE_DOWN, lines.lines[page * LINES + n], LETTERS_WHITE);
    }
    if (shown) {
        prompt = page + 1 < pages_of(&lines) ? &more : &hide;
    }
    snprintf(place, sizeof place, "%u/%u", chosen + 1, count);
    art_text(screen, LEFT_X, PROMPT_Y, in_words(&back), LETTERS_1_BLUE);
    put_middle(screen, PROMPT_Y, place, LETTERS_1_GREY);
    put_right(screen, PROMPT_Y, in_words(prompt), LETTERS_1_BLUE);
}

void guide_draw(ArtScreen *screen)
{
    art_window(screen, &title_box, TITLE_DOWN);
    art_window(screen, &list_box, LIST_DOWN);
    art_window(screen, &text_box, TEXT_DOWN);
    art_text(screen, LEFT_X, TITLE_Y, section_name(section_beside(true)), LETTERS_1_GREY);
    put_middle(screen, TITLE_Y, section_name(section), LETTERS_WHITE);
    put_right(screen, TITLE_Y, section_name(section_beside(false)), LETTERS_1_GREY);
    draw_entries(screen);
    draw_text(screen);
}
