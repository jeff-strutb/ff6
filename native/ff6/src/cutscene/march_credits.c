/* march_credits.c: the credits shown over the march: which page is due, and writing it into the text layer's map. */
#include "cutscene/scenes.h"

enum { LETTERS_ROW = 0 };

/*
 * @routine F0:5EDF CutsceneCreditsCentre
 * WHAT IT DOES: Moves each of the four lines of text half a letter to the right or not, so that they stand in the
 * middle.
 */
static void CutsceneCreditsCentre(const u8 shift[CREDITS_LINES])
{
    static const u8 last_lines[CREDITS_LINES] = { 38, 54, 70, SCREEN_LINES - 1 };   /* of each line of text */
    s32 *across = picture_lines(NSHVC_LINE_SCROLL_X + LAYER_3);
    unsigned line = 0;

    for (unsigned text = 0; text < CREDITS_LINES; text++) {
        for (; line <= last_lines[text]; line++) {
            across[line] = -1 - shift[text];
        }
    }
}

/*
 * @routine F0:5E8B CutsceneCreditsWritePage
 * WHAT IT DOES: Writes a page of credits into the text layer's map, over what is there.
 */
static void CutsceneCreditsWritePage(const CreditsPage *page)
{
    CutsceneCreditsCentre(page->shift);
    for (u16 i = 0; i < page->count; i++) {
        const PlacedLetter *letter = &credits_letters_placed[page->first + i];

        map_put(&credits_map, letter->x, letter->y, letter->cell);
    }
}

/*
 * @routine F0:5CE2 CutsceneCreditsTask
 * @routine F0:5CEA CutsceneCreditsStart
 * @routine F0:5CFC CutsceneCreditsStep
 * WHAT IT DOES: The task that shows the credits, page after page, and fades each in and out.
 * HOW: The pages come in threes: a heading for one frame, its names with it for 139, and for one frame an empty page
 * that wipes both. The colours start to fade in when a page has one frame left, and to black when it has 32.
 */
bool CutsceneCreditsTask(SceneTask *task)
{
    enum { FRAMES_TO_FADE = 32 };

    if (task->state == 0) {
        task->state = 1;
        CutscenePicturesBegin(task, LIST_CREDITS);
    }
    if (task->play.frames == 1) {
        CutsceneFadeStart(1, LETTERS_ROW, COLOURS_CREDITS);
    }
    if (task->play.frames == FRAMES_TO_FADE) {
        CutsceneFadeStart(1, LETTERS_ROW, COLOURS_BLACK);
    }
    if (task->play.frames == FRAMES_HOLD) {
        return false;
    }
    CutsceneCreditsWritePage(&credits_pages[CutscenePicturesStep(task)]);
    return true;
}
