/* The menu's portraits on their way to video memory: which picture, which colours, and an empty one. */
#include "ff6.h"

/*
 * A portrait is 25 tiles of 32 bytes. The table at C3:6F1B says where each one starts from
 * ED:1D00 on, the one at C3:6F00 which of the palettes from ED:5860 on it has.
 */
enum { PORTRAIT_BYTES = 0x0320, PORTRAIT_WORDS = 0x0190, PORTRAITS_BANK = 0xED };

/* The empty portrait in work RAM. */
enum { EMPTY_PORTRAIT = 0x9F51, WORK_BANK = 0x7E };

/* Places in video memory for the picture of the member shown and for a second one. */
enum { FIRST_PLACE = 0x2600, SECOND_PLACE = 0x2800 };

enum { STATE_IMP = 0x20, PORTRAIT_IMP = 0x0F };

/* The portrait that goes with a character's record: the imp's, or his own. Character 1 keeps
   his own whatever picture he has on the map. */
static u8 portrait_of(u16 record)
{
    enum { ALWAYS_HIMSELF = 1 };
    u8 who;

    if (rd8(menu_send_first_to + record) & STATE_IMP) {
        return PORTRAIT_IMP;
    }
    who = rd8(zero_word + record);
    if (who == ALWAYS_HIMSELF) {
        return who;
    }
    return rd8(zero_word + 1 + record);
}

/* The second request for the vertical blank: from where. */
static void send_portrait(u8 portrait)
{
    u16 offset = rd16(portrait_tile_offsets + (u32)(portrait << 1));

    wr16(menu_send_second_from, (u16)(offset + PTR(portraits)));
}

/* Which place the hand is on when groups are formed: its number, the 16 that come before the
   groups, and the group shown first. */
static u8 hand_slot(void)
{
    bool c = false;
    u8 slot = rd8(menu_hand_number);

    slot = add8(slot, rd8(menu_list_first_row), &c);
    return add8(slot, rd8(menu_list_page_rows), &c);
}

/*
 * @routine C3:6DF8 MenuSendTile
 * WHAT IT DOES: Copies one tile of 32 bytes to video memory.
 * HOW: Sixteen words from the pointer at $EB to where the video address stands. It is used for
 * the characters' map pictures.
 * WAITS: no; the screen is off.
 * Entry: 24-bit pointer at $EB. Exit: nothing.
 */
void MenuSendTile(void)
{
    enum { TILE_BYTES = 0x20 };
    u16 at = rd16(zero_word);

    do {
        wr16(VMDATAL, rd16(rd24(menu_scratch_address_2) + at));
        at = (u16)(at + 2);
    } while (at != TILE_BYTES);
}

/*
 * @routine C3:6E67 MenuSendSpriteTiles
 * WHAT IT DOES: Copies the tiles of the menu's own sprites to video memory.
 * HOW: $1400 bytes from ED:5AC0 to word address $2000.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: the word address, $2000.
 */
u16 MenuSendSpriteTiles(void)
{
    enum { TILES_PLACE = 0x2000, TILES_BYTES = 0x1400 };
    u16 at;

    wr16(VMADDL, TILES_PLACE);
    at = rd16(zero_word);
    do {
        wr16(VMDATAL, rd16(menu_sprite_tiles + at));
        at = (u16)(at + 2);
    } while (at != TILES_BYTES);
    return TILES_PLACE;
}

/*
 * @routine C3:6E82 MenuSendPortraits
 * WHAT IT DOES: Copies the portraits of all four party members to video memory.
 * HOW: Each member's place comes from C3:6F51, his record from $6D. An imp has the imp's
 * portrait; character 1 always has his own; anyone else has the one of the picture he wears.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendPortraits(void)
{
    enum { MEMBERS = 4 };
    u16 at = rd16(zero_word);

    do {
        u16 record;
        u8 portrait;

        wr16(VMADDL, rd16(portrait_vram_places + at));
        record = rd16(DP(menu_member_records, at));
        portrait = portrait_of(record);
        MenuSendPortrait(rd16(portrait_tile_offsets + (u32)(portrait << 1)));
        at = (u16)(at + 2);
    } while (at != 2 * MEMBERS);
}

/*
 * @routine C3:6EBF MenuAskMemberPortrait
 * WHAT IT DOES: Asks for one party member's portrait to be sent at the vertical blank.
 * HOW: Fills the second request ($19 size, $1B place, $1D from where) with the portrait chosen
 * as for the whole party.
 * WAITS: no.
 * Entry: the member's place in the party at $9C. Exit: nothing.
 */
void MenuAskMemberPortrait(void)
{
    u8 member;

    wr8(menu_send_second_from + 2, PORTRAITS_BANK);
    wr16(menu_send_second_size, PORTRAIT_BYTES);
    member = (u8)(rd8(menu_slide_speed) << 1);
    wr16(menu_send_second_to, rd16(portrait_vram_places + member));
    send_portrait(portrait_of(rd16(DP(menu_member_records, member))));
}

/*
 * @routine C3:7000 MenuSendPortrait
 * WHAT IT DOES: Copies one portrait to video memory.
 * HOW: $190 words from ED:1D00 plus the offset to where the video address stands.
 * WAITS: no; the screen is off.
 * Entry: X is the portrait's offset. Exit: nothing.
 */
void MenuSendPortrait(u16 x)
{
    int i;

    for (i = 0; i < PORTRAIT_WORDS; i++) {
        wr16(VMDATAL, rd16(portraits + x));
        x = (u16)(x + 2);
    }
}

/*
 * @routine C3:7010 MenuClearEmptyPortrait
 * WHAT IT DOES: Makes the empty portrait that is sent for a place with nobody in it.
 * HOW: $320 zero bytes at $7E:9F51 through the work RAM port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearEmptyPortrait(void)
{
    int i;

    wr16(WMADDL, EMPTY_PORTRAIT);
    for (i = 0; i < PORTRAIT_BYTES; i++) {
        wr8(WMDATA, 0);
    }
}

/*
 * @routine C3:7C2F MenuGroupAskPortrait
 * WHAT IT DOES: When groups are formed: asks for the portrait of the character under the hand,
 * or the empty one, to be sent at the vertical blank.
 * HOW: The place is the sum of $4B, $4A and $5A; its character is in the list at $7E:9D89.
 * WAITS: no.
 * Entry: the hand's place. Exit: nothing.
 */
void MenuGroupAskPortrait(void)
{
    u8 who;

    wr16(menu_send_second_to, FIRST_PLACE);
    wr16(menu_send_second_size, PORTRAIT_BYTES);
    who = rd8(menu_list_entries + hand_slot());
    if (who & 0x80) {
        MenuPortraitAskEmpty();
    } else {
        MenuPortraitAskCharacter(who);
    }
}

/*
 * @routine C3:7C4A MenuPortraitAskFirst
 * WHAT IT DOES: Asks for the portrait of the character under the hand, for the first place in
 * video memory.
 * HOW: Sets the place and goes on. Nothing calls it.
 * WAITS: no.
 * Entry: the hand's number at $4B. Exit: nothing.
 */
void MenuPortraitAskFirst(void)
{
    wr16(menu_send_second_to, FIRST_PLACE);
    MenuPortraitAskFromList();
}

/*
 * @routine C3:7C51 MenuPortraitAskSecond
 * WHAT IT DOES: The same for the second place in video memory.
 * HOW: Sets the place and goes on. Nothing calls it.
 * WAITS: no.
 * Entry: the hand's number at $4B. Exit: nothing.
 */
void MenuPortraitAskSecond(void)
{
    wr16(menu_send_second_to, SECOND_PLACE);
    MenuPortraitAskFromList();
}

/*
 * @routine C3:7C58 MenuPortraitAskSecondEmpty
 * WHAT IT DOES: Asks for the empty portrait for the second place in video memory.
 * HOW: Sets the place and goes on. It leaves the size at $19 as it is. Nothing calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPortraitAskSecondEmpty(void)
{
    wr16(menu_send_second_to, SECOND_PLACE);
    MenuPortraitAskEmpty();
}

/*
 * @routine C3:7C5F MenuPortraitAskFromList
 * WHAT IT DOES: Asks for the portrait of the character under the hand in the list at $7E:9DA9.
 * HOW: Sets the size; an entry with bit 7 set means nobody and gives the empty portrait.
 * WAITS: no.
 * Entry: the hand's number at $4B, the place in video memory at $1B. Exit: nothing.
 */
void MenuPortraitAskFromList(void)
{
    u8 who;

    wr16(menu_send_second_size, PORTRAIT_BYTES);
    who = rd8(group_members + 16 + rd8(menu_hand_number));
    if (who & 0x80) {
        MenuPortraitAskEmpty();
    } else {
        MenuPortraitAskCharacter(who);
    }
}

/*
 * @routine C3:7C6E MenuPortraitAskCharacter
 * WHAT IT DOES: Sets where a character's portrait is sent from.
 * HOW: The record's address comes from C3:6969; the portrait is chosen as for the party.
 * WAITS: no.
 * Entry: A is the character's number. Exit: nothing.
 */
void MenuPortraitAskCharacter(u16 a)
{
    u16 record = rd16(character_record_addresses + W(HI(a), a << 1));

    send_portrait(portrait_of(record));
    wr8(menu_send_second_from + 2, PORTRAITS_BANK);
}

/*
 * @routine C3:7CA4 MenuPortraitAskEmpty
 * WHAT IT DOES: Sets the empty portrait as the one to be sent.
 * HOW: Points the second request at $7E:9F51.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPortraitAskEmpty(void)
{
    wr16(menu_send_second_from, EMPTY_PORTRAIT);
    wr8(menu_send_second_from + 2, WORK_BANK);
}

/*
 * @routine C3:7CAE MenuGroupPortraitColours
 * WHAT IT DOES: When groups are formed: takes the colours of the portrait under the hand.
 * HOW: For a place with nobody in it those of character 0, which do no harm under the empty
 * picture. The colours go to the first sprite palette; the original pushes that offset and the
 * common part pulls it.
 * WAITS: no.
 * Entry: the hand's place. Exit: nothing.
 */
void MenuGroupPortraitColours(void)
{
    u16 palette = rd16(zero_word);
    u8 who = rd8(menu_list_entries + hand_slot());

    if (who & 0x80) {
        who = 0;
    }
    MenuPortraitColours(who, palette);
}

/*
 * @routine C3:7CC3 MenuPortraitColoursFromList
 * WHAT IT DOES: Takes the colours of the portrait under the hand in the list at $7E:9DA9.
 * HOW: As above. Nothing calls it.
 * WAITS: no.
 * Entry: the hand's number at $4B. Exit: nothing.
 */
void MenuPortraitColoursFromList(void)
{
    u16 palette = rd16(zero_word);
    u8 who = rd8(group_members + 16 + rd8(menu_hand_number));

    if (who & 0x80) {
        who = 0;
    }
    MenuPortraitColours(who, palette);
}

/*
 * @routine C3:7CD6 MenuPortraitColours
 * WHAT IT DOES: Copies the 16 colours of a character's portrait into the menu's palette in work RAM.
 * HOW: The portrait's palette number is at C3:6F00, the colours from ED:5860 on. Unlike the
 * choice of the picture this does not look for character 1, so that in disguise he would have
 * the colours of another portrait. $E3 counts the colours.
 * WAITS: no.
 * Entry: A is the character's number; S1 is the offset behind $7E:3149. Exit: nothing.
 */
void MenuPortraitColours(u16 a, u16 s1)
{
    enum { COLOURS = 0x10 };
    u16 to = s1;
    u16 record = rd16(character_record_addresses + W(HI(a), a << 1));
    u16 from;
    u8 portrait;

    wr8(menu_scratch_byte_4, COLOURS);
    if (rd8(menu_send_first_to + record) & STATE_IMP) {
        portrait = PORTRAIT_IMP;
    } else {
        portrait = rd8(zero_word + 1 + record);
    }
    from = (u16)(rd8(portrait_palette_numbers + portrait) << 5);
    do {
        wr16(menu_portrait_colours + to, rd16(portrait_palettes + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    } while (dec8(menu_scratch_byte_4) != 0);
}
