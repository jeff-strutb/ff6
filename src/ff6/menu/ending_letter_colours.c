/* The ending's scenes: the palettes of the credits' letters and of the flying scenes. */
#include "ff6.h"

enum { THIS_BANK = 0xC3, CREDITS_BANK = 0xC2, FRAMES_A_STEP = 4 };

/* The two palettes that letters are drawn in, in bank $7E. */
enum { LETTERS_FIRST = 0x31C9, LETTERS_SECOND = 0x31E9 };

/* Starts a task that turns sixteen colours into those at a place in a bank. */
static void fade_to(u8 bank, u16 colours, u16 from)
{
    wr8(menu_scratch_bank_2, bank);
    wr16(menu_scratch_address_1, colours);
    wr16(menu_scratch_address_2, from);
    MenuPaletteFadeStart(FRAMES_A_STEP, from, colours);
}

/*
 * @routine C3:C6DC EndingLettersFadeOut
 * WHAT IT DOES: Lets the letters of the credits fade away. Steps 7 and 8 of the ending's table
 * are this routine too.
 * HOW: Both letter palettes go to the same colours in this bank, a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLettersFadeOut(void)
{
    enum { FADED = VER(0x10F4, 0x115F) };

    fade_to(THIS_BANK, LETTERS_FIRST, FADED);
    fade_to(THIS_BANK, LETTERS_SECOND, FADED);
}

/*
 * @routine C3:C703 EndingLettersFadeIn
 * WHAT IT DOES: Lets the letters of the credits come up in their usual colours.
 * HOW: The two letter palettes go to two palettes eight bytes apart in bank $C2, a step every
 * four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLettersFadeIn(void)
{
    fade_to(CREDITS_BANK, LETTERS_FIRST, VER(0x9754, 0x974C));
    fade_to(CREDITS_BANK, LETTERS_SECOND, VER(0x974C, 0x9744));
}

/*
 * @routine C3:C72A EndingLettersFadeInOther
 * WHAT IT DOES: Lets the letters of the credits come up in the colours for scenes that set $B4.
 * HOW: As EndingLettersFadeIn, with the palettes before those.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLettersFadeInOther(void)
{
    fade_to(CREDITS_BANK, LETTERS_FIRST, VER(0x9744, 0x973C));
    fade_to(CREDITS_BANK, LETTERS_SECOND, VER(0x973C, 0x9734));
}

/*
 * @routine C3:C751 EndingSceneColours
 * WHAT IT DOES: Sets six palettes of the flying scenes.
 * HOW: Copies them at once from bank $C2 to the colours kept in bank $7E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneColours(void)
{
    MenuPaletteCopy(CREDITS_BANK, VER(0x97F4, 0x97EC), 0x3149);
    MenuPaletteCopy(CREDITS_BANK, VER(0x9794, 0x978C), 0x3169);
    MenuPaletteCopy(CREDITS_BANK, VER(0x97B4, 0x97AC), 0x3189);
    MenuPaletteCopy(CREDITS_BANK, VER(0x97D4, 0x97CC), 0x31A9);
    MenuPaletteCopy(CREDITS_BANK, VER(0x9834, 0x982C), 0x3209);
    MenuPaletteCopy(CREDITS_BANK, VER(0x9814, 0x980C), 0x3229);
}
