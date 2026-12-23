/* The colour bars of the settings: taking a colour apart, changing it, putting it to use. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

enum { PART_MOST = 31, WINDOW_COLOURS = 7 };

/* The parts of a colour, each 0 to 31, from the top bar down. */
typedef struct ColourParts { u8 red, green, blue; } ColourParts;

/* The colour the bars change: the letters', or one of the window design's. */
static u16 *colour_under_bars(void)
{
    Settings *settings = &game.settings;

    if (settings->colour_changed == 0) {
        return &settings->text_colour;
    }
    return &settings->window_colours[settings->window_design][settings->colour_changed - 1];
}

/*
 * @routine C3:41FE MenuColourTakeApart
 * WHAT IT DOES: Takes a colour apart.
 */
static ColourParts take_apart(u16 colour)
{
    return (ColourParts){ .red = colour & 0x1F, .green = colour >> 5 & 0x1F, .blue = colour >> 10 & 0x1F };
}

/*
 * @routine C3:4221 MenuColourPutTogether
 * WHAT IT DOES: Makes a colour of its parts.
 */
static u16 put_together(ColourParts parts)
{
    return (u16)(parts.red | parts.green << 5 | parts.blue << 10);
}

/* Left or right for one part of the colour; it stops at 0 and at 31. */
static void step_part(u8 *part)
{
    if (buttons.repeating & BUTTON_RIGHT) {
        if (*part != PART_MOST) {
            (*part)++;
        }
    } else if (*part != 0) {
        (*part)--;
    }
}

/*
 * @routine C3:3F99 MenuLetterColourSet
 * WHAT IT DOES: Gives the menu's letters the colour the player has chosen, which stands in three palettes' places.
 */
void MenuLetterColourSet(void)
{
    static const u8 places[] = { 3, 21, 23 };

    for (unsigned n = 0; n < sizeof places; n++) {
        picture.colours[places[n]] = game.settings.text_colour;
    }
}

/*
 * @routine C3:3FAD MenuWindowColoursRefresh
 * WHAT IT DOES: Shows the seven colours of the window design in use.
 */
static void show_window_colours(void)
{
    enum { COLOURS_OWN_WINDOW = COLOURS_WINDOWS + 3 * 16 + 1 };
    const Settings *settings = &game.settings;

    for (unsigned n = 0; n < WINDOW_COLOURS; n++) {
        picture.colours[COLOURS_OWN_WINDOW + n] = settings->window_colours[settings->window_design][n];
    }
}

/*
 * @routine C3:3FC4 MenuConfigSetColour
 * WHAT IT DOES: Puts the changed colour among the player's settings and on the screen.
 */
static void set_colour(ColourParts parts)
{
    *colour_under_bars() = put_together(parts);
    if (game.settings.colour_changed != 0) {
        show_window_colours();
    } else {
        MenuLetterColourSet();
    }
    MenuConfigShowColour();
}

/*
 * @routine C3:3F3C MenuConfigChangeRed
 * WHAT IT DOES: Changes the red part of the colour under the bars.
 */
void MenuConfigChangeRed(void)
{
    ColourParts parts = take_apart(*colour_under_bars());

    step_part(&parts.red);
    set_colour(parts);
}

/*
 * @routine C3:3F5B MenuConfigChangeGreen
 * WHAT IT DOES: Changes the green part of the colour under the bars.
 */
void MenuConfigChangeGreen(void)
{
    ColourParts parts = take_apart(*colour_under_bars());

    step_part(&parts.green);
    set_colour(parts);
}

/*
 * @routine C3:3F7A MenuConfigChangeBlue
 * WHAT IT DOES: Changes the blue part of the colour under the bars.
 */
void MenuConfigChangeBlue(void)
{
    ColourParts parts = take_apart(*colour_under_bars());

    step_part(&parts.blue);
    set_colour(parts);
}

bool MenuConfigTouchBar(u8 bar, u8 value)
{
    ColourParts parts = take_apart(*colour_under_bars());
    u8 *part = bar == 0 ? &parts.red : bar == 1 ? &parts.green : &parts.blue;

    if (*part == value) {
        return false;
    }
    *part = value;
    set_colour(parts);
    return true;
}

/*
 * @routine C3:4276 MenuConfigBar
 * @routine C3:423D MenuConfigBarRed
 * @routine C3:4250 MenuConfigBarGreen
 * @routine C3:4263 MenuConfigBarBlue
 * WHAT IT DOES: Draws one colour bar and its number.
 * HOW: A full tile for every four, and one more for what is left over, which may be none.
 */
static void draw_bar(u8 line, u8 value)
{
    enum { NUMBER_COLUMN = 16, BAR_COLUMN = 19, FIRST_ROW = 51, ROWS_APART = 2 };
    enum { TILES_A_REST = 2, LETTERS_BARS = 4 };
    const int TILE_FULL = VER(0xF8, 0x18);
    const int TILE_REST = VER(0xF0, 0x10);
    enum { VALUE_A_TILE = 4, MOST_TILES = PART_MOST / VALUE_A_TILE + 1 };
    u8 row = (u8)(FIRST_ROW + ROWS_APART * line);
    u8 tiles[MOST_TILES + 1] = { 0 };
    unsigned full = value / VALUE_A_TILE;

    MenuNumber(MENU_PLACE(LAYER_1, NUMBER_COLUMN, row), value, 2, LETTERS_WHITE);
    for (unsigned n = 0; n < full; n++) {
        tiles[n] = TILE_FULL;
    }
    tiles[full] = (u8)(TILE_REST + TILES_A_REST * (value % VALUE_A_TILE));
    MenuText(MENU_PLACE(LAYER_1, BAR_COLUMN, row), tiles, LETTERS_BARS);
}

/*
 * @routine C3:41C3 MenuConfigShowColour
 * WHAT IT DOES: Draws the three bars for the colour that is chosen for change.
 */
void MenuConfigShowColour(void)
{
    ColourParts parts = take_apart(*colour_under_bars());

    MenuConfigColourBarFrames();
    draw_bar(0, parts.red);
    draw_bar(1, parts.green);
    draw_bar(2, parts.blue);
}
