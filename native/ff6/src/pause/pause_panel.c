/*
 * pause_panel.c: the pause screen's windows over the picture (pause_panel.h): a list, the controls beside it, and a
 * line at the foot about what is chosen. They are laid out on the game's own screen of 256 by 224 dots, and drawn there
 * anew each time (pause_art.h). When that has changed, or the window has, it is made as large as the picture is shown,
 * a dot as large as the picture's, and laid over it. The picture itself stays as it is.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cutscene/cutscene.h"
#include "data/own_files.h"
#include "input/pads.h"
#include "movie/movie.h"
#include "pause/pause_art.h"
#include "pause/pause_panel.h"
#include "pause/pause_saved.h"
#include "sound/recording.h"
#include "system/language.h"
#include "system/quick_save.h"
#include "system/settings.h"

/* ---- the texts ---- */

typedef struct Words { const char *english, *japanese; } Words;

static const char *in_words(const Words *of)
{
    return VER(of->english, of->japanese);
}

/* What stands in a list, and what the line at the foot says about it: what it does, or for a setting its name. */
typedef struct ItemWords { Words label, says; } ItemWords;

/* What each action does is by the pad's usual layout. */
static const ItemWords item_words[ITEMS] = {
    [ACTION_UP] = { { "Up", "うえ" }, { "Move up", "うえへ" } },
    [ACTION_DOWN] = { { "Down", "した" }, { "Move down", "したへ" } },
    [ACTION_LEFT] = { { "Left", "ひだり" }, { "Move left", "ひだりへ" } },
    [ACTION_RIGHT] = { { "Right", "みぎ" }, { "Move right", "みぎへ" } },
    [ACTION_CONFIRM] = { { "Confirm", "けってい" }, { "Choose, talk", "けってい/はなす" } },
    [ACTION_CANCEL] = { { "Cancel", "とりけし" }, { "Go back, hold to dash", "とりけし/ダッシュ" } },
    [ACTION_MENU] = { { "Menu", "メニュー" }, { "Open the menu", "メニューをひらく" } },
    [ACTION_PARTY] = { { "Party", "パーティ" }, { "Switch party", "パーティきりかえ" } },
    [ACTION_PREVIOUS] = { { "Back", "まえ" }, { "Page back, hold to flee", "まえのページ/にげる" } },
    [ACTION_NEXT] = { { "Next", "つぎ" }, { "Next page, hold to flee", "つぎのページ/にげる" } },
    [ACTION_MAP] = { { "Map", "ちず" }, { "Small map, finish", "ちず/かんりょう" } },
    [ACTION_PAUSE] = { { "Pause", "ポーズ" }, { "This screen", "このがめん" } },
    [ITEM_DEFAULTS] = { { "Defaults", "しょきせってい" }, { "All controls as they were", "そうさをはじめのものにします" } },
    [ITEM_PLAYER] = { { "Player", "プレイヤー" }, { "Whose controls these are", "だれのそうさか" } },
    [ITEM_RESUME] = { { "Resume", "つづける" }, { "Back to the game", "ゲームにもどります" } },
    [ITEM_SAVE] = { { "Quick Save", "クイックセーブ" }, { "Save right here", "このばでセーブします" } },
    [ITEM_LOAD] = { { "Quick Load", "クイックロード" }, { "Go on from the quick save", "クイックセーブからつづけます" } },
    [ITEM_WINDOW] = { { "Screen", "がめん" }, { "Screen", "がめん" } },
    [ITEM_LANGUAGE] = { { "Language", "ことば" }, { "Language", "ことば" } },
    [ITEM_FILTER] = { { "Filter", "フィルター" }, { "Filter", "フィルター" } },
    [ITEM_MUSIC] = { { "Music", "おんがく" }, { "Music", "おんがく" } },
    [ITEM_MOVIES] = { { "Cinematics", "ムービー" }, { "Cinematics", "ムービー" } },
    [ITEM_FILES] = { { "Add Files", "ついか" }, { "Movies, or bonus content", "ムービーなどをくわえます" } },
    [ITEM_TITLE] = { { "To Title", "タイトルへ" }, { "Unsaved progress is lost", "セーブしていないデータがきえます" } },
    [ITEM_QUIT] = { { "Quit Game", "ゲームをやめる" }, { "Unsaved progress is lost", "セーブしていないデータがきえます" } }
};
static const Words words[] = {
    [SAYS_NO_QUICK_SAVE] = { "No quick save yet", "クイックセーブがありません" },
    [SAYS_OTHER_VERSION] = { "Saved by another version", "べつのバージョンのセーブです" },
    [SAYS_NOT_WRITTEN] = { "Could not save", "セーブできませんでした" },
    [SAYS_NOT_LOADED] = { "Could not load", "ロードできませんでした" },
    [SAYS_NO_MUSIC] = { "No music yet", "まだおんがくがありません" },
    [SAYS_NEXT_START] = { "Asked at the next start", "つぎにはじめるときにききます" }
};
static const Words text_press = { "Press a key or button", "キーかボタンをおしてください" };
static const Words text_press_button = { "Press a button", "ボタンをおしてください" };
static const Words text_really = { "Really?", "ほんとうに?" };
static const Words text_once_more = { "Choose it again to quit", "もういちどえらぶとやめます" };
/* Beam Scan was chosen and cannot be had here. */
static const Words text_too_slow[] = { { "120hz+ Display Required", "120hz+のディスプレイがひつようです" } };
/* Music was chosen and there is none. */
static const Words text_no_music[] = {
    { "Make a folder named music", "savesのとなりに musicという" },
    { "beside saves, put an MSU-1", "フォルダをつくり MSU-1の" },
    { "music pack in it, and", "おんがくをいれて もういちど" },
    { "choose Music here again.", "おんがくをえらんでください" }
};

/* What a setting stands at, for the line at the foot; NULL: it is no setting. */
static const char *setting_stands(PauseItem item, bool too_slow)
{
    switch (item) {
    case ITEM_WINDOW:
        return settings_full_screen() ? VER("Full Screen", "ぜんがめん") : VER("Windowed", "ウィンドウ");
    case ITEM_LANGUAGE:
        return VER("English", "にほんご");
    case ITEM_FILTER:
        return settings_filter() == FILTER_OFF ? VER("Off", "オフ") :
               settings_filter() == FILTER_CATHODE && !too_slow ? VER("Cathode", "カソード") :
               VER("Cathode (Beam Scan)", "カソード/ビーム");
    case ITEM_MUSIC:
        return recording_any() && recording_chosen() ? VER("Recorded", "ろくおん") : VER("Original", "オリジナル");
    case ITEM_MOVIES:
        switch (movie_quality()) {
        case MOVIE_OFF:
            return VER("Off", "オフ");
        case MOVIE_RESTORED:
            return VER("Restored", "しゅうふく");
        default:
            return VER("Original", "オリジナル");
        }
    default:
        return NULL;
    }
}

/* ---- where everything is ---- */

/* The list, the controls and the line at the foot. In tiles, but for how far down they are, which is in dots. */
enum { UPPER_DOWN = 4, FOOT_DOWN = 188 };
static const MenuBox list_box = { 1, 0, 11, 21 }, rows_box = { 14, 0, 15, 21 }, foot_box = { 1, 0, 28, 2 };

/* In dots. The hand hangs over the window's edge, as in the game's own menus. */
enum {
    HAND_WIDE = 2 * LETTER_DOTS, FIRST_Y = UPPER_DOWN + 12,
    LIST_X = 24, LIST_DOWN = 15, LIST_WIDE = 10 * LETTER_DOTS, LIST_LAST_Y = FIRST_Y + 156,
    GROUP_APART = 15,                   /* more between the game's items, the settings and the two that leave, if there is
                                           the room */
    ROWS_X = 120, ROW_DOWN = 11, KEY_X = 184, KEY_LETTERS = 7, ROW_WIDE = KEY_X + KEY_LETTERS * LETTER_DOTS - ROWS_X,
    ACTIONS_Y = FIRST_Y + 15, DEFAULTS_Y = FIRST_Y + 150,       /* a little apart from the player and the defaults */
    FOOT_X = 24, FOOT_Y = FOOT_DOWN + 12
};

/* Without the controls: one list in the middle, each item three tiles high, as a finger needs, or a little less where
   there are many. */
enum {
    SHORT_DOWN = 3 * LETTER_DOTS, SHORT_DOWN_MANY = 20, SHORT_MANY = 8, SHORT_BOX_X = 5, SHORT_COLUMNS = 20, SHORT_X = 72,
    SHORT_WIDE = 17 * LETTER_DOTS, SHORT_MIDDLE = (UPPER_DOWN + FOOT_DOWN) / 2
};

static bool any_controls(void)
{
    return controls_can_change(0) || controls_can_change(1);
}

bool panel_offers(PausePage page, PauseItem item)
{
    if (item == ITEM_YES || item == ITEM_NO) {
        return page == PAGE_SAVE || page == PAGE_LOAD;
    }
    if (page != PAGE_CONTROLS || item == ITEM_NONE) {
        return false;
    }
    if (item == ITEM_PLAYER) {
        return controls_can_change(0) && controls_can_change(1);
    }
    if (item <= ITEM_DEFAULTS) {
        return any_controls();
    }
    if (item == ITEM_WINDOW || item == ITEM_QUIT) {
        return settings_has_window();
    }
    if (item == ITEM_MUSIC) {
        return own_music_has_place();
    }
    if (item == ITEM_MOVIES) {
        return movie_quality_offered();
    }
    if (item == ITEM_FILES) {
        return own_files_can_be_added();
    }
    return item != ITEM_TITLE || !cutscene_title_shows;
}

/* How many of the first page's list come before an item. */
static int line_of(unsigned item)
{
    int line = 0;

    for (unsigned before = ITEM_RESUME; before < item; before++) {
        line += panel_offers(PAGE_CONTROLS, (PauseItem)before);
    }
    return line;
}

static int group_apart(void)
{
    int room = (LIST_LAST_Y - FIRST_Y - line_of(ITEM_QUIT) * LIST_DOWN) / 2;

    return room < GROUP_APART ? room : GROUP_APART;
}

static int short_down(void)
{
    return line_of(ITEM_QUIT + 1) < SHORT_MANY ? SHORT_DOWN : SHORT_DOWN_MANY;
}

/* The short list's window, and how far down it is. */
static MenuBox short_box(int *down)
{
    int rows = (line_of(ITEM_QUIT + 1) * short_down() + LETTER_DOTS - 1) / LETTER_DOTS;

    *down = SHORT_MIDDLE - (rows + 2) * LETTER_DOTS / 2;
    return (MenuBox){ SHORT_BOX_X, 0, SHORT_COLUMNS, (u8)rows };
}

/* An item's first letter, and what is touched for it: so far to the right, and from so far above so far down. */
typedef struct Place { int x, y, wide, above, high; } Place;

static Place item_place(PauseItem item)
{
    enum { ABOVE = 2 };
    int groups = (item >= ITEM_WINDOW) + (item >= ITEM_TITLE), down;

    if (item == ITEM_YES || item == ITEM_NO) {
        return (Place){
            SAVED_ANSWERS_X, item == ITEM_YES ? SAVED_YES_Y : SAVED_NO_Y, 3 * LETTER_DOTS, LETTER_DOTS / 2,
            SAVED_NO_Y - SAVED_YES_Y
        };
    }
    if (item <= ITEM_PLAYER) {
        int y = item == ITEM_PLAYER ? FIRST_Y : item == ITEM_DEFAULTS ? DEFAULTS_Y : ACTIONS_Y + (int)item * ROW_DOWN;

        return (Place){ ROWS_X, y, ROW_WIDE, ABOVE, ROW_DOWN };
    }
    if (!any_controls()) {
        (void)short_box(&down);
        return (Place){
            SHORT_X, down + 2 * LETTER_DOTS + line_of(item) * short_down(), SHORT_WIDE, LETTER_DOTS, short_down()
        };
    }
    return (Place){ LIST_X, FIRST_Y + line_of(item) * LIST_DOWN + groups * group_apart(), LIST_WIDE, ABOVE, LIST_DOWN };
}

/* ---- going from one to the next ---- */

typedef struct Range { unsigned first, end; } Range;
static const Range rows_range = { 0, ITEM_PLAYER + 1 }, list_range = { ITEM_RESUME, ITEM_QUIT + 1 };
static const Range answers_range = { ITEM_YES, ITEM_NO + 1 };

static Range range_of(PauseItem item)
{
    return item <= ITEM_PLAYER ? rows_range : item <= ITEM_QUIT ? list_range : answers_range;
}

static PauseItem next_in_list(PausePage page, PauseItem from, bool up)
{
    Range range = range_of(from);
    unsigned count = range.end - range.first, item = from;

    do {
        item = range.first + (item - range.first + (up ? count - 1 : 1)) % count;
    } while (item != from && !panel_offers(page, (PauseItem)item));
    return (PauseItem)item;
}

static PauseItem nearest_beside(PausePage page, PauseItem from)
{
    Range range = from <= ITEM_PLAYER ? list_range : rows_range;
    PauseItem nearest = from;
    int line = item_place(from).y, least = SCREEN_LINES;

    for (unsigned item = range.first; item < range.end; item++) {
        int away = panel_offers(page, (PauseItem)item) ? abs(item_place((PauseItem)item).y - line) : SCREEN_LINES;

        if (away < least) {
            least = away;
            nearest = (PauseItem)item;
        }
    }
    return nearest;
}

PauseItem panel_next(PausePage page, PauseItem from, u8 way)
{
    if (!panel_offers(page, from)) {
        return from;
    }
    return way & (PAUSE_UP | PAUSE_DOWN) ? next_in_list(page, from, way & PAUSE_UP) : nearest_beside(page, from);
}

/* Where the game's screen is in the window, and how large its dots are there, as in the picture (view.h): the 256 by
   224 of them fill a screen of 4 to 3. */
typedef struct Screen { float left, top, dot_wide, dot_high; } Screen;

static Screen find_screen(void)
{
    const float middle = 4.0f / 3.0f, dot_shape = middle * SCREEN_LINES / SCREEN_WIDTH;
    nshvc_display window = nshvc_display_info();
    float wide = (float)window.width, high = (float)window.height;
    Screen screen;

    if (wide >= high * middle) {
        screen.dot_high = high / SCREEN_LINES;
        screen.dot_wide = screen.dot_high * dot_shape;
    } else {
        screen.dot_wide = wide / SCREEN_WIDTH;
        screen.dot_high = screen.dot_wide / dot_shape;
    }
    screen.left = roundf((wide - screen.dot_wide * SCREEN_WIDTH) / 2);
    screen.top = roundf((high - screen.dot_high * SCREEN_LINES) / 2);
    return screen;
}

PauseItem panel_item_at(PausePage page, float x, float y)
{
    Screen screen = find_screen();
    int across, down;

    if (screen.dot_wide <= 0 || screen.dot_high <= 0) {
        return ITEM_NONE;
    }
    across = (int)floorf((x - screen.left) / screen.dot_wide);
    down = (int)floorf((y - screen.top) / screen.dot_high);
    for (unsigned item = 0; item < ITEMS; item++) {
        Place place;

        if (!panel_offers(page, (PauseItem)item)) {
            continue;
        }
        place = item_place((PauseItem)item);
        if (across >= place.x - HAND_WIDE && across < place.x + place.wide && down >= place.y - place.above
            && down < place.y - place.above + place.high) {
            return (PauseItem)item;
        }
    }
    return ITEM_NONE;
}

/* ---- drawing ---- */

enum { KEY_TEXT = 32 };

/* The words for a row: of the job that the game's own button layout gives the action's button. */
static const ItemWords *action_words(unsigned action)
{
    Buttons works_as = MenuPadsWork(action_button(action));

    for (unsigned other = 0; other < ACTIONS; other++) {
        if (action_button(other) == works_as) {
            return &item_words[other];
        }
    }
    return &item_words[action];
}

/* The whole name of the key or the button. A key whose name the game has no letters for goes by its number. */
static void key_name(unsigned player, unsigned action, char text[KEY_TEXT])
{
    controls_name(player, (Action)action, text, KEY_TEXT);
    if (!art_has_letters(text)) {
        snprintf(text, KEY_TEXT, "Key %u", (unsigned)bindings[player].keys[action]);
    }
}

/* A name for the row; false: it is the whole one. In one that is too long the words that every button has are left out,
   "A" for "A Button" and "Up" for "D-pad Up", and "Left" and "Right" before another word are a letter. What is still
   too long ends with a dot. */
static bool shorten(char text[KEY_TEXT])
{
    static const struct { const char *begins, *as; } shorter[] = {
        { "Button ", "No. " }, { "D-pad ", "" }, { "D-Pad ", "" }, { "DPad ", "" }, { "Direction Pad ", "" },
        { "Directional Pad ", "" }, { "Left ", "L " }, { "Right ", "R " }
    };
    static const char last_word[] = " Button";
    size_t letters = strlen(text), last = sizeof last_word - 1;

    if (letters <= KEY_LETTERS) {
        return false;
    }
    if (strcmp(text + letters - last, last_word) == 0) {
        text[letters - last] = '\0';
    }
    for (unsigned n = 0; n < COUNT(shorter) && strlen(text) > KEY_LETTERS; n++) {
        size_t begins = strlen(shorter[n].begins);

        if (strncmp(text, shorter[n].begins, begins) == 0) {
            char whole[KEY_TEXT];

            memcpy(whole, text, sizeof whole);
            snprintf(text, KEY_TEXT, "%s%s", shorter[n].as, whole + begins);
        }
    }
    if (strlen(text) > KEY_LETTERS) {
        text[KEY_LETTERS - 1] = '.';
        text[KEY_LETTERS] = '\0';
    }
    return true;
}

static void draw_row(ArtScreen *screen, unsigned action, const PauseShows *shows)
{
    Place place = item_place((PauseItem)action);
    char key[KEY_TEXT];

    key_name(shows->player, action, key);
    (void)shorten(key);
    if (shows->asks_for_key && (unsigned)shows->chosen == action) {
        snprintf(key, sizeof key, "...");
    }
    art_text(screen, place.x, place.y, in_words(&action_words(action)->label), LETTERS_1_BLUE);
    art_text(screen, KEY_X, place.y, key, LETTERS_WHITE);
}

/* The controls: whose they are, what each action is done with, and the way back to the usual ones. */
static void draw_controls(ArtScreen *screen, const PauseShows *shows)
{
    const char number[] = { (char)('1' + shows->player), '\0' };

    art_window(screen, &rows_box, UPPER_DOWN);
    art_text(screen, ROWS_X, FIRST_Y, in_words(&item_words[ITEM_PLAYER].label), LETTERS_1_BLUE);
    art_text(screen, KEY_X, FIRST_Y, number, LETTERS_WHITE);
    for (unsigned action = 0; action < ACTIONS; action++) {
        draw_row(screen, action, shows);
    }
    art_text(screen, ROWS_X, DEFAULTS_Y, in_words(&item_words[ITEM_DEFAULTS].label), LETTERS_WHITE);
}

static void draw_list(ArtScreen *screen, const PauseShows *shows)
{
    for (unsigned item = ITEM_RESUME; item <= ITEM_QUIT; item++) {
        Place place;

        if (!panel_offers(PAGE_CONTROLS, (PauseItem)item)) {
            continue;
        }
        place = item_place((PauseItem)item);
        art_text(screen, place.x, place.y,
                 in_words((PauseItem)item == shows->asks_again ? &text_really : &item_words[item].label),
                 item == ITEM_LOAD && !quick_save_can_load() ? LETTERS_1_GREY : LETTERS_WHITE);
    }
}

/* What the line at the foot has to say before anything else; NULL: nothing. */
static const char *what_it_says(const PauseShows *shows)
{
    if (shows->asks_for_key) {
        return in_words(settings_has_window() ? &text_press : &text_press_button);
    }
    if (shows->says != SAYS_NOTHING) {
        return in_words(&words[shows->says]);
    }
    return shows->asks_again != ITEM_NONE ? in_words(&text_once_more) : NULL;
}

static int letters_in(const char *text)
{
    int letters = 0;

    for (; *text != '\0'; text++) {
        letters += ((u8)*text & 0xC0) != 0x80;          /* but for the further bytes of one in UTF-8 */
    }
    return letters;
}

/* What the chosen item does; of a setting its name, and how it stands; and of a key that the row has no room for the
   whole name. */
static void draw_foot(ArtScreen *screen, const PauseShows *shows)
{
    enum { APART = 2 };
    const char *says = what_it_says(shows), *name, *stands = NULL;
    char key[KEY_TEXT], in_row[KEY_TEXT];

    art_window(screen, &foot_box, FOOT_DOWN);
    if (says != NULL) {
        art_text(screen, FOOT_X, FOOT_Y, says, LETTERS_WHITE);
        return;
    }
    if ((unsigned)shows->chosen < ACTIONS) {
        const ItemWords *of = action_words(shows->chosen);

        key_name(shows->player, shows->chosen, key);
        memcpy(in_row, key, sizeof in_row);
        stands = shorten(in_row) ? key : NULL;
        name = in_words(stands != NULL ? &of->label : &of->says);
    } else {
        name = in_words(&item_words[shows->chosen].says);
        stands = setting_stands(shows->chosen, shows->too_slow > 0);
    }
    art_text(screen, FOOT_X, FOOT_Y, name, stands != NULL ? LETTERS_1_BLUE : LETTERS_WHITE);
    if (stands != NULL) {
        art_text(screen, FOOT_X + (letters_in(name) + APART) * LETTER_DOTS, FOOT_Y, stands, LETTERS_WHITE);
    }
}

/* Over the rest, in the middle: a window with some lines of text. */
static void draw_message(ArtScreen *screen, const Words *lines, unsigned count)
{
    enum { LINE = 2, FRAME = 2, ASIDE = 2, TEXT_DOWN = 12 };
    int letters = 0, height = (int)count * LINE, down = (SCREEN_LINES - (height + FRAME) * LETTER_DOTS) / 2, width;
    MenuBox box;

    for (unsigned line = 0; line < count; line++) {
        int of_line = letters_in(in_words(&lines[line]));

        letters = of_line > letters ? of_line : letters;
    }
    width = letters + ASIDE + letters % 2;
    box = (MenuBox){ (u8)((SCREEN_WIDTH / LETTER_DOTS - width - FRAME) / 2), 0, (u8)width, (u8)height };
    art_window(screen, &box, down);
    for (unsigned line = 0; line < count; line++) {
        art_text(screen, (SCREEN_WIDTH - letters * LETTER_DOTS) / 2, down + TEXT_DOWN + (int)line * LINE * LETTER_DOTS,
                 in_words(&lines[line]), LETTERS_WHITE);
    }
}

static void draw_first_page(ArtScreen *screen, const PauseShows *shows)
{
    if (any_controls()) {
        art_window(screen, &list_box, UPPER_DOWN);
        draw_controls(screen, shows);
    } else {
        int down;
        MenuBox box = short_box(&down);

        art_window(screen, &box, down);
    }
    draw_list(screen, shows);
    draw_foot(screen, shows);
}

static void draw_screen(ArtScreen *screen, const PauseShows *shows)
{
    art_clear(screen);
    if (shows->page == PAGE_CONTROLS) {
        draw_first_page(screen, shows);
    } else {
        saved_draw(screen, quick_save_game(), shows->page);
    }
    if (panel_offers(shows->page, shows->chosen)) {
        Place place = item_place(shows->chosen);

        art_hand(screen, place.x, place.y);
    }
    if (shows->too_slow > 0) {
        draw_message(screen, text_too_slow, sizeof text_too_slow / sizeof *text_too_slow);
    }
    if (shows->says == SAYS_NO_MUSIC) {
        draw_message(screen, text_no_music, sizeof text_no_music / sizeof *text_no_music);
    }
}

/* ---- over the picture ---- */

enum { OVERLAY = 0 };
static nshvc_image image;               /* a pixel to each of the window's; what is not used is see-through */
static u32 image_wide, image_high;
static u32 *pixels;
static ArtScreen shown;                 /* what the image holds, */
static Screen shown_at;                 /* and how large */

/* An image at least so large. A larger one is made in steps, so that a window drawn larger does not need many. */
static bool image_fits(u32 wide, u32 high)
{
    enum { STEP = 512 };

    if (wide > image_wide || high > image_high) {
        u32 new_wide = (wide > image_wide ? wide : image_wide) + STEP - 1;
        u32 new_high = (high > image_high ? high : image_high) + STEP - 1;
        nshvc_image larger;

        new_wide -= new_wide % STEP;
        new_high -= new_high % STEP;
        larger = nshvc_image_create(new_wide, new_high, NSHVC_IMAGE_RGBA);
        if (larger.id == 0) {
            return false;
        }
        free(pixels);
        pixels = calloc((size_t)new_wide * new_high, sizeof *pixels);
        image = larger;
        image_wide = pixels != NULL ? new_wide : 0;
        image_high = pixels != NULL ? new_high : 0;
        shown_at = (Screen){ 0 };       /* it holds nothing yet */
    }
    return pixels != NULL;
}

/* Every pixel is the dot it lies in, with nothing mixed in between. */
static void enlarge(const ArtScreen *screen, const Screen *at, u32 wide, u32 high)
{
    memset(pixels, 0, (size_t)image_wide * image_high * sizeof *pixels);
    for (u32 y = 0; y < high; y++) {
        u32 *line = &pixels[(size_t)y * image_wide];
        unsigned row = (unsigned)(((float)y + 0.5f) / at->dot_high);

        for (u32 x = 0; x < wide; x++) {
            unsigned column = (unsigned)(((float)x + 0.5f) / at->dot_wide);

            if (row < SCREEN_LINES && column < SCREEN_WIDTH) {
                line[x] = screen->dots[row][column];
            }
        }
    }
    nshvc_image_write(image, pixels);
}

void panel_show(const PauseShows *shows)
{
    static ArtScreen drawn;
    Screen at = find_screen();
    bool before;
    u32 wide = (u32)ceilf(at.dot_wide * SCREEN_WIDTH), high = (u32)ceilf(at.dot_high * SCREEN_LINES);

    if (wide == 0 || high == 0 || !image_fits(wide, high)) {
        return;
    }
    /* The language chosen here is seen here at once; the game behind may take a moment. */
    before = language_show(settings_japanese());
    draw_screen(&drawn, shows);
    (void)language_show(before);
    if (memcmp(&drawn, &shown, sizeof drawn) != 0 || memcmp(&at, &shown_at, sizeof at) != 0) {
        enlarge(&drawn, &at, wide, high);
        shown = drawn;
        shown_at = at;
    }
    nshvc_overlay_set(OVERLAY, image,
                      (const float[]){ at.left, at.top, at.left + (float)image_wide, at.top, at.left,
                                       at.top + (float)image_high }, 1);
}

void panel_hide(void)
{
    nshvc_overlay_set(OVERLAY, (nshvc_image){ 0 }, NULL, 0);
}
