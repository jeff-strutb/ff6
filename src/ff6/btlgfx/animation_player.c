/* Playing animation scripts: 85 slots, each with a script of pictures and commands. */
#include "ff6.h"

/*
 * A script byte below $80 is a picture to show; one from $80 on is a command, run at once,
 * and $FF ends the script. A slot's pictures are sprites, or go as a whole map to the
 * first or the third screen layer if bits 0 or 1 of $6F86 say so.
 */
enum {
    SLOT_SIZE = 0x10,
    SLOTS_END = 85 * SLOT_SIZE,
    FIRST_OF_LAST_FIVE = 0x0500,
    ON_LAYER_1 = 0x01,
    ON_LAYER_3 = 0x02,
    SCRIPT_END = 0xFF,
    EMPTY_PICTURE = 0x1F,
    SCREEN_OFF_SIDE = 0x0100, /* scroll that shows the empty half of a layer's map */
    LAYER_MAPS_BANK = 0x7F
};

/* The slot's place now: the place it is tied to and the step from it. */
static u16 place_with_step(u32 place, u32 step)
{
    u16 from = rd16(place);
    u16 by = rd16(step);

    return (u16)(from + by);
}

/* The picture's number for a script byte, moved on by $6F8C. */
static u8 shifted_picture(u16 slot, u8 byte)
{
    return (byte + rd8(slot_picture_added + slot)) & 0x7F;
}

static void next_script_byte(void)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
}

/* Puts a slot's picture on the list the sprites are drawn from. */
static void show_as_sprites(u16 slot, u8 byte)
{
    u8 front;
    u8 colours;

    wr8(script_picture_forced, 0);
    if (byte != EMPTY_PICTURE) {
        byte = shifted_picture(slot, byte);
    }
    wr8(slot_picture + slot, byte);
    wr8(slot_picture_tile + slot, rd8(slot_first_tile + slot));
    wr16(slot_picture_x + slot, place_with_step(slot_x + slot, slot_offset_x + slot));
    wr16(slot_picture_y + slot, place_with_step(slot_y + slot, slot_offset_y + slot));
    wr8(slot_picture_mirrored + slot, rd8(slot_facing + slot));
    front = rd8(slot_layers + slot) & 0x30;
    colours = rd8(slot_picture_attributes + slot);
    wr8(slot_picture_flags + slot, front | colours);
    wr8(slot_picture_shown + slot, 1);
}

/* The next picture of a slot whose time has come. Commands may change the slot number; the
   one in use at the end is handed back. */
static u16 show_next_picture(u16 slot)
{
    struct r_a16_x16_c layer;
    struct r_a16_x16 command;
    u16 a = 0;
    u8 layers;
    u8 byte;

    for (;;) {
        layers = rd8(slot_layers + slot) & (ON_LAYER_1 | ON_LAYER_3);
        if ((layers & ON_LAYER_1) != 0) {
            wr8(slot_picture_shown + slot, 0);
            if (rd8(layer1_animation_held) != 0) {
                return slot;
            }
            layer = BattleGfxShowOnLayer1(W(HI(a), 0), slot);
            a = layer.a;
            slot = layer.x;
            if (!layer.c) {
                break;
            }
        } else if (layers != 0) {
            wr8(slot_picture_shown + slot, 0);
            if (rd8(layer3_animation_held) != 0) {
                return slot;
            }
            slot = BattleGfxShowOnLayer3(W(HI(a), 0), slot);
            break;
        }

        byte = rd8(script_picture_forced);
        if (byte == 0) {
            byte = rd8(rd24(anim_script_at));
            if (byte == SCRIPT_END) {
                wr8(slot_kind + slot, 0);
                wr8(slot_picture_shown + slot, 0);
                return slot;
            }
            if ((byte & 0x80) != 0) {
                command = BattleGfxAnimRunCommand(W(HI(a), byte), slot);
                a = command.a;
                slot = command.x;
                next_script_byte();
                continue;
            }
        }
        show_as_sprites(slot, byte);
        break;
    }
    wr16(slot_script_place + slot, (u16)(rd16(anim_script_at) + 1));
    return slot;
}

/* One frame of one slot. */
static u16 step_slot(u16 slot)
{
    wr8(script_picture_forced, 0);
    if (rd8(slot_kind + slot) == 0) {
        return slot;
    }
    if (rd8(animation_last_slots_only) != 0 && slot < FIRST_OF_LAST_FIVE) {
        return slot;
    }
    (void)inc8(animation_slots_running);
    if (dec8(slot_countdown + slot) != 0) {
        return slot;
    }
    wr8(slot_countdown + slot, rd8(slot_speed + slot));
    wr16(anim_script_at, rd16(slot_script_place + slot));
    wr8(anim_script_at + 2, rd8(slot_script_place + 2 + slot));
    return show_next_picture(slot);
}

static void clear_bytes(u32 at, u16 count)
{
    u16 i;

    for (i = 0; i != count; i++) {
        wr8(at + i, 0);
    }
}

/* Keeps a byte of each figure as it is before the animation: $61BC of four members, then
   $80DB of six enemies. */
static void keep_figure_looks(void)
{
    u16 to = 0;
    u16 i;

    for (; to != 4; to++) {
        wr8(battler_palettes_kept + to, rd8(member_palette + to * 0x20));
    }
    for (i = 0; to != 4 + 6; i += 2, to++) {
        wr8(battler_palettes_kept + to, rd8(enemy_sprite_flags + i));
    }
}

/*
 * @routine C1:C650 BattleGfxPlayAnimation
 * WHAT IT DOES: Plays the animations that have been started until the last one is over.
 * HOW: Each round counts down every running slot, takes the next picture of those whose
 * time has come, and lets a frame pass; $7B14 counts the slots that ran, and a round
 * without any ends it. While $99 is not 0 only the last five slots move. A picture goes
 * to the list at $64DE for the sprites, or to the first or the third layer; a layer that
 * has not taken its last picture yet ($60AC and $60AD) lets the slot wait. The figures'
 * list from back to front is made again each round unless $62D2 is not 0. At the end the
 * colour arithmetic is off, the layer requests are cleared and both layers show their
 * empty half.
 * WAITS: for a frame each round.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxPlayAnimation(void)
{
    u16 slot;
    u16 a;
    u16 i;

    clear_bytes(layer1_wave_height, 0x12);
    (void)BattleGfxOrderByDepth(0);
    wr8(leap_moves_battler_only, 0);
    wr8(animation_a_keep_map, 0);
    wr8(animation_b_keep_map, 0);
    clear_bytes(layer1_wave_height, 0x12);
    keep_figure_looks();
    clear_bytes(colour_turn_frames, 0x10);

    do {
        wr8(animation_slots_running, 0);
        slot = 0;
        do {
            slot = (u16)(step_slot(slot) + SLOT_SIZE);
        } while (slot != SLOTS_END);
        a = BattleGfxFrameStep(0);
        if (rd8(drawing_order_held) == 0) {
            (void)BattleGfxOrderByDepth(W(HI(a), 0));
        }
    } while (rd8(animation_slots_running) != 0);

    wr16(display_scratch_1, 0);
    a = BattleGfxFillColourArithmetic(0);
    wr8(drawing_order_held, 0);
    wr8(enemies_targeted, 0);
    (void)BattleGfxOrderByDepth(a);
    for (i = 0; i != 0x0C; i++) {
        wr8(layer1_map_asked + i, 0);
        wr8(layer3_map_asked + i, 0);
    }
    wr16(scroll_table_a, SCREEN_OFF_SIDE);
    wr16(animation_a_scroll_x, SCREEN_OFF_SIDE);
    wr16(scroll_table_c, SCREEN_OFF_SIDE);
    wr16(animation_a_scroll_y, 0);
    wr16(scroll_table_c + 2, 0);
    return 0;
}

/*
 * @routine C1:C7B6 BattleGfxShowOnLayer1
 * WHAT IT DOES: Takes the next picture of a slot that is drawn on the first screen layer.
 * HOW: Runs the commands of the script at $5B until a picture comes. Picture maps are 512
 * bytes each from $7F:C400; the map and the place it is to stand at go into the request
 * at $7B15, which the frame step takes. $1F is the empty picture, map 15. At the script's
 * end the slot stops and the layer shows its empty half. A command that takes the slot
 * off the layers ends this with carry set, and the caller goes on with sprites. Byte $7F
 * counts as a command too, since the test is on the difference from $FF.
 * WAITS: no.
 * Entry: the high byte of A, always 0; the slot. Exit: the slot, carry set if the slot is
 * no longer on a layer.
 */
struct r_a16_x16_c BattleGfxShowOnLayer1(u16 a, u16 slot)
{
    enum { MAPS = 0xC400, EMPTY_MAP = 0x0F, FIRST_COMMAND = 0x7F };
    struct r_a16_x16 command;
    u8 byte;
    u8 picture;

    for (;;) {
        if ((rd8(slot_layers + slot) & (ON_LAYER_1 | ON_LAYER_3)) == 0) {
            return (struct r_a16_x16_c){ W(HI(a), 0), slot, true };
        }
        byte = rd8(rd24(anim_script_at));
        if (byte == SCRIPT_END) {
            wr8(slot_kind + slot, 0);
            wr16(scroll_table_a, SCREEN_OFF_SIDE);
            wr16(animation_a_scroll_x, SCREEN_OFF_SIDE);
            return (struct r_a16_x16_c){ W(HI(a), byte), slot, false };
        }
        if (byte < FIRST_COMMAND) {
            break;
        }
        command = BattleGfxAnimRunCommand(W(HI(a), byte), slot);
        a = command.a;
        slot = command.x;
        next_script_byte();
    }
    picture = byte == EMPTY_PICTURE ? EMPTY_MAP : shifted_picture(slot, byte);
    wr16(layer1_map_from, (u16)((W(picture, HI(a)) << 1) + MAPS));
    wr16(layer1_map_x, place_with_step(slot_x + slot, slot_offset_x + slot));
    wr16(layer1_map_y, place_with_step(slot_y + slot, slot_offset_y + slot));
    wr8(layer1_map_from + 2, LAYER_MAPS_BANK);
    wr8(slot_picture_shown + slot, 0);
    wr8(layer1_map_asked, 1);
    return (struct r_a16_x16_c){ 1, slot, false };
}

/*
 * @routine C1:C820 BattleGfxShowOnLayer3
 * WHAT IT DOES: Takes the next picture of a slot that is drawn on the third screen layer.
 * HOW: As on the first layer, but the maps are at $7F:E400, the request is the one at
 * $7B21, there is no empty picture, and the slot is not asked again whether it is still
 * on a layer. Byte $7F counts as a command here too.
 * WAITS: no.
 * Entry: the high byte of A, always 0; the slot. Exit: the slot.
 */
u16 BattleGfxShowOnLayer3(u16 a, u16 slot)
{
    enum { MAPS = 0xE400, FIRST_COMMAND = 0x7F };
    struct r_a16_x16 command;
    u8 byte;
    u8 picture;

    for (;;) {
        byte = rd8(rd24(anim_script_at));
        if (byte == SCRIPT_END) {
            wr8(slot_kind + slot, 0);
            wr16(scroll_table_c, SCREEN_OFF_SIDE);
            return slot;
        }
        if (byte < FIRST_COMMAND) {
            break;
        }
        command = BattleGfxAnimRunCommand(W(HI(a), byte), slot);
        a = command.a;
        slot = command.x;
        next_script_byte();
    }
    picture = shifted_picture(slot, byte);
    wr16(layer3_map_from, (u16)((W(picture, HI(a)) << 1) + MAPS));
    wr16(layer3_map_x, place_with_step(slot_x + slot, slot_offset_x + slot));
    wr16(layer3_map_y, place_with_step(slot_y + slot, slot_offset_y + slot));
    wr8(layer3_map_from + 2, LAYER_MAPS_BANK);
    wr8(layer3_map_asked, 1);
    return slot;
}

/*
 * @routine C1:C870 BattleGfxAnimationMoreFar
 * WHAT IT DOES: Animation command $C7: door to a second family of commands in bank C2,
 * picked by the byte after it.
 * HOW: A far call.
 * WAITS: as the command does.
 * Entry: the high byte of A, always 0; the script at $5B. Exit: the slot.
 */
struct r_a16_x16 BattleGfxAnimationMoreFar(u16 a)
{
    return BattleGfxScriptExtraCommand(a);
}

/*
 * @routine C1:C875 BattleGfxAnimationMore
 * WHAT IT DOES: Animation command $80: a family of commands, picked by the byte after it.
 * HOW: The jump table at C1:C888. The commands get 1 as their first step into the script:
 * $5B is on the byte that picked them, so it is their first operand.
 * WAITS: as the command does.
 * Entry: the high byte of A, always 0; the script at $5B. Exit: the slot.
 */
struct r_a16_x16 BattleGfxAnimationMore(u16 a)
{
    u16 index = (u16)(W(HI(a), rd8(rd24(anim_script_at))) << 1);
    struct r_a16_x16 r;

    r.a = BattleGfxAnimMoreTable(index, 0, 1);
    r.x = rd16(animation_slot);
    return r;
}
