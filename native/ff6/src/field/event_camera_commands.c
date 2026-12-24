/* event_camera_commands.c: event commands that hold the camera and set the layers scrolling by themselves. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"

bool camera_held;
u8 pan_target_x;

/*
 * @routine C0:9D0E EventHoldCamera
 * WHAT IT DOES: Event command 0x38: the picture no longer follows the leader but the camera object.
 */
EventTurn EventHoldCamera(const u8 *operand)
{
    (void)operand;
    camera_held = true;
    return EventNextCommand(1);
}

/*
 * @routine C0:9D16 EventReleaseCamera
 * WHAT IT DOES: Event command 0x39: the picture follows the leader again.
 */
EventTurn EventReleaseCamera(const u8 *operand)
{
    (void)operand;
    camera_held = false;
    return EventNextCommand(1);
}

/*
 * @routine C0:A838 EventScrollLayer1
 * @routine C0:A8CE EventScrollLayer2
 * @routine C0:A964 EventScrollLayer3
 * @routine C0:A881 EventScrollLayer1Exact
 * @routine C0:A917 EventScrollLayer2Exact
 * @routine C0:A9AD EventScrollLayer3Exact
 * WHAT IT DOES: Event commands 0x5D to 0x5F and 0x70 to 0x72: set layer 1, 2 or 3 scrolling at a steady speed, across
 * and down.
 * HOW: The script's speeds, signed, are sixteenths of a dot a frame. To the left and up only the second three are
 * exact; the first three are 15 parts of 256 of a dot slower. The scripts stop the layers after so many frames, and
 * were made with these speeds: Figaro Castle's wing is home after just four tiles, and with exact ones it ran on.
 */
EventTurn EventScrollLayer(const u8 *operand)
{
    enum { FIRST = 0x5D, FIRST_OF_SECOND_THREE = 0x70, SPEED_UNIT = 16, SLOWER = 15 };
    u8 number = event_script[event_place];
    bool exact = number >= FIRST_OF_SECOND_THREE;
    unsigned layer = exact ? number - FIRST_OF_SECOND_THREE : number - FIRST;
    int across = (s8)operand[0] * SPEED_UNIT, down = (s8)operand[1] * SPEED_UNIT;

    across += across < 0 && !exact ? SLOWER : 0;
    down += down < 0 && !exact ? SLOWER : 0;
    pan_speed[layer] = (LayerSpeed){ (s16)across, (s16)down };
    return EventNextCommand(3);
}
