/* animation_player.c: playing the scripts of all animation slots, frame by frame. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "system/state.h"

enum {
    FIRST_COMMAND = 0x80, ANIMATION_END = 0xFF,
    EMPTY_HALF = 256                    /* a scroll that shows nothing of a layer's picture */
};

const u8 *anim_script;
STATE_LINK(anim_script);
u8 script_picture_forced;
u8 figure_palettes_kept[BATTLERS];

void animation_player_start(void)
{
    anim_script = NULL;
    script_picture_forced = 0;
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        figure_palettes_kept[figure] = 0;
    }
    moved_enemy = 0;
    moved_enemy_y = 0;
}

/* The picture's number for a script byte, moved on by the slot's count. */
static u8 shifted_picture(const AnimSlot *slot, u8 byte)
{
    return (u8)(byte + slot->picture_added) & 0x7F;
}

/* Hands a layer the map of a slot's picture and the place it belongs at. */
static void ask_picture(LayerPicture *picture, const AnimSlot *slot, const FrameMap *map)
{
    picture->map = &map->cells[0][0];
    picture->at_x = (s16)(slot->x + slot->offset_x);
    picture->at_y = (s16)(slot->y + slot->offset_y);
    picture->asked = true;
}

static void show_as_sprites(AnimSlot *slot, u8 byte)
{
    script_picture_forced = 0;
    slot->shown.picture = byte == PICTURE_NONE ? byte : shifted_picture(slot, byte);
    slot->shown.tile = slot->first_tile;
    slot->shown.x = (s16)(slot->x + slot->offset_x);
    slot->shown.y = (s16)(slot->y + slot->offset_y);
    slot->shown.mirrored = (slot->facing & FACING_MIRRORED) != 0;
    slot->shown.priority = slot->priority;
    slot->shown.palette = slot->palette;
    slot->shown.on = true;
}

/* How the slot at work shows its pictures. It is settled before each script byte, but once on a layer it is kept to. */
typedef enum { SHOW_UNSETTLED, SHOW_AS_SPRITES, SHOW_ON_LAYER_1, SHOW_ON_LAYER_3 } ShowWay;

/* What a script byte was: a command, still to be carried out; a picture or the end, done with; or it is not read yet,
   because the layer has not let go of the picture before. */
typedef enum { READ_COMMAND, READ_DONE, READ_HELD } ReadResult;

/*
 * @routine C1:C7B6 BattleGfxShowOnLayer1
 * WHAT IT DOES: Reads one byte of a script that draws on layer 1.
 */
static ReadResult read_for_layer_1(AnimSlot *slot, u8 byte)
{
    u8 picture;

    if (byte == ANIMATION_END) {
        slot->kind = SLOT_FREE;
        layer_1_lines[0].x = EMPTY_HALF;
        animation_scroll_x = EMPTY_HALF;
        return READ_DONE;
    }
    if (byte >= FIRST_COMMAND) {
        return READ_COMMAND;
    }
    picture = byte == PICTURE_NONE ? LAYER_1_MAP_NONE : shifted_picture(slot, byte);
    ask_picture(&layer_1_picture, slot, &layer_1_frame_maps[picture < LAYER_1_FRAMES ? picture : LAYER_1_MAP_NONE]);
    return READ_DONE;
}

/*
 * @routine C1:C820 BattleGfxShowOnLayer3
 * WHAT IT DOES: Reads one byte of a script that draws on layer 3.
 */
static ReadResult read_for_layer_3(AnimSlot *slot, u8 byte)
{
    u8 picture;

    if (byte == ANIMATION_END) {
        slot->kind = SLOT_FREE;
        layer_3_lines[0].x = EMPTY_HALF;
        return READ_DONE;
    }
    if (byte >= FIRST_COMMAND) {
        return READ_COMMAND;
    }
    picture = shifted_picture(slot, byte);
    ask_picture(&layer_3_picture, slot, &layer_3_frame_maps[picture < LAYER_3_FRAMES ? picture : LAYER_3_MAP_NONE]);
    return READ_DONE;
}

/* The same for a script whose pictures are sprites. */
static ReadResult read_for_sprites(AnimSlot *slot, u8 byte)
{
    if (script_picture_forced != 0) {
        byte = script_picture_forced;
    } else if (byte == ANIMATION_END) {
        slot->kind = SLOT_FREE;
        slot->shown.on = false;
        return READ_DONE;
    } else if (byte >= FIRST_COMMAND) {
        return READ_COMMAND;
    }
    show_as_sprites(slot, byte);
    return READ_DONE;
}

/* Reads one byte of the slot's script. */
static ReadResult read_script(AnimSlot *slot, ShowWay *way)
{
    if (*way == SHOW_UNSETTLED) {
        *way = slot->on_layer_1 ? SHOW_ON_LAYER_1 : slot->on_layer_3 ? SHOW_ON_LAYER_3 : SHOW_AS_SPRITES;
        if (*way != SHOW_AS_SPRITES) {
            slot->shown.on = false;
            if (*way == SHOW_ON_LAYER_1 ? layer_1_picture.held : layer_3_picture.held) {
                return READ_HELD;
            }
        }
    }
    if (*way == SHOW_ON_LAYER_1 && !slot->on_layer_1 && !slot->on_layer_3) {
        *way = SHOW_AS_SPRITES;
    }
    switch (*way) {
    case SHOW_ON_LAYER_1:
        return read_for_layer_1(slot, *anim_script);
    case SHOW_ON_LAYER_3:
        return read_for_layer_3(slot, *anim_script);
    default:
        return read_for_sprites(slot, *anim_script);
    }
}

/* Whether the slot's next picture is due in this frame. */
static bool picture_due(AnimSlot *slot)
{
    slot->countdown--;
    if (slot->countdown != 0) {
        return false;
    }
    slot->countdown = slot->speed;
    return true;
}

/* The next picture of a slot whose time has come, with all commands before it. */
static Flow show_next_picture(AnimSlot *slot)
{
    enum { START, READ, COMMAND };
    struct { ShowWay way; u8 command; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            anim_slot = slot;
            anim_script = slot->script;
            step->at = READ;
            // fall through
        case READ:
            switch (read_script(slot, &k->way)) {
            case READ_HELD:
                return flow_done();
            case READ_DONE:
                slot->script = anim_script + 1;
                return flow_done();
            case READ_COMMAND:
                break;
            }
            k->command = *anim_script;
            step->at = COMMAND;
            // fall through
        case COMMAND:
            if (BattleGfxAnimRunCommand(k->command) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            anim_script++;
            if (k->way == SHOW_AS_SPRITES) {
                k->way = SHOW_UNSETTLED;
            }
            step->at = READ;
        }
    }
}

/* What an animation finds as it begins to play. */
static void play_begins(void)
{
    BattleGfxOrderByDepth();
    leap_moves_battler_only = false;
    layer_1_picture.keep_map = false;
    layer_3_picture.keep_map = false;
    BattleGfxAnimWavesStop();
    for (u8 member = 0; member < MEMBERS; member++) {
        figure_palettes_kept[member] = member_figures[member].palette;
    }
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        figure_palettes_kept[figure_of_enemy(enemy)] = enemy_figures[enemy].palette;
    }
}

/* Takes back what is asked of a layer, and shows its empty half. */
static void layer_rests(LayerPicture *picture, LineScroll *line)
{
    picture->asked = false;
    picture->map = NULL;
    picture->middle_x = 0;
    picture->middle_y = 0;
    picture->at_x = 0;
    picture->at_y = 0;
    line->x = EMPTY_HALF;
}

/* And how it leaves the display when it is over. */
static void play_ends(void)
{
    static const LineBlend NO_BLEND = { .black = REGION_NEVER, .off = REGION_NEVER };

    BattleGfxFillColourArithmetic(&NO_BLEND, 0);
    drawing_order_held = false;
    enemies_targeted = 0;
    BattleGfxOrderByDepth();
    layer_rests(&layer_1_picture, &layer_1_lines[0]);
    layer_rests(&layer_3_picture, &layer_3_lines[0]);
    layer_3_lines[0].y = 0;
    animation_scroll_x = EMPTY_HALF;
    animation_scroll_y = 0;
}

/*
 * @routine C1:C650 BattleGfxPlayAnimation
 * WHAT IT DOES: Plays the animations that have been started until the last one is over.
 * HOW: In each frame every slot in use counts down, and those whose time has come take their next picture. A frame in
 * which none was in use is the last. Some of the new summons hold still for a frame now and then.
 */
Flow BattleGfxPlayAnimation(void)
{
    enum { START, SLOTS, PICTURE, FRAME, FRAME_OVER };
    struct { u8 slot; bool any, held; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            play_begins();
            step->at = SLOTS;
            // fall through
        case SLOTS:
            while (k->slot < ANIM_SLOTS) {
                AnimSlot *slot = &anim_slots[k->slot];

                script_picture_forced = 0;
                if (slot->kind != SLOT_FREE && !(animation_last_slots_only && k->slot < LOOSE_SLOTS)) {
                    k->any = true;
                    if (picture_due(slot)) {
                        break;
                    }
                }
                k->slot++;
            }
            step->at = k->slot < ANIM_SLOTS ? PICTURE : FRAME;
            break;
        case PICTURE:
            if (show_next_picture(&anim_slots[k->slot]) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->slot++;
            step->at = SLOTS;
            break;
        case FRAME:
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->held = summon_frame_over();
            step->at = FRAME_OVER;
            // fall through
        case FRAME_OVER:
            if (k->held && BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (!drawing_order_held) {
                BattleGfxOrderByDepth();
            }
            if (!k->any) {
                play_ends();
                return flow_done();
            }
            k->slot = 0;
            k->any = false;
            step->at = SLOTS;
            break;
        }
    }
}
