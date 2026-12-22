/* The light on the map, line by line: the outline that the lamp, the beam and the searchlights leave. */
#include "field/field_frame.h"
#include "field/field_map.h"

static LightEdge edge_rows[LINES_LAST - LINES_FIRST + 1];
LightEdge *const light_edges = &edge_rows[-LINES_FIRST];

static const LightEdge ALL_LIGHT = { .left = PICTURE_LEFT, .right = PICTURE_RIGHT };

/* The line of the light that a line of the picture shows. */
static int light_line_at(int line)
{
    int at = line - MAP_FIRST_LINE - field_slide_down;

    return at < LINES_FIRST ? LINES_FIRST : at > LINES_LAST ? LINES_LAST : at;
}

/* The light on a line, in the picture's columns. */
static LightEdge light_on(LinePart here, int line)
{
    LightEdge edge = ALL_LIGHT;

    switch (here.part) {
    case PART_BLACK:
        edge = (LightEdge){ .left = 1, .right = 0 };
        break;
    case PART_MAP:
    case PART_TEXT_BELOW:
        edge = light_edges[light_line_at(line)];
        if (edge.left != ALL_LIGHT.left || edge.right != ALL_LIGHT.right) {
            edge = (LightEdge){ (s16)(edge.left + field_slide), (s16)(edge.right + field_slide) };
        }
        break;
    case PART_WINDOW:
    case PART_TEXT_ONLY:
    case PART_TITLE:
        break;
    }
    return edge;
}

/*
 * @routine C0:3B9B FieldShapeShowCopy
 * WHAT IT DOES: Shows the outline of the light as it was drawn last, and cuts off what is not to be seen at the sides.
 * Lines of the dialogue window and of a map's name are light from edge to edge.
 */
void FieldShapeShowCopy(void)
{
    s32 *cut_left = picture_lines_tall(NSHVC_LINE_WIN1_LEFT);
    s32 *cut_right = picture_lines_tall(NSHVC_LINE_WIN1_RIGHT);
    s32 *left = picture_lines_tall(NSHVC_LINE_WIN2_LEFT);
    s32 *right = picture_lines_tall(NSHVC_LINE_WIN2_RIGHT);
    s32 *left_beside = picture_lines_beside(NSHVC_LINE_WIN2_LEFT);
    s32 *right_beside = picture_lines_beside(NSHVC_LINE_WIN2_RIGHT);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        LinePart here = field_line_part(line);
        LightEdge edge = light_on(here, line);
        LightEdge beside = light_on(field_line_part_beside(line), line);
        /* a window stands in the middle, wherever the map does */
        bool window = here.part != PART_MAP && here.part != PART_BLACK;

        left[line] = edge.left;
        right[line] = edge.right;
        left_beside[line] = beside.left;
        right_beside[line] = beside.right;
        cut_left[line] = window && field_cut.left > MIDDLE_LEFT ? MIDDLE_LEFT : field_cut.left;
        cut_right[line] = window && field_cut.right < MIDDLE_RIGHT ? MIDDLE_RIGHT : field_cut.right;
    }
}

/*
 * @routine C0:3BFF FieldShapeSetsInit
 * WHAT IT DOES: Makes all of the map light.
 */
void FieldShapeSetsInit(void)
{
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        light_edges[line] = ALL_LIGHT;
    }
}
