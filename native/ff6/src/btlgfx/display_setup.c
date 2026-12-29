/* display_setup.c: setting up the battle's display: everything between the black screen and the first turn. */
#include <string.h>

#include "battle/kefka_judgment.h"
#include "battle/battle_script.h"
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"
#include "field/field.h"

bool battle_begins_empty;

/*
 * @routine C1:0FEB BattleGfxResetFlags
 * @routine C1:0FE0 BattleGfxResetWithRecords
 * WHAT IT DOES: Puts the display's flags in order for a new formation and takes the formation: the enemies there are
 * those it begins with.
 */
static void BattleGfxResetFlags(void)
{
    battle_sounds_forget_effect();
    battle_timer_take_over();
    menu_open_forbidden = false;
    monsters_in_reach = 0xFF;
    enemies_not_hidden = 0xFF;
    BattleGfxSetUpParty();
    BattleGfxLoadFormation();
    enemies_in_battle = formation_enemies;
    monsters_left = formation_enemies;
    enemies_shown = formation_enemies;
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].step_facing = STEP_NONE;
    }
}

/* What the battle's rules say of the party. All of it comes through only while the display does not hold the battle. */
static void take_party(void)
{
    BattleGfxClearPartyRecords();
    battle_held = false;
    BattleGfxTakePartyState();
    BattleGfxRememberPartyState();
    BattleGfxListParty();
}

/*
 * @routine C1:0076 BattleGfxSetUpNextFormation
 * WHAT IT DOES: Sets the display up again for another formation while the battle goes on: the party's state, the lists
 * and the windows. The display holds the battle from then on.
 */
Flow BattleGfxSetUpNextFormation(void)
{
    BattleGfxResetFlags();
    take_party();
    battle_held = true;
    BattleGfxRedoPartySetOut();
    BattleGfxLoadSharedSpriteColours();
    BattleGfxClearPartyMap();
    BattleGfxDrawFixedTexts();
    BattleGfxLayoutPartyMap();
    BattleGfxReadCharacterFlags();
    BattleGfxOrderByDepth();
    BattleGfxRestoreCursors();
    return FLOW_DONE;
}

/*
 * @routine C1:0F17 BattleGfxStartEffectState
 * WHAT IT DOES: Pictures, colours and windows, while the screen is dark.
 */
static void load_pictures(void)
{
    BattleGfxLoadBackground();
    BattleGfxPickBackgroundScroll();
    BattleGfxDrawFormation();
    BattleGfxLoadEnemyPalettes();
    BattleGfxBuildEnemySprites();
    BattleGfxArrangeSides();
    BattleGfxSendFormationAtOnce();
    BattleGfxLoadWindows();
    BattleGfxDrawWindowFrames();
    BattleGfxBuildScrollTables();
    BattleGfxCopyMenuScroll();
    BattleGfxClearSwings();
    BattleGfxDrawSlotAndLabels();
    BattleGfxClearPartyMap();
    BattleGfxDrawFixedTexts();
    BattleGfxLayoutPartyMap();
    BattleGfxStartParty();
    BattleGfxLoadSharedSpriteColours();
    battle_tiles_write(TILES_SPRITES + SPRITE_TILES_ALWAYS, &shared_battle_tiles[SHARED_TILES_COMMON],
                       SHARED_TILES_MISS - SHARED_TILES_COMMON);
}

/* Two formations that begin in a way of their own: one without enemies, and one in one tint. */
static void set_special_formation(void)
{
    enum { FORMATION_WITHOUT_ENEMIES = 0x1D7, FORMATION_IN_ONE_TINT = 0x1E5 };

    if (battle_request.formation == FORMATION_WITHOUT_ENEMIES || BattleIsLastStage(1)) {
        battle_begins_empty = true;
        enemies_not_vanished = 0;
        enemies_in_battle = 0;
    } else if (battle_request.formation == FORMATION_IN_ONE_TINT) {
        BattleGfxColoursToOneTint(0, COUNT(battle_colours));
        battle_one_tint = true;
        for (u8 member = 0; member < MEMBERS; member++) {
            memcpy(member_colours_plain[member], &battle_colours[COLOURS_MEMBERS + 16 * member],
                   sizeof member_colours_plain[member]);
        }
    }
}

/* The two orders that bring party and enemies in: the opening's scene and the enemies' arrival, which goes by the
   battle's record; that also says which comes first. */
static void set_opening_orders(u8 enemies)
{
    const DisplayOrder arrival = { .kind = SHOW_COMING_GOING, .what = battle_record.arrival, .detail = enemies };
    const DisplayOrder scene = { .kind = SHOW_SCENE, .what = 0 };
    bool scene_first = opening_scene_first[battle_record.arrival];

    display_orders[0] = scene_first ? scene : arrival;
    display_orders[1] = scene_first ? arrival : scene;
    display_orders[2] = (DisplayOrder){ .kind = SHOW_END };
}

/* All that is done in the dark. */
static void set_up_in_the_dark(void)
{
    FieldDoorTimers();
    battle_background_shown = battle_request.background;
    BattleGfxResetFlags();
    enemies_not_vanished = (u8)~monsters_not_drawn;
    take_party();
    enemies_drawn = 0xFF;
    load_pictures();
    BattleGfxOpenPictureStart();
    BattleGfxMakeWaveTables();
    BattleGfxReadCharacterFlags();
    BattleGfxOrderByDepth();
    BattleGfxUpdatePlaces();
    BattleGfxRestoreCursors();
    set_special_formation();
    effect_records_enemy = 1;
    effect_records_member = 1;
    draw_marked_enemies = true;
    window_restore_asked = true;
    BattleGfxSceneAnimationStart();
    BattleGfxBackgroundFrame();
}

/*
 * @routine C1:102A BattleGfxSetUpBattle
 * WHAT IT DOES: Sets up the whole display for a battle, from an empty picture to the end of the opening scene, and
 * gives the display free then.
 * HOW: Everything is made while the screen is dark. Then the frames' work begins, and the opening's orders run with the
 * enemies hidden until they are to be shown. The battle's rules do not run in it.
 */
Flow BattleGfxSetUpBattle(void)
{
    /* a frame reads the pad last, the next moves the hand after it was drawn, one more draws it, and one shows that */
    static const FrameWork work = { .run = BattleGfxFrameWork, .frames_late = 3 };
    enum { START, DARK, OPENING, LIGHT };
    struct { u16 frames_left; u8 enemies_shown; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        set_up_in_the_dark();
        k->frames_left = 2;
        step->at = DARK;
        // fall through
    case DARK:
        if (flow_wait_frames(&k->frames_left) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        (void)system_frame_work(&work);
        battle_opening = true;
        battle_held = true;
        set_opening_orders(enemies_in_battle);
        enemies_in_battle = 0;
        k->enemies_shown = enemies_shown;
        enemies_shown = 0;
        step->at = OPENING;
        // fall through
    case OPENING:
        if (BattleGfxRunDisplayScript() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_shown = k->enemies_shown;
        step->at = LIGHT;
        // fall through
    case LIGHT:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } while (picture_opening.on);
        BattleGfxFillColourArithmetic(&(LineBlend){ 0 }, 0);
        line_effects_on = true;
        battle_held = false;
        battle_opening = false;
    }
    return flow_done();
}

void display_setup_start(void)
{
    battle_begins_empty = false;
}
