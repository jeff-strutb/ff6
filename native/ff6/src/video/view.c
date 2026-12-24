/* view.c: how many columns or rows the window has room for (view.h). */
#include <math.h>

#include "nshvc/nshvc.h"
#include "video/picture.h"
#include "video/view.h"

View view;

int view_rows_of(float pixels)
{
    return view.high <= 0 ? 0 : (int)ceilf(pixels * (float)(SCREEN_LINES + 2 * view.margin_rows) / (float)view.high);
}

/* Without a window, or with one put away, the view stays as it was. */
bool view_follow_window(void)
{
    const float middle = 4.0f / 3.0f, narrowest = 8.0f / 7.0f;
    nshvc_display window = nshvc_display_info();
    View before = view;
    float shape;
    int margin = 0, margin_rows = 0, high = window.height;

    if (window.width <= 0 || window.height <= 0) {
        return false;
    }
    shape = (float)window.width / (float)window.height;
    if (shape < narrowest) {
        shape = narrowest;
        high = (int)((float)window.width / narrowest + 0.5f);
    }
    if (shape >= middle) {
        margin = (int)((shape / middle - 1.0f) * (SCREEN_WIDTH / 2) + 0.5f);
    } else {
        margin_rows = (int)((middle / shape - 1.0f) * (SCREEN_LINES / 2) + 0.5f);
    }
    if (margin > MARGIN_MOST) {
        margin = MARGIN_MOST;
        shape = 0;
    }
    view = (View){
        .margin = (s16)margin, .margin_rows = (s16)margin_rows, .shape = shape,
        .top = (window.height - high) / 2, .high = high
    };
    return view.margin != before.margin || view.margin_rows != before.margin_rows || view.shape != before.shape;
}
