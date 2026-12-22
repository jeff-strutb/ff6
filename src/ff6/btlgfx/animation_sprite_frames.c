/* The sprite lists of animations, one for each frame and each way to look. */
#include "ff6.h"

enum {
    FRAME_BANK = 0xD1,      /* where the frames' lists are */
    LIST_SIZE = 0x54        /* 20 sprites of four bytes and the end mark */
};

/*
 * @routine C1:A030 BattleGfxClearFrameLists
 * WHAT IT DOES: Empties the sprite lists of an animation's frames.
 * HOW: Fills both sets of lists, plain and mirrored, with end marks ($FF).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearFrameLists(void)
{
    for (u16 i = 0; i != 0x0A80; i += 2) {
        wr16(frame_lists_plain + i, 0xFFFF);
        wr16(frame_lists_mirrored + i, 0xFFFF);
    }
}

/*
 * @routine C1:A048 BattleGfxListWeaponFrames
 * WHAT IT DOES: Makes the lists of the six shared sprite animations a weapon needs.
 * HOW: Numbers 1 to 6 of the table at C1:A053.
 * WAITS: no.
 * Entry: the high byte of `kept` is 0. Exit: nothing.
 */
void BattleGfxListWeaponFrames(u16 kept)
{
    u16 shared = W(HI(kept), 1);

    do {
        shared = BattleGfxListSharedFrames(shared);
        shared = W(HI(shared), LO(shared) + 1);
    } while (LO(shared) != 7);
}

/*
 * @routine C1:A07D BattleGfxListSharedFrames
 * WHAT IT DOES: Makes the sprite lists of one of the shared animations $42 to $48.
 * HOW: C1:A053 has six bytes for each: the animation's number, where its plain lists go
 * and where the mirrored ones go.
 * WAITS: no.
 * Entry: number in the table, 0 to 6; the high byte is 0. Exit: the same number.
 */
u16 BattleGfxListSharedFrames(u16 shared)
{
    u8 twice = LO(shared) * 2;
    u16 entry, animation, after;

    wr8(display_scratch_2, twice);
    entry = W(HI(shared), twice * 2 + twice);
    animation = rd16(shared_frames + entry);
    wr16(display_scratch_3, rd16(shared_frames + 2 + entry));
    wr16(display_scratch_7, rd16(shared_frames + 4 + entry));
    (void)BattleGfxReadAnimationHeader(animation);
    wr8(display_scratch_2, FRAME_BANK);
    after = BattleGfxListFrames();
    return W(HI(after), LO(shared));
}

/*
 * @routine C1:A0A9 BattleGfxListSpellFrames
 * WHAT IT DOES: Makes the lists of the two shared sprite animations a spell or skill needs.
 * HOW: Numbers 0 and 6 of the table.
 * WAITS: no.
 * Entry: nothing. Exit: 6.
 */
u16 BattleGfxListSpellFrames(void)
{
    u16 after = BattleGfxListSharedFrames(0);

    return BattleGfxListSharedFrames(W(HI(after), 6));
}

/*
 * @routine C1:A0B2 BattleGfxListOwnFrames
 * WHAT IT DOES: Makes the sprite lists of the animation's own frames.
 * HOW: Empties the lists and goes on into the common part, with the plain ones to go to
 * $7E:CE3F and the mirrored ones to $7E:D8BF.
 * WAITS: no.
 * Entry: the animation's header in $7AEA. Exit: 0.
 */
u16 BattleGfxListOwnFrames(void)
{
    BattleGfxClearFrameLists();
    wr8(display_scratch_2, FRAME_BANK);
    wr16(display_scratch_3, PTR(frame_lists_plain));
    wr16(display_scratch_7, PTR(frame_lists_mirrored));
    return BattleGfxListFrames();
}

static void put(u32 list, u16 i, u8 v)
{
    wr8(AT(0x7E, rd16(list)) + i, v);
}

static void put_both(u16 i, u8 v)
{
    put(display_scratch_3, i, v);
    put(display_scratch_7, i, v);
}

/*
 * @routine C1:A0C3 BattleGfxListFrames
 * WHAT IT DOES: Turns an animation's frames from their packed form into sprite lists, one
 * looking each way.
 * HOW: A frame's packed list goes from its pointer in D4:DF3C to the next frame's, two
 * bytes a sprite in bank $D1: column and row, then the tile (low three bits its column in
 * the sheet, next three its row) with the two mirror bits on top. Two $FF bytes end a
 * frame early. A sprite takes four bytes in the lists: x, y, tile, mirror bits. Places are
 * counted from the frame's middle, 8 dots for each tile of its size; for the mirrored
 * list x is turned round and moved by a sprite's width. $FF ends each list, and the lists
 * are $54 bytes apart.
 * WAITS: no.
 * Entry: $7AEA the header, $0012 the bank, $0014 and $001C where the lists go. Exit: 0.
 */
u16 BattleGfxListFrames(void)
{
    wr8(frames_and_tiles, rd8(frames_and_tiles) & 0x3F);
    wr8(display_scratch_5, rd8(frame_size) << 3);
    wr8(display_scratch_5 + 1, rd8(frame_size + 1) << 3);
    do {
        u16 frame = rd16(first_frame) * 2;
        u16 i = 0;

        wr16(display_scratch_1, rd16(frame_pointers + frame));
        wr16(display_scratch_6, rd16(frame_pointers + 2 + frame));
        for (;;) {
            u16 at = rd16(display_scratch_1);
            u8 place, mirrored_x, part;

            if (at == rd16(display_scratch_6)) {
                break;
            }
            place = rd8(rd24(display_scratch_1));
            if (place == 0xFF && rd8(rd24(display_scratch_1) + 1) == 0xFF) {
                break;
            }
            wr8(display_scratch_10, place & 0xF0);
            put(display_scratch_3, i, (place & 0xF0) - rd8(display_scratch_5));
            mirrored_x = -rd8(display_scratch_10) - 0x10;
            put(display_scratch_7, i, mirrored_x + rd8(display_scratch_5));
            i++;
            part = (rd8(rd24(display_scratch_1)) & 0x0F) << 4;
            put_both(i, part - rd8(display_scratch_5 + 1));
            i++;
            wr16(display_scratch_1, rd16(display_scratch_1) + 1);

            wr8(display_scratch_4, (rd8(rd24(display_scratch_1)) & 0x07) << 1);
            part = (rd8(rd24(display_scratch_1)) & 0x38) << 2;
            put_both(i, part + rd8(display_scratch_4));
            i++;
            part = rd8(rd24(display_scratch_1)) & 0xC0;
            put(display_scratch_3, i, part);
            put(display_scratch_7, i, part ^ 0x40);
            i++;
            wr16(display_scratch_1, rd16(display_scratch_1) + 1);
        }
        put_both(i, 0xFF);
        wr16(display_scratch_3, rd16(display_scratch_3) + LIST_SIZE);
        wr16(display_scratch_7, rd16(display_scratch_7) + LIST_SIZE);
        inc16(first_frame);
    } while (dec8(frames_and_tiles) != 0);
    return 0;
}

/*
 * @routine C1:A188 BattleGfxReadAnimationHeader
 * WHAT IT DOES: Reads the six byte header of an animation's pictures.
 * HOW: From D4:D000 to $7AEA: the number of frames with the kind of tiles in the top two
 * bits, the list of tiles, the first frame's number (a word), the width and the height in
 * tiles.
 * WAITS: no.
 * Entry: the animation's number; bit 15 does not count. Exit: 0.
 */
u16 BattleGfxReadAnimationHeader(u16 animation)
{
    u16 from = (animation & 0x7FFF) * 2;

    wr16(frames_and_tiles, from);
    from = from * 2 + rd16(frames_and_tiles);
    for (u8 i = 0; i != 6; i += 2) {
        wr16(frames_and_tiles + i, rd16(animation_headers + (u16)(from + i)));
    }
    return 0;
}
