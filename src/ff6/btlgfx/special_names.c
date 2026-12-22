/* Names of acts that are not in the lists the battle texts can reach by a code. */
#include "ff6.h"

/* Where a name begins in its list: the display command's third byte times the length. */
static u16 name_place(u8 length)
{
    wr8(display_scratch_10, rd8(AT(0x7E, rd16(display_command_pointer)) + 2));
    wr8(display_scratch_11, length);
    (void)BattleGfxMultiplyBytesFar();
    return rd16(display_scratch_12);
}

/*
 * @routine C2:BB11 BattleGfxTextSpecialName
 * WHAT IT DOES: Puts the name of an act into the text buffer at $57D5.
 * HOW: The low half of the code picks the list: 0 the summoned Espers' acts, 1 the SwdTechs.
 * WAITS: no.
 * Entry: a the text code $80 or $81; its high byte, always 0, goes into the index. Exit: 0.
 */
u16 BattleGfxTextSpecialName(u16 a)
{
    return BattleGfxSpecialNameTable(W(HI(a), (a & 0x0F) << 1));
}

/*
 * @routine C2:BB1C BattleGfxTextSwordtechName
 * WHAT IT DOES: Puts the name of a SwdTech into the text buffer.
 * HOW: The American version has names of up to 12 letters at CF:3C40, ended by $FF. The
 * Japanese one has six letters for each in the saved game at $1CF8, and puts the code $1E,
 * which begins a letter of two bytes, before every one.
 * WAITS: no.
 * Entry: $76 the display command, whose third byte is the number. Exit: 0.
 */
u16 BattleGfxTextSwordtechName(void)
{
    enum { NAME_LETTERS = VER(12, 6), TEXT_BYTES = 12 };
    u16 from = name_place(NAME_LETTERS);
    u16 to = 0;

#if JP
    do {
        wr8(message_buffer + to, 0x1E);
        wr8(message_buffer + 1 + to, rd8(swordtech_names + from));
        from++;
        to += 2;
    } while (to != TEXT_BYTES);
#else
    while (to != TEXT_BYTES) {
        u8 letter = rd8(starting_technique_names + from);

        if (letter == 0xFF) {
            break;
        }
        wr8(message_buffer + to, letter);
        from++;
        to++;
    }
#endif
    wr8(message_buffer + to, 0);
    return 0;
}

/*
 * @routine C2:BB46 BattleGfxTextSummonName
 * WHAT IT DOES: Puts the name of a summoned Esper's act into the text buffer.
 * HOW: Names of up to 10 letters (Japanese 9) at E6:FE8F, ended by $FF.
 * WAITS: no.
 * Entry: $76 the display command, whose third byte is the number. Exit: 0.
 */
u16 BattleGfxTextSummonName(void)
{
    enum { NAME_LETTERS = VER(10, 9) };
    u16 from = name_place(NAME_LETTERS);
    u16 to;
    u8 letter;

    for (to = 0; to != NAME_LETTERS; to++) {
        letter = rd8(summon_act_names + from);
        if (letter == 0xFF) {
            break;
        }
        wr8(message_buffer + to, letter);
        from++;
    }
    wr8(message_buffer + to, 0);
    return 0;
}
