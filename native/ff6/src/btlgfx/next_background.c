/* next_background.c: the change to the next background in the battle that goes up through several. */
#include <string.h>
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "sound/sound.h"

enum { BACKGROUND_LAST = 54, BLACK_STEPS = 32, STEP_FRAMES = 4, MEMBER_COLOURS = 4 * 16 };

/* The colours of all rows as they are, nothing laid over them. */
static void end_blend(void)
{
    BattleGfxFillColourArithmetic(&(LineBlend){ .layers = 0 }, 0);
}

/*
 * @routine C1:91D9 BattleGfxPartyToBlack
 * @routine C1:9253 BattleGfxWaitFourFrames
 * WHAT IT DOES: Lets the party's figures go dark until they are black, a step every four frames.
 */
Flow BattleGfxPartyToBlack(void)
{
    enum { START, DARKENING };
    struct { u8 darker; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        party_figures_off = true;
        BattleGfxKeepColours();
        step->at = DARKENING;
        // fall through
    case DARKENING:
        while (k->darker < BLACK_STEPS) {
            if (BattleGfxWaitFrames(STEP_FRAMES) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxAnimDarkenColours(COLOURS_MEMBERS, MEMBER_COLOURS, same_amounts(k->darker));
            k->darker++;
        }
        party_figures_off = false;
        end_blend();
    }
    return flow_done();
}

/*
 * @routine C1:9209 BattleGfxPartyFromBlack
 * WHAT IT DOES: Brings the party's figures back from black, all four of them, a step every four frames. Then they are
 * before the background again, in their full colours.
 */
static Flow party_from_black(void)
{
    enum { START, BLACK, LIGHTENING, IN_FRONT };
    struct { u8 darker; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        party_figures_off = true;
        BattleGfxKeepColours();
        memset(&battle_colours[COLOURS_MEMBERS], 0, MEMBER_COLOURS * sizeof(u16));
        step->at = BLACK;
        // fall through
    case BLACK:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        members_shown = members_of(ALL_MEMBERS);
        k->darker = BLACK_STEPS - 1;
        step->at = LIGHTENING;
        // fall through
    case LIGHTENING:
        while (k->darker != 0) {
            if (BattleGfxWaitFrames(STEP_FRAMES) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxAnimDarkenColours(COLOURS_MEMBERS, MEMBER_COLOURS, same_amounts(k->darker));
            k->darker--;
        }
        BattleGfxSetPartyPriority(PRIORITY_OVER);
        step->at = IN_FRONT;
        // fall through
    case IN_FRONT:
        if (BattleGfxWaitFrames(STEP_FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxAnimDarkenColours(COLOURS_MEMBERS, MEMBER_COLOURS, same_amounts(0));
        party_figures_off = false;
        end_blend();
    }
    return flow_done();
}

/*
 * @routine C1:925B BattleGfxSetPartyPriority
 * WHAT IT DOES: Sets the priority that the four party figures are drawn with.
 */
void BattleGfxSetPartyPriority(u8 priority)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].priority = priority;
    }
}

/*
 * @routine C1:9268 BattleGfxAddLayer2ToFigures
 * WHAT IT DOES: Adds the figures to layer 2 in all rows of the picture.
 */
void BattleGfxAddLayer2ToFigures(void)
{
    BattleGfxFillColourArithmetic(&(LineBlend){ .layers = SHOW_2, .with_sub = true }, SHOW_SPRITES);
}

/*
 * @routine C1:9272 BattleGfxNextBackground
 * WHAT IT DOES: Leaves the background of this battle for the next one, by scrolling: the picture goes by, the new one
 * is loaded in its place, and the party comes back out of the dark.
 * HOW: The next background lies above the present one while the picture moves the 152 lines up to it, one every eight
 * frames; on the way to the last background a sound comes 32 lines in. What held the battle is let go at the end.
 */
Flow BattleGfxNextBackground(void)
{
    enum {
        START, LOADING_NEXT, GOING_UP_SOON, GOING_UP, LOADING_LEFT, LEFT_THERE, BACK_AT_REST, LOADING_ALL, SETTING_UP,
        PARTY_COMES
    };
    enum { LINE_FRAMES = 8, HEIGHT = 152, SOUND_AT = 32 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        command_records_filled = 0;
        battle_background_shown++;
        next_background_above = true;
        members_in_battle = 0;
        enemies_in_battle = 0;
        step->at = LOADING_NEXT;
        // fall through
    case LOADING_NEXT:
        if (BattleGfxLoadNextBackground(battle_background_shown) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = GOING_UP_SOON;
        // fall through
    case GOING_UP_SOON:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        shake_down = 0;
        sound_asks.command_89 = true;
        step->at = GOING_UP;
        // fall through
    case GOING_UP:
        while (shake_down != -HEIGHT) {
            if (BattleGfxWaitFrames(LINE_FRAMES) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (battle_background_shown == BACKGROUND_LAST && shake_down == -SOUND_AT) {
                SoundRequest(0x10, 0x52, 0xFF, 0);
            }
            shake_down--;
        }
        shake_across = 0;
        step->at = LOADING_LEFT;
        // fall through
    case LOADING_LEFT:
        if (BattleGfxChangeBackgroundPart(battle_background_shown) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LEFT_THERE;
        // fall through
    case LEFT_THERE:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        shake_down = 0;
        step->at = BACK_AT_REST;
        // fall through
    case BACK_AT_REST:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LOADING_ALL;
        // fall through
    case LOADING_ALL:
        if (BattleGfxLoadOtherBackground(battle_background_shown) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        next_background_above = false;
        step->at = SETTING_UP;
        // fall through
    case SETTING_UP:
        if (BattleGfxSetUpNextFormation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxAddLayer2ToFigures();
        BattleGfxSetPartyPriority(0);
        step->at = PARTY_COMES;
        // fall through
    case PARTY_COMES:
        if (party_from_black() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        menu_main_layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
        battle_main_layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
        pause_held_off = false;
        running_forbidden = false;
        screen_shake = SHAKE_NOT;
        battle_held = false;
        if (battle_background_shown == BACKGROUND_LAST) {
            enemies_not_vanished = (u8)~monsters_not_drawn;
            battle_begins_empty = false;
        }
    }
    return flow_done();
}
