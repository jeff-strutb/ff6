/* enemy_arrival.c: enemies that come, go or are replaced in the middle of a battle, and those who fall. */
#include <string.h>
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

/* What was seen of some of the enemies before is forgotten: they are new ones. */
static void forget_looks(u8 enemies)
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if ((enemies >> enemy & 1) != 0) {
            enemy_figures[enemy].changed = false;
            enemy_figures[enemy].has_flashed = false;
        }
    }
}

/*
 * @routine C1:9326 BattleGfxCommandNewFormation
 * WHAT IT DOES: The enemies there are leave, and another formation takes their place.
 * HOW: Bit 7 of the way asks for the next background first. Those who stand leave with nobody coming, the new
 * formation is loaded with everything about the old one forgotten, and then those the order names come, in the way
 * the battle's record has.
 */
Flow BattleGfxCommandNewFormation(const DisplayOrder *order)
{
    enum { START, LEAVING, SENDING, COMING, BACKGROUND_FIRST = 0x80, WAYS = 0x0F };
    struct { u8 leaving; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if ((order->what & BACKGROUND_FIRST) != 0 && BattleGfxNextBackground() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->leaving = enemies_in_battle;
        step->at = LEAVING;
        // fall through
    case LEAVING:
        if (BattleGfxEnemiesLeaveAndCome(order->what & (u8)~BACKGROUND_FIRST, k->leaving, 0) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        forget_looks(monsters_of(ALL_MONSTERS));
        enemies_in_battle = 0;
        enemies_shown = 0;
        monsters_left = 0;
        enemies_not_hidden = 0xFF;
        BattleGfxLoadFormation();
        BattleGfxDrawFormation();
        BattleGfxLoadEnemyPalettes();
        BattleGfxBuildEnemySprites();
        BattleGfxArrangeSides();
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendFormation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        monsters_left = order->detail;
        enemies_shown = order->detail;
        step->at = COMING;
        // fall through
    case COMING:
        if (BattleGfxEnemiesLeaveAndCome(battle_record.arrival & WAYS, 0, order->detail) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_in_battle = order->detail;
    }
    return flow_done();
}

/*
 * @routine C1:9399 BattleGfxCommandEnemiesComeAndGo
 * WHAT IT DOES: Enemies of the formation come into the battle or leave it.
 * HOW: For those who come the pictures are drawn and sent again, unless they come in the way that keeps them or the
 * party rides in armour. If nobody comes, there is something to see only if one of those who are to go is there.
 */
Flow BattleGfxCommandEnemiesComeAndGo(const DisplayOrder *order)
{
    enum { START, SENDING, MOVING };
    struct { bool pictures; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (order->detail == 0) {
            if ((enemies_in_battle & enemies_shown & order->number) == 0) {
                return flow_done();
            }
        } else {
            forget_looks(order->detail);
            k->pictures = order->what != WAY_KEEPS_PICTURES && !party_in_armour;
            if (k->pictures) {
                BattleGfxDrawFormation();
            }
        }
        step->at = SENDING;
        // fall through
    case SENDING:
        if (k->pictures && BattleGfxSendFormation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        // fall through
    case MOVING:
        if (BattleGfxEnemiesLeaveAndCome(order->what, order->number, order->detail) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Gives the fallen their looks: the animation's palette in the colours of the fallen, behind the layers; and the
   sound at the place of the last of them. */
static void show_as_fallen(u8 fallen)
{
    enum { SOUND_ENEMY_FALLS = 0x2D };
    u8 place = 0;

    memcpy(&battle_colours[COLOURS_ANIMATION], fallen_enemy_colours, 16 * sizeof(u16));
    if (battle_one_tint) {
        BattleGfxColoursToOneTint(COLOURS_ANIMATION, 16);
    }
    BattleGfxAddLayer2ToFigures();
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if ((fallen >> enemy & 1) != 0) {
            enemy_figures[enemy].palette = PALETTE_ANIMATION;
            enemy_figures[enemy].priority = 0;
            place = (u8)enemy_figures[enemy].left_x;
        }
    }
    BattleGfxAskSound(SOUND_ENEMY_FALLS, place);
}

/* Brings the display's own sets up to what the battle's rules say. */
static void take_rules_state(void)
{
    enemies_in_battle |= monsters_left;
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].priority = PRIORITY_UNDER;
        enemy_figures[enemy].mirror_now = (monsters_of(battlers_turned_round) >> enemy & 1) != 0;
    }
}

/*
 * @routine C1:94BD BattleGfxFallPaletteStep
 * WHAT IT DOES: Has some of the enemies sink to black and be gone.
 * HOW: They get a palette from bright purple to dark, which sinks to black in 32 frames, while they are added to the
 * background. The other layers are emptied before.
 */
static Flow sink_fallen(u8 fallen)
{
    enum { START, SEEN, EMPTYING_LAYER_1, EMPTYING_LAYER_3, SINKING, FADE_FRAMES = 32 };
    struct { u8 frames; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        draw_marked_enemies = true;
        step->at = SEEN;
        // fall through
    case SEEN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EMPTYING_LAYER_1;
        // fall through
    case EMPTYING_LAYER_1:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EMPTYING_LAYER_3;
        // fall through
    case EMPTYING_LAYER_3:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxKeepEnemyLooks();
        show_as_fallen(fallen);
        step->at = SINKING;
        // fall through
    case SINKING:
        while (k->frames < FADE_FRAMES) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxDarkenPalette(COLOURS_ANIMATION);
            k->frames++;
        }
        enemies_in_battle &= (u8)~fallen;
        BattleGfxFillColourArithmetic(&(LineBlend){ .layers = 0 }, 0);
        BattleGfxRestoreEnemyLooks();
    }
    return flow_done();
}

/*
 * @routine C1:93E0 BattleGfxEnemiesFall
 * WHAT IT DOES: Takes the enemies that have just been beaten off the screen, and brings the display's own sets up to
 * what the battle's rules say.
 * HOW: The beaten are those who were there and are no longer left.
 */
Flow BattleGfxEnemiesFall(void)
{
    enum { START, SINKING, NEW_LIST };
    struct { u8 fallen; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        enemies_not_vanished = battle_begins_empty ? 0 : (u8)~monsters_not_drawn;
        k->fallen = (u8)(~monsters_left & enemies_in_battle & enemies_shown);
        if (k->fallen == 0) {
            take_rules_state();
            return flow_done();
        }
        step->at = SINKING;
        // fall through
    case SINKING:
        if (sink_fallen(k->fallen) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_in_battle = monsters_left;
        step->at = NEW_LIST;
        // fall through
    case NEW_LIST:
        if (BattleGfxRequestUpdateEnemyWindow() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        take_rules_state();
    }
    return flow_done();
}

/*
 * WHAT IT DOES: The order SHOW_FALL: enemies felled by one strike of an act go before its next strike is shown.
 * HOW: The rules are already at the act's end, so nothing is taken from them here but who falls. One who had vanished
 * is seen again as he falls.
 */
Flow BattleGfxCommandFall(const DisplayOrder *order)
{
    enum { START, SINKING };
    struct { u8 fallen; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->fallen = order->what & enemies_in_battle & enemies_shown;
        if (k->fallen == 0) {
            return flow_done();
        }
        enemies_not_vanished |= k->fallen;
        step->at = SINKING;
        // fall through
    case SINKING:
        if (sink_fallen(k->fallen) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
