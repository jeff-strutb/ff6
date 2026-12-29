/* status_colours.c: the members' colours as their states change them. */
#include <string.h>

#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_party.h"

enum { OUTLINE = 1, SKIN = 6, FIXED_COLOURS = 11 };     /* places in a member's palette; how many are fixed */

/*
 * @routine C1:2EC6 BattleGfxGlow
 * @routine C1:2EB2 BattleGfxGlowForChange
 * @routine C1:2EC0 BattleGfxGlowForStatus
 * WHAT IT DOES: Sets the outline of a member to a colour that swells and fades, by a clock.
 * HOW: The lower two bits of the clock, whose turn it is of the four, set the members apart. Up to 31 steps are taken
 * off the colour, down and up again.
 */
static void BattleGfxGlow(Glow glow, u16 *palette, u8 clock)
{
    u8 dark;

    clock += glow_member_step[clock & 3];
    dark = (clock & 0x3C) >> 1;
    if ((clock & 0x40) != 0) {
        dark = 0x1F - dark;
    }
    palette[OUTLINE] = BattleGfxDarkenColour(glow_colours[glow], dark);
}

/*
 * @routine C1:2F0A BattleGfxShowSkinColours
 * WHAT IT DOES: Sets the two colours of a member's skin for a state.
 */
static void BattleGfxShowSkinColours(SkinColour skin, u16 *palette)
{
    palette[SKIN] = status_skin_colours[skin][0];
    palette[SKIN + 1] = status_skin_colours[skin][1];
}

/*
 * @routine C1:2DD0 BattleGfxShowStatusColours
 * WHAT IT DOES: Sets one member's colours by his states, a member in each frame in turn.
 * HOW: While he vanishes or comes back his outline glows and nothing else counts; at the end of it the next one may.
 * Stone and ice have colours of their own. After those the first of the states counts, those of the skin before those
 * that glow; the frozen are changed by these too.
 */
void BattleGfxShowStatusColours(void)
{
    static const struct { States state; Glow glow; } glowing[] = {
        { STATE_REFLECT, GLOW_REFLECT }, { STATE_SAFE, GLOW_SAFE }, { STATE_SHELL, GLOW_SHELL },
        { STATE_STOP, GLOW_STOP }, { STATE_HASTE, GLOW_HASTE }, { STATE_SLOW, GLOW_SLOW }
    };
    u8 member = (display_frame_count + 1) % MEMBERS;
    MemberFigure *figure = &member_figures[member];
    u16 *palette = &battle_colours[COLOURS_MEMBERS + 16 * member];
    States states = figure->states_shown;
    u16 not_seen[16] = { 0 };

    memcpy(palette, member_colours_plain[member], sizeof member_colours_plain[member]);
    if (member_colours_of(member) != member) {
        palette = not_seen;             /* these are the armour's; his states show in no colour */
    }
    if (figure->change_count != 0) {
        figure->change_count -= 2;
        if (figure->change_count == 0) {
            member_change_busy = false;
        }
        BattleGfxGlow(GLOW_CHANGE, palette, (u8)(figure->change_count * 4 + 0x40));
        return;
    }

    if ((states & STATE_PETRIFY) != 0) {
        memcpy(&palette[OUTLINE], petrify_colours, FIXED_COLOURS * sizeof *palette);
        return;
    }
    if ((states & STATE_FREEZE) != 0) {
        memcpy(&palette[OUTLINE], freeze_colours, FIXED_COLOURS * sizeof *palette);
    }
    if ((states & STATE_POISON) != 0) {
        BattleGfxShowSkinColours(SKIN_POISON, palette);
    } else if ((states & STATE_ZOMBIE) != 0) {
        BattleGfxShowSkinColours(SKIN_ZOMBIE, palette);
    } else if ((states & STATE_BERSERK) != 0) {
        BattleGfxShowSkinColours(SKIN_BERSERK, palette);
    } else {
        for (u8 i = 0; i < COUNT(glowing); i++) {
            if ((states & glowing[i].state) != 0) {
                BattleGfxGlow(glowing[i].glow, palette, (u8)battle_frames);
                return;
            }
        }
    }
}
