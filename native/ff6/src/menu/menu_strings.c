/* menu_strings.c: letters and windows written into the menu's maps. */
#include <stdio.h>

#include "data/data.h"
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

void menu_texts_bind(MenuTexts *texts, const char *name, u32 count)
{
    char section[64];

    texts->texts = data_section(name, sizeof *texts->texts, count, NULL);
    snprintf(section, sizeof section, "%s_letters", name);
    texts->letters = data_section(section, sizeof *texts->letters, 0, NULL);
}

static void put_letter(MenuPlace place, u8 letter, u8 colour)
{
    map_put(&menu_maps[place.layer], place.x, place.y, (Cell){ .tile = letter, .palette = colour, .priority = 1 });
}

/*
 * @routine C3:02FF MenuText
 * WHAT IT DOES: Writes a text into a map, up to its 0.
 */
void MenuText(MenuPlace place, const u8 *letters, u8 colour)
{
    for (; *letters != 0; letters++) {
        put_letter(place, *letters, colour);
        place.x++;
    }
}

/*
 * @routine_jp C3:032C MenuTextTall
 * WHAT IT DOES: Writes a Japanese text into a map, two tiles to a letter: the kana below and its voicing mark, or a
 * blank, above it.
 * HOW: The voiced kana have letters of their own that no tile shows: they stand for a plain kana and a mark.
 */
void MenuTextTall(MenuPlace place, const u8 *letters, u8 colour)
{
    enum { NEXT_LINE = 0x01, VOICED = 0x20, HALF_VOICED = 0x49, PLAIN = 0x53 };
    enum { MARK_VOICED = 0x51, MARK_HALF_VOICED = 0x52, VOICED_TO_PLAIN = 0x40, HALF_VOICED_TO_PLAIN = 0x17 };
    u8 first = place.x;

    for (; *letters != 0; letters++) {
        u8 letter = *letters;
        u8 mark = LETTER_EMPTY;

        if (letter == NEXT_LINE) {
            place.x = first;
            place.y += 2;
            continue;
        }
        if (letter >= HALF_VOICED && letter < PLAIN) {
            mark = MARK_HALF_VOICED;
            letter += HALF_VOICED_TO_PLAIN;
        } else if (letter >= VOICED && letter < HALF_VOICED) {
            mark = MARK_VOICED;
            letter += VOICED_TO_PLAIN;
        }
        put_letter(place, mark, colour);
        put_letter(MENU_PLACE(place.layer, place.x, place.y + 1), letter, colour);
        place.x++;
    }
}

/*
 * @routine C3:02F9 MenuTextHere
 * WHAT IT DOES: Writes a text of a set at its own place.
 */
void MenuTextHere(const MenuTexts *set, unsigned n, u8 colour)
{
    const PlacedText *text = &set->texts[n];
    MenuPlace place = MENU_PLACE(text->layer, text->x, text->y);
    const u8 *letters = &set->letters[text->first];

    if (text->tall) {
        MenuTextTall(place, letters, colour);
        return;
    }
    MenuText(place, letters, colour);
}

/* A window's tile by its use, in menu_frame_tiles. */
enum {
    FRAME_INSIDE = 0, FRAME_TOP = 16, FRAME_BOTTOM = 18, FRAME_SIDES_ODD = 20, FRAME_SIDES_EVEN = 22,
    FRAME_CORNERS_ABOVE = 24, FRAME_CORNERS_BELOW = 26
};

static MenuFrameLook frame_look;

static Cell frame_cell(unsigned use)
{
    static const struct { u16 tiles; u8 palette; } looks[] = {
        [FRAME_OWN] = { WINDOWS_OWN, 7 }, [FRAME_SAVED_1] = { WINDOWS_SAVED_1, 6 },
        [FRAME_SAVED_2] = { WINDOWS_SAVED_2, 5 }, [FRAME_SAVED_3] = { WINDOWS_SAVED_3, 4 }
    };

    return (Cell){
        .tile = (u16)(looks[frame_look].tiles + menu_frame_tiles[use]), .palette = looks[frame_look].palette
    };
}

static void put_frame_tile(unsigned x, unsigned y, unsigned use)
{
    map_put(&menu_maps[LAYER_2], x, y, frame_cell(use));
}

/* The pattern stands as inside a window that begins at the menu's first column and row. */
static void put_ground(void)
{
    enum { INSIDE_FROM = 2 };

    for (unsigned y = 0; y < SIDE_GROUND_CELLS; y++) {
        for (unsigned x = 0; x < SIDE_GROUND_CELLS; x++) {
            unsigned row = (y + INSIDE_FROM) % SIDE_GROUND_CELLS, column = (x + INSIDE_FROM) % SIDE_GROUND_CELLS;

            picture.side_ground[y][x] = frame_cell(FRAME_INSIDE + row * SIDE_GROUND_CELLS + column);
        }
    }
}

void menu_ground_at_sides(void)
{
    MenuFrameTiles(FRAME_OWN);
    picture.side_ground_on = true;
    picture.side_picture = NULL;
}

/*
 * @routine C3:0326 MenuFrameTilesOrText
 * @routine_jp C3:03A9 MenuFrameTiles
 * WHAT IT DOES: Chooses whose design the windows drawn from now on have, and the ground round them.
 */
void MenuFrameTiles(MenuFrameLook look)
{
    frame_look = look;
    put_ground();
}

/*
 * @routine C3:0428 MenuWindowLine
 * @routine C3:0402 MenuWindowRepeatFour
 * @routine C3:0408 MenuWindowRepeatTwo
 * WHAT IT DOES: Draws one line of a window: left tile, the tiles between, right tile.
 */
static void MenuWindowLine(const MenuBox *box, unsigned y, unsigned ends, unsigned between, unsigned repeats)
{
    put_frame_tile(box->x, y, ends);
    for (unsigned across = 0; across < box->width; across++) {
        put_frame_tile(box->x + 1u + across, y, between + across % repeats);
    }
    put_frame_tile(box->x + 1u + box->width, y, ends + 1);
}

/*
 * @routine C3:0345 MenuWindow
 * @routine C3:0341 MenuWindowHere
 * @routine C3:0375 MenuWindowLines
 * @routine C3:03A3 MenuWindowTop
 * @routine C3:03BB MenuWindowBottom
 * @routine C3:03D1 MenuWindowLineFirst
 * @routine C3:03DB MenuWindowLineSecond
 * @routine C3:03E8 MenuWindowLineThird
 * @routine C3:03F5 MenuWindowLineFourth
 * @routine C3:040E MenuWindowSidesOdd
 * @routine C3:041B MenuWindowSidesEven
 * WHAT IT DOES: Draws a window with its frame and pattern into layer 2's map. The pattern repeats every four tiles both
 * ways, the edges every two.
 */
void MenuWindow(const MenuBox *box)
{
    enum { PATTERN = 4, EDGE = 2 };

    MenuWindowLine(box, box->y, FRAME_CORNERS_ABOVE, FRAME_TOP, EDGE);
    for (unsigned line = 0; line < box->height; line++) {
        MenuWindowLine(box, box->y + 1u + line, line % 2 == 0 ? FRAME_SIDES_ODD : FRAME_SIDES_EVEN,
                       FRAME_INSIDE + line % PATTERN * PATTERN, PATTERN);
    }
    MenuWindowLine(box, box->y + 1u + box->height, FRAME_CORNERS_BELOW, FRAME_BOTTOM, EDGE);
}
