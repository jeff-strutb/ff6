/* Shades between the steps of a gradient. */
#include "video/shades.h"

/* A run of lines with the same step has that step in its middle, and where two runs meet the shade is halfway between
   theirs. The outermost runs may be far longer than the others: there the shade comes to its step in as many lines as
   half the run beside has, and stays. With `to_nothing` the last run goes on to 0. */
void shade_between(const u8 *steps, int count, int parts, bool to_nothing, float *shade)
{
    int before = 0;                     /* how many lines the run before has; 0: there is none */

    for (int start = 0, end; start < count; before = end - start, start = end) {
        int step = steps[start], after = 0;
        float half, middle;

        for (end = start + 1; end < count && steps[end] == step; end++) {
        }
        while (end + after < count && steps[end + after] == steps[end]) {
            after++;
        }
        half = (float)(end - start) / 2;
        middle = (float)start + half;
        for (int i = start * parts; i < end * parts; i++) {
            float at = ((float)i + 0.5f) / (float)parts;
            bool upper = at < middle;
            int beside = upper ? before : after;
            float from_edge = upper ? at - (float)start : (float)end - at, reach = half, edge = (float)step;

            if (beside != 0) {
                edge = (float)(step + steps[upper ? start - 1 : end]) / 2;
                if ((upper ? after : before) == 0 && reach > (float)beside / 2) {
                    reach = (float)beside / 2;
                }
            } else if (!upper && to_nothing) {
                edge = 0;
            }
            shade[i] = from_edge < reach ? edge + ((float)step - edge) * from_edge / reach : (float)step;
        }
    }
}

void shades_between(const u16 *lines, int count, int parts, bool to_nothing, float *shades[SHADE_PARTS])
{
    u8 steps[SHADE_LINES_MOST];

    for (unsigned part = 0; part < SHADE_PARTS; part++) {
        for (int line = 0; line < count; line++) {
            steps[line] = lines[line] >> 5 * part & SHADE_PART;
        }
        shade_between(steps, count, parts, to_nothing, shades[part]);
    }
}

u32 shade_colour(float red, float green, float blue)
{
    const float scale = 255.0f / SHADE_PART;

    return (u32)(red * scale + 0.5f) << 16 | (u32)(green * scale + 0.5f) << 8 | (u32)(blue * scale + 0.5f);
}
