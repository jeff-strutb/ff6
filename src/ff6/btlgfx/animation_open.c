/* Getting an animation ready: its record, its pictures, its maps and its colours. */
#include "ff6.h"

enum {
    NONE = 0xFFFF,          /* in a layer's word: the animation does not use the layer */
    LAYER1_LOW = 0x2C,      /* map flags: in front, palette 3, tiles from 0 on */
    LAYER1_HIGH = 0x2E      /* the same with tiles from $200 on */
};

/* All through these routines the accumulator's high byte is 0, and the callees that take
   it load the low byte themselves: that is the 0 some of them are given. */

/*
 * @routine C1:9C9B BattleGfxClearAnimationThreads
 * WHAT IT DOES: Clears the records of all running animation scripts.
 * HOW: Four tables of $550 bytes, 85 records of 16 bytes in each.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearAnimationThreads(void)
{
    for (u16 i = 0; i != 0x0550; i++) {
        wr8(slot_kind + i, 0);
        wr8(slot_start_x + i, 0);
        wr8(slot_offset_x + i, 0);
        wr8(slot_picture_shown + i, 0);
    }
    return 0;
}

/* Finds an animation's header and keeps the size of its frames. Hands back the word
   with the number of frames and where its tiles come from. */
static u16 find_animation(u16 number, u32 size_place)
{
    (void)BattleGfxReadAnimationHeader(number);
    wr16(size_place, rd16(frame_size));
    return rd16(frames_and_tiles);
}

/*
 * @routine C1:9CB0 BattleGfxOpenAnimation
 * WHAT IT DOES: Gets the animation of a spell, skill or item ready to run: reads its
 * record, sends the tiles, builds the maps and sprite lists, loads the colours.
 * HOW: The records are 14 bytes at D0:7FB2, copied to $6273: a word each for sprites,
 * layer 1 and layer 3 ($FFFF for unused), three palette numbers, the sound, the setup
 * routine, one more sprite animation whose tiles are sent elsewhere, and the speed.
 * $001E is added to the place in the table, so that callers reach the records past the
 * first 256. With $60AE not 0 no tiles are sent. The layer 1 animations $225, $3C, $216
 * and $3B look the target's way instead of the actor's and take their tiles from $200 on.
 * WAITS: yes, frame by frame while tiles go to video memory.
 * Entry: the record number. Exit: nothing.
 */
void BattleGfxOpenAnimation(u8 number)
{
    enum { RECORD_SIZE = 14 };
    u16 from, animation, tiles;

    wr8(animation_record_number, number);
    (void)BattleGfxStartMultiply(W(number, RECORD_SIZE));
    from = rd16(RDMPYL);
    from += rd16(display_scratch_8);
    for (u8 i = 0; i != RECORD_SIZE; i++) {
        wr8(animation_sprites + i, rd8(animation_records + (u16)(from + i)));
    }
    wr8(animation_own_sound, rd8(animation_sound));
    (void)BattleGfxClearAnimationThreads();

    animation = rd16(animation_sprites);
    if (animation != NONE) {
        tiles = find_animation(animation, sprite_frame_size);
        if (rd8(animation_tiles_kept) == 0) {
            BattleGfxSendSpriteTiles(tiles);
        }
        (void)BattleGfxListOwnFrames();
    }
    (void)BattleGfxCloseMessageLine(0);

    animation = rd16(animation_layer1);
    if (animation != NONE) {
        u8 flags;

        tiles = find_animation(animation, layer1_frame_size);
        if (rd8(animation_tiles_kept) == 0) {
            (void)BattleGfxSendLayer1Tiles(tiles);
        }
        animation = rd16(animation_layer1);
        if (animation == 0x0225 || animation == 0x003C || animation == 0x0216 || animation == 0x003B) {
            BattleGfxFaceMapsByTarget(0);
            flags = LAYER1_HIGH;
        } else {
            BattleGfxFaceMapsByActor(0);
            flags = LAYER1_LOW;
        }
        (void)BattleGfxFindLayer1Middle(BattleGfxMakeLayer1Maps(flags));
    }

    animation = rd16(animation_layer3);
    if (animation != NONE) {
        tiles = find_animation(animation, layer3_frame_size);
        if (rd8(animation_tiles_kept) == 0) {
            (void)BattleGfxSendLayer3Tiles(tiles);
        }
        BattleGfxFindLayer3Middle(BattleGfxMakeLayer3Maps(0));
    }

    animation = rd16(animation_extra);
    if (animation != NONE) {
        (void)find_animation(animation, actor_frame_size);
    }

    (void)BattleGfxListSpellFrames();
    (void)BattleGfxLoadSpriteAnimationColours(rd8(animation_sprite_colours));
    wr8(layer1_animation_palette, rd8(animation_layer1_colours));
    (void)BattleGfxLoadLayer3AnimationColours(rd8(animation_layer3_colours));
    BattleGfxListBlockers();
}

/*
 * @routine C1:9D92 BattleGfxOpenWeaponAnimation
 * WHAT IT DOES: Gets the animation of an attack with a weapon ready to run.
 * HOW: The records are 8 bytes, copied to $626B; $618A chooses between two tables of
 * them. The first two bytes are the weapon's own sprites, one for each hand: which is
 * taken goes by the hand in the top bit of $7AF4 and the side the actor looks to. Byte 3
 * is the burst on layer 1; from the second table, numbers of $60 and more mean $200
 * higher. Byte 2 is the sprite palette, byte 4 the layer's.
 * WAITS: yes, frame by frame while tiles go to video memory.
 * Entry: record number; the actor in $0010. Exit: nothing.
 */
void BattleGfxOpenWeaponAnimation(u16 number)
{
    u16 from = number << 3;
    u16 tiles, burst;
    u32 table;
    u8 actor, side;

    wr8(animation_record_number, LO(number));
    table = rd8(second_weapon_records) != 0 ? weapon_animations_second : weapon_animations;
    for (u8 i = 0; i != 8; i++) {
        wr8(weapon_animation + i, rd8(table + (u16)(from + i)));
    }

    actor = rd8(display_scratch_1) & 3;
    side = rd8(strike_hand) >> 7;
    side = (side ^ rd8(member_facing_right + actor)) & 1;
    tiles = find_animation(rd8(weapon_animation + side), weapon_frame_size);
    BattleGfxSendWeaponTiles(tiles);
    (void)BattleGfxListOwnFrames();

    burst = 0;
    if (rd8(second_weapon_records) != 0) {
        burst = rd8(weapon_hit_script);
    }
    if (burst >= 0x60) {
        burst += 0x0200;
    } else {
        burst = rd8(weapon_hit_script);
    }
    (void)BattleGfxReadAnimationHeader(burst);
    {
        u16 size = rd16(frame_size);
        wr16(burst_frame_size, size);
        wr16(layer1_frame_size, size);
    }
    (void)BattleGfxSendLayer1Tiles(rd16(frames_and_tiles));
    BattleGfxFaceMapsByActor(0);
    (void)BattleGfxFindLayer1Middle(BattleGfxMakeLayer1Maps(LAYER1_LOW));

    (void)BattleGfxLoadSpriteAnimationColours(rd8(weapon_animation + 2));
    {
        u8 palette = rd8(weapon_animation + 4);
        wr8(layer1_animation_palette, palette);
        BattleGfxListWeaponFrames(palette);
    }
    BattleGfxListBlockers();
}

/* From the width and height of a layer's frames, in tiles, the point of the map that belongs on the
   target: `across` and `down` get it in dots. */
static void find_middle(u16 kept, u32 width, u32 height, u32 across, u32 down)
{
    bool mirrored = rd8(display_scratch_13) != 0;

    wr16(across, W(HI(kept), rd8(width)) << 3);
    if (mirrored) {
        wr16(across, 0x0100 - rd16(across));
    }
    wr16(down, (rd16(height) & 0x00FF) << 3);
}

/*
 * @routine C1:9E37 BattleGfxFindLayer1Middle
 * WHAT IT DOES: Works out which point of layer 1's animation frames belongs on the target.
 * HOW: Half the frame's size: it is in tiles of 16 dots, so 8 dots for each. In a mirrored
 * map ($0028 not 0) the frame ends at the map's right edge, and the distance is taken from
 * there.
 * WAITS: no.
 * Entry: the high byte of `kept` is 0. Exit: 0.
 */
u16 BattleGfxFindLayer1Middle(u16 kept)
{
    find_middle(kept, layer1_frame_size, layer1_frame_size + 1, layer1_middle_x, layer1_middle_y);
    return 0;
}

/*
 * @routine C1:9E7D BattleGfxFindLayer3Middle
 * WHAT IT DOES: The same for layer 3's animation frames.
 * HOW: As for layer 1, with $7B33 for the size, to $7B22 and $7B24.
 * WAITS: no.
 * Entry: the high byte of `kept` is 0. Exit: nothing.
 */
void BattleGfxFindLayer3Middle(u16 kept)
{
    find_middle(kept, layer3_frame_size, layer3_frame_size + 1, layer3_middle_x, layer3_middle_y);
}

/*
 * @routine C1:A76E BattleGfxListBlockers
 * WHAT IT DOES: Gathers in $6082 which party members have something in front of them
 * that an animation has to show.
 * HOW: Bytes $0A to $0D of the scene's data, one for each member: a bit is set when his
 * is not 0. None is set while $62C0 is on. $6083, the enemies' half, is always 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxListBlockers(void)
{
    u8 members = 0;

    wr8(display_scratch_1, 0);
    if (rd8(animation_on_actor) == 0) {
        for (u8 i = 0x0A; i != 0x0E; i++) {
            if (rd8(AT(0x7E, rd16(display_action_pointer)) + i) != 0) {
                set8(display_scratch_1, 0x10);
            }
            wr8(display_scratch_1, rd8(display_scratch_1) >> 1);
        }
        members = rd8(display_scratch_1);
    }
    wr8(targets_blocked, members);
    wr8(targets_blocked + 1, 0);
}
