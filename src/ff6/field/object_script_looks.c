/* Object script commands for how an object looks and is shown. */
#include "ff6.h"

enum { OBJECT_SIZE = 0x29, CHARACTERS = 16, SHOWN = 0x80, NOBODY = 0xFF };

/* Byte n of the command being carried out. */
static u8 command_byte(u16 n)
{
    return rd8(rd24(field_scratch_pointer) + n);
}

static void face(u16 object, u8 direction, u8 picture)
{
    wr8(object_facing + object, direction);
    wr8(object_pose + object, picture);
}

/* The object's number, its offset divided by the size of an object. */
static u16 object_number(u16 object)
{
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_SIZE);
    return rd16(RDDIVL);
}

/* Layer 2 of 3 for one half of the object. */
static void middle_layer(u32 half)
{
    wr8(half, (rd8(half) & 0xCF) | 0x20);
}

/*
 * @routine C0:787B ObjectCmdWalkPicturesOn
 * WHAT IT DOES: Script command $C6: sets bit 0 of the object's $0868, moving pictures while it walks.
 * HOW: Sets the bit, then the next command.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdWalkPicturesOn(u16 object)
{
    set8(object_look + object, 0x01);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7886 ObjectCmdWalkPicturesOff
 * WHAT IT DOES: Script command $C7: clears bit 0 of the object's $0868 again.
 * HOW: Clears the bit, then the next command.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdWalkPicturesOff(u16 object)
{
    clear8(object_look + object, 0x01);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7891 ObjectCmdSetLayer
 * WHAT IT DOES: Script command $C8: fixes the layer the object is drawn in, whatever the ground.
 * HOW: The byte after the command goes to bits 1 and 2 of $0868; 0 lets the ground decide.
 * It is not cut to two bits.
 * WAITS: no.
 * Entry: the object at $DA. Exit: A.
 */
u16 ObjectCmdSetLayer(void)
{
    u16 object;
    u8 flags;

    wr8(field_scratch_1, (u8)(command_byte(1) << 1));
    object = rd16(current_object);
    flags = rd8(object_look + object) & 0xF9;
    wr8(object_look + object, flags | rd8(field_scratch_1));
    (void)ObjectScriptStep(object);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:78AB ObjectCmdFaceUp
 * WHAT IT DOES: Script command $CC: the object turns up.
 * HOW: Direction 0 and its standing picture.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdFaceUp(u16 object)
{
    face(object, 0, 0x04);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:78B7 ObjectCmdFaceRight
 * WHAT IT DOES: Script command $CD: the object turns right.
 * HOW: Direction 1; the picture is the left one with bit 6 set, which mirrors it.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdFaceRight(u16 object)
{
    face(object, 1, 0x47);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:78C4 ObjectCmdFaceDown
 * WHAT IT DOES: Script command $CE: the object turns down.
 * HOW: Direction 2 and its standing picture.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdFaceDown(u16 object)
{
    face(object, 2, 0x01);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:78D1 ObjectCmdFaceLeft
 * WHAT IT DOES: Script command $CF: the object turns left.
 * HOW: Direction 3 and its standing picture.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdFaceLeft(u16 object)
{
    face(object, 3, 0x07);
    return ObjectScriptNext(object);
}

/*
 * @routine C0:78DE ObjectCmdShow
 * WHAT IT DOES: Script command $D0: shows the object.
 * HOW: Sets bit 7 of $0867, lets the ground decide the layer again and puts both halves in
 * the middle one. A character's flags in the party data are changed too. Original bug: if
 * the object is shown already, the way out pulls a register that was never pushed, and the
 * return address is lost; here the script simply goes on.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdShow(u16 object)
{
    u8 flags = rd8(object_flags + object);

    if (!(flags & SHOWN)) {
        u16 number;

        wr8(object_flags + object, flags | SHOWN);
        clear8(object_look + object, 0x06);
        middle_layer(object_upper_attributes + object);
        middle_layer(object_lower_attributes + object);
        number = object_number(object);
        if (number < CHARACTERS) {
            set8(character_flags + number, SHOWN);
        }
    }
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7928 ObjectCmdHide
 * WHAT IT DOES: Script command $D1: hides the object.
 * HOW: Clears bit 7 of $0867, both its present and its kept way of moving, and its mark in the map
 * of who stands where. A character's flags in the party data are changed too.
 * WAITS: no.
 * Entry: the object. Exit: A.
 */
u16 ObjectCmdHide(u16 object)
{
    u16 number;

    clear8(object_flags + object, SHOWN);
    wr8(object_movement_kept + object, 0);
    clear8(object_movement + object, 0x0F);
    wr8(object_on_tile + rd16(object_tile_x + object), NOBODY);
    number = object_number(object);
    if (number < CHARACTERS) {
        clear8(character_flags + number, SHOWN);
    }
    return ObjectScriptNext(object);
}

/*
 * @routine C0:7A05 ObjectCmdSetVehicle
 * WHAT IT DOES: Script command $C9: sets the top three bits of the object's $0868, what it rides.
 * HOW: Takes them from the byte after the command and only adds them; none is cleared.
 * WAITS: no.
 * Entry: the object at $DA. Exit: A.
 */
u16 ObjectCmdSetVehicle(void)
{
    u16 object;
    u8 flags;

    wr8(field_scratch_1, command_byte(1) & 0xE0);
    object = rd16(current_object);
    flags = rd8(object_look + object);
    wr8(object_look + object, flags | rd8(field_scratch_1));
    (void)ObjectScriptStep(object);
    return ObjectScriptNext(object);
}
