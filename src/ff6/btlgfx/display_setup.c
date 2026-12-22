/* Setting up the battle display: everything between the black screen and the first turn. */
#include "ff6.h"

enum {
    BANK_7E = 0x7E,
    BANK_7F = 0x7F,
    LINES_END = 0x025C,       /* 151 screen lines of four bytes */
    SPRITE_OFF_SCREEN = 0xE0,
    WINDOW_LEFT = 0x08,
    WINDOW_RIGHT = 0xF7,
    FORMATION_WITHOUT_ENEMIES = 0x01D7,
    FORMATION_WITHOUT_PAUSE = 0x01E5
};

static void fill(u32 to, u8 v, u16 count)
{
    for (u16 i = 0; i != count; i++) {
        wr8(to + i, v);
    }
}

static void copy(u32 to, u32 from, u16 count)
{
    for (u16 i = 0; i != count; i++) {
        wr8(to + i, rd8(from + i));
    }
}

/* Bytes from work RAM to a place in video memory. */
static void send_to_vram(u8 bank, u16 from, u16 to, u16 bytes)
{
    wr16(battle_nmi_scratch_6, bytes);
    BattleGfxSendToVideo(bank, from, to);
}

/* Fresh flags for a battle: in the US version with the figures' records cleared. */
static void reset_display(void)
{
#if JP
    BattleGfxResetFlags();
#else
    BattleGfxResetWithRecords();
#endif
}

/*
 * @routine C1:0076 BattleGfxSetUpNextFormation
 * WHAT IT DOES: Sets the display up again for another formation while the battle goes on:
 * the party's state, the lists and the windows.
 * HOW: The same steps as at the start of a battle, without the pictures and the screen
 * registers. $E9EF is 0 while the party's state is taken over, so that all of it comes
 * through, and is raised again afterwards.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetUpNextFormation(void)
{
    u16 a;

    reset_display();
    BattleGfxClearPartyRecords();
    wr8(battle_held, 0);
    (void)BattleGfxTakePartyState();
    inc8(battle_held);
    a = BattleGfxRememberPartyState();
    BattleGfxListParty(a);
    a = BattleGfxDrawFixedTexts();
    BattleGfxRedoPartySetOut(a);
    BattleGfxLoadSharedSpriteColours();
    BattleGfxClearPartyMap();
    (void)BattleGfxDrawFixedTexts();
    (void)BattleGfxLayoutPartyMap();
    inc8(window_send_asked);
    BattleGfxReadCharacterFlags();
    (void)BattleGfxOrderByDepth(0);
    BattleGfxRestoreCursors();
}

/*
 * @routine C1:0F17 BattleGfxStartEffectState
 * WHAT IT DOES: Two steps of the display's setting up, done in a row: C2:B6F7, then the
 * unshifted copies of the scroll tables.
 * HOW: Calls them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartEffectState(void)
{
    BattleGfxBuildScrollTables();
    (void)BattleGfxCopyMenuScroll();
}

#if !JP
/*
 * @routine C1:0FE0 BattleGfxResetWithRecords
 * WHAT IT DOES: Clears the display records of the four figures, then resets the battle's
 * flags. The Japanese version goes straight to the flags.
 * HOW: 128 bytes from $61B6 are zeroed, then it runs on into the next routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxResetWithRecords(void)
{
    fill(member_records, 0, 0x80);
    BattleGfxResetFlags();
}
#endif

/*
 * @routine C1:0FEB BattleGfxResetFlags
 * WHAT IT DOES: Puts the display's flags in order for a new formation and reads the
 * formation.
 * HOW: No sound command waits, the window design comes from the player's options, the
 * enemies there are the ones the formation begins with, and two lists are emptied.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxResetFlags(void)
{
    u8 enemies;

    wr8(sound_ports_asked, 0);
    wr8(sound_command_busy, 0);
    wr8(battle_timer_flags, rd8(timer_messages));
    wr8(window_look, rd8(config_display) & 7);
    wr8(menu_open_forbidden, 0);
    wr8(btlgfx_enemies_seen, 0xFF);
    wr8(enemies_not_hidden, 0xFF);
    wr8(pause_held_off, 0xFF);
    BattleGfxSetUpParty();
    BattleGfxLoadFormation();
    enemies = rd8(formation_enemies);
    wr8(enemies_in_battle, enemies);
    wr8(enemies_left, enemies);
    wr8(enemies_shown, enemies);
    wr16(member_step_facing, 0xFFFF);
    wr16(member_step_facing + 2, 0xFFFF);
}

/* Sprites off the screen, two blocks of video memory and one of bank $7F cleared. */
static void clear_memory(void)
{
    fill(sprite_table, SPRITE_OFF_SCREEN, 0x0200);
    fill(sprite_high_bits, 0, 0x20);
    BattleGfxClearVideoMemory(0x2000, 0x4000);
    BattleGfxClearVideoMemory(0x0400, 0x2C00);
    for (u16 i = 0; i != 0x0100; i += 2) {
        wr16(member_pose_tiles + i, 0);
        wr16(member_pose_tiles + 256 + i, 0);
        wr16(member_pose_tiles + 512 + i, 0);
        wr16(member_pose_tiles + 768 + i, 0);
    }
}

/* What the battle program has laid down: background, formation, party. */
static void take_battle_state(void)
{
    u16 a;

    wr16(battle_background_shown, rd16(battle_background));
    wr8(battle_nmi_busy, 0xFF);
    wr8(battle_held, 0);
    reset_display();
    wr8(enemies_not_vanished, rd8(monsters_not_drawn) ^ 0xFF);
    BattleGfxClearPartyRecords();
    (void)BattleGfxTakePartyState();
    a = BattleGfxRememberPartyState();
    BattleGfxListParty(a);
    wr8(enemies_drawn_mask, 0xFF);
    wr8(row_blank_tile, 0xFF);
    wr8(row_mark_tile_first, 0x51);
    wr8(row_mark_tile_second, 0x52);
}

/* The nine sprites behind the others, all on one spot. */
static void set_last_sprites(void)
{
    for (u16 i = 0; i != 0x24; i += 4) {
        wr8(sprite_table + 460 + i, 0xC8);
        wr8(sprite_table + 461 + i, 0x97);
        wr8(sprite_table + 462 + i, 0);
        wr8(sprite_table + 463 + i, 0);
    }
    wr8(sprite_high_bits + 28, 0x80);
    wr8(sprite_high_bits + 29, 0xAA);
    wr8(sprite_high_bits + 30, 0xAA);
    wr8(sprite_high_bits + 31, 0);
}

/* Blank screen maps, then pictures, colours and windows. */
static void load_pictures(void)
{
    u16 a;

    BattleGfxFillMapTile0EE(0x6800, 0x0800);
    BattleGfxFillMapTile0EE(0x7000, 0x0800);
    BattleGfxFillMapTile2EE(0x0C00, 0x0400);
    BattleGfxFillMapTile1EE(0x5400, 0x0400);
    BattleGfxFillMapTile1EE(0x7800, 0x0800);
    BattleGfxMakeDistanceTable();
    copy(countdown_tiles_from, countdown_places, 8);
    BattleGfxLoadBackground();
    (void)BattleGfxDrawFormation();
    BattleGfxLoadEnemyPalettes();
    BattleGfxBuildEnemySprites();
    a = BattleGfxArrangeSides();
    BattleGfxSendFormationAtOnce();
    BattleGfxLoadWindows(a);
    BattleGfxDrawWindowFrames();
    BattleGfxStartEffectState();
    BattleGfxStartHdma();
    BattleGfxClearSwings();
    BattleGfxDrawSlotAndLabels();
    BattleGfxClearPartyMap();
    (void)BattleGfxDrawFixedTexts();
    a = BattleGfxLayoutPartyMap();
    inc8(window_send_asked);
    BattleGfxStartParty(a);
    BattleGfxLoadSharedSpriteColours();
    BattleGfxResetHands();

    /* A packed tile block at D2:E000, unpacked to $7F:A400. Part of it goes up. */
    wr16(unpack_source, 0xE000);
    wr8(unpack_source + 2, 0xD2);
    wr16(unpack_target, PTR(distance_steps));
    wr8(unpack_target + 2, BANK_7F);
    (void)BattleGfxUnpack();
    send_to_vram(BANK_7F, 0xB800, 0x2E00, 0x0400);
    send_to_vram(BANK_7E, PTR(column_scroll_table), 0x4000, 0x0080);
    copy(draw_order, figures_by_depth, 0x28);
}

/* The screen settings kept in work RAM, by groups: screen modes and map places, window
   masks, layers shown, and how colours add. */
static void set_screen_settings(void)
{
    wr8(battle_mode_top, 0x09);
    wr8(menu_screen_setup, 0x09);
    wr8(slots_screen_setup, 0x02);
    wr8(battle_picture_mosaic, 0);
    wr8(menu_screen_setup + 1, 0);
    wr8(slots_screen_setup + 1, 0);
    wr8(battle_layer1_map_reg, 0x0C);
    wr8(battle_layer2_map_reg, 0x61);
    wr8(battle_layer3_4_map_regs, 0x54);
    wr8(battle_layer3_4_map_regs + 1, 0x54);
    wr8(menu_screen_setup + 2, 0x69);
    wr8(slots_screen_setup + 2, 0x6C);
    wr8(menu_screen_setup + 3, 0x71);
    wr8(slots_screen_setup + 3, 0x71);
    wr8(menu_layer_places, 0x79);
    wr8(menu_layer_places + 1, 0x79);
    wr8(slots_layer_places + 1, 0x79);
    wr8(slots_layer_places, 0x40);
    wr8(battle_layer1_2_tiles_reg, 0x10);
    wr8(message_kept_897D, 0x10);
    wr8(battle_layer3_4_tiles_reg, 0x55);
    wr8(battle_main_layers, 0x17);
    wr8(menu_main_layers, 0x17);
    wr8(edge_lines_layers + 2, 0);
    wr8(edge_lines_layers + 3, 0);
    wr8(battle_sub_layers, 0);
    wr8(menu_sub_layers, 0);
    wr8(menu_layer_places + 2, 0x22);
    wr8(slots_layer_places + 2, 0x22);
    wr8(menu_layer_places + 3, 0x55);
    wr8(slots_layer_places + 3, 0x55);
}

/* The tables HDMA reads line by line: windows, their live copy and the colour fade. */
static void make_line_tables(void)
{
    u16 i;

    for (i = 0; i != 0x01C0; i += 2) {
        wr16(opening_light_lines + i, 0xFF97);
    }
    wr8(battle_brightness, 0x80);

    for (i = 0; i != 0x0400; i += 4) {
        wr8(window_table_clean + i, i < LINES_END ? WINDOW_LEFT : 0);
        wr8(effect_window_lines + i, 0);
        wr8(window_table_clean + 1 + i, WINDOW_RIGHT);
        wr8(effect_window_lines + 1 + i, WINDOW_RIGHT);
    }
    move_up(window_table_live, window_table_clean, 0x0260);
    for (i = 0; i != LINES_END; i += 4) {
        wr8(fixed_colour_lines + i, 0xE0);
    }

    /* 72 lines whose colour grows by one step every third line, up to $FF. */
    wr8(display_scratch_1, 0xE0);
    wr8(display_scratch_6, 0);
    for (i = 0; i != 0x0120; i += 4) {
        wr8(battle_line_arithmetic + 605 + i, 0x02);
        wr8(battle_line_arithmetic + 606 + i, 0x82);
        wr8(battle_line_arithmetic + 607 + i, rd8(display_scratch_1));
        if (inc8(display_scratch_6) == 3) {
            wr8(display_scratch_6, 0);
            if (rd8(display_scratch_1) != 0xFF) {
                inc8(display_scratch_1);
            }
        }
    }
    for (i = 0; i != 0x0090; i += 2) {
        wr8(opening_light_lines + 305 + i, rd8(battle_line_arithmetic + 611 + i * 2));
        wr8(opening_light_lines + 304 + i, 0x82);
    }
}

/* Empty queues, the wave tables, the party's tiles and the timer's blanks. */
static void empty_queues(void)
{
    wr16(menu_queue_place, 0xFFFF);
    wr16(menu_queue_place + 2, 0xFFFF);
    fill(item_change_queue, 0xFF, 0x40);
    wr8(tile_quarter_asked, 0xFF);
    fill(command_records, 0xFF, 0x20);
    wr16(hands_changed, 0);
    wr16(hands_changed + 2, 0);
    BattleGfxMakeWaveTables();
    (void)BattleGfxClearLayerMap();
    send_to_vram(BANK_7E, PTR(enemy_layer_map), 0x0C00, 0x04C0);
    wr8(opening_upper_edge, 0x4C);
    wr8(opening_lower_edge, 0);
    wr8(opening_effect_on, 1);
    wr16(battle_timer_tiles, 0x21FF);
    wr16(battle_timer_tiles + 2, 0x21FF);
    wr16(battle_timer_tiles + 4, 0x21FF);
    wr16(battle_timer_tiles + 6, 0x21FF);
    wr16(battle_timer_tiles + 8, 0x21FF);
    BattleGfxReadCharacterFlags();
    (void)BattleGfxOrderByDepth(0);
    (void)BattleGfxUpdatePlaces();
    BattleGfxRestoreCursors();
}

/* Two formations that begin in a way of their own. */
static void set_special_formation(void)
{
    u16 formation = rd16(battle_formation);

    if (formation == FORMATION_WITHOUT_ENEMIES) {
        inc8(battle_begins_empty);
        wr8(enemies_not_vanished, 0);
        wr8(enemies_in_battle, 0);
    } else if (formation == FORMATION_WITHOUT_PAUSE) {
        wr16(display_scratch_5, 0);
        wr16(display_scratch_6, 0x0200);
        (void)BattleGfxColoursToOneTint();
        inc8(pause_forbidden);
        copy(member_colours_plain, member_palettes, 0x80);
    }
}

static void turn_screen_on(void)
{
    wr8(effect_records_wanted, 1);
    wr8(effect_records_enemy, 1);
    wr8(effect_records_member, 1);
    wr8(draw_figures_way, 0);
    wr8(targets_first_set, 0);
    wr8(TM, 0x17);
    wr8(TMW, 0x17);
    wr8(battle_nmi_busy, 0);
    inc8(window_restore_asked);
    BattleGfxSceneAnimationStart();
    BattleGfxBackgroundFrame();
}

/* The display script that brings party and enemies in: two commands of four bytes and
   an end mark. The way the enemies come in, at $2F48, tells which of the two is first. */
static void run_opening_script(u8 enemies)
{
    u16 entrance, first, second;
    u8 shown_enemies, opening;
    u16 a;

    copy(display_script, script_opening, 9);
    wr8(display_script + 3, enemies);
    shown_enemies = rd8(enemies_shown);
    wr8(enemies_shown, 0);
    entrance = rd8(enemy_arrival_way) & 0x0F;
    wr8(display_script + 1, LO(entrance));
    if (rd8(opening_enemies_first + entrance) != 0) {
        first = rd16(display_script);
        second = rd16(display_script + 2);
        wr16(display_script, rd16(display_script + 4));
        wr16(display_script + 2, rd16(display_script + 6));
        wr16(display_script + 6, second);
        wr16(display_script + 4, first);
    }
    a = BattleGfxRunDisplayScript();
    wr8(enemies_shown, shown_enemies);
    a = W(HI(a), shown_enemies);

    /* $E9F6 falls to 0 when the picture has opened to its full height. */
    do {
        a = BattleGfxFrameStep(a);
        opening = rd8(opening_effect_on);
        a = W(HI(a), opening);
    } while (opening != 0);
}

/*
 * @routine C1:102A BattleGfxSetUpBattle
 * WHAT IT DOES: Sets up the whole display for a battle, from cleared memory to the
 * opening scene, and gives the display free when the scene is over.
 * HOW: With the screen dark: sprites and video memory cleared, the battle program's
 * state taken over, pictures, windows and line tables made, queues emptied. Then the
 * interrupt is switched on and the opening script runs with the enemies hidden until it
 * shows them. Formation $1D7 begins with no enemies seen; $1E5 cannot be paused (US) and
 * has the figures' colours changed beforehand. $E9EF is raised for the length of the
 * script, so the battle program does not run in it.
 * WAITS: two vertical blanks before the interrupt goes on, then for the opening scene.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetUpBattle(void)
{
    u8 enemies;

    FieldDoorTimers();
    clear_memory();
    take_battle_state();
    set_last_sprites();
    load_pictures();
    set_screen_settings();
    make_line_tables();
    empty_queues();
    set_special_formation();
    turn_screen_on();

    enemies = rd8(enemies_in_battle);
    wr8(enemies_in_battle, 0);
    while ((rd8(RDNMI) & 0x80) == 0) {
    }
    while ((rd8(RDNMI) & 0x80) == 0) {
    }
    wr8(NMITIMEN, 0x81);
    inc8(battle_opening);
    inc8(battle_held);
    run_opening_script(enemies);

    wr16(display_scratch_1, 0);
    (void)BattleGfxFillColourArithmetic(0);
    inc8(hdma5_asked);
    wr8(battle_held, 0);
    wr8(battle_opening, 0);
    wr8(pause_held_off, 0);
}
