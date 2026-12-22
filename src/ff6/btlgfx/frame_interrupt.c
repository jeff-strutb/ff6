/* The battle's vertical blank interrupt and what hangs on it. */
#include "ff6.h"

enum {
    BUTTON_START = 0x10,
    BUTTONS_L_AND_R = 0x30,
    SOUND_PAUSE = 0xF5,
    SCREEN_OFF = 0x80
};

/*
 * @routine C1:050C BattleGfxDrawNameAndNumber
 * WHAT IT DOES: Writes the tiles of one party member's name and of the number at $6178,
 * which the interrupt shows next frame.
 * HOW: The name is the one of the member whose menu is open, copied from the drawn party
 * window; its letters move to another copy of the font by a fixed step, and $15 is an
 * empty tile. The number is split by taking off 100 and 10. The US version leaves a
 * zero in front out, and a zero ten even after a hundred; the Japanese one writes all
 * three figures.
 * WAITS: no.
 * Entry: nothing. Exit: the last value used.
 */
u16 BattleGfxDrawNameAndNumber(void)
{
    enum { TILE_EMPTY = 0x15, TILE_ZERO = 8, FIGURE_COLOUR = 2, TILE_NONE = 0xFF };
    u8 member = rd8(menu_member);
    u16 place = 0;
    u16 from;
    u8 v;

    while (place != 4 && member != rd8(party_window_order + place)) {
        place++;
    }
    if (place == 4) {
        place = 0;
    }
    from = rd8(name_rows + place);
    for (u16 to = 0; to != 0x0E; to += 2, from += 2) {
        v = rd8(drawn_party_both_hp + from);
        if (v != TILE_EMPTY) {
            v += VER(0x54, 0xB5);
        }
        wr8(name_line_tiles + to, v);
    }

    wr8(battle_nmi_scratch_11, 0);
    wr8(battle_nmi_scratch_11 + 1, 0);
    v = rd8(cost_shown);
    while (v >= 100) {
        v -= 100;
        inc8(battle_nmi_scratch_11);
    }
    while (v >= 10) {
        v -= 10;
        inc8(battle_nmi_scratch_11 + 1);
    }
    wr8(number_line_tiles + 4, v + TILE_ZERO);
#if JP
    v = rd8(battle_nmi_scratch_11 + 1);
    wr8(number_line_tiles + 2, v + TILE_ZERO);
    v = rd8(battle_nmi_scratch_11);
    wr8(number_line_tiles, v + TILE_ZERO);
    wr8(number_line_tiles + 5, FIGURE_COLOUR);
    wr8(number_line_tiles + 3, FIGURE_COLOUR);
    wr8(number_line_tiles + 1, FIGURE_COLOUR);
    return FIGURE_COLOUR;
#else
    wr8(number_line_tiles + 5, FIGURE_COLOUR);
    wr8(number_line_tiles + 3, FIGURE_COLOUR);
    wr8(number_line_tiles + 1, FIGURE_COLOUR);
    v = rd8(battle_nmi_scratch_11 + 1);
    wr8(number_line_tiles + 2, v + TILE_ZERO);
    v = rd8(battle_nmi_scratch_11);
    wr8(number_line_tiles, v + TILE_ZERO);
    if (v == 0) {
        wr8(number_line_tiles, TILE_NONE);
        wr8(number_line_tiles + 1, 0);
    }
    v = rd8(battle_nmi_scratch_11 + 1);
    if (v == 0) {
        v = TILE_NONE;
        wr8(number_line_tiles + 2, v);
        wr8(number_line_tiles + 3, 0);
    }
    return v;
#endif
}

/*
 * @routine C1:0996 BattleGfxPauseByStart
 * WHAT IT DOES: Pauses the battle and lets it go on when Start is pressed.
 * HOW: $62AB is the pause; the sound program is told with command $F5, 1 to hold and 0
 * to go on. A new pause is refused while a sound command is under way or while $EC0F
 * (or, in the US version, $628A) is set.
 * WAITS: no.
 * Entry: nothing. Exit: true if the interrupt is to leave the battle's picture alone.
 */
bool BattleGfxPauseByStart(void)
{
    if (rd8(battle_paused) != 0) {
        if (rd8(sound_command_busy) == 0 && rd8(battle_pad_new + 1) == BUTTON_START) {
            wr8(battle_paused, 0);
            wr8(APUIO1, 0);
            wr8(APUIO0, SOUND_PAUSE);
        }
        return true;
    }
#if !JP
    if (rd8(pause_forbidden) != 0) {
        return false;
    }
#endif
    if (rd8(sound_command_busy) != 0) {
        return false;
    }
    if (rd8(pause_held_off) != 0) {
        return false;
    }
    if (rd8(battle_pad_new + 1) != BUTTON_START) {
        return false;
    }
    wr8(battle_paused, 1);
    wr8(APUIO1, 1);
    wr8(APUIO0, SOUND_PAUSE);
    return true;
}

/*
 * @routine C1:0B73 BattleGfxCountFrame
 * WHAT IT DOES: The small work of every frame: whether the party tries to run, the frame
 * count, and the word to the waiting program that the frame has passed.
 * HOW: $2F45 is 1 while L and R are both held, unless this battle forbids it or the
 * display holds the battle still. Clearing $0047 lets the frame step go on.
 * WAITS: no.
 * Entry: carry, which the opening effect's routine gets. Exit: nothing.
 */
void BattleGfxCountFrame(bool c)
{
    u8 held;

    wr8(party_runs, 0);
    c = BattleGfxOpenPictureStep(c);
    held = rd8(battle_song_options) & 1;
    held |= rd8(running_forbidden);
    held |= rd8(battle_held);
    if (held == 0) {
        c = (rd8(battle_pad_bare) & BUTTONS_L_AND_R) == BUTTONS_L_AND_R;
        if (c) {
            inc8(party_runs);
        }
    }
    inc16(battle_clock);
    BattleGfxDrawTimer(c);
    wr8(battle_frame_wait, 0);
    if (rd8(battle_paused) == 0) {
        FieldDoorTimers();
    }
}

/* One of mode 7's registers, which take their low and high byte one after the other. */
static void send_twice(u32 reg, u32 low, u32 high)
{
    wr8(reg, rd8(low));
    wr8(reg, rd8(high));
}

/* The five tiles of the event timer to their place on the screen map, if one runs. */
static void send_timer(void)
{
    if ((rd8(battle_timer_flags) & 0x40) == 0) {
        return;
    }
    wr16(VMADDL, 0x78E4);
    wr16(VMDATAL, rd16(battle_timer_tiles));
    wr16(VMDATAL, rd16(battle_timer_tiles + 2));
    wr16(VMDATAL, rd16(battle_timer_tiles + 4));
    wr16(VMDATAL, rd16(battle_timer_tiles + 6));
    wr16(VMDATAL, rd16(battle_timer_tiles + 8));
}

/* Everything that must be done while the beam is off the picture. */
static void vertical_blank_work(void)
{
    u16 a;
    u8 brightness;

    a = BattleGfxSendFrame();
    a = BattleGfxSendScreenRows(W(HI(a), 0x7E));
    a = BattleGfxSendWindowRows(a);
    a = BattleGfxSendListRow(a);
    a = BattleGfxSendAnimationPicture(a);
    BattleGfxSendTileStrip();
    BattleGfxSendWaitingPiece();
    a = BattleGfxSendCrumblePart(a);
    send_timer();
    a = BattleGfxLoadHdma3And5(a);
    BattleGfxLoadHdma6(a);
    a = BattleGfxLoadHdma7();
    BattleGfxPickScrollTables(a);

    send_twice(M7A, mode7_values, mode7_values + 1);
    send_twice(M7B, mode7_values + 2, mode7_values + 3);
    send_twice(M7C, mode7_values + 4, mode7_values + 5);
    send_twice(M7D, mode7_values + 6, mode7_values + 7);
    send_twice(M7X, mode7_values + 8, mode7_values + 9);
    send_twice(M7Y, mode7_values + 10, mode7_values + 11);
    wr16(WH0, 0xF708);
    wr16(WH2, 0x00FF);

    /* A paused battle is shown at half brightness. */
    if (rd8(battle_paused) != 0) {
        brightness = rd8(battle_brightness) >> 1;
    } else {
        brightness = rd8(battle_brightness);
    }
    if (brightness == 0) {
        brightness = SCREEN_OFF;
    }
    wr8(INIDISP, brightness);
    BattleGfxUpdateScrollTables(brightness);
}

/* The next picture: figures, enemies, cursors, names, animations and sound. */
static void build_next_frame(void)
{
    struct r_a16_c sound;
    u16 a, member;
    u8 no_party;
    bool c;

    if (rd8(menu_open) != 0) {
        member = rd16(menu_member);
        if (rd8(menu_queue_place + member) == 0xFF) {
            wr8(menu_close_asked, 1);
        }
    }
    BattleGfxClearSprites();
    wr8(battle_sprite_next, 8);
    BattleGfxRunRoulette();
    BattleGfxDrawFigures();
    a = BattleGfxUpdatePlaces();
    BattleGfxDrawHands(a);
    BattleGfxUpdatePoses();
    a = BattleGfxDrawNameAndNumber();
    no_party = rd8(party_figures_off);
    a = W(HI(a), no_party);
    if (no_party == 0) {
        a = BattleGfxShowStatusColours(a);
    }
    a = BattleGfxWindowScrollStep(a);
    a = BattleGfxWindowMoveLines(a);
    if (rd8(window_motion_fast) != 0) {
        a = BattleGfxWindowScrollStep(a);
        a = BattleGfxWindowMoveLines(a);
        a = BattleGfxWindowScrollStep(a);
        a = BattleGfxWindowMoveLines(a);
    }
    sound = BattleGfxMenuRunStep(a);
    c = BattleGfxSendSound(sound.a, sound.c);
    BattleGfxCountFrame(c);
    (void)MenuDoorPlayTime();
}

/* The screen's shaking: $6285 is 0 for none, $80 for sideways alone, else both ways. */
static void shake_screen(void)
{
    u16 step = rd16(battle_clock) & 0x000F;
    u16 shaking = rd16(screen_shake) & 0x00FF;

    if (shaking == 0) {
        return;
    }
    if (shaking != 0x80) {
        wr16(shake_down, (rd16(shake_steps + 1 + step) & 0x00FF) | 0xFF00);
    }
    wr16(shake_across, (rd16(shake_steps + step) & 0x00FF) | 0xFF00);
}

/*
 * @routine C1:0BA7 BattleGfxFrameInterrupt
 * WHAT IT DOES: The battle's vertical blank interrupt: sends the finished frame to the
 * picture hardware, then builds the next one.
 * HOW: Transfers, HDMA, mode 7 and brightness come first, in the blank. Then, unless
 * the battle is paused, the sprites, positions, menus, sound and frame count. The
 * shaking and the colours come last, paused or not. $0046 keeps it from running inside
 * itself when a frame's work takes longer than a frame. All registers are saved, and the
 * direct page and data bank are set for the battle.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFrameInterrupt(void)
{
    (void)rd8(RDNMI);
    if (rd8(battle_nmi_busy) != 0) {
        return;
    }
    inc8(battle_nmi_busy);
    vertical_blank_work();
    if (!BattleGfxPauseByStart()) {
        build_next_frame();
    }
    shake_screen();
    BattleGfxBackgroundFrame();
    BattleGfxReadPad();
    inc8(battle_frame_count);
    wr8(battle_nmi_busy, 0);
}
