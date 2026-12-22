/* The characters' map objects: their flags kept with the party data, and the table of object offsets. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 0x29, /* bytes to an object */
    CHARACTERS = 16,    /* the first objects are the characters */
    TABLE_END = 49 * 2, /* 48 objects and the camera, a word each */
    OWN_BITS = 0x18     /* the bits of the party data that objects do not have */
};

/*
 * @routine C0:7077 ObjectLoadCharacterFlags
 * WHAT IT DOES: Gives the sixteen character objects the flags (shown, present, party
 * number) that the party data keeps for them.
 * HOW: Copies the byte at $1850 of each character to $0867 of its object; objects are
 * $29 bytes apart. Counting starts from the zero word at $00.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 ObjectLoadCharacterFlags(void)
{
    u16 object = rd16(zero_word);
    u16 character;

    for (character = object; character != CHARACTERS; character++) {
        wr8(object_flags + object, rd8(character_flags + character));
        object = (u16)(object + OBJECT_SIZE);
    }
    return 0;
}

/*
 * @routine C0:7091 ObjectSaveCharacterFlags
 * WHAT IT DOES: Puts the flags of the sixteen character objects back in the party data.
 * HOW: The reverse of ObjectLoadCharacterFlags, but bits 3 and 4 of the party data
 * are its own and stay as they are.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 ObjectSaveCharacterFlags(void)
{
    u16 object = rd16(zero_word);
    u16 character;

    for (character = object; character != CHARACTERS; character++) {
        u8 kept;

        wr8(field_scratch_1, rd8(object_flags + object) & (u8)~OWN_BITS);
        kept = rd8(character_flags + character) & OWN_BITS;
        wr8(character_flags + character, kept | rd8(field_scratch_1));
        object = (u16)(object + OBJECT_SIZE);
    }
    return 0;
}

/*
 * @routine C0:70B6 ObjectBuildOffsetTable
 * WHAT IT DOES: Fills the table that turns an object's number into its offset.
 * HOW: 49 words at $0799, number times $29, worked out by the multiplier. The numbers
 * are used doubled, so that they index the words.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 ObjectBuildOffsetTable(void)
{
    u16 twice;

    wr8(WRMPYA, OBJECT_SIZE);
    for (twice = rd16(zero_word); twice != TABLE_END; twice = (u16)(twice + 2)) {
        wr8(WRMPYB, LO(twice) >> 1);
        wr16(object_offsets + twice, rd16(RDMPYL));
    }
    return 0;
}
