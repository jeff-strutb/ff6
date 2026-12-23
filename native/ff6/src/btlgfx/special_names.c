/* special_names.c: names of acts that are not in the lists the battle texts can reach by a code. */
#include "btlgfx/btlgfx_targets.h"

/* Up to `count` letters of a name, and the 0 that ends a text. */
static void copy_name(const u8 *name, u8 count, u8 into[SPECIAL_NAME_LETTERS])
{
    u8 n = 0;

    while (n < count && name[n] != NOTHING) {
        into[n] = name[n];
        n++;
    }
    into[n] = 0;
}

/*
 * @routine C2:BB46 BattleGfxTextSummonName
 * WHAT IT DOES: Writes the name of a summoned esper's act as a text.
 */
void BattleGfxTextSummonName(u8 esper, u8 into[SPECIAL_NAME_LETTERS])
{
    copy_name(summon_act_names[esper], SUMMON_ACT_LETTERS, into);
}

/*
 * @routine C2:BB1C BattleGfxTextSwordtechName
 * WHAT IT DOES: Writes the name of a SwdTech as a text. The Japanese player has named them himself, with letters from
 * the third page of the font: each has that page's code before it.
 */
void BattleGfxTextSwordtechName(u8 technique, u8 into[SPECIAL_NAME_LETTERS])
{
    enum { THIRD_PAGE = 0x1E };

    if (!JP) {
        copy_name(swordtech_act_names[technique], sizeof swordtech_act_names[0], into);
        return;
    }
    for (u8 n = 0; n < NAME_LETTERS; n++) {
        into[2 * n] = THIRD_PAGE;
        into[2 * n + 1] = game.swordtech_names[technique][n];
    }
    into[2 * NAME_LETTERS] = 0;
}
