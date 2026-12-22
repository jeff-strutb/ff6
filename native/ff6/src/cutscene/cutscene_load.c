/* cutscene_load.c: the doors to the four scenes, for the field's events (cutscene.h). */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"

/*
 * @routine C2:6803 CutsceneDoorFirst
 * @routine C2:680C CutsceneRunFirst
 * WHAT IT DOES: Shows the title scene.
 */
Flow CutsceneDoorFirst(void)
{
    return CutsceneTitleRun();
}

/*
 * @routine C2:6800 CutsceneDoorSecond
 * @routine C2:6813 CutsceneRunSecond
 * WHAT IT DOES: Shows the march with the credits.
 */
Flow CutsceneDoorSecond(void)
{
    return CutsceneMarchRun();
}

/*
 * @routine C2:6806 CutsceneDoorThird
 * @routine C2:681A CutsceneRunThird
 * WHAT IT DOES: Shows the scene with the shrinking picture.
 */
Flow CutsceneDoorThird(void)
{
    return CutsceneShrinkRun();
}

/*
 * @routine C2:6809 CutsceneDoorFourth
 * @routine C2:6821 CutsceneRunFourth
 * WHAT IT DOES: Shows the scene with the body that breaks in two.
 */
Flow CutsceneDoorFourth(void)
{
    return CutsceneSplitScene();
}
