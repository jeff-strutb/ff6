/* The colour added to the picture or taken from it, line by line: a tint, the window's shading, soft edges. */
#include "data/field_frame_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

enum { ALL_LAYERS = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_4 | SHOW_SPRITES };

/* A line's mathematics: for which layers and which way, and whether with the line's colour alone or with the second
   screen, where that shows anything. */
typedef struct LineMath { LayerMath math; bool colour_alone; } LineMath;

static ColourParts grey(u8 shade)
{
    return (ColourParts){ shade, shade, shade };
}

/* The window's background grows lighter towards its upper edge and darker towards the lower one. */
static LineMath shade_window(int step, int line, ColourParts *colour)
{
    int middle = (2 * step - 1) * BAND_LINES / 2;

    if (step > WINDOW_STEPS) {
        line = line * WINDOW_LINES / (2 * middle);
        step = WINDOW_STEPS;
        middle = WINDOW_LINES / 2;
    }
    *colour = grey(window_shades[step - 1][line]);
    return (LineMath){ { .subtract = line >= middle, .layers = SHOW_1 }, .colour_alone = true };
}

/* The tint's strength in its own parts of the light, and nothing in the others. */
static ColourParts tint_colour(void)
{
    u8 shade = screen_tint.strength / 8;

    return (ColourParts){
        .red = screen_tint.parts & TINT_RED ? shade : 0,
        .green = screen_tint.parts & TINT_GREEN ? shade : 0,
        .blue = screen_tint.parts & TINT_BLUE ? shade : 0
    };
}

/* Where the picture ends early its first and last 16 lines are darkened, the more the nearer the edge. */
static bool on_soft_edge(int line, u8 *shade)
{
    enum { EDGE_LINES = 16 };
    int map_line = line - MAP_FIRST_LINE, from_top = line - field_cut.top;

    if (!field_text_below() || map_line >= SHORT_MAP_LINES) {
        return false;
    }
    if (from_top >= 0 && from_top < EDGE_LINES) {
        *shade = soft_edge_shades[from_top];
        return true;
    }
    if (map_line >= SHORT_MAP_LINES - EDGE_LINES) {
        *shade = soft_edge_shades[SHORT_MAP_LINES - 1 - map_line];
        return true;
    }
    return false;
}

/* A line that no window shades: the map's own mathematics with the tint, a soft edge, or nothing under the picture. */
static LineMath shade_picture(int line, ColourParts *colour)
{
    u8 shade;

    if (on_soft_edge(line, &shade)) {
        *colour = grey(shade);
        return (LineMath){ { .subtract = true, .layers = ALL_LAYERS }, .colour_alone = true };
    }
    *colour = tint_colour();
    if (field_text_below() && line >= MAP_FIRST_LINE + SHORT_MAP_LINES) {
        return (LineMath){ 0 };
    }
    return (LineMath){ layer_math, .colour_alone = false };
}

/* What is done with one line, and the colour for it. */
static LineMath shade_line(LinePart here, int line, ColourParts *colour)
{
    enum { TITLE_STEP = 3 };            /* a map's name is shaded as a window of five bands, cut off after four */
    LineMath how;

    switch (here.part) {
    case PART_WINDOW:
        return shade_window(message_window.drawn_step, here.line, colour);
    case PART_TITLE:
        return shade_window(TITLE_STEP, here.line, colour);
    case PART_TEXT_ONLY:
        how = shade_picture(line, colour);
        return field_text_below() ? how : (LineMath){ 0 };
    case PART_TEXT_BELOW:
    case PART_BLACK:
    case PART_MAP:
        break;
    }
    return shade_picture(line, colour);
}

/* The fields of a line's mathematics, for the middle of the lines or for their sides. */
typedef struct MathLines { s32 *fixed, *alone, *subtract, *half, *layers; } MathLines;

static MathLines math_lines(s32 *(*lines)(nshvc_line_field field))
{
    return (MathLines){
        .fixed = lines(NSHVC_LINE_FIXED), .alone = lines(NSHVC_LINE_USE_FIXED), .subtract = lines(NSHVC_LINE_SUBTRACT),
        .half = lines(NSHVC_LINE_HALF), .layers = lines(NSHVC_LINE_BLEND_LAYERS)
    };
}

static void put_math(const MathLines *to, int line, LinePart here)
{
    ColourParts colour = { 0, 0, 0 };
    LineMath how = shade_line(here, line, &colour);

    to->fixed[line] = colour.red | colour.green << 5 | colour.blue << 10;
    to->alone[line] = how.colour_alone;
    to->subtract[line] = how.math.subtract;
    to->half[line] = how.math.half;
    to->layers[line] = how.math.layers;
}

/*
 * @routine C0:3C33 FieldFixedColourPointersInit
 * @routine C0:3C50 FieldFixedColourSetsInit
 * @routine C0:3D9F FieldColourMathPointersInit
 * @routine C0:3DBC FieldColourMathSetsInit
 * WHAT IT DOES: Gives every line of the picture its colour and what is done with it: the map's own mathematics with the
 * tint, the shading of the dialogue window at each of its sizes, and the soft edges of a picture that ends early.
 */
void FieldColourLines(void)
{
    MathLines middle = math_lines(picture_lines_tall), sides = math_lines(picture_lines_beside);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        put_math(&middle, line, field_line_part(line));
        put_math(&sides, line, field_line_part_beside(line));
    }
}
