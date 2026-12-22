/* Opening a map: everything that is loaded, drawn and placed before it fades in. */
#include "ff6.h"

enum { EVENT_END = 0xFE, EVENT_BANK = 0xCA };

/* One round of the field's work with the entrance script still running. */
static u16 entrance_frame(u16 acc)
{
    acc = ObjectMoveSome(acc);
    acc = ObjectMoveAll(acc);
    acc = MapBuildLayer1Half(acc);
    acc = MapBuildLayer2Half(acc);
    acc = MapLayer3BuildHalfScreen(acc);
    return MapSendRedrawnLayers(acc);
}

/*
 * Calls the map's entrance script, unless it is empty. A small script is made
 * at $0624 for it: call the entrance script ($B2 and its address), then $D3 $CF, which clears
 * the event bit that says it runs, then the ends. It goes on the script stack like any call,
 * and runs until bit 7 of $1EB9 is clear.
 */
static void run_entrance_script(void)
{
    enum { CALLER = 0x000624, OP_CALL = 0xB2 };
    u16 map, entry, depth, leader, acc;
    u8 part, op;

    map = rd16(map_next) & 0x01FF;
    wr16(field_scratch_3, map);
    entry = (u16)((map << 1) + rd16(field_scratch_3));
    wr8(event_entrance_caller, OP_CALL);
    part = rd8(map_entrance_scripts + entry);
    wr8(event_entrance_caller + 1, part);
    wr8(field_scratch_pointer, part);
    part = rd8(map_entrance_scripts + 1 + entry);
    wr8(event_entrance_caller + 2, part);
    wr8(field_scratch_pointer + 1, part);
    part = rd8(map_entrance_scripts + 2 + entry);
    wr8(event_entrance_caller + 3, part);
    wr8(field_scratch_pointer + 2, (u8)(part + EVENT_BANK));
    if (rd8(rd24(field_scratch_pointer)) == EVENT_END) {
        return;
    }
    wr8(event_entrance_caller + 4, 0xD3);
    wr8(event_entrance_caller + 5, 0xCF);
    wr8(event_entrance_caller + 6, 0xFD);
    wr8(event_entrance_caller + 7, EVENT_END);
    set8(event_flags + 57, 0x80);

    depth = rd16(event_stack_depth);
    wr8(event_stack_return + depth, rd8(event_pointer));
    wr8(event_stack_return + 1 + depth, rd8(event_pointer + 1));
    wr8(event_stack_return + 2 + depth, rd8(event_pointer + 2));
    wr8(event_pointer, LO(CALLER));
    wr8(event_stack_begin + depth, LO(CALLER));
    wr8(event_pointer + 1, HI(CALLER));
    wr8(event_stack_begin + 1 + depth, HI(CALLER));
    wr8(event_pointer + 2, BANK(CALLER));
    wr8(event_stack_begin + 2 + depth, BANK(CALLER));
    depth = (u16)(depth + 3);
    wr16(event_stack_depth, depth);
    wr8(event_stack_repeats + depth, 1);
    leader = rd16(leader_object);
    part = rd8(object_movement + leader);
    wr8(object_movement_kept + leader, part);

    acc = part;
    for (;;) {
        u8 flags;

        acc = EventFrame(acc);
        flags = rd8(event_flags + 57);
        acc = W(HI(acc), flags);
        if (!(flags & 0x80)) {
            break;
        }
        acc = entrance_frame(acc);
    }

    /* With nothing but the idle script to go back to, its end is read now. */
    op = rd8(rd24(event_pointer));
    if (op == EVENT_END) {
        depth = (u16)(rd16(event_stack_depth) - 3);
        if (rd16(event_stack_return + depth) == 0) {
            u8 bank = rd8(event_stack_return + 2 + depth);

            if (bank == EVENT_BANK) {
                (void)EventFrame(W(HI(acc), bank));
            }
        }
    }
}

/*
 * @routine C0:BEBC FieldOpenMap
 * WHAT IT DOES: Opens the map whose number is at $1F64: loads its header, tiles, tile
 * properties, palettes and sprites, places the party and the map's objects, draws the screen,
 * runs the map's entrance script and starts the music and the fade in.
 * HOW: With $58 set the map is the one that was open before (after a battle or the menu),
 * so its header, step count, positions and objects are kept. Bits of $11FA: $80 runs the
 * entrance script, $40 leaves the fade in to somebody else, $20 leaves the scroll places
 * alone. The three background maps are at VRAM $4800, $5000 and $5800. Bit 6 of $1EB6 is
 * set while the objects are made and cleared again for a new map. At the end every shown object
 * takes its standing pose, and the four quarters of the objects' graphics are copied.
 * The US version also makes a shaded copy of the small font first.
 * WAITS: no, except as the routines it calls do.
 * Entry: the accumulator, of which only the high byte (0 in the game) is ever read. Exit: the
 * accumulator from the last copy.
 */
u16 FieldOpenMap(u16 a)
{
    u16 acc = a;    /* handed on whole: a callee's 16-bit index can take in the high byte */
    u16 map, zero, object;
    u8 slot, end;

    FieldScreenOff();
#if !JP
    FieldDialogBuildWidths(acc);
#endif
    if (rd8(field_same_map) == 0) {
        map = rd16(map_next) & 0x01FF;
        wr16(map_next, map);
        wr16(map_number, map);
        MapLoadProperties();
        wr8(object_frame_count, 0);
        wr8(lamp_order, 0);
        wr8(arrival_step_pending, 1);
        zero = rd16(zero_word);
        wr16(open_doors_length, zero);
        (void)ObjectBuildOffsetTable();
        MapPlaceCamera();
        zero = rd16(zero_word);
        wr16(map_step_count, zero);
        wr8(map_battle_count, 0);
        acc = ObjectRestorePlaces();
    }
    ObjectBuildOrder();
    acc = FieldPartyPlaceOnMap(acc);
    if (!(rd8(map_open_flags) & 0x20)) {
        MapResetScroll(acc);
    }
    wr8(camera_tile_x, rd8(camera_start_x));
    wr8(camera_tile_y, rd8(camera_start_y));
    acc = MapLoadLayerSpeeds(acc);
    wr16(layer_tilemap_vram, 0x4800);
    wr16(layer_tilemap_vram + 2, 0x5000);
    wr16(layer_tilemap_vram + 4, 0x5800);
    if (rd16(event_pointer) == 0 && rd8(event_pointer + 2) == EVENT_BANK) {
        acc = FieldGatherParty();
    }

    wr8(map_wanted, 0);
    wr8(field_step_taken, 0);
    wr8(battle_wanted, 0);
    wr8(fade_brightness, 0);
    wr8(touch_state, 0);
    wr8(map_name_clock, 0);
    wr8(redrawn_layers, 0);
    wr8(layer1_redraw_stage, 0);
    wr8(layer2_redraw_stage, 0);
    wr8(layer3_redraw_stage, 0);
    wr8(dialog_window_step, 0);
    wr8(dialog_window_state, 0);
    wr8(object_list_stale, 1);

    FieldTintLoadMapSetting(acc);
    FieldSetScreen();
    MapLoadGraphics(acc);
    acc = MapLoadLayer3Graphics();
    MapLoadPalette(acc);
    MapLoadLayouts();
    MapOpenEmptiedChests();
    FieldRedrawOpenDoors();
    acc = MapLoadTileSets();
    MapUnpackTileProperties(acc);
    MapPlaceLayers();
    MapDrawAllLayers();
    DialogReset();
    acc = ObjectResetForMap();
    acc = MapLoadOverlay(acc);
    FieldWindowLoad(acc);
    FieldScreenTablesInit();
    FieldScreenSplitForText();
    FieldHideSprites();
    FieldLoadObjectPalettes();
    acc = SpriteMakeHighBitTables();
    MapAnimationLoad(acc);
    MapPaletteCycleLoad();
    (void)FieldGatherWornEffects();
    (void)FieldScrollUpdate();
    FieldTimerLoadDigits();
    set8(event_leader_flags, 0x40);
    if (rd8(field_same_map) == 0) {
        wr8(event_flags + 62, 0);
        wr8(event_flags + 63, 0);
        acc = ObjectLoadMapObjects();
        FieldPartyStandStill(acc);
        clear8(event_leader_flags, 0x40);
    }
    acc = ObjectGiveSlotsAll();
    acc = ObjectLoadSpecialGraphicsAll(acc);
    FieldLoadPortrait(acc);
    ObjectMarkPlacesAll();

    if (rd8(map_open_flags) & 0x80) {
        run_entrance_script();
    }
    if (!(rd8(map_open_flags) & 0x40)) {
        FieldFadeIn();
    }
    acc = FieldPartySetLevel();
    acc = MapPlaceOverlaySprites(acc);
    FieldPlayMapSong();
    wr8(map_open_flags, 0);
    wr8(field_same_map, 0);
    acc = MapShowTitle(acc);

    wr8(object_list_place, 0);
    for (;;) {
        slot = rd8(object_list_place);
        end = rd8(object_list_length);
        acc = W(HI(acc), slot);
        if (slot == end) {
            break;
        }
        object = rd16(leader_object + acc);
        acc = ObjectChoosePicture(acc, object);
        wr8(object_pose_drawn + object, rd8(object_pose + object));
        inc8(object_list_place);
        inc8(object_list_place);
    }

    wr8(object_frame_count, 0);
    acc = ObjectSendPictures(acc);
    inc8(object_frame_count);
    acc = ObjectSendPictures(acc);
    inc8(object_frame_count);
    acc = ObjectSendPictures(acc);
    inc8(object_frame_count);
    return ObjectSendPictures(acc);
}
