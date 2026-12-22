/* Event commands for things drawn over the map: a picture, a shape of light, spare sprites. */
#include "ff6.h"

enum { OBJECT_SIZE = 0x29 };

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

/*
 * @routine C0:B130 EventHideSpareSprites
 * WHAT IT DOES: Event command $A2: takes away the four sprites that follow the map outside of
 * any object.
 * HOW: Clears their tile numbers; a sprite with tile 0 is not drawn.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventHideSpareSprites(void)
{
    u16 left = MapHideOverlaySprites();

    return next_command(left, 1);
}

/*
 * @routine C0:B394 EventChoosePicture
 * WHAT IT DOES: Event command $E7: chooses the picture of a character that the next map brings.
 * HOW: Leaves its number at $0795, where the loading of the map looks for it.
 * WAITS: no.
 * Entry: acc goes on; the picture in $EB. Exit: what the event loop hands back.
 */
u16 EventChoosePicture(u16 acc)
{
    wr8(portrait_number, rd8(event_parameters));
    return next_command(acc, 2);
}

/*
 * @routine C0:BA09 EventLightOff
 * WHAT IT DOES: Event command $A6: takes away the shape of light around an object.
 * HOW: Clears the flag for it and wipes the window table that drew it.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventLightOff(u16 acc)
{
    wr8(beam_on, 0);
    FieldLightClear(acc);
    return next_command(acc, 1);
}

/*
 * @routine C0:BA14 EventLightOn
 * WHAT IT DOES: Event command $A7: has a turning shape of light drawn around an object.
 * HOW: Sets the flag for it and notes the object's offset, its number times 41 by the
 * hardware multiplier.
 * WAITS: no.
 * Entry: acc goes on; the object in $EB. Exit: what the event loop hands back.
 */
u16 EventLightOn(u16 acc)
{
    wr8(beam_on, 1);
    wr8(WRMPYA, rd8(event_parameters));
    wr8(WRMPYB, OBJECT_SIZE);
    wr16(beam_object, rd16(RDMPYL));
    return next_command(acc, 2);
}
