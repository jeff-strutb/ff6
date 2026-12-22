/* The light on the map, line by line: the outline that the lamp, the beam and the searchlights leave. */
#include "field/field_frame.h"

LightEdge light_edges[MAP_LINES];

/*
 * @routine C0:3B9B FieldShapeShowCopy
 * WHAT IT DOES: Shows the outline of the light as it was drawn last. Lines of the dialogue window and of a map's name
 * are light from edge to edge.
 */
void FieldShapeShowCopy(void)
{
    s32 *left = picture_lines(NSHVC_LINE_WIN2_LEFT);
    s32 *right = picture_lines(NSHVC_LINE_WIN2_RIGHT);

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        LightEdge edge = { .left = 0, .right = SCREEN_WIDTH - 1 };

        switch (field_line_part(line).part) {
        case PART_BLACK:
            edge = (LightEdge){ .left = SCREEN_WIDTH - 1, .right = 0 };
            break;
        case PART_MAP:
        case PART_TEXT_BELOW:
            edge = light_edges[line - MAP_FIRST_LINE];
            break;
        case PART_WINDOW:
        case PART_TEXT_ONLY:
        case PART_TITLE:
            break;
        }
        left[line] = edge.left;
        right[line] = edge.right;
    }
}

/*
 * @routine C0:3BFF FieldShapeSetsInit
 * WHAT IT DOES: Makes all of the map light.
 */
void FieldShapeSetsInit(void)
{
    for (unsigned line = 0; line < MAP_LINES; line++) {
        light_edges[line] = (LightEdge){ .left = 0, .right = SCREEN_WIDTH - 1 };
    }
}
