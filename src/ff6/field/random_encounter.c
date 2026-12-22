/* Random battles, on the world map and on the field's maps. */
#include "ff6.h"

/* What the party wears bends the rate: four rates for each value of the two low bits of $11DF. */
static u16 rate_offset(u8 zone_rate)
{
    u8 charm;

    wr8(field_scratch_1, zone_rate);
    charm = rd8(party_worn_effects) & 0x03;
    return (u8)((charm << 2 | rd8(field_scratch_1)) << 1);
}

/* The danger counter grows by the rate; a random byte under its high byte
   means a battle, and the counter starts again from 0. */
static bool danger_strikes(u32 rate_place)
{
    u16 danger = rd16(encounter_danger);
    u32 sum = (u32)danger + rd16(rate_place);

    wr16(encounter_danger, sum > 0xFFFF ? 0xFF00 : (u16)sum);
    u8 roll = FieldRandomDanger(0);
    if (roll >= rd8(encounter_danger + 1)) {
        return false;
    }
    wr8(encounter_danger, 0);
    wr8(encounter_danger + 1, 0);
    return true;
}

/* A group is four formations, met 5, 5, 5 and 1 times in 16. */
static void pick_formation(u8 group)
{
    u16 entry = (u16)(group << 3);
    u8 roll = FieldRandomFormation(0);

    if (roll >= 0x50) {
        entry += 2;
    }
    if (roll >= 0xA0) {
        entry += 2;
    }
    if (roll >= 0xF0) {
        entry += 2;
    }
    wr16(battle_formation, rd16(encounter_groups + entry));
}

/* Any formation the party has met before, from the list of 512 bits at $1DDD: the
   next byte of the list that has one, then a random bit of it or the next that is set. */
static void pick_met_formation(void)
{
    u16 byte, bit;
    u8 met;

    inc8(formations_met_index);
    byte = rd8(formations_met_index) & 0x3F;
    while ((met = rd8(formations_met + byte)) == 0) {
        byte = (byte + 1) & 0x3F;
    }
    wr8(field_scratch_1, met);
    wr8(formations_met_index, (u8)byte);
    wr16(field_scratch_3, (u16)(byte << 3));
    bit = FieldRandomFormation(0) & 0x07;
    for (;;) {
        met = rd8(field_scratch_1);
        if (met & rd8(bit_table + bit)) {
            break;
        }
        bit = (bit + 1) & 0x07;
    }
    wr16(battle_formation, (u16)(bit + rd16(field_scratch_3)));
}

/*
 * @routine C0:C176 FieldWorldEncounter
 * WHAT IT DOES: Decides, for a step on the world map, whether a random battle comes, and if so
 * which formation and before which background.
 * HOW: The world (0 or 1) and the ground's kind ($11F9) choose the background; world, 32 by 32
 * tile square and the ground's class choose a group of formations and a 2-bit rate, 3
 * being safe ground. The rate, bent by what the party wears, is added to the danger counter
 * at $1F6E, and a random byte under its high byte brings the battle. Group $FF is the
 * place where any formation met before can come back; its search goes on for ever if none
 * has been met. The direct page is the field's while this runs, the world map's own
 * having been put aside. The background is written even when no battle comes.
 * WAITS: no.
 * Entry: nothing. Exit: 1 for a battle, 0 for none.
 */
u8 FieldWorldEncounter(void)
{
    enum { ANY_MET = 0xFF, SAFE = 3 };
    u8 world, ground, group, rates, column, rate_low, rate_high;
    u16 offset, zone, class_bits, shifts;
    bool battle = false;

    FieldRestoreDirectPage();
    world = rd8(map_next);
    wr8(field_scratch_1, (u8)(world << 3));
    ground = rd8(world_ground_kind) & 0x07;
    offset = ground | rd8(field_scratch_1);
    wr8(battle_background, rd8(world_battle_backgrounds + offset));
    wr8(battle_background + 1, 0);
    ground = offset & 0x07;
    wr8(field_scratch_5, rd8(world_rate_shifts + ground));
    wr8(field_scratch_5 + 1, 0);
    wr8(field_scratch_4, rd8(world_ground_classes + ground));
    wr8(field_scratch_4 + 1, 0);
    wr8(field_scratch_3 + 1, rd8(map_next));
    wr8(field_scratch_3, 0);
    wr8(field_scratch_3, rd8(world_party_place + 1) & 0xE0);
    column = rd8(world_party_place) >> 3 & 0x1C;
    wr8(field_scratch_3, column | rd8(field_scratch_3));

    zone = rd16(field_scratch_3);
    class_bits = rd16(field_scratch_4);
    group = rd8(world_encounter_groups + (zone | class_bits));
    wr8(field_scratch_6, group);
    if (group == ANY_MET) {
        wr8(battle_request_flags, 0x0F);
    }
    zone = rd16(field_scratch_3);
    rates = rd8(world_encounter_zones + (zone >> 2));
    for (shifts = rd16(field_scratch_5); shifts != 0; shifts--) {
        rates >>= 2;
    }
    rates &= 0x03;

    if (rates != SAFE) {
        offset = rate_offset(rates);
        rate_low = rd8(world_encounter_rates + offset);
        rate_high = rd8(world_encounter_rates + 1 + offset);
        if ((rate_low | rate_high) != 0) {
            battle = danger_strikes(world_encounter_rates + offset);
        }
    }
    if (battle) {
        group = rd8(field_scratch_6);
        if (group == ANY_MET) {
            pick_met_formation();
        } else {
            pick_formation(group);
            wr8(battle_request_flags, (rd8(event_flags + 87) & 0x10) >> 1);
        }
    }
    FieldSaveDirectPage();
    return battle ? 1 : 0;
}

/*
 * @routine C0:C32D FieldStepEncounter
 * WHAT IT DOES: Counts a finished step on a field map and decides whether a random battle comes.
 * If one does, it chooses the formation and starts the event script that opens the battle.
 * HOW: Nothing happens while a map is being opened, while a script runs, on a map without
 * battles (bit 7 of $0525), with the leader between two tiles, or without a step taken ($57).
 * The map's 2-bit rate goes through the same danger counter as on the world map. For a battle,
 * the leader's place is put in the save block, his speed and the scroll speeds are cleared, and
 * the script at CA:0018 is started with the leader under the script's hand (movement kind 4).
 * Original bug: the count of shifts used for the rate is still in the register that should hold
 * the leader's object when his speed is cleared, so object 0's is cleared instead.
 * WAITS: no.
 * Entry: the accumulator (only its high byte, 0 in the game, is read). Exit: nothing.
 */
void FieldStepEncounter(u16 a)
{
    enum { BATTLE_SCRIPT = 0xCA0018, SCRIPT_BANK_START = 0xCA0000, MOVED_BY_SCRIPT = 4 };
    u16 leader, map, shifts, offset;
    u8 rates, rate_low, rate_high, group;

    if (rd8(map_wanted) != 0 || rd8(tile_event_started) != 0 || (rd8(event_flags + 57) & 0x20) != 0 || rd16(event_pointer) != 0
        || rd8(event_pointer + 2) != BANK(SCRIPT_BANK_START) || !(rd8(map_properties + 5) & 0x80)) {
        return;
    }
    leader = rd16(leader_object);
    if (rd8(object_x_part + leader) != 0 || (rd8(object_x + leader) & 0x0F) != 0
        || rd8(object_y_part + leader) != 0 || (rd8(object_y + leader) & 0x0F) != 0 || rd8(field_step_taken) == 0) {
        return;
    }

    wr8(field_step_taken, 0);
    inc16(map_step_count);
    shifts = W(HI(a), rd8(map_number) & 0x03);
    map = rd16(map_number);
    rates = rd8(map_encounter_zones + (map >> 2));
    if (shifts != rd16(zero_word)) {
        do {
            rates >>= 2;
            shifts--;
        } while (shifts != 0);
    }
    offset = rate_offset(rates & 0x03);
    rate_low = rd8(map_encounter_rates + offset);
    rate_high = rd8(map_encounter_rates + 1 + offset);
    if ((rate_low | rate_high) == 0) {
        return;
    }
    if (!danger_strikes(map_encounter_rates + offset)) {
        return;
    }

    map = rd16(map_number);
    group = rd8(map_encounter_groups + map);
    pick_formation(group);
    wr8(battle_background, rd8(map_battle_background) & 0x7F);
    wr8(battle_background + 1, 0);
    wr16(camera_start_x, rd16(camera_tile_x));
    wr16(arrival_tile_x, rd16(leader_tile_x));
    wr8(battle_request_flags, (rd8(event_flags + 87) & 0x10) >> 1);
    inc8(map_battle_count);

    /* The bug above: shifts is 0 by now, and stands where leader was meant. */
    wr16(object_speed_x + shifts, 0);
    wr16(object_speed_y + shifts, 0);
    wr16(scroll_speed_1_x, 0);
    wr16(scroll_speed_1_y, 0);
    wr16(scroll_speed_2_x, 0);
    wr16(scroll_speed_2_y, 0);
    wr16(scroll_speed_3_x, 0);
    wr16(scroll_speed_3_y, 0);

    wr16(event_pointer, PTR(BATTLE_SCRIPT));
    wr16(event_stack_begin, PTR(BATTLE_SCRIPT));
    wr8(event_pointer + 2, BANK(BATTLE_SCRIPT));
    wr8(event_stack_begin + 2, BANK(BATTLE_SCRIPT));
    wr16(event_stack_return, PTR(SCRIPT_BANK_START));
    wr8(event_stack_return + 2, BANK(SCRIPT_BANK_START));
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);
    leader = rd16(leader_object);
    wr8(object_movement_kept + leader, rd8(object_movement + leader));
    wr8(object_movement + leader, MOVED_BY_SCRIPT);
    wr8(map_open_flags, 0x80);
}

/* The next byte of the random table, shifted by an amount that changes each
   time the table has been gone through. */
static u8 next_random(u32 index_place, u32 shift_place, u8 stride, u8 index_high)
{
    u8 value;

    if (inc8(index_place) == 0) {
        wr8(shift_place, (u8)(rd8(shift_place) + stride));
    }
    value = rd8(random_table + W(index_high, rd8(index_place)));
    return (u8)(value + rd8(shift_place));
}

/*
 * @routine C0:C479 FieldRandomDanger
 * WHAT IT DOES: The random byte that decides whether a battle comes.
 * HOW: Steps through the 256 byte table at C0:FD00 and adds a shift, which grows by $11
 * each time round. Its place in the table is part of the save, so the same save meets the same
 * battles.
 * WAITS: no.
 * Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the byte.
 */
u8 FieldRandomDanger(u16 a)
{
    return next_random(danger_random_index, danger_random_shift, 0x11, HI(a));
}

/*
 * @routine C0:C496 FieldRandomFormation
 * WHAT IT DOES: The random byte that decides which formation is met.
 * HOW: As the other, with its own place in the table and a shift that grows by $17.
 * WAITS: no.
 * Entry: the accumulator, whose high byte (0 in the game) goes into the index. Exit: the byte.
 */
u8 FieldRandomFormation(u16 a)
{
    return next_random(formation_random_index, formation_random_shift, 0x17, HI(a));
}
