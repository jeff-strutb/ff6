/* Battle animations: the second family of script commands, those that touch the battle at large. */
#include "ff6.h"

enum { MEMBERS_END = 0x80, MEMBER_SIZE = 0x20 };

/* The byte `at` places after the number of the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Steps the script over the bytes a command has used. */
static void skip_bytes(u16 count)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + count));
}

/*
 * @routine C2:C081 BattleGfxScriptExtraCommand
 * WHAT IT DOES: Carries out one of eighteen more script commands.
 * HOW: The byte the script pointer is at is the number; a table of routines does the rest.
 * WAITS: as the command does.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxScriptExtraCommand(u16 a)
{
    u16 command = W(HI(a), (u8)(script_byte(0) << 1));
    u16 left = BattleGfxScriptExtraTable(command, command);

    return (struct r_a16_x16){ left, rd16(animation_slot) };
}

/*
 * @routine C2:C0B0 BattleGfxScriptHoldStatusPictures
 * WHAT IT DOES: Script command: from here on the members' figures do not follow their
 * status, and the battle cannot be run from.
 * HOW: Sets bit 0 of $2F4B, which those routines look at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptHoldStatusPictures(void)
{
    set8(battle_song_options, 1);
}

/*
 * @routine C2:C0B9 BattleGfxScriptShowCharacter
 * WHAT IT DOES: Script command: lets a character who was out of sight be seen.
 * HOW: Looks up where in the party the character is and sets his bit at $6192. If he is not
 * there the first member is taken.
 * WAITS: no.
 * Entry: nothing. Exit: the new mask.
 */
u16 BattleGfxScriptShowCharacter(void)
{
    u16 member = BattleGfxFindCharacter(script_byte(1));
    u8 shown = rd8(number_bits + member);

    shown |= rd8(members_seen);
    wr8(members_seen, shown);
    skip_bytes(1);
    return W(HI(member), shown);
}

/*
 * @routine C2:C0D2 BattleGfxFindCharacter
 * WHAT IT DOES: Finds where in the party a character stands.
 * HOW: Compares his number with $2EC6 of each of the four records, 32 bytes apart.
 * WAITS: no.
 * Entry: a, the character's number. Exit: the member, 0 to 3; 0 as well if he is not there.
 */
u16 BattleGfxFindCharacter(u8 a)
{
    u16 record;

    wr8(display_scratch_1, a);
    wr8(display_scratch_2, 0);
    for (record = 0; record != MEMBERS_END; record += MEMBER_SIZE) {
        if (rd8(member_character + record) == a) {
            return rd8(display_scratch_2) & 3;
        }
        inc8(display_scratch_2);
    }
    return 0;
}

/*
 * @routine C2:C0F2 BattleGfxScriptClearFlag2F52
 * WHAT IT DOES: Script command: takes away bit 0 of $2F52, which is the battle program's.
 * HOW: One change of the byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptClearFlag2F52(void)
{
    clear8(script_cleared_flag, 1);
}

/*
 * @routine C2:C0F8 BattleGfxScriptShakeScreen
 * WHAT IT DOES: Script command: starts the shaking of the screen, or ends it.
 * HOW: The parameter goes to $6285. With 0 the shake's scroll at $64B0 and $64B2 is put
 * back to nothing too.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the parameter.
 */
u16 BattleGfxScriptShakeScreen(u16 a)
{
    u8 way = script_byte(1);
    u16 left;

    if (way != 0) {
        wr8(screen_shake, way);
        left = W(HI(a), way);
    } else {
        wr8(screen_shake, 0);
        wr16(shake_across, 0);
        wr16(shake_down, 0);
        left = 0;
    }
    skip_bytes(1);
    return left;
}

/*
 * @routine C2:C136 BattleGfxScriptChangeLook
 * WHAT IT DOES: Script command: gives a character in the party another look.
 * HOW: The first parameter is his number, looked for at $2EC6; the second goes to $2EAE as
 * the number of his picture. $7B78 is set to him, so that the routine that keeps the
 * figures in line with their status sees to him at once and loads it. Nothing if he is not
 * in the party.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: A as that routine leaves it, or $80 when he was not found.
 */
u16 BattleGfxScriptChangeLook(void)
{
    u8 who = script_byte(1);
    u16 left = MEMBERS_END;
    u16 record;

    wr8(display_scratch_2, who);
    wr8(display_scratch_1, 0);
    for (record = 0; record != MEMBERS_END; record += MEMBER_SIZE) {
        if (rd8(member_character + record) == who) {
            u8 member;

            wr8(party_display_records + record, script_byte(2));
            member = rd8(display_scratch_1);
            wr8(status_picture_turn, member);
            left = BattleGfxShowStatusPictureFar(member);
            break;
        }
        inc8(display_scratch_1);
    }
    skip_bytes(2);
    return left;
}

/*
 * @routine C2:C171 BattleGfxScriptSoundOrder
 * WHAT IT DOES: Script command: sends an order to the sound program.
 * HOW: The three parameters are the order's bytes at $1300. $E9ED is not 0 meanwhile, so
 * that the frame interrupt keeps off the ports.
 * WAITS: for the sound program.
 * Entry: nothing. Exit: the third parameter.
 */
u16 BattleGfxScriptSoundOrder(void)
{
    enum { ORDER_BYTES = 3 };
    u8 value = 0;
    u16 i;

    inc8(sound_command_busy);
    for (i = 0; i != ORDER_BYTES; i++) {
        value = script_byte((u16)(i + 1));
        wr8(sound_command + i, value);
    }
    SoundDoorRequest();
    wr8(sound_command_busy, 0);
    skip_bytes(ORDER_BYTES);
    return value;
}

/*
 * @routine C2:C194 BattleGfxScriptChangeBackground
 * WHAT IT DOES: Script command: fades to another battle background.
 * HOW: The parameter is its number; a far call does it.
 * WAITS: for a frame at each step of the fades, and for the load.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxScriptChangeBackground(void)
{
    u16 left = BattleGfxChangeBackgroundFar(script_byte(1));

    skip_bytes(1);
    return left;
}
