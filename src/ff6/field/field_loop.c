/* The field's main loop, the two interrupts under it, and the trip to the world map. */
#include "ff6.h"

/* The event script's resting place, CA:0000: no event runs while the event pointer is there. */
enum { SCRIPT_BANK = 0xCA };

/*
 * @routine C0:007F FieldStartMap
 * WHAT IT DOES: Goes into the main loop so that it begins by bringing in a map.
 * HOW: Calls the fade finished and sets the flag that asks for a map.
 * WAITS: as the main loop does.
 * Entry: what the accumulator holds; its high byte goes on. Exit: none.
 */
void FieldStartMap(u16 left)
{
    enum { MAP_WANTED = 1 };

    wr8(field_fade_step, 0);
    wr8(map_wanted, MAP_WANTED);
    FieldMainLoop(W(HI(left), MAP_WANTED));
}

/*
 * @routine C0:0085 FieldMainLoop
 * WHAT IT DOES: One turn of the field's main loop: brings in a new map if one is wanted, then for
 * one frame runs the event script, doors, random battles, the menu, the objects, the scrolling and the
 * special effects.
 * HOW: A map is brought in once the screen has faded out (no fade running, and the map flag
 * set); the first three maps are the worlds, which another program runs. After the frame's
 * vertical blank the parts are called in turn. Whenever one of them asked for another map or a
 * reload, the turn starts again from the top. At the end the beam's place is noted, to know
 * how much of the frame the work took, with the longest at $0632.
 * The accumulator is carried from part to part because some copy all of it into an index; of a
 * value handed on, they read the high byte alone, the low one being written first.
 * WAITS: for the vertical blank, once a turn.
 * Entry: what the accumulator holds. Exit: none; every way out leads round again.
 */
void FieldMainLoop(u16 left)
{
    enum { FIRST_FIELD_MAP = 3, MAP_NUMBER = 0x03FF };
    u16 leader;
    u8 again, line, longest;

    for (;;) {
        if (rd8(field_fade_step) == 0 && rd8(map_wanted) != 0) {
            if ((rd16(map_next) & MAP_NUMBER) < FIRST_FIELD_MAP) {
                left = FieldRunWorldMap();
                FieldStartMap(left);
                return;
            }
            left = FieldOpenMap(0);
            FieldScreenOn();
        }

        FieldWaitVblank();
        FieldShakeFrame(left);
        MapPaletteCycleStep(left);
        leader = rd16(leader_object);
        wr8(leader_tile_y, LO(rd16(object_y + leader) >> 4));
        wr8(leader_tile_x, LO(rd16(object_x + leader) >> 4));
        FieldTimerStartEvent();
        left = FieldTileTriggerStartEvent();
        FieldTimersCount();
        left = EventFrame(left);
        if (rd8(field_fade_step) == 0) {
            again = rd8(map_wanted);
            if (again != 0) {
                left = W(HI(left), again);
                continue;
            }
        }

        left = MapCheckExits(left);
        if (rd8(field_fade_step) == 0) {
            again = rd8(map_wanted);
            if (again != 0) {
                left = W(HI(left), again);
                continue;
            }
        }

        FieldStepEncounter(left);
        if (rd8(reload_wanted) != 0) {
            wr8(reload_wanted, 0);
            wr16(event_pointer, 0);
            wr8(event_pointer + 2, SCRIPT_BANK);
            FieldReloadKeepExperience();
            left = FieldRestorePartyObjects();
            FieldStartMap(left);
            return;
        }
        if (rd8(battle_wanted) != 0) {
            wr8(battle_wanted, 0);
            left = FieldEnterBattle();
            FieldStartMap(left);
            return;
        }

        left = DialogUpdate();
        left = FieldWindowOpenClose(left);
        left = ObjectMoveSome(left);
        left = MapScrollLayers();
        left = ObjectMoveAll(left);
        left = MapBuildLayer1Half(left);
        left = MapBuildLayer2Half(left);
        left = MapLayer3BuildHalfScreen(left);
        left = MapBuildNewStrips(left);
        left = SpriteBuildAll(left);
        MapDrawOverlaySprites();
        left = FieldCheckPartySwitch(left);
        left = ObjectStartTouchEvent(left);
        left = FieldLampFrame(left);
        left = FieldBeamFrame(left);
        left = FieldSearchlightFrame(left);
        FieldTimerDraw(left);

        if (rd8(field_frame_count_2) == 0) {
            wr8(work_end_line_most, 0);
        }
        (void)rd8(SLHV);
        wr8(work_end_dot, rd8(OPHCT));
        (void)rd8(OPHCT);
        wr8(work_end_line, rd8(OPVCT));
        (void)rd8(OPVCT);
        line = rd8(work_end_line);
        longest = rd8(work_end_line_most);
        if (line >= longest) {
            wr8(work_end_line_most, line);
        }
        FieldCheckMenuButton();
        FieldMenuAndLoop(left);
        return;
    }
}

/*
 * @routine C0:0179 FieldNextTurn
 * WHAT IT DOES: Starts the main loop's next turn.
 * HOW: A jump back to its head.
 * WAITS: as the main loop does.
 * Entry: what the accumulator holds. Exit: none.
 */
void FieldNextTurn(u16 left)
{
    FieldMainLoop(left);
}

/*
 * @routine C0:0182 FieldVblank
 * WHAT IT DOES: The field's vertical blank interrupt: everything that has to reach the picture
 * chip while the screen is not drawn, then the buttons and the frame counters.
 * HOW: The brightness, the colours and the sprites go every time, then the strips of map tiles
 * that scrolling has brought in. A strip is ready to go when its flag is 2. Layer 1's upright strip
 * goes first. If layer 2's upright strip is ready it goes too, and the level strips of both layers wait
 * for the next frame; else those go, and after layer 2's the test starts again at layer 1's.
 * Of layer 3 the upright strip goes, or else the level one. Last come the objects' pictures, the
 * dialogue's letters, the scrolling, and the tables that change registers line by line.
 * All registers are kept.
 * WAITS: no.
 * Entry: nothing; the vertical blank starts it, through the jump at $1500. Exit: nothing.
 */
void FieldVblank(void)
{
    enum {
        READY = 2,
        BOTH_INTERRUPTS = 0xA1,         /* vertical blank, screen timer, and reading the pads */
        SCROLL_TABLE = 0x7E7C51,        /* layer 2's scroll values, line by line */
        ALWAYS_ON = 0xFE,               /* channels 1 to 7 */
        CHANNEL_0_BIT = 0x08
    };
    u16 left;
    u8 channel_0;

    (void)rd8(RDNMI);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(NMITIMEN, BOTH_INTERRUPTS);
    FieldFadeFrame();
    FieldSendColours();
    FieldSendSprites();
    left = MapSendRedrawnLayers(1);                /* the last value written, to the transfer register */

    if (rd8(layer1_column_state) == READY) {
        MapLayer1SendColumn();
        wr8(layer1_column_state, 0);
    }
    if (rd8(layer2_column_state) == READY) {
        MapLayer2SendColumn();
        wr8(layer2_column_state, 0);
    } else {
        for (;;) {
            if (rd8(layer1_row_state) == READY) {
                MapLayer1SendRow();
                wr8(layer1_row_state, 0);
            }
            if (rd8(layer2_row_state) != READY) {
                break;
            }
            MapLayer2SendRow();
            wr8(layer2_row_state, 0);
        }
    }
    if (rd8(layer3_column_state) == READY) {
        MapLayer3SendColumn();
        wr8(layer3_column_state, 0);
    } else if (rd8(layer3_row_state) == READY) {
        MapLayer3SendRow();
        wr8(layer3_row_state, 0);
    }

    left = ObjectSendPictures(left);
    left = FieldChoiceMoveCursor(left);
    left = FieldDialogSendIfReady(left);
    FieldDialogClearPart(left);

    wr8(COLDATA, 0xE0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x43);
    wr8(BBAD0, LO(BG2HOFS));
    wr16(A1T0L, PTR(SCROLL_TABLE));
    wr8(A1B0, BANK(SCROLL_TABLE));
    wr8(DASB0, BANK(SCROLL_TABLE));
    channel_0 = (rd8(map_flags) & CHANNEL_0_BIT) >> 3;
    wr8(HDMAEN, channel_0 | ALWAYS_ON);

    left = FieldScrollUpdate();
    FieldColourFadeFrame();
    FieldMosaicFlash(left);
    left = FieldShapeShowCopy();
    FieldLightWindows(left);
    FieldReadPads();
    (void)MenuDoorPlayTime();
    inc8(field_frame_count_2);
    inc8(field_frame_count);
    inc8(vblank_seen);
}

/*
 * @routine C0:0262 FieldTimerInterrupt
 * WHAT IT DOES: The field's screen timer interrupt, below the picture: sends the
 * map's moving tiles, which would not fit into the vertical blank.
 * HOW: The timer strikes at line 215. It turns itself and the line by line transfers off
 * for the rest of the frame, then does one of two halves of the work, by whether the frame
 * is an odd one. An interrupt that is not the timer's does nothing.
 * WAITS: no.
 * Entry: nothing; the timer starts it, through the jump at $1504. Exit: nothing.
 */
void FieldTimerInterrupt(void)
{
    enum { TIMER_STRUCK = 0x80, VBLANK_AND_PADS = 0x81 };

    if ((rd8(TIMEUP) & TIMER_STRUCK) == 0) {
        return;
    }
    wr8(NMITIMEN, VBLANK_AND_PADS);
    wr8(HDMAEN, 0);
    if (rd8(field_frame_count) & 1) {
        MapLayer3AnimationSend();
    } else {
        MapTileAnimationSend();
    }
}

/*
 * @routine C0:0397 FieldRunWorldMap
 * WHAT IT DOES: Leaves the field for the world map, and picks up the field's place again when the
 * world map ends.
 * HOW: If no event is running, forgets the event that was to go on after the world. Puts the
 * field's memory aside, notes the object that leads the party with its picture and colours,
 * and calls the world map program. Then takes everything back, and splits the word the
 * world map left at $1F64 into the map's number (nine bits), the way to face (bits 12 and 13)
 * and the wish to show the map's name (bit 11). The world map may also have left an event
 * to run at $11FD; without one the event script is told to rest.
 * WAITS: as the world map does.
 * Entry: nothing. Exit: the bank of the event to run, or 0x80 when there is none.
 */
u16 FieldRunWorldMap(void)
{
    enum { OBJECT_SIZE = 0x29, MAP_NUMBER = 0x01FF, NO_EVENT_START = 0x80 };
    u16 object, event;
    u16 number, place;
    u8 value;

    wr8(menu_answer, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    if (rd16(event_pointer) == 0 && rd8(event_pointer + 2) == SCRIPT_BANK) {
        wr8(map_change_event, 0);
        wr8(map_change_event + 1, 0);
        wr8(map_change_event + 2, 0);
    }
    FieldSaveDirectPage();
    (void)ObjectSaveCharacterFlags();
    ObjectSavePalettes();
    (void)ObjectSavePlaces();

    wr16(saved_leader_object, rd16(leader_object));
    object = rd16(leader_object);
    wr8(world_leader_pictures, rd8(object_picture_set + object));
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_SIZE);
    object = rd16(RDDIVL);
    wr8(world_leader_colors, rd8(saved_palettes + object) >> 1);
    (void)WorldDoorRun();

    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    FieldSetInterrupts();
    FieldRestoreDirectPage();
    (void)ObjectLoadCharacterFlags();
    (void)ObjectRestoreMaps();

    wr8(window_design, rd8(config_display) & 0x07);
    number = rd16(map_next);
    wr16(field_scratch_3, number);
    wr16(map_next, number & MAP_NUMBER);
    place = rd16(camera_start_x);
    wr16(arrival_tile_x, place);
    value = rd8(field_scratch_3 + 1);
    wr8(arrival_facing, (value & 0x30) >> 4);
    value = rd8(field_scratch_3 + 1);
    wr8(map_name_wanted, value & 0x08);

    event = rd16(map_change_event);
    wr16(event_pointer, event);
    value = rd8(map_change_event + 2);
    wr8(event_pointer + 2, value);
    if (value == SCRIPT_BANK && event == 0) {
        wr16(event_stack_depth, rd16(zero_word));     /* always 0: no event called another */
        wr8(map_open_flags, NO_EVENT_START);
        return NO_EVENT_START;
    }
    return value;
}

/*
 * @routine C0:0564 FieldWaitVblank
 * WHAT IT DOES: Waits for the next vertical blank to have been dealt with.
 * HOW: Clears the count at $55 and watches it until the interrupt has raised it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldWaitVblank(void)
{
    wr8(vblank_seen, 0);
    while (rd8(vblank_seen) == 0) {
    }
    wr8(vblank_seen, 0);
}

/*
 * @routine C0:056D FieldReadPads
 * WHAT IT DOES: Has the buttons read, by the routine in the menu's bank that all parts of the game use.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldReadPads(void)
{
    MenuDoorButtonsRead();
}
