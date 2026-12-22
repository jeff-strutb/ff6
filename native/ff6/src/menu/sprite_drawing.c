/* sprite_drawing.c: the menu's sprites: a task's picture turned into sprites on the screen. */
#include "menu/menu_core.h"

static unsigned sprites_used;           /* in the frame that is being built */

void menu_sprites_begin(void)
{
    sprites_used = 0;
}

/* The frame of its list of pictures that a task is at. */
static const MenuFrame *present_frame(const MenuTask *task)
{
    return &task->pictures->frames[task->pictures->lists[task->list] + task->frame];
}

/*
 * @routine C3:1263 MenuSpriteStepFrames
 * WHAT IT DOES: Takes from the list how long the present picture stays.
 */
void MenuSpriteStepFrames(MenuTask *task)
{
    task->frames_left = present_frame(task)->frames;
}

/* A place in a picture that shows more than the game's own screen: it goes round so far out that nothing is seen to. */
static s16 go_round(s32 place, int first, int last)
{
    enum { ROUND = 256, OUTSIDE = 32 };         /* outside: as far as a sprite can be from the edge it comes in at */
    int round = last - first + 1 + OUTSIDE > ROUND ? last - first + 1 + OUTSIDE : ROUND;
    int from_first = (place - (first - OUTSIDE)) % round;

    return (s16)(first - OUTSIDE + (from_first < 0 ? from_first + round : from_first));
}

/*
 * @routine C3:12FC MenuSpritePiece
 * WHAT IT DOES: Works out one sprite of a picture: its place on the screen, its tile and its look.
 * HOW: Places go round at 256 both ways, so nothing comes in halfway from the left; from row 240 on it hangs in from
 * above. A mirrored task mirrors each sprite in its own place. In a picture that shows more than the screen, places go
 * round beyond its edges.
 */
static void MenuSpritePiece(const MenuTask *task, const MenuPiece *piece)
{
    enum { ROUND = 256, FROM_ABOVE = 240 };
    s32 x = piece->x + menu_task_x(task);
    s32 y = piece->y + menu_task_y(task);

    if (task->with_layer) {
        x -= picture.layer[LAYER_1].scroll_x;
    }
    if (picture.wide) {
        x = go_round(x, picture_first_column(), picture_last_column());
        y = go_round(y, picture_first_line(), picture_last_line());
    } else {
        x = (u8)x;
        y = (u8)y >= FROM_ABOVE ? (u8)y - ROUND : (u8)y;
    }
    picture.sprites[sprites_used++] = (Sprite){
        .x = (s16)x,
        .y = (s16)y,
        .tile = piece->tile,
        .palette = task->own_palette ? task->palette : piece->palette,
        .priority = piece->priority,
        .hflip = task->turned || piece->hflip,
        .vflip = piece->vflip,
        .large = piece->large,
        .shown = true
    };
}

/*
 * @routine C3:1273 MenuSpriteDraw
 * WHAT IT DOES: Puts the picture a task's list is at on the screen, as far as there are sprites left.
 */
void MenuSpriteDraw(const MenuTask *task)
{
    const MenuPicture *shown = &task->pictures->pictures[present_frame(task)->picture];

    for (unsigned i = 0; i < shown->count && sprites_used < SPRITES; i++) {
        MenuSpritePiece(task, &task->pictures->pieces[shown->first + i]);
    }
}

/*
 * @routine C3:1338 MenuSpritesHideRest
 * WHAT IT DOES: Hides the sprites that no task used in this frame.
 */
void MenuSpritesHideRest(void)
{
    for (unsigned i = sprites_used; i < SPRITES; i++) {
        picture.sprites[i].shown = false;
    }
}
