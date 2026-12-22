/* What the battle program asks of the battle display: one numbered request each. */
#include "ff6.h"

enum {
    SOUND_PLAY = 0x10,   /* start a song: number, then volume */
    SOUND_FADE = 0x81,   /* slide the song's volume: time, then volume */
    SONG_AFTER_WIN = 0x2F,
    BACKGROUND_LAST = 0x35
};

/* Hands the sound program a command and lets the frame interrupt at it again.
   The caller has raised $E9ED, which keeps the interrupt off the sound ports. */
static void order_sound(u8 command, u8 first, u8 second)
{
    wr8(sound_command, command);
    wr8(sound_operand_1, first);
    wr8(sound_operand_2, second);
    SoundDoorRequest();
    wr8(sound_command_busy, 0);
}

/* The enemy window drawn again from $200D, and the drawn lists remembered. */
static u16 redraw_enemy_window(void)
{
    u16 a;

    (void)BattleGfxDrawEnemyNames();
    a = BattleGfxLayoutPartyMap();
    inc8(window_send_asked);
    (void)BattleGfxFrameStep(a);
    return BattleGfxRememberEnemyWindow();
}

/*
 * @routine C1:0000 BattleGfxRequest
 * WHAT IT DOES: The door through which the battle program asks the display for something.
 * HOW: The request's number picks one of fourteen routines from the table at C1:0008.
 * WAITS: as the request does.
 * Entry: the request's number. Exit: what the request hands back.
 */
u16 BattleGfxRequest(u8 a)
{
    u16 index = (u8)(a << 1);

    return BattleGfxRequestTable(index, index);
}

/*
 * @routine C1:0024 BattleGfxRequestReadMenuQueue
 * WHAT IT DOES: Request 13: tells what stands at one of the four places of the queue of
 * party members waiting for their command menu.
 * HOW: Reads $4001 at the place $0010 names.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index; $0010 the place.
 * Exit: nothing; the value read (a member, $FF for an empty place) goes unused.
 */
void BattleGfxRequestReadMenuQueue(u16 a)
{
    u16 place = W(HI(a), rd8(display_scratch_1) & 3);

    (void)rd8(menu_queue_place + place);
}

/*
 * @routine C1:002D BattleGfxRequestClearScene
 * WHAT IT DOES: Request 12: empties the battle scene. The menus are closed, the party
 * is taken off, the scene is faded and the sprite records are cleared.
 * HOW: With background $35 on screen the song is faded out first. $6285 at $80 starts
 * the screen's shaking (the frame interrupt reads it), the raised flags keep new menus
 * and pauses away, and 190 bytes from $6178 on are zeroed at the end.
 * WAITS: until the menus are closed, and for the frames the fade takes.
 * Entry: the high byte of A is passed on. Exit: 0.
 */
u16 BattleGfxRequestClearScene(u16 a)
{
    if (rd8(battle_background_shown) == BACKGROUND_LAST) {
        inc8(sound_command_busy);
        order_sound(SOUND_FADE, 0x80, 0);
    }
    wr8(screen_shake, 0x80);
    inc8(battle_held);
    inc8(pause_held_off);
    inc8(running_forbidden);
    BattleGfxCloseMenus(W(HI(a), 0x80));
    BattleGfxSaveCursors();
    BattleGfxAddLayer2ToFigures();
    BattleGfxSetPartyPriority(0);
    BattleGfxPartyToBlack();
    for (u16 i = 0; i != 0xBE; i++) {
        wr8(cost_shown + i, 0);
    }
    return 0;
}

/*
 * @routine C1:00AB BattleGfxRequestTakeQueuedItem
 * WHAT IT DOES: Request 10: puts the item changes that wait in the queue at $602D into
 * the battle inventory.
 * HOW: A door to C1:4442, which does the work.
 * WAITS: no.
 * Entry: A is passed on. Exit: what C1:4442 hands back.
 */
u16 BattleGfxRequestTakeQueuedItem(u16 a)
{
    return BattleGfxTakeItemChanges(a);
}

/*
 * @routine C1:00AF BattleGfxRequestShutDown
 * WHAT IT DOES: Request 9: ends the battle display. The song is faded, the screen goes
 * dark step by step, and interrupts and DMA are switched off.
 * HOW: The song is left alone when the battle is one that keeps it (bit 7 of $2F4B or
 * bit 3 of $11E4) and no tune was started after the fighting ($6284). The brightness at
 * $E9F9 goes down one step a frame.
 * WAITS: one frame for each step of brightness.
 * Entry: the high byte of A is passed on. Exit: $6B, the last value stored.
 */
u16 BattleGfxRequestShutDown(u16 a)
{
    bool keeps_song = (rd8(battle_song_options) & 0x80) != 0 || (rd8(battle_request_flags) & 8) != 0;

    if (!keeps_song || rd8(win_tune_started) != 0) {
        inc8(sound_command_busy);
        order_sound(SOUND_FADE, 0x10, 0);
    }
    if (rd8(battle_brightness) != 0) {
        do {
            a = BattleGfxWaitFrames(W(HI(a), 1));
        } while (dec8(battle_brightness) != 0);
    }
    BattleGfxSaveCursors();
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x80);
    /* The code at $1500 and $1504 becomes a bare return (RTL). */
    wr8(vblank_jump, 0x6B);
    wr8(timer_jump, 0x6B);
    return 0x006B;
}

/*
 * @routine C1:0105 BattleGfxCloseMenus
 * WHAT IT DOES: Empties the queue of members waiting for a command menu and lets frames
 * go by until the menu that is open has closed.
 * HOW: Frame after frame until $7BCA is 0; the queue is emptied again each time.
 * WAITS: for the open menu to close, at least one frame.
 * Entry: A is passed on. Exit: nothing.
 */
void BattleGfxCloseMenus(u16 a)
{
    u8 menu_is_open;

    do {
        wr16(menu_queue_place, 0xFFFF);
        wr16(menu_queue_place + 2, 0xFFFF);
        a = BattleGfxFrameStep(a);
        menu_is_open = rd8(menu_open);
        a = W(HI(a), menu_is_open);
    } while (menu_is_open != 0);
}

/*
 * @routine C1:0117 BattleGfxRequestAfterWin
 * WHAT IT DOES: Request 8: the display's part once a battle is won: menus closed, the
 * enemy window brought up to date, the tune started and a short display script run.
 * HOW: Bit 1 of $2F49 leaves the tune and script out. Bit 3 of $11E4 leaves out the
 * tune alone. The script is the five bytes at C1:016B.
 * WAITS: until the menus are closed, two frames, and the script's run.
 * Entry: A is passed on. Exit: what the script's runner hands back, or 2 without it.
 */
u16 BattleGfxRequestAfterWin(u16 a)
{
    u8 no_scene, keeps_song;
    u8 v = 0;

    inc8(pause_held_off);
    inc8(running_forbidden);
    BattleGfxCloseMenus(a);
    a = BattleGfxRequestUpdateEnemyWindow();
    no_scene = rd8(battle_options) & 2;
    if (no_scene != 0) {
        return W(HI(a), no_scene);
    }
    for (u16 i = 0; i != 5; i++) {
        v = rd8(script_after_win + i);
        wr8(display_script + i, v);
    }
    a = BattleGfxFrameStep(v);
    a = BattleGfxFrameStep(a);
    keeps_song = rd8(battle_request_flags) & 8;
    if (keeps_song == 0) {
        inc8(sound_command_busy);
        inc8(win_tune_started);
        order_sound(SOUND_PLAY, SONG_AFTER_WIN, 0xFF);
    }
    inc8(after_win_begun);
    return BattleGfxRunDisplayScript();
}

/*
 * @routine C1:0170 BattleGfxRequestNothing
 * WHAT IT DOES: Request 7: nothing.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRequestNothing(void)
{
}

/*
 * @routine C1:0171 BattleGfxRequestRedrawMenu
 * WHAT IT DOES: Request 11: draws the command menu again if it is open for the member
 * the battle program names.
 * HOW: Compares $0010 with the member whose menu is open, draws, and asks for the
 * window's transfer ($7BBB).
 * WAITS: no.
 * Entry: the high byte of A is passed on; $0010 the member.
 * Exit: what the last thing done left in A.
 */
u16 BattleGfxRequestRedrawMenu(u16 a)
{
    u8 menu_is_open = rd8(menu_open);
    u8 member;

    if (menu_is_open == 0) {
        return W(HI(a), 0);
    }
    member = rd8(display_scratch_1);
    if (member != rd8(menu_member)) {
        return W(HI(a), member);
    }
    a = BattleGfxLayoutPartyMap();
    a = BattleGfxDrawCommandWindow(a);
    inc8(window_send_asked);
    return a;
}

/*
 * @routine C1:0187 BattleGfxRedrawEnemyWindow
 * WHAT IT DOES: Draws the enemy window again and shows it.
 * HOW: Draws, asks for the transfer, lets a frame go by and remembers the lists drawn.
 * WAITS: one frame.
 * Entry: nothing. Exit: the last byte remembered.
 */
u16 BattleGfxRedrawEnemyWindow(void)
{
    return redraw_enemy_window();
}

/*
 * @routine C1:0197 BattleGfxRequestUpdateEnemyWindow
 * WHAT IT DOES: Request 6: draws the enemy window again if its lists have changed since
 * it was last drawn.
 * HOW: Compares the 16 bytes at $200D with the copy at $EBFF. While a command menu is
 * open nothing is drawn; the difference stays, so a later call does it.
 * WAITS: one frame if it draws.
 * Entry: nothing. Exit: the last byte looked at.
 */
u16 BattleGfxRequestUpdateEnemyWindow(void)
{
    u8 entry = 0;
    u8 menu_is_open;
    u16 i = 0;

    while (i != 0x10) {
        entry = rd8(enemy_window_monsters + i);
        if (entry != rd8(enemy_window_drawn + i)) {
            break;
        }
        i++;
    }
    if (i == 0x10) {
        return entry;
    }
    menu_is_open = rd8(menu_open);
    if (menu_is_open != 0) {
        return menu_is_open;
    }
    return redraw_enemy_window();
}

/*
 * @routine C1:01BD BattleGfxRememberEnemyWindow
 * WHAT IT DOES: Remembers what the enemy window was drawn from.
 * HOW: Copies the 16 bytes at $200D to $EBFF.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxRememberEnemyWindow(void)
{
    u8 entry = 0;

    for (u16 i = 0; i != 0x10; i++) {
        entry = rd8(enemy_window_monsters + i);
        wr8(enemy_window_drawn + i, entry);
    }
    return entry;
}

/*
 * @routine C1:01CC BattleGfxRequestQueueItem
 * WHAT IT DOES: Request 5: puts one item change, a five byte inventory entry, into the
 * queue the menus take them from.
 * HOW: The entry at $2E72 goes to $602D, a ring of 16; $64DA counts the entries put in.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the entry's last byte.
 */
u16 BattleGfxRequestQueueItem(u16 a)
{
    u8 number = rd8(item_queue_put) & 0x0F;
    u8 v = 0;
    u16 to;

    wr8(display_scratch_1, number);
    to = W(HI(a), number * 4 + rd8(display_scratch_1));
    for (u16 i = 0; i != 5; i++, to++) {
        v = rd8(item_change_entry + i);
        wr8(item_change_queue + to, v);
    }
    inc8(item_queue_put);
    return v;
}

/*
 * @routine C1:01EC BattleGfxRequestStart
 * WHAT IT DOES: Request 0: sets up the whole battle display and shows the first frame.
 * HOW: Screen registers, then everything the display keeps, one frame step, and the
 * table of places the target cursor goes by.
 * WAITS: for the opening of the scene and one frame.
 * Entry: nothing. Exit: what C1:9579 hands back.
 */
u16 BattleGfxRequestStart(void)
{
    BattleGfxStartDisplay();
    BattleGfxSetUpBattle();
    return BattleGfxOrderByDepth(BattleGfxFrameStepFull());
}
