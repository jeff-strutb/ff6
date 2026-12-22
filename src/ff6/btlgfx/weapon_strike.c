/* The strike with a weapon: the swing at who strikes, the hit at who is struck, and the
   shield or weapon that stops it. */
#include "ff6.h"

/*
 * An animation runs in a slot, 16 bytes in each of several tables. There are eight slots
 * for each figure and five more, from $0500 on, whose pictures go on screen layers. Used
 * here:
 *   $6A2E runs     $6A2F size          $6A31 script place  $6A34 frames a picture
 *   $6A35 countdown  $6A38 who strikes $6A39 who is struck $6A3A place on the screen
 *   $6F7E place of who strikes         $6F82 place of who is struck
 *   $6F86 layers   $6F87 mirrored      $74CE step from the place
 */
enum {
    ENEMY_FIGURE = 0x80,
    LAYER_SLOT = 0x0500,
    SPARE_SLOT = 0x0510,
    SCRIPT_BANK = 0xD0,
    IN_FRONT = 0x30,          /* sprite priority 3 */
    ON_LAYER_1 = 0x01,
    ON_LAYER_3 = 0x02
};

static u8 command_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + i);
}

static u8 act_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + i);
}

static void copy_byte(u32 to, u32 from)
{
    wr8(to, rd8(from));
}

static void copy_word(u32 to, u32 from)
{
    wr16(to, rd16(from));
}

/*
 * @routine C1:BEB6 BattleGfxLoadParry
 * WHAT IT DOES: Loads the sound and the colours of what a blow is stopped with.
 * HOW: The list at C1:B756 has the sound, for $E9E7, the one at C1:B74F the palette.
 * WAITS: no.
 * Entry: the way of stopping, from 0, the high byte 0. Exit: the same.
 */
u16 BattleGfxLoadParry(u16 parry)
{
    u16 a;

    copy_byte(animation_own_sound, parry_sounds + parry);
    a = BattleGfxLoadUpperSpriteColours(W(HI(parry), rd8(parry_palettes + parry)));
    return W(HI(a), LO(parry));
}

/* Points a slot at a script of the list at D1:EAD8. Its first byte has the speed; the
   pictures begin at its third. */
static void start_script(u16 slot, u16 number)
{
    u16 script = rd16(animation_scripts + (u16)(number << 1));
    u8 speed;

    wr16(display_scratch_10, script);
    wr16(slot_script_place + slot, (u16)(script + 2));
    wr8(display_scratch_11, SCRIPT_BANK);
    wr8(slot_script_place + 2 + slot, SCRIPT_BANK);
    speed = rd8(rd24(display_scratch_10));
    wr8(slot_speed + slot, (speed >> 4) + 1);
    wr8(slot_behind + slot, 0);
    wr8(slot_countdown + slot, 1);
    wr8(slot_copy_number + slot, 0);
}

static void clear_slot_state(u16 slot, u8 hand)
{
    wr8(slot_hand + slot, hand);
    wr8(slot_picture_added + slot, 0);
    wr8(slot_orbit_angle + slot, 0);
    wr8(slot_picture_frames + slot, 1);
}

static void name_figures(u16 slot)
{
    copy_byte(slot_owner + slot, display_scratch_1);
    copy_byte(slot_target + slot, display_scratch_2);
}

/* Works out where the blow starts and ends. The slot's own place is the one of the figure
   it belongs to. */
static void place_slot(u16 slot, bool at_target)
{
    u16 across;
    u16 down;

    BattleGfxPlaceAtStriker(rd8(display_scratch_2), slot);
    across = rd16(display_scratch_3);
    wr16(slot_start_x + slot, across);
    if (!at_target) {
        wr16(slot_x + slot, across);
    }
    down = rd16(display_scratch_4);
    wr16(slot_start_y + slot, down);
    if (!at_target) {
        wr16(slot_y + slot, down);
    }
    wr16(slot_offset_x + slot, 0);
    wr16(slot_offset_y + slot, 0);

    BattleGfxPlaceAtStruck(0, slot);
    across = rd16(display_scratch_3);
    wr16(slot_end_x + slot, across);
    if (at_target) {
        wr16(slot_x + slot, across);
    }
    down = rd16(display_scratch_4);
    wr16(slot_end_y + slot, down);
    if (at_target) {
        wr16(slot_y + slot, down);
    }
}

/* Whether the figure at $10 is mirrored, 1 or 0 in the lowest bit. */
static u8 striker_looks(void)
{
    u8 striker = rd8(display_scratch_1);
    u8 looks;
    u16 enemy;

    if ((striker & ENEMY_FIGURE) == 0) {
        return rd8(member_facing_right + striker);
    }
    enemy = (u8)(((striker & 0x0F) - 4) * 2);
    looks = rd8(enemy_facing + enemy);
    looks ^= rd8(enemy_mirror_now + enemy);
    return looks ^ 1;
}

/* The swing: an animation at who strikes. Hands back its slot. */
static u16 start_swing(u16 a)
{
    enum { ENEMY_SCRIPT = 0x62 };
    u16 slot = rd16(battler_slots + W(HI(a), rd8(display_scratch_1) << 1));
    u16 member;
    u16 way;
    u16 script;
    u8 left_hand;

    copy_byte(slot_width + slot, weapon_frame_size);
    copy_byte(slot_height + slot, weapon_frame_size + 1);
    wr8(slot_picture_attributes + slot, 6);

    member = rd8(display_scratch_1) & 3;
    left_hand = rd8(strike_hand) >> 7;
    way = (left_hand ^ rd8(member_facing_right + member)) & 1;
    if ((rd8(display_scratch_1) & ENEMY_FIGURE) != 0) {
        script = ENEMY_SCRIPT;
    } else {
        script = rd8(weapon_animation + way);
    }
    start_script(slot, script);
    wr8(slot_facing + slot, (striker_looks() & 1) << 6);
    clear_slot_state(slot, rd8(strike_hand) >> 7);
    wr8(slot_first_tile + slot, 0x60);
    name_figures(slot);
    place_slot(slot, false);
    wr8(slot_kind + slot, 1);
    if ((rd8(display_scratch_1) & ENEMY_FIGURE) == 0) {
        wr8(slot_layers + slot, IN_FRONT);
    }
    return slot;
}

/* Picks the slot for the hit: one of the figure that is struck, or the one on the first
   layer if the weapon's picture goes there. Bytes 10 to 13 of the act record say how each
   member stops the blow; then the picture is the shield's or the weapon's he does it with. */
static u16 pick_hit_slot(u16 swing)
{
    u8 struck = rd8(display_scratch_2);
    bool on_figure;
    u8 parry = 0;
    u8 layer;
    u16 a = 0;
    u16 slot;

    if ((struck & ENEMY_FIGURE) == 0) {
        parry = act_byte(struck + 0x0A);
    }
    if (parry != 0) {
        a = BattleGfxLoadParry(parry - 1);
        if ((rd8(display_scratch_1) & ENEMY_FIGURE) != 0) {
            wr8(slot_kind + swing, 0);
        }
        copy_byte(weapon_hit_script, parry_scripts + a);
        wr8(second_weapon_records, 0);
        wr8(display_scratch_3, 0x40);
        if ((rd8(weapon_effect_kind) & 0x7F) == 1) {
            wr8(weapon_effect_kind, rd8(weapon_effect_kind) & 0x80);
        }
        on_figure = true;
    } else {
        wr8(display_scratch_3, 0x60);
        on_figure = (rd8(weapon_effect_kind) & 0x80) != 0;
    }
    if (on_figure) {
        slot = W(HI(a), rd8(display_scratch_2) << 1);
        slot = (u16)(rd16(battler_slots + slot) + 0x10);
        layer = 0;
    } else {
        wr8(display_scratch_3, 0x60);
        slot = LAYER_SLOT;
        layer = ON_LAYER_1;
    }
    wr8(slot_layers + slot, layer | IN_FRONT);
    wr16(animation_slot, slot);
    return slot;
}

/* Whether the hit is shown at all. A blow at nobody has the sound of a miss instead. */
static bool hit_is_seen(void)
{
    enum { MISS_SOUND = 0x0D };
    u8 struck = rd8(display_scratch_2);
    u16 place;
    u8 any;

    if ((struck & ENEMY_FIGURE) == 0) {
        place = (struck & 3) + 0x0A;
        any = act_byte(place);
        wr8(window_row_sent + place, any);
        if (any != 0) {
            return true;
        }
    }
    any = act_byte(4);
    any |= act_byte(5);
    if (any == 0) {
        wr8(animation_own_sound, MISS_SOUND);
        return false;
    }
    return true;
}

/* The hit: an animation at who is struck. */
static void start_hit(u16 swing)
{
    enum { SECOND_SET = 0x0200, FIRST_OF_SECOND_SET = 0x60 };
    u16 slot = pick_hit_slot(swing);
    u16 number;
    u16 set;
    u16 enemy;
    u8 struck = rd8(display_scratch_2);

    if ((struck & ENEMY_FIGURE) == 0) {
        wr8(slot_target_size + slot, 2);
        wr8(slot_target_size + 1 + slot, 3);
    } else {
        enemy = (u8)(((struck & 0x7F) - 4) * 2);
        copy_byte(slot_target_size + slot, enemy_size_tiles + enemy);
        copy_byte(slot_target_size + 1 + slot, enemy_size_tiles + 1 + enemy);
    }
    copy_byte(slot_width + slot, burst_frame_size);
    copy_byte(slot_height + slot, burst_frame_size + 1);
    wr8(slot_picture_attributes + slot, 6);

    wr8(display_scratch_10, 0);
    wr8(display_scratch_10 + 1, 0);
    if (rd8(second_weapon_records) != 0) {
        if (rd8(weapon_hit_script) >= FIRST_OF_SECOND_SET) {
            wr16(display_scratch_10, SECOND_SET);
        }
    }
    number = rd8(weapon_hit_script);
    set = rd16(display_scratch_10);
    start_script(slot, number + set);
    copy_byte(slot_first_tile + slot, display_scratch_3);
    wr16(display_scratch_3, slot);
    copy_byte(slot_facing + slot, slot_facing + swing);
    clear_slot_state(slot, 0);
    name_figures(slot);
    place_slot(slot, true);
    wr8(slot_kind + slot, hit_is_seen() ? 1 : 0);
}

/* A picture on the third layer that goes with some blows. Hands back A. */
static u16 start_extra_picture(void)
{
    u16 hit;
    u16 a;
    u8 layers;

    wr8(display_scratch_1, 0);
    wr8(animation_target, 0);
    wr8(display_scratch_10, 1);
    wr8(display_scratch_12, SCRIPT_BANK);
    copy_word(display_scratch_11, animation_scripts + 848);
    wr8(display_scratch_7, 1);
    hit = rd16(animation_slot);
    a = BattleGfxStartScriptThread(SPARE_SLOT);
    layers = rd8(slot_layers + SPARE_SLOT) | ON_LAYER_3;
    wr8(slot_layers + SPARE_SLOT, layers);
    wr16(animation_slot, hit);
    return W(HI(a), layers);
}

/*
 * @routine C1:BECA BattleGfxStrike
 * WHAT IT DOES: Shows one strike of a figure at another, with the weapon of the display
 * command: the swing, the hit, a shield or a weapon that stops it, and a figure that
 * steps in the way.
 * HOW: Bytes 2 and 3 of the display command are the hand, bit 7 for the left, and the
 * weapon. Bit 0 of the act record's flags takes the other set of weapon animations, bit 5
 * adds a picture on the third layer. The figures' places are kept, the ones that protect
 * another are moved, and two animations are started, the swing at who strikes and the hit
 * at who is struck. The weapon's effect kind at $6270 then sets up the screen, and the
 * animation player runs until both are over. If no member was hit though one stepped in
 * the way, 32 frames pass before the figures go back. $618A and $6196 are 0 afterwards.
 * WAITS: for the pictures to be sent and for the frames the animations take.
 * Entry: nothing. Exit: the high byte of A 0.
 */
u16 BattleGfxStrike(void)
{
    enum { PICTURES_BANK = 0x7F, LAYER_1_BIG_TILES = 0x10, LAYERS_BIG_TILES = 0x50 };
    u8 flag = act_byte(0) & 1;
    u8 value;
    u16 a;

    wr8(second_weapon_records, flag);
    wr8(extra_sounds_on, flag);
    a = BattleGfxKeepEnemyLooks();
    BattleGfxReadTargets();
    a = BattleGfxReadyActor(a);
    wr8(strike_extra_picture, act_byte(0) & 0x20);
    wr16(display_scratch_1, 0x0400);
    a = BattleGfxSendInPieces(W(HI(a), PICTURES_BANK), 0xB400, 0x2400);
    if (rd8(second_weapon_records) == 0) {
        a = BattleGfxMarkActorDone(W(HI(a), 0));
    }

    wr8(strike_hand, command_byte(2) & 0x80);
    value = command_byte(3);
    wr8(strike_weapon, value);
    a = BattleGfxWhoActs(W(HI(a), value));
    BattleGfxOpenWeaponAnimation(W(HI(a), rd8(strike_weapon)));
    copy_byte(animation_own_sound, weapon_sound);

    a = BattleGfxKeepPlaces();
    a = BattleGfxStepInTheWay(a);
    a = BattleGfxWhoActs(a);
    a = BattleGfxWhoIsAimedAt(a);
    start_hit(start_swing(a));
    a = 0;
    if (rd8(strike_extra_picture) != 0) {
        a = start_extra_picture();
    }

    a = BattleGfxOrderByDepth(a);
    wr8(draw_figures_way, 0);
    a = BattleGfxFrameStep(a);
    (void)BattleGfxLoadLayer1AnimationColours(W(HI(a), rd8(layer1_animation_palette)));
    a = BattleGfxClearEnemyLayer();
    value = rd8(battle_mode_top) | LAYER_1_BIG_TILES;
    wr8(battle_mode_top, value);
    BattleGfxSetUpWeaponEffect(W(HI(a), value));
    a = BattleGfxFiguresOver();
    a = BattleGfxWhoIsAimedAt(a);
    (void)BattleGfxTargetUnder(a);
    a = BattleGfxPlayAnimation();
    if (act_byte(4) == 0) {
        if (act_byte(6) != 0) {
            (void)BattleGfxWaitFrames(W(HI(a), 0x20));
        }
    }

    BattleGfxPutPlacesBack();
    (void)BattleGfxClearEnemyLayer();
    (void)BattleGfxFiguresOver();
    clear8(battle_mode_top, LAYERS_BIG_TILES);
    wr16(animation_a_scroll_x, 0);
    wr16(animation_a_scroll_y, 0);
    wr8(effect_records_enemy, 1);
    wr8(effect_records_member, 1);
    value = rd8(second_weapon_records);
    a = value;
    if (value != 0) {
        a = BattleGfxMarkActorDone(a);
    }
    a = BattleGfxClearActorPose(a);
    wr8(strike_extra_picture, 0);
    wr8(second_weapon_records, 0);
    return a;
}
