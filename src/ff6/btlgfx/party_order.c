/*
 * Battle scene commands that make a character come or go. The operand is the character's number,
 * with bit 7 set when he goes. $8F points into the scene's script.
 */
#include "ff6.h"

enum { MEMBERS = 4, NOBODY = 0xFFFF, GOES = 0x80 };

/* The command's operand. */
static u8 operand(u16 at)
{
    return rd8(rd24(scene_script_pointer) + at);
}

/*
 * @routine C2:BA27 BattleGfxFindSceneCharacter
 * WHAT IT DOES: Finds which member of the party the character of a scene command is.
 * HOW: Compares the operand without its bit 7 with the characters' numbers at $2EC6, 32
 * bytes apart, and counts at $12.
 * WAITS: no.
 * Entry: nothing. Exit: true if he is there, with the member at $12 and A his number; else
 * A is $80. Y is 1, the operand's place.
 */
struct r_a16_y16_c BattleGfxFindSceneCharacter(void)
{
    enum { RECORD = 0x20 };
    u8 number;

    wr8(display_scratch_1, operand(1) & 0x7F);
    wr8(display_scratch_2, 0);
    for (u16 i = 0; i != MEMBERS * RECORD; i += RECORD) {
        number = rd8(display_scratch_1);
        if (number == rd8(member_character + i)) {
            return (struct r_a16_y16_c){number, 1, true};
        }
        inc8(display_scratch_2);
    }
    return (struct r_a16_y16_c){MEMBERS * RECORD, 1, false};
}

/* The line of the party window that lists a member, MEMBERS if none does. */
static u16 line_of(u8 member)
{
    u16 line;

    for (line = 0; line != MEMBERS; line++) {
        if (rd8(party_window_order + line) == member) {
            break;
        }
    }
    return line;
}

/* Writes the four entries at $14 to the emptied order, without the unused ones between. */
static void close_ranks(void)
{
    u16 to = 0;
    u8 member;

    for (u16 from = 0; from != MEMBERS; from++) {
        member = rd8(display_scratch_3 + from);
        if ((member & 0x80) == 0) {
            wr8(party_window_order + to, member);
            to++;
        }
    }
}

/* Takes a member off the party window's order. */
static void leave_order(void)
{
    u16 line;

    wr16(display_scratch_3, rd16(party_window_order));
    wr16(display_scratch_4, rd16(party_window_order + 2));
    line = line_of(rd8(display_scratch_2));
    if (line == MEMBERS) {
        return;
    }
    wr8(display_scratch_3 + line, 0xFF);
    wr16(party_window_order, NOBODY);
    wr16(party_window_order + 2, NOBODY);
    close_ranks();
}

/* Puts a member into the party window's order, which then goes by the members' numbers. */
static void join_order(void)
{
    u8 member;

    if (line_of(rd8(display_scratch_2)) != MEMBERS) {
        return;
    }
    wr16(display_scratch_3, NOBODY);
    wr16(display_scratch_4, NOBODY);
    for (u16 line = 0; line != MEMBERS; line++) {
        member = rd8(party_window_order + line);
        if ((member & 0x80) == 0) {
            wr8(display_scratch_3 + member, member);
        }
    }
    member = rd8(display_scratch_2);
    wr8(display_scratch_3 + member, member);
    wr16(party_window_order, NOBODY);
    wr16(party_window_order + 2, NOBODY);
    close_ranks();
}

/*
 * @routine C2:BA4B BattleGfxSceneListCharacter
 * WHAT IT DOES: Scene command: puts a character into the party window's list or takes him out.
 * HOW: The list at $64D6 is worked over by way of $14, and the drawn names at $5B95 are
 * blanked. Nothing changes in the list if he is not in the party, or is listed already, or is
 * to go and is not listed.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxSceneListCharacter(void)
{
    enum { NAME_BYTES = 0x0070, EMPTY_TILE = 0x21FF };
    struct r_a16_y16_c found = BattleGfxFindSceneCharacter();

    if (found.c) {
        if ((operand(found.y) & GOES) != 0) {
            leave_order();
        } else {
            join_order();
        }
    }
    inc16(scene_script_pointer);
    for (u16 i = 0; i != NAME_BYTES; i += 2) {
        wr16(drawn_party_names + i, EMPTY_TILE);
    }
    return 0;
}

/*
 * @routine C2:BAE2 BattleGfxSceneShowCharacter
 * WHAT IT DOES: Scene command: asks for a character to be shown in the battle or to be taken
 * away.
 * HOW: The member's bit, from C1:1A01, goes into $2F4E for coming, or into $2F4C for going,
 * and then his byte at $4001 becomes $FF as well. Nothing is done if he is not in the party.
 * WAITS: no.
 * Entry: nothing. Exit: the last value.
 */
u16 BattleGfxSceneShowCharacter(void)
{
    struct r_a16_y16_c found = BattleGfxFindSceneCharacter();
    u8 member, mask;
    u16 last = found.a;

    if (found.c) {
        member = rd8(display_scratch_2);
        wr8(display_scratch_2, rd8(number_bits + member));
        if ((operand(found.y) & GOES) != 0) {
            mask = rd8(members_to_leave);
            mask |= rd8(display_scratch_2);
            wr8(members_to_leave, mask);
            wr8(menu_queue_place + member, 0xFF);
            last = 0xFF;
        } else {
            mask = rd8(members_to_come);
            mask |= rd8(display_scratch_2);
            wr8(members_to_come, mask);
            last = mask;
        }
    }
    inc16(scene_script_pointer);
    return last;
}
