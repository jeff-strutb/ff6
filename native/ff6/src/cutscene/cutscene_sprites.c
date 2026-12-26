/* cutscene_sprites.c: the cutscene tasks' pictures: lists of pictures over time, and pictures made of sprites. */
#include "cutscene/scenes.h"

u8 cutscene_sprites_used;

/* What comes again round the screen: so many screens each way. A picture is wide or tall, and has never all of them. */
enum { SCREENS_AROUND = 4, SCREEN_ROUND = 256 };
static Sprite side_sprites[SPRITES * SCREENS_AROUND * 4];

/*
 * @routine F0:74B7 CutsceneSpritesClear
 * WHAT IT DOES: Hides all sprites.
 */
void CutsceneSpritesClear(void)
{
    cutscene_sprites_used = 0;
    picture.side_sprites = side_sprites;
    picture.side_sprite_count = 0;
    CutsceneSpritesHideRest();
}

/*
 * @routine F0:768F CutsceneSpritesHideRest
 * WHAT IT DOES: Hides the sprites that no task used in this frame.
 */
void CutsceneSpritesHideRest(void)
{
    for (unsigned i = cutscene_sprites_used; i < SPRITES; i++) {
        picture.sprites[i].shown = false;
    }
}

/*
 * @routine F0:755F CutscenePicturesBegin
 * WHAT IT DOES: Starts a task's list from its first entry.
 */
void CutscenePicturesBegin(SceneTask *task, CutsceneList list)
{
    task->play.list = cutscene_list(list);
    task->play.at = 0;
    task->play.frames = task->play.list[0].frames;
}

/*
 * @routine F0:7593 CutscenePicturesStep
 * @routine F0:75CA CutscenePicturesFrames
 * @routine F0:5FEF CutsceneWalkerBobNext
 * @routine F0:601B CutsceneWalkerBobFrames
 * WHAT IT DOES: Moves a task's list on by a frame and gives what it shows now.
 * HOW: The first step of an entry already counts one of its frames, so an entry shows for as many steps as it says.
 */
u16 CutscenePicturesStep(SceneTask *task)
{
    ScenePlay *play = &task->play;

    while (play->frames == 0 || play->frames == FRAMES_AGAIN) {
        play->at = play->frames == 0 ? (u8)(play->at + 1) : 0;
        play->frames = play->list[play->at].frames;
    }
    if (play->frames != FRAMES_HOLD) {
        play->frames--;
    }
    return play->list[play->at].shown;
}

static bool in_picture(const Sprite *sprite)
{
    return sprite->x + picture.sprite_large > picture_first_column() && sprite->x <= picture_last_column()
           && sprite->y + picture.sprite_large > picture_first_line() && sprite->y <= picture_last_line();
}

/* Shows a sprite again at the same place of every screen round the game's own, those that are seen. */
static void show_around(const Sprite *shown)
{
    for (int down = -SCREENS_AROUND; down <= SCREENS_AROUND; down++) {
        for (int across = -SCREENS_AROUND; across <= SCREENS_AROUND; across++) {
            Sprite sprite = *shown;

            sprite.x = (s16)(sprite.x + across * SCREEN_ROUND);
            sprite.y = (s16)(sprite.y + down * SCREEN_ROUND);
            if ((across != 0 || down != 0) && in_picture(&sprite) && picture.side_sprite_count < COUNT(side_sprites)) {
                side_sprites[picture.side_sprite_count++] = sprite;
            }
        }
    }
}

/*
 * @routine F0:75DA CutscenePictureDraw
 * @routine F0:765D CutscenePiecePlace
 * WHAT IT DOES: Adds the sprites of a picture at a place to the frame's sprites, while there are any left.
 * HOW: Places go round at 256 dots both ways, so what leaves on one side comes in on the other: the snow falls for
 * ever that way. A sprite that begins below the screen's lines reaches in from above. A task that has the whole of a
 * wide picture for its place does not go round.
 */
static void CutscenePictureDraw(const SceneTask *task, const ScenePicture *shown)
{
    u8 x = (u8)(task->x >> 8), y = (u8)(task->y >> 8);

    for (u16 i = 0; i < shown->count && cutscene_sprites_used < SPRITES; i++) {
        const ScenePiece *piece = &picture_pieces[shown->first + i];
        u8 across = (u8)(x + piece->x);
        u8 down = (u8)(y + piece->y);

        picture.sprites[cutscene_sprites_used++] = (Sprite){
            .x = task->in_whole_picture ? (s16)(task->across + (s8)piece->x) : across,
            .y = (s16)(down < SCREEN_LINES ? down : down - 256), .tile = piece->tile,
            .palette = piece->palette, .priority = piece->priority, .hflip = piece->hflip, .vflip = piece->vflip,
            .large = piece->large, .shown = true
        };
        if (task->everywhere) {
            show_around(&picture.sprites[cutscene_sprites_used - 1]);
        }
    }
}

/*
 * @routine F0:758D CutsceneTaskDraw
 * WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
 */
void CutsceneTaskDraw(SceneTask *task)
{
    u16 shown = CutscenePicturesStep(task);

    CutscenePictureDraw(task, &sprite_pictures[shown]);
}

/*
 * @routine F0:76DB CutscenePictureTask
 * @routine F0:76E3 CutscenePictureTaskBegin
 * @routine F0:76EB CutscenePictureTaskRun
 * WHAT IT DOES: The plain task of something that moves and shows its pictures: the title's sprite texts, the march's
 * snowflakes, the flashes along the crack. It is over when all such tasks are told to end.
 */
static bool CutscenePictureTask(SceneTask *task)
{
    if (cutscene_pictures_over) {
        return false;
    }
    task->x = (u16)(task->x + task->speed_x);
    task->y = (u16)(task->y + task->speed_y);
    CutsceneTaskDraw(task);
    return true;
}

/* Starts such a task with its list of pictures. */
SceneTask *CutscenePictureStart(CutsceneList list)
{
    SceneTask *task = CutsceneTaskStart(GROUP_FRONT, CutscenePictureTask);

    CutscenePicturesBegin(task, list);
    return task;
}
