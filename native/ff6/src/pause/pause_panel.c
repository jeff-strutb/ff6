/*
 * pause_panel.c: the pause screen's windows over the picture (pause_panel.h). They are laid out as the game's Config
 * is, on the game's own screen of 256 by 224 dots, and drawn there anew each time (pause_art.h). When that has changed,
 * or the window has, it is made as large as the picture is shown, a dot as large as the picture's, and laid over it.
 * The picture itself stays as it is.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cutscene/cutscene.h"
#include "input/pads.h"
#include "pause/pause_art.h"
#include "pause/pause_panel.h"
#include "pause/pause_saved.h"
#include "system/language.h"
#include "system/quick_save.h"
#include "system/settings.h"

/* ---- the texts ---- */

typedef struct Words { const char *english, *japanese; } Words;

static const char *in_words(const Words *of)
{
    return VER(of->english, of->japanese);
}

/* What each action does in the game, by the pad's usual layout. */
static const Words action_names[ACTIONS] = {
    [ACTION_UP] = { "Move Up", "うえへ" },
    [ACTION_DOWN] = { "Move Down", "したへ" },
    [ACTION_LEFT] = { "Move Left", "ひだりへ" },
    [ACTION_RIGHT] = { "Move Right", "みぎへ" },
    [ACTION_CONFIRM] = { "Confirm/Talk", "けってい/はなす" },
    [ACTION_CANCEL] = { "Cancel/Dash", "とりけし/ダッシュ" },
    [ACTION_MENU] = { "Main Menu", "メインメニュー" },
    [ACTION_PARTY] = { "Switch Party", "パーティきりかえ" },
    [ACTION_PREVIOUS] = { "Prev. Page/Flee", "まえのページ/にげる" },
    [ACTION_NEXT] = { "Next Page/Flee", "つぎのページ/にげる" },
    [ACTION_MAP] = { "Mini-map/Finish", "ちず/かんりょう" },
    [ACTION_PAUSE] = { "Pause", "ポーズ" }
};
static const Words item_names[ITEMS] = {
    [ITEM_RESUME] = { "Resume", "つづける" },
    [ITEM_DEFAULTS] = { "Default Controls", "しょきせってい" },
    [ITEM_SAVE] = { "Quick Save", "クイックセーブ" },
    [ITEM_LOAD] = { "Quick Load", "クイックロード" },
    [ITEM_WINDOW] = { "Full Screen", "ぜんがめん" },
    [ITEM_LANGUAGE] = { "English", "English" },
    [ITEM_TITLE] = { "Quit to Title", "タイトルにもどる" },
    [ITEM_QUIT] = { "Quit Game", "ゲームをやめる" },
    [ITEM_PLAYER_1] = { "Player 1", "プレイヤー1" },
    [ITEM_PLAYER_2] = { "Player 2", "プレイヤー2" }
};
static const Words text_heading = { "Pause", "ポーズ" };
static const Words text_windowed = { "Windowed", "ウィンドウ" };
static const Words text_japanese = { "にほんご", "にほんご" };
static const Words text_press = { "Press a key/button", "キーかボタンをおしてください" };
static const Words text_press_button = { "Press a button", "ボタンをおしてください" };
static const Words text_not_saved = { "Lose unsaved data?", "セーブしていないデータがきえます" };
static const Words words[] = {
    [SAYS_NO_QUICK_SAVE] = { "No quick save yet", "クイックセーブがありません" },
    [SAYS_OTHER_VERSION] = { "Wrong version", "べつのバージョンのセーブです" },
    [SAYS_NOT_WRITTEN] = { "Could not save", "セーブできませんでした" },
    [SAYS_NOT_LOADED] = { "Could not load", "ロードできませんでした" }
};
static const Words text_really = { "Really?", "ほんとうに?" };

/* ---- where everything is ---- */

/* In tiles, and all of it a little higher: from the screen's top to its foot. */
enum { HIGHER = 8 };
static const MenuBox players_box = { 1, 1, 19, 1 }, heading_box = { 22, 1, 7, 1 };
static const MenuBox rows_box = { 1, 4, 28, 15 }, buttons_box = { 1, 21, 28, 6 };

/* In dots. Texts begin a letter from the edge, and the hand hangs over the edge, as in the game's own menus. */
typedef struct Place { int x, y, wide; } Place;
enum {
    COLUMN = LETTER_DOTS, TEXT_X = 3 * COLUMN,
    PLAYERS_Y = 16 - HIGHER, PLAYER_2_X = 13 * COLUMN, HEADING_X = 24 * COLUMN,
    ROWS_Y = 41 - HIGHER, ROWS_DOWN = 10, KEYS_X = 20 * COLUMN, ROW_WIDE = 27 * COLUMN,
    BUTTONS_Y = 177 - HIGHER, BUTTONS_DOWN = 10, DEFAULTS_X = 12 * COLUMN,
    SECOND_X = 16 * COLUMN, QUIT_X = 19 * COLUMN,
    PLAYER_WIDE = 8 * COLUMN, HAND_WIDE = 2 * COLUMN
};
enum { LINE_PLAYERS, LINE_ROWS, LINE_BUTTONS = LINE_ROWS + ACTIONS };

/* Without the controls: the heading, and below it the choices one below the other, each as high as a finger needs, and
   the whole in the middle of the screen. */
static const MenuBox short_heading_box = { 5, 6, 20, 1 };
enum { SHORT_ROWS = 3, SHORT_DOWN = SHORT_ROWS * LETTER_DOTS, SHORT_BOX_Y = 9, SHORT_X = 7 * COLUMN };
enum { SHORT_HIGHER = 16 };
enum { SHORT_HEADING_Y = 7 * COLUMN - SHORT_HIGHER, SHORT_WIDE = 19 * COLUMN };
enum { SHORT_FIRST_Y = (SHORT_BOX_Y + 2) * COLUMN - SHORT_HIGHER };       /* in the middle of its three rows */

static bool any_controls(void)
{
    return controls_can_change(0) || controls_can_change(1);
}

bool panel_offers(PausePage page, PauseItem item)
{
    if (item == ITEM_YES || item == ITEM_NO) {
        return page == PAGE_SAVE || page == PAGE_LOAD;
    }
    if (page != PAGE_CONTROLS) {
        return false;
    }
    if (item == ITEM_PLAYER_1 || item == ITEM_PLAYER_2) {
        return controls_can_change(item - ITEM_PLAYER_1);
    }
    if ((unsigned)item < ACTIONS || item == ITEM_DEFAULTS) {
        return any_controls();
    }
    if (item == ITEM_WINDOW || item == ITEM_QUIT) {
        return settings_has_window();
    }
    return item != ITEM_TITLE || !cutscene_title_shows;
}

/* How many of the first page's choices come before one: its line, where there are no controls. */
static unsigned short_line_of(PauseItem item)
{
    unsigned line = 0;

    for (unsigned before = ITEM_RESUME; before < item; before++) {
        line += panel_offers(PAGE_CONTROLS, (PauseItem)before);
    }
    return line;
}

static unsigned short_line(unsigned line, PauseItem items[PANEL_LINE_ITEMS])
{
    for (unsigned item = ITEM_RESUME; item <= ITEM_QUIT; item++) {
        if (panel_offers(PAGE_CONTROLS, (PauseItem)item) && short_line_of((PauseItem)item) == line) {
            items[0] = (PauseItem)item;
            return 1;
        }
    }
    return 0;
}

/* The page that asks has its two answers, one below the other. */
static unsigned answers_line(PausePage page, unsigned line, PauseItem items[PANEL_LINE_ITEMS])
{
    PauseItem item = line == 0 ? ITEM_YES : line == 1 ? ITEM_NO : ITEM_NONE;

    if (item == ITEM_NONE || !panel_offers(page, item)) {
        return 0;
    }
    items[0] = item;
    return 1;
}

unsigned panel_line(PausePage page, unsigned line, PauseItem items[PANEL_LINE_ITEMS])
{
    static const PauseItem pairs[][PANEL_LINE_ITEMS] = {
        { ITEM_RESUME, ITEM_DEFAULTS }, { ITEM_SAVE, ITEM_LOAD }, { ITEM_WINDOW, ITEM_NONE },
        { ITEM_LANGUAGE, ITEM_NONE }, { ITEM_TITLE, ITEM_QUIT }
    };
    unsigned count = 0;

    _Static_assert(LINE_BUTTONS + COUNT(pairs) == PANEL_LINES, "every line has its items");
    if (page != PAGE_CONTROLS) {
        return answers_line(page, line, items);
    }
    if (!any_controls()) {
        return short_line(line, items);
    }
    if (line == LINE_PLAYERS) {
        for (unsigned player = 0; player < PLAYERS; player++) {
            if (controls_can_change(player)) {
                items[count++] = (PauseItem)(ITEM_PLAYER_1 + player);
            }
        }
        return count;
    }
    if (line < LINE_BUTTONS) {
        items[0] = (PauseItem)(line - LINE_ROWS);
        return 1;
    }
    for (unsigned i = 0; i < PANEL_LINE_ITEMS; i++) {
        PauseItem item = pairs[line - LINE_BUTTONS][i];

        if (item != ITEM_NONE && panel_offers(page, item)) {
            items[count++] = item;
        }
    }
    return count;
}

static Place item_place(PauseItem item)
{
    if (item >= ITEM_RESUME && item <= ITEM_QUIT && !any_controls()) {
        return (Place){ SHORT_X, SHORT_FIRST_Y + (int)short_line_of(item) * SHORT_DOWN, SHORT_WIDE };
    }
    switch (item) {
    case ITEM_PLAYER_1:
        return (Place){ TEXT_X, PLAYERS_Y, PLAYER_WIDE };
    case ITEM_PLAYER_2:
        return (Place){ PLAYER_2_X, PLAYERS_Y, PLAYER_WIDE };
    case ITEM_RESUME:
        return (Place){ TEXT_X, BUTTONS_Y, 7 * COLUMN };
    case ITEM_DEFAULTS:
        return (Place){ DEFAULTS_X, BUTTONS_Y, 16 * COLUMN };
    case ITEM_SAVE:
        return (Place){ TEXT_X, BUTTONS_Y + BUTTONS_DOWN, 10 * COLUMN };
    case ITEM_LOAD:
        return (Place){ QUIT_X, BUTTONS_Y + BUTTONS_DOWN, 10 * COLUMN };
    case ITEM_WINDOW:
        return (Place){ TEXT_X, BUTTONS_Y + 2 * BUTTONS_DOWN, ROW_WIDE };
    case ITEM_LANGUAGE:
        return (Place){ TEXT_X, BUTTONS_Y + 3 * BUTTONS_DOWN, ROW_WIDE };
    case ITEM_TITLE:
        return (Place){ TEXT_X, BUTTONS_Y + 4 * BUTTONS_DOWN, 13 * COLUMN };
    case ITEM_QUIT:
        return (Place){
            panel_offers(PAGE_CONTROLS, ITEM_TITLE) ? QUIT_X : TEXT_X, BUTTONS_Y + 4 * BUTTONS_DOWN, 9 * COLUMN
        };
    case ITEM_YES:
        return (Place){ SAVED_ANSWERS_X, SAVED_YES_Y, 3 * COLUMN };
    case ITEM_NO:
        return (Place){ SAVED_ANSWERS_X, SAVED_NO_Y, 3 * COLUMN };
    default:
        return (Place){ TEXT_X, ROWS_Y + (int)item * ROWS_DOWN, ROW_WIDE };
    }
}

int panel_left(PauseItem item)
{
    return item_place(item).x;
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
    bool is_short = page == PAGE_CONTROLS && !any_controls();
    int above = is_short ? LETTER_DOTS : 1, row_high = is_short ? SHORT_DOWN : ROWS_DOWN;
    int across, down;

    if (screen.dot_wide <= 0 || screen.dot_high <= 0) {
        return ITEM_NONE;
    }
    across = (int)floorf((x - screen.left) / screen.dot_wide);
    down = (int)floorf((y - screen.top) / screen.dot_high);
    for (unsigned item = 0; item < ITEMS; item++) {
        Place place = item_place((PauseItem)item);

        if (panel_offers(page, (PauseItem)item) && across >= place.x - HAND_WIDE && across < place.x + place.wide
            && down >= place.y - above && down < place.y - above + row_high) {
            return (PauseItem)item;
        }
    }
    return ITEM_NONE;
}

/* ---- drawing ---- */

/* What a row says: the job the game's own button layout gives the action's button. */
static const char *action_name(unsigned action)
{
    Buttons works_as = MenuPadsWork(action_button(action));

    for (unsigned other = 0; other < ACTIONS; other++) {
        if (action_button(other) == works_as) {
            return in_words(&action_names[other]);
        }
    }
    return in_words(&action_names[action]);
}

/* A key whose name the game has no letters for goes by its number. */
static void draw_row(ArtScreen *screen, unsigned action, const PauseShows *shows)
{
    Place place = item_place((PauseItem)action);
    char key[24];

    controls_name(shows->player, (Action)action, key, sizeof key);
    if (!art_has_letters(key)) {
        snprintf(key, sizeof key, "Key %u", (unsigned)bindings[shows->player].keys[action]);
    }
    if (shows->asks_for_key && (unsigned)shows->chosen == action) {
        snprintf(key, sizeof key, "...");
    }
    art_text(screen, place.x, place.y, action_name(action), LETTERS_1_BLUE);
    art_text(screen, KEYS_X, place.y, key, LETTERS_WHITE);
}

/* Of two things to choose from the one in force is white and the other grey, as everywhere in Config. */
static void draw_choice(ArtScreen *screen, int x, int y, const char *text, bool in_force)
{
    art_text(screen, x, y, text, in_force ? LETTERS_WHITE : LETTERS_1_GREY);
}

/* What the upper window has to say just now; NULL: nothing. */
static const char *what_it_says(const PauseShows *shows)
{
    if (shows->asks_for_key) {
        return in_words(settings_has_window() ? &text_press : &text_press_button);
    }
    if (shows->says != SAYS_NOTHING) {
        return in_words(&words[shows->says]);
    }
    return shows->asks_again != ITEM_NONE ? in_words(&text_not_saved) : NULL;
}

/* The upper window: whose controls these are, or what is asked. */
static void draw_players(ArtScreen *screen, const PauseShows *shows)
{
    const char *says = what_it_says(shows);

    if (says != NULL) {
        art_text(screen, TEXT_X, PLAYERS_Y, says, LETTERS_WHITE);
        return;
    }
    for (unsigned player = 0; player < PLAYERS; player++) {
        PauseItem item = (PauseItem)(ITEM_PLAYER_1 + player);

        if (panel_offers(PAGE_CONTROLS, item)) {
            draw_choice(screen, item_place(item).x, PLAYERS_Y, in_words(&item_names[item]), shows->player == player);
        }
    }
}

/* Each language's name in its own letters. */
static void draw_languages(ArtScreen *screen, Place place)
{
    bool japanese = language_show(false);

    draw_choice(screen, place.x, place.y, in_words(&item_names[ITEM_LANGUAGE]), !japanese);
    (void)language_show(true);
    draw_choice(screen, SECOND_X, place.y, in_words(&text_japanese), japanese);
    (void)language_show(japanese);
}

static void draw_buttons(ArtScreen *screen, const PauseShows *shows)
{
    for (unsigned item = ITEM_RESUME; item <= ITEM_QUIT; item++) {
        const char *name = in_words(&item_names[item]);
        Place place = item_place((PauseItem)item);

        if (!panel_offers(PAGE_CONTROLS, (PauseItem)item)) {
            continue;
        }
        if (item == ITEM_LOAD) {
            draw_choice(screen, place.x, place.y, name, quick_save_can_load());
        } else if (item == ITEM_WINDOW) {
            draw_choice(screen, place.x, place.y, name, settings_full_screen());
            draw_choice(screen, SECOND_X, place.y, in_words(&text_windowed), !settings_full_screen());
        } else if (item == ITEM_LANGUAGE) {
            draw_languages(screen, place);
        } else {
            art_text(screen, place.x, place.y,
                     (PauseItem)item == shows->asks_again ? in_words(&text_really) : name, LETTERS_WHITE);
        }
    }
}

static void draw_short(ArtScreen *screen, const PauseShows *shows)
{
    const char *says = what_it_says(shows);
    MenuBox box = { short_heading_box.x, SHORT_BOX_Y, short_heading_box.width, 0 };

    box.height = (u8)(short_line_of(ITEM_QUIT + 1) * SHORT_ROWS);
    art_window(screen, &short_heading_box, -SHORT_HIGHER);
    art_window(screen, &box, -SHORT_HIGHER);
    art_text(screen, SHORT_X, SHORT_HEADING_Y, says != NULL ? says : in_words(&text_heading),
             says != NULL ? LETTERS_WHITE : LETTERS_1_BLUE);
    draw_buttons(screen, shows);
}

static void draw_screen(ArtScreen *screen, const PauseShows *shows)
{
    Place chosen = item_place(shows->chosen);

    art_clear(screen);
    if (shows->page != PAGE_CONTROLS) {
        saved_draw(screen, quick_save_game(), shows->page);
        if (panel_offers(shows->page, shows->chosen)) {
            art_hand(screen, chosen.x, chosen.y);
        }
        return;
    }
    if (!any_controls()) {
        draw_short(screen, shows);
        art_hand(screen, chosen.x, chosen.y);
        return;
    }
    art_window(screen, &players_box, -HIGHER);
    art_window(screen, &heading_box, -HIGHER);
    art_window(screen, &rows_box, -HIGHER);
    art_window(screen, &buttons_box, -HIGHER);
    art_text(screen, HEADING_X, PLAYERS_Y, in_words(&text_heading), LETTERS_1_BLUE);
    draw_players(screen, shows);
    for (unsigned action = 0; action < ACTIONS; action++) {
        draw_row(screen, action, shows);
    }
    draw_buttons(screen, shows);
    art_hand(screen, chosen.x, chosen.y);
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
