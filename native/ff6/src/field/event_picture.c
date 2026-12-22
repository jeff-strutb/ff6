/* event_picture.c: event commands for things drawn over the map: a picture, a shape of light, spare sprites. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

bool beam_on;
u8 beam_object;

/*
 * @routine C0:B130 EventHideSpareSprites
 * WHAT IT DOES: Event command 0xA2: takes away the four sprites that follow the map outside of any object.
 */
EventTurn EventHideSpareSprites(const u8 *operand)
{
    (void)operand;
    MapHideOverlaySprites();
    return EventNextCommand(1);
}

/*
 * @routine C0:B394 EventChoosePicture
 * WHAT IT DOES: Event command 0xE7: chooses the picture of a character that the next map brings.
 */
EventTurn EventChoosePicture(const u8 *operand)
{
    portrait_number = operand[0];
    return EventNextCommand(2);
}

/*
 * @routine C0:BA09 EventLightOff
 * WHAT IT DOES: Event command 0xA6: takes away the shape of light around an object.
 */
EventTurn EventLightOff(const u8 *operand)
{
    (void)operand;
    beam_on = false;
    FieldLightClear();
    return EventNextCommand(1);
}

/*
 * @routine C0:BA14 EventLightOn
 * WHAT IT DOES: Event command 0xA7: has a turning shape of light drawn around an object.
 */
EventTurn EventLightOn(const u8 *operand)
{
    beam_on = true;
    beam_object = operand[0];
    return EventNextCommand(2);
}
