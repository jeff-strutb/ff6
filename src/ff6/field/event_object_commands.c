/*
 * Event commands for one object of the map, and the two routines that turn an
 * event command's object number into the places of that object and character.
 *
 * Objects are 41 byte records from $0867. Numbers 0 to 15 are the characters,
 * 16 to 47 the people of the map, 48 the camera, and 49 to 52 stand for whoever
 * is in the active party's first to fourth place.
 */
#include "ff6.h"

enum {
    OBJECT_SIZE = 41,
    CHARACTER_SIZE = 37,
    CAMERA_OBJECT = 48 * OBJECT_SIZE,
    UNUSED_OBJECT = 49 * OBJECT_SIZE,
    PARTY_PLACE_1 = 0x31,
    CHARACTERS = 16
};

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/* The number of an object, from where its record starts. */
static u8 object_number(u16 object)
{
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_SIZE);
    return rd8(RDDIVL);
}

static u16 record_offset(u8 number, u8 size)
{
    wr8(WRMPYA, number);
    wr8(WRMPYB, size);
    return rd16(RDMPYL);
}

static bool in_active_party(u16 object)
{
    u8 party = rd8(object_flags + object) & 7;
    return party == rd8(party_number);
}

/*
 * @routine C0:9C0B EventStartPartyMemberScript
 * WHAT IT DOES: Event commands $31 to $34: the action list that follows is for the
 * first to fourth member of the active party.
 * HOW: Looks the member's object up in $0803, puts its real number in the command byte
 * at $EA and goes on as for a numbered object. An empty place, or somebody of another
 * party, becomes the unused object 49.
 * WAITS: no.
 * Entry: the command number. Exit: what the script's next commands leave.
 */
u16 EventStartPartyMemberScript(u16 command)
{
    u16 place = W(HI(command), (LO(command) - PARTY_PLACE_1) * 2);
    u16 object = rd16(leader_object + place);

    if (object != CAMERA_OBJECT && in_active_party(object)) {
        wr8(event_command, object_number(object));
        return EventGiveObjectScript(object);
    }
    wr8(event_command, PARTY_PLACE_1);
    return EventGiveObjectScript(UNUSED_OBJECT);
}

/*
 * @routine C0:9C44 EventWaitForObject
 * WHAT IT DOES: Event command $35: holds the script until an object has done its action list.
 * HOW: Leaves the object's number in $E2 and the flag $80 in $E1; the command loop
 * looks at both. A party place is turned into an object number by dividing by 41, with
 * no test for an empty one.
 * WAITS: no; the script is held, not the program.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventWaitForObject(u16 a_in)
{
    u8 who = rd8(event_parameters);

    if (who >= PARTY_PLACE_1) {
        u16 place = W(HI(a_in), (who - PARTY_PLACE_1) * 2);
        who = object_number(rd16(leader_object + place));
    }
    wr8(event_wait_object, who);
    wr8(event_wait_for, 0x80);
    return next_command(a_in, 2);
}

/*
 * @routine C0:9C6F EventObjectSolid
 * WHAT IT DOES: Event command $36: takes the flag $10 from an object, which command $78 sets.
 * HOW: Clears the bit in the byte that also holds how the object is being moved.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectSolid(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    clear8(object_movement + object, 0x10);
    return next_command(a_in, 2);
}

/*
 * @routine C0:9C7F EventObjectPassThrough
 * WHAT IT DOES: Event command $78: gives an object the flag $10, which command $36 takes away.
 * HOW: Sets the bit in the byte that also holds how the object is being moved.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectPassThrough(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    set8(object_movement + object, 0x10);
    return next_command(a_in, 2);
}

/*
 * @routine C0:9C8F EventObjectSetSprite
 * WHAT IT DOES: Event command $37: changes the picture set an object is drawn with.
 * HOW: Writes the object's record and, for the sixteen characters, the saved record too.
 * For an empty party place the object lookup leaves $31 in $EB, and the character
 * lookup then reads that as the party's first place, so its saved picture may change.
 * WAITS: no.
 * Entry: the object and the picture set in the bytes after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventObjectSetSprite(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u16 character;

    wr8(object_picture_set + object, rd8(event_parameters + 1));
    character = EventCharacterOffset(a_in);
    if (character < CHARACTERS * CHARACTER_SIZE) {
        wr8(character_sprite + character, rd8(event_parameters + 1));
    }
    return next_command(a_in, 3);
}

/*
 * @routine C0:9CA9 EventObjectSetPalette
 * WHAT IT DOES: Event command $43: changes the palette an object is drawn with.
 * HOW: Puts the number in bits 1 to 3 of the sprite attributes of its upper and lower half.
 * WAITS: no.
 * Entry: the object and the palette in the bytes after the command. Exit: what the script's
 * next commands leave.
 */
u16 EventObjectSetPalette(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u8 attributes;

    wr8(field_scratch_1, (u8)(rd8(event_parameters + 1) << 1));
    attributes = rd8(object_upper_attributes + object) & 0xF1;
    attributes |= rd8(field_scratch_1);
    wr8(object_upper_attributes + object, attributes);
    attributes = rd8(object_lower_attributes + object) & 0xF1;
    attributes |= rd8(field_scratch_1);
    wr8(object_lower_attributes + object, attributes);
    return next_command(a_in, 3);
}

/*
 * @routine C0:9CCA EventObjectSetVehicle
 * WHAT IT DOES: Event command $44: puts an object on a mount or in a machine, or takes it off.
 * HOW: Bits 5 to 7 of $0868 say which; they are replaced by those of the command.
 * WAITS: no.
 * Entry: the object and the vehicle bits in the bytes after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventObjectSetVehicle(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u8 bits;

    wr8(field_scratch_1, rd8(event_parameters + 1) & 0xE0);
    bits = rd8(object_look + object) & 0x1F;
    bits |= rd8(field_scratch_1);
    wr8(object_look + object, bits);
    return next_command(a_in, 3);
}

/*
 * @routine C0:9DAD EventCharacterOffset
 * WHAT IT DOES: Finds the saved record of the character an event command names.
 * HOW: A party place is turned into a character number through $0803; an empty place or
 * somebody of another party gives number 17, past the real records. The number times 37
 * is the offset.
 * WAITS: no.
 * Entry: the number in $EB. Exit: the offset from $1600.
 */
u16 EventCharacterOffset(u16 a_in)
{
    enum { NOBODY = 17 };
    u8 who = rd8(event_parameters);

    if (who >= PARTY_PLACE_1) {
        u16 place = W(HI(a_in), (who - PARTY_PLACE_1) * 2);
        u16 object = rd16(leader_object + place);

        if (object != CAMERA_OBJECT && in_active_party(object)) {
            who = object_number(object);
        } else {
            who = NOBODY;
        }
    }
    return record_offset(who, CHARACTER_SIZE);
}

/*
 * @routine C0:9DF0 EventObjectOffset
 * WHAT IT DOES: Finds the record of the object an event command names.
 * HOW: A party place is looked up in $0803 and $EB is rewritten with the real object
 * number; an empty place or somebody of another party gives the unused object 49. Any
 * other number is multiplied by 41.
 * WAITS: no.
 * Entry: the number in $EB. Exit: y the offset from $0867; x as it came, or twice the
 * party place if there was one.
 */
struct r_x16_y16 EventObjectOffset(u16 a_in, u16 x_in)
{
    struct r_x16_y16 found;
    u8 who = rd8(event_parameters);

    if (who < PARTY_PLACE_1) {
        found.x = x_in;
        found.y = record_offset(rd8(event_parameters), OBJECT_SIZE);
        return found;
    }
    found.x = W(HI(a_in), (who - PARTY_PLACE_1) * 2);
    found.y = rd16(leader_object + found.x);
    if (found.y != CAMERA_OBJECT && in_active_party(found.y)) {
        wr8(event_parameters, object_number(found.y));
    } else {
        found.y = UNUSED_OBJECT;
        wr8(event_parameters, PARTY_PLACE_1);
    }
    return found;
}

/*
 * @routine C0:9E3C EventObjectCreate
 * WHAT IT DOES: Event command $3D: brings an object into being on the map.
 * HOW: Sets the flag $40 with $80 (shown) cleared, gives it a place in the list of
 * objects to draw, and does the same to the saved flags if it is a character. Nothing
 * happens if it is there already.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectCreate(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u16 a = a_in;

    if (!(rd8(object_flags + object) & 0x40)) {
        u8 number;

        wr8(object_flags + object, (rd8(object_flags + object) & 0x3F) | 0x40);
        a = ObjectTakeSlot(object);
        number = rd8(event_parameters);
        if (number < CHARACTERS) {
            set8(character_flags + W(HI(a), number), 0x40);
        }
    }
    return next_command(a, 2);
}

/*
 * @routine C0:9E67 EventObjectDelete
 * WHAT IT DOES: Event command $3E: takes an object off the map altogether.
 * HOW: Clears its flags $40 and $80, takes it out of the list of objects to draw and out
 * of the party places, frees the tile it stood on, and clears the saved flags if it is
 * a character. Nothing happens if it is not there.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectDelete(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u16 a = a_in;

    if (rd8(object_flags + object) & 0x40) {
        u16 tile;
        u8 number;

        wr8(object_flags + object, rd8(object_flags + object) & 0x3F);
        wr8(object_movement_kept + object, 0);
        a = ObjectGiveUpSlot(0, object);
        ObjectLeavePartyPlace(object);
        tile = rd16(object_tile_x + object);
        wr8(object_on_tile + tile, 0xFF);
        number = rd8(event_parameters);
        if (number < CHARACTERS) {
            u16 character = W(HI(a), number);
            wr8(character_flags + character, rd8(character_flags + character) & 0x3F);
        }
    }
    return next_command(a, 2);
}

/*
 * @routine C0:A2FA EventObjectShow
 * WHAT IT DOES: Event command $41: makes an object that exists visible.
 * HOW: Sets the flag $80, puts both halves of the sprite at priority 2, and sets the
 * saved flag if it is a character. Nothing happens if it is not there or shown already.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectShow(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    if (rd8(object_flags + object) & 0x40) {
        u8 flags = rd8(object_flags + object);

        if (!(flags & 0x80)) {
            u8 number;

            wr8(object_flags + object, flags | 0x80);
            wr8(object_upper_attributes + object, (rd8(object_upper_attributes + object) & 0xCF) | 0x20);
            wr8(object_lower_attributes + object, (rd8(object_lower_attributes + object) & 0xCF) | 0x20);
            number = rd8(event_parameters);
            if (number < CHARACTERS) {
                set8(character_flags + W(HI(a_in), number), 0x80);
            }
        }
    }
    return next_command(a_in, 2);
}

/*
 * @routine C0:A336 EventObjectHide
 * WHAT IT DOES: Event command $42: makes an object invisible.
 * HOW: Clears the flag $80, frees the tile it stood on, stops its movement, and clears
 * the saved flag if it is a character.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectHide(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;
    u16 tile;
    u8 number;

    clear8(object_flags + object, 0x80);
    wr8(object_movement_kept + object, 0);
    tile = rd16(object_tile_x + object);
    wr8(object_on_tile + tile, 0xFF);
    clear8(object_movement + object, 0x0F);
    number = rd8(event_parameters);
    if (number < CHARACTERS) {
        clear8(character_flags + number, 0x80);
    }
    return next_command(0, 2);
}

/*
 * @routine C0:A42A EventObjectSetScript
 * WHAT IT DOES: Event command $7A: changes the event that runs when the party deals with an object.
 * HOW: Stores the three byte offset from CA:0000 in the object's record.
 * WAITS: no.
 * Entry: the object and the offset in the bytes after the command. Exit: what the script's
 * next commands leave.
 */
u16 EventObjectSetScript(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    wr8(object_event + object, rd8(event_parameters + 1));
    wr8(object_event + 1 + object, rd8(event_parameters + 2));
    wr8(object_event + 2 + object, rd8(event_parameters + 3));
    return next_command(a_in, 5);
}

/*
 * @routine C0:A455 EventObjectTouchOn
 * WHAT IT DOES: Event command $7C: gives an object the flag $40, which the code that starts
 * an object's event on contact asks for.
 * HOW: Sets the bit in the byte that also holds how the object is being moved.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectTouchOn(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    set8(object_movement + object, 0x40);
    return next_command(a_in, 2);
}

/*
 * @routine C0:A465 EventObjectTouchOff
 * WHAT IT DOES: Event command $7D: takes away the flag that command $7C sets.
 * HOW: Clears bit $40 of the object's movement byte.
 * WAITS: no.
 * Entry: the object in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventObjectTouchOff(u16 a_in)
{
    u16 object = EventObjectOffset(a_in, 0).y;

    clear8(object_movement + object, 0x40);
    return next_command(a_in, 2);
}
