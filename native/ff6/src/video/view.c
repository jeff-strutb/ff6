/* view.c: how many columns the window has room for (view.h). */
#include "nshvc/nshvc.h"
#include "video/picture.h"
#include "video/view.h"

View view;

/* Without a window, or with one put away, the view stays as it was. */
void view_follow_window(void)
{
    enum { COUNTED = 0x2000 };          /* places are counted in 16 bits: a window 86 times as wide as it is high */
    const float narrowest = 4.0f / 3.0f;
    nshvc_display window = nshvc_display_info();
    float shape;
    int margin;

    if (window.width <= 0 || window.height <= 0) {
        return;
    }
    shape = (float)window.width / (float)window.height;
    if (shape < narrowest) {
        shape = narrowest;
    }
    margin = (int)((shape / narrowest - 1.0f) * (SCREEN_WIDTH / 2) + 0.5f);
    if (margin > COUNTED) {
        margin = COUNTED;
        shape = 0;
    }
    view = (View){ .margin = (s16)margin, .shape = shape };
}
