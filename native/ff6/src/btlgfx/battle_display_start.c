/* battle_display_start.c: the picture and all of the display's state at the start of a battle. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"

/* That of this part. */
static void party_start(void)
{
    video_memory_start();
    sprite_list_start();
    battle_sounds_start();
    battle_timer_start();
    figure_places_start();
    figure_drawing_start();
    member_drawing_start();
    armour_drawing_start();
    party_setup_start();
    party_pictures_start();
    status_pictures_start();
    vblank_transfers_start();
    blitz_input_start();
    frame_services_start();
    frame_interrupt_start();
    display_setup_start();
    spare_sprite_palette = 0;
}

/*
 * @routine C2:D3D5 BattleGfxStartDisplay
 * WHAT IT DOES: Puts the picture and the state of the battle's display in order before a battle: the screen dark, no
 * work in the frames, everything else empty.
 */
void BattleGfxStartDisplay(void)
{
    (void)system_frame_work(NULL);
    picture_reset();
    picture.wide = true;
    picture.tall = true;
    wide_layers_start();
    battle_frames = 0;
    party_start();
    BattleGfxAnimScreenStart();
    BattleGfxEnemiesClear();
    BattleGfxActsStart();
    BattleGfxAnimPlayerStart();
    BattleGfxAnimSlotsStart();
    BattleGfxEffectsStart();
    BattleGfxMenusStart();
    BattleGfxTargetsStart();
    BattleGfxWindowsStart();
}
