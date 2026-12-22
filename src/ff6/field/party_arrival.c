/* The party's object on entering a map: its place, facing and level. */
#include "ff6.h"

/* Both sprite halves' attributes: the bits for how far in front they are. */
enum { FRONT_BITS = 0x30, BEHIND_TOP_LAYER = 0x20, IN_FRONT = 0x30 };

/* What $B8, the properties of the ground under the party, says. */
enum { GROUND_LEVELS = 0x03, GROUND_BRIDGE = 0x04, GROUND_UPPER_HALF_IN_FRONT = 0x08 };

static u8 set_front_bits(u32 place, u8 bits)
{
    u8 v = (u8)((rd8(place) & ~FRONT_BITS) | bits);
    wr8(place, v);
    return v;
}

/*
 * @routine C0:4627 FieldPartyPlaceOnMap
 * WHAT IT DOES: Puts the party's object on the tile where it is to enter the
 * map.
 * HOW: The tile's column and row, $1FC0 and $1FC1, times 16 are the object's
 * places across and down in dots. The high byte of A is shifted in above the
 * column; it is 0 when the map is loaded.
 * WAITS: no.
 * Entry: a, only its high byte counts. Exit: 0.
 */
u16 FieldPartyPlaceOnMap(u16 a)
{
    u16 party = rd16(leader_object);

    u16 column = W(HI(a), rd8(arrival_tile_x));
    wr16(object_x + party, (u16)(column << 4));
    u16 row = rd8(arrival_tile_y);
    wr16(object_y + party, (u16)(row << 4));
    return 0;
}

/*
 * @routine C0:4651 FieldPartyStandStill
 * WHAT IT DOES: Turns the party the way it is to face on the new map and has
 * it stand still.
 * HOW: $0743 is the facing, or has its top bit set to keep the one it has.
 * The standing picture for it comes from a table. Then the movement and both
 * speeds are cleared, and the walking speed is set to 2.
 * WAITS: no.
 * Entry: a, only its high byte counts, as part of the table's index; it is 0.
 * Exit: nothing.
 */
void FieldPartyStandStill(u16 a)
{
    enum { NORMAL_SPEED = 2 };

    u16 party = rd16(leader_object);
    u8 facing = rd8(arrival_facing);
    if ((facing & 0x80) == 0) {
        wr8(object_facing + party, facing);
        u8 picture = rd8(standing_pictures + W(HI(a), facing));
        wr8(object_pose_drawn + party, picture);
        wr8(object_pose + party, picture);
    }
    wr8(object_direction + party, 0);
    wr8(object_steps_left + party, 0);
    wr16(object_speed_x + party, 0);
    wr16(object_speed_y + party, 0);
    wr8(object_speed + party, NORMAL_SPEED);
}

/*
 * @routine C0:467E FieldPartySetLevel
 * WHAT IT DOES: Works out which level of the map the party arrives on, and how
 * far in front of the map its sprite's two halves are.
 * HOW: Reads the ground around the party first. On a bridge the ground does
 * not tell, so the level comes with the entrance, in $0744: on level 2 the
 * party is under the bridge and wholly behind the top layer, and $B4 becomes
 * $01B8; else the upper half is in front of it. Off a bridge the
 * level is the ground's own, and the ground also says whether the upper half
 * is in front.
 * WAITS: no.
 * Entry: nothing. Exit: the last attribute written, with the high byte the
 * ground routine left.
 */
u16 FieldPartySetLevel(void)
{
    enum { UNDER_BRIDGE = 2, USUAL_SPRITE_PLACE = 0x00F8, LOW_SPRITE_PLACE = 0x01B8 };

    u8 high = HI(FieldTilesRoundLeader());
    u16 party = rd16(leader_object);
    u32 upper_half = object_upper_attributes + party;
    u32 lower_half = object_lower_attributes + party;

    if ((rd8(leader_tile_floors) & GROUND_BRIDGE) != 0) {
        u8 level = rd8(arrival_level);
        wr8(party_level, level);
        if (level == UNDER_BRIDGE) {
            wr16(leader_head_sprite, LOW_SPRITE_PLACE);
            (void)set_front_bits(upper_half, BEHIND_TOP_LAYER);
        } else {
            wr16(leader_head_sprite, USUAL_SPRITE_PLACE);
            (void)set_front_bits(upper_half, IN_FRONT);
        }
        return W(high, set_front_bits(lower_half, BEHIND_TOP_LAYER));
    }

    wr8(party_level, rd8(leader_tile_floors) & GROUND_LEVELS);
    (void)set_front_bits(lower_half, BEHIND_TOP_LAYER);
    wr8(field_scratch_1, (rd8(leader_tile_floors) & GROUND_UPPER_HALF_IN_FRONT) != 0 ? IN_FRONT : BEHIND_TOP_LAYER);
    u8 attributes = set_front_bits(upper_half, rd8(field_scratch_1));
    wr16(leader_head_sprite, USUAL_SPRITE_PLACE);
    return W(high, attributes);
}
